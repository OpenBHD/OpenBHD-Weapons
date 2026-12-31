#pragma once
#include "lighting.hpp"
#include <fstream>
namespace sights {
using byte = uint8_t;
struct Pixel {
    byte b, g, r, a;
};
inline byte channel(float x) { return byte(std::clamp(x + 0.5f, 0.f, 255.f)); }
inline unsigned noise(unsigned x, unsigned y) {
    unsigned a = x * 1597334677u + y * 3812015801u;
    a = (a ^ (a >> 16)) * 2246822519u;
    return a ^ (a >> 13);
}
inline Pixel rgb(unsigned x) {
    return {byte((x & 31) * 255 / 31), byte((x >> 5 & 63) * 255 / 63), byte((x >> 11) * 255 / 31),
            255};
}
inline unsigned pack(Pixel p) {
    return ((p.r * 31 + 127) / 255 << 11) | ((p.g * 63 + 127) / 255 << 5) |
           ((p.b * 31 + 127) / 255);
}
inline int light(Pixel p) { return p.r * 2 + p.g * 3 + p.b; }
inline void palette(Pixel *c, int a, int b) {
    c[0] = rgb(a);
    c[1] = rgb(b);
    for (int i = 1; i <= 2; i++) {
        auto mix = [=](int x, int y) { return byte(((3 - i) * x + i * y) / 3); };
        c[i + 1] = {mix(c[0].b, c[1].b), mix(c[0].g, c[1].g), mix(c[0].r, c[1].r), 255};
    }
}
inline void opacity(int *a, int hi, int lo) {
    a[0] = hi;
    a[1] = lo;
    int n = hi > lo ? 7 : 5;
    for (int i = 1; i < n; i++)
        a[i + 1] = ((n - i) * hi + i * lo) / n;
    if (n == 5) {
        a[6] = 0;
        a[7] = 255;
    }
}
inline vector<Pixel> decode(const string &b, int w, int h) {
    require(w > 0 && h > 0 && w <= 512 && h <= 512 && w % 4 == 0 && h % 4 == 0);
    vector<Pixel> out(size_t(w) * size_t(h));
    size_t off = 128;
    for (int y = 0; y < h; y += 4)
        for (int x = 0; x < w; x += 4, off += 16) {
            Pixel c[4];
            int alpha[8];
            uint64_t mask = get<uint64_t>(b, off);
            unsigned bits = u(b, off + 12);
            opacity(alpha, mask & 255, (mask >> 8) & 255);
            palette(c, get<uint16_t>(b, off + 8), get<uint16_t>(b, off + 10));
            for (int i = 0; i < 16; i++) {
                auto &p = out[(y + i / 4) * w + x + i % 4];
                p = c[bits >> (2 * i) & 3];
                p.a = alpha[(mask >> (16 + 3 * i)) & 7];
            }
        }
    return out;
}
inline void encode(string &out, const vector<Pixel> &image, int w, int h) {
    for (int y = 0; y < h; y += 4)
        for (int x = 0; x < w; x += 4) {
            Pixel block[16], c[4], lo{}, hi{};
            int lower = 2000, upper = -1, al = 255, ah = 0;
            for (int i = 0; i < 16; i++) {
                auto p = block[i] =
                    image[std::min(h - 1, y + i / 4) * w + std::min(w - 1, x + i % 4)];
                int l = light(p);
                if (l < lower) {
                    lower = l;
                    lo = p;
                }
                if (l > upper) {
                    upper = l;
                    hi = p;
                }
                al = std::min(al, int(p.a));
                ah = std::max(ah, int(p.a));
            }
            int a[8];
            opacity(a, ah, al);
            uint64_t mask = ah | (al << 8);
            unsigned first = pack(hi), second = pack(lo), bits = 0;
            if (first < second)
                std::swap(first, second);
            palette(c, first, second);
            for (int i = 0; i < 16; i++) {
                int best = 1000000, choice = 0;
                auto p = block[i];
                for (int k = 0; k < 4; k++) {
                    int dr = p.r - c[k].r, dg = p.g - c[k].g, db = p.b - c[k].b;
                    int e = dr * dr + 2 * dg * dg + db * db;
                    if (e < best) {
                        best = e;
                        choice = k;
                    }
                }
                bits |= unsigned(choice) << (i * 2);
                if (ah != al) {
                    best = 256;
                    for (int k = 0; k < 8; k++) {
                        int e = std::abs(int(p.a) - a[k]);
                        if (e < best) {
                            best = e;
                            choice = k;
                        }
                    }
                    mask |= uint64_t(choice) << (16 + 3 * i);
                }
            }
            uint32_t pair = first | (second << 16);
            out.append((char *)&mask, 8);
            out.append((char *)&pair, 4);
            out.append((char *)&bits, 4);
        }
}
inline Pixel blend(Pixel a, Pixel b, int t) {
    auto mix = [=](int x, int y) { return byte((x * (256 - t) + y * t + 128) >> 8); };
    return {mix(a.b, b.b), mix(a.g, b.g), mix(a.r, b.r), mix(a.a, b.a)};
}
} // namespace sights
namespace sights {
#include "finish.hpp"
#include "engraving.hpp"
inline string texture(const string &name, const string &b, const lighting::Chart *bake = nullptr) {
    int w = u(b, 16), h = u(b, 12);
    require(b.substr(0, 4) == "DDS " && b.substr(84, 4) == "DXT5" && w >= 32 && h >= 32 &&
            w <= 512 && h <= 512 && !(w & (w - 1)) && !(h & (h - 1)));
    auto src = decode(b, w, h), sharp = src;
    int scale = 2048 / std::max(w, h), W = w * scale, H = h * scale;
    Finish finish(name);
    vector<Finish::Kind> materials(src.size());
    for (int y = 0; y < h; y++)
        for (int x = 0; x < w; x++)
            materials[y * w + x] = finish.at(x, y);
    bool glove = name.find("hand") == 1;
    bool fabric = name == "icnvsmlt.dds" || name == "bsatch.dds" || name == "bmed.dds" ||
                  name == "nammocn.dds";
    bool brass = name == "nbrsblt.dds" || name == "nshtgshl.dds";
    for (int y = 1; y < h - 1; y++)
        for (int x = 1; x < w - 1; x++) {
            int i = y * w + x;
            auto p = src[i];
            float edge = (4 * light(p) - light(src[i - w]) - light(src[i + w]) - light(src[i - 1]) -
                          light(src[i + 1])) /
                         24.f;
            auto material = materials[i];
            if (material != Finish::original) {
                // Preserve stamped relief and contrasting paint while taking
                // the old broad, baked-in chrome highlights out of the base.
                float l = light(p) / 6.f;
                float base = l < 38 ? 8 + .82f * l : 39 + (l - 38) * .48f;
                float chroma = std::max({p.r, p.g, p.b}) - std::min({p.r, p.g, p.b});
                float paint = std::clamp((chroma - 19.f) / 24.f, 0.f, 1.f);
                float dark = material == Finish::polymer ? .82f : 1.f;
                float value = dark * (base + std::clamp(edge * .53f, -8.f, 9.f));
                float blue = material == Finish::phosphate ? -1.f : 2.f;
                Pixel metal{channel(value + blue), channel(value + 1), channel(value - 1), p.a};
                sharp[i] = blend(metal, p, int(256 * paint));
                continue;
            }
            float relief = std::clamp(edge * .78f, -13.f, 15.f);
            float tone = std::clamp((light(p) / 6.f - 60) * 0.14f, -5.f, 12.f);
            sharp[i] = {channel(p.b + relief + tone), channel(p.g + relief + tone),
                        channel(p.r + relief + tone), p.a};
        }
    vector<Pixel> img(size_t(W) * size_t(H));
    for (int y = 0; y < H; y++) {
        int v = std::clamp((2 * y + 1) * 128 / scale - 128, 0, (h - 1) * 256 - 1);
        for (int x = 0; x < W; x++) {
            int t = std::clamp((2 * x + 1) * 128 / scale - 128, 0, (w - 1) * 256 - 1);
            int i = (v >> 8) * w + (t >> 8);
            auto p = blend(blend(sharp[i], sharp[i + 1], t & 255),
                           blend(sharp[i + w], sharp[i + w + 1], t & 255), v & 255);
            // Fine bead-blasted steel, directional machining lines and a
            // separate twill response for canvas. Leave transparency intact.
            int grain = int(noise(x, y) & 255) - 128;
            float bump = grain * (brass ? .013f : .026f);
            auto material = materials[((2 * y + 1) / (2 * scale)) * w + (2 * x + 1) / (2 * scale)];
            if (material != Finish::original) {
                // Keep fine grain and lower frequency wear in different
                // octaves so both survive mip filtering at normal eye relief.
                float fine = finish.grain(material, x, y);
                float wear = finish.grain(Finish::steel, (x + 61) / 3, (y + 183) / 3);
                float tone = light(p) / 6.f;
                float amount = std::clamp((tone - 6) * .033f, 0.f, 1.f);
                float gain = material == Finish::polymer   ? .34f
                             : material == Finish::brushed ? .54f
                                                           : .87f;
                bump = amount * std::clamp(gain * fine + .49f * wear, -17.f, 49.f);
            } else if (glove && y < H / 2)
                bump *= .4f;
            else if (fabric || glove)
                bump += ((x + y) % 5 < 2 ? 3.f : -2.f) + ((x + 2 * y) % 7 < 3 ? 2.f : -1.f);
            else {
                unsigned line = noise((x + (y % 7)) / 23, y);
                bump += float(int(line & 31) - 16) * .11f;
                if ((line & 1023) == 0)
                    bump += 11.f;
                float bevel = (light(sharp[i]) - light(sharp[i + w + 1])) / 6.f;
                bump += std::clamp(bevel * .23f, -9.f, 13.f);
                // Rubbed edges and fine machining marks follow the original
                // bevels. Keep brass, wood and painted markings in colour.
                if (!brass && std::abs(p.r - p.b) < 16) {
                    float wear = std::clamp((std::abs(bevel) - 7.f) * .048f, 0.f, 1.f);
                    float l = light(p) / 6.f;
                    float polish = std::clamp((l - 62.f) * .08f, -6.f, 7.f);
                    int scratch = (noise(x / 41, y + x / 29) & 127) < 3 ? 18 : 0;
                    bump += polish + wear * (5.f + scratch) + .018f * grain;
                    p.b = channel(p.b + 3);
                    p.r = channel(p.r - 2);
                }
            }
            if (bake) {
                auto lightmap = bake->sample((x + .5f) / W, (y + .5f) / H);
                float metal =
                    brass ? .89f : std::clamp((85.f - std::abs(p.r - p.b) * 3) / 100.f, .05f, .78f);
                if (glove || fabric || material == Finish::polymer)
                    metal = 0;
                auto reflect = [&](float c) {
                    float base = c * c / (255 * 255);
                    float f0 = .04f * (1 - metal) + base * metal;
                    float fr = f0 + (1 - f0) * .00014f;
                    return channel(255 * std::sqrt(base * lightmap.x + fr * lightmap.y * .058f));
                };
                p = {reflect(p.b), reflect(p.g), reflect(p.r), p.a};
            }
            img[y * W + x] = {channel(p.b + bump), channel(p.g + bump), channel(p.r + bump), p.a};
        }
    }
    fittings(name, img, W, H, scale, finish);
    engrave(name, img, W, H, scale);
    string out = b.substr(0, 128);
    put(out, 12, H);
    put(out, 16, W);
    put(out, 20, W * H);
    put(out, 28, 12u);
    out.reserve(W * H * 4 / 3 + 256);
    while (true) {
        encode(out, img, W, H);
        if (W == 1 && H == 1)
            break;
        int nw = std::max(1, W / 2), nh = std::max(1, H / 2);
        for (int y = 0; y < nh; y++)
            for (int x = 0; x < nw; x++) {
                int i = y * 2 * W + x * 2, j = i + (H > 1 ? W : 0), k = W > 1;
                img[y * nw + x] =
                    blend(blend(img[i], img[i + k], 128), blend(img[j], img[j + k], 128), 128);
            }
        W = nw;
        H = nh;
    }
    return out;
}
} // namespace sights
