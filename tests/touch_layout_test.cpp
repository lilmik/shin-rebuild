#include "platform/touch_controls.hpp"
#include <cassert>

int main(){
    // Both tips taper to one point. The center elbow stays filled.
    for(float sign:{-1.f,1.f}){
        assert(shin::lightning_contains(6*sign,-12*sign));
        assert(!shin::lightning_contains(5*sign,-12*sign));
        assert(!shin::lightning_contains(7*sign,-12*sign));
        assert(shin::lightning_contains(5.25f*sign,-11*sign));
        assert(shin::lightning_contains(0,-2*sign));
    }
    shin::TouchControls t;
    for(auto [w,h]:{std::pair{667,375},std::pair{844,390},std::pair{1024,768}}){
        t.set_window_points(w,h);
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
        t.finger(2,(x-40)/w,y/h,true);
        auto pressed=t.pixels(2*w,2*h);
        const auto pose=t.pose(t.state_mask(50));
        assert(pose.dx==-1 && pose.dy==0);
        assert(pressed==pixels); // Pad animation no longer rewrites the atlas.
        t.clear();
        // Moving right while pressing and releasing either action must match
        // a complete redraw, including the untouched pad and glass shadows.
        unsigned old=2;
        t.paint(pixels,2*w,2*h,old);
        for(unsigned next:{34u,50u,18u,2u,66u,2u,130u,2u,258u,2u}){
            auto region=t.repaint(pixels,2*w,2*h,old,next);
            assert(region.w<w && region.h<h);
            t.paint(pressed,2*w,2*h,next);
            assert(pressed==pixels);
            old=next;
        }
        // The bolt is a single closed shape. No transparent seam through
        // its waist, even when the button is depressed.
        for(unsigned mask:{0u,16u}){
            t.paint(pixels,2*w,2*h,mask);
            const auto& b=keys[4];
            const int center=int((b.x+b.w/2)*2*w);
            const int middle=int((b.y+b.h/2)*2*h);
            const float scale=(mask?.966f:1.f)*b.h*2*h/68;
            const int icon=middle+int((mask?-5.3f:-6.6f)*scale);
            for(int row=icon-int(12*scale);row<=icon+int(12*scale);++row){
                int spans=0;
                bool ink=false;
                for(int col=center-int(15*scale);col<=center+int(15*scale);++col){
                    const bool filled=((pixels.at(row*2*w+col)>>8)&255)>100;
                    if(filled&&!ink)++spans;
                    ink=filled;
                }
                assert(spans==1);
            }
        }
    }
}
