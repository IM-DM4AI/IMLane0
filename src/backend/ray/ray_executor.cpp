/** -------------------------------------------------------------------------
 * @file src/backend/ray/ray_executor.cpp
 * @date 2025-12-08
 * @brief Description of the file
 * -------------------------------------------------------------------------
 */

#include <filesystem>

#include "arrow/python/pyarrow.h"

#include "common/parameter.hpp"
#include "backend/ray/ray_executor.hpp"

namespace IMLane {

    RayExecutor::RayExecutor(std::string fullname, std::string log_dir,
     std::condition_variable *cond, std::mutex *lock):
     fullname(fullname), cond(cond), lock(lock) {
        backend_kind = BackendKind::RAY;
        ready_for_sched.store(true);

        std::filesystem::path log_dir_path(log_dir);
        auto log_filename = fmt::format("ray_executor_{}.log", fullname);
        auto logger_name = fmt::format("RayExecutor/{}", fullname);
        IMLane::IMLogger::AddBasicFileLogger(logger_name, 
        std::filesystem::absolute(log_dir_path).append(log_filename), IMLane::LogLevel::DEBUG);

        logger = IMLogger::GetLoggerByName(logger_name);
   }

   void RayExecutor::Initilization() {
        code_manager = std::make_unique<PyCodeManager>();
        shm_manager = std::make_shared<ManagedSyncRWShm>(fullname);
        
        try {
            shm_manager->Mount();
        } catch (InteralException &ex) {
            G_LOG_WITH_THROW("Fail to mount lane shared memory.", BackendException);
        }

        exchange = std::make_unique<ArrowExchange>(shm_manager);
        {
            py::gil_scoped_acquire acquire;
            sys = py::module_::import("sys");
            ray = py::module_::import("ray");
            imxx = py::module_::import("imxx");
        }
   }

   std::string RayExecutor::RunTestTask(int pid) {
      auto status = StatusMessage<StatusExtraString>();
      status.ret_code = int(ReturnCode::OK);
      {
         py::gil_scoped_acquire acquire;
         status.extra = fmt::format("Ray worker started, version {}",
            ray.attr("_version").attr("version").cast<std::string>());
     
      }
      return status.Serialize();
   }

   void RayExecutor::RunExecFuncTask(ExecFuncArgs &args) {
      ready_for_sched = false;
      auto func_alias = args.func_alias;
      auto itable_name = Parameters::GetExchangeInputTableName(fullname);
      auto otable_name = Parameters::GetExchangeOutputTableName(fullname);
       G_LOG_INFO("Start Execute {} python function.", args.func_alias);
       // wait for dbend write input arrow table in the shm.
       shm_manager->sem_input->wait();

       G_LOG_INFO("{} start Read input data.", args.func_alias);

       auto itable = exchange->ReadTableFromMemory(itable_name);
      std::shared_ptr<arrow::Table> otable = nullptr;
      {
         py::gil_scoped_acquire acquire;

         auto func_o = code_manager->FindByAlias(func_alias);

         if(func_o.has_value()) {
            auto func = func_o.value().func;

            PyObject *py_itable = arrow::py::wrap_table(std::move(itable));
            py::object pybind_itable = py::reinterpret_steal<py::object>(py_itable);
            // perform the ray remote function call
            py::object ray_obj;
            if(IsActorHandle(func)) {
               ray_obj = func.attr("__call__").attr("remote")(pybind_itable);
            } else {
               ray_obj = func.attr("remote")(pybind_itable);
            }
            auto pybind_otable = ray.attr("get")(ray_obj);
            auto otable_temp = arrow::py::unwrap_table(pybind_otable.ptr());
            if(otable_temp.ok()) {
               {
                  py::gil_scoped_release release;
                  otable = otable_temp.ValueOrDie();
                  exchange->WriteTableToMemory(otable, otable_name);
               }
            } else {
                G_LOG_ERROR("Transform Python arrow table to Cpp arrow table failed");
            }
         } else {
            G_LOG_ERROR("Do not find function {}.", func_alias);
            // TODO: what if func is null? need special handle for coordinator.
         }
      }
       
       shm_manager->sem_output->post();

       G_LOG_INFO("End Execute {} python function.", args.func_alias);

   }

   void RayExecutor::RunFinalizeTask() {
      // do nothing.
   }

   void RayExecutor::RunLoadFuncTask(LoadFunctionArgs &args) {
      auto func_kind = PyFunctionKind(args.py_func_kind);

      StatusMessage<StatusExtraString> ret{
         .ret_code = int(ReturnCode::OK),
      };

      {
         py::gil_scoped_acquire acquire;
         // we actually load a "callable" object in python.
         py::object func = py::none();
         py::object func_inst = py::none();
         switch(func_kind) {
            case PyFunctionKind::MODULE: {
                func = PyCodeManager::LoadModuleFunction(args.module_path, args.func_name);
                func_inst = func;
                break;
            }
  
            case PyFunctionKind::SCRIPT: {
                break;
            }
            
            case PyFunctionKind::CLOSURE: {
                break;
            }
  
            default: {
                G_LOG_ERROR("Unsupported python function kind, not (MODULE, SCRIPT, CLOSURE).");
            }
        }

      if(IsCallable(func_inst)) {
         if(IsRemoteFunction(func_inst)||IsActorHandle(func_inst)) {
            // already a ray remote function or actor handle
            code_manager->AddCodeObject(args.func_alias, func_inst);
         } else {
            if(IsFunction(func_inst)) {
               // wrap it as a ray remote function
               auto py_func_dir = std::filesystem::path(args.module_path).parent_path().string();
               auto runtime_env = py::dict();
               auto env_vars = py::dict();
               env_vars["PYTHONPATH"] = py_func_dir;
               runtime_env["env_vars"] = env_vars;
               // func_inst = ray.attr("remote")(py::arg("runtime_env")=runtime_env)(func_inst);
               // code_manager->AddCodeObject(args.func_alias, func_inst);

               // wrap the function as an actor

               if(IsAsyncFunction(func_inst)) {
                  auto async_actor_wrapper = imxx.attr("actor_wrapper").attr("AsyncActorWrapper");
                  auto async_actor_wrapper_remote = ray.attr("remote")(py::arg("runtime_env")=runtime_env)(async_actor_wrapper);
                  auto async_actor_wrapper_instance = async_actor_wrapper_remote.attr("remote")(func_inst);
                  code_manager->AddCodeObject(args.func_alias, async_actor_wrapper_instance);
               } else {
                  auto actor_wrapper = imxx.attr("actor_wrapper").attr("ActorWrapper");
                  auto actor_wrapper_remote = ray.attr("remote")(py::arg("runtime_env")=runtime_env)(actor_wrapper);
                  auto actor_wrapper_instance = actor_wrapper_remote.attr("remote")(func_inst);
                  code_manager->AddCodeObject(args.func_alias, actor_wrapper_instance);
               }
            } else {
               if(IsClass(func_inst)) {
                  // wrap it as a ray actor
                  auto py_func_dir = std::filesystem::path(args.module_path).parent_path().string();
                  auto runtime_env = py::dict();
                  auto env_vars = py::dict();
                  env_vars["PYTHONPATH"] = py_func_dir;
                  runtime_env["env_vars"] = env_vars;
                  auto actor_class = ray.attr("remote")(py::arg("runtime_env")=runtime_env)(func_inst);
                  auto actor_instance = actor_class.attr("remote")();
                  code_manager->AddCodeObject(args.func_alias, actor_instance);
               } else {
                  ret.ret_code = int(ReturnCode::ERROR);
                  ret.extra = "Loaded object is not function or class.";
                  G_LOG_ERROR("{},{},{}", args.module_path, args.func_name, ret.extra);
               }
            }  
         }
      } else {
       ret.ret_code = int(ReturnCode::ERROR);
       ret.extra = "Not a callablae object.";
       G_LOG_ERROR("{},{},{}", args.module_path, args.func_name, ret.extra);   
      }
   }

      auto ret_s = ret.Serialize();
      last_status = ret_s;

      G_LOG_INFO("Register {} python function finish.", args.func_alias);
   }

   void RayExecutor::RunWaitLaneTask() {
        std::unique_lock<std::mutex> u_lock(*lock);
        if(!this->ready_for_sched.load()){
            cond->wait(u_lock, [this] { return this->ready_for_sched.load(); });
        }
    }

   void RayExecutor::RunRestoreLaneTask() {
         ready_for_sched = true;
         cond->notify_one();
   }

   std::string RayExecutor::ReceiveStatusMsg() {
      return last_status;
   }

   std::string RayExecutor::GetFullname() {
      return fullname;
   }

   void RayExecutor::Launch(std::unique_ptr<std::thread> thread_p) {
      driver_thread = std::move(thread_p);
   }

   void RayExecutor::ShutDown() {
      code_manager->Clear();
      driver_thread->join();
   }

   void RayExecutor::RayInitilization(std::string runtime_dir, std::string ray_log_dir) {

   }

} // IMLane