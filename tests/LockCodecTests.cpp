#include "LockCodec.h"
#include <array>
#include <cstdlib>
#include <iostream>
#include <set>
void Require(bool condition, const char* message) {
    if (!condition) { std::cerr << message << '\n'; std::exit(1); }
}
int main() {
    using KS::Key;
    std::array keys{Key{0x01001234,0x14,1}, Key{0x01001234,0x14,2}, Key{0x02005678,0x14,3}};
    auto bytes = KS::EncodeLocks(keys);
    auto identity = [](std::uint32_t id) -> std::optional<std::uint32_t> { return id; };
    auto decoded = KS::DecodeLocks(bytes, identity);
    Require(decoded && std::equal(keys.begin(), keys.end(), decoded->begin(), decoded->end()), "Round-trip changed instance identity");
    std::set<Key> locks{keys[0]};
    Require(!locks.contains(keys[1]), "Lock escaped to an identical base item");
    auto remap = [](std::uint32_t id) -> std::optional<std::uint32_t> {
        if ((id >> 24) == 2) return {}; // removed plugin
        if ((id >> 24) == 1) return (id & 0xffffff) | 0x07000000;
        return id;
    };
    auto moved = KS::DecodeLocks(bytes, remap);
    Require(moved && moved->size() == 2 && moved->at(0).base == 0x07001234 && moved->at(0).owner == 0x14 && moved->at(1).unique == 2,
        "Load-order remapping or missing-plugin handling failed");
    for (std::size_t n = 0; n < bytes.size(); ++n)
        Require(!KS::DecodeLocks(std::span(bytes.data(),n), identity), "Truncated co-save accepted");
    auto trailing = bytes; trailing.push_back(0);
    Require(!KS::DecodeLocks(trailing, identity), "Trailing garbage accepted");
    auto huge = bytes; huge[0] = 0xff; huge[1] = 0xff; huge[2] = 0xff; huge[3] = 0xff;
    Require(!KS::DecodeLocks(huge, identity), "Unbounded allocation accepted");
    auto zero = KS::EncodeLocks(std::array{Key{1,2,0}});
    Require(KS::DecodeLocks(zero, identity)->empty(), "Invalid zero instance ID accepted");
    Require(KS::DecodeLocks(KS::EncodeLocks({}), identity)->empty(), "Empty new-game state failed");
    std::cout << "PASS: instance isolation, round-trip, load-order remapping, removed forms, truncation, bounds, empty state\n";
}
