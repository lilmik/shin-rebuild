#define SHIN_IOS
#include "platform/touch_controls.hpp"
#include <cassert>
#include <cmath>

int main(){
    shin::TouchControls t;
    t.controller(true);
    for(auto [w,h]:{std::pair{568,320},std::pair{667,375},std::pair{844,390},
                     std::pair{896,414},std::pair{678,466},std::pair{951,669},
                     std::pair{1024,768},std::pair{1180,820},std::pair{1366,1024}}){
        for(auto [left,right]:{std::pair{0,0},std::pair{70,0},std::pair{0,70}}){
            assert(t.set_window_points(w,h,left,right));
            assert(!t.set_window_points(w,h,left,right));
            assert(!t.held(37)&&!t.held(202));
            auto buttons=t.buttons();
            for(auto b:buttons){
                assert(b.x>=0 && b.y>=0 && b.x+b.w<=1 && b.y+b.h<=1);
                assert(b.w*w>=43.99f && b.h*h>=43.99f);
                if(b.key==shin::TouchControls::hide_key)continue;
                t.finger(1,b.x+b.w/2,b.y+b.h/2,true);
                for(auto other:buttons)assert(t.held(other.key)==(other.key==b.key));
                t.clear();
            }
            for(int i:{0,5})t.finger(i,buttons[i].x+.01f,buttons[i].y+.01f,true);
            assert(t.held(37)&&t.held(202));
        }
    }
}
