#include "prx/libSceIcu/libSceIcu.hpp"
#include "tests/GuardedBuffer.hpp"
#include <cstdint>
#include <stdexcept>
#include <string_view>
#include <cstdio>
#include <cstdlib>
#include <initializer_list>
#include <limits>
#include <vector>

namespace {

using Classifier = std::int8_t (APS5_VABI*)(std::int32_t);

void Check(const char* name, Classifier classify, std::int32_t character, bool expected) {
    const int result = classify(character);
    if (result == (expected ? 1 : 0)) return;
    std::fprintf(stderr, "%s(0x%x) returned %d, expected %d\n", name, static_cast<unsigned>(character), result, expected ? 1 : 0);
    std::abort();
}

void Sweep(const char* name, Classifier classify, std::initializer_list<std::int32_t> members) {
    std::vector<bool> member(0x110000);
    for (const auto character : members) member[character] = true;
    for (std::int32_t character = -0x1000; character <= 0x110fff; ++character)
        Check(name, classify, character, character >= 0 && character <= 0x10ffff && member[character]);
    for (const auto character : members) {
        for (const std::uint32_t high : {0x110000u, 0x200000u, 0x1000000u, 0x80000000u, 0xffff0000u})
            Check(name, classify, static_cast<std::int32_t>(static_cast<std::uint32_t>(character) + high), false);
    }
    for (const auto character : {std::numeric_limits<std::int32_t>::min(), -1, 0x110000, std::numeric_limits<std::int32_t>::max()})
        Check(name, classify, character, false);
}

void Require(bool condition, const char* message) {
    if (condition) return;
    std::fprintf(stderr, "PatternProps: %s\n", message);
    std::abort();
}

template <typename Action>
void CheckFault(Action action, const char* message) {
    try {
        action();
    } catch (const std::runtime_error& error) {
        Require(std::string_view(error.what()).find("called with an input the console module faults on") != std::string_view::npos, message);
        return;
    }
    Require(false, message);
}

void CheckPatternProps() {
    constexpr auto syntax = &_ZN6icu_6812PatternProps8isSyntaxEi_nid_postfix;
    constexpr auto space = &_ZN6icu_6812PatternProps12isWhiteSpaceEi_nid_postfix;
    constexpr auto either = &_ZN6icu_6812PatternProps20isSyntaxOrWhiteSpaceEi_nid_postfix;
    constexpr auto identifier = &_ZN6icu_6812PatternProps12isIdentifierEPKDsi_nid_postfix;
    constexpr auto skip = &_ZN6icu_6812PatternProps14skipIdentifierEPKDsi_nid_postfix;
    constexpr auto skipSpace = &_ZN6icu_6812PatternProps14skipWhiteSpaceEPKDsi_nid_postfix;
    constexpr auto trim = &_ZN6icu_6812PatternProps14trimWhiteSpaceEPKDsRi_nid_postfix;
    Sweep("Pattern_White_Space", space, {9, 10, 11, 12, 13, 32, 0x85, 0x200e, 0x200f, 0x2028, 0x2029});
    for (auto c : {-1, 0x20, 0x41, 0x5f, 0xa0, 0x200e, 0x3031, 0xfd40, 0xfe44, 0x10000, 0x110000})
        Check("Pattern_Syntax", syntax, c, false);
    for (auto c : {0x21, 0x5e, 0x60, 0xd7, 0x2010, 0x2190, 0x3030, 0xfd3e, 0xfe46})
        Check("Pattern_Syntax", syntax, c, true);
    for (std::int32_t c = 0; c <= 0x10ffff; ++c)
        Check("syntax or space", either, c, syntax(c) || space(c));

    const char16_t text[] = u"\u200e abc_\0\u00a0+ \u2029";
    Require(skipSpace(text, 11) == text + 2, "direction mark and space");
    Require(skip(text + 2, 9) == text + 8, "skip over embedded zero and nonbreaking space");
    Require(identifier(text + 2, 6) && !identifier(text + 2, 7), "identifier ends at syntax");
    Require(!identifier(nullptr, 0) && !identifier(nullptr, -1), "empty identifier");
    Require(!skip(nullptr, -1) && !skipSpace(nullptr, 0), "empty spans");
    std::int32_t length = 11;
    Require(trim(text, &length) == text + 2 && length == 7, "trim both ends");
    length = -1;
    Require(!trim(nullptr, &length) && length == -1, "negative length");
    std::vector<char16_t> large(5000, u' ');
    length = 5000;
    Require(trim(large.data(), &length) == large.data() + 5000 && length == 0, "all whitespace");
    large[2049] = u'x';
    length = 5000;
    Require(trim(large.data(), &length) == large.data() + 2049 && length == 1, "trim across blocks");

    GuardedBuffer guarded;
    auto* last = guarded.At<char16_t>(1);
    *last = u'+';
    Require(skipSpace(last, 2) == last && skip(last, 2) == last && !identifier(last, 2), "stop before protected page");
    *last = u'a';
    CheckFault([&] { skip(last, 2); }, "unreadable identifier");
    *last = u' ';
    CheckFault([&] { skipSpace(last, 2); }, "unreadable whitespace");
    CheckFault([&] { trim(text, nullptr); }, "unreadable length");
    GuardedBuffer count;
    auto* readOnly = count.At<std::int32_t>(1);
    *readOnly = 3;
    count.ReadOnly();
    Require(trim(text + 2, readOnly) == text + 2, "no store when unchanged");
    CheckFault([&] { trim(text, readOnly); }, "trim requires writable length");
}

}

int main() {
    CheckPatternProps();
    Sweep("u_isspace", u_isspace_nid_postfix, {
        0x09, 0x0a, 0x0b, 0x0c, 0x0d, 0x1c, 0x1d, 0x1e, 0x1f, 0x20, 0x85, 0xa0, 0x1680,
        0x2000, 0x2001, 0x2002, 0x2003, 0x2004, 0x2005, 0x2006, 0x2007, 0x2008, 0x2009, 0x200a,
        0x2028, 0x2029, 0x202f, 0x205f, 0x3000});
    Sweep("u_isblank", u_isblank_nid_postfix, {
        0x09, 0x20, 0xa0, 0x1680,
        0x2000, 0x2001, 0x2002, 0x2003, 0x2004, 0x2005, 0x2006, 0x2007, 0x2008, 0x2009, 0x200a,
        0x202f, 0x205f, 0x3000});
    Sweep("u_isWhitespace", u_isWhitespace_nid_postfix, {
        0x09, 0x0a, 0x0b, 0x0c, 0x0d, 0x1c, 0x1d, 0x1e, 0x1f, 0x20, 0x1680,
        0x2000, 0x2001, 0x2002, 0x2003, 0x2004, 0x2005, 0x2006, 0x2008, 0x2009, 0x200a,
        0x2028, 0x2029, 0x205f, 0x3000});
    Sweep("u_isJavaSpaceChar", u_isJavaSpaceChar_nid_postfix, {
        0x20, 0xa0, 0x1680,
        0x2000, 0x2001, 0x2002, 0x2003, 0x2004, 0x2005, 0x2006, 0x2007, 0x2008, 0x2009, 0x200a,
        0x2028, 0x2029, 0x202f, 0x205f, 0x3000});
    Sweep("u_isUWhiteSpace", u_isUWhiteSpace_nid_postfix, {
        0x09, 0x0a, 0x0b, 0x0c, 0x0d, 0x20, 0x85, 0xa0, 0x1680,
        0x2000, 0x2001, 0x2002, 0x2003, 0x2004, 0x2005, 0x2006, 0x2007, 0x2008, 0x2009, 0x200a,
        0x2028, 0x2029, 0x202f, 0x205f, 0x3000});
    std::puts("ICU space classification tests passed");
}
