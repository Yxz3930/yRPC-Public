#include "rpcFiles/yRpcProvider.h"
#include "rpcFiles/yRpcBase.h"
#include "rpcFiles/ZookeeperClient.h"

#include "protoFiles/user_service.pb.h"
#include "protoFiles/yRpcHeader.pb.h"
#include "logger/Logger.h"

#include <iostream>
#include <memory>
#include <sstream>

yRpcProvider::~yRpcProvider()
{
    std::cout << "~yRpcProvider" << std::endl;

    // 退出事件循环
    this->m_eventLoop.quit();
}

void yRpcProvider::notifyService(google::protobuf::Service *service)
{
    // 存储服务器中的方法信息
    ServiceInfo serviceInfo;

    // 通过动态多态调用 service->GetDescriptor()，
    // GetDescriptor() 方法会返回 protobuf 生成的服务类的描述信息（ServiceDescriptor）。
    const google::protobuf::ServiceDescriptor *serviceDescriptor = service->GetDescriptor();

    // 获取服务器名称和方法数量 这些方法实际上是在proto文件中定义的方法 从而获取到了方法的名称、参数、返回参数等等
    std::string serviceName = serviceDescriptor->name();
    int methodNums = serviceDescriptor->method_count();
    LOG_INFO << "serviceName: " << serviceName;
    LOG_INFO << "methodCount: " << methodNums;

    // 循环获取对应的方法名称和方法描述符
    for (int i = 0; i < methodNums; ++i)
    {
        // 获取服务中的方法描述符 methodUnmap这个unmap的第二个参数也需要是const
        const google::protobuf::MethodDescriptor *methodDescriptor = serviceDescriptor->method(i);
        std::string methodName = methodDescriptor->name();
        // 存储到哈希表当中
        serviceInfo.methodUnmap.emplace(methodName, methodDescriptor);

        // 打印方法名称
        LOG_INFO << "methodName: " << methodName;
    }

    // 将服务器名和对应的方法信息添加到哈希表当中
    serviceInfo.service = service;
    this->m_serviceUnmap.emplace(serviceName, serviceInfo);
}

void yRpcProvider::run()
{
    /**
     * 这里做两件事
     * 第一件事: 启动muduo网络库 (网络地址设置, 创建TcpServer, 设置线程, 启动网络服务)
     * 第二件事: 使用zookeeper客户端(或者自己封装一下) 将notifyService中得到的服务器和服务器方法注册到zookeeper当中, 使得其他奇迹可以查看
     */

    std::string serverIp = yRPCBase::getInstance()->getConfigInfo().load("server_ip");
    std::string serverPortStr = yRPCBase::getInstance()->getConfigInfo().load("server_port");
    int serverPort = std::stoi(serverPortStr);

    // 添加到muduo库的网络地址上, 创建地址对象
    InetAddr addr(serverIp, serverPort);

    // 创建TcpServer对象 使用智能指针
    std::shared_ptr<TcpServer> tcpServer = std::make_shared<TcpServer>(&this->m_eventLoop, addr, "yRpcServer");

    // 设置连接回调, 消息回调
    // 连接回调 对应着 新客户端连接之后服务器应该做什么
    // 消息回调 对应着 客户端发送消息之后服务i去应该做什么
    tcpServer->setConnectionCallback(std::bind(&yRpcProvider::onConnection, this, std::placeholders::_1));
    tcpServer->setMessageCallback(std::bind(&yRpcProvider::onMessage, this, std::placeholders::_1, std::placeholders::_2, std::placeholders::_3));

    // 设置线程
    tcpServer->setThreadNums(6);

    /**
     * 开始zookeeper客户端的操作
     * 将notifyService得到的服务器名, 服务器方法名, 服务器方法描述符注册到zookeeper上面
     * 让RPC客户端可以在ZooKeeper上发现对应的方法找到的对应服务器的ip和port
     *
     * zookeeper服务器应该
     * 实际上一台机器也就执行一个zookeeper的服务端程序, 创建的多个zookeeper客户端都是连接到这个服务器上进行查询
     */
    this->m_zkClient.start();
    for (auto const &servicePair : this->m_serviceUnmap)
    {
        // 服务器节点在zookeeper当中的路径是 "/ + serverName"
        std::string serviceName = servicePair.first;
        struct ServiceInfo serviceInfo = servicePair.second;

        std::string servicePath = "/" + serviceName;
        LOG_INFO << "servicePath: " << servicePath;
        // 调用方法创建服务器节点
        this->m_zkClient.create(servicePath.c_str(), nullptr, -1, 0);
        // zkClient.create(servicePath.c_str(), nullptr, -1, 0);

        for (auto const &methodPair : serviceInfo.methodUnmap)
        {
            // 服务器中的方法节点在zookeeper当中的路径是 "/ + serverName + methodName"
            std::string methodName = methodPair.first;
            std::string methodPath = servicePath + "/" + methodName;
            LOG_INFO << "methodPath: " << methodPath;

            // 方法节点中的数据保存的是该服务器的ip:port
            std::ostringstream oss;
            oss << serverIp << ":" << serverPort;
            std::string ipPort = oss.str();
            // ZOO_EPHEMERAL表示这个节点是临时节点，在客户端断开连接后(这里的断开指的是客户端对象析构掉了)，ZooKeeper会自动删除该客户端相关的临时节点
            this->m_zkClient.create(methodPath.c_str(), ipPort.c_str(), ipPort.length(), ZOO_EPHEMERAL);
            // zkClient.create(methodPath.c_str(), ipPort.c_str(), ipPort.length(), ZOO_EPHEMERAL);
        }
    }

    LOG_INFO << "yRpcProvider starts service at ip: " << serverIp << ", port: " << serverPort;
    LOG_INFO << "TcpServer start loop";

    // 启动网络并进行事件循环 这里会进入while死循环 如果直接退出的化 那么网络库, zookeeper客户端都会调用析构函数
    tcpServer->start();
    this->m_eventLoop.loop();
}

void yRpcProvider::onConnection(const TcpConnectionPtr &conn)
{
    /**
     * 连接回调
     * 客户端连接之后进行相关的业务逻辑
     */
    if (conn->isConnected())
    {
        LOG_INFO << "new connection";
    }
    else
    {
        LOG_WARNING << "client disconnected";
        conn->shutdown();
    }
}

// 解码客户端传输来的数据
void yRpcProvider::onMessage(const TcpConnectionPtr &conn, Buffer *buffer, TimeStamp receiveTime)
{
    /**
     * 消息回调
     * 读取到信息之后进行消息相关的业务逻辑 但是由于传递过来的数据是自定义的协议格式，所以这里需要根据协议格式一点点的截取
     * 协议格式: [RpcHear长度][RpcHeader数据(服务器名称、服务器中方法名称、方法对应的参数个数)][函数参数]
     * 第一步：对接收到的字符串数据按照格式进行解析 同时进行截取进行反序列化
     * 第二步：利用protobuf框架和多态进行rpc方法的调用
     */

    // 调用连接回调 说明已经事件循环开始处理这个方法了 在这里输出一个时间戳
    TimeStamp now = TimeStamp();
    std::cout << "Server receive msg, now: " << now.toFormatString() << std::endl;

    // 读取缓冲区中的消息
    std::string msg = buffer->retrieveAllAsString();

    // 记录开始解码开始时间点
    auto start = std::chrono::high_resolution_clock::now();

    // muduo库接收到的数据是自定义的协议并且序列化之后发送过来的 这里需要对自定义协议进行解析
    // 1.协议中第一个是int32类型的表示rpc请求头大小的数据 int32 4字节
    uint32_t yRpcHeaderSize = this->decodedRpcHeaderSize(msg);
    // LOG_INFO << "yRpcHeaderSize: " << yRpcHeaderSize;

    std::string yRpcHeader = msg.substr(sizeof(yRpcHeaderSize), yRpcHeaderSize);

    yRpc_header::yRpcHeader yRpcHeaderInfo; // 因为rpc请求头是自定义固定的 所以这里直接通过定义消息体对应的类来进行解析
    yRpcHeaderInfo.ParseFromString(yRpcHeader);
    std::string serverName = yRpcHeaderInfo.server_name();
    std::string methodName = yRpcHeaderInfo.method_name();
    uint32_t argSize = yRpcHeaderInfo.args_size();
    // LOG_INFO << "server_name: " << serverName << ", size: " << serverName.size();
    // LOG_INFO << "method_name: " << methodName << ", size: " << methodName.size();
    // LOG_INFO << "arg_size: " << argSize;

    // 解析请求头后面的数据
    std::string argsStr = msg.substr(sizeof(yRpcHeaderSize) + yRpcHeaderSize, argSize); // 后面都是参数直接全都解析出来即可
    user_service::LoginRequest loginRequestInfo;                                        // 这里实际上是有问题的 因为如果方法比较多 是无法确定调用哪一个方法 也就是无法进行直接的解析
    loginRequestInfo.ParseFromString(argsStr);
    std::string userName = loginRequestInfo.user_name();
    std::string password = loginRequestInfo.password();
    // LOG_INFO << "user_name: " << userName;
    // LOG_INFO << "password: " << password;

    // 记录结束解析的时间点
    auto end = std::chrono::high_resolution_clock::now();
    // 计算耗时（转换为微秒）
    auto duration = std::chrono::duration_cast<std::chrono::microseconds>(end - start);
    std::cout << "server decode duration: " << duration.count() << " 微秒" << std::endl;

    // 根据解析出来的服务器名和方法名 找到对应的服务器描述符和方法描述符
    auto serverIt = this->m_serviceUnmap.find(yRpcHeaderInfo.server_name());
    if (serverIt == this->m_serviceUnmap.end())
    {
        LOG_ERROR << "server_name not exist, server_name: " << serverName;
        return;
    }
    struct ServiceInfo serviceInfo = serverIt->second;
    auto methodIt = serviceInfo.methodUnmap.find(yRpcHeaderInfo.method_name());
    if (methodIt == serviceInfo.methodUnmap.end())
    {
        LOG_ERROR << "method_name not exist, method_name: " << methodName;
        return;
    }
    google::protobuf::Service *service = serviceInfo.service;

    /**
     * 从下面开始需要重点理解 ❗❗❗
     * rpc Login (LoginRequest) returns (LoginResponse);
     * google::protobuf::Message 表示的就是 LoginRequest 或者 LoginResponse 用来存储这些信息
     * google::protobuf::MethodDescriptor 表示的应该是 Login 这个方法本身
     */
    // 上面将服务器描述符、方法描述符、函数参数准备好了，现在就可以构造一个.proto文件中定义的函数方法了 包括函数方法、参数、返回值（rpc方法响应）
    const google::protobuf::MethodDescriptor *method = methodIt->second;
    // google::protobuf::Message 可以理解为消息体对象 是rpc方法proto中定义的消息体类的父类 保存着请求的消息（函数参数）或者响应的消息（函数返回值）
    // 这里的service->GetRequestPrototype(method)就是根据method来创建一个对应的函数参数消息体 即LoginRequest消息体
    google::protobuf::Message *methodRequest = service->GetRequestPrototype(method).New();
    bool isSuccess = methodRequest->ParseFromString(argsStr);
    if (!isSuccess)
    {
        LOG_ERROR << serverName << ", " << methodName << ", parse error";
        return;
    }
    // 这里和创建rpc方法中函数参数的消息体一致，只不过这里创建的是返回值的消息体
    google::protobuf::Message *methodResponse = service->GetResponsePrototype(method).New();

    // 创建回调函数，用于在方法调用完成后发送响应
    // 在 RPC 框架中 Closure 表示“当远程调用完成后，再调用这个函数”
    google::protobuf::Closure *done = google::protobuf::NewCallback<yRpcProvider,
                                                                    const TcpConnectionPtr &,
                                                                    google::protobuf::Message *>(this,
                                                                                                 &yRpcProvider::sendRpcResponse,
                                                                                                 conn,
                                                                                                 methodResponse);

    /* 上面的回调方法模板
        template <typename Class, typename Arg1, typename Arg2>
        inline Closure *NewCallback(Class * object, void(Class::*method)(Arg1, Arg2),
                                    Arg1 arg1, Arg2 arg2)
        {
            return new internal::MethodClosure2<Class, Arg1, Arg2>(
                object, method, true, arg1, arg2);
        }
    */

    // 在框架上根据远端RPC请求，调用当前RPC节点上发布的方法
    // 将上面创建的回调函数绑定到rpc框架上来 这里调用的方法需要在服务器端重写一遍才会多态调用
    // 这里执行的方法直接上是server.cpp(类继承自user_service::UserService)当中重写方法
    service->CallMethod(method, nullptr, methodRequest, methodResponse, done); // 调用服务方法
}

void yRpcProvider::sendRpcResponse(const TcpConnectionPtr &conn, google::protobuf::Message *response)
{
    /**
     * 传入的response是本地方法执行后的结果 还未进行序列化
     * 所以这里需要先序列化 然后通过muduo发送给客户端
     */
    std::string responseStr = response->SerializeAsString();
    if (responseStr.empty())
    {
        LOG_ERROR << "response serialize error";
        return;
    }

    // tcp连接发送消息
    conn->send(responseStr);
}

uint32_t yRpcProvider::decodedRpcHeaderSize(std::string &str)
{
    /**
     * 从字符串的前4个字节中解析出来请求头的大小(4字节)
     * 因为字符串是大端存储表示着原来的顺序 所以和人为习惯看到的数据的顺序是一样的
     * 所以这里需要这4个字节的数据通过左移和或运算移动到原来的位置并拼接称一个数据
     */
    uint32_t data = (static_cast<uint8_t>(str[0]) << 24) |
                    (static_cast<uint8_t>(str[1]) << 16) |
                    (static_cast<uint8_t>(str[2]) << 8) |
                    static_cast<uint8_t>(str[3]);
    return data;
}
