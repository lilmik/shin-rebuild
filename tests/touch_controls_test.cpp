#include "platform/touch_controls.hpp"
#include <cassert>
int main(){shin::TouchControls t;assert(t.buttons().size()==9);t.finger(1,.05f,.72f,true);t.finger(2,.93f,.82f,true);assert(t.held(37)&&t.held(32));t.clear();t.finger(1,.93f,.15f,true);assert(t.held(13));t.clear();t.finger(1,.05f,.08f,true);assert(t.held(27));t.clear();t.finger(1,.05f,.23f,true);assert(t.held(121));auto p=t.pixels();for(int y=0;y<540;++y)for(int x=245;x<844;++x)assert(p[y*960+x]==0);}
