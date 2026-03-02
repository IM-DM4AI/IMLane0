/** -------------------------------------------------------------------------
 * @file src/common/config.cpp
 * @date 2025-06-20
 * @brief Description of the file
 * -------------------------------------------------------------------------
 */

#include "common/config.hpp"
#include "fmt/format.h"

namespace IMLane {

    IMConfig GetConfigTemplate() {

        RayDriverOptions ray_options{
            .address = "local",
            .log_to_driver = true,
            .logging_level = "info"
        };
        IMConfig config{
          .runtime = "cpython",
          .working_dir = "",
          .config_file = "",
          .n_executors= 4,
          .gateway_port = 7086,
          .core_binding = false,
          .core_aware = false,
          .ray_driver_options = ray_options
        };
    
        const char *home_dir;
    
        if ((home_dir = getenv("HOME")) == nullptr) {
            home_dir = getpwuid(getuid())->pw_dir;
        }
    
        config.working_dir = std::string(home_dir) + "/.imlane";
    
        return config;
      }

    ExecutorOptions ExecutorOptions::GetTemplate() {
        ExecutorOptions options;
        options.core_binding = false;
        return options;
    }

    std::string ExecutorOptions::FormatString() {
        return fmt::format(
            "Executor setup options: "
            "parent_pid: {} "
            "executor_id: {} "
            "log_dir: {} "
            "self_pid: {} "
            "core_binding: {} "
            "target_core: {} "
            ,parent_pid, executor_id, log_dir,
             self_pid, core_binding, target_core);
    }

} // IMLane
