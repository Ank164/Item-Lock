#pragma once
#include <cstdint>
#include <optional>
#include <span>
#include <vector>

namespace KS {
struct Key {
    std::uint32_t base{}, owner{};
    std::uint16_t unique{};
    auto operator<=>(const Key&) const = default;
};
inline std::vector<std::uint8_t> EncodeLocks(std::span<const Key> keys) {
    std::vector<std::uint8_t> bytes;
    auto put = [&](std::uint32_t value, int width) {
        for (int i = 0; i < width; ++i) bytes.push_back(static_cast<std::uint8_t>(value >> (i * 8)));
    };
    put(static_cast<std::uint32_t>(keys.size()), 4);
    for (const auto& k : keys) { put(k.base, 4); put(k.owner, 4); put(k.unique, 2); }
    return bytes;
}
template<class Resolver>
std::optional<std::vector<Key>> DecodeLocks(std::span<const std::uint8_t> bytes, Resolver resolve) {
    if (bytes.size() < 4) return {};
    std::size_t position = 0;
    auto get = [&](int width) {
        std::uint32_t value = 0;
        for (int i = 0; i < width; ++i) value |= std::uint32_t(bytes[position++]) << (i * 8);
        return value;
    };
    auto count = get(4);
    if (count > 65535 || bytes.size() != 4 + std::size_t(count) * 10) return {};
    std::vector<Key> result;
    result.reserve(count);
    for (std::uint32_t i = 0; i < count; ++i) {
        auto base = get(4), owner = get(4);
        auto unique = static_cast<std::uint16_t>(get(2));
        auto resolvedBase = resolve(base), resolvedOwner = resolve(owner);
        if (unique && resolvedBase && resolvedOwner) result.push_back({*resolvedBase, *resolvedOwner, unique});
    }
    return result;
}
}
