/** -------------------------------------------------------------------------
 * @file include/dbend/dbend_context.hpp
 * @date 2025-06-05
 * @brief Description of the file
 * -------------------------------------------------------------------------
 */
#ifndef IMLANE_DBEND_CONTEXT_H
#define IMLANE_DBEND_CONTEXT_H

#include <memory>
#include <mutex>
#include <atomic>
#include <functional> 
#include <vector>
#include <future>
#include <thread>
#include <string>

#define DBEND_CONTEXT_ALLOW_COMPILE 1

#ifdef IMLANE_DBEND_CPP
#include "dbend/cpp/table_converter.hpp"
#include "common/shm/arrow_cpp_exchange.hpp"

#else
#ifdef IMLANE_DBEND_C
#include "dbend/c/table_converter.hpp"
#include "common/shm/arrow_c_exchange.hpp"

#else
#undef DBEND_CONTEXT_ALLOW_COMPILE
#define DBEND_CONTEXT_ALLOW_COMPILE 0

#endif

#endif

#if DBEND_CONTEXT_ALLOW_COMPILE

#include "dbend/dbend_client.hpp"
#include "dbend/parameter.hpp"

#include "common/messages/enums.hpp"
#include "common/messages/dbend_msgs.hpp"
#include "common/shm/managed_sync_rw_shm.hpp"

#include "concurrentqueue/moodycamel/concurrentqueue.h"
#include "concurrentqueue/moodycamel/lightweightsemaphore.h"

namespace IMLane {

    namespace DBEnd {

        struct LaneBundle {
            std::shared_ptr<ManagedSyncRWShm> shm;
            std::unique_ptr<ArrowExchange> exchange;
        };

        class DBEndContext;

        struct TaskThreadPool;

        template <typename ARGS_TYPE, typename RET_TYPE>
        class ExecFuncContext {
        public:
            ContextStatus push_status;
            ContextStatus pull_status;
            LaneBundle *lane;
            DBEndContext *dbend_ctx;
            std::string fullname;
            std::string alias;

            ARGS_TYPE *call_args;
            RET_TYPE *ret;

            ExecFuncContext(DBEndContext *dbend_ctx): dbend_ctx(dbend_ctx) {
                push_status = ContextStatus::Ok();
            };

            void SetPushStatus(ContextStatus push_status);
            
            void SetData(ARGS_TYPE *call_args, RET_TYPE *ret);
            void SetValues(LaneBundle *lane, std::string &fullname);
            bool ExecuteFuncTryPull();
            void ExecuteFuncPull();
        };

        class ExecAsyncFuncContext{
        public:
            std::future<void> task;
            ExecAsyncFuncContext(std::future<void> &&t): task(std::move(t)){};
            bool ExecuteAsyncFuncTryPull(){
                return task.wait_for(std::chrono::seconds(0)) == std::future_status::ready;
            }
            void ExecuteAsyncFuncPull(){
                task.wait();
            }
        };
    
        // IMLane setting information used for
        // guiding the execution behavior of dbend 
        struct IMSettings {
            int n_executors;
            // TODO: maybe add core aware schedling info
        };

        // Hints for guiding the scheduling of IMLane
        struct SchedHint {
            int core_id;
            SchedHint() {
                core_id = INVALID_CORE_ID;
            }
        };
        using FunctionalQueueType = moodycamel::ConcurrentQueue<std::function<void()>>;
        using LightSemType = moodycamel::LightweightSemaphore;
        // Thread pool for task execution
        class TaskThreadPool {
        public:

            static std::shared_ptr<TaskThreadPool>& GetInstancePtr(int sys_core = std::thread::hardware_concurrency()) {
                if (sys_core < std::thread::hardware_concurrency() * 2) {
                    sys_core = sys_core + 2;
                } else {
                    sys_core = std::thread::hardware_concurrency() * 2;
                }
                static std::shared_ptr<TaskThreadPool> instance_ptr = std::shared_ptr<TaskThreadPool>(new TaskThreadPool(sys_core));
                return instance_ptr;
            }
            static TaskThreadPool& instance(int sys_core = std::thread::hardware_concurrency()) {
                auto& instance_ptr = GetInstancePtr(sys_core);
                return *instance_ptr;
            }

            static void ResetInstance(int sys_core) {
                auto& instance_ptr = GetInstancePtr();
                instance_ptr = std::shared_ptr<TaskThreadPool>(new TaskThreadPool(sys_core));
            }

            TaskThreadPool(const TaskThreadPool&) = delete;
            TaskThreadPool& operator=(const TaskThreadPool&) = delete;

            int sys_cpu_core_nums; // number of lanes
            std::vector<std::unique_ptr<std::thread>> workers; // threads pool
            std::unique_ptr<FunctionalQueueType> function_queue; // queue for execution function
            std::unique_ptr<LightSemType> function_semaphore;
            std::atomic<bool> async_stop;
        private:
            TaskThreadPool(int sys_core) 
                : sys_cpu_core_nums(sys_core), async_stop(false) {
                function_semaphore = std::unique_ptr<LightSemType>(new LightSemType());
                function_queue = std::unique_ptr<FunctionalQueueType>(new FunctionalQueueType(sys_cpu_core_nums));
                for (int i = 0; i < sys_cpu_core_nums; i++) {
                    workers.emplace_back(std::unique_ptr<std::thread>(new std::thread([this] {
                        while (!this->async_stop) {
                            this->function_semaphore->wait();
                            std::function<void()> task;
                            if (this->function_queue->try_dequeue(task)) {
                                task();
                            }
                        }
                    })));
                }
            }
        public:
            ~TaskThreadPool() {
                async_stop = true;
                function_semaphore->signal(workers.size());
                for (auto &worker : workers) {
                    worker->join();
                }
                workers.clear();
            }
        };
        
        // DBEndContext is a global level variable, 
        // may contain some shared state across threads. 
        class DBEndContext {
        public:
            DBEndContext();
            ~DBEndContext();

            DBEndContext(const DBEndContext&) = delete;
            DBEndContext& operator=(const DBEndContext&) = delete;

            ContextStatus Setup(const std::string &host, int port);
            ContextStatus Setup(const std::string &con_str);
            // using default arguments.
            ContextStatus Setup();

            ContextStatus RegisterFunction(const std::string &mod_path,
             const std::string &func_name, const std::string &alias);

            // Sync the settings from server side
            void SyncSettings();

            template <typename ARGS_TYPE, typename RET_TYPE>
            ContextStatus ExecuteFunction(const std::string &alias, 
                ARGS_TYPE &args, RET_TYPE &ret, SchedHint *hint = nullptr, 
                 const std::string &job_id = "");

            template <typename ARGS_TYPE, typename RET_TYPE>
            std::shared_ptr<ExecFuncContext<ARGS_TYPE,RET_TYPE>> ExecuteFunctionPush(const std::string &alias, 
                     ARGS_TYPE &args, RET_TYPE &ret, SchedHint *hint = nullptr, const std::string &job_id = "");
            
            template <class F, class... Args>
            std::unique_ptr<ExecAsyncFuncContext> ExecuteAsyncFuncPush(F &&f, Args &&...args);

            void ConnectionTest();

            void SchedLaneRound();

            DBEndClient* GetClient() {
                return client.get();
            }

            uint64_t AquireRequestId() {
                return ++request_id_counter;
            }

            IMSettings GetSettings();

            // Pull fullnames of available lanes, and construct lane bundle
            void AcquireLanes();
            void HandleAcquireLanes(StatusMessage<> &status);
            
            static void HandleClientError(const std::string& err);
            static void HandleConnectionTest(StatusMessage<> &status);

            void HandleSchedLaneRound(StatusMessage<> &status);

            void HandleRegisterFunc(StatusMessage<> &status);

            template <typename ARGS_TYPE, typename RET_TYPE>
            void HandleExecuteFunc(StatusMessage<> &status, std::string alias, ARGS_TYPE &args, RET_TYPE &ret);

            template <typename ARGS_TYPE, typename RET_TYPE>
            void HandleExecuteFuncPush(StatusMessage<> &status, std::string alias, ARGS_TYPE &args, RET_TYPE &ret, 
                ExecFuncContext<ARGS_TYPE,RET_TYPE>* exec_ctx);

            void HandleLaneRestore(StatusMessage<> &status);
            
        private:
            std::unique_ptr<DBEndClient> client;

            std::unordered_map<std::string, std::unique_ptr<LaneBundle>> cached_lane;

            int max_instances_per_func;

            // mutex for protecting context global state
            std::mutex context_mutex;

            std::atomic<uint64_t> request_id_counter;
        };

        constexpr const char* default_host = "127.0.0.1";
        constexpr const int default_port = 7086;

        inline DBEndContext::DBEndContext():
        client(std::unique_ptr<DBEndClient>(new DBEndClient())), request_id_counter(0) {}

        inline DBEndContext::~DBEndContext() {}

        inline void DBEndContext::HandleClientError(const std::string& err) {
            throw DBEndException("Client Error: " + err);
        }
        
        inline ContextStatus DBEndContext::Setup(const std::string &host, int port) {
            try {
                client->Connect(host, port, HandleClientError);
                client->StartEventLoopUnblock();
                
                ConnectionTest();
                AcquireLanes();
                
            } catch (DBEndException &ex) {
                return ContextStatus::Error(ex.Err());
            }
            return ContextStatus::Ok();
        }

        inline ContextStatus DBEndContext::Setup(const std::string &con_str) {

            return ContextStatus::Ok();
        }

        inline ContextStatus DBEndContext::Setup() {
            auto host_str = std::string(default_host);
            return Setup(host_str, default_port);
        }

        inline void DBEndContext::SyncSettings() {
            cached_lane.clear();
            AcquireLanes();
            TaskThreadPool::ResetInstance(max_instances_per_func);
        }

        inline ContextStatus DBEndContext::RegisterFunction(const std::string &mod_path,
        const std::string &func_name, const std::string &alias) {
            uint64_t rid = ++request_id_counter;
            DBEndMessage<LoadFunctionArgs> msg;
            LoadFunctionArgs bargs;

            bargs.py_func_kind = int(PyFunctionKind::MODULE);
            bargs.module_path = mod_path;
            bargs.func_name = func_name;

            msg.req_kind = int(DBEndRequestKind::LoadFunction);
            msg.req_id = rid;
            msg.body = bargs; 
            msg.body.func_alias = alias;

            auto msg_s = msg.Serialize();

            auto handler = std::bind(&DBEndContext::HandleRegisterFunc, this, std::placeholders::_1);
            try {
                client->SyncSendRequest(msg_s, rid, handler);

            } catch (DBEndException & ex) {
                return ContextStatus::Error(ex.Err());
            }

            return ContextStatus::Ok();
        }

        inline void DBEndContext::ConnectionTest() {
            uint64_t rid = ++request_id_counter;

            DBEndMessage<TestArgs> msg;
            
            msg.req_kind = int(DBEndRequestKind::TestConnect);
            msg.req_id = rid;
            
            auto msg_s = msg.Serialize();

            client->SyncSendRequest(msg_s, rid, HandleConnectionTest);
        }

        inline void DBEndContext::SchedLaneRound() {
            uint64_t rid = ++request_id_counter;
            DBEndMessage<SchedLaneArgs> msg;
            
            msg.req_kind = int(DBEndRequestKind::SchedLaneRound);
            msg.req_id = rid;
            
            auto msg_s = msg.Serialize();

            auto handler = std::bind(&DBEndContext::HandleSchedLaneRound, this, std::placeholders::_1);
            client->SyncSendRequest(msg_s, rid, handler);

        }

        inline void DBEndContext::AcquireLanes() {
            uint64_t rid = ++request_id_counter;

            DBEndMessage<AcquireFullnamesArgs> msg;
            
            msg.req_kind = int(DBEndRequestKind::AcquireFullnames);
            msg.req_id = rid;

            auto msg_s = msg.Serialize();

            auto handler = std::bind(&DBEndContext::HandleAcquireLanes, this, std::placeholders::_1);
            client->SyncSendRequest(msg_s, rid, handler);
        }

        inline void DBEndContext::HandleAcquireLanes(StatusMessage<> &status) {
            if(status.GetReturnCode() != ReturnCode::OK) {
                auto err = status.Extract<StatusExtraString>();
                throw DBEndException("Coordinator Error: "+ err);
            }

            auto lane_names = status.Extract<StatusAcquireFullnames>().fullnames;
            auto max_instances = status.Extract<StatusAcquireFullnames>().max_instances_per_func;
            max_instances = (max_instances <= std::thread::hardware_concurrency()*2) ? max_instances+2: std::thread::hardware_concurrency()*2;
            max_instances_per_func = max_instances;
            for(auto &name: lane_names) {
                auto lane_bundle = std::unique_ptr<LaneBundle>(new LaneBundle());

                auto shm_manager = std::shared_ptr<ManagedSyncRWShm>(new ManagedSyncRWShm(name));

                try {
                    shm_manager->Mount();
                } catch (InteralException &ex) {
                    throw DBEndException("Mount Lane Error.");
                }

                lane_bundle->shm = shm_manager;
                lane_bundle->exchange = std::unique_ptr<ArrowExchange>(new ArrowExchange(shm_manager));

                cached_lane.insert({
                    name,
                    std::move(lane_bundle)
                });
            }
        }

        inline void DBEndContext::HandleLaneRestore(StatusMessage<> &status) {
            if(status.GetReturnCode() != ReturnCode::OK) {
                auto err = status.Extract<StatusExtraString>();
                throw DBEndException("Coordinator Error: "+ err);
            }
        }

        inline void DBEndContext::HandleRegisterFunc(StatusMessage<> &status) {
            if(status.GetReturnCode() != ReturnCode::OK) {
                auto err = status.Extract<StatusExtraString>();
                throw DBEndException("Coordinator Error: "+ err);
            }

        }

        inline void DBEndContext::HandleConnectionTest(StatusMessage<> &status) {
            if(status.GetReturnCode() != ReturnCode::OK) {
                auto err = status.Extract<StatusExtraString>();
                throw DBEndException("Coordinator Error: "+ err);
            }
        }

        inline void DBEndContext::HandleSchedLaneRound(StatusMessage<> &status) {
            if(status.GetReturnCode() != ReturnCode::OK) {
                auto err = status.Extract<StatusExtraString>();
                throw DBEndException("Coordinator Error: "+ err);
            }

            // lane is successfully scheduled to the dbend
            auto lane_info = status.Extract<StatusSchedLane>();
            auto fullname = lane_info.fullname;

            // restore the contention of lane resource
            uint64_t rid = ++request_id_counter;
            DBEndMessage<RestoreLaneArgs> msg;
            RestoreLaneArgs bargs;

            bargs.fullname = fullname;
            bargs.alias = "";

            msg.req_kind = int(DBEndRequestKind::RestoreLane);
            msg.req_id = rid;
            msg.body = bargs;

            auto msg_s = msg.Serialize();

            auto handler = std::bind(&DBEndContext::HandleLaneRestore, this, std::placeholders::_1);

            client->AsyncSendRequest(msg_s, rid, handler);
        }

        inline IMSettings DBEndContext::GetSettings() {
            IMSettings settings;
            settings.n_executors = max_instances_per_func;
            return settings;
        }

        template <typename ARGS_TYPE, typename RET_TYPE>
        inline ContextStatus DBEndContext::ExecuteFunction(const std::string &alias, 
            ARGS_TYPE &args, RET_TYPE &ret,  SchedHint *hint, const std::string &job_id) {
            uint64_t rid = ++request_id_counter;
            DBEndMessage<SchedLaneArgs> msg;
            SchedLaneArgs bargs;
            ExecFuncArgs fargs;

            fargs.func_alias = alias;

            bargs.job_id = job_id;
            bargs.func = fargs;
            if (hint) {
                bargs.core_id = hint->core_id;
            }

            msg.req_kind = int(DBEndRequestKind::SchedLane);
            msg.req_id = rid;
            msg.body = bargs;

            auto msg_s = msg.Serialize();
            auto handler = std::bind(&DBEndContext::HandleExecuteFunc<ARGS_TYPE, RET_TYPE>,
                 this, std::placeholders::_1, alias, std::ref(args), std::ref(ret));

            try {
                client->SyncSendRequest(msg_s, rid, handler, 0xfffff);

            } catch (DBEndException & ex) {
                return ContextStatus::Error(ex.Err());
            }

            return ContextStatus::Ok();
        }

        template <typename ARGS_TYPE, typename RET_TYPE>
        inline void DBEndContext::HandleExecuteFunc(StatusMessage<> &status, std::string alias, ARGS_TYPE &args, RET_TYPE &ret) {
            if(status.GetReturnCode() != ReturnCode::OK) {
                auto err = status.Extract<StatusExtraString>();
                throw DBEndException("Coordinator Error: "+ err);
            }

            // lane is successfully scheduled to the dbend
            auto lane_info = status.Extract<StatusSchedLane>();
            auto fullname = lane_info.fullname;

            auto it = cached_lane.find(fullname);
            if(it == cached_lane.end()) {
                throw DBEndException("Can not find lane by fullname: "+ fullname);
            }

            // convert args and write it to the shm
            auto &lane = it->second;
            auto lane_exchange = lane->exchange.get();
            auto lane_shm = lane->shm;
            auto itable_name = GetExchangeInputTableName(fullname);
            auto otable_name = GetExchangeOutputTableName(fullname);
            
            TableConverter<ARGS_TYPE,RET_TYPE> tbl_converter;

            auto iex_tbl = tbl_converter.ConvertToExchange(&args);
            
            lane_exchange->WriteTableToMemory(iex_tbl, itable_name);
            lane_shm->sem_input->post();

            // wait for func execution result
            lane_shm->sem_output->wait();
            auto oex_tbl = lane_exchange->ReadTableFromMemory(otable_name);

            tbl_converter.ConvertFromExchange(oex_tbl, ret);

            lane_shm->DeconstructObject<char>(itable_name);
            lane_shm->DeconstructObject<char>(otable_name);

            // restore the contention of lane resource after func execution
            uint64_t rid = ++request_id_counter;
            DBEndMessage<RestoreLaneArgs> msg;
            RestoreLaneArgs bargs;

            bargs.fullname = fullname;
            bargs.alias = alias;

            msg.req_kind = int(DBEndRequestKind::RestoreLane);
            msg.req_id = rid;
            msg.body = bargs;

            auto msg_s = msg.Serialize();

            auto handler = std::bind(&DBEndContext::HandleLaneRestore, this, std::placeholders::_1);

            client->AsyncSendRequest(msg_s, rid, handler);

        }

        template <typename ARGS_TYPE, typename RET_TYPE>
        inline void DBEndContext::HandleExecuteFuncPush(StatusMessage<> &status, std::string alias, ARGS_TYPE &args, 
        RET_TYPE &ret, ExecFuncContext<ARGS_TYPE,RET_TYPE>* exec_ctx) {
            if(status.GetReturnCode() != ReturnCode::OK) {
                auto err = status.Extract<StatusExtraString>();
                throw DBEndException("Coordinator Error: "+ err);
            }

            // lane is successfully scheduled to the dbend
            auto lane_info = status.Extract<StatusSchedLane>();
            auto fullname = lane_info.fullname;

            auto it = cached_lane.find(fullname);
            if(it == cached_lane.end()) {
                throw DBEndException("Can not find lane by fullname: "+ fullname);
            }

            // convert args and write it to the shm
            auto &lane = it->second;
            auto lane_exchange = lane->exchange.get();
            auto lane_shm = lane->shm;
            auto itable_name = GetExchangeInputTableName(fullname);
            
            TableConverter<ARGS_TYPE,RET_TYPE> tbl_converter;

            auto iex_tbl = tbl_converter.ConvertToExchange(&args);
            
            lane_exchange->WriteTableToMemory(iex_tbl, itable_name);
            lane_shm->sem_input->post();

            exec_ctx->SetData(&args, &ret);
            exec_ctx->SetValues(lane.get(), fullname);
            exec_ctx->alias = alias;
        }
        
        template <typename ARGS_TYPE, typename RET_TYPE>
        inline std::shared_ptr<ExecFuncContext<ARGS_TYPE,RET_TYPE>> DBEndContext::ExecuteFunctionPush(const std::string &alias, 
        ARGS_TYPE &args, RET_TYPE &ret, SchedHint *hint, const std::string &job_id) {
            uint64_t rid = ++request_id_counter;
            DBEndMessage<SchedLaneArgs> msg;
            SchedLaneArgs bargs;
            ExecFuncArgs fargs;
    
            fargs.func_alias = alias;
    
            bargs.job_id = job_id;
            bargs.func = fargs;
            if (hint) {
                bargs.core_id = hint->core_id;
            }
    
            msg.req_kind = int(DBEndRequestKind::SchedLane);
            msg.req_id = rid;
            msg.body = bargs;

            auto exec_context = std::shared_ptr<ExecFuncContext<ARGS_TYPE,RET_TYPE>>(new ExecFuncContext<ARGS_TYPE,RET_TYPE>(this));
    
            auto msg_s = msg.Serialize();
            auto handler = std::bind(&DBEndContext::HandleExecuteFuncPush<ARGS_TYPE, RET_TYPE>,
                 this, std::placeholders::_1, alias, std::ref(args), std::ref(ret), exec_context.get());
    
            try {
                client->SyncSendRequest(msg_s, rid, handler, 0xfffff);
            } catch (DBEndException & ex) {
                exec_context->SetPushStatus(ContextStatus::Error(ex.Err()));
                return exec_context;
            }
    
            return exec_context;
        }

        template <class F, class... Args>
        std::unique_ptr<ExecAsyncFuncContext> DBEndContext::ExecuteAsyncFuncPush(F &&f, Args &&...args){
            auto &pool = TaskThreadPool::instance(max_instances_per_func);
            if (pool.async_stop) {
                throw std::runtime_error("ExecuteTasktryPush on stopped ThreadPool");
            }
            auto task = std::make_shared<std::packaged_task<void()>>(
                std::bind(std::forward<F>(f),std::forward<Args>(args)...));

            std::future<void> task_future = task->get_future();

            bool success = pool.function_queue->enqueue([task]() { (*task)(); });
            if (success) {
                pool.function_semaphore->signal(pool.workers.size());
                auto ctx = std::unique_ptr<ExecAsyncFuncContext>(
                    new ExecAsyncFuncContext(std::move(task_future))
                );
                if(ctx == nullptr){
                    throw std::runtime_error("ExecuteTasktryPush create ExecAsyncFuncContext failed");
                }
                return ctx; 
            }else{
                throw std::runtime_error("ExecuteTasktryPush create future failed");
            }
            return nullptr;
        }


        template <typename ARGS_TYPE, typename RET_TYPE>
        inline void ExecFuncContext<ARGS_TYPE,RET_TYPE>::SetPushStatus(ContextStatus push_status) {
            this->push_status = push_status; 
        }

        
        template <typename ARGS_TYPE, typename RET_TYPE>
        inline void ExecFuncContext<ARGS_TYPE,RET_TYPE>::SetData(ARGS_TYPE *call_args, RET_TYPE *ret) {
            this->call_args = call_args;
            this->ret = ret;
        }
        
        template <typename ARGS_TYPE, typename RET_TYPE>
        inline void ExecFuncContext<ARGS_TYPE,RET_TYPE>::SetValues(LaneBundle *lane, 
            std::string &fullname) {
            this->lane = lane;
            this->fullname = fullname;
        }

        template <typename ARGS_TYPE, typename RET_TYPE>
        inline bool ExecFuncContext<ARGS_TYPE,RET_TYPE>::ExecuteFuncTryPull() {

            auto lane_shm = lane->shm.get();
            auto lane_exchange = lane->exchange.get();

            // try wait for func execution result
            bool flag = lane_shm->sem_output->try_wait();
            if(flag) {
                auto itable_name = GetExchangeInputTableName(fullname);
                auto otable_name = GetExchangeOutputTableName(fullname);
                auto client = dbend_ctx->GetClient();

                TableConverter<ARGS_TYPE, RET_TYPE> tbl_converter;

                auto oex_tbl = lane_exchange->ReadTableFromMemory(otable_name);
        
                RET_TYPE &ret_ref = *ret;
                
                tbl_converter.ConvertFromExchange(oex_tbl, ret_ref);
            
                lane_shm->DeconstructObject<char>(itable_name);
                lane_shm->DeconstructObject<char>(otable_name);
            
                // restore the contention of lane resource after func execution
                uint64_t rid = dbend_ctx->AquireRequestId();
                DBEndMessage<RestoreLaneArgs> msg;
                RestoreLaneArgs bargs;
            
                bargs.fullname = fullname;
                bargs.alias = alias;
            
                msg.req_kind = int(DBEndRequestKind::RestoreLane);
                msg.req_id = rid;
                msg.body = bargs;
            
                auto msg_s = msg.Serialize();
            
                auto handler = std::bind(&DBEndContext::HandleLaneRestore, dbend_ctx, std::placeholders::_1);

                try {
                    client->AsyncSendRequest(msg_s, rid, handler);
                } catch(DBEndException &ex) {
                    pull_status = ContextStatus::Error(ex.Err());
                }
            }
            return flag;
        }

        template <typename ARGS_TYPE, typename RET_TYPE>
        inline void ExecFuncContext<ARGS_TYPE,RET_TYPE>::ExecuteFuncPull() {

            auto lane_shm = lane->shm.get();
            auto lane_exchange = lane->exchange.get();

            // wait for func execution result
            lane_shm->sem_output->wait();
            auto itable_name = GetExchangeInputTableName(fullname);
            auto otable_name = GetExchangeOutputTableName(fullname);
            auto client = dbend_ctx->GetClient();

            TableConverter<ARGS_TYPE, RET_TYPE> tbl_converter;

            auto oex_tbl = lane_exchange->ReadTableFromMemory(otable_name);
        
            RET_TYPE &ret_ref = *ret;
            
            tbl_converter.ConvertFromExchange(oex_tbl, ret_ref);
            
            lane_shm->DeconstructObject<char>(itable_name);
            lane_shm->DeconstructObject<char>(otable_name);
            
            // restore the contention of lane resource after func execution
            uint64_t rid = dbend_ctx->AquireRequestId();
            DBEndMessage<RestoreLaneArgs> msg;
            RestoreLaneArgs bargs;
            
            bargs.fullname = fullname;
            bargs.alias = alias;
            
            msg.req_kind = int(DBEndRequestKind::RestoreLane);
            msg.req_id = rid;
            msg.body = bargs;
            
            auto msg_s = msg.Serialize();
            
            auto handler = std::bind(&DBEndContext::HandleLaneRestore, dbend_ctx, std::placeholders::_1);

            try {
                client->AsyncSendRequest(msg_s, rid, handler);
            } catch(DBEndException &ex) {
                pull_status = ContextStatus::Error(ex.Err());
            }
        }
    
    } // DBEnd

} // IMLane

#else
static_assert(0, "Do not allow compile the dbend_context.cpp, perhaps no language binding.");
#endif

#endif