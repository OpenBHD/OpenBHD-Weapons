#include "sights.hpp"
#include <cstring>

struct Device final : IDirect3DDevice8 {
    IDirect3DDevice8 *d;
    volatile LONG references = 1;
    Camera camera;
    DWORD savedState = 0;
    Hardware mesh;
    const Gun *gun = nullptr;
    bool found = false, painted = false, mainView = false;
    float progress = 0, amount = 0, angle = 0;
    ULONGLONG last = 0, rest = 0;
    D3DMATRIX move = identity(), gunProj{};
    V eye{}, baseline{};
    HWND window = nullptr;
    Device(IDirect3DDevice8 *x) : d(x) {
        D3DDEVICE_CREATION_PARAMETERS p{};
        if (SUCCEEDED(d->GetCreationParameters(&p)))
            window = p.hFocusWindow;
    }
    void reset() {
        camera.finish(d);
        camera.release();
        if (savedState)
            d->DeleteStateBlock(savedState);
        savedState = 0;
        gun = nullptr;
        progress = 0;
        amount = 0;
    }
    void present() {
        camera.finish(d);
        if (!found) {
            gun = nullptr;
            amount = progress = 0;
            baseline = {};
        }
        mainView = found = painted = false;
    }
    void clear(DWORD flags, D3DCOLOR color) {
        if ((flags & 3) != 3)
            return;
        D3DVIEWPORT8 v{};
        d->GetViewport(&v);
        if (v.Width < 500 || v.Height < 360)
            return;
        mainView = true;
        if (gun && gun->lens() && amount > .54f)
            camera.begin(d, gun->zoom, color);
    }
    void pose(unsigned count, const D3DMATRIX &proj) {
        found = true;
        auto now = GetTickCount64();
        float dt = std::min(.075f, float(now - last) * .001f);
        last = now;
        auto current = identify(count);
        if (current != gun) {
            gun = current;
            progress = amount = 0;
            baseline = {};
        }
        if (!gun)
            return;
        bool focus = GetForegroundWindow() == window ||
                     GetAncestor(window, GA_ROOT) == GetForegroundWindow();
        auto held = [](int button) { return (GetAsyncKeyState(button) & 0x8000) != 0; };
        if (focus && held('R'))
            rest = now + 1550;
        bool aiming = focus && (held(VK_RBUTTON) || held(VK_XBUTTON1)) && now >= rest;
        // Heavier receivers take longer to shoulder. Easing is time based.
        float raise = gun->kind == Kind::notch ? 5.2f : gun->kind == Kind::scope ? 3.1f : 4.35f;
        if (gun->id == irons[4].draw || gun->id == irons[5].draw || gun->id == irons[6].draw)
            raise = 3.15f;
        progress = sat(progress + dt * (aiming ? raise : -raise * 1.24f));
        amount = smooth(progress);
        if (!amount)
            return;
        D3DMATRIX w, v;
        d->GetTransform(D3DTS_WORLD, &w);
        d->GetTransform(D3DTS_VIEW, &v);
        D3DMATRIX m = product(w, v);
        DWORD shader = 0;
        d->GetVertexShader(&shader);
        if (programmable(shader)) {
            float rows[4][4]{};
            d->GetVertexShaderConstant(0, rows, 4);
            for (int j = 0; j < 4; j++) {
                m.m[j][0] = rows[0][j] / proj._11;
                m.m[j][1] = rows[1][j] / proj._22;
                m.m[j][2] = rows[3][j];
            }
        }
        V pivot = transform(gun->pivot, m);
        // The PSG-1 eyecup sits behind the near plane at hip level.
        if (pivot.z < (gun->psg() ? -.22f : .015f) || pivot.z > 1 || std::abs(pivot.x) > .4f ||
            std::abs(pivot.y) > .45f) {
            progress = amount = 0;
            return;
        }
        // Follow fast animation changes (bolt travel, recoil) independently
        // of the much slower idle sway in the hip pose.
        if (progress <= dt * 4.5f || !baseline.z)
            baseline = pivot;
        baseline = baseline + (pivot - baseline) * (1.f - std::exp(-8.f * dt));
        V kick = pivot - baseline;
        gunProj = proj;
        // Shoulder arc, small roll halfway through the lift, then eye relief.
        float arc = 4 * amount * (1 - amount);
        angle = -.116f * arc;
        float t = float(now % 100000) * .001f;
        float drift = gun->lens() ? .00027f : 0.f;
        V target{drift * std::sin(2.7f * t), drift * .7f * std::sin(3.8f * t), gun->relief};
        // Retain high-frequency movement from the actual firing animation.
        target.y += std::clamp(kick.y * .48f, -.0035f, .0045f);
        target.x += std::clamp(kick.x * .22f, -.0018f, .0018f);
        target.z += std::clamp(kick.z * .58f, -.008f, .008f);
        eye = pivot * (1 - amount) + target * amount + V{.012f * arc, -.009f * arc, .025f * arc};
        move = identity();
        // Rotate the measured rear-to-front sight vector onto the camera ray.
        // The slide in both pistol meshes is angled relative to local X.
        V ray = transform(gun->pivot + gun->axis(), m) - pivot;
        float yaw = -std::atan2(ray.x, ray.z) * amount;
        float pitch = std::atan2(ray.y, std::hypot(ray.x, ray.z)) * amount;
        if (ray.z <= 0)
            yaw = pitch = 0;
        auto y = identity(), x = identity(), r = identity();
        y._11 = y._33 = std::cos(yaw);
        y._31 = std::sin(yaw);
        y._13 = -y._31;
        x._22 = x._33 = std::cos(pitch);
        x._23 = std::sin(pitch);
        x._32 = -x._23;
        r._11 = r._22 = std::cos(angle);
        r._12 = std::sin(angle);
        r._21 = -r._12;
        move = product(product(y, x), r);
        auto delta = eye - transform(pivot, move);
        move._41 = delta.x;
        move._42 = delta.y;
        move._43 = delta.z;
        // The game keeps horizontal FOV fixed on ultrawide displays.
        float correction = 1.f + amount * (viewScale(proj._22) - 1.f);
        // Narrow the viewmodel FOV around the actual eyepiece. This
        // changes the projection of hands and gun together. World FOV stays fixed.
        if (gun->lens()) {
            float field = gun->kind == Kind::reflex   ? .167f
                          : gun->kind == Kind::combat ? .255f
                          : gun->psg()                ? .232f
                                                      : .31f;
            float factor = field * gun->relief / gun->radius;
            correction *= 1 + (factor - 1) * smooth(sat((amount - .28f) / .72f));
        }
        for (auto &row : move.m) {
            row[0] *= correction;
            row[1] *= correction;
        }
        gunProj._11 *= correction;
        gunProj._22 *= correction;
    }
    template <class F> HRESULT carry(const D3DMATRIX &p, DWORD shader, F &fn) {
        D3DMATRIX v;
        d->GetTransform(D3DTS_VIEW, &v);
        // The original 5 cm near plane can cut through the receiver and
        // stock during the shoulder arc. Apply the same depth correction
        // to every viewmodel part, including the hands and mount.
        float nearShift = gun->g3() || gun->lens() ? -.78f * amount * p._43 : 0.f;
        if (nearShift && !programmable(shader)) {
            auto close = p;
            close._43 += nearShift;
            d->SetTransform(D3DTS_PROJECTION, &close);
        }
        auto next = product(v, move);
        d->SetTransform(D3DTS_VIEW, &next);
        float rows[4][4]{}, newRows[4][4]{};
        if (programmable(shader)) {
            d->GetVertexShaderConstant(0, rows, 4);
            for (int i = 0; i < 4; i++) {
                auto point = transform({rows[0][i] / p._11, rows[1][i] / p._22, rows[3][i]}, move);
                if (i != 3)
                    point = point - V{move._41, move._42, move._43};
                newRows[0][i] = point.x * p._11;
                newRows[1][i] = point.y * p._22;
                newRows[2][i] = rows[2][i] + p._33 * (point.z - rows[3][i]);
                newRows[3][i] = point.z;
            }
            newRows[2][3] += nearShift;
            d->SetVertexShaderConstant(0, newRows, 4);
        }
        auto hr = fn();
        if (programmable(shader))
            d->SetVertexShaderConstant(0, rows, 4);
        if (nearShift && !programmable(shader))
            d->SetTransform(D3DTS_PROJECTION, &p);
        d->SetTransform(D3DTS_VIEW, &v);
        return hr;
    }
    void optic() {
        painted = true;
        bool live = camera.active();
        camera.finish(d);
        if (!gun || !gun->lens() || amount < .74f || !found || !live || eye.z <= .01f)
            return;
        if (savedState) {
            if (FAILED(d->CaptureStateBlock(savedState)))
                return;
        } else if (FAILED(d->CreateStateBlock(D3DSBT_ALL, &savedState)))
            return;
        IDirect3DVertexBuffer8 *vb = nullptr;
        UINT stride = 0;
        d->GetStreamSource(0, &vb, &stride);
        auto set = [&](D3DRENDERSTATETYPE type, DWORD value) { d->SetRenderState(type, value); };
        auto stage = [&](D3DTEXTURESTAGESTATETYPE type, DWORD value) {
            d->SetTextureStageState(0, type, value);
        };
        auto id = identity();
        auto p = gunProj;
        p._33 = 1.0001f;
        p._43 = -.009f;
        d->SetTransform(D3DTS_VIEW, &id);
        d->SetTransform(D3DTS_WORLD, &id);
        d->SetTransform(D3DTS_PROJECTION, &p);
        d->SetVertexShader(D3DFVF_XYZ | D3DFVF_DIFFUSE | D3DFVF_TEX1);
        d->SetPixelShader(0);
        set(D3DRS_LIGHTING, 0);
        set(D3DRS_FOGENABLE, 0);
        set(D3DRS_ALPHATESTENABLE, 0);
        set(D3DRS_ALPHABLENDENABLE, 0);
        set(D3DRS_ZENABLE, 0);
        set(D3DRS_ZWRITEENABLE, 0);
        set(D3DRS_ZFUNC, D3DCMP_LESSEQUAL);
        set(D3DRS_CULLMODE, D3DCULL_NONE);
        set(D3DRS_STENCILENABLE, 0);
        set(D3DRS_CLIPPLANEENABLE, 0);
        set(D3DRS_COLORWRITEENABLE, 15);

        d->SetTextureStageState(1, D3DTSS_COLOROP, D3DTOP_DISABLE);
        stage(D3DTSS_TEXCOORDINDEX, 0);
        stage(D3DTSS_TEXTURETRANSFORMFLAGS, D3DTTFF_DISABLE);
        stage(D3DTSS_COLOROP, D3DTOP_SELECTARG1);
        stage(D3DTSS_COLORARG1, D3DTA_DIFFUSE);
        stage(D3DTSS_ALPHAOP, D3DTOP_SELECTARG1);
        stage(D3DTSS_ALPHAARG1, D3DTA_DIFFUSE);
        d->SetTexture(0, nullptr);
        // Render only glass on the original gun. Never draw another housing.
        mesh.origin = eye;
        mesh.roll = angle;
        mesh.yaw = mesh.pitch = 0;
        mesh.scale = gun->radius;
        if (live) {
            float radius = .978f, depth = 0.f;
            V center = mesh.point({0, 0, depth});

            auto vertex = [&](float f, float t) {
                V a = mesh.point({radius * f * std::cos(t), radius * f * std::sin(t), depth});
                float shadow = smooth(sat((1 - amount) * 2.4f));
                float strength = (1 - shadow) * sat(1.1f - std::pow(f, 8.f) * .48f);
                int l = int(strength * 244);
                return Vertex{a, D3DCOLOR_XRGB(l * 95 / 100, l, std::min(255, l + 6)),
                              (camera.width + camera.texel(a.x, a.z, p._22)) /
                                  (camera.width + camera.size),
                              camera.texel(-a.y, a.z, p._22) / camera.height};
            };
            {
                d->SetTexture(0, camera.image);
                stage(D3DTSS_COLOROP, D3DTOP_MODULATE);
                stage(D3DTSS_COLORARG2, D3DTA_TEXTURE);
                stage(D3DTSS_MINFILTER, D3DTEXF_LINEAR);
                stage(D3DTSS_MAGFILTER, D3DTEXF_LINEAR);
                stage(D3DTSS_ADDRESSU, D3DTADDRESS_CLAMP);
                stage(D3DTSS_ADDRESSV, D3DTADDRESS_CLAMP);
            }
            for (int i = 0; i < 96; i++)
                for (int j = 0; j < 6; j++) {
                    float a = tau * i / 96, b = tau * (i + 1) / 96, x = j / 6.f, y = (j + 1) / 6.f;
                    auto A = vertex(x, a), B = vertex(y, a), C = vertex(y, b), D = vertex(x, b);
                    for (auto v : {A, B, C, A, C, D})
                        mesh.batch.push_back(v);
                }
            mesh.flush(d);
            d->SetTexture(0, nullptr);
            stage(D3DTSS_COLOROP, D3DTOP_SELECTARG1);
            if (amount > .91f) {
                mesh.origin = {0, 0, center.z - .0013f};
                mesh.roll = mesh.yaw = mesh.pitch = 0;
                // Give the engraved lines a continuous footprint at low resolutions.
                // Place the center on the world aim ray, independently of lens drift.
                float pixel = 2 * mesh.origin.z / (camera.height * p._22 * mesh.scale);
                float ink = std::max(.0027f, pixel * .56f);
                auto etch = [&](float x, float y, float w, float h) {
                    mesh.box({x, y, 0}, {std::max(ink, w), std::max(ink, h), .00001f}, 12);
                };
                if (gun->kind == Kind::combat) {
                    mesh.turn(.118f - ink, 0, .118f + ink, 0, 10);
                    mesh.turn(.011f, 0, 0, 0, 10);
                    for (float side : {-1.f, 1.f}) {
                        etch(side * .475f, 0, .421f, ink);
                        etch(side * .72f, 0, .18f, .009f);
                    }
                    etch(0, -.408f, ink, .37f);
                    for (int i = 1; i <= 4; i++)
                        etch(0, -.105f * i - .086f, .046f / i, ink);
                } else if (gun->kind == Kind::scope) {
                    etch(0, 0, .89f, ink);
                    etch(0, 0, ink, .89f);
                    for (float side : {-1.f, 1.f}) {
                        etch(side * .753f, 0, .137f, .009f);
                        etch(0, side * .753f, .009f, .137f);
                        for (int i = 1; i <= 6; i++) {
                            float step = side * i * .088f;
                            float tick = i % 2 ? .014f : .024f;
                            etch(step, 0, ink, tick);
                            etch(0, step, tick, ink);
                        }
                    }
                }
                if (gun->kind == Kind::reflex)
                    for (int i = 0; i < 32; i++) {
                        float a = tau * i / 32, b = tau * (i + 1) / 32;
                        float dot = std::max(pixel * 1.75f, .012f);
                        mesh.tri({0, 0, -.001f}, {dot * std::cos(a), dot * std::sin(a), -.001f},
                                 {dot * std::cos(b), dot * std::sin(b), -.001f}, 0xffff3515);
                    }
                mesh.flush(d);
            }
        }
        d->ApplyStateBlock(savedState);
        d->SetStreamSource(0, vb, stride);
        drop(vb);
    }
    template <class F> HRESULT draw(const char *type, unsigned n, F fn) {
        if (!mainView)
            return fn();
        D3DVIEWPORT8 vp{};
        d->GetViewport(&vp);
        if (vp.Width < 500)
            return fn();
        DWORD vs = 0;
        d->GetVertexShader(&vs);
        D3DMATRIX p{};
        d->GetTransform(D3DTS_PROJECTION, &p);
        bool item = vp.MaxZ < .15f && std::abs(p._43 + .05f) < .02f;
        if (item) {
            if (!found) {
                pose(n, p);
            }
            auto surface = [&] {
                if (gun && amount > 0)
                    return carry(p, vs, fn);
                return fn();
            };
            // The weapon highlight pass adds a reflection without sampling
            // the finish. Modulate it by the lit surface already in the buffer.
            // Keep glass and fixed-function arms untouched.
            DWORD ps = 0, enabled = 0, src = 0, dst = 0;
            if (!gun || FAILED(d->GetPixelShader(&ps)) || !ps)
                return surface();
            d->GetRenderState(D3DRS_ALPHABLENDENABLE, &enabled);
            if (!enabled)
                return surface();
            d->GetRenderState(D3DRS_SRCBLEND, &src);
            d->GetRenderState(D3DRS_DESTBLEND, &dst);
            if (src != D3DBLEND_ONE || dst != D3DBLEND_ONE)
                return surface();
            if (FAILED(d->SetRenderState(D3DRS_SRCBLEND, D3DBLEND_DESTCOLOR)))
                return surface();
            auto result = surface();
            d->SetRenderState(D3DRS_SRCBLEND, src);
            return result;
        }
        if ((vs & 0xffff) == 0x2c4 && found && amount > 0) {
            bool first = !painted;
            if (first)
                optic();
            if (n == 2 && amount > .12f) {
                IDirect3DBaseTexture8 *tex = nullptr;
                d->GetTexture(0, &tex);
                D3DSURFACE_DESC t{};
                if (tex && tex->GetType() == D3DRTYPE_TEXTURE)
                    static_cast<IDirect3DTexture8 *>(tex)->GetLevelDesc(0, &t);
                drop(tex);
                if (t.Width == 64 && t.Height == 64)
                    return D3D_OK;
            }
        }
        if (camera.active() && std::abs(p._34) > .5f &&
            (programmable(vs) || !(vs & D3DFVF_XYZRHW)) && !std::strstr(type, "UP"))
            camera.second(d, vs, vp, p, fn);
        return fn();
    }
#include "IDirect3DDevice8.inc"
};
struct Factory final : IDirect3D8 {
    IDirect3D8 *d;
    Factory(IDirect3D8 *x) : d(x) {}
#include "IDirect3D8.inc"
};
extern "C" __declspec(dllexport) IDirect3D8 *WINAPI BhdCreate(UINT version) {
    auto api = Direct3DCreate8(version);
    return api ? new Factory(api) : nullptr;
}
