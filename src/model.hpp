#pragma once
#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <cstring>
#include <map>
#include <string>
#include <vector>
#include "irons.hpp"
#include "optics.hpp"

namespace sights {
using std::string;
using std::vector;
inline void require(bool ok) {
    if (!ok)
        throw std::wstring(L"Unsupported weapon data. Use the original Team Sabre archives.");
}
template <class T> T get(const string &b, size_t off) {
    require(off <= b.size() && sizeof(T) <= b.size() - off);
    T x;
    memcpy(&x, b.data() + off, sizeof x);
    return x;
}
template <class T> void put(string &b, size_t off, T x) {
    require(off <= b.size() && sizeof(T) <= b.size() - off);
    memcpy(b.data() + off, &x, sizeof x);
}
inline unsigned u(const string &b, size_t p) { return get<uint32_t>(b, p); }
struct Vec {
    float x, y, z;
    Vec operator+(Vec q) const { return {x + q.x, y + q.y, z + q.z}; }
    Vec operator-(Vec q) const { return {x - q.x, y - q.y, z - q.z}; }
    Vec operator*(float f) const { return {x * f, y * f, z * f}; }
    float dot(Vec v) const { return x * v.x + y * v.y + z * v.z; }
    Vec normal() const { return *this * (1.f / std::sqrt(std::max(dot(*this), 1.e-15f))); }
};
struct Vertex {
    Vec p, n;
    uint32_t color;
    float uv[4];
};
static_assert(sizeof(Vertex) == 44);
struct Basis {
    Vec s, t;
};
#include "detail.hpp"
#include "forge.hpp"
#include "crown.hpp"
inline string model(const string &b, const string &name = "") {
    bool scene = !name.empty() && name.find("_1st.3di") == string::npos &&
                 name.find("_3rd.3di") == string::npos;
    const Iron *iron = nullptr;
    for (auto &g : irons)
        if (name == g.file)
            iron = &g;
    require(b.substr(0, 4) == "GPM\x02" && u(b, 28) <= 8 && u(b, 136) < 60000);
    size_t p = 236 + 48ull * u(b, 176);
    p += 4 + 60ull * u(b, p);
    p += 136 + u(b, p + 4);
    const unsigned count = u(b, 136);
    size_t r = p + 44 * count, tail = r;
    for (unsigned j = 0; j < u(b, 28); ++j)
        tail += 136 + u(b, tail);
    require(tail <= b.size());
    bool tangent = b.size() - tail >= count * 24;
    size_t basis = b.size() - (tangent ? count * 24 : 0);
    string verts = b.substr(p, count * 44), frames = b.substr(basis);
    // Blend bevel lighting across soft UV splits on the gun, retaining
    // separate normals where two receiver flats meet at a sharp corner.
    if (!scene) {
        std::map<std::array<float, 3>, Vec> shared;
        for (unsigned i = 0; i < count; i++) {
            auto v = get<Vertex>(verts, i * 44);
            auto &normal = shared[{v.p.x, v.p.y, v.p.z}];
            normal = normal + v.n;
        }
        for (unsigned i = 0; i < count; i++) {
            auto v = get<Vertex>(verts, i * 44);
            auto normal = shared.at({v.p.x, v.p.y, v.p.z}).normal();
            if (v.n.dot(normal) > .88f)
                put(verts, i * 44 + 12, (normal + v.n).normal());
        }
    }
    auto vert = [&](unsigned i) {
        require(i < count);
        return get<Vertex>(b, p + i * 44);
    };
    size_t m = r + 136 + 12ull * u(b, r + 24), sm = m + 72ull * u(b, r + 16), s = sm;
    for (; m < sm; m += 72)
        s += 32ull * u(b, m + 4);
    unsigned strips = 0;
    for (; sm < s; sm += 32)
        strips += u(b, sm + 4) + u(b, sm + 12);
    require(strips <= 256 && s <= tail);
    string lod = b.substr(r, s - r);
    for (unsigned h = 0; h < strips; h++) {
        unsigned start = u(b, s + 16), length = u(b, s + 8);
        bool strip = u(b, s + 12) != 0;
        require(length <= 65535 && start < count);
        string header = b.substr(s, 40);
        s += 40;
        vector<uint16_t> indices;
        std::map<std::pair<unsigned, unsigned>, int> edges;
        auto mid = [&](unsigned i, unsigned j) {
            if (i > j)
                std::swap(i, j);
            auto key = std::make_pair(i, j);
            auto found = edges.find(key);
            if (found != edges.end())
                return found->second;
            auto a = vert(i + start), c = vert(j + start);
            Vec d = c.p - a.p;
            float align = a.n.dot(c.n), l = d.dot(d);
            // Project the chord midpoint onto the two tangent planes. Avoid
            // beveling flat rails, seams, axial edges and long thin triangles.
            float da = d.dot(a.n), dc = d.dot(c.n);
            if (verts.size() / 44 >= 65520 || (scene && (l > .2f || length > 18000)))
                return -1;
            if (align < 0.35f || align > 0.998f || da * dc >= 0 || l < 1e-10f ||
                (da + dc) * (da + dc) > 0.025f * l || da * da < 0.006f * l)
                return -1;
            Vertex v = a;
            Vec lift = (c.n * dc - a.n * da) * 0.125f;
            if (lift.dot(lift) > 0.00000225f)
                lift = lift.normal() * 0.0015f;
            v.p = (a.p + c.p) * 0.5f + lift;
            v.n = (a.n + c.n).normal();
            for (int k = 0; k < 4; k++)
                v.uv[k] = (a.uv[k] + c.uv[k]) * 0.5f;
            if (tangent) {
                auto x = get<Basis>(b, basis + 24 * (i + start)),
                     y = get<Basis>(b, basis + 24 * (j + start));
                Basis z{(x.s + y.s).normal(), (x.t + y.t).normal()};
                frames.append((char *)&z, 24);
            }
            int index = int(verts.size() / 44) - int(start);
            require(index >= 0 && index < 65535);
            verts.append((char *)&v, 44);
            return edges[key] = index;
        };
        Detail extra{verts, frames, indices, start, tangent, vert(start)};
        auto emit = [&](int a, int c, int d) {
            indices.insert(indices.end(), {uint16_t(a), uint16_t(c), uint16_t(d)});
        };
        for (unsigned k = 2; k < length; k += strip ? 1 : 3) {
            int a = get<uint16_t>(b, s + 2 * k - 4), c = get<uint16_t>(b, s + 2 * k - 2),
                d = get<uint16_t>(b, s + 2 * k);
            if (strip && (k & 1))
                std::swap(a, c);
            if (a == c || a == d || c == d)
                continue;
            int x = mid(a, c), y = mid(c, d), z = mid(d, a);
            if (x < 0 && y < 0 && z < 0) {
                emit(a, c, d);
                continue;
            }
            if (x >= 0 && y >= 0 && z >= 0) {
                emit(a, x, z);
                emit(c, y, x);
                emit(d, z, y);
                emit(x, y, z);
                continue;
            }
            // Rotate so the split edge is first and the last edge is whole.
            while (x < 0 || z >= 0) {
                std::swap(a, c);
                std::swap(c, d);
                std::swap(x, y);
                std::swap(y, z);
            }
            emit(a, x, d);
            if (y < 0)
                emit(x, c, d);
            else {
                emit(x, c, y);
                emit(x, y, d);
            }
        }
        // Split each half of a curved edge once more on the near gun.
        // Both neighboring faces reuse the same quarter points. Flat
        // panels and moving parts retain their original silhouette.
        if (!scene && name.find("_1st.3di") != string::npos && !edges.empty()) {
            std::map<std::pair<int, int>, int> quarters;
            for (auto &entry : edges) {
                int midIndex = entry.second;
                for (int end : {int(entry.first.first), int(entry.first.second)}) {
                    Vertex a = get<Vertex>(verts, 44ull * (start + end));
                    Vertex m = get<Vertex>(verts, 44ull * (start + midIndex));
                    Vec diff = m.p - a.p;
                    if (diff.dot(diff) < .000004f)
                        continue;
                    Vec move = (m.n * diff.dot(m.n) - a.n * diff.dot(a.n)) * .125f;
                    if (move.dot(move) > .00000016f)
                        move = move.normal() * .0004f;
                    Vertex v = a;
                    v.p = (a.p + m.p) * .5f + move;
                    v.n = (a.n + m.n).normal();
                    for (int k = 0; k < 4; k++)
                        v.uv[k] = (a.uv[k] + m.uv[k]) * .5f;
                    require(verts.size() / 44 < 65520);
                    quarters[{end, midIndex}] = int(verts.size() / 44 - start);
                    verts.append((char *)&v, 44);
                    if (tangent) {
                        auto x = get<Basis>(frames, 24ull * (start + end)),
                             y = get<Basis>(frames, 24ull * (start + midIndex));
                        Basis z{(x.s + y.s).normal(), (x.t + y.t).normal()};
                        frames.append((char *)&z, 24);
                    }
                }
            }
            auto coarse = std::move(indices);
            indices.clear();
            auto split = [&](auto &&self, int a, int b, int c) -> void {
                for (int i = 0; i < 3; ++i) {
                    auto q = quarters.find(std::minmax(a, b));
                    if (q != quarters.end()) {
                        self(self, a, q->second, c);
                        self(self, q->second, b, c);
                        return;
                    }
                    std::swap(a, b);
                    std::swap(b, c);
                }
                emit(a, b, c);
            };
            for (size_t i = 0; i < coarse.size(); i += 3)
                split(split, coarse[i], coarse[i + 1], coarse[i + 2]);
        }
        require(indices.size() <= 65535 && !indices.empty());
        if (iron && (h == iron->rearPart || h == iron->frontPart)) {
            IronMesh mesh{*iron, extra};
            for (auto id : indices) {
                size_t at = 44ull * (start + id);
                put(verts, at, mesh.seat(get<Vec>(verts, at), h));
            }
            mesh.build(h);
        }
        require(indices.size() <= 65535);
        if (!scene && !h)
            for (auto &crown : crowns)
                if (name == crown.name)
                    crown.build(extra);
        require(indices.size() <= 65535);
        for (const auto &optic : oculars) {
            if (name != optic.name)
                continue;
            if (!h && optic.power == 1)
                rearLeaf(extra, optic);
            if (h == optic.strip)
                retainingRing(extra, optic);
            if (!h)
                require(indices.size() == 3 * optic.draw());
        }
        if (iron && !h)
            require(indices.size() == 3 * iron->draw);
        put(header, 8, unsigned(indices.size()));
        put(header, 12, 0u);
        put(header, 20, unsigned(*std::max_element(indices.begin(), indices.end())));
        lod += header;
        lod.append((const char *)indices.data(), indices.size() * 2);
        s += 2 * length;
    }
    size_t end = r + 136 + u(b, r);
    require(s <= end && end <= basis);
    lod += b.substr(s, end - s);
    put(lod, 0, unsigned(lod.size() - 136));
    string out = b.substr(0, p) + verts + lod + b.substr(end, basis - end) + frames;
    put(out, 136, unsigned(verts.size() / 44));
    if (scene)
        for (unsigned i = 0; i + 1 < u(b, 28) && i < 3; i++) {
            unsigned distance = u(b, 32 + 4 * i);
            if (distance < 0x40000000)
                put(out, 32 + 4 * i, distance + distance / 3);
        }
    return out;
}
using Quat = std::array<float, 4>;
inline string animation(const string &b, const string &name = "") {
    string out = b;
    const size_t frames = u(b, 60), bones = u(b, 20);
    require(u(b, 0) == 1 && u(b, 4) == 80 && frames == size_t(u(b, 12)) + 1 && frames <= 200 &&
            bones <= 64);
    size_t translation = u(b, 24) + 100 * bones;
    require(translation + 12 * (frames + 1) * bones == b.size() &&
            u(b, 64) + frames * 24 == u(b, 24));
    // Ease into the grasp and settle on return. Positions are frame-major,
    // rotations bone-major. Leave the trailing bind translations intact.
    for (unsigned j = 0; j < bones; j++) {
        size_t off = u(b, 88 + 12 * j);
        require(u(b, 80 + 12 * j) == frames && off + 16 * frames <= u(b, 24));
        for (unsigned i = 1; i + 1 < frames; i++) {
            float t = float(i) / (frames - 1);
            float delta = frames <= 4
                              ? (i == 1 ? -0.09f : 0.14f)
                              : -std::min(1.4f, frames * 0.026f) * std::sin(12.5663706f * t);
            int k = int(i + delta);
            require(k >= 0 && k + 1 < int(frames));
            auto a = get<Quat>(b, off + 16 * k), c = get<Quat>(b, off + 16 * (k + 1));
            float dot = 0, l = 0;
            for (int q = 0; q < 4; q++)
                dot += a[q] * c[q];
            float w = i + delta - k;
            for (int q = 0; q < 4; q++) {
                a[q] = a[q] * (1 - w) + c[q] * (dot < 0 ? -w : w);
                l += a[q] * a[q];
            }
            require(l > 0.45f && l < 1.01f);
            for (auto &v : a)
                v /= std::sqrt(l);
            put(out, off + 16 * i, a);
            auto resample = [&](size_t base, size_t stride) {
                auto left = get<Vec>(b, base + k * stride),
                     right = get<Vec>(b, base + (k + 1) * stride);
                put(out, base + i * stride, left * (1 - w) + right * w);
            };
            resample(translation + 12 * j, 12 * bones);
            if (j == 0) {
                resample(u(b, 64), 24);
                resample(u(b, 64) + 12, 24);
            }
        }
    }
    // All parts move on the same shot frame, including the off hand.
    // Retain the slide, belt and bolt travel from the mechanical tracks.
    struct Response {
        const char *clip;
        float setback, rise, roll;
    };
    constexpr Response responses[] = {{"m9_1f.bad", 13, 6, 1.5f},  {"colt_1f.bad", 16, 8, 2},
                                      {"mp5_1f.bad", 6, 2, .6f},   {"g36_1f.bad", 7, 2, .65f},
                                      {"g3_1f.bad", 12, 4, 1.2f},  {"psg1_1f.bad", 10, 3, .8f},
                                      {"m249_1f.bad", 8, 2, .75f}, {"b50_1f.bad", 15, 4, 1.4f}};
    for (auto kick : responses)
        if (name == kick.clip) {
            require(frames == 3 || frames == 4);
            for (unsigned i = 1; i + 1 < frames; i++) {
                float load = i == 1 ? 1.f : .23f;
                Vec shift = Vec{-kick.setback, kick.roll, -kick.rise} * (load * .001f);
                auto pos = translation + 12 * bones * i;
                put(out, pos, get<Vec>(b, pos) + shift);
                // Shift both frame bounds with the root.
                for (int k : {0, 12}) {
                    auto at = size_t(u(b, 64)) + 24 * i + k;
                    put(out, at, get<Vec>(b, at) + shift);
                }
            }
        }
    return out;
}
} // namespace sights
