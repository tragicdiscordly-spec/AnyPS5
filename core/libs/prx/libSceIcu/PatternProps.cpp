#include "prx/libSceIcu/include/LegacyExports.hpp"
#include "prx/libc/include/General.hpp"
#include "patternprops.h"
#include <algorithm>
#include <array>
#include <cstdint>

namespace {

using icu::PatternProps;

class PatternText {
public:
    PatternText(const char16_t* text, std::int32_t length, const char* caller)
        : base(reinterpret_cast<std::uintptr_t>(text)), size(length), name(caller) {}

    const char16_t* At(std::int32_t index) const {
        const auto offset = static_cast<std::uintptr_t>(index) * sizeof(char16_t);
        if (offset > UINTPTR_MAX - base) GuestFault_nid_no_patch(name);
        return reinterpret_cast<const char16_t*>(base + offset);
    }

    char16_t Unit(std::int32_t index) {
        if (index < first || index >= limit) {
            const auto address = reinterpret_cast<std::uintptr_t>(At(index));
            const auto before = static_cast<std::int32_t>((address % BlockBytes) / sizeof(char16_t));
            const auto after = static_cast<std::int32_t>((BlockBytes - address % BlockBytes) / sizeof(char16_t));
            first = index - (std::min)(index, before);
            limit = index + (std::min)(size - index, (std::max)(1, after));
            if (!GuestCopyIn_nid_no_patch(block.data(), At(first), (limit - first) * sizeof(char16_t))) GuestFault_nid_no_patch(name);
        }
        return block[index - first];
    }

    std::int32_t SkipSpace() {
        std::int32_t i = 0;
        while (i < size && PatternProps::isWhiteSpace(Unit(i))) ++i;
        return i;
    }

    std::int32_t SkipIdentifier() {
        std::int32_t i = 0;
        while (i < size && !PatternProps::isSyntaxOrWhiteSpace(Unit(i))) ++i;
        return i;
    }

private:
    static constexpr std::uintptr_t BlockBytes = 512;
    std::uintptr_t base;
    std::int32_t size;
    const char* name;
    std::int32_t first = 0;
    std::int32_t limit = 0;
    std::array<char16_t, BlockBytes / sizeof(char16_t)> block;
};

}

extern "C" {

std::int8_t APS5_VABI _ZN6icu_6812PatternProps8isSyntaxEi_nid_postfix(std::int32_t character) {
    return PatternProps::isSyntax(character);
}

std::int8_t APS5_VABI _ZN6icu_6812PatternProps12isWhiteSpaceEi_nid_postfix(std::int32_t character) {
    return PatternProps::isWhiteSpace(character);
}

std::int8_t APS5_VABI _ZN6icu_6812PatternProps20isSyntaxOrWhiteSpaceEi_nid_postfix(std::int32_t character) {
    return PatternProps::isSyntaxOrWhiteSpace(character);
}

std::int8_t APS5_VABI _ZN6icu_6812PatternProps12isIdentifierEPKDsi_nid_postfix(const char16_t* text, std::int32_t length) {
    return length > 0 && PatternText(text, length, __func__).SkipIdentifier() == length;
}

const char16_t* APS5_VABI _ZN6icu_6812PatternProps14skipWhiteSpaceEPKDsi_nid_postfix(const char16_t* text, std::int32_t length) {
    PatternText input(text, length, __func__);
    return input.At(input.SkipSpace());
}

const char16_t* APS5_VABI _ZN6icu_6812PatternProps14skipIdentifierEPKDsi_nid_postfix(const char16_t* text, std::int32_t length) {
    PatternText input(text, length, __func__);
    return input.At(input.SkipIdentifier());
}

const char16_t* APS5_VABI _ZN6icu_6812PatternProps14trimWhiteSpaceEPKDsRi_nid_postfix(const char16_t* text, std::int32_t* length) {
    std::int32_t size;
    if (!GuestCopyIn_nid_no_patch(&size, length, sizeof(size))) GuestFault_nid_no_patch(__func__);
    if (size <= 0) return text;
    PatternText input(text, size, __func__);
    const auto start = input.SkipSpace();
    auto limit = size;
    while (limit > start && PatternProps::isWhiteSpace(input.Unit(limit - 1))) --limit;
    const auto trimmed = limit - start;
    if (trimmed != size && !GuestCopyOut_nid_no_patch(length, &trimmed, sizeof(trimmed))) GuestFault_nid_no_patch(__func__);
    return input.At(start);
}

}
