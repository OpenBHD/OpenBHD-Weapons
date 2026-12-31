#pragma once
#include "camera.hpp"
#include "../irons.hpp"
#include "../optics.hpp"
#include <array>

enum class Kind { aperture, notch, reflex, combat, scope };
struct Gun {
    unsigned id;
    Kind kind;
    V pivot;
    float zoom;
    float relief;
    V line{};
    float radius = 0;
    bool psg() const { return id == oculars[3].draw(); }
    bool g3() const { return id == irons[3].draw; }
    V axis() const { return line; }
    bool lens() const { return zoom > 0; }
};
// First opaque draw in the weapon depth partition, after mesh refinement.
// Positions use the exported gun's local frame, not a screen-space offset.
inline const Gun *identify(unsigned count) {
    static const auto guns = [] {
        std::array<Gun, std::size(oculars)> result{};
        unsigned i = 0;
        for (auto &o : oculars) {
            Kind kind = o.power == 1 ? Kind::reflex : o.power == 3 ? Kind::combat : Kind::scope;
            result[i++] = {o.draw(),           kind,    {o.x, o.y, o.z}, o.power, o.relief,
                           {o.ax, o.ay, o.az}, o.radius};
        }
        return result;
    }();
    static const auto fixed = [] {
        std::array<Gun, sizeof irons / sizeof(Iron)> result{};
        unsigned i = 0;
        for (auto &g : irons) {
            V rear = V{g.x, g.y, g.z} * .001f;
            V front = V{g.fx, g.fy, g.fz} * .001f;
            result[i++] = {g.draw,
                           g.type == Iron::open || g.type == Iron::slide ? Kind::notch
                                                                         : Kind::aperture,
                           rear,
                           0,
                           g.relief * .001f,
                           front - rear};
        }
        return result;
    }();
    for (auto &gun : fixed)
        if (gun.id == count)
            return &gun;
    for (auto &gun : guns)
        if (gun.id == count)
            return &gun;
    return nullptr;
}
constexpr float tau = 6.283185307f;
inline float sat(float x) { return std::clamp(x, 0.f, 1.f); }
inline float smooth(float x) {
    x = sat(x);
    return x * x * (3 - 2 * x);
}
struct Vertex {
    V p;
    DWORD rgb;
    float u, v;
};
inline DWORD steel(float l) {
    int i = int(std::clamp(l, 4.f, 225.f));
    return D3DCOLOR_XRGB(i, i + 1, i + 2);
}
struct Hardware {
    std::vector<Vertex> batch;
    V origin;
    float scale, roll, yaw, pitch;
    V point(V a) const {
        float c = std::cos(roll), s = std::sin(roll);
        return origin + V{a.x * c - a.y * s + a.z * yaw, a.x * s + a.y * c + a.z * pitch,
                          a.z - a.x * yaw - a.y * pitch} *
                            scale;
    }
    void tri(V a, V b, V c, DWORD tint) {
        for (V p : {a, b, c})
            batch.push_back({point(p), tint, 0, 0});
    }
    void quad(V a, V b, V c, V e, DWORD tint) {
        tri(a, b, c, tint);
        tri(a, c, e, tint);
    }
    void box(V p, V r, float light) {
        V a{r.x, 0, 0}, b{0, r.y, 0}, c{0, 0, r.z};
        quad(p - a - b - c, p + a - b - c, p + a + b - c, p - a + b - c, steel(light));
        quad(p - a + b - c, p + a + b - c, p + a + b + c, p - a + b + c, steel(light + 34));
        quad(p - a - b - c, p - a - b + c, p - a + b + c, p - a + b - c, steel(light + 9));
        quad(p + a - b - c, p + a - b + c, p + a + b + c, p + a + b - c, steel(light * .55f));
        quad(p - a - b - c, p + a - b - c, p + a - b + c, p - a - b + c, steel(light * .42f));
    }
    // A turned part is a profile swept around the bore. Axis 1 is
    // the elevation turret, axis 2 the windage turret.
    void turn(float a, float z, float b, float w, float brightness, V base = {}, int axis = 0,
              int teeth = 0, int steps = 96) {
        auto pos = [=](int i, float radius, float depth) {
            float angle = tau * i / steps;
            if (teeth && (i & 1))
                radius *= .964f;
            float x = std::cos(angle) * radius, y = std::sin(angle) * radius;
            return base + (axis == 1   ? V{x, depth, y}
                           : axis == 2 ? V{depth, y, x}
                                       : V{x, y, depth});
        };
        for (int i = 0; i < steps; i++) {
            float t = tau * (i + .5f) / steps;
            float f = std::sin(t - .48f);
            if (axis == 1)
                f = -std::cos(t + .9f);
            float l = brightness * (.77f + .34f * f + .56f * std::pow(std::max(0.f, f), 18.f));
            if (teeth && (i & 1))
                l *= .44f;
            quad(pos(i, a, z), pos(i + 1, a, z), pos(i + 1, b, w), pos(i, b, w), steel(l));
        }
    }
    void flush(IDirect3DDevice8 *d) {
        if (!batch.empty())
            d->DrawPrimitiveUP(D3DPT_TRIANGLELIST, batch.size() / 3, batch.data(), sizeof(Vertex));
        batch.clear();
    }
};
