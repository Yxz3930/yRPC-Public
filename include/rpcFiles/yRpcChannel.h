#ifndef YRPC_CHANNEL_H
#define YRPC_CHANNEL_H

#include "ZookeeperClient.h"
#include "net/EventLoop.h"
#include "net/TcpConnection.h"
#include "net/TcpClient.h"
#include "net/Callbacks.h"
#include "net/Buffer.h"
#include "timer/TimeStamp.h"
#include <string>
#include <mutex>
#include <condition_variable>
#include <atomic>
#include <google/protobuf/service.h>

// 此类是继承自google::protobuf::RpcChannel
// 这个类的目的就是为了重写google::protobuf::RpcChannel其中的CallMethod的方法，这里的CallMethod方法和RPC服务器端的CallMethod方法是不一样的
class yRpcChannel : public google::protobuf::RpcChannel
{

public:
    yRpcChannel() {};
    ~yRpcChannel() {};

    /// @brief 客户端调用rpc方法 调用的实际就是这个方法
    /// 客户端需要根据服务器和方法查找对应的ip:port，然后按照自定义的协议格式将数据发送给服务器，然后接收结果，反序列化结果，结束连接
    /// @param method rpc方法
    /// @param controller 控制器 用来记录一些错误信息
    /// @param request rpc方法中的请求参数消息体 客户端通过类对象进行设置 还没有进行序列化
    /// @param response rpc方法中的返回值消息体
    /// @param done 客户端的回调方法
    void CallMethod(const google::protobuf::MethodDescriptor *method,
                    google::protobuf::RpcController *controller, const google::protobuf::Message *request,
                    google::protobuf::Message *response, google::protobuf::Closure *done) override;

    /// @brief 客户端连接回调
    /// @param conn tcp连接
    void onConnection(const TcpConnectionPtr &conn);

    /// @brief 客户端消息回调
    /// @param conn tcp连接
    /// @param buffer 缓冲区
    /// @param
    void onMessage(const TcpConnectionPtr &conn, Buffer *buffer, TimeStamp);

    /// @brief 查询节点获取其中的ip和port
    /// @param serviceName 服务器名称
    /// @param methodName 方法名称
    /// @return pair<ip, port>
    std::pair<std::string, std::string> queryZnode(ZookeeperClient &zkClient, std::string &serviceName, std::string &methodName);

private:
    /// @brief 对int32的大小进行编码
    /// @param value int32类型的数值 表示请求行的长度
    /// @param dest 写入地址
    void encode_uint32(uint32_t value, char *dest);

private:
    // muduo客户端 用于接收、发送数据
    // TcpClient m_tcpClient;
    EventLoop m_loop;

    std::condition_variable m_cv; // 条件变量用于控制主线程阻塞 客户端执行完消息回调（客户端接收完消息之后执行的操作）之后解除阻塞
    std::mutex m_messageMtx;
    std::atomic_bool isDone = false; // 记录消息回调是否完成
};

#endif // YRPC_CHANNEL_H