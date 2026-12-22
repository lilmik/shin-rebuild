#pragma once
#include "touch_labels.hpp"
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <vector>

namespace shin {
// Glass mask packed in ARGB, shared by the SDL GLES targets. Draw only on layout,
// contact or rocker-pose changes. Distances are local to each control.
class TouchArt {
    using Color=uint32_t;
    std::vector<Color>& pixels_;
    int width_,height_;
    // R = edge reflection, G = symbol coverage, B = palette offset (0, 96, 192) + pressure (0..63).
    static constexpr Color ink=0xff59ff00;
    static Color glass(float edge,float height,float pressure,float x){
        // Light arrives from above and to the left. Reserve red zero for
        // the soft contact shadow and 89 for the unlit surface.
        if(edge>0){
            const float fade=std::max(0.f,1-edge/4);
            return Color(fade*fade*(32+22*height))<<24;
        }
        const float light=std::clamp(.5f-.38f*height-.23f*x,0.f,1.f);
        const float lip=std::max(0.f,1+edge/1.35f);
        const float bevel=std::max(0.f,1+edge/5);
        const float sheen=(light*light-.32f)*.32f;
        const float rim=lip*(.32f+light*.58f)+bevel*(light*.25f-.17f);
        const float reflection=std::clamp(.35f+sheen+rim,.02f,1.f);
        return 0xff000000u|(Color(reflection*255)<<16)|Color(std::clamp(pressure,0.f,1.f)*63);
    }

    static Color blend(Color a,Color b,float t){
        t=std::clamp(t,0.f,1.f);
        Color result=0;
        for(unsigned shift:{0u,8u,16u,24u})
            result|=Color(((a>>shift)&255)*(1-t)+((b>>shift)&255)*t+.5f)<<shift;
        return result;
    }
    static float rounded(float x,float y,float w,float h,float r){
        float u=std::abs(x)-w+r,v=std::abs(y)-h+r;
        if(u<=0 || v<=0)return std::max(u,v)-r;
        return std::sqrt(u*u+v*v)-r;
    }
    static float cross(float x,float y){
        // Round the four inner corners as well as the outer ends.
        float u=std::abs(x),v=std::abs(y);
        if(u>15 && u<31 && v>15 && v<31)return 8-std::hypot(u-31,v-31);
        return std::min(rounded(x,y,70,23,11),rounded(x,y,23,70,11));
    }
    static bool arrow(float u,float v){
        return rounded(v,u-37,6,4,1.7f)<=0 ||
               (u>=40 && u<=58 && v<=std::min(14.f,59.5f-u));
    }
    static Color cap(float x,float y,unsigned dir,float amount){
        const int dx=int((dir>>1)&1)-int(dir&1),dy=int((dir>>3)&1)-int((dir>>2)&1);
        const float pressure=(x*dx+y*dy)*amount/70;
        y-=pressure*1.2f+amount*.35f;
        x*=1+pressure*.015f;
        y*=1+pressure*.015f;
        const float u=std::max(std::abs(x),std::abs(y)),v=std::min(std::abs(x),std::abs(y));
        if(arrow(u,v))return ink;
        const float r2=x*x+y*y;
        if(r2<225){
            const float edge=std::sqrt(r2)-15;
            return glass(-5,-y/15,0,-x/15) + (edge>-.8f ? 0x00200000u : 0u);
        }
        return glass(cross(x,y),y/70,pressure,x/70);
    }
    template<class Sample> void raster(float cx,float cy,float w,float h,float scale,Sample sample){
        const int x0=std::max(0,int(cx-w)),y0=std::max(0,int(cy-h));
        const int x1=std::min(width_,int(std::ceil(cx+w))),y1=std::min(height_,int(std::ceil(cy+h)));
        for(int j=y0;j<y1;++j)for(int i=x0;i<x1;++i){
            unsigned a=0,r=0,g=0,b=0;
            for(float sy:{.25f,.75f})for(float sx:{.25f,.75f}){
                Color c=sample((i+sx-cx)/scale,(j+sy-cy)/scale);
                unsigned alpha=c>>24;
                a+=alpha;r+=alpha*((c>>16)&255);g+=alpha*((c>>8)&255);b+=alpha*(c&255);
            }
            if(!a)continue;
            auto& dest=pixels_[size_t(j)*width_+i];
            Color color=0xff000000u|((r/a)<<16)|((g/a)<<8)|(b/a);
            dest=dest?blend(dest,color,a/1020.f):((a/4)<<24)|(color&0xffffffu);
        }
    }
    void text(TouchLabel label,float x,float y,float unit,Color palette){
        const float step=unit/3;
        raster(x,y,label.width*step/2,18*step,step,[=](float a,float b)->Color{
            const int col=int(a+label.width*.5f),row=int(b+18);
            if(col<0 || col>=label.width || row<0 || row>=36)return 0;
            const int index=row*label.width+col;
            unsigned coverage=(label.data[index/4]>>(2*(index%4)))&3;
            return (coverage*85u<<24)|0xffff00u|palette;
        });
    }
    static bool icon(int i,float x,float y){
        if(i==6)return (std::abs(y-2)<1.25f&&std::abs(x)<8)||
            (std::abs(x-8)<1.25f&&y>=-7&&y<=3)||
            (std::abs(x+8-std::abs(y-2))<1.7f&&x<-1);
        if(i==7){
            const float t=std::clamp((x-2)/7,0.f,1.f);
            return (std::abs(y+2-8*t*t)<1.25f+t && x>=-8 && x<=10)||
                   (std::abs(x+8-std::abs(y+2))<1.7f&&x<-1);
        }
        if(i==8)return std::abs(rounded(x,y+2,9,6,2))<1.1f||
            (std::abs(x)<4&&std::abs(y-8)<1.1f)||(y>4&&y<8&&std::abs(x)<1);
        return (std::abs(x)<10&&std::abs(std::abs(y)+x*x*.06f-6)<1.2f)||
            x*x+y*y<7||(std::abs(x-y)<1.6f&&std::abs(y)<9);
    }
public:
    TouchArt(std::vector<Color>& pixels,int w,int h):pixels_(pixels),width_(w),height_(h){}
    void rocker(float cx,float cy,float diameter,unsigned mask){
        unsigned dir=mask&15;
        float amount=dir?((mask&(1u<<11))?.55f:1.f):0.f;
        if(!dir && (mask>>16)){dir=(mask>>12)&15;amount=(mask>>16)==1?.38f:-.16f;}

        raster(cx,cy,diameter/2,diameter/2,diameter/160,[=](float x,float y){
            return cap(x,y,dir,amount);
        });
    }
    void button(float cx,float cy,float w,float h,int i,bool on){
        const bool action=i<6;
        const float scale=(on?.966f:1.f)*(action?h/68:w/78);
        if(on)cy+=scale*1.3f;
        const Color palette=i==5?96u:i==4?192u:0u;
        const auto label=touchLabels[i-4];
        const float unit=action?h/62:w/78;
        const float iconCenter=-(label.width/3.f+4)/2;
        raster(cx,cy,w/2+4*scale,h/2+4*scale,scale,[=](float x,float y)->Color{
            if(!action){
                if(icon(i,(x-iconCenter)*1.5f,y*1.5f))return ink;
                return glass(rounded(x,y,37,14,14),y/14,on,x/37);
            }
            const float u=x/1.3f,v=(y+6)/1.3f;
            // Preserve the approved up arrow, speed lines and lightning silhouette.
            const bool jump=(v>=-11 && v<=1 && std::abs(u)<(v+11)*11/12)||
                (v>=0 && v<=6 && std::abs(u)<4)||(v>8 && v<10 && std::abs(u)<4)||
                (std::abs(std::abs(u)-8)<1 && v>4 && v<7);
            const bool bolt=(v>=-11 && v<=2 && u>=2-(v+11)*12/13 && u<5-(v+11)*.5f)||
                (v>=-3 && v<=11 && u>=-2-(v-2)*2/9 && u<=10-(v+3));
            const bool symbol=i==5?jump:bolt;
            if(symbol)return ink|palette;
            return glass(std::sqrt(x*x+y*y)-30,y/30,on,x/30)|palette;
        });
        text(label,action?cx:cx+10*scale,action?cy+15*scale:cy,unit,palette);
    }
};
}
