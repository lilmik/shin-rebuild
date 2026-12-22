#include "platform/touch_controls.hpp"
#include <cassert>

int main(){
    shin::TouchControls t;
    auto keys=t.buttons();
    assert(keys.size()==10);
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

    assert(keys[9].key==shin::TouchControls::hide_key);
    assert(keys[9].y>=keys[8].y+keys[8].h);
    press(1,8);
    assert(t.held(121));
    t.move(1,keys[9].x+.01f,keys[9].y+.01f);
    assert(!t.hidden()&&!t.held(121));
    t.clear();
    press(2,1);
    press(3,9);
    assert(t.hidden() && t.held(39) && !t.held(shin::TouchControls::hide_key));
    auto blank=t.pixels();
    assert(std::all_of(blank.begin(),blank.end(),[](auto p){return p==0;}));
    t.move(3,keys[4].x+.01f,keys[4].y+.01f);
    assert(!t.held(32));
    t.finger(3,0,0,false);
    press(4,5);
    assert(t.hidden() && t.held(202) && t.held(39));
    t.move(2,keys[0].x+keys[0].w/2,keys[0].y+keys[0].h/2);
    assert(t.held(37)&&!t.held(39));
    t.finger(4,0,0,false);
    t.finger(2,0,0,false);
    t.clear();
    assert(t.hidden() && t.buttons().size()==10);
    for(int i=0;i<9;++i){
        press(6,i);
        assert(t.hidden() && t.held(keys[i].key));
        t.finger(6,0,0,false);
    }
    t.finger(7,.5f,.5f,true);
    assert(t.hidden());
    press(8,4);
    press(9,9);
    assert(!t.hidden() && t.held(32));
}
