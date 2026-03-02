/** -------------------------------------------------------------------------
 * @file include/coordinator/task_scheduler.hpp
 * @date 2025-05-14
 * @brief Description of the file.
 * -------------------------------------------------------------------------
 */

#ifndef IMLANE_TASK_SCHEDULER_H
#define IMLANE_TASK_SCHEDULER_H

#include <functional>
#include <memory>
#include <thread>
#include <mutex>
#include <atomic>
#include <condition_variable>

#include "coordinator/lane_manager.hpp"
#include "coordinator/backend_executor.hpp"

namespace IMLane {

    struct LaneRsrc;

    class TaskScheduler {
    public:
        explicit TaskScheduler();
        void InitializeCommon();
        void InitializeCoreAware(std::vector<int> &cores);

        void LaunchExecutor(int worker_pid, LaneRsrc &rsrc,
             bool core_binding, int core_id);
        void LaunchRayExecutor(LaneRsrc &rsrc, std::string log_dir);
        
        void ShutDown();

        // Schedule tasks to let backend workers proactively execute,
        // maybe have work stealing.
        void ScheduleTask(std::shared_ptr<BackendTask> task, SchedHint &hint);

        // Schedule tasks to ensure broadcasting to all the backend workers.
        void BroadcastTasks(std::shared_ptr<BackendTask> task);
        BackendExecutor* FindExecutor(std::string &fullname);
        
        void GetFullnames(std::vector<std::string> &fullnames);
        
        int NumExecutors();
        
    private:
        // States of task scheduler.
        bool core_binding;
        bool core_aware;

        // The task queue used for scheduling.
        std::unique_ptr<SchedulingQueue> task_queue;
        // The active background executors of the task scheduler.
        // Mapping from lane full name to the executors.
	    std::unordered_map<std::string, std::unique_ptr<BackendExecutor>> executors;
	    // Markers used by the various threads, 
        // if the markers are set to "false" the thread execution is stopped.
	    std::vector<std::unique_ptr<std::atomic<bool>>> markers;
    };

} // IMLane

#endif