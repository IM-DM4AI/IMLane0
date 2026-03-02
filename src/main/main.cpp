/** -------------------------------------------------------------------------
 * @file src/main/main.cpp
 * @date 2025-03-06
 * @brief Description of the file
 * -------------------------------------------------------------------------
 */

#include <csignal>
#include <cstdlib>
#include <unistd.h>
#include <string>
#include <filesystem>
#include <iostream>

#include "boost/program_options.hpp"

#include "common/assert.hpp"
#include "common/config.hpp"
#include "common/logger.hpp"
#include "coordinator/coordinator.hpp"

namespace cmdline = boost::program_options;

namespace fs = std::filesystem;

template <class T>
inline void SetIfExists(cmdline::variables_map &vm,
     const std::string &arg, T &field) {
    if(vm.count(arg)) {
        field = vm[arg].as<T>();
    }
}

#define SET_IF_EXISTS(vm, config, field) SetIfExists(vm, #field, config.field)

IMLane::IMConfig ProcessCmdline(cmdline::variables_map &vm, IMLane::IMConfig &output_config) {

    SET_IF_EXISTS(vm, output_config, n_executors);
    SET_IF_EXISTS(vm, output_config, runtime);
    SET_IF_EXISTS(vm, output_config, config_file);
    SET_IF_EXISTS(vm, output_config, working_dir);
    if(vm.count("ray_address")) {
        output_config.ray_driver_options.address = 
            vm["ray_address"].as<std::string>();
    }
    if(vm.count("ray_log_to_driver")) {
        output_config.ray_driver_options.log_to_driver = true;
    }
    if(vm.count("ray_logging_level")) {
        output_config.ray_driver_options.logging_level = 
            vm["ray_logging_level"].as<std::string>();
    }

    if(vm.count("core_binding")) {
        output_config.core_binding = true;
    }

    if(vm.count("core_aware") && output_config.core_binding) {
        output_config.core_aware = true;
    }

    return output_config;
}

std::function<void()> elegant_shutdown = nullptr;

void SignalHandler(int signum) {
    auto logger = IMLane::IMLogger::GetLoggerByName("IMLane");
    if(logger.get()!=nullptr) {
        logger->Flush();
    }
    if (elegant_shutdown !=nullptr) {
        elegant_shutdown();
    }
    std::exit(0);
}

int main(int argc, char* argv[]) {

    std::signal(SIGINT, SignalHandler);
    std::signal(SIGTERM, SignalHandler);

    auto imlane_path = fs::path(IMLane::GetIMLaneMainPath());
    std::printf("Hello, here is IMLane in %s with pid: %d!\n", imlane_path.c_str(), getpid());

    IMLane::IMConfig default_config = IMLane::GetConfigTemplate();

    cmdline::options_description desc("Allowed options");
    desc.add_options()
    ("help,h", "Print IMLane help messages.")
    ("n_executors", cmdline::value<decltype(default_config.n_executors)>(), "Specify number of function executors.")
    ("runtime", cmdline::value<decltype(default_config.runtime)>(), "Specify the runtime used for function execution.")
    ("working_dir", cmdline::value<decltype(default_config.working_dir)>(), "Specify the working directory for storing system generated files.")
    ("config_file", cmdline::value<decltype(default_config.config_file)>(), "Use a config file to setup.")
    ("core_binding", "On/Off executor core binding, off default.")
    ("core_aware", "On/Off core aware scheduling, off default.")
    ("ray_address", cmdline::value<std::string>(), "Ray cluster address, only valid when runtime is set to 'ray'.")
    ("ray_log_to_driver", "Ray log to driver option, only valid when runtime is set to 'ray'.")
    ("ray_logging_level", cmdline::value<std::string>(), "Ray logging level option, only valid when runtime is set to 'ray'.");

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

    // transform cmdline into the interal config
    // then, use the config to setup the coordinator
    auto config = ProcessCmdline(vm, default_config);
    IMLane::Coordinator coordinator(config);
    elegant_shutdown  = std::bind(&IMLane::Coordinator::Shutdown, &coordinator);
    coordinator.StartMain();

    return 0;
}
