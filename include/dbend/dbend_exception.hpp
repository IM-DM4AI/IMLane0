/** -------------------------------------------------------------------------
 * @file include/dbend/exception.hpp
 * @date 2025-12-21
 * @brief Description of the file
 * -------------------------------------------------------------------------
 */

#ifndef IMLANE_DBEND_EXCEPTION_H
#define IMLANE_DBEND_EXCEPTION_H

#include <string>
#include <stdexcept>

namespace IMLane {
    namespace  DBEnd {
        class DBEndException: std::runtime_error {
            public:
                DBEndException(const std::string &message):
                 std::runtime_error(message) {
                    this->message = message;
                 }
                std::string Err() {
                    return message;
                }
            private:
                std::string message;
            };
    
    } // DBEnd

} // IMLane

#endif