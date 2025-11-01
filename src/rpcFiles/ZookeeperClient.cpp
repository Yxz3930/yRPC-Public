#include "rpcFiles/ZookeeperClient.h"
#include "rpcFiles/yRpcBase.h" // 获取注册到上面的ip:port 配置信息
#include <string>
#include <iostream>
#include "logger/Logger.h"
#include <assert.h>

std::atomic_bool ZookeeperClient::isConnected = false;
std::mutex ZookeeperClient::m_handleMtx;
std::condition_variable ZookeeperClient::m_cv;

ZookeeperClient::ZookeeperClient(zhandle_t *_handle)
    : m_handle(_handle)
{
}

ZookeeperClient::~ZookeeperClient()
{
    // 如果客户端使用者 则关闭客户端
    if (this->m_handle)
        zookeeper_close(this->m_handle);
    std::cout << "~ZookeeperClient" << std::endl;
}

void ZookeeperClient::start()
{
    // 从yRPCBase中获取配置信息(得到的是ParseConfigFile对象) 然后获取zookeeper对应的ip和端口
    std::string zookeeperIp = yRPCBase::getInstance()->getConfigInfo().load("zookeeper_ip");
    std::string zookeeperPortStr = yRPCBase::getInstance()->getConfigInfo().load("zookeeper_port");
    std::string hostAddr = zookeeperIp + ":" + zookeeperPortStr;
    LOG_INFO << hostAddr;

    // 使用zookeeper_init初始化一个ZooKeeper客户端对象，异步建立与服务器的连接
    // zookeeper_init是异步的,不能保证创建客户端连接立即完成 所以下面使用cv.wait进行阻塞
    this->m_handle = zookeeper_init(hostAddr.c_str(), ZookeeperClient::watcher, 6000, nullptr, nullptr, 0);
    if (!this->m_handle)
    {
        LOG_ERROR << "zookeeper_init error";
        exit(EXIT_FAILURE);
    }

    // 互斥锁和条件变量搭配进行阻塞 当watcher回调执行完成才解除阻塞
    std::unique_lock<std::mutex> lock(ZookeeperClient::m_handleMtx);
    ZookeeperClient::m_cv.wait(lock, []()
                               { return ZookeeperClient::isConnected.load(std::memory_order_release); });

    LOG_INFO << "zookeeper_init success";
}

void ZookeeperClient::create(const char *path, const char *data, int datalen, int flags)
{
    char pathBuffer[1024];
    int bufferLen = sizeof(pathBuffer);
    // 检查节点是否存在
    int isExist = zoo_exists(this->m_handle, path, 0, nullptr);
    if (isExist == ZNONODE)
    {
        // 如果不存在该节点 则创建对应节点
        int isCreated = zoo_create(this->m_handle, path, data, datalen, &ZOO_OPEN_ACL_UNSAFE, flags, pathBuffer, bufferLen);
        assert(isCreated == ZOK);
        if (isCreated == ZOK)
        {
            LOG_INFO << "znode create success, path: " << path;
        }
        else
        {
            // 创建失败
            LOG_ERROR << "znode create fail, path: " << path;
            abort();
        }
    }
    else
    {
        LOG_INFO << "znode exist, path:  " << path;
        // 如果存在则更改数据
        int isSet = zoo_set(this->m_handle, path, data, datalen, -1);
        assert(isSet == ZOK);
        if (isSet == ZOK)
        {
            LOG_INFO << "znode value updated success, path: " << path;
        }
        else
        {
            LOG_ERROR << "znode value updated fail, path: " << path;
            abort();
        }
    }
}

std::string ZookeeperClient::load(const char *path)
{
    // 检查是否存在该路径
    int isExist = zoo_exists(this->m_handle, path, 0, nullptr);
    if (isExist == ZOK)
    {
        // 如果节点存在 则从中将数据加载下来
        char buffer[1024];
        int bufferLen = sizeof(buffer);
        int isGet = zoo_get(this->m_handle, path, 0, buffer, &bufferLen, nullptr);
        assert(isGet == ZOK);
        if (isGet == ZOK)
        {
            buffer[bufferLen] = '\0';
            std::string ret(buffer);
            return ret;
        }
        else
        {
            LOG_ERROR << "zoo_get 失败, 路径: " << path << ", 错误: " << zerror(isGet) << " (" << isGet << ")";
            return std::string();
        }
    }
    else
    {
        // 如果不存在对应的路径
        LOG_INFO << "znode not exist, path: " << path;
    }
    return std::string();
}

void ZookeeperClient::deleteZnode(const char *path)
{
    int isExist = zoo_exists(this->m_handle, path, 0, nullptr);
    if (isExist == ZOK)
    {
        int isDelete = zoo_delete(this->m_handle, path, -1);
        if (isDelete == ZOK)
        {
            LOG_INFO << "delete znode success";
        }
        else
        {
            LOG_ERROR << "delete znode fail";
        }
    }
    else
    {
        LOG_WARNING << "znode not exist, path: " << path;
    }
}

void ZookeeperClient::displayNodeList(const std::string &path)
{

    struct String_vector children;
    int ret = zoo_get_children(this->m_handle, path.c_str(), 0, &children);
    if (ret != ZOK)
    {
        std::cerr << "Failed to get children of " << path << ": " << zerror(ret) << std::endl;
        return;
    }

    for (int i = 0; i < children.count; ++i)
    {
        std::string child = children.data[i];
        std::string full_path = (path == "/" ? "/" + child : path + "/" + child);
        LOG_INFO << "[zookeeper list node]: " << full_path;

        // 递归进入子节点
        displayNodeList(full_path);
    }

    deallocate_String_vector(&children);
}

void ZookeeperClient::watcher(zhandle_t *zh, int type, int state, const char *path, void *watcherCtx)
{
    if (type == ZOO_CHANGED_EVENT)
        LOG_INFO << "[Watcher] Node changed: " << path;
    else if (type == ZOO_CREATED_EVENT)
        LOG_INFO << "[Watcher] Node created: " << path;
    else if (type == ZOO_DELETED_EVENT)
        LOG_INFO << "[Watcher] Node deleted: " << path;
    else if (type == ZOO_SESSION_EVENT)
    {
        if (state == ZOO_CONNECTED_STATE)
        {
            LOG_INFO << "[Watcher] Connected to ZooKeeper server.";
            ZookeeperClient::isConnected.store(true, std::memory_order_seq_cst);
            ZookeeperClient::m_cv.notify_all();
        }
    }
}
