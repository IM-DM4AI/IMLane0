/** -------------------------------------------------------------------------
 * @file src/coordinator/task_scheduler.cpp
 * @date 2025-05-14
 * @brief Description of the file
 * -------------------------------------------------------------------------
 */

#include <signal.h>

#include "coordinator/task_scheduler.hpp"
#include "backend/ray/ray_executor.hpp"
#include "coordinator/proxy_executor.hpp"
#include "common/exception.hpp"

namespace IMLane {

    TaskScheduler::TaskScheduler(): core_binding(false), core_aware(false) {}

    void TaskScheduler::InitializeCommon() {
        task_queue = std::make_unique<SingleProducerConsumerQueue>();
    }

    void TaskScheduler::InitializeCoreAware(std::vector<int> &cores) {
        core_binding = true;
        core_aware = true;
        task_queue = std::make_unique<CoreAwareSchedulingQueue>(cores);
    }

    void TaskScheduler::LaunchExecutor(int worker_pid,
     LaneRsrc &rsrc, bool core_binding, int core_id) {
        auto executor = std::make_unique<ProxyExecutor>(
         worker_pid, rsrc.fullname, &rsrc.cond, &rsrc.lock, 
         rsrc.to_executor_mq, rsrc.from_executor_mq
        );

        if (core_binding) {
            executor->SetCoreBinding(core_id);
        }

        auto marker = std::unique_ptr<std::atomic<bool>>(new std::atomic<bool>(true));
		std::unique_ptr<std::thread> worker_thread;
        try {
            worker_thread = std::make_unique<std::thread>(
            ProxyExecutor::ThreadExecuting, executor.get(), task_queue.get(), marker.get());

        } catch (std::exception &ex) {
            throw InteralException(ex.what());
        }

        executor->Launch(std::move(worker_thread));

        executors.insert({rsrc.fullname, std::move(executor)});
        markers.push_back(std::move(marker));

    }

    void TaskScheduler::LaunchRayExecutor(LaneRsrc &rsrc, std::string log_dir) {
        auto executor = std::make_unique<RayExecutor>(
            rsrc.fullname, log_dir, &rsrc.cond, &rsrc.lock
        );
        executor->Initilization();
        auto marker = std::unique_ptr<std::atomic<bool>>(new std::atomic<bool>(true));
        std::unique_ptr<std::thread> driver_thread;
        try {
            driver_thread = std::make_unique<std::thread>(
            RayExecutor::ThreadExecuting, executor.get(), task_queue.get(), marker.get());

        } catch (std::exception &ex) {
            throw InteralException(ex.what());
        }
        executor->Launch(std::move(driver_thread));
        
        executors.insert({rsrc.fullname, std::move(executor)});
        markers.push_back(std::move(marker));
    }

    BackendExecutor* TaskScheduler::FindExecutor(std::string &fullname) {
        auto executor = executors.find(fullname);
        if (executor == executors.end()) {
            return nullptr;
        }
        
        return executor->second.get();
    }

    void TaskScheduler::GetFullnames(std::vector<std::string> &fullnames) {
        for(auto &[key, _]: executors) {
            fullnames.push_back(key);
        }
    }

    int TaskScheduler::NumExecutors() {
        return executors.size();
    }

    void TaskScheduler::ShutDown() {
        if (!executors.empty()) {
            // TODO: Shutdown backend executor.
            for (int i = 0; i < executors.size(); i++) {
                *markers[i] = false;
            }            
            task_queue->Signal(executors.size());
            for (auto &[_, elem]: executors) {
                elem->RunRestoreLaneTask();
                elem->ShutDown();
                if (IsProxyExecutor(elem.get())) {
                    auto proxy_executor = static_cast<ProxyExecutor*>(elem.get());
                    if (proxy_executor->CheckHealthy()) {
                        proxy_executor->RunFinalizeTask();
                    } else {
                        kill(proxy_executor->GetWorkerPid(), SIGTERM);
                    }
                }
            }

            executors.clear();
            markers.clear();

            // sleep for a while to make sure everything has already shut down.
            std::this_thread::sleep_for(std::chrono::milliseconds(100));
        }
    }
    
    void TaskScheduler::ScheduleTask(std::shared_ptr<BackendTask> task, SchedHint &hint) {
        task_queue->Enqueue(std::move(task), hint);
        // need to perform the notify all semantics.
        task_queue->Signal(executors.size());
    }

    void TaskScheduler::BroadcastTasks(std::shared_ptr<BackendTask> task) {
        for (auto &[_, executor]: executors) {
            task->SetExecutor(executor.get());
            task->Execute();
        }

        for (auto &[_, executor]: executors) {
            task->SetExecutor(executor.get());
            task->OnComplete();
        }
    }
    
} // IMLane