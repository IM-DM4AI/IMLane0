/** -------------------------------------------------------------------------
 * @file include/dbend/Status.hpp
 * @date 2025-05-26
 * @brief Description of the file
 * -------------------------------------------------------------------------
 */

#ifndef IMLANE_DBEND_STATUS_H
#define IMLANE_DBEND_STATUS_H

#include <string> 

#include "dbend/dbend_exception.hpp"

namespace IMLane {
    
    namespace  DBEnd {

        enum class StatusKind {
            OK,
            ERROR
        };
        
        struct ContextStatus {
            StatusKind kind;
            std::string info;

            ContextStatus(StatusKind kind, const std::string &info):
             kind(kind), info(info) {}

            ContextStatus(): kind(StatusKind::OK) {}

            static ContextStatus Ok() {
                return ContextStatus();
            }

            static ContextStatus Error(const std::string &err) {
                return ContextStatus(StatusKind::ERROR, err);
            }

            bool IsOk() {
                return kind == StatusKind::OK;
            }
        };
    
    } // DBEnd

} // IMLane

 #endif