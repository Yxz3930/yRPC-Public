#ifndef PARSE_CONFIG_H
#define PARSE_CONFIG_H

#include <fstream>
#include <string>
#include <unordered_map>

// 解析配置文件
class ParseConfigFile
{
/**
 * 两种操作方式：
 * 第一种：直接通过构造函数（带参的构造函数）完成解析
 * 第二种：通过无参构造函数声明之后，使用setFilePath、parseOperation 方法实现配置文件的加载和解析
 */

public:
    ParseConfigFile() {}

    /// @brief 构造函数
    /// @param file 输入的配置文件路径
    explicit ParseConfigFile(const char* file);

    /// @brief 析构函数 将文件缓冲区关闭
    ~ParseConfigFile();

    /// @brief 设置配置文件
    /// @param file_path 
    void setFilePath(const std::string& file_path);

    /// @brief 进行解析操作
    void parseOperation();

    /// @brief 去除输入字符串两端的空格
    /// @param str 
    std::string trim(std::string& str);

    /// @brief 根据输入的键找到对应的ip或者port
    /// @param key 
    /// @return 
    std::string load(const std::string& key);


    /// @brief 显示unmap中存储的键值对
    void display();

private:

    std::ifstream m_ifs;
    std::string m_filePath;
    std::unordered_map<std::string, std::string> m_unmap;
};






#endif // PARSE_CONFIG_H