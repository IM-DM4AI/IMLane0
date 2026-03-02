/** -------------------------------------------------------------------------
 * @file src/backend/python/run_executor.cpp
 * @date 2025-03-03
 * @brief Main entry of Python Function Executor Process.
 * -------------------------------------------------------------------------
 */

#include <csignal>
#include <unistd.h>
#include <sched.h>
#include <thread>
#include <filesystem>

#include <iostream>

#include "fmt/format.h"

#include "pybind11/pybind11.h"
#include "pybind11/embed.h"

#include "backend/python/py_executor.hpp"
#include "common/logger.hpp"
#include "common/exception.hpp"
#include "common/config.hpp"

#include "boost/program_options.hpp"

namespace py = pybind11;
namespace cmdline = boost::program_options;
using PyExecutor = IMLane::PyExecutor;
using BackendException = IMLane::BackendException;
using ExecutorOptions = IMLane::ExecutorOptions;

void SignalIgnoreHandler(int signum) {
  // ignore the SIGINT and SIGTERM
  #ifdef DEBUG
  exit(1);
  #endif
}

void SignalTermHandler(int signum) {
    exit(1);
}

void SignalSEGVHandler(int signum) {
    // TODO: maybe add message to log
    abort();
}

template <class T>
inline void SetIfExists(cmdline::variables_map &vm,
     const std::string &arg, T &field) {
    if(vm.count(arg)) {
        field = vm[arg].as<T>();
    }
}

#define SET_IF_EXISTS(vm, config, field) SetIfExists(vm, #field, config.field)

ExecutorOptions ProcessCmdline(cmdline::variables_map &vm, ExecutorOptions &output_config) {
    if(vm.count("core_binding")) {
        output_config.core_binding = true;
    }

    SET_IF_EXISTS(vm, output_config, parent_pid);
    SET_IF_EXISTS(vm, output_config, executor_id);
    SET_IF_EXISTS(vm, output_config, log_dir);
    SET_IF_EXISTS(vm, output_config, target_core);
    return output_config;
}

void ProcessCoreBinding(int target_core) {
    cpu_set_t cpuset;
    CPU_ZERO(&cpuset);
    CPU_SET(target_core, &cpuset);
    
    if (sched_setaffinity(0, sizeof(cpuset), &cpuset) == -1) {
        perror("sched_setaffinity failed");
        exit(EXIT_FAILURE);
    }   
}

int GetCurrentCpu() {
    return sched_getcpu();
}

int main(int argc, char** argv) {

    auto options = ExecutorOptions::GetTemplate();

    cmdline::options_description desc("Allowed options");
    desc.add_options()
    ("help,h", "Print IMLane Backend Executor help messages.")
    ("log_dir", cmdline::value<decltype(options.log_dir)>(), "Specify the log directory for the backend executor.")
    ("parent_pid", cmdline::value<decltype(options.parent_pid)>(), "Parent Process id")
    ("executor_id", cmdline::value<decltype(options.executor_id)>(), "Fullname of the backend executor.")
    ("core_binding", "On/Off executor core binding, off default.")
    ("target_core", cmdline::value<decltype(options.target_core)>(), "Specify which core to bind.");

    cmdline::variables_map vm;
    int style = cmdline::command_line_style::default_style;
    style &= ~cmdline::command_line_style::allow_guessing;

    try {
        cmdline::store(cmdline::parse_command_line(argc, argv, desc, style), vm);
    } catch (cmdline::error &e) {
        std::printf("%s\n", e.what());
        return 1;
    }

    if (vm.count("help")) {
        std::cout << desc << "\n";
        return 0;
    }

    // transform cmdline into the interal options
    // then, use the config to setup the backend executor
    auto processed_opts = ProcessCmdline(vm, options);

    processed_opts.self_pid = getpid();

    // register os signal handlers
    std::signal(SIGINT, SignalIgnoreHandler);
    std::signal(SIGTERM, SignalTermHandler);
    std::signal(SIGSEGV, SignalSEGVHandler);

    // start the Python interpreter and keep it alive
    py::scoped_interpreter guard{};
    bool ret = false;
    
    // TODO: start a background thread for sending heartbeat
    // message to the parent process

    // start the logger for this executor
    std::filesystem::path log_dir_path(processed_opts.log_dir);
    auto log_filename = fmt::format("executor_{}.log", processed_opts.executor_id);
    IMLane::IMLogger::AddBasicFileLogger("PyExecutor",
       std::filesystem::absolute(log_dir_path).append(log_filename), IMLane::LogLevel::DEBUG);

    // create and initilize the python function executor
    std::unique_ptr<PyExecutor>& executor = PyExecutor::GetOrCreateInstance();
    try {
      executor->Initilization(processed_opts.executor_id, processed_opts.parent_pid);
      executor->logger_instance->LogInfo(processed_opts.FormatString());
    } catch (const BackendException &e) {
      goto exit;
    }

    // perform core binding if necessary
    if (processed_opts.core_binding) {
        ProcessCoreBinding(processed_opts.target_core);
        executor->logger_instance->LogInfo(fmt::format("Executor Binding on Core {}.", GetCurrentCpu()));
    }

    // PyExecutor main loop
    while (true) {
      try {
        ret = executor->ExecuteTasks();
      } catch (const BackendException &e) {
        goto exit;
      }
      if (!ret) {
        break;
      }

    }

    exit:
    executor.reset();

    return 0;
}