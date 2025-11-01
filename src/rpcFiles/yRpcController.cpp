#include "rpcFiles/yRpcController.h"

void yRpcController::Reset()
{
    this->m_isFailed = false;
    this->m_errText.clear();
}

bool yRpcController::Failed() const
{
    return this->m_isFailed;
}

std::string yRpcController::ErrorText() const
{
    return this->m_errText;
}

void yRpcController::SetFailed(const std::string &reason)
{
    this->m_errText = reason;
}
