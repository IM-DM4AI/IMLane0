/** -------------------------------------------------------------------------
 * @file include/coordinator/proxy_executor.hpp
 * @date 2025-03-07
 * @brief Description of the file
 * -------------------------------------------------------------------------
 */

#ifndef IMLANE_PROXY_EXECUTOR_H
#define IMLANE_PROXY_EXECUTOR_H

#include <string>
#include <memory>
#include <mutex>
#include <thread>
#include <condition_variable>
#include <atomic>
#include <unordered_map>

#include "boost/interprocess/ipc/message_queue.hpp"

#include "common/messages/status_msgs.hpp"
#include "coordinator/backend_executor.hpp"

namespace IMLane {

    namespace ipc = boost::interprocess;

    class ProxyExecutor: public BackendExecutor {
    public:
        ProxyExecutor(int worker_pid, std::string fullname, 
        std::condition_variable *cond, std::mutex *lock,
        std::shared_ptr<ipc::message_queue> to_executor,
        std::shared_ptr<ipc::message_queue> from_executor);

        std::string RunTestTask(int pid) override;
        void RunExecFuncTask(ExecFuncArgs &args) override;
        void RunFinalizeTask() override;
        void RunLoadFuncTask(LoadFunctionArgs &args) override;
        void RunWaitLaneTask() override;
        void RunRestoreLaneTask() override;

        void Launch(std::unique_ptr<std::thread> thread_p) override;
        void ShutDown() override;

        void SetCoreBinding(int core_id);

        int GetWorkerPid() {
            return worker_pid;
        }

        int GetTargetCore() {
            return target_core;
        }
        
        bool CheckHealthy() {
            return is_healthy;
        }

        std::string GetFullname() override {
            return fullname;
        }
        
        void SendTaskMsg(std::string &msg_s);
        std::string ReceiveStatusMsg() override;

    private:
        // States of backend executor.
        int worker_pid;
        bool is_healthy;
        bool core_binding;
        int target_core;

        // Lane full name.
        std::string fullname;
        std::unique_ptr<std::thread> driver_thread;

        // Cond variable for driver thread sync.
        std::condition_variable *cond;
        std::mutex *lock;
        std::atomic<bool> ready_for_sched;

        // Message queue between backend executor.
        std::shared_ptr<ipc::message_queue> to_executor_mq;
        std::shared_ptr<ipc::message_queue> from_executor_mq;
    };

    bool IsProxyExecutor(BackendExecutor* executor);
    
    class CoreAwareSchedulingQueue: public SchedulingQueue {
        public:
    
            CoreAwareSchedulingQueue(std::vector<int> &cores);
            void Enqueue(std::shared_ptr<BackendTask> task, SchedHint &hint) override;
            bool TryDequeue(std::shared_ptr<BackendTask> &task, BackendExecutor* sched_executor) override;
            void Wait() override;
            void Signal(int n) override;
    
        private:
            std::unordered_map<int, std::unique_ptr<TaskQueueType>> qs;
            LightSemType semaphore;
            std::vector<int> binding_cores;
    };

} // IMLane

#endif