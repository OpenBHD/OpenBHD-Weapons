#pragma once
#include "model.hpp"

namespace sights::lighting {
// Bake in the weapon's local coordinates. UV islands shared by mirrored
// parts receive the mean irradiance of all samples using that texel.
inline Vec cross(Vec a, Vec b) {
    return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x};
}
inline float axis(Vec p, int k) { return k == 0 ? p.x : k == 1 ? p.y : p.z; }
struct Face {
    unsigned i, j, k, material;
    Vec center;
};
struct Node {
    Vec lo{1e6f, 1e6f, 1e6f}, hi{-1e6f, -1e6f, -1e6f};
    int begin = 0, end = 0, left = -1, right = -1;
    void add(Vec p) {
        lo = {std::min(lo.x, p.x), std::min(lo.y, p.y), std::min(lo.z, p.z)};
        hi = {std::max(hi.x, p.x), std::max(hi.y, p.y), std::max(hi.z, p.z)};
    }
    bool intersects(Vec p, Vec inv, float limit) const {
        float start = 0;
        for (int k = 0; k < 3; k++) {
            float a = axis(lo - p, k) * axis(inv, k), b = axis(hi - p, k) * axis(inv, k);
            start = std::max(start, std::min(a, b));
            limit = std::min(limit, std::max(a, b));
        }
        return limit >= start;
    }
};
struct Chart {
    static constexpr int N = 256;
    struct Light {
        float diffuse = 0, specular = 0, weight = 0;
    };
    vector<Light> texels = vector<Light>(N * N);
    void paint(const Vertex &a, const Vertex &b, const Vertex &c, Vec A, Vec B, Vec C) {
        float x = a.uv[0] * N, y = a.uv[1] * N, bx = b.uv[0] * N, by = b.uv[1] * N,
              cx = c.uv[0] * N, cy = c.uv[1] * N;
        float den = (bx - x) * (cy - y) - (cx - x) * (by - y);
        if (std::abs(den) < 1.e-5f)
            return;
        int l = std::max(0, int(std::min({x, bx, cx}))),
            r = std::min(N - 1, int(std::max({x, bx, cx})));
        int top = std::max(0, int(std::min({y, by, cy}))),
            bottom = std::min(N - 1, int(std::max({y, by, cy})));
        for (int j = top; j <= bottom; j++)
            for (int i = l; i <= r; i++) {
                float u = ((i + .5f - x) * (cy - y) - (cx - x) * (j + .5f - y)) / den;
                float v = ((bx - x) * (j + .5f - y) - (i + .5f - x) * (by - y)) / den;
                if (u < 0 || v < 0 || u + v > 1)
                    continue;
                Vec val = A * (1 - u - v) + B * u + C * v;
                auto &t = texels[j * N + i];
                t.diffuse += val.x;
                t.specular += val.y;
                t.weight++;
            }
    }
    Vec read(int i, int j) const {
        auto t = texels[std::clamp(j, 0, N - 1) * N + std::clamp(i, 0, N - 1)];
        return t.weight > 0 ? Vec{t.diffuse / t.weight, t.specular / t.weight, 0} : Vec{1, 0, 0};
    }
    Vec sample(float u, float v) const {
        float x = u * N - .5f, y = v * N - .5f;
        int i = int(std::floor(x)), j = int(std::floor(y));
        float a = x - i, b = y - j;
        return (read(i, j) * (1 - a) + read(i + 1, j) * a) * (1 - b) +
               (read(i, j + 1) * (1 - a) + read(i + 1, j + 1) * a) * b;
    }
};
using Maps = std::map<string, Chart>;
struct Baker {
    vector<Vertex> points;
    vector<Face> faces;
    vector<Node> tree;
    int build(int start, int end) {
        int index = int(tree.size());
        tree.emplace_back();
        Node n;
        n.begin = start;
        n.end = end;
        for (int i = start; i < end; i++) {
            auto f = faces[i];
            for (auto id : {f.i, f.j, f.k})
                n.add(points[id].p);
        }
        if (end - start > 6) {
            Vec size = n.hi - n.lo;
            int k = size.y > size.x ? 1 : 0;
            if (size.z > axis(size, k))
                k = 2;
            int mid = (start + end) / 2;
            std::nth_element(faces.begin() + start, faces.begin() + mid, faces.begin() + end,
                             [k](const Face &a, const Face &b) {
                                 return axis(a.center, k) < axis(b.center, k);
                             });
            n.left = build(start, mid);
            n.right = build(mid, end);
        }
        tree[index] = n;
        return index;
    }
    void trace(int i, Vec p, Vec d, Vec inv, float &closest, Vec &normal) const {
        auto &n = tree[i];
        if (!n.intersects(p, inv, closest))
            return;
        if (n.left >= 0) {
            trace(n.left, p, d, inv, closest, normal);
            trace(n.right, p, d, inv, closest, normal);
            return;
        }
        for (int k = n.begin; k < n.end; k++) {
            auto &f = faces[k];
            Vec a = points[f.i].p, e = points[f.j].p - a, h = points[f.k].p - a;
            Vec q = cross(d, h);
            float det = e.dot(q);
            if (std::abs(det) < 1e-10f)
                continue;
            Vec s = p - a;
            float u = s.dot(q) / det;
            if (u < 0 || u > 1)
                continue;
            Vec r = cross(s, e);
            float v = d.dot(r) / det;
            if (v < 0 || v + u > 1)
                continue;
            float t = h.dot(r) / det;
            if (t < .00008f || t >= closest)
                continue;
            closest = t;
            normal = cross(e, h).normal() * (det > 0 ? 1.f : -1.f);
        }
    }
    static Vec hemisphere(Vec n, float u, float phase) {
        Vec tangent = cross(n, std::abs(n.x) < .8f ? Vec{1, 0, 0} : Vec{0, 1, 0}).normal();
        return n * std::sqrt(1 - u) +
               (tangent * std::cos(phase) + cross(n, tangent) * std::sin(phase)) * std::sqrt(u);
    }
    static float inverse(float x) { return std::abs(x) < 1.e-8f ? std::copysign(1.e8f, x) : 1 / x; }
    Vec shade(Vertex v) const {
        Vec normal = v.n.normal();
        if (normal.dot(normal) < .9f)
            return {1, 0, 0};
        constexpr int rays = 12;
        float radiance = 0;
        // Cosine weighted diffuse paths. A neutral parkerized surface
        // reflects 19 percent at each secondary hit.
        for (int i = 0; i < rays; i++) {
            Vec p = v.p, n = normal;
            float throughput = 1;
            for (int bounce = 0; bounce < 3; bounce++) {
                Vec d = hemisphere(n, ((i * 5 + bounce * 7) % rays + .5f) / rays,
                                   2.39996323f * i + 1.73f * bounce);
                p = p + n * .00036f;
                float t = 3.f;
                Vec hit{};
                trace(0, p, d, {inverse(d.x), inverse(d.y), inverse(d.z)}, t, hit);
                if (t == 3.f) {
                    radiance += throughput * (1 - .32f * d.z);
                    break;
                }
                throughput *= .19f;
                p = p + d * t;
                n = hit;
            }
        }
        // GGX distribution and Smith masking for a broad workshop key.
        Vec l = Vec{-.42f, .32f, -.85f}.normal(), view = Vec{-1, 0, -.2f}.normal(),
            h = (view + l).normal();
        float nl = std::max(0.f, normal.dot(l)), nv = std::max(0.f, normal.dot(view));
        float nh = std::max(0.f, normal.dot(h)), rough = .56f, k = (rough + 1) * (rough + 1) / 8;
        float a2 = rough * rough * rough * rough, b = nh * nh * (a2 - 1) + 1;
        float D = a2 / (3.14159265f * b * b);
        float mask = nl / (nl * (1 - k) + k);
        float spec = D * mask / (4 * (nv * (1 - k) + k));
        float light = radiance / rays;
        return {.44f + .56f * light, std::min(.65f, spec) * light, 0};
    }
    void bake(const string &b, Maps &maps) {
        size_t p = 236 + 48 * u(b, 176);
        p += 4 + 60 * u(b, p);
        p += 136 + u(b, p + 4);
        for (unsigned i = 0; i < u(b, 136); i++, p += 44)
            points.push_back(get<Vertex>(b, p));
        size_t m = p + 136 + 12 * u(b, p + 24), s = m + 72 * u(b, p + 16), t = s;
        for (; m < s; m += 72)
            t += 32 * u(b, m + 4);
        unsigned count = 0;
        for (; s < t; s += 32)
            count += u(b, s + 4) + u(b, s + 12);
        for (unsigned j = 0; j < count; j++) {
            unsigned mat = u(b, t), base = u(b, t + 16), length = u(b, t + 8);
            require(length % 3 == 0 && !u(b, t + 12));
            t += 40;
            for (unsigned k = 0; k < length; k += 3, t += 6) {
                unsigned a = base + get<uint16_t>(b, t), c = base + get<uint16_t>(b, t + 2),
                         d = base + get<uint16_t>(b, t + 4);
                require(std::max({a, c, d}) < points.size());
                faces.push_back(
                    {a, c, d, mat, (points[a].p + points[c].p + points[d].p) * (1.f / 3)});
            }
        }
        // Strips index this LOD's material table, not the list of texture
        // files in the model header. CAR-15 materials 0 and 1 share the
        // receiver sheet, while material 2 is the separate scope sheet.
        vector<string> names;
        size_t materials = u(b, p + 8);
        require(t <= b.size() && materials <= (b.size() - t) / 152);
        for (size_t i = 0; i < materials; ++i) {
            auto name = b.substr(t + i * 152, 16);
            for (char &c : name)
                c = char(std::tolower(static_cast<unsigned char>(c)));
            auto pos = name.find(".tga");
            names.push_back(pos == string::npos ? "" : name.substr(0, pos) + ".dds");
        }
        build(0, int(faces.size()));
        vector<Vec> light;
        for (auto &v : points)
            light.push_back(shade(v));
        for (auto &f : faces)
            if (f.material < names.size() && !names[f.material].empty())
                maps[names[f.material]].paint(points[f.i], points[f.j], points[f.k], light[f.i],
                                              light[f.j], light[f.k]);
    }
};
} // namespace sights::lighting
