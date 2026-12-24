> [English](README.md) | **简体中文**

# PulseOJ

[![PulseOJ CI](https://github.com/zhang-shiyang/PulseOJ/actions/workflows/ci.yml/badge.svg)](https://github.com/zhang-shiyang/PulseOJ/actions/workflows/ci.yml)
![C++17](https://img.shields.io/badge/C++-17-00599C?style=flat-square&logo=cplusplus&logoColor=white)
![Powered by](https://img.shields.io/badge/Powered%20by-PulseNet%20%2B%20PulseRPC-2EA44F?style=flat-square)
![Build](https://img.shields.io/badge/CMake-3.14+-064F8C?style=flat-square&logo=cmake&logoColor=white)
![License](https://img.shields.io/badge/License-MIT-blue?style=flat-square)

**PulseOJ** 是一款基于自研 **[`PulseNet`](https://github.com/zhang-shiyang/PulseNet)**（高并发 Reactor 网络引擎）与 **[`PulseRPC`](https://github.com/zhang-shiyang/PulseRPC)**（分布式 RPC 框架 + `PulseConfig` 配置中心）构建的 **C++ 分布式在线判题系统**。

相比传统静态配置编译机的单机/短连接 OJ，PulseOJ 彻底移除了静态节点配置与 `ctemplate`/`boost`/`mysqlclient` 等重型依赖，实现了**判题节点动态扩缩容、长连接 RPC 调度与故障自动转移、子进程 CPU/内存沙箱隔离，以及基于 `PulseConfig` 的免重启热运维管控**。

---

## 核心特性

- **动态判题集群（`PulseRPC` 驱动）**：`compile_worker` 启动后自动向 `RegistryServer` 注册 `CompileAndRun` 强类型 RPC 方法，底层由 `PulseNet` 多线程 Reactor + 独立业务线程池并发执行编译与运行，支持随时增删节点、宕机自动摘除与自动重试故障转移。
- **内核级安全沙箱（`seccomp-BPF` + `setrlimit`）**：每次判题通过 `fork` + `exec` 在独立子进程中执行，通过 `setrlimit(RLIMIT_CPU / RLIMIT_AS / RLIMIT_FSIZE)` 限制 CPU、内存与输出文件大小（16MB），并内置零外部依赖的 Linux `seccomp-BPF` 系统调用过滤器，拦截 `fork`/`clone`/`socket`/`connect`/`unlink`/`ptrace` 等危险调用（触发即以 `SIGSYS` 强杀）并自动清理全部临时文件。
- **异步判题队列与提交历史**：除兼容同步 `POST /judge/:id` 外，新增 `POST /judge_async/:id`、`GET /submission/:sid` 与 `GET /submissions` 接口，提交后毫秒级返回 `submission_id`（`Pending → Judging → Finished`），后台线程池并发经 `PulseRPC` 调度判题。
- **免重启热运维（`PulseConfig` 联动）**：`oj_server` 订阅 `PulseConfig` 的 `Pub/Sub` 主题，在 Web 控制台修改 `oj.maintenance_mode`（维护模式开关）或 `oj.judge_timeout_ms`（判题超时阈值）后毫秒级热生效，无需重启服务。
- **零重型依赖，一键构建**：内置轻量 C++ HTML 模板渲染器（替换 `ctemplate`）与纯 C++ 字符串分割（替换 `Boost`），CMake 优先复用本地 `../PulseRPC`，找不到时自动通过 `FetchContent` 拉取 `PulseRPC v1.0.1` 与 `PulseNet v1.0.0`。

---

## 整体架构

```mermaid
flowchart TD
    User["浏览器（刷题网页）\nhttp://localhost:8081"] --> OJ["oj_server\nMVC 门户 / 题库 / 轻量模板渲染"]
    Admin["运维浏览器（配置控制台）\nhttp://localhost:8085"] --> CfgWeb["PulseConfig Web 网关"]

    OJ -->|"订阅热推送 (Topic: cfg:*)"| Broker["TopicServer (Pub/Sub)"]
    CfgWeb -->|"RPC 读写配置"| CfgSrv["PulseConfig Server"]
    CfgSrv -->|"广播变更"| Broker

    OJ -->|"PulseRPC 发现 + 负载均衡 + 失败重试"| Reg["RegistryServer"]
    OJ -->|"强类型 RPC: CompileAndRun"| W1["compile_worker #1\nPulseNet + WorkerPool + g++/setrlimit"]
    OJ -->|"故障自动转移"| W2["compile_worker #2\nPulseNet + WorkerPool + g++/setrlimit"]
    W1 -.->|"自动注册/断连下线"| Reg
    W2 -.->|"自动注册/断连下线"| Reg
```

---

## 快速开始

### 1. 克隆与编译（仅需 `g++`、`cmake`、`libjsoncpp-dev`）

```bash
git clone https://github.com/zhang-shiyang/PulseOJ.git
cd PulseOJ
sudo apt update && sudo apt install -y g++ cmake make pkg-config libjsoncpp-dev

cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build -j
```

### 2. 运行全链路分布式判题测试

```bash
# 自动拉起注册中心、主题服务、PulseConfig、2 台 compile_worker，验证 6 项全链路能力：
# 1) HTML 渲染  2) 真实 C++ 编译运行(AC + 编译错误)  3) 强杀判题机自动故障转移
# 4) seccomp-BPF 沙箱拦截 fork/socket(SIGSYS)  5) 异步判题队列与历史查询  6) PulseConfig 维护开关热生效
./build/oj_e2e_test
```

### 3. 一键启动完整分布式集群

```bash
./start_oj.sh
```

启动后在浏览器打开：
- **OJ 刷题门户**：`http://localhost:8081`（点击题库即可在线写 C++ 代码并提交判题）
- **PulseConfig 运维控制台**：`http://localhost:8085`（新增/修改 `oj.maintenance_mode = true`，立即热开启 OJ 维护模式！）

---

## 目录结构

```text
PulseOJ/
├── .github/workflows/ci.yml     # GitHub Actions 自动构建与 E2E 测试 CI
├── CMakeLists.txt               # 优先复用 ../PulseRPC，回退 FetchContent(v1.0.1)
├── LICENSE                      # MIT License
├── README.md
├── start_oj.sh                  # 一键启动完整分布式 OJ + PulseConfig 集群
├── comm/                        # 公共工具：httplib.h / Log.hpp / Mutex.hpp / Util.hpp
├── compile_server/              # 分布式判题 Worker：compile_server.cc / compile_run.hpp / compiler.hpp / runner.hpp
├── oj_server/                   # Web 门户：oj_server.cc / oj_control.hpp / oj_model.hpp / oj_view.hpp / questions/ / template_html/ / wwwroot/
└── tests/
    └── oj_e2e_test.cpp          # 全链路端到端自动化测试
```
