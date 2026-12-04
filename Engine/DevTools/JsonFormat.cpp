/**
 * @file  JsonFormat.cpp
 * @author Damian Lee
 * @brief Writes JSON in the same layout as the hand-written files in data/, so saving keeps diffs small.
 */
#include "DevTools/JsonFormat.hpp"

namespace
{
    using Json = nlohmann::ordered_json;

    // Objects and arrays whose one-line form fits in this many columns (indent included) stay on one line.
    constexpr std::size_t G_MAX_LINE_WIDTH = 170; // the scene files' longest hand-written lines are ~165
    constexpr int         G_INDENT = 4;

    // One-line form in the hand-written style: { "key": value, ... } and [a, b].
    std::string FormatCompact(Json const& node)
    {
        if (node.is_object())
        {
            if (node.empty())
            {
                return "{}";
            }
            std::string text = "{ ";
            bool first = true;
            for (auto it = node.begin(); it != node.end(); ++it)
            {
                if (!first)
                {
                    text += ", ";
                }
                first = false;
                text += Json(it.key()).dump() + ": " + FormatCompact(it.value());
            }
            return text + " }";
        }
        if (node.is_array())
        {
            std::string text = "[";
            for (std::size_t i = 0; i < node.size(); ++i)
            {
                if (i > 0)
                {
                    text += ", ";
                }
                text += FormatCompact(node[i]);
            }
            return text + "]";
        }
        return node.dump();
    }

    // Hand-written files put every object of an array on its own line (scene entries, tile types), so a
    // container holding such an array anywhere inside it is never squeezed onto one line.
    bool MustExpand(Json const& node)
    {
        if (!node.is_object() && !node.is_array())
        {
            return false;
        }
        for (auto it = node.begin(); it != node.end(); ++it)
        {
            if (node.is_array() && it->is_object())
            {
                return true;
            }
            if (MustExpand(*it))
            {
                return true;
            }
        }
        return false;
    }

    void FormatPretty(Json const& node, int indent, std::string& out)
    {
        bool const is_container = node.is_object() || node.is_array();
        if (!is_container || node.empty())
        {
            out += FormatCompact(node);
            return;
        }
        if (indent > 0 && !MustExpand(node))
        {
            std::string const compact = FormatCompact(node);
            if (static_cast<std::size_t>(indent) + compact.size() <= G_MAX_LINE_WIDTH)
            {
                out += compact;
                return;
            }
        }

        std::string const inner_pad(static_cast<std::size_t>(indent + G_INDENT), ' ');
        std::string const outer_pad(static_cast<std::size_t>(indent), ' ');
        out += node.is_object() ? "{\n" : "[\n";
        bool first = true;
        for (auto it = node.begin(); it != node.end(); ++it)
        {
            if (!first)
            {
                out += ",\n";
            }
            first = false;
            out += inner_pad;
            if (node.is_object())
            {
                out += Json(it.key()).dump() + ": ";
            }
            FormatPretty(it.value(), indent + G_INDENT, out);
        }
        out += "\n" + outer_pad + (node.is_object() ? "}" : "]");
    }
}

std::string JsonFormat::Format(nlohmann::ordered_json const& document, bool use_crlf)
{
    std::string text;
    FormatPretty(document, 0, text);
    text += '\n';
    if (!use_crlf)
    {
        return text;
    }

    std::string crlf_text;
    crlf_text.reserve(text.size() + text.size() / 16);
    for (char const c : text)
    {
        if (c == '\n')
        {
            crlf_text += '\r';
        }
        crlf_text += c;
    }
    return crlf_text;
}
