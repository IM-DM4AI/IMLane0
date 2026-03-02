/** -------------------------------------------------------------------------
 * @file include/dbend/parameter.hpp
 * @date 2025-08-24
 * @brief Description of the file
 * -------------------------------------------------------------------------
 */

#include <string>

namespace IMLane {
    namespace  DBEnd {
        
        static const std::string tbl_prefix = "tbl";

        static std::string GetExchangeInputTableName(std::string &fullname) {
            return fullname + "-" + std::string(tbl_prefix) + "=input";
        }

        static std::string GetExchangeOutputTableName(std::string &fullname) {
            return fullname + "-" + std::string(tbl_prefix) + "=output";
        }
    
    } // DBEnd

} // IMLane