/*
Copyright (c) 2014-2026 AscEmu Team <http://www.ascemu.org>
This file is released under the MIT license. See README-MIT for more information.
*/

#pragma once

#include "utf8String.hpp"
#include <cstddef>
#include <string>

namespace AscEmu::Util::utf8 {

std::size_t length(const utf8_string& utf8_string);
bool is_valid(const utf8_string& utf8_string);
bool is_valid(const char* utf8_string, std::size_t byte_length);

// Unicode-aware text helpers. normalize() writes an NFC, case-folded comparison key.
utf8_string name_format(const utf8_string& name);
bool is_alpha(const utf8_string& utf8_string);
std::size_t max_consecutive(const utf8_string& utf8_string);
// Returns true on success (including empty input); clears result and returns false on invalid input or failure.
bool normalize(const utf8_string& utf8_string, utf8_string& result);

} // utf8, Util, AscEmu
