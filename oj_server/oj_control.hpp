#pragma once

#include <algorithm>
#include <atomic>
#include <chrono>
#include <cstdlib>
#include <deque>
#include <iostream>
#include <memory>
#include <mutex>
#include <string>
#include <unordered_map>
#include <vector>

#include <json/json.h>

#include "../comm/Log.hpp"
#include "../comm/Util.hpp"
#include "oj_model.hpp"
#include "oj_view.hpp"
#include "rpc/client/clients.hpp"
#include "rpc/common/thread_pool.hpp"
#include "rpc/common/utils.hpp"

namespace ns_control
{
    using namespace LogModule;
    using namespace UtilModule;
    using namespace ns_model;
    using namespace ns_view;

    struct SubmissionRecord
    {
        std::string submission_id;
        std::string problem_id;
        std::string language = "cpp";
        std::string state; // "Pending" | "Judging" | "Finished"
        int verdict_code = 0;
        std::string reason;
        std::string stdout_str;
        std::string stderr_str;
        int64_t elapsed_ms = 0;
        int64_t created_at_ms = 0;
    };

    // 分布式判题控制器：Model + View + PulseRPC 服务发现/负载均衡/重试 + 异步判题队列 + PulseConfig 热配置
    class Control
    {
    public:
        Control(const std::string &registry_ip = "127.0.0.1", int registry_port = 8080,
                const std::string &broker_ip = "127.0.0.1", int broker_port = 7070,
                int judge_timeout_ms = 10000, int max_retries = 2, size_t async_workers = 4)
            : _judge_client(true, registry_ip, registry_port, rpc::client::LoadBalanceStrategy::ROUND_ROBIN),
              _maintenance_mode(false),
              _judge_timeout_ms(judge_timeout_ms),
              _async_judge_pool(async_workers, 1024)
        {
            _judge_client.setTimeout(judge_timeout_ms);
            _judge_client.setMaxRetries(max_retries);

            if (broker_port > 0)
            {
                initConfigHotReload(broker_ip, broker_port);
            }
        }

        ~Control()
        {
            _async_judge_pool.stop();
            if (_topic_client)
            {
                _topic_client->shutdown();
            }
        }

        bool IsMaintenanceMode() const { return _maintenance_mode.load(); }
        int JudgeTimeoutMs() const { return _judge_timeout_ms.load(); }

        // 获取题目列表页面
        bool AllQuestions(std::string *html)
        {
            std::vector<struct Question> all;
            if (_model.GetAllQuestions(&all))
            {
                std::sort(all.begin(), all.end(), [](const struct Question &q1, const struct Question &q2) {
                    return std::atoi(q1.number.c_str()) < std::atoi(q2.number.c_str());
                });
                _view.AllExpandHtml(all, html);
                return true;
            }
            *html = "获取题目列表失败";
            return false;
        }

        // 获取单题页面
        bool Question(const std::string &number, std::string *html)
        {
            struct Question q;
            if (_model.GetOneQuestion(number, &q))
            {
                _view.OneExpandHtml(q, html);
                return true;
            }
            *html = "题目 " + number + " 不存在";
            return false;
        }

        // 代码判题：经 PulseRPC 自动发现健康判题机 + 负载均衡 + 故障重试
        void Judge(const std::string &number, const std::string &in_json, std::string *out_json)
        {
            if (_maintenance_mode.load())
            {
                Json::Value err;
                err["status"] = -4;
                err["reason"] = "系统维护中，暂不接受提交（由 PulseConfig 热开关控制）";
                rpc::JsonUtil::serialize(err, *out_json);
                return;
            }

            struct Question q;
            if (!_model.GetOneQuestion(number, &q))
            {
                Json::Value err;
                err["status"] = -5;
                err["reason"] = "题目不存在: " + number;
                rpc::JsonUtil::serialize(err, *out_json);
                return;
            }

            Json::Value in_value;
            if (!rpc::JsonUtil::unserialize(in_json, in_value) || !in_value.isObject())
            {
                Json::Value err;
                err["status"] = -1;
                err["reason"] = "提交报文 JSON 格式非法";
                rpc::JsonUtil::serialize(err, *out_json);
                return;
            }

            if (!in_value["code"].isString())
            {
                Json::Value err;
                err["status"] = -1;
                err["reason"] = "提交报文缺少字符串字段 'code'";
                rpc::JsonUtil::serialize(err, *out_json);
                return;
            }
            std::string code = in_value["code"].asString();
            std::string input = in_value["input"].isString() ? in_value["input"].asString() : "";
            std::string lang = in_value["language"].isString() ? in_value["language"].asString() : "cpp";
            if (lang != "cpp" && lang != "python" && lang != "c")
            {
                Json::Value err;
                err["status"] = -1;
                err["reason"] = "不支持的编程语言: " + lang;
                rpc::JsonUtil::serialize(err, *out_json);
                return;
            }
            if (code.size() > 65536 || input.size() > 65536)
            {
                Json::Value err;
                err["status"] = -8;
                err["reason"] = "提交代码或输入体积超出限制（最大 64KB）";
                rpc::JsonUtil::serialize(err, *out_json);
                return;
            }
            const std::string &tail = (lang == "python") ? q.tail_py : (lang == "c" ? q.tail_c : q.tail);
            if (tail.empty())
            {
                Json::Value err;
                err["status"] = -1;
                err["reason"] = "该题目暂未配置 " + lang + " 测试用例";
                rpc::JsonUtil::serialize(err, *out_json);
                return;
            }
            Json::Value compile_value;
            compile_value["input"] = input;
            compile_value["language"] = lang;
            compile_value["code"] = code + "\n" + tail;
            compile_value["cpu_limit"] = q.cpu_limit;
            compile_value["mem_limit"] = q.mem_limit;

            std::string req_json;
            rpc::JsonUtil::serialize(compile_value, req_json);

            std::string rpc_result;
            if (_judge_client.callTyped("CompileAndRun", rpc_result, req_json))
            {
                *out_json = rpc_result;
                OJ_LOG(LogLevel::INFO) << "PulseRPC 判题成功, 题号: " << number;
            }
            else
            {
                OJ_LOG(LogLevel::ERROR) << "PulseRPC 判题失败（无可用判题节点或超时）, 题号: " << number;
                Json::Value err;
                err["status"] = -6;
                err["reason"] = "判题集群繁忙或暂时不可用，请稍后重试";
                rpc::JsonUtil::serialize(err, *out_json);
            }
        }

        // 异步提交判题：立即返回 submission_id（Pending），后台线程池经 PulseRPC 调度执行
        bool SubmitAsync(const std::string &number, const std::string &in_json, std::string *out_json)
        {
            std::string sid = rpc::UuidGenerator::next();
            int64_t now_ms = std::chrono::duration_cast<std::chrono::milliseconds>(
                                 std::chrono::system_clock::now().time_since_epoch())
                                 .count();

            std::string req_lang = "cpp";
            {
                Json::Value parsed_req;
                if (rpc::JsonUtil::unserialize(in_json, parsed_req) && parsed_req.isObject() &&
                    parsed_req["language"].isString())
                {
                    req_lang = parsed_req["language"].asString();
                }
            }

            {
                std::unique_lock<std::mutex> lock(_submissions_mutex);
                SubmissionRecord rec;
                rec.submission_id = sid;
                rec.problem_id = number;
                rec.language = req_lang;
                rec.state = "Pending";
                rec.created_at_ms = now_ms;
                _submissions[sid] = rec;
                _submission_order.push_front(sid);
                while (_submission_order.size() > kMaxSubmissionHistory)
                {
                    _submissions.erase(_submission_order.back());
                    _submission_order.pop_back();
                }
            }

            bool enqueued = _async_judge_pool.enqueue([this, sid, number, in_json]() {
                {
                    std::unique_lock<std::mutex> lock(_submissions_mutex);
                    auto it = _submissions.find(sid);
                    if (it != _submissions.end())
                    {
                        it->second.state = "Judging";
                    }
                }

                auto t0 = std::chrono::steady_clock::now();
                std::string result_json;
                Judge(number, in_json, &result_json);
                int64_t elapsed = std::chrono::duration_cast<std::chrono::milliseconds>(
                                      std::chrono::steady_clock::now() - t0)
                                      .count();

                Json::Value parsed;
                rpc::JsonUtil::unserialize(result_json, parsed);

                std::unique_lock<std::mutex> lock(_submissions_mutex);
                auto it = _submissions.find(sid);
                if (it != _submissions.end())
                {
                    it->second.state = "Finished";
                    it->second.elapsed_ms = elapsed;
                    if (parsed.isObject())
                    {
                        it->second.verdict_code = parsed["status"].asInt();
                        it->second.reason = parsed["reason"].asString();
                        if (parsed.isMember("stdout"))
                        {
                            it->second.stdout_str = parsed["stdout"].asString();
                        }
                        if (parsed.isMember("stderr"))
                        {
                            it->second.stderr_str = parsed["stderr"].asString();
                        }
                    }
                    else
                    {
                        it->second.verdict_code = -2;
                        it->second.reason = "判题结果解析失败";
                    }
                }
            });

            Json::Value rsp(Json::objectValue);
            rsp["submission_id"] = sid;
            if (!enqueued)
            {
                std::unique_lock<std::mutex> lock(_submissions_mutex);
                auto it = _submissions.find(sid);
                if (it != _submissions.end())
                {
                    it->second.state = "Finished";
                    it->second.verdict_code = -6;
                    it->second.reason = "异步判题队列已满，请稍后重试";
                }
                rsp["state"] = "Finished";
                rsp["status"] = -6;
                rsp["reason"] = "异步判题队列已满，请稍后重试";
                rpc::JsonUtil::serialize(rsp, *out_json);
                return false;
            }

            rsp["state"] = "Pending";
            rpc::JsonUtil::serialize(rsp, *out_json);
            return true;
        }

        // 查询单条异步提交的状态与判题结果
        bool GetSubmission(const std::string &sid, std::string *out_json)
        {
            std::unique_lock<std::mutex> lock(_submissions_mutex);
            auto it = _submissions.find(sid);
            Json::Value rsp(Json::objectValue);
            if (it == _submissions.end())
            {
                rsp["found"] = false;
                rsp["reason"] = "submission not found";
                rpc::JsonUtil::serialize(rsp, *out_json);
                return false;
            }
            const auto &r = it->second;
            rsp["found"] = true;
            rsp["submission_id"] = r.submission_id;
            rsp["problem_id"] = r.problem_id;
            rsp["language"] = r.language;
            rsp["state"] = r.state;
            rsp["status"] = r.verdict_code;
            rsp["reason"] = r.reason;
            rsp["stdout"] = r.stdout_str;
            rsp["stderr"] = r.stderr_str;
            rsp["elapsed_ms"] = static_cast<Json::Int64>(r.elapsed_ms);
            rsp["created_at_ms"] = static_cast<Json::Int64>(r.created_at_ms);
            rpc::JsonUtil::serialize(rsp, *out_json);
            return true;
        }

        // 获取最近的判题提交历史（按时间倒序）
        void ListSubmissions(std::string *out_json, size_t limit = 30)
        {
            std::unique_lock<std::mutex> lock(_submissions_mutex);
            Json::Value root(Json::objectValue);
            Json::Value items(Json::arrayValue);
            size_t count = 0;
            for (const auto &sid : _submission_order)
            {
                if (count >= limit)
                {
                    break;
                }
                auto it = _submissions.find(sid);
                if (it == _submissions.end())
                {
                    continue;
                }
                const auto &r = it->second;
                Json::Value j(Json::objectValue);
                j["submission_id"] = r.submission_id;
                j["problem_id"] = r.problem_id;
                j["language"] = r.language;
                j["state"] = r.state;
                j["status"] = r.verdict_code;
                j["reason"] = r.reason;
                j["elapsed_ms"] = static_cast<Json::Int64>(r.elapsed_ms);
                j["created_at_ms"] = static_cast<Json::Int64>(r.created_at_ms);
                items.append(j);
                ++count;
            }
            root["submissions"] = items;
            rpc::JsonUtil::serialize(root, *out_json);
        }

    private:
        void initConfigHotReload(const std::string &broker_ip, int broker_port)
        {
            // 拉取一次初始配置（若 PulseConfig 节点在线）
            Json::Value rsp;
            if (_judge_client.callTyped("ConfigGet", rsp, std::string("oj.maintenance_mode")) && rsp["found"].asBool())
            {
                applyConfig("oj.maintenance_mode", rsp["value"].asString());
            }
            if (_judge_client.callTyped("ConfigGet", rsp, std::string("oj.judge_timeout_ms")) && rsp["found"].asBool())
            {
                applyConfig("oj.judge_timeout_ms", rsp["value"].asString());
            }

            // 订阅 PulseConfig 热推送主题（cfg:*）
            _topic_client = std::make_shared<rpc::client::TopicClient>(broker_ip, broker_port);
            _topic_client->create("cfg:*");
            _topic_client->subscribe("cfg:*", [this](const std::string &, const std::string &payload) {
                Json::Value ev;
                if (!rpc::JsonUtil::unserialize(payload, ev) || !ev.isObject())
                {
                    return;
                }
                if (ev["op"].asString() == "SET")
                {
                    applyConfig(ev["key"].asString(), ev["value"].asString());
                }
            });
        }

        void applyConfig(const std::string &key, const std::string &val)
        {
            if (key == "oj.maintenance_mode")
            {
                bool on = (val == "true" || val == "1" || val == "on");
                _maintenance_mode.store(on);
                OJ_LOG(LogLevel::INFO) << "[PulseConfig 热更新] oj.maintenance_mode = " << (on ? "true" : "false");
            }
            else if (key == "oj.judge_timeout_ms")
            {
                int ms = std::atoi(val.c_str());
                if (ms >= 500)
                {
                    _judge_timeout_ms.store(ms);
                    _judge_client.setTimeout(ms);
                    OJ_LOG(LogLevel::INFO) << "[PulseConfig 热更新] oj.judge_timeout_ms = " << ms;
                }
            }
        }

    private:
        static constexpr size_t kMaxSubmissionHistory = 200;
        Model _model;
        View _view;
        rpc::client::RpcClient _judge_client;
        rpc::client::TopicClient::ptr _topic_client;
        std::atomic<bool> _maintenance_mode;
        std::atomic<int> _judge_timeout_ms;
        std::mutex _submissions_mutex;
        std::unordered_map<std::string, SubmissionRecord> _submissions;
        std::deque<std::string> _submission_order;
        // 声明在最后，确保析构时先排空停止异步判题线程，再释放 _submissions 与 _judge_client
        rpc::ThreadPool _async_judge_pool;
    };
} // namespace ns_control
