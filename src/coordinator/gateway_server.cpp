/** -------------------------------------------------------------------------
 * @file src/coordinator/gateway_server.cpp
 * @date 2025-02-24
 * @brief GatewayServer for handling system exchange messages.
 * -------------------------------------------------------------------------
 */

#include "concurrentqueue/moodycamel/concurrentqueue.h"

#include "coordinator/coordinator.hpp"
#include "coordinator/gateway_server.hpp"

#include "common/messages/dbend_msgs.hpp"
#include "common/exception.hpp"
#include "common/parameter.hpp"
#include "common/macro.hpp"

namespace IMLane {

    std::unique_ptr<IMLogger> GatewayServer::logger;
    std::unique_ptr<IMLogger> GatewayHandler::logger;
    uuids::random_generator GatewayServer::uuid_generator;
    
    uv_tcp_t* GatewayHandler::GetHandle() {
        return &handle;
    }

    GatewayHandler::GatewayHandler(GatewayServer *server, std::string session_id):
     server(server), session_id(session_id) {
        logger = IMLogger::GetLoggerByName("IMLane", "GatewayHandler");
        uv_tcp_init(server->GetEventLoop(), &handle);
        handle.data = this; 
        msg_decoder = std::make_unique<MessageDecoder>();
    }

    GatewayHandler::~GatewayHandler() {
        if(!uv_is_closing((uv_handle_t*) &handle)) {
            uv_close((uv_handle_t*) &handle, nullptr);
        }
    }
    
    void GatewayHandler::StartRead() {
        uv_read_start((uv_stream_t*) &handle,
        OnAllocBuffer, 
        [](uv_stream_t *client, ssize_t nread, const uv_buf_t *buf){
            auto gateway_handler =  static_cast<GatewayHandler*>(client->data);
            return gateway_handler->OnHandleRead(client, nread, buf);
        });
    }

    void GatewayHandler::OnAllocBuffer(uv_handle_t *handle, size_t suggested_size, uv_buf_t *buf) {
        buf->base = new char[suggested_size];
        buf->len = suggested_size;
    }

    void GatewayHandler::OnHandleWrite(uv_write_t *req, int status) {
        if (status < 0) {
            G_LOG_ERROR("Write error: {}", uv_strerror(status));
        }
        delete req;
    }

    void GatewayHandler::OnHandleRead(uv_stream_t *client, ssize_t nread, const uv_buf_t *buf) {

        if (nread > 0) {
            // auto *req = new uv_write_t;

            // Dispatch the received message.
            auto recv_data = buf->base;

            // G_LOG_DEBUG("nsize {}", nread);

            auto msgs = msg_decoder->feed(recv_data, nread);

            for(auto &msg_s: msgs) {
                auto msg =  DBEndMessage<>::Deserialize(msg_s.data(), msg_s.size());
                auto req_kind = msg.GetDBEndRequestKind();
                auto route_table = server->GetRouteTable();
    
                auto func = route_table->find(req_kind);
                G_LOG_INFO("Accept request kind {}, req id: {}.", ToString(req_kind), msg.req_id);
    
                if(func != route_table->end()) {
                    func->second(msg, *this);
                    G_LOG_INFO("Successfully process request kind {}.", ToString(req_kind));
                } else {
                    G_LOG_ERROR("Dispatch Error: DBEndRequestKind {} not available.", ToString(req_kind));
                    // TODO: return error code.
                }
            }
            
        } else if (nread < 0) {
            if (nread != UV_EOF) {
                G_LOG_ERROR("Read error: {}", uv_err_name(nread));
            }
            uv_close((uv_handle_t*) client, OnClose);
        }
    
        delete[] buf->base;
    }

    void GatewayHandler::SendResponse(u_int64_t id, std::string &res) {
        auto* req = new uv_write_t;
        auto wrap_res = MessageEncoder::Encode(res);
        auto* buf = new char[wrap_res.size()];
        memcpy(buf, wrap_res.data(), wrap_res.size());
        
        uv_buf_t uvbuf = uv_buf_init(buf, wrap_res.size());
        req->data = buf;
        uv_write(req, (uv_stream_t*)&handle, &uvbuf, 1,
            [](uv_write_t* req, int status) {
                if (status < 0) {
                    G_LOG_ERROR("Write error: {}", uv_strerror(status));
                }
                auto buf = static_cast<char*>(req->data);
                delete[] buf;
                delete req;
        });
    }

    void GatewayHandler::AsyncSendResponse(u_int64_t id, std::string &res) {
        auto async = server->GetAsyncSender(id);
        auto tq = server->GetAsyncSendQueue();
        auto task = std::make_shared<AsyncSendTask>(std::bind(&GatewayHandler::SendResponse, this, id, res));
        if(tq->enqueue(std::move(task))) {
        } else {
            G_LOG_ERROR("try send {} failed", id);
        }
        uv_async_send(async);
    }

    void GatewayHandler::OnClose(uv_handle_t *handle) {
        auto gateway_handler = static_cast<GatewayHandler*>(handle->data);
        auto server_context = gateway_handler->server->GetContext();
        auto handlers = server_context->GetHandlers();

        handlers->erase(gateway_handler->session_id);
        delete gateway_handler;
    }

    GatewayServer::GatewayServer(uv_loop_t *loop): event_loop(loop) {
        uv_tcp_init(event_loop, &server);
        context = std::make_unique<GatewayServerContext>(this);

        async_send_queue = std::make_unique<AsyncSendQueue>();

        async_sender.reserve(Parameters::async_c_num);

        for(int i = 0; i < Parameters::async_c_num; i++) {
            async_sender.emplace_back();
            async_sender[i].data = async_send_queue.get();
            uv_async_init(event_loop, &async_sender[i], [](uv_async_t* handle){
                auto* tq = static_cast<AsyncSendQueue*>(handle->data);
                std::shared_ptr<AsyncSendTask> task;
                while(tq->try_dequeue(task)) {
                    (*task.get())();
                    task.reset();
                }
            });
        }

        uv_timer_init(loop, &timer);
        timer.data = async_send_queue.get();
        uv_timer_start(&timer, [](uv_timer_t* handle){
            auto* tq = static_cast<AsyncSendQueue*>(handle->data);
            std::shared_ptr<AsyncSendTask> task;
            while(tq->try_dequeue(task)) {
                (*task.get())();
                task.reset();
            }
        }, 0, Parameters::timer_check_interval); 

        server.data = context.get();
    }

    GatewayServer::GatewayServer(): 
    GatewayServer(uv_default_loop()) {}

    GatewayServer::~GatewayServer() {
        uv_close((uv_handle_t*) &server, nullptr);
    }

    uv_loop_t* GatewayServer::GetEventLoop() {
        return event_loop;
    }

    uv_async_t* GatewayServer::GetAsyncSender(u_int64_t id) {
        return &async_sender[id%(async_sender.size())];
    }

    AsyncSendQueue* GatewayServer::GetAsyncSendQueue() {
        return async_send_queue.get();
    }

    void GatewayServer::OnNewConnection(uv_stream_t *server, int status) {
        if (status < 0) {
            G_LOG_WITH_THROW("New connection error: {}", GatewayException, std::string(uv_strerror(status)));
            return;
        }
    
        auto gateway_server_context = static_cast<GatewayServerContext*>(server->data);
        auto gateway_server = gateway_server_context->server_p;
        auto handlers = gateway_server_context->GetHandlers();

        std::string session_id = uuids::to_string(uuid_generator());
        auto *gateway_handler = new GatewayHandler(gateway_server, session_id);

        handlers->insert({
            session_id,
            gateway_handler
        });
    
        if (uv_accept(server, (uv_stream_t*) gateway_handler->GetHandle()) == 0) {
            gateway_handler->StartRead();
        } else {
            delete gateway_handler;
        }
    }

    GatewayServerContext* GatewayServer::GetContext() {
        return context.get();
    }

    void GatewayServer::SetRouteTable(std::shared_ptr<RouteTableType> table) {
       route_table = table;
    }

    std::shared_ptr<RouteTableType> GatewayServer::GetRouteTable() {
        return route_table;
    }

    void GatewayServer::Serve(const char *ip, int port) {
        logger = IMLogger::GetLoggerByName("IMLane", "GatewayServer");
        sockaddr_in addr;
        uv_ip4_addr(ip, port, &addr);
        uv_tcp_bind(&server, (const sockaddr*)&addr, 0);
    
        int r = uv_listen((uv_stream_t*) &server, Parameters::default_backlog, OnNewConnection);
        if (r) {
            G_LOG_WITH_THROW("Listen error: {}", GatewayException, std::string(uv_strerror(r)));
        }
        G_LOG_INFO("Server listening on {}:{}", ip, port);

        // run the event loop until socket is closed.
        uv_run(event_loop, UV_RUN_DEFAULT);

        uv_loop_close(event_loop);
    }

} // IMLane