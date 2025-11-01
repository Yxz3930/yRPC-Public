#ifndef YRPC_BASE_H
#define YRPC_BASE_H

// 单例模式中 虽然getInstance方法是static的，但是获取到的对象或者对象指针是一个普通实例对象 可以调用非静态方法

#include "ParseConfig.h"

class yRPCBase
{
public:
    /// @brief 单例模式 获取唯一实例
    /// @return
    static yRPCBase *getInstance();

    /// @brief 删除创建的实例(这个不需要实现 因为c++中局部静态变量会在程序退出时自动析构)
    static void deleteInstance() {}; // 无须实现

    /// @brief 解析输入的命令
    /// @param argc 参数数量
    /// @param argv 参数值
    void init(int argc, char *argv[]);

    /// @brief 获取m_config 从中获取ip和port信息
    /// @return m_config
    ParseConfigFile& getConfigInfo() const;

private:
    yRPCBase() {}
    ~yRPCBase() {}

    // 删除拷贝构造和赋值，防止复制
    yRPCBase(const yRPCBase &) = delete;
    yRPCBase &operator=(const yRPCBase &) = delete;

    // 即使有多个服务器但也只有一个配置文件
    static ParseConfigFile m_config;
};

#endif // YRPC_BASE_H