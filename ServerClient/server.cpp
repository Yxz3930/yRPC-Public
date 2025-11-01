#include "logger/Logger.h"
#include "protoFiles/user_service.pb.h"
#include "rpcFiles/yRpcBase.h"
#include "rpcFiles/yRpcProvider.h"
#include "utility/util.h"

#include <iostream>
#include <string>

class Service : public user_service::UserService
{
public:
    // 本地方法
    bool Login(std::string &userName, std::string &password)
    {
        std::cout << "\n======= Login =======" << std::endl;
        std::cout << "userName: " << userName << ", password: " << password << std::endl;

        // 模拟登录成功 后续可以连接数据库进行查询
        return true;
    }

public:
    // 重写这个方法
    void Login(::google::protobuf::RpcController *controller,
               const ::user_service::LoginRequest *request,
               ::user_service::LoginResponse *response,
               ::google::protobuf::Closure *done) override
    {
        // 这个方法实际上是yRpcProvider.cpp::onMessage方法中最后的server->CallMethod()方法进行调用 可以看一下源码

        // 参数都是已经序列化的 在yRpcProvider.cpp::run()方法中经过数据解析和反序列化了
        std::string userName = request->user_name();
        std::string password = request->password();

        // 调用本地方法
        bool result = this->Login(userName, password);

        // 将结果写入到response中
        response->set_is_success(result);
        if (false == result)
        {
            response->mutable_result_msg()->set_errcode(1);
            response->mutable_result_msg()->set_errmsg("local method return false");
        }

        // 这个方法是在yRpcProvider::run()方法中创建并注册的 用于将结果发送给客户端
        done->Run();
    }
};

int main(int argc, char *argv[])
{
    // 日志设置
    FLAGS_log_dir = "../logs";     // 设置日志输出路径
    FLAGS_alsologtostderr = true;  // 输出到终端
    FLAGS_colorlogtostderr = true; // 设置不同日志级别颜色
    google::InitGoogleLogging("server");

    disableZookeeperLog();

    // 解析参数
    yRPCBase::getInstance()->init(argc, argv);

    // 向rpc框架注册、公布方法 并启动rpc服务框架
    yRpcProvider provider;
    provider.notifyService(new Service());
    provider.run();

    return 0;
}
