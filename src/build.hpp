#pragma once
#include "texture.hpp"
#include <future>
#include <atomic>

namespace sights {
constexpr wchar_t title[] = L"Weapons Overhaul";
enum Group : unsigned { Weapons = 1 };
struct Option {
    const wchar_t *name;
};
constexpr Option options[] = {{title}};
inline unsigned group(const std::wstring &name) { return name == title ? 1u : 0u; }
struct Entry {
    const char *archive, *name, *hash;
    unsigned group = Weapons;
};
constexpr Entry assets[] = {
#include "catalog.inc"
};

inline vector<Entry> selection(unsigned flags) {
    if (!flags)
        return {};
    return {std::begin(assets), std::end(assets)};
}
inline string convert(const string &name, const string &src, unsigned) {
    auto ext = name.substr(name.size() - 4);
    if (ext == ".3di")
        return model(src, name);
    if (ext == ".dds")
        return texture(name, src);
    require(ext == ".bad");
    return animation(src, name);
}
// Append to session copies only. Move the PFF directory once so unchanged
// archive members retain their original offsets.
template <class Report> void prepareCopies(const path &temp, unsigned flags, Report report) {
    std::atomic<unsigned> done{0};
    auto selected = selection(flags);
    // Build geometry before its materials, including the shared M16 atlas.
    std::stable_partition(selected.begin(), selected.end(), [](const Entry &e) {
        return e.group == Weapons && string(e.name).find("_1st.3di") != string::npos;
    });
    auto rebuild = [&](string archive) {
        auto file = temp / archive;
        string head = readFile(file, 0, 20);
        unsigned count = u(head, 8), end = u(head, 16);
        require(head.substr(4, 4) == "PFF3" && u(head, 12) == 36 && count && count <= 16000 &&
                end + uint64_t(count) * 36 + 12 == fs::file_size(file));
        string table = readFile(file, end, count * 36 + 12);
        std::map<string, size_t> records;
        for (size_t i = 0; i < count * 36; i += 36) {
            if (u(table, i))
                continue;
            auto key = table.substr(i + 16, 16);
            key.resize(std::strlen(key.c_str()));
            for (char &c : key)
                c = char(std::tolower(static_cast<unsigned char>(c)));
            records[key] = i;
        }
        std::fstream out(file, std::ios::binary | std::ios::in | std::ios::out);
        out.seekp(end);
        lighting::Maps maps;
        for (size_t idx = 0; idx < selected.size(); idx++) {
            auto &asset = selected[idx];
            if (archive != asset.archive)
                continue;
            require(records.count(asset.name) != 0);
            size_t i = records.at(asset.name);
            unsigned off = u(table, i + 4), len = u(table, i + 8);
            require(len > 0 && len <= 4194348 && off + uint64_t(len) <= u(head, 16));
            auto src = readFile(file, off, len);
            hashCheck(src, asset.hash, L"Different game data in " + path(asset.archive).wstring());
            string name = asset.name;
            auto map = maps.find(name);
            string next = asset.group == Weapons && map != maps.end()
                              ? texture(name, src, &map->second)
                              : convert(name, src, asset.group);
            if (asset.group == Weapons && name.find("_1st.3di") != string::npos)
                lighting::Baker{}.bake(next, maps);
            put(table, i + 4, end);
            put(table, i + 8, unsigned(next.size()));
            out.write(next.data(), next.size());
            end += unsigned(next.size());
            check(bool(out), L"Cannot build mod data. Check free space.");
            report(60 + (++done) * 38 / selected.size(),
                   L"Preparing " + path(asset.name).wstring());
        }
        out.write(table.data(), table.size());
        out.seekp(16);
        out.write((char *)&end, 4);
        out.close();
        require(bool(out) && fs::file_size(file) == end + table.size());
    };
    auto base = std::async(std::launch::async, rebuild, "resource.pff");
    auto expansion = std::async(std::launch::async, rebuild, "EXP1.PFF");
    rebuild("localres.pff");
    base.get();
    expansion.get();
}
} // namespace sights
