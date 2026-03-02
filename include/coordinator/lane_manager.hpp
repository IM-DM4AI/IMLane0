/** -------------------------------------------------------------------------
 * @file include/coordinator/shm_manager.hpp
 * @date 2025-03-19
 * @brief Description of the file
 * -------------------------------------------------------------------------
 */

#ifndef IMLANE_SHM_MANAGER_H
#define IMLANE_SHM_MANAGER_H

#include <mutex>
#include <condition_variable>
#include <unordered_map>

#include "boost/interprocess/managed_shared_memory.hpp"
#include "boost/interprocess/sync/interprocess_semaphore.hpp"
#include "boost/interprocess/ipc/message_queue.hpp"

namespace ipc = boost::interprocess;

namespace IMLane {

    struct LaneRsrc {
        std::string fullname;

        // Resources used for data exchange.
        std::shared_ptr<ipc::managed_shared_memory> shm;
        ipc::interprocess_semaphore *sem_input;
        ipc::interprocess_semaphore *sem_output;

        // Resources used for message exchange between proxy executors and backend excutors.
        std::shared_ptr<ipc::message_queue> to_executor_mq;
        std::shared_ptr<ipc::message_queue> from_executor_mq;

        // Resources used for driver thread sync.
        std::condition_variable cond;
        std::mutex lock;
    };
    
    class LaneManager {
    public:
        LaneManager(): lane_id_counter(0){}

        LaneRsrc* AllocRsrc(size_t shm_init_capacity);
        void FreeRsrc(std::string fullname);
        void FreeAllRsrc();
        int GetLaneCount() {
            return resources.size();
        }

    private:
        void InternalFreeRsrc(std::string fullname);

        // resource map with fullname to lane resource mapping.
        std::unordered_map<std::string, std::unique_ptr<LaneRsrc>> resources;
        int lane_id_counter;
    };

} // IMLane

#endif