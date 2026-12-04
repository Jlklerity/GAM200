#include "TileMapParser.hpp"
#include "Logging/Logger.hpp"
#include "Core/Platform/FileSystem/FileSystem.hpp"
#include <charconv>

namespace
{
    // Removes spaces, tabs and the '\r' that Windows line endings leave behind.
    std::string_view Trim(std::string_view text) noexcept
    {
        std::size_t const first = text.find_first_not_of(" \t\r");
        if (first == std::string_view::npos)
        {
            return {};
        }

        std::size_t const last = text.find_last_not_of(" \t\r");
        return text.substr(first, last - first + 1);
    }

    // Reads one cell as a whole number. False if the cell is empty or not entirely a number.
    bool ParseCell(std::string_view cell, int& value) noexcept
    {
        char const* const            end    = cell.data() + cell.size();
        std::from_chars_result const result = std::from_chars(cell.data(), end, value);
        return result.ec == std::errc{} && result.ptr == end;
    }
}

std::optional<TileMapData> TileMapParser::LoadCSV(std::string const& csv_path)
{
    std::string const path = FileSystem::TileMapPath(csv_path);
    std::string const text = FileSystem::ReadTextFile(path); // logs if the file can't be read
    if (text.empty())
    {
        return std::nullopt;
    }

    return ParseCSV(text, path);
}

std::optional<TileMapData> TileMapParser::ParseCSV(std::string_view text, std::string_view source_name)
{
    TileMapData data;
    int         line_number = 0;

    while (!text.empty())
    {
        // Take the next line off the front of the text.
        std::size_t const      line_end = text.find('\n');
        std::string_view const line    = Trim(text.substr(0, line_end));
        text = line_end == std::string_view::npos ? std::string_view{} : text.substr(line_end + 1);
        ++line_number;

        if (line.empty())
        {
            continue; // blank line
        }

        // Split the line into cells.
        std::string_view rest    = line;
        int              columns = 0;
        bool             more    = true;
        while (more)
        {
            std::size_t const comma     = rest.find(',');
            more                        = comma != std::string_view::npos;
            std::string_view const cell = Trim(rest.substr(0, comma));
            rest                        = more ? rest.substr(comma + 1) : std::string_view{};

            if (cell.empty() && !more && columns > 0)
            {
                break; // comma at the end of the row
            }

            int value = 0;
            if (!ParseCell(cell, value))
            {
                LOG_ERROR(LogCategory::Serialization, "TileMapParser: " + std::string(source_name) + " line " + std::to_string(line_number) +
                          ", column " + std::to_string(columns + 1) + ": '" + std::string(cell) +
                          "' is not a whole number");
                return std::nullopt;
            }
            data.cells.push_back(value);
            ++columns;
        }

        // Every row must be as long as the first one.
        if (data.width == 0)
        {
            data.width = columns;
        }
        else if (columns != data.width)
        {
            LOG_ERROR(LogCategory::Serialization, "TileMapParser: " + std::string(source_name) + " line " + std::to_string(line_number) + " has " +
                      std::to_string(columns) + " tiles, but the first row has " + std::to_string(data.width));
            return std::nullopt;
        }
        ++data.height;
    }

    if (data.height == 0)
    {
        LOG_ERROR(LogCategory::Serialization, "TileMapParser: " + std::string(source_name) + " has no tiles");
        return std::nullopt;
    }
    return data;
}

 