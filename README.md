> **English** | [简体中文](README.zh-CN.md)

# PulseOJ

[![PulseOJ CI](https://github.com/zhang-shiyang/PulseOJ/actions/workflows/ci.yml/badge.svg)](https://github.com/zhang-shiyang/PulseOJ/actions/workflows/ci.yml)
![C++17](https://img.shields.io/badge/C++-17-00599C?style=flat-square&logo=cplusplus&logoColor=white)
![Powered by](https://img.shields.io/badge/Powered%20by-PulseNet%20%2B%20PulseRPC-2EA44F?style=flat-square)
![Build](https://img.shields.io/badge/CMake-3.14+-064F8C?style=flat-square&logo=cmake&logoColor=white)
![License](https://img.shields.io/badge/License-MIT-blue?style=flat-square)

**PulseOJ** is a **distributed C++ Online Judge system** built on top of **[`PulseNet`](https://github.com/zhang-shiyang/PulseNet)** (high-concurrency Reactor engine) and **[`PulseRPC`](https://github.com/zhang-shiyang/PulseRPC)** (distributed RPC framework + `PulseConfig` center).

Compared to traditional single-node or static-config OJ setups, PulseOJ eliminates static worker lists and heavy dependencies (`ctemplate`, `boost`, `mysqlclient`), delivering **dynamic worker cluster scaling, persistent RPC scheduling with automatic failover, Linux `seccomp-BPF` + `setrlimit` kernel sandboxing, async submission queues, and zero-restart hot operations via `PulseConfig`**.

---

## Key Features

- **Dynamic Judge Worker Cluster (`PulseRPC`)**: `compile_worker` nodes auto-register the strongly typed `CompileAndRun` RPC method with `RegistryServer`. Powered by `PulseNet` multi-Reactor + worker pools, nodes can be added or killed at runtime with automatic failover.
- **Kernel-Level Security Sandbox (`seccomp-BPF` + `setrlimit`)**: Every submission executes in an isolated `fork` + `exec` child process constrained by `RLIMIT_CPU`, `RLIMIT_AS`, and `RLIMIT_FSIZE` (16MB), plus a zero-dependency Linux `seccomp-BPF` syscall filter blocking dangerous syscalls (`fork`, `clone`, `socket`, `connect`, `unlink`, `ptrace` — killed immediately with `SIGSYS`) and cleaning all temporary artifacts.
- **Async Judge Queue & Submission History**: Alongside synchronous `POST /judge/:id`, exposes `POST /judge_async/:id`, `GET /submission/:sid`, and `GET /submissions`, returning a `submission_id` in milliseconds (`Pending → Judging → Finished`).
- **Zero-Restart Hot Ops (`PulseConfig`)**: `oj_server` subscribes to `PulseConfig` Pub/Sub topics; toggling `oj.maintenance_mode` or tuning `oj.judge_timeout_ms` in the Web Console takes effect in milliseconds without restarting.
- **Lightweight Build**: Replaces `ctemplate` and `Boost` with built-in minimal C++ helpers; CMake reuses sibling `../PulseRPC` or automatically fetches `PulseRPC v1.0.1` + `PulseNet v1.0.0`.

---

## Architecture

```mermaid
flowchart TD
    User["Browser (OJ Portal)\nhttp://localhost:8081"] --> OJ["oj_server\nMVC Portal / Problem Bank / Template Renderer"]
    Admin["Ops Browser (Config UI)\nhttp://localhost:8085"] --> CfgWeb["PulseConfig Web Gateway"]

    OJ -->|"Pub/Sub Hot Push (Topic: cfg:*)"| Broker["TopicServer"]
    CfgWeb -->|"RPC Read/Write"| CfgSrv["PulseConfig Server"]
    CfgSrv -->|"Broadcast"| Broker

    OJ -->|"PulseRPC Discovery + LB + Retry"| Reg["RegistryServer"]
    OJ -->|"Typed RPC: CompileAndRun"| W1["compile_worker #1\nPulseNet + WorkerPool + seccomp-BPF"]
    OJ -->|"Auto Failover"| W2["compile_worker #2\nPulseNet + WorkerPool + seccomp-BPF"]
    W1 -.->|"Register / Evict"| Reg
    W2 -.->|"Register / Evict"| Reg
```

---

## Quick Start

```bash
git clone https://github.com/zhang-shiyang/PulseOJ.git
cd PulseOJ
sudo apt update && sudo apt install -y g++ cmake make pkg-config libjsoncpp-dev

cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build -j

# Run full distributed E2E test suite (6 checks: HTML render, AC/CE compile,
# worker kill failover, seccomp-BPF SIGSYS sandbox, async queue, PulseConfig hot toggle)
./build/oj_e2e_test

# Launch full cluster (OJ Portal: http://localhost:8081 | PulseConfig: http://localhost:8085)
./start_oj.sh
```

---

## License

[MIT License](LICENSE)
