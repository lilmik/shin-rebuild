#pragma once

namespace shin {
// A closed six-vertex bolt in a 24 x 24 box centered at the origin.
// The bottom half is a half-turn of the top. Each scanline has one span.
inline bool lightning_contains(float x,float y) {
    if(y < -12.f || y > 12.f)return false;
    if(y>0){x=-x;y=-y;}
    // Upper point (6,-12), left corner (-10,2.5), inner elbow (3,-2.5).
    const float left=6.f-(y+12.f)*(16.f/14.5f);
    const float right=y < -2.5f ? 6.f-(y+12.f)*(3.f/9.5f)
                                : 10.f-(y+2.5f)*(16.f/14.5f);
    return x>=left && x<=right;
}
} // namespace shin
