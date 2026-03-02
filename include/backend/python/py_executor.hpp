/** -------------------------------------------------------------------------
 * @file include/backend/python/py_executor.hpp
 * @date 2025-03-03
 * @brief Description of the file
 * -------------------------------------------------------------------------
 */

#ifndef IMLANE_PY_EXECUTOR
#define IMLANE_PY_EXECUTOR

#include <memory>

#include "pybind11/pybind11.h"
#include "pybind11/embed.h"
#include "arrow/python/pyarrow.h"
#include "boost/interprocess/ipc/message_queue.hpp"

#include "common/messages/task_msgs.hpp"
#include "common/messages/status_msgs.hpp"
#include "common/messages/enums.hpp"

#include "common/shm/arrow_cpp_exchange.hpp"
#include "common/macro.hpp"
#include "common/parameter.hpp"
#include "common/logger.hpp"

#include "backend/py_code_manager.hpp"

namespace py = pybind11;
namespace ipc = boost::interprocess;

namespace IMLane {

    // a singleton class for executing python functions
    class PyExecutor {
    public:
        explicit PyExecutor():is_healthy(true) {};
        ~PyExecutor();
        static std::unique_ptr<PyExecutor>& GetOrCreateInstance();
        void Initilization(std::string worker_id, int parent_pid);
        bool ExecuteTasks();
        void ExecuteFunction(ExecFuncArgs &args);

        bool CheckHealthy() {
            return is_healthy;
        }

        // python function loading interfaces
        py::object LoadModuleFunction(std::string &module_path, std::string &func_obj_name);
        py::object LoadScriptFunction();
        py::object LoadClosureFunction();

        // main entry of python function loading
        void LoadFunction(LoadFunctionArgs &args);

        // test task
        void Test(int pid);

        // the global singleton logger
        static std::unique_ptr<IMLogger> logger_instance;
        
    private:
        TaskMessage<> ReceiveTaskMsg();
        void SendStatusMsg(std::string &msg_s);
        
    private:
        static std::unique_ptr<PyExecutor> executor_instance;

        std::unique_ptr<ipc::message_queue> to_coord_mq;
        std::unique_ptr<ipc::message_queue> from_coord_mq;
        int this_pid;
        int parent_pid;
        std::string fullname;
        bool is_healthy;

        // Python context related atrributes
        std::string python_version;
        py::object sys;
        py::object asyncio;
        py::object imxx;

        std::unique_ptr<PyCodeManager> code_manager;
        std::shared_ptr<ManagedSyncRWShm> shm_manager;
        std::unique_ptr<ArrowExchange> exchange;

    };

} // IMLane

#endif