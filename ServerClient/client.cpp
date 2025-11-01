#include "logger/Logger.h"
#include "utility/util.h"
#include "protoFiles/user_service.pb.h"
#include "rpcFiles/yRpcChannel.h"
#include "rpcFiles/yRpcController.h"
#include "rpcFiles/yRpcBase.h"

class yRpcClient
{

public:
    yRpcClient(yRpcChannel *_channel) : m_channel(_channel), m_clientStub(_channel)
    {
    }

    ~yRpcClient()
    {
        // 因为指针资源是外部传入的 所以这里不需要进行资源释放
    }

    void sendRequest()
    {
        // 创建客户端存根 用于调用rpc方法 这一步在构造函数中执行了

        // 设置请求参数
        user_service::LoginRequest loginRequestInfo;
        loginRequestInfo.set_user_name("tom");
        loginRequestInfo.set_password("123456789");

        // 创建controller request response 用于存根调用rpc方法传入参数
        yRpcController controller;
        user_service::LoginResponse loginResponseInfo;
        this->m_clientStub.Login(&controller, &loginRequestInfo, &loginResponseInfo, nullptr);

        // 可以看到这里传入和传出的请求和响应都是没有序列化的，也就是序列化的实际操作都被封装到函数里面了

        // 检查rpc调用是否成功
        if (controller.Failed())
        {
            // 调用失败
            LOG_ERROR << "调用失败";
            LOG_ERROR << controller.ErrorText();
        }
        else
        {
            // 调用连接回调 说明已经事件循环开始处理这个方法了 在这里输出一个时间戳
            TimeStamp now = TimeStamp();
            std::cout << "client complete invoke, now: " << now.toFormatString() << std::endl;

            // 调用成功 则进一步检查响应码
            if (0 == loginResponseInfo.result_msg().errcode())
            {
                LOG_INFO << "调用成功";
                LOG_INFO << "[yRpcChannel::onMessage] rpc result: " << loginResponseInfo.is_success();
                LOG_INFO << "[yRpcChannel::onMessage] rpc errCode: " << loginResponseInfo.result_msg().errcode();
                LOG_INFO << "[yRpcChannel::onMessage] rpc errMsg: " << loginResponseInfo.result_msg().errmsg();
            }
            else
            {
                LOG_ERROR << "调用失败";
                LOG_ERROR << "ResultCode: " << loginResponseInfo.result_msg().errmsg();
            }
        }
    }

private:
    yRpcChannel *m_channel;

    user_service::UserService_Stub m_clientStub;
};

int main(int argc, char *argv[])
{
    // 日志设置
    FLAGS_log_dir = "../logs";     // 设置日志输出路径
    FLAGS_alsologtostderr = true;  // 输出到终端
    FLAGS_colorlogtostderr = true; // 设置不同日志级别颜色
    google::InitGoogleLogging("client");

    disableZookeeperLog();

    yRPCBase::getInstance()->init(argc, argv);

    yRpcChannel channel;
    yRpcClient client(&channel);

    client.sendRequest();

    return 0;
}