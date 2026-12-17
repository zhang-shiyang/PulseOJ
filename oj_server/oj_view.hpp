#pragma once

#include <iostream>
#include <string>
#include <vector>

#include "../comm/Util.hpp"
#include "oj_model.hpp"

namespace ns_view
{
    using namespace ns_model;
    using namespace UtilModule;

    // HTML 模板目录
    const std::string template_path = "./template_html/";

    // 轻量零依赖 HTML 模板渲染器（替代外部 ctemplate 依赖）
    class View
    {
    public:
        View() = default;
        ~View() = default;

        void AllExpandHtml(const std::vector<Question> &questions, std::string *html)
        {
            std::string tpl;
            if (!FileUtil::ReadFile(template_path + "all_questions.html", &tpl, true))
            {
                *html = "<h1>Failed to load all_questions.html</h1>";
                return;
            }

            const std::string open_tag = "{{#questions_list}}";
            const std::string close_tag = "{{/questions_list}}";
            size_t start = tpl.find(open_tag);
            size_t end = tpl.find(close_tag);
            if (start == std::string::npos || end == std::string::npos || end < start)
            {
                *html = tpl;
                return;
            }

            std::string row_tpl = tpl.substr(start + open_tag.size(), end - (start + open_tag.size()));
            std::string rows;
            for (const auto &q : questions)
            {
                std::string row = row_tpl;
                replaceAll(row, "{{number}}", q.number);
                replaceAll(row, "{{title}}", q.title);
                replaceAll(row, "{{star}}", q.star);
                rows += row;
            }

            *html = tpl.substr(0, start) + rows + tpl.substr(end + close_tag.size());
        }

        void OneExpandHtml(const ns_model::Question &q, std::string *html)
        {
            std::string tpl;
            if (!FileUtil::ReadFile(template_path + "one_question.html", &tpl, true))
            {
                *html = "<h1>Failed to load one_question.html</h1>";
                return;
            }
            replaceAll(tpl, "{{number}}", q.number);
            replaceAll(tpl, "{{title}}", q.title);
            replaceAll(tpl, "{{star}}", q.star);
            replaceAll(tpl, "{{desc}}", q.desc);
            replaceAll(tpl, "{{pre_code}}", q.header);
            *html = tpl;
        }

    private:
        static void replaceAll(std::string &str, const std::string &from, const std::string &to)
        {
            if (from.empty()) return;
            size_t pos = 0;
            while ((pos = str.find(from, pos)) != std::string::npos)
            {
                str.replace(pos, from.size(), to);
                pos += to.size();
            }
        }
    };
} // namespace ns_view
