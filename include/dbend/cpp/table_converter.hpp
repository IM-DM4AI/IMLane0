/** -------------------------------------------------------------------------
 * @file include/dbend/cpp/table_converter.hpp
 * @date 2025-05-13
 * @brief Data Exchange Inferfaces that require DB developer to implement.
 * -------------------------------------------------------------------------
 */

#ifndef IMLANE_DBEND_CPP_TABLE_CONVERTER_H
#define IMLANE_DBEND_CPP_TABLE_CONVERTER_H

#include "arrow/table.h"
#include "dbend/dbend_exception.hpp"
#include <memory>

namespace IMLane {
    
    namespace  DBEnd {
        
        class DBEndException;

        template<typename IN_TYPE, typename OUT_TYPE>
        class TableConverter {
        public:
            std::shared_ptr<arrow::Table> ConvertToExchange(IN_TYPE* tbl) {
                throw DBEndException("ConvertToExchange Interface Not Implemented");
                return nullptr;
            }

            void ConvertFromExchange(std::shared_ptr<arrow::Table> tbl, OUT_TYPE &out) {
                throw DBEndException("ConvertFromExchange Interface Not Implemented");
            }
        };
    
    } // DBEnd

} // IMLane

#endif
