/** -------------------------------------------------------------------------
 * @file include/common/messages/dbend_msgs.hpp
 * @date 2025-05-14
 * @brief Description of the file
 * -------------------------------------------------------------------------
 */

#ifndef IMLANE_DBEND_MSG_H
#define IMLANE_DBEND_MSG_H

#include "msgpack.hpp"

#include "common/messages/enums.hpp"

#include "common/messages/msg_defines.hpp"

namespace IMLane {

    template<typename T = msgpack::object>
    struct DBEndMessage {
        int req_kind;
        uint64_t req_id;
        T body;

        template<typename R>
        R Extract() {
            return static_cast<msgpack::object>(body).as<R>();
        }

        DBEndRequestKind GetDBEndRequestKind() {
            return DBEndRequestKind(req_kind);
        }

        SERILIZABLE_HEADER(DBEndMessage)
        MSGPACK_DEFINE(req_kind, req_id, body)
    };
    
} // IMLane

#endif
