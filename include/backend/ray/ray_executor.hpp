/** -------------------------------------------------------------------------
 * @file include/backend/ray/ray_executor.hpp
 * @date 2025-12-08
 * @brief Description of the file
 * -------------------------------------------------------------------------
 */

#ifndef IMLANE_RAY_EXECUTOR_H
#define IMLANE_RAY_EXECUTOR_H

#include <string>

#include "pybind11/pybind11.h"

#include "common/logger.hpp"
#include "common/macro.hpp"

#include "coordinator/backend_executor.hpp"

#include "common/shm/managed_sync_rw_shm.hpp"
#include "common/shm/arrow_cpp_exchange.hpp"
#include "backend/py_code_manager.hpp"

namespace py = pybind11;

namespace IMLane {
    
    class IMLANE_EXPORT RayExecutor: public BackendExecutor {
    public:
        RayExecutor(std::string fullname, std::string log_dir,
        std::condition_variable *cond, std::mutex *lock);

        void Initilization();

        std::string RunTestTask(int pid) override;
        void RunExecFuncTask(ExecFuncArgs &args) override;
        void RunFinalizeTask() override;
        void RunLoadFuncTask(LoadFunctionArgs &args) override;
        void RunWaitLaneTask() override;
        void RunRestoreLaneTask() override;

        std::string ReceiveStatusMsg() override;

        std::string GetFullname() override;

        void Launch(std::unique_ptr<std::thread> thread_p) override;
        void ShutDown() override;

        static void RayInitilization(std::string runtime_dir, std::string ray_log_dir);

    private:
        // Lane full name.
        std::string fullname;
        std::unique_ptr<std::thread> driver_thread;

        // Cond variable for driver thread sync.
        std::condition_variable *cond;
        std::mutex *lock;
        std::atomic<bool> ready_for_sched;

        std::unique_ptr<IMLogger> logger;
        
        std::unique_ptr<PyCodeManager> code_manager;
        std::shared_ptr<ManagedSyncRWShm> shm_manager;
        std::unique_ptr<ArrowExchange> exchange;

        std::string last_status;

    private:
        py::object sys;
        py::object ray;
        py::object imxx;

    };

} // IMLane

#endif