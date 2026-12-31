// Small fittings need edges below the original texel pitch. Work in original
// UV coordinates, keep game alpha and rasterize directly into the final mip.
inline void fittings(const string &name, vector<Pixel> &image, int width, int height, int scale,
                     const Finish &finish) {
    auto paint = [&](int x, int y, float value, float strength) {
        auto &p = image[y * width + x];
        p = blend(p, {channel(value + 2), channel(value + 1), channel(value), p.a},
                  int(256 * std::clamp(strength, 0.f, 1.f)));
    };
    auto pin = [&](float cx, float cy, float radius, float angle, bool cap = false) {
        float s = std::sin(angle), c = std::cos(angle);
        for (int y = std::max(0, int((cy - radius) * scale));
             y < std::min(height, int((cy + radius) * scale) + 1); y++) {
            for (int x = std::max(0, int((cx - radius) * scale));
                 x < std::min(width, int((cx + radius) * scale) + 1); x++) {
                float u = ((x + .5f) / scale - cx) / radius, v = ((y + .5f) / scale - cy) / radius;
                float r = std::sqrt(u * u + v * v);
                if (r > 1)
                    continue;
                float value = 47 - 10 * v + finish.grain(Finish::steel, x, y) * .67f;
                if (r > .94f)
                    value = 23 + 18 * v;
                else if (r > .86f)
                    value = 68 - 39 * v;
                else if (r > .8f)
                    value = 42 - 10 * v;
                if (cap) {
                    if (r > .60f && r < .68f)
                        value = 19 + 14 * v;
                    if (r > .72f && r < .85f && std::abs(std::sin(24 * std::atan2(v, u))) < .21f)
                        value = 112;
                }
                float a = u * c + v * s, b = v * c - u * s;
                float slot = std::max(std::abs(a) - (cap ? .44f : .72f), std::abs(b) - .072f);
                if (slot < .05f)
                    value = b > 0 ? 110 : 35;
                if (slot < 0)
                    value = 12;
                paint(x, y, value, (1 - r) * 30);
            }
        }
    };
    if (name == "nc15scpe.dds") {
        pin(16, 108, 12.6f, -.38f, true);
        // Diamond knurl on the top cap and mounting screw.
        for (int y = 25 * scale; y < 99 * scale; y++)
            for (int x = 223 * scale; x < 249 * scale; x++) {
                float a = std::sin((x + y) * .29f), b = std::sin((x - y) * .29f);
                float relief = std::min(a, b);
                float light = relief < -.82f  ? 21
                              : relief > .43f ? 51
                                              : 45 + 19 * std::cos((a < b ? x + y : x - y) * .29f);
                paint(x, y, light + finish.grain(Finish::steel, x, y) * .5f, .85f);
            }
    } else if (name == "bm203.dds") {
        pin(103, 196, 8.6f, .04f);
        pin(166, 240, 11.3f, .04f);
        pin(247, 45, 6.2f, -1.35f);
        // Replace the low resolution roll mark on the magazine well.
        for (int y = 193 * scale; y < 241 * scale; y++)
            for (int x = 28 * scale; x < 82 * scale; x++) {
                float fade = std::min({x / float(scale) - 28, 82 - x / float(scale),
                                       y / float(scale) - 193, 241 - y / float(scale)}) /
                             4;
                paint(x, y, 48 + .8f * finish.grain(Finish::steel, x, y), fade);
            }
    } else if (name == "q_m9_01.dds") {
        pin(405, 116, 8, -.62f);
        pin(445, 229, 8.6f, -1.17f);
    }
}
// Markings use coordinates on the source UV sheet, before mip generation.
// Draw a height mask in a memory DC and cut its recess and lower bevel into
// the local finish. Keep the original alpha channel for the game material.
struct Mark {
    const char *sheet, *text;
    int x, y, width, height;
    bool inverted;
};
#ifndef _WIN32
#include "stamp.hpp"
#endif
inline void engrave(const string &name, vector<Pixel> &image, int width, int height, int scale) {
    static const Mark marks[] = {{"q_m9_01.dds", "U.S. M9   9mm   PISTOL", 92, 22, 140, 12, false},
                                 {"bcolt45.dds", "GOVERNMENT MODEL", 117, 92, 116, 9, false},
                                 {"bcolt45.dds", "CALIBER .45 AUTO", 117, 103, 116, 9, false},
                                 {"bm203.dds", "PROPERTY", 37, 198, 38, 7, false},
                                 {"bm203.dds", "OF U.S. GOVT", 32, 206, 47, 7, false},
                                 {"bm203.dds", "CAL. 5.56 MM", 32, 216, 47, 7, false},
                                 {"bm203.dds", "S 041825", 36, 226, 41, 7, false},
                                 {"g36_tex.dds", "G36", 139, 381, 31, 9, true},
                                 {"g36_tex.dds", "5.56 x 45", 137, 392, 38, 8, true},
                                 {"nc15scpe.dds", "1X   30 mm", 154, 66, 29, 5, true}};
    // The two original Colt rows share a single worn slide flat. Rebuild
    // the substrate from finish above and below both rows, keeping the logo.
    if (name == "bcolt45.dds" && width == 2048 && height == 2048) {
        for (int y = 352; y < 458; ++y)
            for (int x = 443; x < 943; ++x) {
                auto &p = image[y * width + x];
                int feather = std::min({x - 443, 942 - x, y - 352, 457 - y});
                int dy = int(noise(x / 9, y / 6) % 9);
                auto base = blend(image[(331 + dy) * width + x], image[(462 + dy) * width + x],
                                  (y - 331) * 2);
                base.a = p.a;
                p = blend(p, base, std::min(256, feather * 19));
            }
    }
    for (auto &mark : marks) {
        if (name != mark.sheet)
            continue;
        int x0 = mark.x * scale, y0 = mark.y * scale, w = mark.width * scale,
            h = mark.height * scale;
        require(x0 > 0 && y0 > 0 && x0 + w < width && y0 + h < height);
#ifdef _WIN32
        BITMAPINFO info{};
        auto &head = info.bmiHeader;
        head.biSize = sizeof(head);
        head.biWidth = w;
        head.biHeight = -h;
        head.biPlanes = 1;
        head.biBitCount = 32;
        HDC dc = CreateCompatibleDC(nullptr);
        if (!dc)
            continue;
        void *bits = nullptr;
        HBITMAP bm = CreateDIBSection(dc, &info, DIB_RGB_COLORS, &bits, nullptr, 0);
        int length = int(std::strlen(mark.text));
        HFONT font = CreateFontW(-h, w / (length + 1), 0, 0, FW_SEMIBOLD, FALSE, FALSE, FALSE,
                                 ANSI_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS,
                                 ANTIALIASED_QUALITY, FIXED_PITCH, L"Courier New");
        if (bm && bits && font) {
            auto previous = SelectObject(dc, bm);
            auto original = SelectObject(dc, font);
            PatBlt(dc, 0, 0, w, h, BLACKNESS);
            SetTextColor(dc, RGB(255, 255, 255));
            SetBkMode(dc, TRANSPARENT);
            SIZE size{};
            GetTextExtentPoint32A(dc, mark.text, length, &size);
            TextOutA(dc, (w - size.cx) / 2, (h - size.cy) / 2, mark.text, length);
            GdiFlush();
            auto coverage = [&](int i) { return static_cast<DWORD *>(bits)[i] & 255; };
#else
        {
            auto bits = stamp(mark.text, w, h);
            auto coverage = [&](int i) { return bits[i]; };
#endif
            auto mask = [&](int x, int y) {
                if (y < 0 || y >= h)
                    return 0.f;
                int i = y * w + x;
                if (mark.inverted)
                    i = w * h - 1 - i;
                return coverage(i) / 255.f;
            };
            for (int y = 0; y < h; y++)
                for (int x = 0; x < w; x++) {
                    Pixel &p = image[(y + y0) * width + x0 + x];
                    auto above = image[(y0 - 1) * width + x0 + x],
                         below = image[(y0 + h) * width + x0 + x];
                    Pixel base = blend(above, below, y * 256 / h);
                    int border = std::min({x, y, w - x - 1, h - y - 1});
                    auto metal = (name == "bcolt45.dds" || name == "bm203.dds")
                                     ? p
                                     : blend(p, base, std::min(256, border * 60));
                    float cut = mask(x, y), rim = mask(x, y - 1) - mask(x, y + 1);
                    auto tone = [&](float c) {
                        return channel(c + (name == "q_m9_01.dds" ? 58 : -49) * cut + rim * 29);
                    };
                    p = {tone(metal.b), tone(metal.g), tone(metal.r), p.a};
                }
#ifdef _WIN32
            SelectObject(dc, original);
            SelectObject(dc, previous);
        }
        if (font)
            DeleteObject(font);
        if (bm)
            DeleteObject(bm);
        DeleteDC(dc);
#else
        }
#endif
    }
}
