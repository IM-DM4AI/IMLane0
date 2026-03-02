/** -------------------------------------------------------------------------
 * @file include/coordinator/gateway_server.hpp
 * @date 2025-02-24
 * @brief GatewayServer for handling system exchange messages.
 * -------------------------------------------------------------------------
 */

#ifndef IMLANE_GATEWAY_SERVER_H
#define IMLANE_GATEWAY_SERVER_H

#include <unordered_map>

#include "uv.h"

#include "boost/uuid/uuid.hpp"
#include "boost/uuid/uuid_generators.hpp"
#include "boost/uuid/uuid_io.hpp"  

#include "common/messages/enums.hpp"
#include "common/logger.hpp"
#include "common/messages/dbend_msgs.hpp"
#include "common/messages/msg_wrap.hpp"

 namespace IMLane {

    namespace uuids = boost::uuids;
    
    class GatewayHandler;
    class GatewayServer;
    class Coordinator;

    using HFuncType = std::function<void(DBEndMessage<>&, GatewayHandler&)>;
    using RouteTableType = std::unordered_map<DBEndRequestKind, HFuncType>;

    using AsyncSendTask = std::function<void()>;
    using AsyncSendQueue = moodycamel::ConcurrentQueue<std::shared_ptr<AsyncSendTask>>;

    class GatewayHandler {
    public:
        GatewayHandler(GatewayServer *server, std::string session_id);
        ~GatewayHandler();

        void StartRead();
        uv_tcp_t* GetHandle();
        void SendResponse(u_int64_t id, std::string &res);
        void AsyncSendResponse(u_int64_t id, std::string &res);

    private:
        static void OnAllocBuffer(uv_handle_t *handle, size_t suggested_size, uv_buf_t *buf);
        static void OnHandleWrite(uv_write_t *req, int status);
        static void OnClose(uv_handle_t *handle);

        void OnHandleRead(uv_stream_t *client, ssize_t nread, const uv_buf_t *buf);

        uv_tcp_t handle;
        GatewayServer *server;
        std::string session_id;

        std::unique_ptr<MessageDecoder> msg_decoder;
        
        static std::unique_ptr<IMLogger> logger;
    };

    class GatewayServerContext {
    public:

    GatewayServerContext(GatewayServer * server_p): server_p(server_p) {}
    
    std::unordered_map<std::string, GatewayHandler*>* GetHandlers() {
        return &handlers;
    }

    GatewayServer *server_p;

    private:
        std::unordered_map<std::string, GatewayHandler*> handlers;
    };

    class GatewayServer {
    public:
        GatewayServer(uv_loop_t *loop);
        GatewayServer();
        ~GatewayServer();

        GatewayServer(const GatewayServer&) = delete;
        GatewayServer& operator=(const GatewayServer&) = delete;

        uv_loop_t* GetEventLoop();
        uv_async_t* GetAsyncSender(u_int64_t id);
        AsyncSendQueue* GetAsyncSendQueue();

        GatewayServerContext* GetContext();
        void SetRouteTable(std::shared_ptr<RouteTableType> table);
        std::shared_ptr<RouteTableType> GetRouteTable();

        void Serve(const char *ip, int port);
    
    private:
        uv_loop_t *event_loop;
        uv_tcp_t server;
        static void OnNewConnection(uv_stream_t *server, int status);
        
        static std::unique_ptr<IMLogger> logger;

        // route table from coordinator.
        std::shared_ptr<RouteTableType> route_table;
        
        // uuid generator.
        static uuids::random_generator uuid_generator;

        // server context manager.
        std::unique_ptr<GatewayServerContext> context;

        std::vector<uv_async_t> async_sender;
        std::unique_ptr<AsyncSendQueue> async_send_queue;

        uv_timer_t timer;
    };

 } // IMLane

 #endif
