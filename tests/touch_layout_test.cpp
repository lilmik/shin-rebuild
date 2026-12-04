#include "platform/touch_controls.hpp"
#include <cassert>
#include <cmath>
int main(){shin::TouchControls t;for(int h:{432,480,540}){auto p=t.pixels(960,h);for(auto b:t.buttons()){assert(b.w==.09f&&b.h==.13f);int x=int(b.x*960),y=int(b.y*h),w=int(b.w*960),bh=int(b.h*h),l=9999,r=-1,top=9999,bot=-1;for(int j=y;j<y+bh;++j)for(int i=x;i<x+w;++i)if(p[j*960+i]==0xffeeeeeeu){l=std::min(l,i);r=std::max(r,i);top=std::min(top,j);bot=std::max(bot,j);}assert(r>=l);assert(std::abs((l+r)-(2*x+w-1))<=1);assert(std::abs((top+bot)-(2*y+bh-1))<=1);}}}
