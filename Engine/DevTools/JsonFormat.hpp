/**
 * @file  JsonFormat.hpp
 * @author Damian Lee
 * @brief Writes JSON in the same layout as the hand-written files in data/, so saving keeps diffs small.
 */
#pragma once
#include <nlohmann/json.hpp>
#include <string>

namespace JsonFormat
{
    // The whole file as text, ending in a newline. Short objects and arrays stay on one line; every
    // object in an array gets its own line; the top level is always spread over lines. `use_crlf`
    // writes Windows line endings, for files that had them.
    [[nodiscard]] std::string Format(nlohmann::ordered_json const& document, bool use_crlf);
}
