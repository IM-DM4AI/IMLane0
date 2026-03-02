/** -------------------------------------------------------------------------
 * @file include/common/exception.hpp
 * @date 2025-03-09
 * @brief Description of the file
 * -------------------------------------------------------------------------
 */

#ifndef IMLANE_EXCEPTION_H
#define IMLANE_EXCEPTION_H

#include <stdexcept>
#include <string>

namespace IMLane {

    enum class ExceptionType {
        INVALID = 0,
        COORDINATOR = 1,
        BACKEND = 2,
        GATEWAY = 3,
        DATA_EXCHANGE = 4,
        INTERNAL = 5,


        NOT_IMPLEMENTED = 100,
        UNSUPPORTED = 101,
        // xx
    };

    class IMException: public std::runtime_error {

    public:
        IMException(ExceptionType exception_type, const std::string &message);

    public:
        static std::string ExceptionTypeToString(ExceptionType type);
        static ExceptionType StringToExceptionType(const std::string &type);
        static std::string FinalFormatMessage(ExceptionType exception_type, const std::string &msg);

    private:
        ExceptionType exception_type;
    };

    class InteralException: public IMException {
    public:
        explicit InteralException(const std::string &msg);
    };

    class CoordException: public IMException {
    public:
        explicit CoordException(const std::string &msg);
    };

    class BackendException: public IMException {
    public:
        explicit BackendException(const std::string &msg);
    };

    class GatewayException: public IMException {
    public:
        explicit GatewayException(const std::string &msg);
    };

    class NotImplException: public IMException {
    public:    
        explicit NotImplException(const std::string &msg);
    };

    class UnsupportedException: public IMException {
    public:
        explicit UnsupportedException(const std::string &msg);
    };

    class DataExchangeException: public IMException {
    public:
        explicit DataExchangeException(const std::string &msg);
    };

} // IMLane

#endif
