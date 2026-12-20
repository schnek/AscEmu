/*
Copyright (c) 2014-2026 AscEmu Team <http://www.ascemu.org>
This file is released under the MIT license. See README-MIT for more information.
*/

#include "utf8.hpp"

#include <iostream>
#include <string>

namespace
{
    int failures = 0;

    void expect(bool condition, const char* description)
    {
        if (condition)
            return;

        std::cerr << "FAIL: " << description << '\n';
        ++failures;
    }
}

int main()
{
    using AscEmu::Util::utf8::is_alpha;
    using AscEmu::Util::utf8::is_valid;
    using AscEmu::Util::utf8::length;
    using AscEmu::Util::utf8::max_consecutive;
    using AscEmu::Util::utf8::name_format;
    using AscEmu::Util::utf8::normalize;

    const std::string cyrillic = "\xD0\x9C" "\xD0\xB8" "\xD1\x88" "\xD0\xB0";
    const std::string cyrillicMixedCase = "\xD0\xBC" "\xD0\x98" "\xD0\xA8" "\xD0\x90";
    const std::string cyrillicExpected = "\xD0\x9C" "\xD0\xB8" "\xD1\x88" "\xD0\xB0";
    const std::string titlecaseDigraph = "\xC7\xB3" "ABC";
    const std::string titlecaseDigraphExpected = "\xC7\xB2" "abc";
    const std::string composed = "\xC3\xA9";
    const std::string decomposed = "e\xCC\x81";
    const std::string multipleCombiningMarks = "a\xCC\x81" "\xCC\xA7";
    const std::string bengaliLetterWithVowelSign = "\xE0\xA6\x95" "\xE0\xA6\xBE";
    const std::string letterWithEnclosingMark = "a" "\xE2\x83\x9D";
    const std::string repeatedSkinToneEmoji = "\xF0\x9F\x91\x8D" "\xF0\x9F\x8F\xBD" "\xF0\x9F\x91\x8D" "\xF0\x9F\x8F\xBD";
    const std::string repeatedFlags = "\xF0\x9F\x87\xBA" "\xF0\x9F\x87\xB8" "\xF0\x9F\x87\xBA" "\xF0\x9F\x87\xB8";
    const std::string repeatedFamilies = "\xF0\x9F\x91\xA8" "\xE2\x80\x8D" "\xF0\x9F\x91\xA9" "\xE2\x80\x8D" "\xF0\x9F\x91\xA7" "\xE2\x80\x8D" "\xF0\x9F\x91\xA6"
        "\xF0\x9F\x91\xA8" "\xE2\x80\x8D" "\xF0\x9F\x91\xA9" "\xE2\x80\x8D" "\xF0\x9F\x91\xA7" "\xE2\x80\x8D" "\xF0\x9F\x91\xA6";

    expect(is_valid("plain"), "ASCII is valid UTF-8");
    expect(is_valid(cyrillic), "Cyrillic is valid UTF-8");
    expect(!is_valid("\xF0\x28\x8C\x28"), "Malformed UTF-8 is rejected");
    expect(is_valid("", 0), "Empty non-null buffer is valid UTF-8");
    expect(!is_valid(nullptr, 0), "Null input pointer is rejected");

    expect(length(cyrillic) == 4, "Length counts Unicode code points");
    expect(length(decomposed) == 2, "Length distinguishes code points from graphemes");

    expect(is_alpha(cyrillic), "Cyrillic letters are alphabetic");
    expect(is_alpha(composed), "Precomposed accented letter is alphabetic");
    expect(is_alpha(decomposed), "Combining mark after a letter is accepted");
    expect(is_alpha(multipleCombiningMarks), "Multiple combining marks after a letter are accepted");
    expect(is_alpha(bengaliLetterWithVowelSign), "Spacing combining marks after a letter are accepted");
    expect(is_alpha(letterWithEnclosingMark), "Enclosing combining marks after a letter are accepted");
    expect(!is_alpha("1\xCC\x81"), "Combining marks after a non-letter are rejected");
    expect(!is_alpha("name1"), "Digits are rejected by is_alpha");
    expect(!is_alpha("\xCC\x81" "a"), "Leading combining mark is rejected");

    expect(name_format(cyrillicMixedCase) == cyrillicExpected, "Name formatting handles Cyrillic case");
    expect(name_format(titlecaseDigraph) == titlecaseDigraphExpected, "Name formatting uses Unicode titlecase mappings");
    expect(name_format(decomposed + "COLE") == "\xC3\x89" "cole", "Name formatting composes decomposed input");

    expect(max_consecutive("aabbbaa") == 3, "Repeated ASCII graphemes are counted");
    expect(max_consecutive("a") == 1, "A single grapheme has a repetition count of one");
    expect(max_consecutive("ab") == 1, "Different adjacent graphemes are counted separately");
    expect(max_consecutive("") == 0, "Empty input has no repeated graphemes");
    expect(max_consecutive(composed + decomposed) == 2, "Canonical equivalents are counted as the same grapheme");
    expect(max_consecutive(repeatedFlags) == 2, "Regional-indicator flag graphemes are grouped correctly");
    expect(max_consecutive(repeatedFamilies) == 2, "Emoji ZWJ family graphemes are grouped correctly");
    expect(max_consecutive(repeatedSkinToneEmoji) == 2, "Emoji skin-tone modifiers stay within grapheme clusters");
    expect(max_consecutive("\xF0\x28\x8C\x28") == 0, "Malformed UTF-8 has no repetition count");

    std::string normalized;
    expect(normalize("Stra\xC3\x9F" "e", normalized) && normalized == "strasse",
        "Unicode case folding expands sharp s");
    std::string normalizedComposed;
    std::string normalizedDecomposed;
    expect(normalize(composed, normalizedComposed) && normalize(decomposed, normalizedDecomposed) &&
        normalizedComposed == normalizedDecomposed,
        "Normalization composes canonical equivalents");
    expect(normalize("", normalized) && normalized.empty(), "Empty input is a successful normalization");
    std::string inPlace = "Stra\\xC3\\x9F" "e";
    expect(normalize(inPlace, inPlace) && inPlace == "strasse",
        "Normalization supports the same input and output string");
    normalized = "previous value";
    expect(!normalize("\xF0\x28\x8C\x28", normalized) && normalized.empty(),
        "Invalid UTF-8 fails normalization and clears the output");
    normalized = "previous value";
    expect(!normalize(std::string("x\xFF", 2), normalized) && normalized.empty(),
        "Malformed UTF-8 does not leave stale normalized output");

    if (failures != 0)
    {
        std::cerr << failures << " UTF-8 self-test(s) failed.\n";
        return 1;
    }

    std::cout << "UTF-8 self-tests passed.\n";
    return 0;
}
