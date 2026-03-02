/** -------------------------------------------------------------------------
 * @file include/common/shm/arrow_cpp_exchange.hpp
 * @date 2025-04-11
 * @brief Description of the file
 * -------------------------------------------------------------------------
 */

#ifndef IMLANE_ARROW_EXCHANGE_H
#define IMLANE_ARROW_EXCHANGE_H

#include <memory>
#include <string>

#include "arrow/table.h"

#include "common/shm/managed_sync_rw_shm.hpp"
#include "common/exception.hpp"

namespace IMLane {

    #define ASSIGN_ARROW_LOG_IF_ERROR(var_name, arrow_expr) \
    auto res_##var_name = arrow_expr; \
    if (!res_##var_name.ok()) { \
        throw DataExchangeException(res_##var_name.status().ToString()  + ", " + res_##var_name.status().message());\
    } \
    auto var_name = res_##var_name.ValueOrDie();

    class ArrowExchange {
    private:
        std::shared_ptr<ManagedSyncRWShm> shm_manager;

    public:
        ArrowExchange(std::shared_ptr<ManagedSyncRWShm> shm_manager): 
        shm_manager(std::move(shm_manager)) {}

        void WriteTableToMemory(std::shared_ptr<arrow::Table> &table, const std::string & tbl_name);

        std::shared_ptr<arrow::Table> ReadTableFromMemory(const std::string & tbl_name);
    };

} // IMLane

#endif