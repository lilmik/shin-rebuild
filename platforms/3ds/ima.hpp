#pragma once
#include <algorithm>
#include <cstdint>

namespace ctr {
constexpr int blockBytes = 1024, blockFrames = 1017;
// WAV IMA stereo: two little-endian predictor headers followed by alternating
// four-byte runs for L and R. Each block is independently seekable.
inline bool decodeBlock(const uint8_t* src, int16_t* dst) {
    static constexpr int steps[] = {
        7,8,9,10,11,12,13,14,16,17,19,21,23,25,28,31,34,37,41,45,50,
        55,60,66,73,80,88,97,107,118,130,143,157,173,190,209,230,253,
        279,307,337,371,408,449,494,544,598,658,724,796,876,963,1060,
        1166,1282,1411,1552,1707,1878,2066,2272,2499,2749,3024,3327,
        3660,4026,4428,4871,5358,5894,6484,7132,7845,8630,9493,10442,
        11487,12635,13899,15289,16818,18500,20350,22385,24623,27086,29794,32767
    };
    static constexpr int adjust[] = {-1,-1,-1,-1,2,4,6,8};
    for (int c=0;c<2;++c) {
        int index=src[4*c+2];
        if (index>88) return false;
        int sample=int16_t(src[4*c] | (src[4*c+1]<<8));
        dst[c]=sample;
        int pos=2+c;
        for (int i=8+c*4;i<blockBytes;i+=8) {
            for (int j=0;j<8;++j) {
                int code=(src[i+j/2] >> ((j&1)*4)) & 15;
                int diff=((2*(code&7)+1)*steps[index])>>3;
                sample=std::clamp(sample+((code&8)?-diff:diff),-32768,32767);
                index=std::clamp(index+adjust[code&7],0,88);
                dst[pos]=int16_t(sample);
                pos+=2;
            }
        }
    }
    return true;
}
}
