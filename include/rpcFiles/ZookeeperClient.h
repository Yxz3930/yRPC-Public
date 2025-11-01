#ifndef ZOOKEEPER_CLIENT_H
#define ZOOKEEPER_CLIENT_H

#include <zookeeper/zookeeper.h>
#include <mutex>
#include <condition_variable>
#include <atomic>

class ZookeeperClient
{
public:
    /// @brief 构造函数
    /// @param _handle 初始化m_handle为nullptr
    ZookeeperClient(zhandle_t *_handle = nullptr);

    /// @brief 析构函数
    ~ZookeeperClient();

    /// @brief 创建/启动zookeeper客户端（得到句柄） 建立与本地zookeeper服务器的连接
    void start();

    /// @brief zookeeper创建节点
    /// @param path 指定的节点路径
    /// @param data 节点当中存储的数据
    /// @param datalen 数据的大小
    /// @param flags 是否正常创建节点
    void create(const char *path, const char *data, int datalen, int flags);

    /// @brief 根据path获取对应节点数据
    /// @param path 节点路径
    /// @return string类型的数据
    std::string load(const char *path);

    /// @brief 删除zookeeper上的节点
    /// @param path 节点路径
    void deleteZnode(const char* path);

    /// @brief 打印zookeeper服务器上所有的节点路径
    void displayNodeList(const std::string& path = "/");

private:
    /// @brief watcher方法 使用在zookeeper_init当中 需要2全局函数或者类静态方法
    /// @param zh zk句柄
    /// @param type 事件类型
    /// @param state 连接状态
    /// @param path 监听的节点路径
    /// @param watcherCtx 监听的上下文
    static void watcher(zhandle_t *zh, int type,
                        int state, const char *path, void *watcherCtx);

    // 原子操作 记录客户端是否创建完成(客户端是否与zookeeper服务器建立连接)
    static std::atomic_bool isConnected;

    // 互斥锁、条件变量 用于阻塞主线程等待异步操作的zk客户端创建完成
    static std::mutex m_handleMtx;       // 创建客户端过程中使用
    static std::condition_variable m_cv; // 搭配互斥锁进行阻塞

private:
    // zookeeper客户端句柄
    zhandle_t *m_handle;
};

#endif // ZOOKEEPER_CLIENT_H