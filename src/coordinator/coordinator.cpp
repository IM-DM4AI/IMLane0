/** -------------------------------------------------------------------------
 * @file src/coordinator/coordinator.cpp
 * @date 2025-02-24
 * @brief Description of the file
 * -------------------------------------------------------------------------
 */

#include <thread>
#include <iostream>
#include <functional>
#include <fstream>
#include <sstream>
#include <string>
#include <algorithm>
#include <unordered_set>

#include "pybind11/pybind11.h"
#include "pybind11/embed.h"

#include "coordinator/coordinator.hpp"
#include "backend/py_code_manager.hpp"
#include "common/config.hpp"
#include "common/exception.hpp"
#include "common/macro.hpp"

namespace py = pybind11;

namespace IMLane {

    bool IsExecutable(const fs::path& p) {
        struct stat st;
        if (stat(p.c_str(), &st) < 0) {
            return false;
        }
        return (st.st_mode & S_IXUSR) || (st.st_mode & S_IXGRP) || (st.st_mode & S_IXOTH);
    }

    int StartExecutorProcess(std::string& executable, ExecutorOptions &options) {
        if ((!fs::exists(executable)) || 
        (!fs::is_regular_file(executable)) ||
        (!IsExecutable(executable))) {
            return -1;
        }
        auto executor_name = fs::path(executable).filename().string();
        int result = fork();
        if (result == 0) {
           // fork success, in child process
           // we launch the backend function executor   
           int ret = execl(executable.c_str(), executor_name.c_str(),
           "--parent_pid", std::to_string(options.parent_pid).c_str(),
           "--executor_id", options.executor_id.c_str(),
           "--log_dir", options.log_dir.c_str(),
            options.core_binding? "--core_binding": "" ,
           "--target_core", std::to_string(options.target_core).c_str(),
           nullptr);
   
           // emit an abort if codes reach here
           abort();
           return -1;
       }
       return result;
   }
   
   std::string GetIMLaneMainPath() {
        char path[PATH_MAX];
        ssize_t count = readlink("/proc/self/exe", path, PATH_MAX);
        if (count == -1) {
                // throw an exception if failed
                throw CoordException("Fail to obtain imlane executable path");
        }

        path[count] = '\0';
        return std::string(path);
   }

   struct CPUInfo {
        int id;
        std::string model;
        double frequency; // GHz
        bool online;
    };

    int GetCPUCount() {
        // return all available cpu cores
        return sysconf(_SC_NPROCESSORS_ONLN);
    }

    std::unordered_set<int> ParseAvailableCPUs() {
        std::unordered_set<int> cpu_set;
    
        std::ifstream file("/sys/fs/cgroup/cpuset/cpuset.cpus");
        if (!file.is_open()) {
            return cpu_set;
        }
        
        std::string line;
        if (std::getline(file, line)) {
            std::stringstream ss(line);
            std::string token;
            
            while (std::getline(ss, token, ',')) {
                size_t dash_pos = token.find('-');
                if (dash_pos != std::string::npos) {
                    int start = std::stoi(token.substr(0, dash_pos));
                    int end = std::stoi(token.substr(dash_pos + 1));
                    
                    for (int i = start; i <= end; i++) {
                        cpu_set.insert(i);
                    }
                } else {
                    cpu_set.insert(std::stoi(token));
                }
            }
        }
        
        return cpu_set;
    }

    std::vector<CPUInfo> GetCPUInfo() {
        std::vector<CPUInfo> cpus;
        std::ifstream file("/proc/cpuinfo");
        std::string line;
        
        CPUInfo current_cpu;
        bool in_processor = false;
        
        while (std::getline(file, line)) {
            if (line.find("processor") != std::string::npos) {
                if (in_processor) {
                    cpus.push_back(current_cpu);
                    current_cpu = CPUInfo();
                }
                in_processor = true;
                size_t pos = line.find(":");
                if (pos != std::string::npos) {
                    current_cpu.id = std::stoi(line.substr(pos + 1));
                }
            } else if (line.find("model name") != std::string::npos) {
                size_t pos = line.find(":");
                if (pos != std::string::npos) {
                    current_cpu.model = line.substr(pos + 2); // +2 to skip space
                }
            } else if (line.find("cpu MHz") != std::string::npos) {
                size_t pos = line.find(":");
                if (pos != std::string::npos) {
                    current_cpu.frequency = std::stod(line.substr(pos + 2)) / 1000.0;
                }
            } else if (line.empty() && in_processor) {
                cpus.push_back(current_cpu);
                current_cpu = CPUInfo();
                in_processor = false;
            }
        }
        
        if (in_processor) {
            cpus.push_back(current_cpu);
        }
        
        // check if cpu is online
        for (auto& cpu : cpus) {
            std::string online_path = "/sys/devices/system/cpu/cpu" + 
                                     std::to_string(cpu.id) + "/online";
            std::ifstream online_file(online_path);
            if (online_file.is_open()) {
                std::string status;
                online_file >> status;
                cpu.online = (status == "1");
            } else {
                cpu.online = true;
            }
        }
        
        return cpus;
    }

   void LaneSchedRoundTask::Execute() {
        auto executor_p = GetExecutor();

        // return scheduled lane fullname to dbend.
        StatusMessage<StatusSchedLane> res{
            .ret_code = int(ReturnCode::OK),
            .req_id = rid,
            .extra = StatusSchedLane{
                .fullname=executor_p->GetFullname()
            }
        };
        auto res_s = res.Serialize();
        handler->AsyncSendResponse(rid, res_s);
    }

    void LaneSchedRoundTask::OnComplete() {
        // wait for lane restore condition from dbend.
        auto executor_p = GetExecutor();
        executor_p->RunWaitLaneTask();
   }

   void LaneExecFuncTask::Execute() {
        auto executor_p = GetExecutor();

        // return scheduled lane fullname to dbend.
        StatusMessage<StatusSchedLane> res{
            .ret_code = int(ReturnCode::OK),
            .req_id = rid,
            .extra = StatusSchedLane{
                .fullname=executor_p->GetFullname()
            }
        };
        auto res_s = res.Serialize();
        handler->AsyncSendResponse(rid, res_s);

        // send exec func message to the backend executor.
        executor_p->RunExecFuncTask(args.func);
   }

   void LaneExecFuncTask::OnComplete() {
        // wait for lane restore condition from dbend.
        auto executor_p = GetExecutor();
        executor_p->RunWaitLaneTask();
   }

    Coordinator::Coordinator(IMConfig config) {
        sys_config = config;
        py::initialize_interpreter();
        task_scheduler = std::make_unique<TaskScheduler>();
        func_meta = std::make_unique<FuncManager>();
        lane_manager = std::make_unique<LaneManager>();
        route_table = std::make_shared<std::unordered_map<DBEndRequestKind, HFuncType>>();
        gateway_server = std::make_unique<GatewayServer>();
        dir_layout = std::make_unique<DirectoryLayout>(config.working_dir);
    }

    Coordinator::Coordinator(): Coordinator(GetConfigTemplate()) {};

    void Coordinator::StartMain() {

        // check or build working root dir and its structure
        if(!dir_layout->CheckIntegrity()) {
            // rebuild the layout
            dir_layout->CreateLayout();
        }

        // start the logger first
        IMLogger::AddDualLogger("IMLane", 
            fs::path(dir_layout->GetLogDirectory())/"main_log.log", LogLevel::DEBUG);
        logger = IMLogger::GetLoggerByName("IMLane");

        // launch default pool of backend executors
        if (sys_config.runtime == "ray") {
            LauchRayEnvironment();
        }
        LaunchExecutors(task_scheduler.get(), sys_config.n_executors, sys_config.runtime);

        // run a small round for testing the status of executors
        RunASamllRound();

        // register handle functions to route_table for gateway dispatch
        route_table->insert({
            DBEndRequestKind::LoadFunction,
            std::bind(&Coordinator::HandleLoadFunction, this, std::placeholders::_1, std::placeholders::_2)
        });
        route_table->insert({
            DBEndRequestKind::SchedLaneRound, 
            std::bind(&Coordinator::HandleSchedLaneRound, this, std::placeholders::_1, std::placeholders::_2)
        });
        route_table->insert({
            DBEndRequestKind::SchedLane, 
            std::bind(&Coordinator::HandleExecFunction, this, std::placeholders::_1, std::placeholders::_2)
        });
        route_table->insert({
            DBEndRequestKind::RestoreLane, 
            std::bind(&Coordinator::HandleRestoreLane, this, std::placeholders::_1, std::placeholders::_2)
        });
        route_table->insert({
            DBEndRequestKind::TestConnect, 
            std::bind(&Coordinator::HandleTestConnect, this, std::placeholders::_1, std::placeholders::_2)
        });
        route_table->insert({
            DBEndRequestKind::AcquireFullnames, 
            std::bind(&Coordinator::HandleAquireFullnames, this, std::placeholders::_1, std::placeholders::_2)
        });

        gateway_server->SetRouteTable(route_table);
        {
            py::gil_scoped_release release;
            gateway_server->Serve("0.0.0.0", sys_config.gateway_port);
        }
    }

    Coordinator::~Coordinator() {
        Shutdown();
    }

    void Coordinator::Shutdown() {
        task_scheduler->ShutDown();
        for (auto &pair: standalone_schedulers) {
            auto scheduler = pair.second.get();
            scheduler->ShutDown();
        }
        lane_manager->FreeAllRsrc();
        {
            py::gil_scoped_acquire acquire;
            py::module_ ray = py::module_::import("ray");
            ray.attr("shutdown")();
        }
        G_LOG_INFO("Coorinator shutdown.");
    }

    void Coordinator::LaunchExecutors(TaskScheduler* scheduler, int n_executors, std::string runtime) {

        switch(backend_tbl[runtime]) {
            case BackendKind::CPYTHON: {
                LaunchPyExecutors(scheduler, n_executors);
                break;
            }
            case BackendKind::RAY: {
                LaunchRayExecutors(scheduler, n_executors);
                break;
            }
            default: {
                G_LOG_WITH_THROW("Unsupported runtime: {}", UnsupportedException, runtime);
            }
        }

        // sleep for a while to make sure everything has already set up.
        std::this_thread::sleep_for(std::chrono::milliseconds(100));
    }

    void Coordinator::LaunchPyExecutors(TaskScheduler* scheduler, int n_executors) {
        auto imlane_path = fs::path(GetIMLaneMainPath());
        auto imlane_dir = imlane_path.parent_path();
        int pid = getpid();

        auto executor_path = imlane_dir.append("backend");
        executor_path = executor_path.append(py_executor_name);

        // collect CPU info in case to perform core binding
        auto cpu_infos = GetCPUInfo();
        auto available_cpus = ParseAvailableCPUs();

        std::vector<int> target_cpus;
        for (const auto& cpu : cpu_infos) {
            if (cpu.online && available_cpus.find(cpu.id)!=available_cpus.end()) {
                target_cpus.push_back(cpu.id);
            }
        }

        // check wheather turn on the core aware scheduling
        if (sys_config.core_binding && sys_config.core_aware) {
            scheduler->InitializeCoreAware(target_cpus);
        } else {
            scheduler->InitializeCommon();
        }

        for(int i = 0; i < n_executors; i++) {
            auto exec_path = executor_path.string();
            LaneRsrc *lane = nullptr;

            try {
                lane = lane_manager->AllocRsrc(Parameters::default_shm_capacity);
            } catch (InteralException &ex) {
                lane_manager->FreeAllRsrc();
                scheduler->ShutDown();
                G_LOG_WITH_THROW("Fail to allocate lane resource in creating new executor process.",
                 CoordException);
            }

            ExecutorOptions options = ExecutorOptions::GetTemplate();
            options.parent_pid = pid;
            options.executor_id = lane->fullname;
            options.log_dir = dir_layout->GetLogDirectory();
            options.core_binding = sys_config.core_binding;

            if (sys_config.core_binding) {
                options.target_core = target_cpus[i%target_cpus.size()];
            }

            int ret = StartExecutorProcess(exec_path, options);
            if (ret == -1) {
                lane_manager->FreeAllRsrc();
                scheduler->ShutDown();
                // throw an exception if any worker fails to start,
                // and shutdown already started workers
                G_LOG_WITH_THROW("Fail to create new executor process.", CoordException);
            }
            scheduler->LaunchExecutor(ret, *lane, options.core_binding, options.target_core);
            G_LOG_INFO("Successfully create worker {} with pid {}", lane->fullname, ret);
        }
    }

    void Coordinator::LauchRayEnvironment() {
        py::gil_scoped_acquire acquire;
        G_LOG_DEBUG("ray address: {}", sys_config.ray_driver_options.address);
        auto ray_options = sys_config.ray_driver_options;
        std::string py_func_dir = dir_layout->GetPyFuncDirectory();
        py::module_ sys = py::module_::import("sys");
        sys.attr("path").attr("insert")(0, py_func_dir);
        py::module_ ray = py::module_::import("ray");
        auto runtime_env = py::dict();
        auto env_vars = py::dict();
        env_vars["PYTHONPATH"] = py_func_dir;
        runtime_env["env_vars"] = env_vars;
        ray.attr("init")(
            py::arg("address")=ray_options.address,
            py::arg("log_to_driver")=ray_options.log_to_driver,
            py::arg("logging_level")=ray_options.logging_level,
            py::arg("runtime_env")=runtime_env
        );
    }

    void Coordinator::LaunchRayExecutors(TaskScheduler* scheduler, int n_executors) {
        scheduler->InitializeCommon();

        for(int i = 0; i < n_executors; i++) {
            LaneRsrc *lane = nullptr;
            try {
                lane = lane_manager->AllocRsrc(Parameters::default_shm_capacity);
            } catch (InteralException &ex) {
                lane_manager->FreeAllRsrc();
                scheduler->ShutDown();
                G_LOG_WITH_THROW("Fail to allocate lane resource in creating new executor process.",
                 CoordException);
            }
            scheduler->LaunchRayExecutor(*lane, dir_layout->GetLogDirectory());
            G_LOG_INFO("Successfully create Ray worker {}.", lane->fullname);
        }
    }

    void Coordinator::HandleTestConnect(DBEndMessage<> &test_msg,
         GatewayHandler& handler) {
        auto rid = test_msg.req_id;
        StatusMessage<StatusExtraString> ret_msg{
            .ret_code = int(ReturnCode::OK),
            .req_id = rid,
            .extra = "Connection OK."
        };

        auto ret_msg_s = ret_msg.Serialize();
        handler.AsyncSendResponse(rid, ret_msg_s);
    }

    void Coordinator::HandleAquireFullnames(DBEndMessage<> &name_msg,
         GatewayHandler& handler) {
        auto rid = name_msg.req_id;
        int max_instances_per_func = task_scheduler->NumExecutors();
        for (auto &pair: standalone_schedulers) {
            auto scheduler = pair.second.get();
            int n_exec = scheduler->NumExecutors();
            if (n_exec > max_instances_per_func) {
                max_instances_per_func = n_exec;
            }
        }
        std::vector<std::string> fullnames;
        task_scheduler->GetFullnames(fullnames);
        for (auto &pair: standalone_schedulers) {
            auto scheduler = pair.second.get();
            scheduler->GetFullnames(fullnames);
        }
        StatusMessage<StatusAcquireFullnames> ret_msg{
            .ret_code = int(ReturnCode::OK),
            .req_id = rid,
            .extra = StatusAcquireFullnames {
                .fullnames = std::move(fullnames),
                .max_instances_per_func = max_instances_per_func
            }
        };

        auto ret_msg_s = ret_msg.Serialize();
        handler.AsyncSendResponse(rid, ret_msg_s);
    }
    
    void Coordinator::HandleLoadFunction(DBEndMessage<> &load_msg,
         GatewayHandler& handler) {
        auto load_args = load_msg.Extract<LoadFunctionArgs>();
        auto alias = load_args.func_alias;
        auto func_kind = PyFunctionKind(load_args.py_func_kind);
        int instances = 0;
        int batch_size = 0;
        {
            py::gil_scoped_acquire acquire;
            py::object func = py::none();
            switch(func_kind) {
               case PyFunctionKind::MODULE: {
                   func = PyCodeManager::LoadModuleFunction(load_args.module_path, load_args.func_name);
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
           if(IsIMUDF(func)) {
                instances = py::cast<int>(func.attr("instances"));
                batch_size = py::cast<int>(func.attr("batch_size"));
           }
        }

        TaskScheduler* load_scheduler = nullptr;
        bool standalone = false;
        if (instances > 0) {
            if (standalone_schedulers.find(alias) == standalone_schedulers.end()) {
                // create a standalone scheduler for this function
                auto scheduler = std::make_unique<TaskScheduler>();
                LaunchExecutors(scheduler.get(), instances, sys_config.runtime);
                load_scheduler = scheduler.get();
                standalone_schedulers.insert({alias, std::move(scheduler)});
                standalone = true;
            } else {
                // emit error if the function has already been loaded with standalone executors
                G_LOG_ERROR("Function {} has already been loaded with standalone executors.", alias);
                StatusMessage<StatusExtraString> ret_msg{
                    .ret_code = int(ReturnCode::ERROR),
                    .req_id = load_msg.req_id,
                    .extra = "Function has already been loaded with standalone executors, try another alias."
                };
                auto ret_msg_s = ret_msg.Serialize();
                handler.SendResponse(load_msg.req_id, ret_msg_s);
                return;
            }
        } else {
            // use default task scheduler executors
            load_scheduler = task_scheduler.get();
        }
        auto task = std::make_shared<LoadFuncTask>(load_args);
        load_scheduler->BroadcastTasks(task);    
        bool all_ok = true;

        for(auto &res: task->results) {
            if (res != ReturnCode::OK) {
                all_ok = false;
                break;
            }
        }

        if (all_ok) {
            func_meta->RegisterFunction(load_args, instances, batch_size);
            G_LOG_INFO("Function {} loaded and registered.", alias);
        } else {
            if (standalone) {
                // free the standalone scheduler if load failed
                load_scheduler->ShutDown();
                standalone_schedulers.erase(alias);
            }
            G_LOG_ERROR("Function {} failed to load in some executors.", alias);
        }

        StatusMessage<StatusExtraString> ret_msg{
            .ret_code = int(ReturnCode::OK),
            .req_id = load_msg.req_id,
        };

        if(!all_ok) {
            ret_msg.ret_code = int(ReturnCode::ERROR);
            ret_msg.extra = "Function failed to load in some executors.";
        }
        auto ret_msg_s = ret_msg.Serialize();
        handler.SendResponse(load_msg.req_id, ret_msg_s);
    }
    
    void Coordinator::HandleSchedLaneRound(DBEndMessage<> &sched_msg,
        GatewayHandler& handler) {
            auto sched_args = sched_msg.Extract<SchedLaneArgs>();
            auto task = std::make_shared<LaneSchedRoundTask>(sched_args, sched_msg.req_id, &handler);

            auto sched_hint = SchedHint();
    
            task_scheduler->ScheduleTask(task, sched_hint);
    }
    
    void Coordinator::HandleExecFunction(DBEndMessage<> &sched_msg,
         GatewayHandler& handler) {
        auto sched_args = sched_msg.Extract<SchedLaneArgs>();
        auto alias = sched_args.func.func_alias;
        auto fmeta = func_meta->GetFunction(alias);
        if(!fmeta.has_value()) {
            G_LOG_ERROR("Function {} not registered.", alias);
            StatusMessage<StatusExtraString> ret_msg{
                .ret_code = int(ReturnCode::ERROR),
                .req_id = sched_msg.req_id,
                .extra = "Function not registered."
            };
            auto ret_msg_s = ret_msg.Serialize();
            handler.SendResponse(sched_msg.req_id, ret_msg_s);
            return;
        }

        auto fmeta_v = fmeta.value();
        TaskScheduler* task_scheduler = nullptr;
        if (fmeta_v.standalone) {
            // use standalone scheduler
            if (standalone_schedulers.find(alias) == standalone_schedulers.end()) {
                G_LOG_ERROR("Function {} standalone scheduler not found.", alias);
                StatusMessage<StatusExtraString> ret_msg{
                    .ret_code = int(ReturnCode::ERROR),
                    .req_id = sched_msg.req_id,
                    .extra = "Function standalone scheduler not found."
                };
                auto ret_msg_s = ret_msg.Serialize();
                handler.SendResponse(sched_msg.req_id, ret_msg_s);
                return;
            }
            task_scheduler = standalone_schedulers[alias].get();
        } else {
            // use default scheduler
            task_scheduler = this->task_scheduler.get();
        }

        auto task = std::make_shared<LaneExecFuncTask>(sched_args, sched_msg.req_id, &handler);

        auto sched_hint = SchedHint();
        sched_hint.sched_core = sched_args.core_id;
    
        task_scheduler->ScheduleTask(task, sched_hint);
    }

    void Coordinator::HandleRestoreLane(DBEndMessage<> &restore_msg,
         GatewayHandler& handler) {
        auto restore_args = restore_msg.Extract<RestoreLaneArgs>();
        TaskScheduler* task_scheduler = nullptr;

        if (standalone_schedulers.find(restore_args.alias) != standalone_schedulers.end()) {
            task_scheduler = standalone_schedulers[restore_args.alias].get();
        } else {
            task_scheduler = this->task_scheduler.get();
        }
        auto executor = task_scheduler->FindExecutor(restore_args.fullname);
        if (executor == nullptr) {
            G_LOG_ERROR("Function {} executor not found.", restore_args.fullname);
            StatusMessage<StatusExtraString> ret_msg{
                .ret_code = int(ReturnCode::ERROR),
                .req_id = restore_msg.req_id,
                .extra = "Function executor not found."
            };
            auto ret_msg_s = ret_msg.Serialize();
            handler.SendResponse(restore_msg.req_id, ret_msg_s);
            return;
        }
        executor->RunRestoreLaneTask();
        G_LOG_INFO("Restore Lane {}", restore_args.fullname);
    }

    void Coordinator::RunASamllRound() {
        auto task = std::make_shared<TestTask>(getpid());
        task_scheduler->BroadcastTasks(task);
        for (auto &result: task->results) {
            G_LOG_INFO("Small round result {}.", result);
        }
        G_LOG_INFO("Run a small round ok.")
    }

} // namespace IMLane