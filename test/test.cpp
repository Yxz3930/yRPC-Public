#include <iostream>
#include "protoFiles/user_service.pb.h"
#include "protoFiles/yRpcHeader.pb.h"
#include "logger/Logger.h"
#include "rpcFiles/yRpcBase.h"
#include "rpcFiles/yRpcProvider.h"
#include "rpcFiles/ZookeeperClient.h"
#include <zookeeper/zookeeper.h>
#include "net/TcpClient.h"
#include "net/EventLoop.h"
#include "net/InetAddress.h"
using namespace user_service;
using namespace yRpc_header;

// 屏蔽掉zookeeper输出的日志信息
void disableZookeeperLog()
{
    // 将日志重定向到 /dev/null 等效于关闭日志输出
    FILE *nullFile = fopen("/dev/null", "w");
    zoo_set_log_stream(nullFile);
}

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
    }
};

// 大端编码函数
void encode_uint32_be(uint32_t value, char *dest)
{
    dest[0] = static_cast<char>((value >> 24) & 0xFF);
    dest[1] = static_cast<char>((value >> 16) & 0xFF);
    dest[2] = static_cast<char>((value >> 8) & 0xFF);
    dest[3] = static_cast<char>((value >> 0) & 0xFF);
}

uint32_t decode_uint32_be(std::string &str)
{
    uint32_t data;
    data = (static_cast<uint8_t>(str[0]) << 24) |
           (static_cast<uint8_t>(str[1]) << 16) |
           (static_cast<uint8_t>(str[2]) << 8) |
           static_cast<uint8_t>(str[3]);
    return data;
}

void ParseTest()
{
    /**
     * 解析测试
     * 将数据按照自定义的协议格式封装并序列化
     * 然后在进行对应的解析
     */

    std::cout << "\n=======================================================\n"
              << std::endl;

    // ******* 编码 *******
    // 设置并序列化参数
    user_service::LoginRequest loginRequestInfo;
    loginRequestInfo.set_user_name("tom");
    loginRequestInfo.set_password("123456789");
    std::string loginRequestInfoStr = loginRequestInfo.SerializeAsString();

    yRpc_header::yRpcHeader yRpcHeaderInfo;
    yRpcHeaderInfo.set_server_name("server_1");
    yRpcHeaderInfo.set_method_name("Login");
    yRpcHeaderInfo.set_args_size(loginRequestInfoStr.length());
    std::string yRpcHeaderInfoStr = yRpcHeaderInfo.SerializeAsString();

    uint32_t headerSize = yRpcHeaderInfoStr.size();
    std::cout << "headerSize: " << headerSize << std::endl;
    char id_bytes[4];
    encode_uint32_be(headerSize, id_bytes);

    std::cout << "Encoded length (hex): ";
    for (int i = 0; i < 4; ++i)
        // 这里设置了输出的进制 如果前面没有指定的化 这里仍然按照之前的格式进行设置
        std::cout << std::uppercase << (static_cast<int>(static_cast<unsigned char>(id_bytes[i]))) << " "; // (默认十进制输出)
    std::cout << std::endl;

    std::string result;
    result.append(id_bytes, 4);
    result.append(yRpcHeaderInfoStr);
    result.append(loginRequestInfoStr);

    // ******* 解码 *******
    uint32_t headerSize_decoded = decode_uint32_be(result);
    std::cout << "decode headerSize: " << headerSize_decoded << std::endl;

    yRpcHeaderInfoStr.clear();
    yRpcHeaderInfoStr = result.substr(sizeof(headerSize_decoded) + 1, headerSize_decoded);
    yRpc_header::yRpcHeader yRpcHeaderInfo_decoded;
    yRpcHeaderInfo_decoded.ParseFromString(yRpcHeaderInfoStr);
    std::cout << "server_name: " << yRpcHeaderInfo.server_name() << std::endl;
    std::cout << "method_name: " << yRpcHeaderInfo.method_name() << std::endl;
    std::cout << "arg_size: " << yRpcHeaderInfo.args_size() << std::endl;

    uint32_t argSize = yRpcHeaderInfo.args_size();
    loginRequestInfoStr.clear();
    loginRequestInfoStr = result.substr(sizeof(headerSize_decoded) + headerSize_decoded + 1, argSize);
    user_service::LoginRequest loginRequestInfo_decoded;
    loginRequestInfo_decoded.ParseFromString(loginRequestInfoStr);
    std::cout << "user_name: " << loginRequestInfo.user_name() << std::endl;
    std::cout << "password: " << loginRequestInfo.password() << std::endl;

    std::cout << "\n=======================================================\n"
              << std::endl;
}

int main(int argc, char *argv[])
{
#if 1 // 日志系统测试

    FLAGS_log_dir = "../logs";     // 设置日志输出路径
    FLAGS_alsologtostderr = true;  // 输出到终端
    FLAGS_colorlogtostderr = true; // 设置不同日志级别颜色

    google::InitGoogleLogging("test");

    // // 使用包装的LOG_xxx方法
    // LOG_INFO << "hhh";
    // LOG_WARNING << "warning";

    // // 使用glog方法 因为Logger.h文件中包含了glog/logging.h文件 所以这里可以使用 与上面的l
    // LOG(INFO) << "glog info";
    // LOG(WARNING) << "glog warning";

    // google::ShutdownGoogleLogging();
#endif

#if 1 // 参数解析测试 yRpcBase ParseConfig

    // 解析命令行参数
    yRPCBase::getInstance()->init(argc, argv);

    // 将解析保存的数据打印出来
    yRPCBase::getInstance()->getConfigInfo().display();
#endif

#if 1 // yRpcProvider ParseConfig
    // yRpc服务框架 创建rpc框架实例
    yRpcProvider provider;

    // 将服务器中的方法注册到rpc框架上
    provider.notifyService(new Service());

    disableZookeeperLog();
    // 启动muduo网络服务, 在zookeeper上创建服务器和方法节点
    provider.run();

#endif

#if 1 // 测试ZookeeperClient
    ZookeeperClient zkClient;

    zkClient.start();

    // 因为yRpcProvider中的ZookeeperClient对象是私有成员 所以和yRpcProvider的生命周期一致, 即使退出run方法,
    // 也可以重新创建ZookeeperClient实例来搜索对应的节点 这些临时节点仍然存在
    std::string value = zkClient.load("/UserService/Login");
    int splitIdx = value.find(":");
    std::string serverIp = value.substr(0, splitIdx);
    std::string serverPort = value.substr(splitIdx + 1);
    LOG_INFO << "ip: " << serverIp << ", port: " << serverPort;

    // 测试节点的输出打印
    zkClient.displayNodeList("/");

    // 测试节点的删除
    // zkClient.deleteZnode("/UserService/Login");
    // zkClient.deleteZnode("/UserService");

#endif

#if 0 // 测试自定义协议格式的编解码

    ParseTest();

#endif

#if 0 // 测试muduo库的连接、消息的发送与接收 可以正常通信
    muduo::net::EventLoop loop;
    muduo::net::InetAddress inetAddr(serverIp, std::stoi(serverPort));
    muduo::net::TcpClient tcpClient(&loop, inetAddr, "tcpClientTest");

    std::string msg = "tcpClient connection test for rpc frameword";
    tcpClient.setConnectionCallback([&msg](const muduo::net::TcpConnectionPtr &conn)
                                    {
        if (conn->connected()) {
            LOG_INFO << "Connected to server: " << conn->peerAddress().toIpPort();
            conn->send(msg);
        } else {
            LOG_INFO << "Disconnected: " << conn->peerAddress().toIpPort();
        } });
    tcpClient.setMessageCallback([](const muduo::net::TcpConnectionPtr &conn, muduo::net::Buffer *buf, muduo::Timestamp)
                                 {
        std::string msg = buf->retrieveAllAsString();
        std::cout << "[Server]: " << msg << std::endl; });
    tcpClient.connect();

    loop.loop();

#endif

    google::ShutdownGoogleLogging();

    return 0;
}
