/** -------------------------------------------------------------------------
 * @file include/common/parameter.hpp
 * @date 2025-03-07
 * @brief parameters are interal system settings, changing them requires
 * project re-compiling
 * -------------------------------------------------------------------------
 */

#ifndef IMLANE_PARAMETER_H
#define IMLANE_PARAMETER_H

#include <string>

namespace IMLane {
    #define MAX_MSG_SIZE 1024

    namespace Parameters {

        static const std::string msgq_prefix = "msgq" ;

        static const std::string lane_prefix = "imlane-lane";
        static const std::string sem_prefix = "sem";
        static const std::string tbl_prefix = "tbl";
        static const size_t default_shm_capacity = 1024 * 1024 * 128; // 128 MB

        static const int max_num_msg = 8;
        static const int max_msg_size = MAX_MSG_SIZE;

        // libuv parameters
        static const int async_c_num = 2;
        static const int timer_check_interval = 50; // 50 ms
        static const int default_backlog = 128;

        static std::string GetLaneFullname(int lane_id) {
            return std::string(lane_prefix) + "-" + std::to_string(lane_id);
        }

        static std::string GetLaneInputSemname(std::string &fullname) {
            return fullname + "-" + std::string(sem_prefix) + "=input";;
        }

        static std::string GetLaneOutputSemname(std::string &fullname) {
            return fullname + "-" + std::string(sem_prefix) + "=output";;
        }

        static std::string GetLaneToQueuename(std::string &fullname) {
            return fullname + "-" + std::string(msgq_prefix) + "=to";
        }

        static std::string GetLaneFromQueuename(std::string &fullname) {
            return fullname + "-" + std::string(msgq_prefix) + "=from";
        }

        static std::string GetExchangeInputTableName(std::string &fullname) {
            return fullname + "-" + std::string(tbl_prefix) + "=input";
        }

        static std::string GetExchangeOutputTableName(std::string &fullname) {
            return fullname + "-" + std::string(tbl_prefix) + "=output";
        }
        
    } // Parameters
} // IMLane

#endif
