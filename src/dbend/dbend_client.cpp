/** -------------------------------------------------------------------------
 * @file src/dbend/dbend_client.cpp
 * @date 2025-06-08
 * @brief Description of the file
 * -------------------------------------------------------------------------
 */

#include "dbend/dbend_client.hpp"

#include <iostream>

namespace IMLane {
    
    namespace  DBEnd {

        DBEndClient::DBEndClient():
        connect_completed(false),
        connected(false),
        running(false) {
            loop = (uv_loop_t*)malloc(sizeof(uv_loop_t));
            uv_loop_init(loop);

            connect_req = (uv_connect_t*)malloc(sizeof(uv_connect_t));
            connect_req->data = this;

            uv_tcp_init(loop, &handle);
            handle.data = this;

            msg_decoder = std::unique_ptr<MessageDecoder>(new MessageDecoder());
            task_queue = std::unique_ptr<AsyncSendQueue>(new AsyncSendQueue());

            task_async.data = task_queue.get();

            uv_async_init(loop, &task_async, [](uv_async_t* handle) {
                auto tq = static_cast<AsyncSendQueue*>(handle->data);
                std::shared_ptr<AsyncSendTask> task;
                while(tq->try_dequeue(task)) {
                    (*task.get())();
                    task.reset();
                }
            });

            uv_timer_init(loop, &timer);
            timer.data = task_queue.get();
            uv_timer_start(&timer, [](uv_timer_t* handle){
                auto* tq = static_cast<AsyncSendQueue*>(handle->data);
                std::shared_ptr<AsyncSendTask> task;
                while(tq->try_dequeue(task)) {
                    (*task.get())();
                    task.reset();
                }
            }, 0, 100); 
        }

        DBEndClient::~DBEndClient() {
            Disconnect();
            StopEventLoop();
            uv_loop_close(loop);
            free(loop);
            delete connect_req;
        }

        bool DBEndClient::Connect(const std::string& host, int port,
         ErrorCallback error_cb) {
            if(connected) {
                HandleError("Client already connected");
                return false;
            }

            err_cb = error_cb;
            struct sockaddr_in dest;
            uv_ip4_addr(host.c_str(), port, &dest);

            bool connect_success = false;
            int ret = uv_tcp_connect(connect_req, &handle, (const struct sockaddr*)&dest, 
                &DBEndClient::OnConnect);
            
            if (ret) {
                HandleError(uv_strerror(ret));
            } else {
                connect_success = true;
            }

            return connect_success;
        }
    
        void DBEndClient::Disconnect() {
            ExecuteInEventLoop([=](){
                if(connected) {
                    uv_close((uv_handle_t*)&handle, &DBEndClient::OnClose);
                    connected = false;
                }
            });
        }

        void DBEndClient::StartEventLoopUnblock() {
            if(running) return;

            running = true;
            event_loop_thread = std::thread(&DBEndClient::RunEventLoop, this);

            std::unique_lock<std::mutex> lock(connect_mutex);
            if(!connect_cv.wait_for(lock, std::chrono::milliseconds(5000),
             [&] () { return connect_completed; })){
                throw DBEndException("Connection Timeout");
            }
            if(!connected) {
                throw DBEndException("Connection Failed");
            }
        }

        void DBEndClient::RunEventLoop() {
            uv_run(loop, UV_RUN_DEFAULT);
        }

        void DBEndClient::ExecuteInEventLoop(std::function<void()> task) {
            if(!running) {
                // TODO: handle event loop not running
                return;
            }

            auto task_wrap = std::shared_ptr<AsyncSendTask>(new AsyncSendTask(task));
            task_queue->enqueue(std::move(task_wrap));
            uv_async_send(&task_async);
        }

        void DBEndClient::StopEventLoop() {
            if(!running) return;

            ExecuteInEventLoop([=]() {
                uv_stop(loop);
            });

            if(event_loop_thread.joinable()) {
                event_loop_thread.join();
            }

            running = false;
        }

        bool DBEndClient::IsRunning() const {
            return running;
        }

        bool DBEndClient::IsConnected() const {
            return connected;
        }

        void DBEndClient::OnConnect(uv_connect_t* req, int status) {
            auto *client = static_cast<DBEndClient*>(req->data);
            client->HandleConnect(status);
        }
        
        void DBEndClient::OnRead(uv_stream_t* stream, ssize_t nread, const uv_buf_t* buf) {
            auto *client = static_cast<DBEndClient*>(stream->data);
            client->HandleRead(nread, buf);
        }

        // unused for now
        void DBEndClient::OnWrite(uv_write_t* req, int status) {

        }

        void DBEndClient::OnClose(uv_handle_t* handle) {
            auto *client = static_cast<DBEndClient*>(handle->data);
            client->connected = false;
        }

        void DBEndClient::AllocBuffer(uv_handle_t* handle, size_t suggested_size, uv_buf_t* buf) {
            buf->base = new char[suggested_size];
            buf->len = suggested_size;
        }

        void DBEndClient::HandleConnect(int status) {
            std::lock_guard<std::mutex> lock(connect_mutex);
            connect_completed = true;

            if (status < 0) {
                connected = false;
                // HandleError(uv_strerror(status));
                return;
            }
        
            connected = true;
            int ret = uv_read_start((uv_stream_t*)&handle, &DBEndClient::AllocBuffer, &DBEndClient::OnRead);
            
            if (ret) {
                connected = false;
                // HandleError(uv_strerror(ret));
                return;
            }
            connect_cv.notify_one();
        }

        void DBEndClient::HandleRead(ssize_t nread, const uv_buf_t* buf) {
            std::unique_ptr<char[]> buffer_guard(buf->base);

            if (nread > 0) {
                std::unique_lock<std::mutex> decoder_lock(decoder_mutex);
                auto msgs = msg_decoder->feed(buf->base, nread);
                decoder_lock.unlock();
                for (auto &response: msgs) {
                    ProcessResponse(response);
                }
            } else if (nread < 0) {
                if (nread != UV_EOF) {
                    HandleError(uv_strerror(nread));
                }
                Disconnect();
            }
        }

        void DBEndClient::HandleResponse(uint64_t id, std::string &response) {
            std::lock_guard<std::mutex> lock(client_mutex);
            auto it = pending_requests.find(id);
            if (it != pending_requests.end()) {
                RequestContext* context = it->second;
                context->response = response;
                context->result_promise.set_value(std::make_pair(true, ""));
                if (context->callback) {
                    auto status = StatusMessage<>::Deserialize(response);
                    context->callback(status);
                }
            }
        }

        void DBEndClient::ProcessResponse(std::string response) {
            auto status =  StatusMessage<>::Deserialize(response);
            HandleResponse(status.req_id, response);
        }

        // TODO: a better way to handle dbend context error with err code.
        void DBEndClient::HandleError(const std::string& error) {
            if (err_cb) {
                err_cb(error);
            }
        }

        void DBEndClient::HandleWrite(WriteRequest* req, int status) {
            if (status < 0) {
                req->context->result_promise.set_value(std::make_pair(false, uv_strerror(status)));
                req->context->client_err = true;
            }

            delete req;
        }

        void DBEndClient::SyncSendRequest(const std::string& request, uint64_t rid,
             ResponseCallback callback,  int timeout_ms) {
                if (!connected) {
                    HandleError("Not connected");
                    return;
                }
            
                auto* context = new RequestContext;
                context->id = rid;
                context->request = MessageEncoder::Encode(request);
            
                {
                    std::lock_guard<std::mutex> lock(client_mutex);
                    pending_requests[context->id] = context;
                }
            
                auto* write_req = new WriteRequest;
                write_req->buffer.assign(context->request.begin(), context->request.end());
                write_req->context = context;
            
                ExecuteInEventLoop([=]() {
                    uv_buf_t buf = uv_buf_init(write_req->buffer.data(), write_req->buffer.size());
                    write_req->req.data = this;
            
                    int ret = uv_write(&write_req->req, (uv_stream_t*)&handle, &buf, 1, 
                                     [](uv_write_t* req, int status) {
                                        auto* wr = reinterpret_cast<WriteRequest*>(req);
                                        auto* client = static_cast<DBEndClient*>(wr->req.data);
                                        client->HandleWrite(wr, status);
                                     });
                    
                    if (ret) {
                        context->result_promise.set_value(std::make_pair(false, uv_strerror(ret)));
                        context->client_err = true;
                        delete write_req;
                    }
                });

                auto wait_status = context->result_future.wait_for(
                    std::chrono::milliseconds(timeout_ms));

                if (wait_status == std::future_status::ready) {
                    auto result = context->result_future.get();
                    if (result.first) {
                        auto response = context->response;
                        auto status = StatusMessage<>::Deserialize(response);
                        bool client_err = context->client_err;

                        if (!client_err && callback) {
                            callback(status);
                        }                        
                    } else {
                            HandleError(result.second);
                    }
                } else {
                    HandleError("Request timed out");
            }
            {
                std::lock_guard<std::mutex> client_lock(client_mutex);
                delete pending_requests[context->id];
                pending_requests.erase(context->id);

            }
        }

        void DBEndClient::AsyncSendRequest(const std::string& request, uint64_t rid,
             ResponseCallback callback) {
            if (!connected) {
                HandleError("Not connected");
                return;
            }
        
            auto* context = new RequestContext;
            context->id = rid;
            context->request = MessageEncoder::Encode(request);
            context->callback = callback;
        
            auto* write_req = new WriteRequest;
            write_req->buffer.assign(context->request.begin(), context->request.end());
            write_req->context = context;
        
            ExecuteInEventLoop([=]() {
                uv_buf_t buf = uv_buf_init(write_req->buffer.data(), write_req->buffer.size());
                write_req->req.data = this;
        
                int ret = uv_write(&write_req->req, (uv_stream_t*)&handle, &buf, 1, 
                                 [](uv_write_t* req, int status) {
                                    auto* wr = reinterpret_cast<WriteRequest*>(req);
                                    auto* client = static_cast<DBEndClient*>(wr->req.data);
                                    client->HandleWrite(wr, status);
                                 });
                
                delete context;
                if (ret) {
                    HandleError(uv_strerror(ret));
                }
            });            
        }

    } // DBEnd

} // IMLane