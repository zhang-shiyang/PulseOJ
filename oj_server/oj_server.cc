#include <cstdlib>
#include <iostream>
#include <string>

#include "../comm/httplib.h"
#include "oj_control.hpp"

using namespace httplib;
using namespace ns_control;

int main(int argc, char *argv[])
{
    int http_port = (argc > 1) ? std::atoi(argv[1]) : 8081;
    std::string reg_ip = (argc > 2) ? argv[2] : "127.0.0.1";
    int reg_port = (argc > 3) ? std::atoi(argv[3]) : 8080;
    std::string broker_ip = (argc > 4) ? argv[4] : "127.0.0.1";
    int broker_port = (argc > 5) ? std::atoi(argv[5]) : 7070;

    Server svr;
    svr.set_payload_max_length(256 * 1024); // 限制单次 HTTP 请求体最大 256KB
    Control ctrl(reg_ip, reg_port, broker_ip, broker_port);

    svr.Get("/health", [&ctrl](const Request &, Response &resp) {
        std::string body = std::string("{\"status\":\"ok\",\"maintenance\":") +
                           (ctrl.IsMaintenanceMode() ? "true" : "false") +
                           ",\"judge_timeout_ms\":" + std::to_string(ctrl.JudgeTimeoutMs()) + "}";
        resp.set_content(body, "application/json;charset=utf-8");
    });

    svr.Get("/all_questions", [&ctrl](const Request &, Response &resp) {
        std::string html;
        ctrl.AllQuestions(&html);
        resp.set_content(html, "text/html; charset=utf-8");
    });

    svr.Get(R"(/question/(\d+))", [&ctrl](const Request &req, Response &resp) {
        std::string number = req.matches[1];
        std::string html;
        ctrl.Question(number, &html);
        resp.set_content(html, "text/html; charset=utf-8");
    });

    svr.Post(R"(/judge/(\d+))", [&ctrl](const Request &req, Response &resp) {
        std::string number = req.matches[1];
        std::string result_json;
        ctrl.Judge(number, req.body, &result_json);
        resp.set_content(result_json, "application/json;charset=utf-8");
    });

    svr.Post(R"(/judge_async/(\d+))", [&ctrl](const Request &req, Response &resp) {
        std::string number = req.matches[1];
        std::string result_json;
        ctrl.SubmitAsync(number, req.body, &result_json);
        resp.set_content(result_json, "application/json;charset=utf-8");
    });

    svr.Get(R"(/submission/([A-Za-z0-9\-]+))", [&ctrl](const Request &req, Response &resp) {
        std::string sid = req.matches[1];
        std::string result_json;
        bool ok = ctrl.GetSubmission(sid, &result_json);
        resp.status = ok ? 200 : 404;
        resp.set_content(result_json, "application/json;charset=utf-8");
    });

    svr.Get("/submissions", [&ctrl](const Request &, Response &resp) {
        std::string result_json;
        ctrl.ListSubmissions(&result_json);
        resp.set_content(result_json, "application/json;charset=utf-8");
    });

    svr.set_base_dir("./wwwroot");
    std::cout << "PulseOJ Web Server listening on http://0.0.0.0:" << http_port
              << " (registry=" << reg_ip << ":" << reg_port
              << ", broker=" << broker_ip << ":" << broker_port << ")" << std::endl;
    svr.listen("0.0.0.0", http_port);
    return 0;
}
