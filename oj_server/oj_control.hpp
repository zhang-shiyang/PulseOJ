#pragma once

#include <algorithm>
#include <atomic>
#include <cstdlib>
#include <iostream>
#include <memory>
#include <mutex>
#include <string>
#include <vector>

#include <json/json.h>

#include "../comm/Log.hpp"
#include "../comm/Util.hpp"
#include "oj_model.hpp"
#include "oj_view.hpp"
#include "rpc/client/clients.hpp"
#include "rpc/common/utils.hpp"

namespace ns_control
{
    using namespace LogModule;
    using namespace UtilModule;
    using namespace ns_model;
    using namespace ns_view;

    // 分布式判题控制器：Model + View + PulseRPC 服务发现/负载均衡/重试 + PulseConfig 热配置
    class Control
    {
    public:
        Control(const std::string &registry_ip = "127.0.0.1", int registry_port = 8080,
                const std::string &broker_ip = "127.0.0.1", int broker_port = 7070,
                int judge_timeout_ms = 10000, int max_retries = 2)
            : _judge_client(true, registry_ip, registry_port, rpc::client::LoadBalanceStrategy::ROUND_ROBIN),
              _maintenance_mode(false),
              _judge_timeout_ms(judge_timeout_ms)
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

            std::string code = in_value["code"].asString();
            Json::Value compile_value;
            compile_value["input"] = in_value["input"].asString();
            compile_value["code"] = code + "\n" + q.tail;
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
        Model _model;
        View _view;
        rpc::client::RpcClient _judge_client;
        rpc::client::TopicClient::ptr _topic_client;
        std::atomic<bool> _maintenance_mode;
        std::atomic<int> _judge_timeout_ms;
    };
} // namespace ns_control
