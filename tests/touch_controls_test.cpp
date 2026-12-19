#include "platform/touch_controls.hpp"
#include <cassert>
int main(){
 shin::TouchControls t;
 assert(t.buttons().size()==9);
 t.finger(1,.05f,.72f,true);
 t.finger(2,.93f,.82f,true);
 assert(t.held(37)&&t.held(32));
 t.clear();
 t.finger(1,.93f,.15f,true);
 assert(t.held(13));
 t.clear();
 t.finger(1,.05f,.08f,true);
 assert(t.held(27));
 t.clear();
 t.finger(1,.05f,.23f,true);
 assert(t.held(121));
 // The right arrow occupies 20% through 29% of the full width.
 const auto buttons=t.buttons();
 for(int h:{540,960*1236/2232,960*1320/2232}){
  auto pixels=t.pixels(960,h);
  for(int y=0;y<h;++y){
   for(int x=0;x<960;++x){
    bool covered=false;
    for(const auto& b:buttons){
     int left=int(b.x*960),top=int(b.y*h);
     if(x>=left && x<left+int(b.w*960) && y>=top && y<top+int(b.h*h)){
      covered=true;
      break;
     }
    }
    assert((pixels[y*960+x]!=0)==covered);
   }
  }
 }
}
