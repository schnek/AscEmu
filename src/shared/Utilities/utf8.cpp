/*
Copyright (c) 2014-2026 AscEmu Team <http://www.ascemu.org>
This file is released under the MIT license. See README-MIT for more information.
*/

#include "utf8.hpp"
#include "utf8.h" // utf8cpp
#include "utf8proc.h"
#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <limits>
#include <string_view>

namespace AscEmu::Util::utf8 {

std::size_t length(const utf8_string& string)
{
    if (!is_valid(string))
        return 0;

    return ::utf8::distance(string.begin(), string.end());
}

bool is_valid(const utf8_string& string)
{
    return ::utf8::is_valid(string.begin(), string.end());
}

bool is_valid(const char* string, const std::size_t byte_length)
{
    if (string == nullptr)
        return false;

    if (byte_length == 0)
        return true;

    return ::utf8::is_valid(string, string + byte_length);
}

utf8_string name_format(const utf8_string& name)
{
    if (name.empty() || !is_valid(name) ||
        name.size() > static_cast<std::size_t>(std::numeric_limits<utf8proc_ssize_t>::max()))
        return name;

    // Canonically compose decomposed sequences without changing their case.
    utf8proc_uint8_t* normalized = nullptr;
    const auto normalizedLength = utf8proc_map(
        reinterpret_cast<const utf8proc_uint8_t*>(name.data()),
        static_cast<utf8proc_ssize_t>(name.size()),
        &normalized,
        UTF8PROC_STABLE | UTF8PROC_COMPOSE
    );

    if (normalizedLength < 0 || normalized == nullptr)
    {
        utf8proc_free(normalized);
        return name;
    }

    utf8_string normalizedName(reinterpret_cast<const char*>(normalized), static_cast<std::size_t>(normalizedLength));
    utf8proc_free(normalized);

    utf8_string formatted;
    formatted.reserve(normalizedName.size());

    const auto* current = reinterpret_cast<const utf8proc_uint8_t*>(normalizedName.data());
    const auto* const end = current + normalizedName.size();
    bool first = true;

    while (current < end)
    {
        utf8proc_int32_t codepoint = 0;
        const auto bytesRead = utf8proc_iterate(current, static_cast<utf8proc_ssize_t>(end - current), &codepoint);
        if (bytesRead <= 0)
            return name;

        const auto formattedCodepoint = first ? utf8proc_totitle(codepoint) : utf8proc_tolower(codepoint);
        utf8proc_uint8_t encoded[4]{};
        const auto bytesWritten = utf8proc_encode_char(formattedCodepoint, encoded);
        if (bytesWritten <= 0)
            return name;

        formatted.append(reinterpret_cast<const char*>(encoded), static_cast<std::size_t>(bytesWritten));
        current += bytesRead;
        first = false;
    }

    return formatted;
}

bool is_alpha(const utf8_string& string)
{
    if (string.empty() || !is_valid(string))
        return false;

    const auto* current = reinterpret_cast<const utf8proc_uint8_t*>(string.data());
    const auto* const end = current + string.size();
    bool previousWasLetter = false;

    while (current < end)
    {
        utf8proc_int32_t codepoint = 0;
        const auto bytesRead = utf8proc_iterate(current, static_cast<utf8proc_ssize_t>(end - current), &codepoint);
        if (bytesRead <= 0)
            return false;

        const auto category = utf8proc_category(codepoint);
        const bool isLetter = category >= UTF8PROC_CATEGORY_LU && category <= UTF8PROC_CATEGORY_LO;
        const bool isMark = category >= UTF8PROC_CATEGORY_MN && category <= UTF8PROC_CATEGORY_ME;

        // Combining marks are valid only when attached to a preceding letter.
        if (isLetter)
            previousWasLetter = true;
        else if (!isMark || !previousWasLetter)
            return false;

        current += bytesRead;
    }

    return true;
}

std::size_t max_consecutive(const utf8_string& string)
{
    if (string.empty() || !is_valid(string) ||
        string.size() > static_cast<std::size_t>(std::numeric_limits<utf8proc_ssize_t>::max()))
        return 0;

    // Normalize canonically so visually identical composed/decomposed clusters compare equally.
    utf8proc_uint8_t* normalized = nullptr;
    const auto normalizedLength = utf8proc_map(
        reinterpret_cast<const utf8proc_uint8_t*>(string.data()),
        static_cast<utf8proc_ssize_t>(string.size()),
        &normalized,
        UTF8PROC_STABLE | UTF8PROC_COMPOSE
    );

    if (normalizedLength < 0 || normalized == nullptr)
    {
        utf8proc_free(normalized);
        return 0;
    }

    utf8_string normalizedString(reinterpret_cast<const char*>(normalized), static_cast<std::size_t>(normalizedLength));
    utf8proc_free(normalized);

    const auto* current = reinterpret_cast<const utf8proc_uint8_t*>(normalizedString.data());
    const auto* const end = current + normalizedString.size();
    const auto* clusterStart = current;
    utf8proc_int32_t previousCodepoint = -1;
    utf8proc_int32_t graphemeState = 0;
    std::string_view previousCluster;
    std::size_t currentCount = 0;
    std::size_t maximumCount = 0;

    while (current < end)
    {
        utf8proc_int32_t codepoint = 0;
        const auto bytesRead = utf8proc_iterate(current, static_cast<utf8proc_ssize_t>(end - current), &codepoint);
        if (bytesRead <= 0)
            return 0;

        if (previousCodepoint >= 0 &&
            utf8proc_grapheme_break_stateful(previousCodepoint, codepoint, &graphemeState))
        {
            const std::string_view cluster(
                reinterpret_cast<const char*>(clusterStart),
                static_cast<std::size_t>(current - clusterStart));

            if (cluster == previousCluster)
                ++currentCount;
            else
            {
                maximumCount = std::max(maximumCount, currentCount);
                previousCluster = cluster;
                currentCount = 1;
            }
            clusterStart = current;
            // utf8proc allows resetting state after a grapheme boundary.
            graphemeState = 0;
        }

        previousCodepoint = codepoint;
        current += bytesRead;
    }

    const std::string_view cluster(
        reinterpret_cast<const char*>(clusterStart),
        static_cast<std::size_t>(end - clusterStart));

    if (cluster == previousCluster)
        ++currentCount;
    else
    {
        maximumCount = std::max(maximumCount, currentCount);
        currentCount = 1;
    }

    return std::max(maximumCount, currentCount);
}

bool normalize(const utf8_string& string, utf8_string& result)
{
    // Do not modify result until the input has been fully processed. This also
    // supports callers that pass the same string as both input and output.
    if (string.empty())
    {
        result.clear();
        return true;
    }

    if (!is_valid(string) || string.size() > static_cast<std::size_t>(std::numeric_limits<utf8proc_ssize_t>::max()))
    {
        result.clear();
        return false;
    }

    utf8proc_uint8_t* normalized = nullptr;
    const auto normalizedLength = utf8proc_map(
        reinterpret_cast<const utf8proc_uint8_t*>(string.data()),
        static_cast<utf8proc_ssize_t>(string.size()),
        &normalized,
        UTF8PROC_STABLE | UTF8PROC_COMPOSE | UTF8PROC_CASEFOLD
    );

    if (normalizedLength < 0 || normalized == nullptr)
    {
        utf8proc_free(normalized);
        result.clear();
        return false;
    }

    result.assign(reinterpret_cast<const char*>(normalized), static_cast<std::size_t>(normalizedLength));
    utf8proc_free(normalized);
    return true;
}

} // utf8, Util, AscEmu
