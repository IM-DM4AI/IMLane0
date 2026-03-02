/** -------------------------------------------------------------------------
 * @file include/backend/enums.hpp
 * @date 2025-03-06
 * @brief Description of the file
 * -------------------------------------------------------------------------
 */

 #ifndef IMLANE_MESSAGE_ENUMS_H
 #define IMLANE_MESSAGE_ENUMS_H

 #include <string>
 #include <unordered_map>

namespace IMLane {

    enum class PyFunctionKind {
        SCRIPT,
        MODULE,
        CLOSURE,
    };

    // coordinator request kind
    enum class DBEndRequestKind {
        TestConnect,
        AcquireFullnames,
        SchedLane,
        SchedLaneRound,
        RestoreLane,
        LoadFunction,
    };

    std::string ToString(DBEndRequestKind kind);
    
    // builtin executor task kinds
    enum class ExecutorTaskKind {
        Test,
        LOAD_FUNCTION,
        EXEC_FUNCTION,
        EXEC_EXTENSION,
        FINALIZE,
    };

    // status return codes of message based function call
    enum class ReturnCode {
        OK,
        ERROR,
    };

    const int INVALID_CORE_ID = -1;

} // IMLane

#endif