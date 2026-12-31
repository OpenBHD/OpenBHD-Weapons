#pragma once
#include <windows.h>
#include "bhd_scope.h"
#include <d3d8.h>
#include <algorithm>
#include <cmath>
#include <vector>

struct V {
    float x, y, z;
    V operator+(V b) const { return {x + b.x, y + b.y, z + b.z}; }
    V operator-(V b) const { return {x - b.x, y - b.y, z - b.z}; }
    V operator*(float k) const { return {x * k, y * k, z * k}; }
};
inline D3DMATRIX identity() {
    D3DMATRIX a{};
    a._11 = a._22 = a._33 = a._44 = 1;
    return a;
}
inline V transform(V p, const D3DMATRIX &m) {
    return {p.x * m._11 + p.y * m._21 + p.z * m._31 + m._41,
            p.x * m._12 + p.y * m._22 + p.z * m._32 + m._42,
            p.x * m._13 + p.y * m._23 + p.z * m._33 + m._43};
}
inline D3DMATRIX product(const D3DMATRIX &a, const D3DMATRIX &b) {
    D3DMATRIX m{};
    for (int i = 0; i < 4; i++)
        for (int j = 0; j < 4; j++)
            for (int k = 0; k < 4; k++)
                m.m[i][j] += a.m[i][k] * b.m[k][j];
    return m;
}
template <class T> void drop(T *&p) {
    if (p)
        p->Release();
    p = nullptr;
}
// DXVK uses odd handles for programmable shaders. WineD3D uses high handles.
// A fixed function vertex format always leaves the reserved low bit clear.
inline bool programmable(DWORD shader) { return (shader & D3DFVF_RESERVED0) || shader > 0xffff; }

inline float viewScale(float y) { return y > 1.59f ? 1.59f / y : 1.f; }
struct Camera {
    IDirect3DTexture8 *image = nullptr;
    IDirect3DSurface8 *surface = nullptr, *depth = nullptr, *back = nullptr, *z = nullptr;
    UINT width = 0, height = 0, size = 0;
    float zoom = 0;
    float texel(float coord, float zEye, float projection) const {
        return std::clamp(size * (.5f + coord * projection / (1.28f * zEye)), .5f, size - .5f);
    }
    bool active() const { return back != nullptr; }
    void release() {
        drop(back);
        drop(z);
        drop(surface);
        drop(depth);
        drop(image);
    }
    // Two disjoint viewports share one render target. Submit each world draw
    // twice before the game can discard its dynamic vertices or indices.
    void begin(IDirect3DDevice8 *d, float magnification, D3DCOLOR color) {
        if (active())
            return;
        D3DSURFACE_DESC b{}, v{};
        if (FAILED(d->GetRenderTarget(&back)) || FAILED(d->GetDepthStencilSurface(&z)) || !back ||
            !z || FAILED(back->GetDesc(&b)) || FAILED(z->GetDesc(&v))) {
            release();
            return;
        }
        if (!image) {
            width = b.Width;
            height = b.Height;
            size = bhdLensSize(height);
            if (FAILED(d->CreateTexture(width + size, height, 1, D3DUSAGE_RENDERTARGET, b.Format,
                                        D3DPOOL_DEFAULT, &image)) ||
                FAILED(image->GetSurfaceLevel(0, &surface)) ||
                FAILED(d->CreateDepthStencilSurface(width + size, height, v.Format,
                                                    D3DMULTISAMPLE_NONE, &depth))) {
                release();
                return;
            }
        }
        D3DVIEWPORT8 old{};
        d->GetViewport(&old);
        if (FAILED(d->SetRenderTarget(surface, depth))) {
            release();
            return;
        }
        D3DVIEWPORT8 full{0, 0, width + size, height, 0, 1};
        d->SetViewport(&full);
        d->Clear(0, nullptr, D3DCLEAR_TARGET | D3DCLEAR_ZBUFFER, color, 1, 0);
        d->SetViewport(&old);
        zoom = magnification;
    }
    template <class Fn>
    void second(IDirect3DDevice8 *d, DWORD shader, const D3DVIEWPORT8 &vp, const D3DMATRIX &p,
                Fn &issue) {
        D3DVIEWPORT8 local{width, 0, size, size, vp.MinZ, vp.MaxZ};
        if (FAILED(d->SetViewport(&local)))
            return;
        const float sy = zoom / .64f, sx = sy * vp.Width / vp.Height;
        if (programmable(shader)) {
            float rows[8]{}, scaled[8]{};
            if (SUCCEEDED(d->GetVertexShaderConstant(0, rows, 2))) {
                for (int i = 0; i < 8; i++)
                    scaled[i] = rows[i] * (i < 4 ? sx : sy);
                d->SetVertexShaderConstant(0, scaled, 2);
                issue();
                d->SetVertexShaderConstant(0, rows, 2);
            }
        } else {
            auto lens = p;
            lens._11 *= sx;
            lens._22 *= sy;
            d->SetTransform(D3DTS_PROJECTION, &lens);
            issue();
            d->SetTransform(D3DTS_PROJECTION, &p);
        }
        d->SetViewport(&vp);
    }
    void finish(IDirect3DDevice8 *d) {
        if (!active())
            return;
        D3DVIEWPORT8 old{};
        d->GetViewport(&old);
        d->SetRenderTarget(back, z);
        d->SetViewport(&old);
        RECT rect{0, 0, LONG(width), LONG(height)};
        POINT dst{0, 0};
        d->CopyRects(surface, &rect, 1, back, &dst);
        drop(back);
        drop(z);
    }
};
