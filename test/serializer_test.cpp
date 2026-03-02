#include <tuple>

#include "common/messages/task_msgs.hpp"
#include "common/messages/dbend_msgs.hpp"
#include "fmt/core.h"
#include "msgpack.hpp"

class Object {
    public:
        int a;
        std::string msg;

        MSGPACK_DEFINE(a, msg)
};

int main() {
    Object obj;
    obj.a = 1;
    obj.msg = "msg";

    msgpack::sbuffer sbuf;
    msgpack::pack(sbuf, obj);
    auto b = std::string(sbuf.data());

    Object c;
    
    msgpack::unpack(b.data(), b.size())->convert(c);

    fmt::println(c.msg);

    std::tuple<int, IMLane::LoadFunctionArgs> t_msg(1, {
        .module_path = "lane"
    });

    msgpack::sbuffer stbuf;
    msgpack::pack(stbuf, t_msg);

    auto ret = msgpack::unpack(stbuf.data(), stbuf.size());

    auto my_msg = std::tuple<int, IMLane::LoadFunctionArgs>();
    ret->convert(my_msg);

    auto a = std::get<1>(my_msg).module_path;

    fmt::println(a);

    IMLane::TaskMessage<IMLane::LoadFunctionArgs> c_msg;
    c_msg.body.py_func_kind = 0;
    c_msg.body.module_path = "lane";

    auto msg_bytes = c_msg.Serialize();

    auto j_msg = IMLane::TaskMessage<>::Deserialize(msg_bytes.data(), msg_bytes.size());

    fmt::println(j_msg.Extract<IMLane::LoadFunctionArgs>().module_path);

    IMLane::ExecFuncArgs func_args;
    func_args.func_alias = "Hello func.";
    IMLane::DBEndMessage<IMLane::ExecFuncArgs> db_msg;
    db_msg.req_kind = int(IMLane::DBEndRequestKind::SchedLane);
    db_msg.body = func_args;

    auto db_msg_bytes = db_msg.Serialize();
    auto a_db_msg = IMLane::DBEndMessage<>::Deserialize(db_msg_bytes);
    auto a_func_args = a_db_msg.Extract<IMLane::ExecFuncArgs>();

    fmt::println(a_func_args.func_alias);

    return 0;
}