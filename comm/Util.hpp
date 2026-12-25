#pragma once

#include <iostream>
#include <string>
#include <sys/time.h>
#include <sys/types.h>
#include <sys/stat.h>
#include <unistd.h>
#include <atomic>
#include <fstream>
#include <vector>
#include <cstdio>
#include <cstdlib>
#include <cerrno>

const std::string temp_path = "/tmp/pulseoj_temp/";

namespace UtilModule
{
    // 时间工具类
    class TimeUtil
    {
    public:
        // 获取秒级时间戳
        static std::string GetTimeStamp()
        {
            struct timeval _time; // 出参
            gettimeofday(&_time, nullptr);
            return std::to_string(_time.tv_sec);
        }

        // 获取毫秒级时间戳
        static std::string GetTimeMs()
        {
            struct timeval _time; // 出参
            gettimeofday(&_time, nullptr);
            int64_t ms = static_cast<int64_t>(_time.tv_sec) * 1000 + _time.tv_usec / 1000;
            return std::to_string(ms);
        }
    };

    // 路径工具类: 拼接编译/运行所需临时文件路径
    class PathUtil
    {
    public:
        // 给文件名添加指定后缀
        static std::string AddSuffix(const std::string &file_name, const std::string &suffix)
        {
            std::string path_name = temp_path;
            path_name += file_name;
            path_name += suffix;
            return path_name;
        }

        // 源文件（支持 cpp / c / python）
        static std::string Src(const std::string &file_name, const std::string &lang = "cpp")
        {
            if (lang == "python") return AddSuffix(file_name, ".py");
            if (lang == "c") return AddSuffix(file_name, ".c");
            return AddSuffix(file_name, ".cpp");
        }

        // 可执行文件
        static std::string Exe(const std::string &file_name)
        {
            return AddSuffix(file_name, ".exe");
        }

        // 编译错误文件
        static std::string CompileError(const std::string &file_name)
        {
            return AddSuffix(file_name, ".compile_error");
        }

        // 标准输入输出错误文件
        static std::string Stdin(const std::string &file_name)
        {
            return AddSuffix(file_name, ".stdin");
        }

        static std::string Stdout(const std::string &file_name)
        {
            return AddSuffix(file_name, ".stdout");
        }

        static std::string Stderr(const std::string &file_name)
        {
            return AddSuffix(file_name, ".stderr");
        }
    };

    // 文件工具类: 文件判断、读写、唯一文件名生成
    class FileUtil
    {
    public:
        static void EnsureDir(const std::string &dir_path)
        {
            if (mkdir(dir_path.c_str(), 0755) != 0 && errno != EEXIST)
            {
                // Ignore if already exists
            }
        }

        // 判断文件是否存在
        static bool IsFileExists(const std::string &path_name)
        {
            struct stat st;
            if (stat(path_name.c_str(), &st) == 0)
            {
                return true;
            }
            return false;
        }

        // 生成唯一文件名(毫秒时间戳 + 进程PID + 进程内原子自增ID，防同机多 Worker 撞名)
        static std::string UniqFileName()
        {
            static std::atomic_uint id(0);
            unsigned int seq = id.fetch_add(1) + 1;
            std::string ms = TimeUtil::GetTimeMs();
            return ms + "_" + std::to_string(getpid()) + "_" + std::to_string(seq);
        }

        // 写入文件
        static bool WriteFile(const std::string &target, const std::string &content)
        {
            std::ofstream out(target);
            if (!out.is_open())
                return false;

            out.write(content.c_str(), content.size());
            out.close();
            return true;
        }

        // 有界读取文件，防止大输出打爆内存或超过 PulseRPC 1MB 单帧上限
        static bool ReadFileBounded(const std::string &target, std::string *content, size_t max_bytes = 65536)
        {
            content->clear();
            std::ifstream in(target, std::ios::binary);
            if (!in.is_open())
            {
                return false;
            }
            content->resize(max_bytes);
            in.read(&(*content)[0], static_cast<std::streamsize>(max_bytes));
            std::streamsize n = in.gcount();
            content->resize(static_cast<size_t>(n));
            if (in.peek() != std::ifstream::traits_type::eof())
            {
                content->append("\n... [输出超过限制已截断]");
            }
            in.close();
            return true;
        }

        // 读取文件, keep控制是否保留换行符
        static bool ReadFile(const std::string &target, std::string *content, bool keep = false)
        {
            (*content).clear();
            std::ifstream in(target);
            if (!in.is_open())
                return false;

            std::string line;              // 出参
            while (std::getline(in, line)) // 读取一行
            {
                (*content) += line;
                (*content) += (keep ? "\n" : "");
            }
            in.close();
            return true;
        }
    };

    // 字符串工具类: 字符串分割
    class StringUtil
    {
    public:
        // 分隔字符串, 合并连续分隔符（纯 C++11，移除 Boost 依赖）
        static void SplitString(const std::string &src, std::vector<std::string> *target, const std::string &sep)
        {
            target->clear();
            size_t start = src.find_first_not_of(sep);
            while (start != std::string::npos)
            {
                size_t end = src.find_first_of(sep, start);
                if (end == std::string::npos)
                {
                    target->push_back(src.substr(start));
                    break;
                }
                target->push_back(src.substr(start, end - start));
                start = src.find_first_not_of(sep, end);
            }
        }
    };
}