/** -------------------------------------------------------------------------
 * @file src/common/messages.cpp
 * @date 2025-07-05
 * @brief Description of the file
 * -------------------------------------------------------------------------
 */

#include "common/messages/enums.hpp"

namespace IMLane {
    std::unordered_map<DBEndRequestKind, std::string> DBEndReq_MAP{
        {DBEndRequestKind::TestConnect, "Test Connection"},
        {DBEndRequestKind::AcquireFullnames, "Acquire Lane full names"},
        {DBEndRequestKind::SchedLaneRound, "Schedule Lane Round"},
        {DBEndRequestKind::SchedLane, "Schedule Lane"},
        {DBEndRequestKind::RestoreLane, "Restore Lane"},
        {DBEndRequestKind::LoadFunction, "Load Function"},
    };
    
    std::string ToString(DBEndRequestKind kind) {
    
        auto res = DBEndReq_MAP.find(kind);
        if(res == DBEndReq_MAP.end()){
            return "Unknown";
        }
        return res->second;
    }
    
    std::unordered_map<ExecutorTaskKind, std::string> ExecutorTask_MAP {
        {ExecutorTaskKind::Test, "Test Task"},
        {ExecutorTaskKind::LOAD_FUNCTION, "Load Function"},
        {ExecutorTaskKind::EXEC_FUNCTION, "Execute Function"},
        {ExecutorTaskKind::EXEC_EXTENSION, "Execute Exetension"},
        {ExecutorTaskKind::FINALIZE, "Executor Finalize"},
    };

    std::string ToString(ExecutorTaskKind kind) {

        auto res = ExecutorTask_MAP.find(kind);
        if(res == ExecutorTask_MAP.end()){
            return "Unknown";
        }
        return res->second;
    }

} // IMLane