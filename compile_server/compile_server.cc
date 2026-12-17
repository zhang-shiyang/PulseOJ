#include <cstdlib>
#include <iostream>
#include <string>

#include "compile_run.hpp"
#include "rpc/server/servers.hpp"

using namespace ns_compile_and_run;

// Distributed Judge Worker powered by PulseRPC (PulseNet backend)
int main(int argc, char *argv[])
{
    int port = (argc > 1) ? std::atoi(argv[1]) : 9201;
    std::string reg_ip = (argc > 2) ? argv[2] : "127.0.0.1";
    int reg_port = (argc > 3) ? std::atoi(argv[3]) : 8080;
    int io_threads = (argc > 4) ? std::atoi(argv[4]) : 2;
    int worker_threads = (argc > 5) ? std::atoi(argv[5]) : 4;

    ILOG("Starting PulseOJ CompileWorker on 127.0.0.1:%d (registry=%s:%d, io=%d, workers=%d)",
         port, reg_ip.c_str(), reg_port, io_threads, worker_threads);

    rpc::server::RpcServer server(rpc::Address("127.0.0.1", port), true,
                                  rpc::Address(reg_ip, reg_port),
                                  io_threads, worker_threads);

    server.registerTypedMethod("CompileAndRun", [](const std::string &in_json) -> std::string {
        std::string out_json;
        if (!in_json.empty())
        {
            CompileAndRun::Start(in_json, &out_json);
        }
        return out_json;
    });

    server.start();
    return 0;
}
