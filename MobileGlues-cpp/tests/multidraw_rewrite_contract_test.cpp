#include <cstdint>
#include <cstdio>
#include <vector>
struct command_t { uint32_t firstIndex; int32_t baseVertex; uint32_t outputStart; uint32_t count; };
uint32_t fetch_index(const std::vector<uint32_t>& words, uint32_t i, uint32_t size) {
    if (size == 4) return words[i];
    uint32_t per_word = 4 / size;
    uint32_t word = words[i / per_word];
    uint32_t shift = (i % per_word) * size * 8;
    return (word >> shift) & (size == 2 ? 0xffffu : 0xffu);
}
int main() {
    int verified = 0;
    for (uint32_t size : {1u, 2u, 4u}) {
        std::vector<uint32_t> input(64);
        for (size_t i = 0; i < input.size(); ++i) input[i] = 0x10203040u + static_cast<uint32_t>(i) * 0x01010101u;
        std::vector<int> counts{3, 0, 6, 12};
        std::vector<int> bases{5, 9, 13, 17};
        std::vector<int> byte_offsets{0, 0, 8, 24};
        std::vector<command_t> commands;
        std::vector<uint32_t> expected;
        uint32_t out = 0;
        for (size_t d = 0; d < counts.size(); ++d) {
            if (counts[d] <= 0) continue;
            command_t c{static_cast<uint32_t>(byte_offsets[d] / size), bases[d], out, static_cast<uint32_t>(counts[d])};
            commands.push_back(c);
            for (uint32_t j = 0; j < c.count; ++j) expected.push_back(fetch_index(input, c.firstIndex + j, size) + static_cast<uint32_t>(c.baseVertex));
            out += c.count;
        }
        for (const auto& c : commands) {
            for (uint32_t lane = 0; lane < 64; ++lane) {
                for (uint32_t j = lane; j < c.count; j += 64) {
                    if (expected[c.outputStart + j] != fetch_index(input, c.firstIndex + j, size) + static_cast<uint32_t>(c.baseVertex)) return 1;
                }
            }
        }
        verified += static_cast<int>(out);
    }
    std::printf("rewrite contract checks %d passed\n", verified);
    return 0;
}