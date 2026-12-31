// Called once during archive conversion. Emit indexed faces into the
// existing receiver, slide or barrel strip with its own material and bone.
struct IronMesh {
    const Iron &g;
    Detail &out;
    Vec forward = Vec{g.fx - g.x, g.fy - g.y, g.fz - g.z}.normal();
    Vec right = Vec{-forward.y, forward.x, 0}.normal();
    static Vec cross(Vec a, Vec b) {
        return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x};
    }
    Vec up = cross(right, forward);
    Vec rear = Vec{g.x, g.y, g.z} * .001f, front = Vec{g.fx, g.fy, g.fz} * .001f;
    Vec origin = rear;
    bool pistol = g.type == Iron::slide;
    bool notch = pistol || g.type == Iron::open;
    // Recut the top of each stock sight down to its mounting shoulder.
    // Use the same projection on all seam duplicates.
    Vec seat(Vec p, unsigned part) const {
        for (bool muzzle : {false, true}) {
            if (part != (muzzle ? g.frontPart : g.rearPart))
                continue;
            Vec d = (p - (muzzle ? front : rear)) * 1000;
            float floor = notch ? (muzzle ? -4.f : -5.f) : (muzzle ? -12.f : -9.f);
            float length = notch ? 10.f : (muzzle ? 26.f : 33.f);
            if (std::abs(d.dot(forward)) < length &&
                std::abs(d.dot(right)) < (notch ? 12.f : 21.f) && d.dot(up) > floor)
                p = p + up * ((floor - d.dot(up)) * .001f);
        }
        return p;
    }
    Vec point(Vec p) const { return origin + (right * p.x + up * p.y + forward * p.z) * .001f; }
    void face(Vec a, Vec b, Vec c, Vec d) {
        auto base = out.verts.size();
        auto A = point(a), B = point(b), C = point(c), D = point(d);
        out.quad(A, B, C, D, cross(B - A, D - A).normal(), g.u);
        require(out.verts.size() == base + 4 * sizeof(Vertex));
        for (unsigned i = 0; i < 4; i++) {
            auto o = base + i * sizeof(Vertex);
            auto v = get<Vertex>(out.verts, o);
            // Project continuous coordinates over each milled surface. A
            // separate tile on every bevel repeats scratches and creates seams.
            Vec local = std::array<Vec, 4>{a, b, c, d}[i];
            Vec n = cross(b - a, d - a).normal();
            bool side = std::abs(n.x) > .72f;
            float s = side ? local.z : local.x;
            float t = std::abs(n.y) > .72f ? local.z : local.y;
            v.uv[0] = v.uv[2] = g.u + .0175f + .00095f * s;
            v.uv[1] = v.uv[3] = g.v + .020f - .00084f * t;
            put(out.verts, o, v);
        }
    }
    void mill(float x, float bottom, float top, float foot, float crown, float z, float depth,
              float lean = 0) {
        // Four octagonal sections. Inset end faces leave a small machined
        // bevel on both ends, with the sight line and mounting plane fixed.
        float bevel = std::min({.38f, crown * .23f, foot * .23f, (top - bottom) * .12f});
        auto section = [&](float inset, float depthOffset) {
            float lo = bottom + inset, hi = top - inset, l = x - foot + inset, r = x + foot - inset;
            float a = x + lean - crown + inset, b = x + lean + crown - inset;
            float k = bevel * 1.5f, plane = z + depthOffset;
            return std::array<Vec, 8>{{{l + k, lo, plane},
                                       {r - k, lo, plane},
                                       {r, lo + k, plane},
                                       {b, hi - k, plane},
                                       {b - k, hi, plane},
                                       {a + k, hi, plane},
                                       {a, hi - k, plane},
                                       {l, lo + k, plane}}};
        };
        auto rearFace = section(bevel, 0), frontFace = section(bevel, depth);
        auto nearEdge = section(0, bevel), farEdge = section(0, depth - bevel);
        for (int i = 0; i < 8; i++) {
            int j = (i + 1) % 8;
            face(rearFace[i], nearEdge[i], nearEdge[j], rearFace[j]);
            face(nearEdge[i], farEdge[i], farEdge[j], nearEdge[j]);
            face(farEdge[i], frontFace[i], frontFace[j], farEdge[j]);
        }
        for (int i = 1; i < 7; i += 2) {
            face(rearFace[0], rearFace[i], rearFace[i + 1], rearFace[i + 2]);
            face(frontFace[0], frontFace[i + 2], frontFace[i + 1], frontFace[i]);
        }
    }
    void windage() {
        // Fluted finger wheel and recessed spindle on the right guard.
        bool carbine = string(g.file) == "m203_1st.3di";
        float y = carbine ? -15.f : -17.6f, z = carbine ? -12.8f : -2.4f;
        float outside = carbine ? 16.3f : 19.6f;
        // Retract the stock end fan inside the wheel hub.
        for (auto id : out.indices) {
            auto at = 44ull * (out.start + id);
            Vec p = get<Vec>(out.verts, at), d = (p - rear) * 1000;
            float x = d.dot(right), h = d.dot(up) - y, t = d.dot(forward) - z;
            if (x < -12.1f && h * h + t * t < 182)
                put(out.verts, at, p + right * ((-12.f - x) * .001f));
        }
        auto point = [&](int i, int k) {
            float angle = 6.283185307f * i / 48;
            float tooth = (i & 1) ? .38f : 0;
            float r[] = {4.8f, 5.5f - tooth, 5.5f - tooth, 4.8f, 2.3f, 2.15f, 1.5f, .14f};
            float x[] = {10.f, 12.8f, 15.6f, 16.f, 16.f, 15.4f, 15.8f, 15.8f};
            float radius = r[k] * (carbine ? 1.92f : 2.18f);
            return Vec{-(k == 0 ? 11.7f : outside + (x[k] - 16)), y + radius * std::cos(angle),
                       z + radius * std::sin(angle)};
        };
        for (int i = 0; i < 48; i++)
            for (int j = 0; j < 7; j++)
                face(point(i, j), point(i + 1, j), point(i + 1, j + 1), point(i, j + 1));
    }
    void bore(float inner, float outer, float depth) {
        // Front and back chamfers, a hollow bore and a cylindrical outer wall.
        float radii[] = {inner, inner + .48f, outer - .45f, outer,
                         outer, outer - .45f, inner + .48f, inner};
        float z[] = {.55f, 0, 0, .45f, depth - .45f, depth, depth, depth - .55f};
        auto rim = [&](int i, int j) {
            float t = i * 6.283185307f / 32;
            return Vec{std::cos(t) * radii[j], std::sin(t) * radii[j], z[j]};
        };
        for (int i = 0; i < 32; i++)
            for (int j = 0; j < 8; j++) {
                int k = (j + 1) % 8;
                face(rim(i, j), rim(i + 1, j), rim(i + 1, k), rim(i, k));
            }
    }
    void build(unsigned part) {
        if (part == g.rearPart) {
            if (notch) {
                mill(0, -8, -3.9f, 9, 8, -2, 8);
                for (float side : {-1.f, 1.f})
                    mill(side * 5.23f, -4, 0, 2.71f, 2.36f, -2, 7, side * .14f);
            } else {
                if (g.draw == irons[0].draw || g.draw == irons[1].draw)
                    windage();
                mill(0, -21, -9, 12, 10, -3, 18);
                mill(0, -10, -4.9f, 7, 4, 0, 6);
                bore(4.3f, 6.35f, g.type == Iron::drum ? 7 : 3);
                if (g.type == Iron::peep)
                    for (float side : {-1.f, 1.f})
                        mill(side * 10, -13, 4, 2.3f, 1.2f, -3, 17, side * 1.7f);
            }
        }
        if (part == g.frontPart) {
            origin = front;
            mill(0, notch ? -9 : -25, notch ? -3.8f : -10, notch ? 3 : 8, notch ? 2 : 5, -4, 9);
            mill(0, notch ? -4 : -11, 0, notch ? 1.7f : 1.45f, notch ? 1.14f : 1.f, -2, 5);
            if (g.type == Iron::drum)
                bore(9, 11, 8);
            if (g.type == Iron::peep)
                for (float side : {-1.f, 1.f})
                    mill(side * 8, -15, 6, 2, 1, -5, 11, side * 4.5f);
        }
    }
};

// Both CAR receivers retain a backup aperture below the red dot. The
// original thin ring sits directly in the old weapon clipping plane.
// Recut its leaf at the measured spindle and keep the aperture open.
inline void rearLeaf(Detail &out, const Ocular &o) {
    bool shortRail = string(o.name) == "cr203_1st.3di";
    Vec axis = Vec{o.ax, o.ay, o.az}.normal();
    Vec right = Vec{-axis.y, axis.x, 0}.normal();
    Vec up = IronMesh::cross(right, axis);
    Vec center{o.x, o.y, o.z};
    float x = shortRail ? -1.7f : 1.25f;
    float y = shortRail ? -28.7f : -30.9f;
    float z = shortRail ? -18.1f : -23.9f;
    Vec hub = center + (right*x + up*y + axis*z)*.001f;
    // Seat only the leaf, preserving the protective ears and receiver.
    for (auto id : out.indices) {
        auto offset = 44ull * (out.start + id);
        Vec point = get<Vec>(out.verts, offset);
        Vec local = (point - hub)*1000.f;
        float height = local.dot(up);
        if (std::abs(local.dot(axis)) < 2.15f && std::abs(local.dot(right)) < 5.2f &&
            height > -6.2f && height < 5.3f)
            put(out.verts, offset, point - up*((height + 6.4f)*.001f));
    }
    // Project the machined faces onto the receiver's steel material.
    Iron surface{o.name,0,0,0,0,0,0,axis.x,axis.y,axis.z,.834f,.198f,0,Iron::peep};
    IronMesh leaf{surface, out};
    leaf.origin = hub - axis*.002f;
    leaf.mill(0, -11.f, -5.15f, 6.1f, 5.35f, -.45f, 8.5f);
    leaf.mill(0, -7.1f, -3.16f, 4.6f, 3.6f, .15f, 3.7f);
    leaf.bore(2.16f, 4.45f, 3.8f);
}

// CAR sight battery housing, measured from the end-cap fan on each variant.
// Replace the coarse flutes up to their shoulder, leaving the turret base.
inline void batteryCap(Detail &out, const Ocular &o, Vec axis, Vec side, Vec up, Vec center) {
    bool shortRail = string(o.name) == "cr203_1st.3di";
    float seat = shortRail ? 19.3f : 18.05f;
    Vec base =
        center + side * (shortRail ? .01726f : .01749f) - up * (shortRail ? .01415f : .01271f);
    // Rear saddle. The upper flange seats into the tube and the foot
    // overlaps the original rail clamp. The central relief is recessed.
    auto saddle = [&](float x, float y, float z) {
        return center + (axis * (z + (shortRail ? 1.2f : 0.f)) + side * x +
                         up * (y + (shortRail ? .8f : 0.f))) *
                            .001f;
    };
    auto panel = [&](Vec a, Vec b, Vec c, Vec d) {
        size_t pos = out.verts.size();
        out.quad(a, b, c, d, IronMesh::cross(b - a, d - a).normal(), 0);
        require(out.verts.size() == pos + 4 * sizeof(Vertex));
        for (int j = 0; j < 4; ++j) {
            auto at = pos + j * sizeof(Vertex);
            auto v = get<Vertex>(out.verts, at);
            Vec q = (v.p - center) * 1000;
            v.uv[0] = v.uv[2] = (164 + q.dot(side) * 2) / 256;
            v.uv[1] = v.uv[3] = (24 + (q.dot(up) - 12) * 2 + .46f * (q.dot(axis) - 17)) / 128;
            put(out.verts, at, v);
        }
    };
    float y[] = {13, 16, 16.5f, 17.1f, 18, 20.6f, 21.3f, 22, 22.5f, 24.9f};
    float width[] = {6.6f, 7, 7.1f, 7.6f, 8, 9.4f, 10, 11.3f, 11.8f, 11.8f};
    float depth[] = {18, 18, 17.45f, 17.45f, 18.4f, 18.4f, 17.4f, 17.4f, 17.9f, 17.9f};
    auto edge = [&](int i, int j) {
        float x = width[i], z = depth[i];
        float xs[] = {-x, -x + .5f, x - .5f, x, x, -x};
        float zs[] = {z + .5f, z, z, z + .5f, 25, 25};
        return saddle(xs[j], y[i], zs[j]);
    };
    for (int i = 0; i < 9; i++)
        for (int j = 0; j < 6; j++) {
            int k = (j + 1) % 6;
            panel(edge(i, j), edge(i, k), edge(i + 1, k), edge(i + 1, j));
        }
    for (int i : {0, 9}) {
        panel(edge(i, 0), edge(i, 1), edge(i, 2), edge(i, 3));
        panel(edge(i, 0), edge(i, 3), edge(i, 4), edge(i, 5));
    }
    auto oldCap = [&](unsigned i) {
        Vec offset = (get<Vec>(out.verts, 44ull * (out.start + i)) - base) * 1000;
        float z = offset.dot(axis);
        Vec delta = offset - axis * z;
        return z > 3 && z < seat + .25f && delta.dot(delta) < 57;
    };
    auto &ids = out.indices;
    size_t write = 0;
    for (size_t i = 0; i < ids.size(); i += 3) {
        if (oldCap(ids[i]) && oldCap(ids[i + 1]) && oldCap(ids[i + 2]))
            continue;
        for (int j = 0; j < 3; j++)
            ids[write++] = ids[i + j];
    }
    require(ids.size() > write + 54);
    ids.resize(write);
    constexpr int steps = 96;
    auto point = [&](int i, int k) {
        float angle = i * 6.283185307f / steps;
        float flute = (i % 4 == 0 || i % 4 == 1) ? .26f : 0.f;
        float r[] = {.01f,  3.82f,         4.06f,         4.32f, 4.58f, 5.75f,
                     6.46f, 6.68f - flute, 6.68f - flute, 6.35f, 6.35f, 6.7f};
        float d[] = {-12,     -12,     -11.72f, -11.72f, -12,    -12,
                     -11.38f, -10.84f, -2.4f,   -2.f,    -1.45f, .44f};
        return base +
               (axis * (seat + d[k]) + (side * std::cos(angle) + up * std::sin(angle)) * r[k]) *
                   .001f;
    };
    for (int i = 0; i < steps; ++i)
        for (int k = 0; k < 11; k++) {
            Vec p[] = {point(i, k), point(i + 1, k), point(i + 1, k + 1), point(i, k + 1)};
            auto pos = out.verts.size();
            out.quad(p[0], p[1], p[2], p[3], IronMesh::cross(p[1] - p[0], p[3] - p[0]).normal(), 0);
            require(out.verts.size() == pos + 4 * sizeof(Vertex));
            for (int j = 0; j < 4; j++) {
                auto at = pos + j * sizeof(Vertex);
                auto v = get<Vertex>(out.verts, at);
                Vec q = (v.p - base) * 1000;
                v.uv[0] = v.uv[2] =
                    k < 6 ? (16 + q.dot(side) * 2) / 256 : (144 + q.dot(axis) * 1.4f) / 256;
                v.uv[1] = v.uv[3] = k < 6 ? (108 + q.dot(up) * 2) / 128
                                          : (26 + 36.f * (i + (j == 1 || j == 2)) / steps) / 128;
                put(out.verts, at, v);
            }
        }
}

// Turn the retaining lip and recessed witness groove into the existing opaque
// scope material. This part must stay on the gun through every animation.
inline void retainingRing(Detail &out, const Ocular &o) {
    Vec axis = Vec{o.ax, o.ay, o.az}.normal();
    Vec side = IronMesh::cross(axis, {0, 0, 1}).normal();
    Vec up = IronMesh::cross(side, axis);
    Vec center{o.x, o.y, o.z};
    if (o.power == 1)
        batteryCap(out, o, axis, side, up, center);
    constexpr float radial[] = {.964f, .964f, .983f, 1.017f, 1.032f, 1.047f, 1.093f, 1.106f};
    constexpr float depth[] = {.01f, -.045f, -.062f, -.062f, -.047f, -.062f, -.062f, .085f};
    // The PSG eyecup extends 9 mm behind the glass. Reprofile its
    // twelve-sided flare before turning a rounded rubber lip and inner baffle.
    bool eyecup = string(o.name) == "psg1_1st.3di";
    constexpr float cupRadius[] = {.956f, .97f, 1.025f, 1.11f, 1.18f, 1.31f, 1.41f, 1.44f};
    constexpr float cupDepth[] = {0, -.41f, -.52f, -.54f, -.49f, -.56f, -.50f, .24f};
    if (eyecup) {
        for (unsigned id : out.indices) {
            size_t off = (id + out.start) * sizeof(Vertex);
            Vec delta = get<Vec>(out.verts, off) - center;
            float z = delta.dot(axis);
            Vec radialVector = delta - axis * z;
            float r = std::sqrt(radialVector.dot(radialVector));
            if (z < -.005f && z > -.010f && r > .011f && r < .026f)
                put(out.verts, off,
                    center + radialVector.normal() * std::min(r, .0164f) - axis * .0038f);
        }
    }
    auto vertex = [&](unsigned i, unsigned band) {
        float t = i * 6.28318530718f / o.segments;
        // A fluted rotating collar, with a smooth fixed internal rim.
        float grip = (!eyecup && band >= 6 && (i & 1)) ? .018f : 0.f;
        return center + (axis * (eyecup ? cupDepth[band] : depth[band]) +
                         (side * std::cos(t) + up * std::sin(t)) *
                             (eyecup ? cupRadius[band] : radial[band] + grip)) *
                            o.radius;
    };
    size_t start = out.indices.size();
    for (unsigned i = 0; i < o.segments; i++) {
        for (unsigned k = 0; k < o.bands; k++) {
            auto a = vertex(i, k), b = vertex(i + 1, k), c = vertex(i + 1, k + 1),
                 d = vertex(i, k + 1);
            auto pos = out.verts.size();
            out.quad(a, b, c, d, IronMesh::cross(b - a, d - a).normal(), o.u);
            require(out.verts.size() == pos + 4 * sizeof(Vertex));
            for (int j = 0; j < 4; j++) {
                auto at = pos + j * sizeof(Vertex);
                auto v = get<Vertex>(out.verts, at);
                float t = (i + (j == 1 || j == 2)) * 6.28318530718f / o.segments;
                float r = .012f + .0013f * (k + (j >= 2));
                v.uv[0] = v.uv[2] = o.u + .025f + r * std::cos(t);
                v.uv[1] = v.uv[3] = o.v + .025f + r * std::sin(t);
                put(out.verts, at, v);
            }
        }
    }
    require(out.indices.size() - start == 3 * o.triangles);
}
