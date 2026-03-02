/** -------------------------------------------------------------------------
 * @file src/common/logger.cpp
 * @date 2025-03-10
 * @brief Description of the file
 * -------------------------------------------------------------------------
 */

#include "common/logger.hpp"
#include "spdlog/sinks/stdout_color_sinks.h"
#include "spdlog/sinks/basic_file_sink.h"

namespace sinks = spdlog::sinks;

namespace IMLane {
    void IMLogger::AddBasicFileLogger(const std::string &name,
         const std::string &filename, LogLevel level) {
            auto file_sink = std::make_shared<sinks::basic_file_sink_mt>(filename, true);

            auto logger = std::make_shared<spdlog::logger>(name, file_sink);
            logger->set_level(spdlog::level::level_enum(level));

            logger->flush_on(spdlog::level::level_enum(LogLevel::ERROR));

            spdlog::register_logger(logger);
    }

    void IMLogger::AddStdoutLogger(const std::string &name, LogLevel level) {
        auto console_sink = std::make_shared<sinks::stdout_color_sink_mt>();

        auto logger = std::make_shared<spdlog::logger>(name, console_sink);
        logger->set_level(spdlog::level::level_enum(level));
        logger->flush_on(spdlog::level::level_enum(LogLevel::ERROR));

        spdlog::register_logger(logger);
    }

    void IMLogger::AddDualLogger(const std::string &name, 
        const std::string &filename, LogLevel level) {
            auto file_sink = std::make_shared<sinks::basic_file_sink_mt>(filename, true);
            auto console_sink = std::make_shared<sinks::stdout_color_sink_mt>();
            
            spdlog::sinks_init_list sink_list = { file_sink, console_sink };
            auto logger = std::make_shared<spdlog::logger>(name, sink_list.begin(), sink_list.end());

            logger->set_level(spdlog::level::level_enum(level));
            logger->flush_on(spdlog::level::level_enum(LogLevel::ERROR));

            spdlog::register_logger(logger);
        }

    std::unique_ptr<IMLogger> IMLogger::GetLoggerByName(const std::string &name) {
        return std::make_unique<IMLogger>(spdlog::get(name), "");
    }

    std::unique_ptr<IMLogger> IMLogger::GetLoggerByName(const std::string &name, const std::string &sub_name) {
        return std::make_unique<IMLogger>(spdlog::get(name), sub_name);
    }

    void IMLogger::Log(const std::string& message, LogLevel level){
        auto msg = fmt::format("{} {}", sub_name, message);
        logger->log(spdlog::level::level_enum(level), msg);
    }

    void IMLogger::Flush() {
        logger->flush();
    }

    void IMLogger::LogInfo(const std::string& message) {
        Log(message, LogLevel::INFO);
        // Flush();
    }

    void IMLogger::LogWarn(const std::string& message) {
        Log(message, LogLevel::WARN);
        Flush();
    }

    void IMLogger::LogError(const std::string& message) {
        Log(message, LogLevel::ERROR);
        Flush();
    }

    void IMLogger::LogDebug(const std::string& message) {
        Log(message, LogLevel::DEBUG);
        Flush();
    }

} // IMLane
