#include "../src/texture.hpp"
#include <cassert>
#include <limits>

using namespace sights;

template <class Operation> void rejects(Operation operation) {
    try {
        operation();
    } catch (const std::wstring &) {
        return;
    }
    throw std::runtime_error("Unexpected acceptance of invalid conversion input");
}

int main() {
    // The test working directory initially has no atlas. Environment paths must not be used.
    rejects([] { Finish::load(); });
    std::ofstream("finishes.bin", std::ios::binary).write("bad", 3);
    rejects([] { Finish::load(); });
    std::ofstream("finishes.bin", std::ios::binary) << std::string(4 * 512 * 512, 'A');
    assert(Finish::load()[0] == 'A');
    assert(stamp("M16", 64, 24).size() == 1536);
    rejects([] { stamp("M16", -1, 24); });
    rejects([] { stamp("M16", std::numeric_limits<int>::max(), 8); });

    const std::string block(128 + 16, 0);
    assert(decode(block, 4, 4).size() == 16);
    rejects([&] { decode(block, 5, 4); });
    rejects([&] { decode(block, 4, 8); });
    rejects([&] { decode(block, 65536, 65536); });

    // Reject wraparound in the frame count and the translation offset.
    std::string clip(124, 0);
    put(clip, 0, 1u);
    put(clip, 4, 80u);
    put(clip, 12, UINT32_MAX);
    rejects([&] { animation(clip); });
    put(clip, 12, 0u);
    put(clip, 60, 1u);
    put(clip, 20, 1u);
    put(clip, 24, UINT32_MAX);
    rejects([&] { animation(clip); });
}
