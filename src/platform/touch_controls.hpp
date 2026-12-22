#pragma once
#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <map>
#include <vector>
#include "touch_art.hpp"

namespace shin {
class TouchControls {
public:
    struct Button { float x,y,w,h; unsigned key; const char* label; };
    static constexpr unsigned hide_key=0x100;
    TouchControls(){ set_window_points(667,375); }

    // All physical distances below use logical points. Only the public hit boxes
    // and SDL finger coordinates are normalized to the full drawable.
    bool set_window_points(int w,int h,float left=0,float right=0){
        if(w<=0 || h<=0 || (w==width_ && h==height_ && left==left_ && right==right_))return false;
        width_=w; height_=h; left_=left; right_=right;
        clear();
        const bool tablet=h>=600, wide=w>=740 && !tablet;
        const float scale=std::min({1.f,w/400.f,h/320.f});
        const float step=(tablet?58.f:h<360?44.f:wide?50.f:46.f)*scale;
        diameter_=3*step+8*scale;
        radius_=diameter_/2+(tablet?16:wide?14:12)*scale;
        const float margin=(tablet?36:wide?47:20)*scale;
        const float l=std::max(margin,std::min(left+8,w*.13f));
        const float r=w-std::max(margin,std::min(right+8,w*.13f));
        const float bottom=std::min({h*.15f,(tablet?85:wide?56:52)*scale,
                                     h-diameter_/2-radius_-137*scale});
        cx_=l+diameter_/2; cy_=h-bottom-diameter_/2;
        const float action=step+16*scale;
        const float top=std::min(h*.09f+19*scale,cy_-radius_-113*scale);
        auto place=[&](int i,float x,float y,float bw,float bh,unsigned key,const char* label){
            layout_[i]={(x-bw/2)/w,(y-bh/2)/h,bw/w,bh/h,key,label};
        };
        place(0,cx_-step,cy_,step,step,37,"<");
        place(1,cx_+step,cy_,step,step,39,">");
        place(2,cx_,cy_-step,step,step,38,"^");
        place(3,cx_,cy_+step,step,step,40,"v");
        const float ax=r-action/2,ay=h-bottom-action/2;
        place(4,ax,ay,action,action,32,"SPACE");
        place(5,ax,ay-action-9*scale,action,action,202,"JUMP");
        const float bw=78*scale,bh=44*scale;
        place(6,r-bw/2,top,bw,bh,13,"ENTER");
        place(7,l+bw/2,top,bw,bh,27,"ESC");
        place(8,l+bw/2,top+45*scale,bw,bh,121,"DISPLAY");
        place(9,l+bw/2,top+90*scale,bw,bh,hide_key,"HIDE");
        return true;
    }

    bool hidden()const{return hidden_;}
    std::vector<Button> buttons()const{
        return {layout_.begin(),layout_.end()};
    }
    void clear(){
        fingers_.clear();
        // Rotation and focus loss cancel the rebound too.
        direction_=previous_=0;
        changed_=0;
    }
    void finger(int64_t id,float x,float y,bool down){
        if(!down){fingers_.erase(id);return;}
        if(fingers_.count(id)){move(id,x,y);return;}
        // Consume the whole gesture on both transitions, including later motion.
        if(contains(layout_[9],x,y)){
            hidden_=!hidden_;
            fingers_[id]={false,hide_key};
            return;
        }
        const float dx=x*width_-cx_,dy=y*height_-cy_;
        const bool pad=dx*dx+dy*dy<=radius_*radius_;
        fingers_[id]={pad,0};
        move(id,x,y);
    }
    void move(int64_t id,float x,float y){
        auto it=fingers_.find(id);
        if(it==fingers_.end() || it->second.key==hide_key)return;
        auto& finger=it->second;
        if(!finger.pad){
            finger.key=0;
            for(int i=4;i<9;++i)if(contains(layout_[i],x,y)){finger.key=layout_[i].key;break;}
            return;
        }
        const float dx=x*width_-cx_,dy=y*height_-cy_;
        const float dist=std::hypot(dx,dy);
        if(dist<diameter_*.08f || dist>radius_+diameter_*.04f){finger.key=0;return;}
        // Keep the previous sector near a diagonal to avoid jitter under a thumb.
        const bool same=(finger.key==37&&dx<0)||(finger.key==39&&dx>0)||
                        (finger.key==38&&dy<0)||(finger.key==40&&dy>0);
        if(same && std::abs(std::abs(dx)-std::abs(dy))<diameter_*.045f)return;
        finger.key=std::abs(dx)>std::abs(dy)?(dx<0?37:39):(dy<0?38:40);
    }
    bool held(unsigned key)const{
        if(key==hide_key)return false;
        for(const auto& entry:fingers_)if(entry.second.key==key)return true;
        return false;
    }

    // The low four bits select the arms. Brief intermediate poses give the
    // rocker travel and rebound without changing the timing of game input.
    uint32_t state_mask(uint32_t now=0){
        unsigned mask=0;
        for(int i=0;i<9;++i)if(held(layout_[i].key))mask|=1u<<i;
        const unsigned direction=mask&15;
        if(direction!=direction_){
            previous_=direction_;direction_=direction;changed_=now;
        }
        unsigned age=now-changed_;
        if(direction && age<32)mask|=1u<<11;
        if(!direction && previous_ && age<90)
            mask|=(previous_<<12)|((age<35?1u:2u)<<16);
        return mask;
    }

    // Only button bits affect the texture. Rocker movement is sampled on the GPU.
    static constexpr unsigned button_bits=0x1f0;
    struct RockerPose { float x,y,sx,sy,dx,dy; };
    RockerPose pose(unsigned mask)const{
        unsigned dir=mask&15;
        float amount=dir?((mask&(1u<<11))?.55f:1.f):0.f;
        if(!dir && (mask>>16)){dir=(mask>>12)&15;amount=(mask>>16)==1?.38f:-.16f;}
        return {cx_/width_,cy_/height_,160*width_/diameter_,160*height_/diameter_,
                (int((dir>>1)&1)-int(dir&1))*amount,
                (int((dir>>3)&1)-int((dir>>2)&1))*amount};
    }
    void paint(std::vector<uint32_t>& out,int w,int h,unsigned mask)const{
        out.assign(size_t(w)*h,0);
        if(hidden_)return;
        TouchArt art(out,w,h);
        art.rocker(cx_*w/width_,cy_*h/height_,diameter_*w/width_);
        for(int i=4;i<10;++i){
            auto b=layout_[i];
            art.button((b.x+b.w/2)*w,(b.y+b.h/2)*h,b.w*w,b.h*h,i,mask&(1u<<i));
        }
    }
    struct Region { int x,y,w,h; };
    // Include the feathered edge and pressed offset of the changed button.
    Region repaint(std::vector<uint32_t>& out,int w,int h,uint32_t before,uint32_t mask)const{
        const auto diff=before^mask;
        if(!hidden_ && out.size()==size_t(w)*h && diff && !(diff&(diff-1)) && (diff&button_bits)){
            int i=4;
            while((1u<<i)!=diff)++i;
            const auto& b=layout_[i];
            const float x=(b.x+b.w/2)*w,y=(b.y+b.h/2)*h;
            const float rx=(i<6 ? b.h*h*.51f : b.w*w*41/78)+1;
            const float ry=(i<6 ? b.h*h*.51f : b.w*w*20/78)+1;
            const int l=std::max(0,int(x-rx)),r=std::min(w,int(std::ceil(x+rx)));
            const int t=std::max(0,int(y-ry)),bottom=std::min(h,int(std::ceil(y+ry)));
            for(int j=t;j<bottom;++j)
                std::fill(out.begin()+size_t(j)*w+l,out.begin()+size_t(j)*w+r,0);
            TouchArt(out,w,h).button(x,y,b.w*w,b.h*h,i,mask&diff);
            return {l,t,r-l,bottom-t};
        }
        paint(out,w,h,mask);
        return {0,0,w,h};
    }
    std::vector<uint32_t> pixels(int w=960,int h=540){
        std::vector<uint32_t> out;
        paint(out,w,h,state_mask());
        return out;
    }
private:
    struct Finger{bool pad;unsigned key;};
    std::map<int64_t,Finger> fingers_;
    std::array<Button,10> layout_{};
    int width_=0,height_=0;
    float left_=0,right_=0,cx_=0,cy_=0,radius_=0,diameter_=0;
    bool hidden_=false;
    unsigned previous_=0,direction_=0;
    uint32_t changed_=0;
    static bool contains(const Button& b,float x,float y){
        return x>=b.x && x<b.x+b.w && y>=b.y && y<b.y+b.h;
    }
};
}
