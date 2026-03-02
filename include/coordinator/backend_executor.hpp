/** -------------------------------------------------------------------------
 * @file include/coordinator/backend_executor.hpp
 * @date 2025-12-08
 * @brief Description of the file
 * -------------------------------------------------------------------------
 */

#ifndef IMLANE_COORDINATOR_BACKEND_EXECUTOR_HPP
#define IMLANE_COORDINATOR_BACKEND_EXECUTOR_HPP

#include <thread>

#include "concurrentqueue/moodycamel/concurrentqueue.h"
#include "concurrentqueue/moodycamel/lightweightsemaphore.h"

#include "common/messages/status_msgs.hpp"

namespace IMLane {

    enum class BackendKind {
        // Proxy backend in separate process
        CPYTHON,

        // Embedded backend in the same process as IMLane Coordinator
        RAY,
    };

    class SchedulingQueue;

    //! Interface for backend executor
    class BackendExecutor {
        public:
            BackendExecutor() = default;
            virtual ~BackendExecutor() = default;
    
            virtual std::string RunTestTask(int pid) = 0;
            virtual void RunExecFuncTask(ExecFuncArgs &args) = 0;
            virtual void RunFinalizeTask() = 0;
            virtual void RunLoadFuncTask(LoadFunctionArgs &args) = 0;
            virtual void RunWaitLaneTask() = 0;
            virtual void RunRestoreLaneTask() = 0;
    
            virtual void Launch(std::unique_ptr<std::thread> thread_p) {};
            virtual void ShutDown() {};
    
            virtual std::string ReceiveStatusMsg() = 0;
    
            virtual std::string GetFullname() = 0;

            BackendKind GetBackendKind() {
                return backend_kind;
            }

        void ExecuteForever(SchedulingQueue &task_queue,
         std::atomic<bool> *marker);

        static void ThreadExecuting(BackendExecutor* executor, 
            SchedulingQueue *task_queue, std::atomic<bool> *marker);

        protected:
            BackendKind backend_kind;
    };

    class BackendTask: std::enable_shared_from_this<BackendTask> {
        public:
            virtual ~BackendTask() = default;
            virtual void Execute() = 0;
            void SetExecutor(BackendExecutor *executor_p) {
                executor = executor_p;
            }
            BackendExecutor * GetExecutor() {
                return executor;
            }
            virtual void OnComplete() {};
        private:
            BackendExecutor *executor;
        };
    
        class TestTask: public BackendTask {
        public:
            std::vector<std::string> results;
            
            TestTask(int pid): pid(pid) {}
            void Execute() override;
    
        private:
            int pid;
        };
    
        class LoadFuncTask: public BackendTask {
        public:
            std::vector<ReturnCode> results;
    
            LoadFuncTask(LoadFunctionArgs args): args(args) {}
    
            void Execute() override;
            void OnComplete() override;
            
        private:
            LoadFunctionArgs args;
        };
    
        struct SchedHint {
            int sched_core;
        };
    
        using TaskQueueType = moodycamel::ConcurrentQueue<std::shared_ptr<BackendTask>>;
        using LightSemType = moodycamel::LightweightSemaphore;
    
        class SchedulingQueue {
        public:
            virtual ~SchedulingQueue() = default;
            virtual void Enqueue(std::shared_ptr<BackendTask> task, SchedHint &hint) = 0;
            virtual bool TryDequeue(std::shared_ptr<BackendTask> &task, BackendExecutor* sched_executor) = 0;
            virtual void Wait() = 0;
            virtual void Signal(int n) = 0;
        };
    
        class SingleProducerConsumerQueue: public SchedulingQueue {
        public:
            void Enqueue(std::shared_ptr<BackendTask> task, SchedHint &hint) override;
            bool TryDequeue(std::shared_ptr<BackendTask> &task, BackendExecutor* sched_executor = nullptr) override;
            void Wait() override;
            void Signal(int n) override;
    
        private:
            TaskQueueType q;
            LightSemType semaphore;
        };

} // IMLane

#endif
