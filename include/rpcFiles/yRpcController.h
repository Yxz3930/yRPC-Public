#ifndef YRPC_CONTROLLER_H
#define YRPC_CONTROLLER_H

#include "protoFiles/user_service.pb.h"
#include <string>

class yRpcController : public google::protobuf::RpcController
{
public:
    yRpcController() : m_isFailed(false), m_errText("") {}

    ~yRpcController()
    {
        this->m_isFailed = false;
        this->m_errText.clear();
    }

    /// @brief 重置 分别设置为false和空字符串
    void Reset();

    /// @brief 判断是否存在错误
    /// @return
    bool Failed() const;

    /// @brief 获取错误文本
    /// @return
    std::string ErrorText() const;

    /// @brief 设置原因
    /// @param reason
    void SetFailed(const std::string &reason);

    void StartCancel() {}

    bool IsCanceled() const { return false; }

    void NotifyOnCancel(google::protobuf::Closure *callback) {};

private:
    bool m_isFailed = false;
    std::string m_errText;
};

#endif // YRPC_CONTROLLER_H