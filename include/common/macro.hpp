/** -------------------------------------------------------------------------
 * @file include/common/macro.hpp
 * @date 2025-03-10
 * @brief Description of the file
 * -------------------------------------------------------------------------
 */

#ifndef IMLANE_MACRO_H
#define IMLANE_MACRO_H

#define LOG_INFO(logger, msg, ...) logger->LogInfo(fmt::format(msg, ##__VA_ARGS__));
#define LOG_DEBUG(logger, msg, ...) logger->LogDebug(fmt::format("{},{}: {}", __FILE__, __LINE__, fmt::format(msg, ##__VA_ARGS__)));
#define LOG_ERROR(logger, msg, ...) logger->LogError(fmt::format(msg, ##__VA_ARGS__));
#define LOG_WARN(logger, msg, ...) logger->LogWarn(fmt::format(msg, ##__VA_ARGS__));
#define LOG_FLUSH(logger)  logger->Flush();

#define LOG_WITH_THROW(logger, msg, exp_type, ...) logger->LogError(fmt::format(msg, ##__VA_ARGS__)); \
throw exp_type(msg);

// macros for in-class defaut logger
#define G_LOG_INFO(msg, ...) LOG_INFO(logger, msg, ##__VA_ARGS__ );
#define G_LOG_DEBUG(msg, ...) LOG_DEBUG(logger, msg, ##__VA_ARGS__ );
#define G_LOG_ERROR(msg, ...) LOG_ERROR(logger, msg, ##__VA_ARGS__ );
#define G_LOG_WARN(msg, ...) LOG_WARN(logger, msg, ##__VA_ARGS__ );
#define G_LOG_FLUSH()  LOG_FLUSH(logger);

#define G_LOG_WITH_THROW(msg, exp_type, ...)  LOG_WITH_THROW(logger, msg, exp_type, ##__VA_ARGS__);
// macros for py_executor logger
#define PY_LOG_INFO(msg, ...)  LOG_INFO(IMLane::PyExecutor::logger_instance,  msg, ##__VA_ARGS__ );
#define PY_LOG_DEBUG(msg, ...) LOG_DEBUG(IMLane::PyExecutor::logger_instance,  msg, ##__VA_ARGS__ );
#define PY_LOG_ERROR(msg, ...) LOG_ERROR(IMLane::PyExecutor::logger_instance, msg,  ##__VA_ARGS__ );
#define PY_LOG_WARN(msg, ...) LOG_WARN(IMLane::PyExecutor::logger_instance,  msg, ##__VA_ARGS__ );
#define PY_LOG_FLUSH()  LOG_FLUSH(IMLane::PyExecutor::logger_instance);

#define PY_LOG_WITH_THROW(msg, exp_type, ...) LOG_WITH_THROW(IMLane::PyExecutor::logger_instance, msg, exp_type, ##__VA_ARGS__);

#if defined(_WIN32) || defined(_WIN64)
    #define IMLANE_EXPORT __declspec(dllexport)
#elif defined(__GNUC__) || defined(__clang__)
    #define IMLANE_EXPORT __attribute__((visibility("default")))
#else
    #define IMLANE_EXPORT
#endif

#endif