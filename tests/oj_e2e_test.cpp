#include <chrono>
#include <csignal>
#include <cstdio>
#include <cstdlib>
#include <iostream>
#include <string>
#include <sys/wait.h>
#include <thread>
#include <unistd.h>

#include "../compile_server/compile_run.hpp"
#include "../oj_server/oj_control.hpp"
#include "config_sdk.hpp"
#include "config_server_node.hpp"
#include "rpc/server/servers.hpp"

#define CHECK(cond)                                                                              \
    do                                                                                           \
    {                                                                                            \
        if (!(cond))                                                                             \
        {                                                                                        \
            std::cerr << "CHECK FAILED at " << __FILE__ << ":" << __LINE__ << ": " #cond << "\n"; \
            std::exit(1);                                                                        \
        }                                                                                        \
    } while (0)

static pid_t spawnProcess(std::function<void()> fn)
{
    pid_t pid = fork();
    CHECK(pid >= 0);
    if (pid == 0)
    {
        fn();
        _exit(0);
    }
    return pid;
}

static void killAndReap(pid_t &pid)
{
    if (pid > 0)
    {
        kill(pid, SIGKILL);
        int status = 0;
        waitpid(pid, &status, 0);
        pid = -1;
    }
}

int main()
{
    // Switch working directory to oj_server/ so ./questions and ./template_html resolve cleanly
    if (chdir("oj_server") != 0)
    {
        if (chdir("../oj_server") != 0)
        {
            std::cerr << "Failed to chdir to oj_server/" << std::endl;
            return 1;
        }
    }

    const int reg_port = 18380;
    const int broker_port = 17370;
    const int cfg_port = 19600;
    const int worker1_port = 19601;
    const int worker2_port = 19602;
    const std::string persist_file = "/tmp/pulseoj_e2e_cfg.json";
    std::remove(persist_file.c_str());

    pid_t reg_pid = spawnProcess([=]() {
        rpc::server::RegistryServer reg(reg_port);
        reg.start();
    });
    pid_t broker_pid = spawnProcess([=]() {
        rpc::server::TopicServer broker(broker_port);
        broker.start();
    });
    std::this_thread::sleep_for(std::chrono::milliseconds(250));

    pid_t cfg_pid = spawnProcess([=]() {
        config_center::ConfigServerNode cfg("127.0.0.1", cfg_port, "127.0.0.1", reg_port,
                                            "127.0.0.1", broker_port, persist_file, 1, 2);
        cfg.start();
    });

    auto run_worker = [=](int port) {
        rpc::server::RpcServer srv(rpc::Address("127.0.0.1", port), true,
                                   rpc::Address("127.0.0.1", reg_port), 1, 2);
        srv.registerTypedMethod("CompileAndRun", [](const std::string &in_json) -> std::string {
            std::string out_json;
            ns_compile_and_run::CompileAndRun::Start(in_json, &out_json);
            return out_json;
        });
        srv.start();
    };

    pid_t worker1_pid = spawnProcess([=]() { run_worker(worker1_port); });
    pid_t worker2_pid = spawnProcess([=]() { run_worker(worker2_port); });
    std::this_thread::sleep_for(std::chrono::milliseconds(350));

    {
        ns_control::Control ctrl("127.0.0.1", reg_port, "127.0.0.1", broker_port, 5000, 2);

        // [TEST 1] HTML template rendering (zero ctemplate dependency)
        std::cout << "[TEST 1] Question list & detail HTML rendering..." << std::endl;
        std::string list_html, one_html;
        CHECK(ctrl.AllQuestions(&list_html));
        CHECK(list_html.find("判断回文数") != std::string::npos);
        CHECK(list_html.find("两数之和") != std::string::npos);
        CHECK(list_html.find("爬楼梯") != std::string::npos);
        CHECK(list_html.find("LRU缓存") != std::string::npos);
        CHECK(list_html.find("接雨水") != std::string::npos);
        CHECK(list_html.find("合并K个升序链表") != std::string::npos);
        CHECK(ctrl.Question("3", &one_html));
        CHECK(one_html.find("climbStairs") != std::string::npos);
        std::cout << "  PASSED" << std::endl;

        // [TEST 2] Real C++ submission compiled & executed on distributed CompileWorker
        std::cout << "[TEST 2] Real C++ code submission (AC + Compile Error) via PulseRPC..." << std::endl;
        {
            Json::Value req;
            req["code"] =
                "#include <iostream>\n"
                "using namespace std;\n"
                "class Solution {\n"
                "public:\n"
                "    int climbStairs(int n) {\n"
                "        if (n <= 2) return n;\n"
                "        int a = 1, b = 2;\n"
                "        for (int i = 3; i <= n; ++i) { int c = a + b; a = b; b = c; }\n"
                "        return b;\n"
                "    }\n"
                "};\n";
            req["input"] = "";
            std::string in_json, out_json;
            rpc::JsonUtil::serialize(req, in_json);
            ctrl.Judge("3", in_json, &out_json);

            Json::Value rsp;
            CHECK(rpc::JsonUtil::unserialize(out_json, rsp));
            CHECK(rsp["status"].asInt() == 0);
            CHECK(rsp["stdout"].asString().find("通过全部测试用例") != std::string::npos);
        }
        {
            Json::Value req;
            req["code"] = "int broken_syntax( {";
            req["input"] = "";
            std::string in_json, out_json;
            rpc::JsonUtil::serialize(req, in_json);
            ctrl.Judge("3", in_json, &out_json);

            Json::Value rsp;
            CHECK(rpc::JsonUtil::unserialize(out_json, rsp));
            CHECK(rsp["status"].asInt() == -3); // Compile error
        }
        std::cout << "  PASSED" << std::endl;

        // [TEST 3] Worker crash failover via PulseRPC Registry + Retry
        std::cout << "[TEST 3] CompileWorker crash failover via PulseRPC..." << std::endl;
        killAndReap(worker1_pid);
        {
            Json::Value req;
            req["code"] =
                "#include <iostream>\n"
                "using namespace std;\n"
                "class Solution { public: int climbStairs(int n) { return n <= 2 ? n : climbStairs(n-1)+climbStairs(n-2); } };\n";
            req["input"] = "";
            std::string in_json, out_json;
            rpc::JsonUtil::serialize(req, in_json);
            ctrl.Judge("3", in_json, &out_json);

            Json::Value rsp;
            CHECK(rpc::JsonUtil::unserialize(out_json, rsp));
            CHECK(rsp["status"].asInt() == 0);
            CHECK(rsp["stdout"].asString().find("通过全部测试用例") != std::string::npos);
        }
        std::cout << "  PASSED" << std::endl;

        // [TEST 4] Seccomp-BPF sandbox, forbidden #include, wall-clock timeout & bounded stdout
        std::cout << "[TEST 4] Sandbox security (fork/socket SIGSYS, #include /etc/passwd, sleep TLE, 2MB stdout cap)..." << std::endl;
        {
            Json::Value req;
            req["code"] =
                "#include <iostream>\n"
                "#include <unistd.h>\n"
                "using namespace std;\n"
                "class Solution { public: int climbStairs(int n) { fork(); return n; } };\n";
            req["input"] = "";
            std::string in_json, out_json;
            rpc::JsonUtil::serialize(req, in_json);
            ctrl.Judge("3", in_json, &out_json);

            Json::Value rsp;
            CHECK(rpc::JsonUtil::unserialize(out_json, rsp));
            CHECK(rsp["status"].asInt() == SIGSYS);
            CHECK(rsp["reason"].asString().find("SIGSYS") != std::string::npos);
        }
        {
            Json::Value req;
            req["code"] =
                "#include <iostream>\n"
                "#include <sys/socket.h>\n"
                "using namespace std;\n"
                "class Solution { public: int climbStairs(int n) { socket(AF_INET, SOCK_STREAM, 0); return n; } };\n";
            req["input"] = "";
            std::string in_json, out_json;
            rpc::JsonUtil::serialize(req, in_json);
            ctrl.Judge("3", in_json, &out_json);

            Json::Value rsp;
            CHECK(rpc::JsonUtil::unserialize(out_json, rsp));
            CHECK(rsp["status"].asInt() == SIGSYS);
        }
        {
            // Forbidden absolute #include path (information disclosure defense)
            Json::Value req;
            req["code"] = "#include \"/etc/passwd\"\nclass Solution { public: int climbStairs(int n) { return n; } };\n";
            req["input"] = "";
            std::string in_json, out_json;
            rpc::JsonUtil::serialize(req, in_json);
            ctrl.Judge("3", in_json, &out_json);

            Json::Value rsp;
            CHECK(rpc::JsonUtil::unserialize(out_json, rsp));
            CHECK(rsp["status"].asInt() == -7);
        }
        {
            // sleep(20) consumes 0 CPU, must be killed by wall-clock timeout (~3s for cpu_limit=1)
            Json::Value req;
            req["code"] =
                "#include <iostream>\n"
                "#include <unistd.h>\n"
                "using namespace std;\n"
                "class Solution { public: int climbStairs(int n) { sleep(20); return n; } };\n";
            req["input"] = "";
            std::string in_json, out_json;
            rpc::JsonUtil::serialize(req, in_json);
            auto t0 = std::chrono::steady_clock::now();
            ctrl.Judge("3", in_json, &out_json);
            auto elapsed_ms = std::chrono::duration_cast<std::chrono::milliseconds>(
                                  std::chrono::steady_clock::now() - t0)
                                  .count();

            Json::Value rsp;
            CHECK(rpc::JsonUtil::unserialize(out_json, rsp));
            CHECK(rsp["status"].asInt() == SIGXCPU);
            CHECK(elapsed_ms < 8000);
        }
        {
            // Huge stdout (> 1MB) must be truncated to 64KB without tripping PulseRPC 1MB frame limit
            Json::Value req;
            req["code"] =
                "#include <iostream>\n"
                "#include <string>\n"
                "using namespace std;\n"
                "class Solution {\n"
                "public:\n"
                "    int climbStairs(int n) {\n"
                "        static bool printed = false;\n"
                "        if (!printed) { printed = true; cout << string(1500000, 'A') << '\\n'; }\n"
                "        if (n <= 2) return n;\n"
                "        int a = 1, b = 2;\n"
                "        for (int i = 3; i <= n; ++i) { int c = a + b; a = b; b = c; }\n"
                "        return b;\n"
                "    }\n"
                "};\n";
            req["input"] = "";
            std::string in_json, out_json;
            rpc::JsonUtil::serialize(req, in_json);
            ctrl.Judge("3", in_json, &out_json);

            Json::Value rsp;
            CHECK(rpc::JsonUtil::unserialize(out_json, rsp));
            CHECK(rsp["status"].asInt() == 0);
            CHECK(rsp["stdout"].asString().size() < 70000);
            CHECK(rsp["stdout"].asString().find("已截断") != std::string::npos);
        }
        std::cout << "  PASSED" << std::endl;

        // [TEST 5] Async judge queue & submission history API
        std::cout << "[TEST 5] Async judge queue (Pending -> Finished) & submission history..." << std::endl;
        {
            Json::Value req;
            req["code"] =
                "#include <iostream>\n"
                "using namespace std;\n"
                "class Solution {\n"
                "public:\n"
                "    int climbStairs(int n) {\n"
                "        if (n <= 2) return n;\n"
                "        int a = 1, b = 2;\n"
                "        for (int i = 3; i <= n; ++i) { int c = a + b; a = b; b = c; }\n"
                "        return b;\n"
                "    }\n"
                "};\n";
            req["input"] = "";
            std::string in_json;
            rpc::JsonUtil::serialize(req, in_json);

            std::vector<std::string> sids;
            for (int i = 0; i < 3; ++i)
            {
                std::string submit_out;
                CHECK(ctrl.SubmitAsync("3", in_json, &submit_out));
                Json::Value sub_rsp;
                CHECK(rpc::JsonUtil::unserialize(submit_out, sub_rsp));
                CHECK(!sub_rsp["submission_id"].asString().empty());
                sids.push_back(sub_rsp["submission_id"].asString());
            }

            // Poll all 3 async submissions until Finished
            for (const auto &sid : sids)
            {
                bool finished = false;
                for (int attempt = 0; attempt < 100; ++attempt)
                {
                    std::string query_out;
                    CHECK(ctrl.GetSubmission(sid, &query_out));
                    Json::Value q_rsp;
                    CHECK(rpc::JsonUtil::unserialize(query_out, q_rsp));
                    CHECK(q_rsp["found"].asBool());
                    if (q_rsp["state"].asString() == "Finished")
                    {
                        CHECK(q_rsp["status"].asInt() == 0);
                        CHECK(q_rsp["stdout"].asString().find("通过全部测试用例") != std::string::npos);
                        finished = true;
                        break;
                    }
                    std::this_thread::sleep_for(std::chrono::milliseconds(50));
                }
                CHECK(finished);
            }

            std::string list_out;
            ctrl.ListSubmissions(&list_out);
            Json::Value list_rsp;
            CHECK(rpc::JsonUtil::unserialize(list_out, list_rsp));
            CHECK(list_rsp["submissions"].isArray());
            CHECK(list_rsp["submissions"].size() >= 3);
        }
        std::cout << "  PASSED" << std::endl;

        // [TEST 6] PulseConfig hot-push maintenance mode switch
        std::cout << "[TEST 6] PulseConfig hot-push maintenance mode switch..." << std::endl;
        {
            config_center::ConfigClient admin("127.0.0.1", reg_port, "127.0.0.1", broker_port);
            CHECK(admin.set("oj.maintenance_mode", "true"));
            std::this_thread::sleep_for(std::chrono::milliseconds(150));
            CHECK(ctrl.IsMaintenanceMode());

            Json::Value req;
            req["code"] = "int main(){}";
            req["input"] = "";
            std::string in_json, out_json;
            rpc::JsonUtil::serialize(req, in_json);
            ctrl.Judge("3", in_json, &out_json);

            Json::Value rsp;
            CHECK(rpc::JsonUtil::unserialize(out_json, rsp));
            CHECK(rsp["status"].asInt() == -4); // Blocked by maintenance mode
            admin.shutdown();
        }
        std::cout << "  PASSED" << std::endl;
    }

    killAndReap(worker1_pid);
    killAndReap(worker2_pid);
    killAndReap(cfg_pid);
    killAndReap(broker_pid);
    killAndReap(reg_pid);
    std::remove(persist_file.c_str());

    std::cout << "=== ALL PULSE-OJ E2E TESTS PASSED ===" << std::endl;
    return 0;
}
