/** -------------------------------------------------------------------------
 * @file src/common/exception.cpp
 * @date 2025-03-09
 * @brief Description of the file
 * -------------------------------------------------------------------------
 */
#include <unordered_map>
#include "common/exception.hpp"

namespace IMLane {

    std::unordered_map<ExceptionType, std::string> EXCEPTION_MAP {
    {ExceptionType::INVALID, "Invalid"},
    {ExceptionType::COORDINATOR, "Coordinator"},
    {ExceptionType::BACKEND, "Backend"},
    {ExceptionType::DATA_EXCHANGE, "Data Exchange"},
    {ExceptionType::GATEWAY, "Gateway Server"},
    {ExceptionType::NOT_IMPLEMENTED, "Not Implemented"},
    {ExceptionType::UNSUPPORTED, "Unsupported"},
    {ExceptionType::INTERNAL, "Internal Error"}
};

    std::string IMException::ExceptionTypeToString(ExceptionType type) {
        auto res = EXCEPTION_MAP.find(type);
        if(res == EXCEPTION_MAP.end()){
            return "Unknown";
        }
        return res->second;
    }
    
    ExceptionType IMException::StringToExceptionType(const std::string &type) {
        for (auto &e : EXCEPTION_MAP) {
            if (e.second == type) {
                return e.first;
            }
        }
        return ExceptionType::INVALID;
    }

    std::string IMException::FinalFormatMessage(ExceptionType exception_type, const std::string &msg) {
        return "[" + ExceptionTypeToString(exception_type) + "] " + msg;
    }

    IMException::IMException(ExceptionType exception_type, const std::string &msg): 
        std::runtime_error(FinalFormatMessage(exception_type, msg)), exception_type(exception_type) {}

    // concrete exception classes
    InteralException::InteralException(const std::string &msg):
        IMException(ExceptionType::INTERNAL, msg) {}
    
    CoordException::CoordException(const std::string &msg): 
        IMException(ExceptionType::COORDINATOR, msg) {}
    
    BackendException::BackendException(const std::string &msg):
        IMException(ExceptionType::BACKEND, msg) {}

    GatewayException::GatewayException(const std::string &msg):
        IMException(ExceptionType::GATEWAY, msg) {}

    NotImplException::NotImplException(const std::string &msg):
        IMException(ExceptionType::NOT_IMPLEMENTED, msg) {}

    UnsupportedException::UnsupportedException(const std::string &msg):
        IMException(ExceptionType::UNSUPPORTED, msg) {}

    DataExchangeException::DataExchangeException(const std::string &msg):
        IMException(ExceptionType::DATA_EXCHANGE, msg) {};

} // IMLane