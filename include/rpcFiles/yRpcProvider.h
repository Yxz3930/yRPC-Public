#ifndef YRPC_PROVIDER_H
#define YRPC_PROVIDER_H

#include <unordered_map>
#include <string>
#include "protoFiles/user_service.pb.h"
#include "rpcFiles/ZookeeperClient.h"
#include "net/EventLoop.h"
#include "net/TcpServer.h"
#include "net/Callbacks.h"
#include "net/TcpConnection.h"
#include "net/Buffer.h"

class yRpcProvider
{
    /**
     * 这个类作用是RPC的框架，服务器中的方法需要注册到这个框架当中，这样客户端查找的时候可以直接从这里面的unorder_map中去找服务器以及找方法名
     *
     */

public:
    yRpcProvider() : m_zkClient(nullptr) {}

    ~yRpcProvider();

    /// @brief 将服务器中的方法注册到RpcProvider框架当中
    /// @param service 服务器类 实际的类该类中继承而来 这里存在多态
    void notifyService(google::protobuf::Service *service);

    /// @brief 启动RPC框架服务
    void run();

private:
    /// @brief 连接回调函数 建立连接之后执行的回调
    /// @param conn
    void onConnection(const TcpConnectionPtr &conn);

    /// @brief 消息回调函数 读取消息之后执行的回调
    /// @param conn
    /// @param buffer
    /// @param receiveTime
    void onMessage(const TcpConnectionPtr &conn, Buffer *buffer, TimeStamp receiveTime);

    /// @brief 发送rpc响应信息给客户端
    /// @param conn tcp连接
    /// @param response 这里存储的是rpc方法执行完得到的返回值 但是还未序列化
    void sendRpcResponse(const TcpConnectionPtr &conn, google::protobuf::Message *response);

    /// @brief 根据网络传输过来的字符串的前4个字节 解析出来RpcHeader的序列化长度 从而进行后续的截取
    /// @param str 网络传输过来的字符串
    /// @return
    uint32_t decodedRpcHeaderSize(std::string &str);

private:
    struct ServiceInfo
    {
        /**
         * 服务器信息
         * 包含服务器名、服务器中的方法（unordered_map存储，存在不同的多个方法，方法包括函数名和函数本身）
         */
        // google::protobuf::Service是抽象类 也就是虚基类
        google::protobuf::Service *service;

        // <方法名, 方法描述符>（对应着的应该就是实际的方法）
        std::unordered_map<std::string, const google::protobuf::MethodDescriptor *> methodUnmap;
    };

    // 保存不同的服务器（unordered_map存储） <服务器名, 服务器信息结构体>（包括服务器类和服务器中的方法）
    std::unordered_map<std::string, ServiceInfo> m_serviceUnmap;

    // muduo网络库事件循环
    EventLoop m_eventLoop;

    // 这里zookeeper客户端的作用是将注册的服务器和方法在zookeeper服务器上以节点的方式创建出来并发布, 便于RPC调用的客户端可以进行节点查找
    // 因此在RPC框架服务执行的过程中, 这个客户端需要一致存在 不然当客户端退出时对应的临时节点会被删除掉
    ZookeeperClient m_zkClient;
};

#endif // YRPC_PROVIDER_H