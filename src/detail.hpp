// Included inside namespace sights. Add geometry only to the near mesh.
// The local axes are X across, Y up and Z forward. All lengths are metres.
struct Detail {
    string &verts, &frames;
    vector<uint16_t> &indices;
    unsigned start;
    bool tangent;
    Vertex sample;
    void quad(Vec a, Vec b, Vec c, Vec d, Vec normal, float tile) {
        if (verts.size() / 44 > 65520 || indices.size() > 65520)
            return;
        unsigned i = verts.size() / 44 - start;
        int k = 0;
        for (auto p : {a, b, c, d}) {
            Vertex v = sample;
            v.p = p;
            v.n = normal;
            v.uv[0] = v.uv[2] = tile + ((k == 1 || k == 2) ? .035f : 0);
            v.uv[1] = v.uv[3] = .16f + (k >= 2 ? .048f : 0);
            verts.append((char *)&v, sizeof(v));
            if (tangent) {
                Basis pair{(b - a).normal(), (d - a).normal()};
                frames.append((char *)&pair, sizeof(pair));
            }
            k++;
        }
        for (unsigned j : {0, 1, 2, 0, 2, 3, 2, 1, 0, 3, 2, 0})
            indices.push_back(uint16_t(i + j));
    }
};
