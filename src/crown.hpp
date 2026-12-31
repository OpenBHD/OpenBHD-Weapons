// Measured terminal rings in the first-person meshes, in millimetres.
// Keep the original muzzle position so the game's particles remain attached.
struct Crown {
    const char *name;
    Vec center, direction;
    float radius, aperture;
    void build(Detail &out) const {
        Vec axis = direction.normal(), side = IronMesh::cross(axis, {0, 0, 1}).normal();
        Vec up = IronMesh::cross(side, axis);
        // Move the old flat end face inside the barrel. Preserve vertices
        // on the receiver, front post and any adjacent moving parts.
        for (unsigned id : out.indices) {
            auto offset = 44ull * (out.start + id);
            Vec p = get<Vec>(out.verts, offset);
            Vec d = p * 1000 - center;
            float along = d.dot(axis);
            Vec radial = d - axis * along;
            if (along > -6 && along < 5 && radial.dot(radial) < radius * radius * 1.24f)
                put(out.verts, offset, p - axis * ((along + 6) * .001f));
        }
        float radial[] = {radius * .92f, radius,       radius,   radius * .96f, radius * .96f,
                          radius * .88f, aperture + 1, aperture, aperture};
        float length[] = {-8, -6, -4, -3.6f, -1, 0, 0, -1, -7};
        auto point = [&](int i, int j) {
            float angle = i * 6.28318530718f / 32;
            return (center + axis * length[j] +
                    (side * std::cos(angle) + up * std::sin(angle)) * radial[j]) *
                   .001f;
        };
        float tileU = .5f, tileV = .75f;
        for (const auto &sight : irons)
            if (string(name) == sight.file) {
                tileU = sight.u;
                tileV = sight.v;
            }
        for (int i = 0; i < 32; i++)
            for (int k = 0; k < 8; k++) {
                Vec a = point(i, k), b = point(i, k + 1), c = point(i + 1, k + 1),
                    d = point(i + 1, k);
                auto start = out.verts.size();
                out.quad(a, b, c, d, IronMesh::cross(b - a, d - a).normal(), .1f);
                require(out.verts.size() == start + 4 * sizeof(Vertex));
                // Sample the original barrel finish along its circumference.
                for (int j = 0; j < 4; j++) {
                    auto at = start + j * sizeof(Vertex);
                    auto v = get<Vertex>(out.verts, at);
                    v.uv[0] = tileU + .006f + .025f * (i + (j > 1)) / 32;
                    v.uv[1] = tileV + .001f + .004f * (k + (j == 1 || j == 2));
                    put(out.verts, at, v);
                }
            }
    }
};
inline constexpr Crown crowns[] = {
    {"m16_1st.3di", {1649.6f, 665.4f, -235.9f}, {1, .029f, -.13f}, 11.6f, 3.8f},
    {"m203_1st.3di", {1496.7f, 665.8f, -123.3f}, {1, .024f, -.006f}, 11.6f, 3.8f},
    {"cr15_1st.3di", {1545, 662, -224.9f}, {1, .028f, -.13f}, 12.5f, 4},
    {"cr203_1st.3di", {1505.9f, 665, -123.4f}, {1, .023f, -.004f}, 11.6f, 3.8f},
    {"g36_1st.3di", {1499.3f, 658.1f, -168.9f}, {1, .027f, -.016f}, 14.5f, 4},
    {"g3_1st.3di", {1685.9f, 649.5f, -74}, {1, .017f, .038f}, 14.4f, 5},
    {"mp5_1st.3di", {1471.2f, 717.3f, -154.2f}, {1, .1f, .005f}, 27, 6},
    {"psg1_1st.3di", {1552.3f, 649.5f, -176.1f}, {1, .018f, .01f}, 12.6f, 4.6f},
    {"shtg_1st.3di", {1513.7f, 656.6f, -210.4f}, {1, .032f, -.11f}, 16.6f, 10.5f},
    {"m249_1st.3di", {1558.8f, 717.1f, -139.8f}, {1, .104f, .02f}, 16.8f, 5.2f},
    {"m58_1st.3di", {1613.7f, 722.6f, -137.2f}, {1, .101f, .021f}, 16.4f, 4.4f},
    {"m60_1st.3di", {1701.5f, 703.8f, -145}, {1, .101f, .019f}, 10.6f, 4.6f},
    {"m9_1st.3di", {1053.8f, 676.3f, -104.6f}, {1, .145f, -.034f}, 8.4f, 4.5f}};
