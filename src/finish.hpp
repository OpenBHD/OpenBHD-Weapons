// Included inside sights. Surface boundaries are measured in source atlas pixels.
struct Finish {
    enum Kind { steel, brushed, polymer, phosphate, original };
    Kind body = original;
    struct Region {
        int x, y, r, b;
        Kind kind;
    };
    vector<Region> regions;
    const byte *tiles;
    static const byte *load() {
#ifdef _WIN32
        auto res = FindResourceW(nullptr, MAKEINTRESOURCEW(104), MAKEINTRESOURCEW(10));
        require(res && SizeofResource(nullptr, res) == 4 * 512 * 512);
        auto data = LockResource(LoadResource(nullptr, res));
        require(data);
        return static_cast<const byte *>(data);
#else
        // The Linux capture binary uses the same output of finishes.py
        // as resource 104 in the Windows launcher and native executable.
        static const auto data = [] {
            const char *path = std::getenv("BHD_FINISH_ATLAS");
            require(path && *path);
            std::ifstream file(path, std::ios::binary);
            vector<byte> bytes(4 * 512 * 512);
            file.read(reinterpret_cast<char *>(bytes.data()), bytes.size());
            require(file.good() && file.peek() == std::char_traits<char>::eof());
            return bytes;
        }();
        return data.data();
#endif
    }
    explicit Finish(const string &n) : tiles(load()) {
        if (n == "bm203.dds") {
            body = steel;
            regions = {{298, 0, 512, 76, polymer},      {226, 253, 346, 372, polymer},
                       {3, 387, 111, 507, original},    {318, 143, 413, 206, brushed},
                       {130, 269, 230, 505, phosphate}, {4, 117, 289, 150, brushed}};
        } else if (n == "nc15scpe.dds") {
            body = brushed;
            regions = {
                {222, 25, 252, 104, polymer}, {0, 86, 72, 128, steel}, {208, 84, 256, 128, steel}};
        } else if (n == "q_m9_01.dds" || n == "bcolt45.dds") {
            body = steel;
            if (n == "q_m9_01.dds")
                regions = {{354, 96, 512, 256, polymer}, {19, 2, 482, 47, brushed}};
            else
                regions = {{237, 264, 401, 512, polymer}, {0, 76, 509, 132, brushed}};
        } else if (n == "n_m249.dds" || n == "n_fnmag.dds") {
            body = phosphate;
            regions = {{140, 255, 512, 345, polymer},
                       {28, 258, 142, 395, polymer},
                       {81, 0, 139, 258, brushed},
                       {151, 21, 218, 87, original}};
        } else if (n == "n_m21a.dds") {
            body = steel;
            regions = {{27, 0, 124, 125, original}, {0, 124, 128, 162, brushed}};
        } else if (n == "n_m24.dds") {
            body = phosphate;
            regions = {{80, 153, 484, 383, polymer}, {0, 69, 512, 152, brushed}};
        } else if (n == "g36_tex.dds" || n == "g36_ltex.dds") {
            body = polymer;
            if (n == "g36_tex.dds")
                regions = {{52, 205, 512, 261, brushed}, {352, 316, 512, 447, original}};
        } else if (n == "psg1.dds" || n == "psg1low.dds") {
            body = steel;
            if (n == "psg1.dds")
                regions = {{0, 0, 512, 126, brushed},
                           {92, 263, 232, 425, original},
                           {0, 426, 512, 512, polymer}};
        } else if (n == "g3.dds" || n == "g3low.dds") {
            body = steel;
            if (n == "g3.dds")
                regions = {{0, 151, 512, 201, brushed}, {0, 290, 130, 512, polymer}};
        } else if (n == "nmp5.dds" || n == "nmp5a.dds") {
            body = steel;
            if (n == "nmp5.dds")
                regions = {{377, 178, 512, 366, polymer}, {0, 41, 454, 99, brushed}};
        } else if (n == "nshotgun.dds" || n == "n_m9k1.dds") {
            body = steel;
            if (n == "nshotgun.dds")
                regions = {{0, 0, 512, 142, brushed}, {0, 265, 512, 512, polymer}};
        } else if (n == "nbarret.dds" || n == "nbarreta.dds" || n == "n_m60.dds" ||
                   n == "l50cal1.dds") {
            body = phosphate;
            if (n == "nbarret.dds")
                regions = {{0, 329, 512, 512, brushed}, {114, 0, 203, 80, original}};
            if (n == "nbarreta.dds")
                regions = {{0, 422, 512, 512, brushed}, {200, 208, 512, 313, polymer}};
            if (n == "l50cal1.dds")
                regions = {{0, 121, 76, 270, original}, {298, 151, 512, 512, original}};
        }
    }
    Kind at(int x, int y) const {
        for (const auto &r : regions)
            if (x >= r.x && x < r.r && y >= r.y && y < r.b)
                return r.kind;
        return body;
    }
    float grain(Kind kind, int x, int y) const {
        return int(tiles[int(kind) * 512 * 512 + (y & 511) * 512 + (x & 511)]) - 128;
    }
};
