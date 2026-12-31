#pragma once
// Local mesh coordinates in millimetres. The two sockets are also the
// renderer's aiming reference. X runs toward the muzzle and -Z is up.
struct Iron {
    const char *file;
    unsigned draw, rearPart, frontPart;
    float x,y,z, fx,fy,fz, u,v, relief;
    enum Type { peep, drum, open, slide } type;
};
inline constexpr Iron irons[] = {
    {"m16_1st.3di",8205,0,0,798,635,-210,1340,650,-281,.50f,.75f,153,Iron::peep},
    {"m203_1st.3di",7481,0,0,835,647,-197,1336,661,-203,.50f,.75f,153,Iron::peep},
    {"mp5_1st.3di",8269,0,0,795,649,-210,1260,697,-206,.175f,.825f,144,Iron::drum},
    {"g3_1st.3di",6898,0,0,774,636,-183,1446,644,-154,.625f,.90f,112,Iron::drum},
    {"m249_1st.3di",3680,1,0,778,636,-229,1336,693,-214,.75f,.075f,166,Iron::peep},
    {"m58_1st.3di",3169,1,0,778,636,-229,1515,714,-190,.075f,.575f,166,Iron::peep},
    {"m60_1st.3di",4647,1,0,866,644,-224,1580,690,-197,.15f,.775f,166,Iron::peep},
    {"shtg_1st.3di",4151,0,0,800,631,-156,1496,654,-234,.15f,.90f,210,Iron::open},
    {"m9_1st.3di",1554,2,2,842,647,-115,1021,673,-120,.25f,.475f,244,Iron::slide},
    {"colt_1st.3di",440,2,2,822,645,-120,1038,674,-122,.525f,.875f,244,Iron::slide},
};
