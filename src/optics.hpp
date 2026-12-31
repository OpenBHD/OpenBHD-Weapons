#pragma once
// Ocular plane fits in the local 3DI frame. Part is the opaque housing
// strip, separate from the stock reflective glass. UVs sample its finish.
struct Ocular {
    const char *name;
    unsigned strip, firstDraw;
    float x,y,z, ax,ay,az, radius, relief, power, u,v;
    static constexpr unsigned segments = 80, bands = 7;
    static constexpr unsigned triangles = segments * bands * 4;
    // Two bevelled blocks and the drilled leaf in the receiver draw.
    static constexpr unsigned leafTriangles = 4 * (2 * 30 + 32 * 8);
    constexpr unsigned draw() const {
        return firstDraw + (strip == 0 ? triangles : 0) + (power == 1 ? leafTriangles : 0);
    }
};
inline constexpr Ocular oculars[] = {
    {"cr15_1st.3di",2,5024,.81755f,.6339f,-.2371f,.99034f,.02922f,-.13553f,.0111f,.178f,1,.60f,.20f},
    {"cr203_1st.3di",2,5061,.84065f,.6503f,-.21655f,.99994f,.01094f,-.00021f,.0114f,.178f,1,.60f,.20f},
    {"g36_1st.3di",0,3636,.78399f,.639f,-.162f,.99536f,.02777f,-.09215f,.0079f,.120f,3,.70f,.05f},
    {"psg1_1st.3di",0,5439,.65976f,.6334f,-.16035f,.99446f,.00543f,-.10497f,.0125f,.107f,4,.25f,.90f},
    {"m21_1st.3di",0,3348,.80605f,.65145f,-.1869f,.88146f,.1174f,-.45744f,.018f,.122f,4,.75f,.90f},
    {"m82_1st.3di",1,16,.7337f,.64175f,-.17145f,.88325f,.10845f,-.45619f,.0222f,.124f,6,.85f,.50f},
    {"m24_1st.3di",0,4565,-.6292f,.6753f,.1767f,-.59439f,.19574f,-.77999f,.0208f,.122f,6,.35f,.75f},
    {"w300_1st.3di",0,4211,-.6292f,.6753f,.1767f,-.59439f,.19574f,-.77999f,.0208f,.122f,6,.35f,.75f}
};
