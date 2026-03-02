/** -------------------------------------------------------------------------
 * @file include/common/shm/sync_rw_lane.hpp
 * @date 2025-04-11
 * @brief Description of the file
 * -------------------------------------------------------------------------
 */

#ifndef IMLANE_MANAGED_SYNC_RW_LANE_H
#define IMLANE_MANAGED_SYNC_RW_LANE_H

#include <string>

#include "boost/interprocess/managed_shared_memory.hpp"
#include "boost/interprocess/sync/interprocess_semaphore.hpp"

namespace ipc = boost::interprocess;

namespace IMLane {
    
    class ManagedSyncRWShm {
    public:
        ManagedSyncRWShm(const std::string &identifier);

        // Mount the shared memory in current process.
        void Mount();

        template <typename T>
        T *ConstructObject(const std::string &obj_name, const size_t size);
        
        template <typename T>
        std::pair<T *, size_t> AquireObject(const std::string &obj_name);

        template <typename T>
        void DeconstructObject(const std::string &obj_name);

        ipc::interprocess_semaphore *sem_input;
        ipc::interprocess_semaphore *sem_output;

    private:
        std::string fullname;
        ipc::managed_shared_memory shm;
    };

} // IMLane

#endif