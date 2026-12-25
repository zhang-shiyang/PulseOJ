#pragma once

#include <chrono>
#include <cstddef>
#include <cstdlib>
#include <fcntl.h>
#include <iostream>
#include <signal.h>
#include <sys/resource.h>
#include <sys/stat.h>
#include <sys/time.h>
#include <sys/types.h>
#include <sys/wait.h>
#include <thread>
#include <vector>

#if defined(__linux__) && defined(__x86_64__)
#include <linux/audit.h>
#include <linux/filter.h>
#include <linux/seccomp.h>
#include <sys/prctl.h>
#include <sys/syscall.h>
#endif

#include "../comm/Log.hpp"
#include "../comm/Util.hpp"

namespace ns_runner
{
    using namespace LogModule;
    using namespace UtilModule;

    // 运行模块: 执行用户程序, 限制资源, 重定向输入输出
    class Runner
    {
    public:
        Runner() = default;
        ~Runner() = default;

        // 设置进程资源限制（CPU / 内存 / 输出文件大小）
        static void SetProcLimit(int _cpu_limit, int _mem_limit)
        {
            // 设置CPU时长限制(秒)
            struct rlimit cpu_rlimit;
            cpu_rlimit.rlim_max = RLIM_INFINITY;
            cpu_rlimit.rlim_cur = _cpu_limit;
            setrlimit(RLIMIT_CPU, &cpu_rlimit);

            // 设置内存大小限制(KB)
            struct rlimit mem_rlimit;
            mem_rlimit.rlim_max = RLIM_INFINITY;
            mem_rlimit.rlim_cur = static_cast<rlim_t>(_mem_limit) * 1024;
            setrlimit(RLIMIT_AS, &mem_rlimit);

            // 限制单次输出文件最大 16 MB，防止死循环输出打满磁盘
            struct rlimit fsize_rlimit;
            fsize_rlimit.rlim_cur = 16u * 1024u * 1024u;
            fsize_rlimit.rlim_max = 16u * 1024u * 1024u;
            setrlimit(RLIMIT_FSIZE, &fsize_rlimit);
        }

        // 安装内核级 seccomp-BPF 系统调用拦截过滤器（零外部依赖）
        static bool InstallSeccompSandbox()
        {
#if defined(__linux__) && defined(__x86_64__)
            if (prctl(PR_SET_NO_NEW_PRIVS, 1, 0, 0, 0) != 0)
            {
                return false;
            }

            static const int kBlockedSyscalls[] = {
                // 禁止派生子进程 / Fork 炸弹 / system() / popen()
                __NR_fork,
                __NR_vfork,
                __NR_clone,
#ifdef __NR_clone3
                __NR_clone3,
#endif
                // 禁止网络访问（防内网扫描与反弹 Shell）
                __NR_socket,
                __NR_connect,
                __NR_bind,
                __NR_listen,
                __NR_accept,
                __NR_accept4,
                __NR_sendto,
                __NR_recvfrom,
                // 禁止破坏性文件操作与权限修改
                __NR_unlink,
                __NR_unlinkat,
                __NR_rmdir,
                __NR_rename,
                __NR_renameat,
                __NR_chmod,
                __NR_fchmod,
                __NR_chown,
                __NR_fchown,
                __NR_lchown,
                __NR_symlink,
                __NR_link,
                // 禁止进程/系统级越权调用
                __NR_kill,
                __NR_ptrace,
                __NR_mount,
                __NR_umount2,
                __NR_chroot,
                __NR_reboot,
                __NR_setuid,
                __NR_setgid,
            };

            std::vector<struct sock_filter> filter;
            // 1. 校验架构为 x86_64，防止 32 位 syscall 号绕过
            filter.push_back(BPF_STMT(BPF_LD | BPF_W | BPF_ABS, offsetof(struct seccomp_data, arch)));
            filter.push_back(BPF_JUMP(BPF_JMP | BPF_JEQ | BPF_K, AUDIT_ARCH_X86_64, 1, 0));
            filter.push_back(BPF_STMT(BPF_RET | BPF_K, SECCOMP_RET_KILL));

            // 2. 加载当前系统调用号
            filter.push_back(BPF_STMT(BPF_LD | BPF_W | BPF_ABS, offsetof(struct seccomp_data, nr)));

            // 3. 命中黑名单立即 KILL（内核向子进程发送 SIGSYS）
            for (int nr : kBlockedSyscalls)
            {
                filter.push_back(BPF_JUMP(BPF_JMP | BPF_JEQ | BPF_K, static_cast<unsigned int>(nr), 0, 1));
                filter.push_back(BPF_STMT(BPF_RET | BPF_K, SECCOMP_RET_KILL));
            }

            // 4. 其余正常运行时调用放行
            filter.push_back(BPF_STMT(BPF_RET | BPF_K, SECCOMP_RET_ALLOW));

            struct sock_fprog prog;
            prog.len = static_cast<unsigned short>(filter.size());
            prog.filter = filter.data();

            if (prctl(PR_SET_SECCOMP, SECCOMP_MODE_FILTER, &prog) != 0)
            {
                return false;
            }
#endif
            return true;
        }

        // 运行可执行程序或解释器脚本, 返回状态码
        static int Run(const std::string &file_name, int cpu_limit, int mem_limit, const std::string &lang = "cpp")
        {
            std::string _execute = PathUtil::Exe(file_name);
            std::string _src = PathUtil::Src(file_name, lang);
            std::string _stdin = PathUtil::Stdin(file_name);
            std::string _stdout = PathUtil::Stdout(file_name);
            std::string _stderr = PathUtil::Stderr(file_name);

            umask(0);
            int _stdin_fd = open(_stdin.c_str(), O_CREAT | O_RDONLY, 0644);
            int _stdout_fd = open(_stdout.c_str(), O_CREAT | O_WRONLY | O_TRUNC, 0644);
            int _stderr_fd = open(_stderr.c_str(), O_CREAT | O_WRONLY | O_TRUNC, 0644);

            if (_stdin_fd < 0 || _stdout_fd < 0 || _stderr_fd < 0)
            {
                OJ_LOG(LogLevel::ERROR) << "运行时打开标准文件失败";
                return -1;
            }

            pid_t pid = fork();
            if (pid < 0)
            {
                OJ_LOG(LogLevel::ERROR) << "运行时创建子进程失败";
                close(_stdin_fd);
                close(_stdout_fd);
                close(_stderr_fd);
                return -2;
            }
            else if (pid == 0)
            {
                // 子进程: 重定向并执行程序
                dup2(_stdin_fd, 0);
                dup2(_stdout_fd, 1);
                dup2(_stderr_fd, 2);
                close(_stdin_fd);
                close(_stdout_fd);
                close(_stderr_fd);

                int eff_mem = (lang == "python" && mem_limit < 262144) ? 262144 : mem_limit;
                SetProcLimit(cpu_limit, eff_mem);
                if (!InstallSeccompSandbox())
                {
                    _exit(126);
                }
                if (lang == "python")
                {
                    execlp("python3", "python3", "-I", "-B", _src.c_str(), nullptr);
                }
                else
                {
                    execl(_execute.c_str(), _execute.c_str(), nullptr);
                }

                _exit(1);
            }
            else
            {
                // 父进程: 带墙钟真实时间超时等待子进程退出（防 sleep/阻塞读绕过 RLIMIT_CPU）
                close(_stdin_fd);
                close(_stdout_fd);
                close(_stderr_fd);

                int wall_ms = (cpu_limit > 0 ? (cpu_limit + 2) : 3) * 1000;
                auto deadline = std::chrono::steady_clock::now() + std::chrono::milliseconds(wall_ms);
                int status = 0;
                while (true)
                {
                    pid_t r = waitpid(pid, &status, WNOHANG);
                    if (r == pid)
                    {
                        break;
                    }
                    if (r < 0)
                    {
                        return -2;
                    }
                    if (std::chrono::steady_clock::now() >= deadline)
                    {
                        kill(pid, SIGKILL);
                        waitpid(pid, &status, 0);
                        OJ_LOG(LogLevel::WARNING) << "用户程序触发墙钟超时(" << wall_ms << "ms)，已强杀";
                        return SIGXCPU;
                    }
                    std::this_thread::sleep_for(std::chrono::milliseconds(15));
                }

                int sig = WIFSIGNALED(status) ? WTERMSIG(status) : 0;
                OJ_LOG(LogLevel::INFO) << "运行完毕, signal: " << sig;
                return sig;
            }
        }
    };
}