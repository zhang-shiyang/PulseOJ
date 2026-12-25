#pragma once

#include <chrono>
#include <fcntl.h>
#include <iostream>
#include <signal.h>
#include <sys/resource.h>
#include <sys/stat.h>
#include <sys/types.h>
#include <sys/wait.h>
#include <thread>
#include <unistd.h>
#include "../comm/Log.hpp"
#include "../comm/Util.hpp"

namespace ns_compiler
{
    using namespace LogModule;
    using namespace UtilModule;

    // 编译模块（带资源限制与墙钟超时强杀，防止模板炸弹与阻塞编译）
    class Compiler
    {
    public:
        Compiler() = default;
        ~Compiler() = default;

        // 编译源文件（C++/C 生成可执行程序，Python 执行语法预检）
        static bool Compile(const std::string &file_name, const std::string &lang = "cpp", int wall_timeout_ms = 12000)
        {
            std::string err_path = PathUtil::CompileError(file_name);
            std::string exe_path = PathUtil::Exe(file_name);
            std::string src_path = PathUtil::Src(file_name, lang);

            pid_t pid = fork();
            if (pid < 0)
            {
                OJ_LOG(LogLevel::ERROR) << "创建编译子进程失败";
                return false;
            }
            else if (pid == 0)
            {
                // 子进程：严禁调用带锁的日志或 exit()，仅执行异步信号安全操作与 _exit()
                umask(0);
                int err_fd = open(err_path.c_str(), O_CREAT | O_WRONLY | O_TRUNC, 0644);
                if (err_fd < 0)
                {
                    _exit(1);
                }

                dup2(err_fd, 2);
                close(err_fd);

                // 限制编译器资源（防递归模板炸弹耗尽 CPU/内存/磁盘）
                struct rlimit cpu_rl;
                cpu_rl.rlim_cur = 10;
                cpu_rl.rlim_max = 10;
                setrlimit(RLIMIT_CPU, &cpu_rl);

                struct rlimit mem_rl;
                mem_rl.rlim_cur = 1024ull * 1024ull * 1024ull; // 1 GB 虚拟内存上限
                mem_rl.rlim_max = 1024ull * 1024ull * 1024ull;
                setrlimit(RLIMIT_AS, &mem_rl);

                struct rlimit fsize_rl;
                fsize_rl.rlim_cur = 4u * 1024u * 1024u; // 4 MB
                fsize_rl.rlim_max = 4u * 1024u * 1024u;
                setrlimit(RLIMIT_FSIZE, &fsize_rl);

                if (lang == "c")
                {
                    execlp("gcc", "gcc", "-o", exe_path.c_str(), src_path.c_str(),
                           "-D", "COMPILER_ONLINE", "-std=c11", "-lm",
                           "-fmax-errors=5", "-fno-diagnostics-show-caret", nullptr);
                }
                else if (lang == "python")
                {
                    execlp("python3", "python3", "-I", "-B", "-m", "py_compile",
                           src_path.c_str(), nullptr);
                }
                else
                {
                    execlp("g++", "g++", "-o", exe_path.c_str(), src_path.c_str(),
                           "-D", "COMPILER_ONLINE", "-std=c++17",
                           "-fmax-errors=5", "-fno-diagnostics-show-caret", nullptr);
                }
                _exit(2);
            }
            else
            {
                // 父进程：带墙钟超时轮询，超时直接 SIGKILL 强杀 g++
                auto deadline = std::chrono::steady_clock::now() + std::chrono::milliseconds(wall_timeout_ms);
                int status = 0;
                bool finished = false;
                while (true)
                {
                    pid_t r = waitpid(pid, &status, WNOHANG);
                    if (r == pid)
                    {
                        finished = true;
                        break;
                    }
                    if (r < 0)
                    {
                        break;
                    }
                    if (std::chrono::steady_clock::now() >= deadline)
                    {
                        kill(pid, SIGKILL);
                        waitpid(pid, &status, 0);
                        FileUtil::WriteFile(err_path, "编译超时（已触发编译器墙钟超时保护）\n");
                        OJ_LOG(LogLevel::WARNING) << src_path << " 编译超时，已强杀";
                        return false;
                    }
                    std::this_thread::sleep_for(std::chrono::milliseconds(20));
                }

                bool ok_output = (lang == "python") ? true : FileUtil::IsFileExists(exe_path);
                if (finished && WIFEXITED(status) && WEXITSTATUS(status) == 0 && ok_output)
                {
                    OJ_LOG(LogLevel::INFO) << src_path << " 编译/语法检查成功";
                    return true;
                }
            }
            OJ_LOG(LogLevel::ERROR) << "编译失败, 未生成可执行程序";
            return false;
        }
    };
} // namespace ns_compiler