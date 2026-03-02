/** -------------------------------------------------------------------------
 * @file include/common/shm/arrow_lane_exchange.hpp
 * @date 2025-07-16
 * @brief Description of the file
 * -------------------------------------------------------------------------
 */

#ifndef IMLANE_ARROW_LANE_EXCHANGE_H
#define IMLANE_ARROW_LANE_EXCHANGE_H

#include <memory>

#include "common/arrow_lane.hpp"
#include "common/shm/managed_sync_rw_shm.hpp"

namespace IMLane {

    class ArrowExchange {
    private:
        std::shared_ptr<ManagedSyncRWShm> shm_manager;
    public:
        ArrowExchange(std::shared_ptr<ManagedSyncRWShm> shm_manager): 
        shm_manager(std::move(shm_manager)) {}

        void WriteTableToMemory(std::shared_ptr<ArrowLaneTable> &table, const std::string & tbl_name);

        std::shared_ptr<ArrowLaneTable> ReadTableFromMemory(const std::string & tbl_name);
    };

} // IMLane

#endif