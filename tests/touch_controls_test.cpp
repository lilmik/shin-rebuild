#include "platform/touch_controls.hpp"
#include <cassert>

int main(){
    shin::TouchControls t;
    auto keys=t.buttons();
    assert(keys.size()==9);
    auto press=[&](int id,int index){
        auto b=keys.at(index);
        t.finger(id,b.x+b.w/2,b.y+b.h/2,true);
    };
    press(1,0);press(2,5);
    assert(t.held(37)&&t.held(202)&&!t.held(32));
    press(3,5);
    t.finger(2,0,0,false);
    assert(t.held(202));
    const auto start=t.state_mask(100);
    const auto down=t.state_mask(150);
    assert(start!=down && t.state_mask(250)==down);
    t.finger(1,0,0,false);
    assert(!t.held(37)&&t.held(202));
    assert(t.state_mask(260)!=t.state_mask(310));
    assert(t.state_mask(360)==(1u<<5));
    t.clear();

    // An ordinary touch or a slide across DISPLAY must never hide the controls.
    t.finger(4,59.f/667,143.f/375,true);
    assert(!t.hidden());
    t.controller(true);
    keys=t.buttons();
    assert(keys.size()==10 && keys[9].key==shin::TouchControls::hide_key);
    assert(keys[9].y>=keys[8].y+keys[8].h);
    press(1,8);
    assert(t.held(121));
    t.move(1,keys[9].x+.01f,keys[9].y+.01f);
    assert(!t.hidden()&&!t.held(121));
    press(2,4);press(3,9);
    assert(t.hidden() && t.buttons().empty() && !t.held(32));
    auto blank=t.pixels();
    assert(std::all_of(blank.begin(),blank.end(),[](auto p){return p==0;}));
    t.move(3,.1f,.1f);t.finger(3,0,0,false);
    assert(t.hidden());
    press(4,5);
    assert(!t.hidden()&&!t.held(202));
    t.move(4,keys[4].x+.01f,keys[4].y+.01f);
    assert(!t.held(32));
    t.finger(4,0,0,false);
    press(4,5);
    assert(t.held(202));
    press(5,9);
    t.controller(false);
    assert(!t.hidden() && !t.held(202) && t.buttons().size()==9);
    press(6,4);
    assert(t.held(32)&&!t.held(13));
}
