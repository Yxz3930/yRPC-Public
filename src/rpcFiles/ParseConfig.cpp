#include "rpcFiles/ParseConfig.h"
#include "logger/Logger.h"
#include <iostream>

ParseConfigFile::ParseConfigFile(const char *file) : m_filePath(std::string(file)), m_ifs(file)
{
    if (!this->m_ifs.is_open())
        LOG_ERROR << "无法打开文件: " << file;

    this->parseOperation();
}

ParseConfigFile::~ParseConfigFile()
{
    if (this->m_ifs.is_open())
        this->m_ifs.close();

    this->m_unmap.clear();
}

void ParseConfigFile::setFilePath(const std::string &file_path)
{
    this->m_filePath = file_path;
}

void ParseConfigFile::parseOperation()
{
    if (!this->m_ifs.is_open())
        this->m_ifs.open(this->m_filePath);

    if (!this->m_ifs.is_open())
        LOG_ERROR << "无法打开文件: " << this->m_filePath;

    // 循环读取文件
    std::string buf;
    while (std::getline(this->m_ifs, buf))
    {
        if (!buf.empty())
            this->trim(buf);

        // 跳过 # 开头 或者 该行为空
        if (buf.empty() || buf[0] == '#')
            continue;

        // 在 : 位置进行分割
        int splitIdx = buf.find('=');
        std::string key = buf.substr(0, splitIdx - 0);
        this->trim(key);

        int endIdx = buf.find('\n');
        std::string value = buf.substr(splitIdx + 1, endIdx - splitIdx);
        this->trim(value);

        this->m_unmap.insert({key, value});
    }

    // this->display();
}

std::string ParseConfigFile::trim(std::string &str)
{
    // 可以处理空字符串的情况 以及 不存在空格的情况
    // 查找第一个不为空和最后一个不为空的字符位置
    int startIdx = str.find_first_not_of(' ');
    if (startIdx != std::string::npos)
    {
        str = str.substr(startIdx);
    }
    // else
    //     std::cout << "npos" << std::endl;

    int endIdx = str.find_last_not_of(' ');
    if (endIdx != std::string::npos)
    {
        str = str.substr(0, endIdx - 0 + 1);
    }
    // else
    //     std::cout << "npos" << std::endl;

    return str;
}

std::string ParseConfigFile::load(const std::string &key)
{
    // 和直接使用[]取键值对是一样的
    auto it = this->m_unmap.find(key);
    if (it != this->m_unmap.end())
        return it->second;

    // 如果没找到返回空
    return "";
}

void ParseConfigFile::display()
{
    std::cout << "\n======= Config File Display =======" << std::endl;
    auto it = this->m_unmap.begin();
    for (; it != this->m_unmap.end(); ++it)
    {
        std::cout << it->first << ": " << it->second << std::endl;
    }
    std::cout << std::endl;
}
