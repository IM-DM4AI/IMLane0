#include "common/logger.hpp"
#include "spdlog/sinks/stdout_color_sinks.h"

void foo() {
    throw std::runtime_error("Exception in foo");
}

int main() {
    std::string name = "Test";
    spdlog::set_level(spdlog::level::debug);
    IMLane::IMLogger::AddStdoutLogger(name, IMLane::LogLevel::DEBUG);
    auto logger = IMLane::IMLogger::GetLoggerByName(name);
    logger->LogInfo("Hello this is my logger.");
    logger->LogWarn("Hello this is my logger.");
    logger->LogDebug("Hello this is my logger.");
    logger->LogError("Hello this is my logger.");

    return 0;
}