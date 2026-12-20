#define SHIN_IOS
#include "platform/touch_controls.hpp"
#include <cassert>
#include <cmath>

int main(){
 shin::TouchControls touch;
 for(auto [w,h]:{std::pair{951,669},std::pair{1180,820},std::pair{1366,1024}}){
  assert(touch.set_window_points(w,h));
  assert(!touch.set_window_points(w,h));
  const auto buttons=touch.buttons();
  for(auto b:buttons){
   assert(b.x>=0 && b.y>=0 && b.x+b.w<=1 && b.y+b.h<=1);
   assert(b.w*w>=44 && b.h*h>=44);
   if(b.key>=37 && b.key<=40){
    assert(std::abs(b.w*w-56)<0.001 && std::abs(b.h*h-56)<0.001);
   }
   touch.finger(1,b.x+b.w/2,b.y+b.h/2,true);
   for(auto other:buttons)assert(touch.held(other.key)==(other.key==b.key));
   touch.clear();
  }
  for(int i:{0,5})touch.finger(i,buttons[i].x+.01f,buttons[i].y+.01f,true);
  assert(touch.held(37) && touch.held(202));
  const int tw=std::min(1920,w*3/2),th=tw*h/w;
  const auto pixels=touch.pixels(tw,th);
  for(auto b:buttons){
   int ink=0;
   for(int y=int(b.y*th);y<int(b.y*th)+int(b.h*th);++y)
    for(int x=int(b.x*tw);x<int(b.x*tw)+int(b.w*tw);++x)
     ink+=pixels.at(y*tw+x)==0xffeeeeeeu;
   assert(ink>0);
  }
 }
 for(auto [left,right]:{std::pair{70,0},std::pair{0,70}}){
  assert(touch.set_window_points(678,466,left,right));
  assert(!touch.held(37) && !touch.held(202));
  for(auto b:touch.buttons()){
   assert(b.x*678>=31 && (b.x+b.w)*678<=678-31);
   if(b.key==37)assert(b.x*678<=40.01f);
   if(b.key==40)assert(b.y+b.h<.87f);
   if(b.key==32)assert((1-b.x-b.w)*678<=40.01f);
   touch.finger(1,b.x+b.w/2,b.y+b.h/2,true);
   assert(touch.held(b.key));
   touch.clear();
  }
 }
 for(auto [w,h]:{std::pair{852,393},std::pair{896,414}}){
  touch.set_window_points(w,h);
  assert(!touch.held(37) && !touch.held(202));
  auto b=touch.buttons().front();
  assert(b.w==.09f && b.h==.13f);
 }
}
