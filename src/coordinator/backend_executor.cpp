/** -------------------------------------------------------------------------
 * @file src/coordinator/backend_executor.cpp
 * @date 2025-12-08
 * @brief Description of the file
 * -------------------------------------------------------------------------
 */

#include "coordinator/backend_executor.hpp"
#include "common/exception.hpp"
#include "common/assert.hpp"

namespace IMLane {

    void BackendExecutor::ExecuteForever(SchedulingQueue &task_queue,
     std::atomic<bool> *marker) {
        std::shared_ptr<BackendTask> task;
        while(*marker) {
            task_queue.Wait();
            if (task_queue.TryDequeue(task, this)) {
                if (task) {
                    task->SetExecutor(this);
                    task->Execute();
    
                    task->OnComplete();
    
                    task.reset();
                }
            }
        }
     }

    void BackendExecutor::ThreadExecuting(BackendExecutor* executor, 
    SchedulingQueue *task_queue, std::atomic<bool> *marker) {
        executor->ExecuteForever(*task_queue, marker);
    }

    void TestTask::Execute() {
        auto executor_p = GetExecutor();
        auto rmsg = executor_p->RunTestTask(pid);
        auto res = StatusMessage<>::Deserialize(rmsg);
        auto code = res.GetReturnCode();
        auto extra = res.Extract<StatusExtraString>();
        
        ASSERT(code==ReturnCode::OK);
    
        results.push_back(extra);
    }
    
    void LoadFuncTask::Execute() {
        auto executor_p = GetExecutor();
        executor_p->RunLoadFuncTask(args);
    }
    
    void LoadFuncTask::OnComplete() {
        auto executor_p = GetExecutor();
        auto rmsg = executor_p->ReceiveStatusMsg();

        if(!rmsg.size()) {
            auto ret = StatusMessage<>::Deserialize(rmsg);
    
            results.push_back(ret.GetReturnCode());
        }
    }
    
    void SingleProducerConsumerQueue::Enqueue(std::shared_ptr<BackendTask> task, SchedHint &hint) {
        if (q.enqueue(std::move(task))) {
            semaphore.signal();
        } else {
            throw InteralException("Schedule task failed!");
        }
    }
    
    bool SingleProducerConsumerQueue::TryDequeue(std::shared_ptr<BackendTask> &task, BackendExecutor* sched_executor) {
        auto res = q.try_dequeue(task);
        return res;
    }
    
    void SingleProducerConsumerQueue::Wait() {
        semaphore.wait();
    }
    
    void SingleProducerConsumerQueue::Signal(int n) {
        semaphore.signal(n);
    }   

} // IMLane
