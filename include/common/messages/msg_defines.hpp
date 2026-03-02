/** -------------------------------------------------------------------------
 * @file include/common/messages/msg_defines.hpp
 * @date 2025-05-14
 * @brief Description of the file
 * -------------------------------------------------------------------------
 */


#ifndef IMLANE_MSG_DEFINES_H
#define IMLANE_MSG_DEFINES_H

#include <string>

#include "msgpack.hpp"
#include "common/messages/enums.hpp"

namespace IMLane {

    struct TestMsg {
        int pid;
            
        MSGPACK_DEFINE(pid)
    };

    struct TestArgs {
        int placeholder;

        MSGPACK_DEFINE(placeholder)
    };

    struct AcquireFullnamesArgs {
        int placeholder;
        
        MSGPACK_DEFINE(placeholder)
    };

    // Execution args for backend executors. 
    struct FinalizeArgs {
        int worker_pid;

        MSGPACK_DEFINE(worker_pid)
    };
    
    struct LoadFunctionArgs {
        int py_func_kind;
        std::string func_alias;

        // module function kind args.
        std::string module_path;
        std::string func_name;
        
        // script or closure function kind args
        std::string func_codes;

        MSGPACK_DEFINE(py_func_kind, func_alias, module_path,
             func_name, func_codes)
    };

    struct ExecFuncArgs {
        std::string func_alias;

        MSGPACK_DEFINE(func_alias)
    };

    struct SchedLaneArgs {
        std::string job_id;
        int core_id;
        ExecFuncArgs func;

        SchedLaneArgs () {
            core_id = INVALID_CORE_ID;
        }
        SchedLaneArgs (int core_id): core_id(core_id) {}

        MSGPACK_DEFINE(job_id, core_id, func)
    };

    struct RestoreLaneArgs {
        std::string fullname;
        std::string alias;

        MSGPACK_DEFINE(fullname, alias)
    };

    typedef std::string StatusExtraString;

    struct StatusAcquireFullnames {
        std::vector<std::string> fullnames;
        int max_instances_per_func;

        MSGPACK_DEFINE(fullnames, max_instances_per_func)
    };

    struct StatusSchedLane {
        std::string fullname;

        MSGPACK_DEFINE(fullname)
    };

    template <typename T>
    std::string TemplateSerialize(const T &obj) {
        msgpack::sbuffer sbuf;
        msgpack::pack(sbuf, obj);
        return std::string(sbuf.data(), sbuf.size());   
    }

    template <typename T>
    T TemplateDeserilize(const char* data, int size) {
        T obj;
        obj.msg_obj = msgpack::unpack(data, size);
        obj.msg_obj->convert(obj);
        return obj;
    }

#define SERILIZABLE_HEADER(SELFT) \
    msgpack::object_handle  msg_obj; \
    static SELFT<msgpack::object> Deserialize(const char* data, int size) { \
        SELFT<msgpack::object> obj; \
        return TemplateDeserilize<decltype(obj)>(data, size); \
    } \
    \
    static SELFT<msgpack::object> Deserialize(std::string byte_str) { \
        return Deserialize(byte_str.data(), byte_str.size()); \
    } \
    \
    std::string Serialize() { \
        return TemplateSerialize(*this); \
    } \


} // IMLane

#endif