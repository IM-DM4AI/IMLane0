/** -------------------------------------------------------------------------
 * @file include/coordinator/coordinator.hpp
 * @date 2025-03-07
 * @brief Description of the file
 * -------------------------------------------------------------------------
 */

#ifndef IMLane_COORDINATOR_H
#define IMLane_COORDINATOR_H

#include <memory>
#include <string>
#include <unordered_map>
#include <filesystem>
#include <unistd.h>
#include <unordered_map>

#include "coordinator/task_scheduler.hpp"
#include "coordinator/gateway_server.hpp"
#include "coordinator/func_manager.hpp"
#include "coordinator/lane_manager.hpp"
#include "coordinator/directory_layout.hpp"

#include "common/parameter.hpp"
#include "common/messages/dbend_msgs.hpp"
#include "common/messages/enums.hpp"
#include "common/config.hpp"
#include "common/logger.hpp"

namespace fs = std::filesystem;

#ifdef PY_EXECUTOR_NAME
static const std::string py_executor_name = PY_EXECUTOR_NAME;
#else
static_assert(false, "PY_EXECUTOR_NAME is not defined");
#endif

namespace IMLane {

    static std::unordered_map<std::string, BackendKind> backend_tbl {
        {"cpython", BackendKind::CPYTHON},
        {"ray", BackendKind::RAY},
    };

    int StartExecutorProcess(std::string& executable, int parent_id, std::string fullname);
    std::string GetIMLaneMainPath();

    class LaneSchedRoundTask: public BackendTask {
    public:
        LaneSchedRoundTask(SchedLaneArgs args, uint64_t rid, GatewayHandler *handler):
        rid(rid), args(args), handler(handler) {}

        void Execute() override;
        void OnComplete() override;

    private:
        GatewayHandler *handler;
        SchedLaneArgs args;
        uint64_t rid;
    };

    class LaneExecFuncTask: public BackendTask {
        public:
            LaneExecFuncTask(SchedLaneArgs args, uint64_t rid, GatewayHandler *handler):
            rid(rid), args(args), handler(handler) {}
    
            void Execute() override;
            void OnComplete() override;
    
        private:
            GatewayHandler *handler;
            SchedLaneArgs args;
            uint64_t rid;
    };

    class Coordinator {
    public:
        Coordinator();
        Coordinator(IMConfig config);

        ~Coordinator();

        // Main entry point for coordinator launch.
        void StartMain();

        // Shuntdown the coordinator gracefully.
        void Shutdown();

        // Run a small test routine 
        // to check the initilization state.
        void RunASamllRound();

    private:
        void HandleLoadFunction(DBEndMessage<> &load_msg, GatewayHandler& handler);
        void HandleSchedLaneRound(DBEndMessage<> &sched_msg, GatewayHandler& handler);
        void HandleExecFunction(DBEndMessage<> &sched_msg, GatewayHandler& handler);
        void HandleRestoreLane(DBEndMessage<> &restore_msg, GatewayHandler& handler);
        void HandleTestConnect(DBEndMessage<> &test_msg, GatewayHandler& handler);
        void HandleAquireFullnames(DBEndMessage<> &name_msg, GatewayHandler& handler); 
        
        void LaunchExecutors(TaskScheduler* scheduler, int n_executors, std::string runtime);

        // Different backend executor launchers.
        void LaunchPyExecutors(TaskScheduler* scheduler, int n_executors);

        void LauchRayEnvironment();
        void LaunchRayExecutors(TaskScheduler* scheduler, int n_executors);

        // Default TaskScheduler for scheduling DB submitted function
        // execution tasks.
        std::unique_ptr<TaskScheduler> task_scheduler;

        // Standalone TaskSchedulers with specific configurations (e.g. instances).
        // Function alias -> TaskScheduler mapping.
        std::unordered_map<std::string, std::unique_ptr<TaskScheduler>> standalone_schedulers;

        // GatewayServer for accept coordination messages between DB and 
        // IMLane system.
        std::unique_ptr<GatewayServer> gateway_server;
        std::shared_ptr<RouteTableType> route_table;

        // LaneManager for managing the shared memory of data
        // exchange between DB and Backend Executor.
        std::unique_ptr<LaneManager> lane_manager;

        // FuncManager for managing generic function metadata.
        std::unique_ptr<FuncManager> func_meta;

        // IMConfig for runtime configurations.
        IMConfig sys_config;

        // IMLane data store directory layout manager.
        std::unique_ptr<DirectoryLayout> dir_layout;

        std::unique_ptr<IMLogger> logger;
    };

} // IMLane

#endif