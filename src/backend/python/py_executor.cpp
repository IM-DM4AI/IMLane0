/** -------------------------------------------------------------------------
 * @file src/backend/python/py_executor.cpp
 * @date 2025-03-03
 * @brief Description of the file
 * -------------------------------------------------------------------------
 */

#include <memory>
#include <iostream>
#include <filesystem>
#include <unistd.h>

#include "backend/python/py_executor.hpp"

#include "common/shm/managed_sync_rw_shm.hpp"
#include "common/parameter.hpp"
#include "common/exception.hpp"

namespace IMLane {

    namespace fs = std::filesystem;

    std::unique_ptr<PyExecutor> PyExecutor::executor_instance;
    std::unique_ptr<IMLogger> PyExecutor::logger_instance;

    PyExecutor::~PyExecutor() {
        logger_instance->Flush();
    }

    std::unique_ptr<PyExecutor>& PyExecutor::GetOrCreateInstance() {
        if (PyExecutor::executor_instance.get() == nullptr) {
            PyExecutor::executor_instance = std::make_unique<PyExecutor>();
        }

        return PyExecutor::executor_instance;
    }

    void PyExecutor::Initilization(std::string worker_id, int parent_pid) {
        auto fullname = worker_id;
        auto to_executor_qname = Parameters::GetLaneToQueuename(fullname);
        auto from_executor_qname = Parameters::GetLaneFromQueuename(fullname);

        this->fullname = fullname;
        this->parent_pid = parent_pid;
        this->this_pid = getpid();

        code_manager = std::make_unique<PyCodeManager>();

        shm_manager = std::make_shared<ManagedSyncRWShm>(fullname);

        try {
            shm_manager->Mount();
        } catch (InteralException &ex) {
            PY_LOG_WITH_THROW("Fail to mount lane shared memory.", BackendException);
        }

        exchange = std::make_unique<ArrowExchange>(shm_manager);

        if (PyExecutor::logger_instance.get() == nullptr) {
            PyExecutor::logger_instance = IMLogger::GetLoggerByName("PyExecutor");
        }

        PY_LOG_INFO("Mount {}, {}, {}", fullname, Parameters::GetLaneInputSemname(fullname), Parameters::GetLaneOutputSemname(fullname));

        sys = py::module_::import("sys");
        python_version = sys.attr("version").cast<std::string>();
        PY_LOG_INFO("Initilize PyExecutor with Python version: {}",fullname, python_version);

        imxx = py::module_::import("imxx");
        asyncio = py::module_::import("asyncio");

        try {
            to_coord_mq = std::make_unique<ipc::message_queue>(ipc::open_only, 
                from_executor_qname.c_str());
            
            from_coord_mq = std::make_unique<ipc::message_queue>(ipc::open_only, 
                to_executor_qname.c_str());
        } catch (const ipc::interprocess_exception &e) {
            is_healthy = false;
            PY_LOG_WITH_THROW("Fail to open message queue between backend and coordinator.", BackendException);
        }

        if (to_coord_mq.get() == nullptr || from_coord_mq.get() == nullptr) {
            is_healthy = false;
            PY_LOG_WITH_THROW("Fail to open message queue between backend and coordinator.", BackendException);
        }
    }

    TaskMessage<> PyExecutor::ReceiveTaskMsg() {
        char buffer[MAX_MSG_SIZE];
        size_t recvd_size;
        unsigned int priority;

        try {
            from_coord_mq->receive(buffer,
                sizeof(buffer), recvd_size, priority);
   
        } catch(const ipc::interprocess_exception &e) {
            is_healthy = false;
            PY_LOG_WITH_THROW("Fail to receive task message from coordinator.", BackendException);
        }

        std::string rmsg_s(buffer, recvd_size);

        return TaskMessage<>::Deserialize(rmsg_s);
    }

    void PyExecutor::SendStatusMsg(std::string &msg_s) {
        try {
            to_coord_mq->send(msg_s.data(), msg_s.size(), 0);
        } catch(const ipc::interprocess_exception &e) {
            is_healthy = false;
            PY_LOG_WITH_THROW("Fail to send status message to coordinator.", BackendException);
        }
    }

    py::object PyExecutor::LoadScriptFunction() {
        return py::none();
    }

    py::object PyExecutor::LoadClosureFunction() {
        return py::none();
    }

    py::object PyExecutor::LoadModuleFunction(std::string &module_path,
         std::string &func_obj_name) {
        py::object func = py::none();
        py::object func_inst = py::none();
        try {
            func = PyCodeManager::LoadModuleFunction(module_path, func_obj_name);
            
            if(IsFunction(func)) {
                func_inst = func;
            } else {
                if(IsClass(func)) {
                    func_inst = func();
                    if (IsIMModule(func_inst) || IsAsyncIMModule(func_inst)) {
                        // legal IMModule class instance
                    } else {
                        PY_LOG_ERROR("{} in {} not a legal IMModule type",
                         func_obj_name, module_path);
                    }
                } else {
                    PY_LOG_ERROR("{} in {} not a legal function type",
                     func_obj_name, module_path);
                }
            }
        } catch(const InteralException &ex) {
            PY_LOG_ERROR(ex.what());
        }
        return func;
    }

    void PyExecutor::LoadFunction(LoadFunctionArgs &args) {
        py::object func = py::none();
        auto func_kind = PyFunctionKind(args.py_func_kind);
        // we actually load a "callable" object in python.
        switch(func_kind) {
            case PyFunctionKind::MODULE: {
                func = LoadModuleFunction(args.module_path, args.func_name);
                break;
            }

            case PyFunctionKind::SCRIPT: {
                break;
            }
            
            case PyFunctionKind::CLOSURE: {
                break;
            }

            default: {
                PY_LOG_ERROR("Unsupported python function kind, not (MODULE, SCRIPT, CLOSURE).");
            }
        }

        StatusMessage<StatusExtraString> ret{
            .ret_code = int(ReturnCode::OK),
        };

        if(IsCallable(func)) {
            code_manager->AddCodeObject(args.func_alias, func);
        } else {
         ret.ret_code = int(ReturnCode::ERROR);
         ret.extra = "Not a callablae object.";
         PY_LOG_ERROR("{},{},{}", args.module_path, args.func_name, ret.extra);   
        }

        auto ret_s = ret.Serialize();
        SendStatusMsg(ret_s);

        PY_LOG_INFO("Register {} python function finish.", args.func_alias);
    }

    void PyExecutor::ExecuteFunction(ExecFuncArgs &args) {
        auto func_alias = args.func_alias;
        auto itable_name = Parameters::GetExchangeInputTableName(fullname);
        auto otable_name = Parameters::GetExchangeOutputTableName(fullname);

        auto func_o = code_manager->FindByAlias(func_alias);
        if(func_o.has_value()) {
            PY_LOG_INFO("Start Execute {} python function.", args.func_alias);
            auto func_obj = func_o.value();
            auto func = func_obj.func;

            // wait for dbend write input arrow table in the shm.
            shm_manager->sem_input->wait();

            PY_LOG_INFO("{} start Read input data.", args.func_alias);

            auto itable = exchange->ReadTableFromMemory(itable_name);
            PyObject *py_itable = arrow::py::wrap_table(std::move(itable));
            py::object pybind_itable = py::reinterpret_steal<py::object>(py_itable);

            py::object pybind_otable = py::none();
            if(func_obj.is_async) {
                PY_LOG_INFO("{} is an async function, get event loop.", args.func_alias);
                py::object loop = asyncio.attr("get_event_loop")();
                if (IsIMUDF(func)) {
                    py::object wrapped_func = func.attr("wrapped_func");
                    func = wrapped_func;
                }
                pybind_otable = loop.attr("run_until_complete")(func(pybind_itable));
            } else {
                // perform the python function call
                pybind_otable = func(pybind_itable);
            }

            // write the output table to shm
            auto otable_temp = arrow::py::unwrap_table(pybind_otable.ptr());
            if(otable_temp.ok()) {
                auto otable = otable_temp.ValueOrDie();
                exchange->WriteTableToMemory(otable, otable_name);
            } else {
                PY_LOG_ERROR("Transform Python arrow table to Cpp arrow table failed");
            }
            
            shm_manager->sem_output->post();

            PY_LOG_INFO("End Execute {} python function.", args.func_alias);

        } else {
            PY_LOG_ERROR("Do not find function {}.", func_alias);
            // TODO: what if func is null? need special handle for coordinator.
        }
    }

    void PyExecutor::Test(int pid) {
        if(pid==parent_pid) {
                    
            StatusMessage<StatusExtraString> ret{
                .ret_code = int(ReturnCode::OK),
                .extra = python_version
            };

            auto ret_s = ret.Serialize();
            SendStatusMsg(ret_s);

        } else {
            StatusMessage<StatusExtraString> ret{
                .ret_code = int(ReturnCode::ERROR),
                .extra = "Parent pid does not match."
            };

            auto ret_s = ret.Serialize();
            SendStatusMsg(ret_s);

            PY_LOG_WITH_THROW("Parent pid does not match.", BackendException);
            is_healthy = false;
        }
    }

    bool PyExecutor::ExecuteTasks() {
        {
            // release the GIL when waiting for IPC messages
            // without this line, the other threads in the user's
            // Python model cannot make progress if they give up GIL.
            py::gil_scoped_release release;
        }
        
        auto task_msg = ReceiveTaskMsg();
        auto task_kind = task_msg.GetExecutorTaskKind();
        switch (task_kind) {

            case ExecutorTaskKind::Test: {
                auto test_msg = task_msg.Extract<TestMsg>();
                auto pid = test_msg.pid;
                Test(pid);
                break;
            }

            case ExecutorTaskKind::LOAD_FUNCTION: {
                // load the function callable pyobject into the PyCodeManager.
                auto load_func_args = task_msg.Extract<LoadFunctionArgs>();
                LoadFunction(load_func_args);
                break;
            }

            case ExecutorTaskKind::EXEC_FUNCTION: {
                // obtain and execute the callable object.
                auto exec_func_args = task_msg.Extract<ExecFuncArgs>();
                ExecuteFunction(exec_func_args);
                break;
            }

            case ExecutorTaskKind::EXEC_EXTENSION: {
                // execute tasks calling custom exetensions like "dycacher"
                break;
            }

            case ExecutorTaskKind::FINALIZE: {
                // get shutdown message from the parent process
                PY_LOG_INFO("Executor successfully finalize.");
                return false;
            }

            default: {
                PY_LOG_ERROR("Unsupported backend task.");
            }
        }
        return true;
    }

} // IMLane
