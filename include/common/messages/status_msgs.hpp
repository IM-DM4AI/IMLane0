/** -------------------------------------------------------------------------
 * @file include/common/messages/status_msgs.hpp
 * @date 2025-05-15
 * @brief Description of the file
 * -------------------------------------------------------------------------
 */

#ifndef IMLANE_STATUS_MSG_H
#define IMLANE_STATUS_MSG_H

#include "msgpack.hpp"

#include "common/messages/msg_defines.hpp"
#include "common/messages/enums.hpp"

namespace IMLane {
    
    template<typename T = msgpack::object>
    struct StatusMessage {
        int ret_code;
        uint64_t req_id;
        T extra;

        ReturnCode GetReturnCode() {
            return ReturnCode(ret_code);
        }

        template<typename R>
        R Extract() {
            return static_cast<msgpack::object>(extra).as<R>();
        }

        SERILIZABLE_HEADER(StatusMessage)
        MSGPACK_DEFINE(ret_code, req_id, extra)
    };

} // IMLane

#endif
