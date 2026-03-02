#ifndef IMLANE_DBEND_I_TABLE_CONVERTER_H
#define IMLANE_DBEND_I_TABLE_CONVERTER_H

#include "dbend/cpp/table_converter.hpp"

#include "arrow/table.h"

namespace IMLane {

    namespace  DBEnd {
        
        template<>
        class TableConverter<arrow::Table, std::shared_ptr<arrow::Table>> {
        public:
            std::shared_ptr<arrow::Table> ConvertToExchange(arrow::Table* tbl) {
                return std::shared_ptr<arrow::Table>(tbl, [](arrow::Table* p){});
            }

            void ConvertFromExchange(std::shared_ptr<arrow::Table> tbl,
                 std::shared_ptr<arrow::Table> &out) {
                auto res = arrow::ConcatenateTables({tbl}).ValueOrDie();
                out = res;
            }
        };
    
    } // DBEnd

} // IMLane

#endif
