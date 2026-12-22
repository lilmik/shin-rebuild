#include "platform/touch_controls.hpp"
#include <cassert>

int main(){
    shin::TouchControls t;
    for(auto [w,h]:{std::pair{667,375},std::pair{844,390},std::pair{1024,768}}){
        t.set_window_points(w,h);
        t.controller(true);
        auto keys=t.buttons();
        const float x=(keys[2].x+keys[2].w/2)*w,y=(keys[0].y+keys[0].h/2)*h;
        const float radius=keys[0].w*w*1.5f+4+(w==667?12:w==844?14:16);
        assert((keys[9].y+keys[9].h)*h<=y-radius);
        t.finger(1,x/w,y/h,true);
        for(int i=0;i<4;++i){
            const float dx=i==0?-1:i==1?1:0,dy=i==2?-1:i==3?1:0;
            // A fresh press just outside the illustrated cross is still valid.
            t.finger(1,0,0,false);
            t.finger(1,(x+dx*(radius-1))/w,(y+dy*(radius-1))/h,true);
            assert(t.held(keys[i].key));
            t.move(1,x/w,y/h);
            assert(!t.held(keys[i].key));
        }
        t.move(1,(x+30)/w,(y+10)/h);
        t.move(1,(x+30)/w,(y+31)/h);
        assert(t.held(39)&&!t.held(40));
        t.move(1,(x+10)/w,(y+31)/h);
        assert(t.held(40)&&!t.held(39));
        t.clear();
        auto pixels=t.pixels(2*w,2*h);
        assert(!pixels.front());
        for(const auto& b:keys){
            const int px=int((b.x+b.w/2)*2*w),py=int((b.y+b.h/2)*2*h);
            assert(pixels.at(py*2*w+px)>>24);
        }
        const int pivot=int(y*2)*2*w+int(x*2);
        assert((pixels.at(pivot)>>24)==255);
        // Sample the glass between the central hub and the solid arrow.
        const int offset=int(2*(keys[0].w*w*3+8)*23/160);
        assert((pixels.at(pivot-offset)&255)==0);
        t.finger(2,(x-40)/w,y/h,true);
        auto pressed=t.pixels(2*w,2*h);
        assert((pressed.at(pivot-offset)&255)>0);
        assert((pressed.at(pivot+offset)&255)==0);
        t.clear();
    }
}
