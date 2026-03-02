#ifndef IMLANE_DBEND_I_TABLE_CONVERTER_H
#define IMLANE_DBEND_I_TABLE_CONVERTER_H

#include "dbend/c/table_converter.hpp"

namespace IMLane {

    namespace  DBEnd {
        
        template<>
        class TableConverter<ArrowLaneTable, std::shared_ptr<ArrowLaneTable>> {
        public:
            std::shared_ptr<ArrowLaneTable> ConvertToExchange(ArrowLaneTable* tbl) {
                return std::shared_ptr<ArrowLaneTable>(tbl, [](ArrowLaneTable* p){});
            }

            void ConvertFromExchange(std::shared_ptr<ArrowLaneTable> tbl,
                std::shared_ptr<ArrowLaneTable> &out) {
                out = tbl;
            }
        };
    
    } // DBEnd

} // IMLane

#endif
