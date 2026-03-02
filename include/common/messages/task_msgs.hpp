/** -------------------------------------------------------------------------
 * @file include/common/messages/task_messages.hpp
 * @date 2025-03-11
 * @brief Description of the file
 * -------------------------------------------------------------------------
 */

#ifndef IMLANE_TASK_MESSAGES_H
#define IMLANE_TASK_MESSAGES_H

#include <string>

#include "msgpack.hpp"
#include "common/messages/enums.hpp"

#include "common/messages/msg_defines.hpp"

namespace IMLane {
    
    template<typename T = msgpack::object>
    struct TaskMessage {
        int task_kind;
        T body;

        ExecutorTaskKind GetExecutorTaskKind() {
            return ExecutorTaskKind(task_kind);
        }

        template<typename R>
        R Extract() {
            return static_cast<msgpack::object>(body).as<R>();
        }

        SERILIZABLE_HEADER(TaskMessage)
        MSGPACK_DEFINE(task_kind, body)
    };

} // IMLane

#endif