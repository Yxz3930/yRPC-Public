#include "rpcFiles/yRpcChannel.h"
#include "logger/Logger.h"
#include "protoFiles/yRpcHeader.pb.h"
#include "protoFiles/user_service.pb.h"
#include "net/InetAddress.h"
#include "net/TcpClient.h"

// 客户端往服务器节点发送消息
void yRpcChannel::CallMethod(const google::protobuf::MethodDescriptor *method, google::protobuf::RpcController *controller,
                             const google::protobuf::Message *request, google::protobuf::Message *response, google::protobuf::Closure *done)
{

    // 根据方法描述符获取服务器描述符名称 准备在zookeeper节点上查找
    const google::protobuf::ServiceDescriptor *service = method->service();
    std::string serviceName = service->name();
    std::string methodName = method->name();
    LOG_INFO << serviceName << " " << methodName; // 执行了

    // 准备在zookeeper找是否存在该节点
    ZookeeperClient zkClient;
    zkClient.start();
    auto [serviceIp, servicePort] = this->queryZnode(zkClient, serviceName, methodName);
    if (serviceIp.empty() || servicePort.empty())
    {
        LOG_ERROR << "znode not exist";
        return;
    }

    // 记录开始解码开始时间点
    auto start = std::chrono::high_resolution_clock::now();

    // 按照字对应的协议格式拼接字符串 然后进行序列化
    // 对函数参数进行序列化
    std::string methodArgsStr = request->SerializeAsString();
    if (methodArgsStr.empty())
    {
        LOG_ERROR << "method request args serialize error";
        return;
    }

    // 设置rpc请求头格式并序列化
    yRpc_header::yRpcHeader yRpcHeaderInfo;
    yRpcHeaderInfo.set_server_name(serviceName);
    yRpcHeaderInfo.set_method_name(methodName);
    yRpcHeaderInfo.set_args_size(methodArgsStr.size());
    std::string yRpcHeaderInfoStr = yRpcHeaderInfo.SerializeAsString();

    // 设置请求头大小 将int32类型数据编码为大端存储的char类型 之后合并到字符串中
    int32_t rpcHeaderSize = yRpcHeaderInfoStr.size();
    char rpcHeaderSizeAddr[4];
    memset(rpcHeaderSizeAddr, 0, sizeof(rpcHeaderSizeAddr));
    this->encode_uint32(rpcHeaderSize, rpcHeaderSizeAddr);        // 进行编码
    std::cout << "rpcHeaderSize: " << rpcHeaderSize << std::endl; // 22 编码正确

    // 合并到字符串上 得到最终的序列化数据
    // 这里不进行序列化是因为int32类型的数据已经转为char类型了 rpc请求头和参数也都已经序列化了
    std::string requestStr;
    requestStr.append(rpcHeaderSizeAddr, 4);
    requestStr.append(yRpcHeaderInfoStr);
    requestStr.append(methodArgsStr);

    // 记录结束解析的时间点
    auto end = std::chrono::high_resolution_clock::now();
    // 计算耗时（转换为微秒）
    auto duration = std::chrono::duration_cast<std::chrono::microseconds>(end - start);
    std::cout << "client encode duration: " << duration.count() << " 微秒" << std::endl;

    // 后面就是消息的发送了
    // 获取到服务器的ip和port 创建muduo客户端
    InetAddr serverAddr(serviceIp, std::stoi(servicePort));
    TcpClient tcpClient(&this->m_loop, serverAddr, "rpcClient");
    tcpClient.connect();

    // muduo库设置回调 以及异步阻塞
    tcpClient.setConnectionCallback([&requestStr, &serviceIp, &servicePort](const TcpConnectionPtr &conn)
                                    {
        if(conn->isConnected())
        {
            LOG_INFO << "[rRpcChannel::CallMethod] connect to " << serviceIp << ":" << servicePort;

            // 客户端开始发送的时间戳
            TimeStamp now = TimeStamp();
            std::cout << "Client send msg, now: " << now.toFormatString() << std::endl;

            conn->send(requestStr);
        }
        else
        {
            LOG_ERROR << "[rRpcChannel::CallMethod] disconnected";
        } });

    // 这里的消息回调绑定也可以通过上面的lambda表达式进行
    // tcpClient.setMessageCallback(std::bind(&yRpcChannel::onMessage, this, std::placeholders::_1, std::placeholders::_2, std::placeholders::_3));
    tcpClient.setMessageCallback([&response, this](const TcpConnectionPtr &conn, Buffer *buffer, TimeStamp received_time)
                                 {
                                     std::string recvMsg = buffer->retrieveAllAsString();
                                     // 因为本身是不知道到底是哪一个方法的，所以这里实际上需要这些方法的父类来进行指向 使用多态特性
                                     response->ParseFromString(recvMsg);

                                     // 获取完数据之后可以将loop退出了
                                     this->m_loop.quit();
                                     //  conn->shutdown(); // 也可以将quit换为连接的shutdown
                                 });

    // 进入循环 服务器返回来消息之后在回调函数onMessage中进行quit，使其退出该函数
    // 这个loop会在这里阻塞，也就是这个线程无法再往下继续运行了，直到消息回调退出loop循环，对于这个线程来讲是一个同步阻塞的
    this->m_loop.loop();
}

void yRpcChannel::onConnection(const TcpConnectionPtr &conn)
{
}

void yRpcChannel::onMessage(const TcpConnectionPtr &conn, Buffer *buffer, TimeStamp received_time)
{
    /**
     * 获取到服务器发送过来的消息
     * 返回值并没有进行自定义的协议格式 所以转为字符串之后直接进行反序列化即可
     * 接受完信息之后 就需要客户端退出循环了
     */
    std::string recvMsg = buffer->retrieveAllAsString();

    user_service::LoginResponse loginResponseInfo;
    loginResponseInfo.ParseFromString(recvMsg);

    LOG_INFO << "[yRpcChannel::onMessage] rpc result: " << loginResponseInfo.is_success();
    LOG_INFO << "[yRpcChannel::onMessage] rpc errCode: " << loginResponseInfo.result_msg().errcode();
    LOG_INFO << "[yRpcChannel::onMessage] rpc errMsg: " << loginResponseInfo.result_msg().errmsg();

    // 获取完数据之后可以将loop退出了
    this->m_loop.quit();

    // 如果有返回值的化可以进行返回
}

std::pair<std::string, std::string> yRpcChannel::queryZnode(ZookeeperClient &zkClient, std::string &serviceName, std::string &methodName)
{
    std::string znodePath = "/" + serviceName + "/" + methodName;
    std::string ret = zkClient.load(znodePath.c_str());
    if (ret.empty())
    {
        LOG_ERROR << "znode not exist, path: " << znodePath;
        return std::pair<std::string, std::string>();
    }
    else
    {
        int splitIdx = ret.find(":");
        std::string serviceIp = ret.substr(0, splitIdx);
        std::string servicePort = ret.substr(splitIdx + 1);
        return std::make_pair(serviceIp, servicePort);
    }
    return std::pair<std::string, std::string>();
}

void yRpcChannel::encode_uint32(uint32_t value, char *dest)
{
    dest[0] = static_cast<char>((value >> 24) & 0xFF);
    dest[1] = static_cast<char>((value >> 16) & 0xFF);
    dest[2] = static_cast<char>((value >> 8) & 0xFF);
    dest[3] = static_cast<char>((value) & 0xFF);
}
