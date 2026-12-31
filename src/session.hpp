#pragma once
namespace sights {
struct Controls {
    bool changed = false;
    void reserve(string &data) {
        if (data.compare(0, 8, "FPBC0133") != 0)
            return;
        for (size_t slot = 0; slot < 5; slot++) {
            for (auto entry :
                 {std::make_pair(14090u, "scope"), std::make_pair(17674u, "attack_2")}) {
                size_t pos = slot * 25948 + entry.first;
                if (pos + 16 > data.size() ||
                    data.compare(pos, strlen(entry.second) + 1, entry.second,
                                 strlen(entry.second) + 1) != 0)
                    continue;
                if (u(data, pos - 6) == 2) {
                    changed = true;
                    put(data, pos - 6, 0u);
                }
            }
        }
    }
    void start(const path &temp) {
        auto exe = temp / L"dfbhd.exe";
        auto image = readFile(exe);
        hashCheck(image, original,
                  L"Use the original Team Sabre 1.4.0.20 installation.");
        constexpr size_t renderer = 2221060;
        require(image.compare(renderer, 8, "d3d8.dll") == 0);
        image.replace(renderer, 8, "bopt.dll");
        unpack(temp / L"bopt.dll", 103);
        writeFile(exe, image);
        auto profile = temp / L"dfvplr.sav";
        if (fs::exists(profile)) {
            auto data = readFile(profile);
            reserve(data);
            if (changed)
                writeFile(profile, data);
        }
    }
};
} // namespace sights
