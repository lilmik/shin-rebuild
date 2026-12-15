#pragma once
#include "graphics/indexed_surface.hpp"
#include <cstdio>
#include <vector>
namespace ctr {
constexpr int width=400,height=240;
using Palette=std::array<uint32_t,256>;
// Four 8-bit samples fit in each 10-bit lane. Filter colors, never palette indices.
inline uint32_t lanes(uint32_t c){
    return ((c&0xff0000)<<4)|((c&0xff00)<<2)|(c&255);
}
inline uint16_t rgb565(uint32_t sum){
    return ((sum>>14)&0xf800)|((sum>>9)&0x7e0)|((sum>>5)&31);
}
template<bool overlay,bool smooth>
void reduce(const shin::IndexedSurface& f,const Palette& palette,uint16_t* dest){
    Palette table;
    for(int i=0;i<256;++i)table[i]=lanes(palette[i]);
    auto at=[&](int i){
        if constexpr(overlay)if(f.border_rgb[i])return lanes(f.border_rgb[i]);
        return table[f.pixels[i]];
    };
    // Write short vertical strips to keep both source rows and LCD columns hot.
    for(int base=0;base<width;base+=16)
        for(int y=0;y<height;++y)
            for(int x=base;x<base+16;++x){
                const int p=(2*y)*800+x*2;
                uint32_t sum=smooth?at(p)+at(p+1)+at(p+800)+at(p+801):4*at(p+801);
                dest[x*height+height-1-y]=rgb565(sum);
            }
}
inline void present(const shin::IndexedSurface& f,const Palette& pal,uint16_t* out,bool smooth){
    if(f.width!=800||f.height!=480)throw std::runtime_error("3DS viewport mismatch");
    if(f.border_rgb.empty()){
        if(smooth)reduce<false,true>(f,pal,out);
        else reduce<false,false>(f,pal,out);
    }else{
        if(smooth)reduce<true,true>(f,pal,out);
        else reduce<true,false>(f,pal,out);
    }
}
class Dedication {
    std::vector<uint8_t> data;
public:
    explicit Dedication(const char* path):data(216*216*3){
        std::ifstream in(path,std::ios::binary);
        std::string header(15,' ');
        if(!in.read(header.data(),15)||header!="P6\n216 216\n255\n"||
           !in.read(reinterpret_cast<char*>(data.data()),data.size()))
            throw std::runtime_error("Dedication read failed");
    }
    void render(unsigned ms,uint16_t* out)const{
        std::fill_n(out,width*height,0xffff);
        int t=ms<1000?ms:ms<4000?1000:5000-int(ms);
        int alpha=int((int64_t(t)*t*(3000-2*t)*256)/1000000000);
        uint32_t lut[256];
        for(int i=0;i<256;++i)lut[i]=255-((255-i)*alpha>>8);
        for(int y=0;y<216;++y)for(int x=0;x<216;++x){
            auto p=&data[(y*216+x)*3];
            out[(x+92)*240+227-y]=uint16_t((lut[p[0]]>>3)<<11|(lut[p[1]]>>2)<<5|(lut[p[2]]>>3));
        }
    }
};
}
