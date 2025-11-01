#include "rpcFiles/yRpcBase.h"
#include <cxxopts.hpp>
#include <string>
#include <iostream>

// 静态变量的定义
ParseConfigFile yRPCBase::m_config;

yRPCBase *yRPCBase::getInstance()
{
    static yRPCBase instance;
    return &instance;
}

void yRPCBase::init(int argc, char *argv[])
{
    // 创建解析实例对象
    cxxopts::Options options("op", "parse command line");

    // 设置解析参数
    options.add_options()("ip", "ip address", cxxopts::value<std::string>()->default_value("0.0.0.0"))("port", "port number", cxxopts::value<int>()->default_value("8888"))("conf", "configure file", cxxopts::value<std::string>()) // --conf xxx.conf
        ("h,help", "show help");

    // 解析参数
    auto result = options.parse(argc, argv);

    // 检查help出现的次数 如果出现则输出help命令
    if (result.count("help"))
    {
        std::cout << options.help() << std::endl;
        return;
    }

    // 解析对应的值
    std::string ip, configFilePath;
    int port;

    ip = result["ip"].as<std::string>();
    port = result["port"].as<int>();
    configFilePath = result["conf"].as<std::string>();

    // if(result.count("ip"))
    //     ip = result["ip"].as<std::string>();
    // if(result.count("port"))
    //     port = result["port"].as<int>();
    // if(result.count("conf"))
    //     configFilePath = result["conf"].as<std::string>();

    std::cout << "ip: " << ip << ", port: " << port << std::endl;

    this->m_config.setFilePath(configFilePath);
    this->m_config.parseOperation();
}

ParseConfigFile &yRPCBase::getConfigInfo() const
{
    return this->m_config;
}
