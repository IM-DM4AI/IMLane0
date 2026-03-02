/** -------------------------------------------------------------------------
 * @file include/common/logger.hpp
 * @date 2025-03-10
 * @brief Description of the file
 * -------------------------------------------------------------------------
 */

#ifndef IMLANE_LOGGER_H
#define IMLANE_LOGGER_H

#include <memory>
#include <string>

#include "spdlog/spdlog.h"

namespace IMLane {
    
    enum class LogLevel{
        TRACE = spdlog::level::trace,
        INFO = spdlog::level::info,
        DEBUG = spdlog::level::debug,
        WARN = spdlog::level::warn,
        ERROR = spdlog::level::err,
        CRITICAL = spdlog::level::critical,
        OFF = spdlog::level::off,
    };

    class IMLogger {
    public:
        IMLogger(std::shared_ptr<spdlog::logger> logger, const std::string & sub_name): logger(logger){
            if(!sub_name.empty()) {
                this->sub_name = fmt::format("[{}]", sub_name);
            }
        };

        static void AddBasicFileLogger(const std::string &name, const std::string &filename, LogLevel level);
        static void AddStdoutLogger(const std::string &name, LogLevel level);
        static void AddDualLogger(const std::string &name, const std::string &filename, LogLevel level);
        static std::unique_ptr<IMLogger> GetLoggerByName(const std::string &name);
        static std::unique_ptr<IMLogger> GetLoggerByName(const std::string &name, const std::string &sub_name);
        
        void Log(const std::string& message, LogLevel level);
        void Flush();

        void LogInfo(const std::string& message);
        void LogWarn(const std::string& message);
        void LogError(const std::string& message);
        void LogDebug(const std::string& message);

    private:
        std::shared_ptr<spdlog::logger> logger;
        std::string sub_name;
    };

} // IMLane

#endif