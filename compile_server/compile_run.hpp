#pragma once

#include <algorithm>
#include <cctype>
#include <signal.h>
#include <sstream>
#include <json/json.h>
#include "../comm/Log.hpp"
#include "../comm/Util.hpp"
#include "compiler.hpp"
#include "runner.hpp"

namespace ns_compile_and_run
{
    using namespace LogModule;
    using namespace UtilModule;
    using namespace ns_compiler;
    using namespace ns_runner;

    // 编译运行模块: 整合编译、运行、结果返回、临时文件清理
    class CompileAndRun
    {
    public:
        // 清理本次请求产生的所有临时文件
        static void RemoveTempFile(const std::string &file_name, const std::string &lang = "cpp")
        {
            if (file_name.empty()) return;
            unlink(PathUtil::Src(file_name, lang).c_str());
            unlink(PathUtil::Exe(file_name).c_str());
            unlink(PathUtil::CompileError(file_name).c_str());
            unlink(PathUtil::Stdin(file_name).c_str());
            unlink(PathUtil::Stdout(file_name).c_str());
            unlink(PathUtil::Stderr(file_name).c_str());
        }

        // 检测源码中是否包含绝对路径 #include（防止 #include "/etc/passwd" 或 "/dev/random" 攻击）
        static bool HasForbiddenInclude(const std::string &code)
        {
            std::istringstream iss(code);
            std::string line;
            while (std::getline(iss, line))
            {
                size_t p = 0;
                while (p < line.size() && std::isspace(static_cast<unsigned char>(line[p]))) ++p;
                if (p >= line.size() || line[p] != '#') continue;
                ++p;
                while (p < line.size() && std::isspace(static_cast<unsigned char>(line[p]))) ++p;
                if (line.compare(p, 7, "include") != 0) continue;
                p += 7;
                while (p < line.size() && std::isspace(static_cast<unsigned char>(line[p]))) ++p;
                if (p + 1 < line.size() && (line[p] == '"' || line[p] == '<') && line[p + 1] == '/')
                {
                    return true;
                }
            }
            return false;
        }

        // 状态码转描述信息
        static std::string CodeToDesc(int code, const std::string &file_name)
        {
            std::string desc;
            switch (code)
            {
            case 0:
                desc = "编译运行成功";
                break;
            case -1:
                desc = "提交的代码为空或格式非法";
                break;
            case -2:
                desc = "系统内部错误";
                break;
            case -3:
                FileUtil::ReadFileBounded(PathUtil::CompileError(file_name), &desc, 65536);
                break;
            case -7:
                desc = "安全拦截：禁止引用绝对路径头文件（#include \"/...\"）";
                break;
            case -8:
                desc = "提交代码体积超出限制（最大 64KB）";
                break;
            case SIGABRT:
                desc = "内存超过限制";
                break;
            case SIGXCPU:
                desc = "CPU使用超时";
                break;
            case SIGFPE:
                desc = "浮点数溢出";
                break;
            case SIGSEGV:
                desc = "段错误（内存非法访问）";
                break;
            case SIGXFSZ:
                desc = "输出超出文件大小限制（16MB）";
                break;
            case SIGSYS:
                desc = "触发沙箱安全拦截（禁止危险系统调用，SIGSYS）";
                break;
            default:
                desc = "未知错误: " + std::to_string(code);
                break;
            }
            return desc;
        }

        // 编译运行服务入口
        // 输入: JSON字符串(代码、输入、资源限制)
        // 输出: JSON字符串(状态、描述、运行结果)
        static void Start(const std::string &in_json, std::string *out_json)
        {
            Json::Value in_value;
            Json::Reader reader;
            if (!reader.parse(in_json, in_value) || !in_value.isObject())
            {
                Json::Value err;
                err["status"] = -1;
                err["reason"] = "请求 JSON 格式非法";
                Json::FastWriter fw;
                *out_json = fw.write(err);
                return;
            }

            std::string code = in_value["code"].isString() ? in_value["code"].asString() : "";
            std::string input = in_value["input"].isString() ? in_value["input"].asString() : "";
            std::string lang = in_value["language"].isString() ? in_value["language"].asString() : "cpp";
            if (lang != "cpp" && lang != "c" && lang != "python")
            {
                Json::Value err;
                err["status"] = -1;
                err["reason"] = "不支持的编程语言: " + lang;
                Json::FastWriter fw;
                *out_json = fw.write(err);
                return;
            }
            int cpu_limit = in_value["cpu_limit"].isIntegral() ? in_value["cpu_limit"].asInt() : 2;
            int mem_limit = in_value["mem_limit"].isIntegral() ? in_value["mem_limit"].asInt() : 65536;
            cpu_limit = std::max(1, std::min(cpu_limit, 10));
            mem_limit = std::max(16384, std::min(mem_limit, 524288));

            int status_code = 0; // 状态码
            int run_result = 0;  // 运行结果
            Json::Value out_value; // 出参
            std::string file_name;

            // 代码为空或超长
            if (code.empty())
            {
                status_code = -1;
                goto END;
            }
            if (code.size() > 65536 || input.size() > 65536)
            {
                status_code = -8;
                goto END;
            }
            // 前置拦截绝对路径 #include（仅 C/C++）
            if ((lang == "cpp" || lang == "c") && HasForbiddenInclude(code))
            {
                status_code = -7;
                goto END;
            }

            // 确保临时编译目录存在
            FileUtil::EnsureDir(temp_path);

            // 生成唯一文件名
            file_name = FileUtil::UniqFileName();

            // 写入源文件与标准输入文件
            if (!FileUtil::WriteFile(PathUtil::Src(file_name, lang), code) ||
                !FileUtil::WriteFile(PathUtil::Stdin(file_name), input))
            {
                status_code = -2;
                goto END;
            }

            // 编译 / 语法预检
            if (!Compiler::Compile(file_name, lang))
            {
                status_code = -3;
                goto END;
            }

            // 运行
            run_result = Runner::Run(file_name, cpu_limit, mem_limit, lang);
            if (run_result < 0)
                status_code = -2;
            else if (run_result > 0)
                status_code = run_result;
            else
                status_code = 0; // 运行成功


        END:
            out_value["status"] = status_code;
            out_value["reason"] = CodeToDesc(status_code, file_name);
            out_value["language"] = lang;

            // 运行成功, 有界读取输出（防止大输出撞爆 PulseRPC 1MB 帧上限）
            if (status_code == 0)
            {
                std::string stdout_str; // 出参
                FileUtil::ReadFileBounded(PathUtil::Stdout(file_name), &stdout_str, 65536);
                out_value["stdout"] = stdout_str;

                std::string stderr_str;
                FileUtil::ReadFileBounded(PathUtil::Stderr(file_name), &stderr_str, 65536);
                out_value["stderr"] = stderr_str;
            }

            // 构造返回JSON
            Json::StyledWriter writer;
            *out_json = writer.write(out_value);

            // 清理临时文件
            RemoveTempFile(file_name, lang);
        }
    };
}