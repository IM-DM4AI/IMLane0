/** -------------------------------------------------------------------------
 * @file src/coordinator/shm_manager.cpp
 * @date 2025-03-19
 * @brief Description of the file
 * -------------------------------------------------------------------------
 */

#include "coordinator/lane_manager.hpp"
#include "common/parameter.hpp"
#include "common/exception.hpp"

namespace ipc = boost::interprocess;

 namespace IMLane {

   LaneRsrc* LaneManager::AllocRsrc(size_t shm_init_capacity) {
      auto lane_id = lane_id_counter;
      auto fullname = Parameters::GetLaneFullname(lane_id);
      auto input_sem_name = Parameters::GetLaneInputSemname(fullname);
      auto output_sem_name = Parameters::GetLaneOutputSemname(fullname);
      auto to_executor_qname = Parameters::GetLaneToQueuename(fullname);
      auto from_executor_qname = Parameters::GetLaneFromQueuename(fullname);

      auto rsrc = std::make_unique<LaneRsrc>();

      std::shared_ptr<ipc::managed_shared_memory> shm;
      ipc::interprocess_semaphore *sem_input;
      ipc::interprocess_semaphore *sem_output;
      std::shared_ptr<ipc::message_queue> to_executor_mq;
      std::shared_ptr<ipc::message_queue> from_executor_mq;

      // try free old resources first.
      InternalFreeRsrc(fullname);

      // try bulk allocation of process-shared resources.
      try {
         shm = std::make_shared<ipc::managed_shared_memory>(
            ipc::create_only, fullname.c_str(), shm_init_capacity
         );

         sem_input = shm->construct<ipc::interprocess_semaphore>(input_sem_name.c_str())(0);
         sem_output = shm->construct<ipc::interprocess_semaphore>(output_sem_name.c_str())(0);

         to_executor_mq = std::make_shared<ipc::message_queue>(ipc::create_only, to_executor_qname.c_str(), 
         Parameters::max_num_msg, Parameters::max_msg_size);
         from_executor_mq = std::make_shared<ipc::message_queue>(ipc::create_only, from_executor_qname.c_str(), 
            Parameters::max_num_msg, Parameters::max_msg_size);

      } catch (ipc::interprocess_exception & ex) {
         throw InteralException("Allocate lane failed. " + std::string(ex.what()));
      }

      rsrc->fullname = fullname;
      rsrc->shm = std::move(shm);
      rsrc->sem_input = sem_input;
      rsrc->sem_output = sem_output;
      rsrc->to_executor_mq = std::move(to_executor_mq);
      rsrc->from_executor_mq = std::move(from_executor_mq);

      resources.insert({
         fullname,
         std::move(rsrc)
      });

      lane_id_counter += 1;
      return resources[fullname].get();
   }

   void LaneManager::InternalFreeRsrc(std::string fullname) {
      auto to_executor_qname = Parameters::GetLaneToQueuename(fullname);
      auto from_executor_qname = Parameters::GetLaneFromQueuename(fullname);

      ipc::shared_memory_object::remove(fullname.c_str());
      ipc::message_queue::remove(to_executor_qname.c_str());
      ipc::message_queue::remove(from_executor_qname.c_str());
   }

   void LaneManager::FreeRsrc(std::string fullname) {
      auto lane_p = resources.find(fullname);
      if (lane_p != resources.end()) {
         auto lane_rsrc = lane_p->second.get();
         InternalFreeRsrc(fullname);
         resources.erase(lane_p);
      }
   }

   void LaneManager::FreeAllRsrc() {
      for (auto &[key, _]: resources) {
         InternalFreeRsrc(key);
      }
      resources.clear();
   }

} // IMLane