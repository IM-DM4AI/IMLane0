/** -------------------------------------------------------------------------
 * @file include/common/config.hpp
 * @date 2025-03-07
 * @brief Description of the file
 * -------------------------------------------------------------------------
 */

 #ifndef IMLANE_CONFIG_H
 #define IMLANE_CONFIG_H

 #include <string>

 #include <unistd.h>
 #include <pwd.h>

 namespace IMLane {

    struct ExecutorOptions {
        int parent_pid;
        std::string executor_id;
        std::string log_dir;
        int self_pid;
        bool core_binding;
        int target_core;
    
        static ExecutorOptions GetTemplate();
    
        std::string FormatString();
    };
    
    struct RayDriverOptions {
        std::string address;
        bool log_to_driver;
        std::string logging_level;
    };

    
    typedef struct IMConfig {
        std::string runtime;
        std::string working_dir;
        std::string config_file;
        int n_executors;
        int gateway_port;
        bool core_binding;
        bool core_aware;

        RayDriverOptions ray_driver_options;

    } IMConfig;

    IMConfig GetConfigTemplate();

 } // IMLane
                                                                                                                                                                                                                      
 #endif
