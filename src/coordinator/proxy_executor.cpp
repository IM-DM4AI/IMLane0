/** -------------------------------------------------------------------------
 * @file src/coordinator/proxy_executor.cpp
 * @date 2025-03-07
 * @brief Description of the file
 * -------------------------------------------------------------------------
 */

#include <cstdlib>

#include "coordinator/proxy_executor.hpp"

#include "common/messages/enums.hpp"
#include "common/messages/task_msgs.hpp"

#include "common/parameter.hpp"
#include "common/exception.hpp"

 namespace IMLane {

    CoreAwareSchedulingQueue::CoreAwareSchedulingQueue(std::vector<int> &cores) {
        for(auto &core: cores) {
            auto q = std::make_unique<TaskQueueType>();
            qs.insert({core, std::move(q)});
            binding_cores.push_back(core);
        }
    }
    
    void CoreAwareSchedulingQueue::Enqueue(std::shared_ptr<BackendTask> task, SchedHint &hint) {
        auto core_id = hint.sched_core;
        if (core_id <= INVALID_CORE_ID) {
            // random select one for scheduling
            std::srand(42);
            core_id = binding_cores[std::rand() % binding_cores.size()];
        } 
        auto qfind = qs.find(core_id);
        if(qfind != qs.end()) {
            auto &q = qfind->second;
            if (q->enqueue(std::move(task))) {
                semaphore.signal();
            } else {
                throw InteralException("Schedule task failed!");
            }
        } else {
            throw InteralException("Cannot find executor with the target core");
        }
    }
    
    bool CoreAwareSchedulingQueue::TryDequeue(std::shared_ptr<BackendTask> &task, BackendExecutor* sched_executor) {
        auto executor = static_cast<ProxyExecutor*>(sched_executor);
        auto core_id = executor->GetTargetCore();
        auto qfind = qs.find(core_id);
        if(qfind != qs.end()) {
            auto &q = qfind->second;
            bool ok = q->try_dequeue(task);
            if(ok) {
                return true;
            } else {
                bool has_task = false;
                for (auto &[_, elem]: qs) {
                    has_task = elem->try_dequeue(task);
                    if(has_task) {
                        break;
                    }
                }
                return has_task;
            }
        } else {
            throw InteralException("Cannot find executor with the target core");
        }
    
        return false;
    }
    
    void CoreAwareSchedulingQueue::Wait() {
        semaphore.wait();
    }
    
    void CoreAwareSchedulingQueue::Signal(int n) {
        semaphore.signal(n);
    }

    bool IsProxyExecutor(BackendExecutor* executor) {
        return executor->GetBackendKind() == BackendKind::CPYTHON;
    }

    ProxyExecutor::ProxyExecutor(int worker_pid, std::string fullname, 
    std::condition_variable *cond, std::mutex *lock,
    std::shared_ptr<ipc::message_queue> to_executor,
    std::shared_ptr<ipc::message_queue> from_executor): 
    worker_pid(worker_pid), is_healthy(true), fullname(fullname),
     cond(cond), lock(lock), to_executor_mq(to_executor),
      from_executor_mq(from_executor) {
        backend_kind = BackendKind::CPYTHON;
      }

    void ProxyExecutor::Launch(std::unique_ptr<std::thread> thread_p) {
        driver_thread = std::move(thread_p);
    }

    void ProxyExecutor::ShutDown() {
        driver_thread->join();
    }

    void ProxyExecutor::SetCoreBinding(int core_id) {
        core_binding = true;
        target_core = core_id;
    }

    void ProxyExecutor::SendTaskMsg(std::string &msg_s) {
        try {
            to_executor_mq->send(msg_s.data(), msg_s.size(), 0);
        } catch(const ipc::interprocess_exception &e) {
            is_healthy = false;
            throw CoordException("Fail to send task message.");
        }
    }
    
    std::string ProxyExecutor::ReceiveStatusMsg() {
        char buffer[MAX_MSG_SIZE];
        size_t recvd_size;
        unsigned int priority;

        try {
            from_executor_mq->receive(buffer, sizeof(buffer), recvd_size, priority);
        } catch(const ipc::interprocess_exception &e) {
            is_healthy = false;
            throw CoordException("Fail to receive task message status.");
        }

        std::string rmsg_s(buffer, recvd_size);

        return rmsg_s;
    }

    std::string ProxyExecutor::RunTestTask(int pid) {
        TestMsg msg{.pid=pid};
        TaskMessage<TestMsg> tmsg = {
            .task_kind=int(ExecutorTaskKind::Test),
            .body = msg
        };

        auto tmsg_s = tmsg.Serialize();
        SendTaskMsg(tmsg_s);

        auto rmsg = ReceiveStatusMsg();

        return rmsg;
    }

    void ProxyExecutor::RunLoadFuncTask(LoadFunctionArgs &args) {
        TaskMessage<LoadFunctionArgs> tmsg {
            .task_kind = int(ExecutorTaskKind::LOAD_FUNCTION),
            .body = args
        };

        auto tmsg_s = tmsg.Serialize();
        SendTaskMsg(tmsg_s);
    }

    void ProxyExecutor::RunRestoreLaneTask() {
        ready_for_sched = true;
        cond->notify_one();
    }

    void ProxyExecutor::RunWaitLaneTask() {
        std::unique_lock<std::mutex> u_lock(*lock);
        if(!this->ready_for_sched.load()){
            cond->wait(u_lock, [this] { return this->ready_for_sched.load(); });
        }
    }

    void ProxyExecutor::RunExecFuncTask(ExecFuncArgs &args) {
        ready_for_sched = false;
        TaskMessage<ExecFuncArgs> tmsg{
            .task_kind = int(ExecutorTaskKind::EXEC_FUNCTION),
            .body = args
        };
        
        auto tmsg_s = tmsg.Serialize();
        SendTaskMsg(tmsg_s);
    }

    void ProxyExecutor::RunFinalizeTask() {
        FinalizeArgs msg{.worker_pid=worker_pid};
        TaskMessage<FinalizeArgs> tmsg = {
            .task_kind=int(ExecutorTaskKind::FINALIZE),
            .body = msg
        };
        auto tmsg_s = tmsg.Serialize();
        SendTaskMsg(tmsg_s);
    }

 } // IMLane