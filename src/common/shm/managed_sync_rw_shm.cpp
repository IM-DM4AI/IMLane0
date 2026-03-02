/** -------------------------------------------------------------------------
 * @file src/common/shm/managed_sync_rw_lane.cpp
 * @date 2025-04-11
 * @brief Description of the file
 * -------------------------------------------------------------------------
 */

#include "common/shm/managed_sync_rw_shm.hpp"
#include "common/exception.hpp"
#include "common/parameter.hpp"

namespace IMLane {

    ManagedSyncRWShm::ManagedSyncRWShm(const std::string &identifier): fullname(identifier) {}

    void ManagedSyncRWShm::Mount() {
        auto input_sem_name = Parameters::GetLaneInputSemname(fullname);
        auto output_sem_name = Parameters::GetLaneOutputSemname(fullname);
        
        // try bulk acquire of process-shared resources. 
        try {
            shm = ipc::managed_shared_memory(ipc::open_only, fullname.c_str());
            sem_input = shm.find<ipc::interprocess_semaphore>(input_sem_name.c_str()).first;
            sem_output = shm.find<ipc::interprocess_semaphore>(output_sem_name.c_str()).first;
        }
        catch (const ipc::interprocess_exception& ex) {
            throw InteralException("Mount SHM failed. " + std::string(ex.what()));
        }

        if (sem_input == nullptr || sem_output == nullptr) {
            throw InteralException("Mount SHM failed.");
        }
    }

    template <typename T>
    T* ManagedSyncRWShm::ConstructObject(const std::string &obj_name, size_t size) {
        return shm.construct<T>(obj_name.c_str())[size]();
    }

    template <typename T>
    std::pair<T*, size_t> ManagedSyncRWShm::AquireObject(const std::string &obj_name) {
        return shm.find<T>(obj_name.c_str());
    }

    template <typename T>
    void ManagedSyncRWShm::DeconstructObject(const std::string &obj_name) {
        shm.destroy<T>(obj_name.c_str());
    }

    template char* ManagedSyncRWShm::ConstructObject<char>(const std::string &obj_name, size_t size);
    template std::pair<char*, size_t> ManagedSyncRWShm::AquireObject<char>(const std::string &obj_name);
    template void ManagedSyncRWShm::DeconstructObject<char>(const std::string &obj_name);

} // IMLane
