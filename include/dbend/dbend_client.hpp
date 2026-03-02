/** -------------------------------------------------------------------------
 * @file include/dbend/dbend_client.hpp
 * @date 2025-06-08
 * @brief Description of the file
 * -------------------------------------------------------------------------
 */

#ifndef IMLANE_DBEND_CLIENT_H
#define IMLANE_DBEND_CLIENT_H

#include <string>
#include <vector>
#include <thread>
#include <mutex>
#include <condition_variable>
#include <atomic>
#include <unordered_map>
#include <functional>
#include <future>

#include "concurrentqueue/moodycamel/concurrentqueue.h"

#include "uv.h"

#include "dbend/context_status.hpp"
#include "common/messages/dbend_msgs.hpp"
#include "common/messages/status_msgs.hpp"
#include "common/messages/msg_wrap.hpp"


namespace IMLane {
    
    namespace  DBEnd {
        using ErrorCallback = std::function<void(const std::string&)>;
        using ResponseCallback = std::function<void(StatusMessage<>&)>;

        using AsyncSendTask = std::function<void()>;
        using AsyncSendQueue = moodycamel::ConcurrentQueue<std::shared_ptr<AsyncSendTask>>;

        class DBEndClient {
        public:
            DBEndClient();
            ~DBEndClient();

            DBEndClient(const DBEndClient&) = delete;
            DBEndClient& operator=(const DBEndClient&) = delete;

            // Try connect to the Coordinator Server
            bool Connect(const std::string& host, int port, ErrorCallback error_cb = nullptr);

            // Sync send requset and wait for the results, then handle results in the callback 
            // Is setting the timeout for 5 sec enough? 
            void SyncSendRequest(const std::string& request, uint64_t rid, ResponseCallback callback = nullptr, int timeout_ms = 5000);

            // Async send request, handle results in the callback
            void AsyncSendRequest(const std::string& request, uint64_t rid, ResponseCallback callback = nullptr);

            // Try disconnect with the Coordinator Server
            void Disconnect();

            // Start the libuv event loop in a standalone thead
            void StartEventLoopUnblock();

            // Stop the libuv event loop
            void StopEventLoop();

            bool IsRunning() const;
            bool IsConnected() const;

        private:
            struct RequestContext {
                uint64_t id;
                std::string request;
                ResponseCallback callback;
                std::promise<std::pair<bool, std::string>> result_promise;
                std::future<std::pair<bool, std::string>> result_future;
                std::string response;

                bool client_err;

                RequestContext(): result_future(result_promise.get_future()) {
                    client_err = false;
                }
            };

            struct WriteRequest {
                uv_write_t req;
                std::vector<char> buffer;
                RequestContext* context;
            };

            uv_loop_t* loop;
            uv_tcp_t handle;

            uv_connect_t* connect_req;
            std::mutex connect_mutex;
            std::condition_variable connect_cv;
            bool connect_completed;

            std::atomic<bool> connected;
            std::atomic<bool> running;
            std::thread event_loop_thread;
            std::mutex client_mutex;

            uv_async_t task_async;
            uv_timer_t timer;
            std::unique_ptr<AsyncSendQueue> task_queue;

            ErrorCallback err_cb;
            std::unordered_map<uint64_t, RequestContext*> pending_requests;

            std::unique_ptr<MessageDecoder> msg_decoder;
            std::mutex decoder_mutex;
            
            static void OnConnect(uv_connect_t* req, int status);
            static void OnRead(uv_stream_t* stream, ssize_t nread, const uv_buf_t* buf);
            static void OnWrite(uv_write_t* req, int status);
            static void OnClose(uv_handle_t* handle);
            static void AllocBuffer(uv_handle_t* handle, size_t suggested_size, uv_buf_t* buf);

            void HandleConnect(int status);
            void HandleRead(ssize_t nread, const uv_buf_t* buf);
            void HandleWrite(WriteRequest* req, int status);
            void HandleResponse(uint64_t id, std::string &response);
            void HandleError(const std::string& error);

            void RunEventLoop();
            void ExecuteInEventLoop(std::function<void()> task);
            void ProcessResponse(std::string response);

        };    
    
    } // DBEnd

} // IMLane

#endif