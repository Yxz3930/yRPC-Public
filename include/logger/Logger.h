#include <glog/logging.h>
#include <ostream>


class Logger
{
public:
    Logger(google::LogSeverity _severity, const char* _file, int _line) : 
        m_severity(_severity), m_file(_file), m_line(_line) { }
    
    ~Logger(){
        google::LogMessage(this->m_file, this->m_line, this->m_severity).stream() << this->oss.str();
    }

    template<typename T>
    Logger& operator<< (const T& value)
    {
        this->oss << value;
        return *this;
    }
    
private:

    std::ostringstream oss; // 转换输入至字符串
    google::LogSeverity m_severity; // 日志级别
    const char* m_file;
    int m_line;

};


// 定义宏方便使用
#define LOG_INFO Logger(google::GLOG_INFO, __FILE__, __LINE__)
#define LOG_WARNING Logger(google::GLOG_WARNING, __FILE__, __LINE__)
#define LOG_ERROR Logger(google::GLOG_ERROR, __FILE__, __LINE__)
#define LOG_FATAL Logger(google::GLOG_FATAL, __FILE__, __LINE__)