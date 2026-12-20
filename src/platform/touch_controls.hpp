#pragma once
#include <map>
#include <vector>
#include <cstdint>
#include <algorithm>
namespace shin {
// Coordinates are normalized to the full drawable, independent of game camera.
class TouchControls {
 struct Point {float x,y;};
 std::map<int64_t,Point> fingers_;
public:
 struct Button {float x,y,w,h;unsigned key;const char*label;};
 bool menu_=false;
#ifdef SHIN_IOS
 int width_pt=0,height_pt=0;
 float left_pt=0,right_pt=0;
 bool wide_phone()const{return height_pt>=450&&height_pt<600&&width_pt>=height_pt&&width_pt<=1.6f*height_pt;}
 bool compact_controls()const{return std::min(width_pt,height_pt)>=600||wide_phone();}
 bool set_window_points(int w,int h,float left=0,float right=0){
  if(w<=0||h<=0||(width_pt==w&&height_pt==h&&left==left_pt&&right==right_pt))return false;
  width_pt=w;height_pt=h;left_pt=left;right_pt=right;
  clear();
  return true;
 }
#endif
 std::vector<Button> buttons()const{std::vector<Button> layout{
 {.02f,.66f,.09f,.13f,37,"<"},{.20f,.66f,.09f,.13f,39,">"},
 {.11f,.53f,.09f,.13f,38,"^"},{.11f,.79f,.09f,.13f,40,"v"},
 {.89f,.76f,.09f,.13f,32,"SPACE"},{.89f,.54f,.09f,.13f,202,"JUMP"},
 {.89f,.10f,.09f,.13f,13,"ENTER"},{.02f,.04f,.09f,.13f,27,"ESC"},
 {.02f,.20f,.09f,.13f,121,"DISPLAY"}};
#ifdef SHIN_IOS
 // Anchor large-screen controls in points, then normalize once for both
 // drawing and hit testing. Keep the compact phone layout when folded.
 if(compact_controls()){
  auto place=[&](Button& b,float x,float y,float w,float h){
   b.x=x/width_pt;b.y=y/height_pt;b.w=w/width_pt;b.h=h/height_pt;
  };
  const float d=wide_phone()?52:56,bottom=std::max(64.f,height_pt*.13f);
  // Keep the controls within thumb reach even with large camera insets.
  const float margin=32;
  const float edge=std::clamp(left_pt+8,margin,40.f);
  const float top=height_pt-bottom-3*d,right=width_pt-std::clamp(right_pt+8,margin,40.f)-68;
  place(layout[0],edge,top+d,d,d);
  place(layout[1],edge+2*d,top+d,d,d);
  place(layout[2],edge+d,top,d,d);
  place(layout[3],edge+d,top+2*d,d,d);
  place(layout[4],right,top+2*d-12,68,d);
  place(layout[5],right,top+d-32,68,d);
  place(layout[6],right,44,68,46);
  place(layout[7],edge,44,68,46);
  place(layout[8],edge,102,68,46);
  return layout;
 }
 // Keep the controls clear of the XR notch in either landscape orientation.
 // Both drawing and hit testing use these same normalized coordinates.
 for(auto& b:layout)b.x+=b.x<.5f?.04f:-.04f;
#endif
 return layout;
 }
 void context(bool menu){menu_=menu;}
 // 按触点编号保存当前位置。移开一根手指时，落在同一按键上的其他手指仍然有效。
 void finger(int64_t id,float x,float y,bool down){if(down)fingers_[id]={x,y};else fingers_.erase(id);}
 void clear(){fingers_.clear();}
 // 按钮包含左边和上边，排除右边和下边，避免共用边界的按键同时命中。
 bool held(unsigned key)const{for(auto&b:buttons())if(b.key==key)for(auto&f:fingers_)if(f.second.x>=b.x&&f.second.x<b.x+b.w&&f.second.y>=b.y&&f.second.y<b.y+b.h)return true;return false;}
 // 低位按按钮排列顺序编码，与虚拟键码无关。第 29 位单独记录菜单状态。
 uint32_t state_mask()const{uint32_t mask=(menu_?1u<<29:0);unsigned i=0;for(auto&b:buttons()){if(held(b.key))mask|=uint32_t(1)<<i;++i;}return mask;}
 std::vector<uint32_t> pixels(int w=960,int h=540)const{
  std::vector<uint32_t>out(size_t(w)*h,0);
  const char*letters="ABCDEFGHIJKLMNOPQRSTUVWXYZ<>^v";
  const unsigned char glyph[][5]={{126,17,17,17,126},{127,73,73,73,54},{62,65,65,65,34},{127,65,65,34,28},{127,73,73,73,65},{127,9,9,9,1},{62,65,73,73,122},{127,8,8,8,127},{0,65,127,65,0},{32,64,65,63,1},{127,8,20,34,65},{127,64,64,64,64},{127,2,12,2,127},{127,4,8,16,127},{62,65,65,65,62},{127,9,9,9,6},{62,65,81,33,94},{127,9,25,41,70},{70,73,73,73,49},{1,1,127,1,1},{63,64,64,64,63},{31,32,64,32,31},{127,32,24,32,127},{99,20,8,20,99},{3,4,120,4,3},{97,81,73,69,67},{8,20,34,0,0},{34,20,8,0,0},{4,2,1,2,4},{1,2,4,2,1}};
  for(auto&b:buttons()){int x=int(b.x*w),y=int(b.y*h),bw=int(b.w*w),bh=int(b.h*h);bool on=held(b.key);for(int j=0;j<bh;++j)for(int i=0;i<bw;++i){bool edge=i<2||j<2||i>=bw-2||j>=bh-2;out[size_t(y+j)*w+x+i]=edge?0xbbb0bac8u:on?0xb04488ccu:0x70202c40u;}
   int minx=10000,miny=10000,maxx=-1,maxy=-1;
   auto visit=[&](auto plot){for(int c=0;b.label[c];++c){const char*at=std::find(letters,letters+sizeof(glyph)/5,b.label[c]);if(at==letters+sizeof(glyph)/5)continue;for(int i=0;i<5;++i)for(int j=0;j<7;++j)if(glyph[at-letters][i]&(1<<j))plot(c*6+i,j);}};
   visit([&](int i,int j){minx=std::min(minx,i);maxx=std::max(maxx,i);miny=std::min(miny,j);maxy=std::max(maxy,j);});
   if(maxx>=0){int scale=std::max(1,std::min((bw-4)/41,(bh-4)/7));
#ifdef SHIN_IOS
    if(compact_controls()){
     const int target=b.key>=37&&b.key<=40?bh/3:bh/5;
     scale=std::max(1,std::min((bw-8)/(maxx-minx+1),(target+(maxy-miny)/2)/(maxy-miny+1)));
    }
#endif
    int ox=x+(bw-(maxx-minx+1)*scale)/2,oy=y+(bh-(maxy-miny+1)*scale)/2;
    visit([&](int i,int j){for(int dy=0;dy<scale;++dy)for(int dx=0;dx<scale;++dx){int px=ox+(i-minx)*scale+dx,py=oy+(j-miny)*scale+dy;if(px>=0&&px<w&&py>=0&&py<h)out[size_t(py)*w+px]=0xffeeeeeeu;}});
   }
  }return out;
 }
};
}
