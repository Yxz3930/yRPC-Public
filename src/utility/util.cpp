#include "utility/util.h"
#include <zookeeper/zookeeper.h>

// 屏蔽掉zookeeper输出的日志信息
void disableZookeeperLog()
{
    // 将日志重定向到 /dev/null 等效于关闭日志输出
    FILE *nullFile = fopen("/dev/null", "w");
    zoo_set_log_stream(nullFile);
}

std::string getTimestamp()
{
    using namespace std::chrono;

    auto now = system_clock::now();
    auto now_time_t = system_clock::to_time_t(now);
    auto duration_since_epoch = now.time_since_epoch();

    // 获取微秒数
    auto microseconds = duration_cast<std::chrono::microseconds>(duration_since_epoch).count() % 1000000;

    // 格式化时间
    std::tm tm = *std::localtime(&now_time_t);
    std::ostringstream oss;
    oss << std::put_time(&tm, "%H:%M:%S");

    // 分离毫秒与微秒
    int millis = microseconds / 1000;
    int micros = microseconds % 1000;

    oss << "." << std::setw(5) << std::setfill('0') << millis
        << std::setw(5) << std::setfill('0') << micros;

    return oss.str();
}