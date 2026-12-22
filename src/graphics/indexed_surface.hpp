#pragma once
#include <algorithm>
#include <array>
#include <cstdint>
#include <cstring>
#include <stdexcept>
#include <vector>
namespace shin {
// Software replacement for indexed DirectDraw surfaces. Original key: 0xfe
// (00433410); palette bytes are RGB6 expanded by <<2 (00401d10).
struct IndexedSurface {
 int width=0,height=0;
 int origin_x=0,origin_y=0;
 int repeat_x=0,repeat_y=0;
 bool clip_core=false;std::vector<std::uint32_t> border_rgb;
 std::vector<std::uint8_t> wallpaper;
 std::vector<std::uint8_t> pixels;
#ifdef SHIN_HANDHELD
 // Intermediate simulation steps do not need a raster pass. Keep the last
 // complete frame intact in case the game snapshots it for the pause screen.
 bool skip_raster=false;
 bool half_sample=false;
#endif
 // Optional opaque RGB overrides for manually edited artwork. Kept separate
 // from the game's indexed pixels so edits are not quantized to the old palette.
 std::vector<std::uint32_t> color_pixels;
 struct PlayerDraw{const IndexedSurface*image;int x,y,sx,sy,w,h;bool keyed,flip;};
 std::vector<PlayerDraw> player_draws;
 void blit_player(const IndexedSurface&image,int x,int y,bool keyed=true,int sx=0,int sy=0,int w=-1,int h=-1,bool flip=false){blit(image,x,y,keyed,sx,sy,w,h,flip);player_draws.push_back({&image,x+origin_x,y+origin_y,sx,sy,w,h,keyed,flip});}
 void flush_player(){int ox=origin_x,oy=origin_y;bool clip=clip_core;origin_x=origin_y=0;clip_core=false;for(auto&d:player_draws)blit(*d.image,d.x,d.y,d.keyed,d.sx,d.sy,d.w,d.h,d.flip);player_draws.clear();origin_x=ox;origin_y=oy;clip_core=clip;}

 IndexedSurface()=default;
 IndexedSurface(int w,int h,std::uint8_t fill=0):width(w),height(h){
  if(w<0||h<0||std::uint64_t(w)*h>268435456)throw std::runtime_error("invalid surface size");
  pixels.assign(std::size_t(w)*h,fill);
 }
 void clear(std::uint8_t color=0){
  player_draws.clear();
#ifdef SHIN_HANDHELD
  if(skip_raster)return;
#endif
  std::fill(pixels.begin(),pixels.end(),color);std::fill(border_rgb.begin(),border_rgb.end(),0);
 }
 void blit(const IndexedSurface& source,int x,int y,bool keyed=true,int sx=0,int sy=0,int w=-1,int h=-1,bool flip_x=false){
#ifdef SHIN_HANDHELD
  if(skip_raster)return;
#endif
  // Preserve native UI art at one scale; extend its background outside the
  // original design rectangle using the same unscaled resource tiles.
  // 把整张 640×480 背景绘制到原点时，先补齐扩展区域。中央留给后续常规绘制，避免拉伸菜单图案。
  if(!clip_core&&(origin_x||origin_y)&&x==0&&y==0&&sx==0&&sy==0&&w<0&&h<0&&source.width==640&&source.height==480){
   for(int yy=0;yy<height;++yy)for(int xx=0;xx<width;++xx){if(xx>=origin_x&&xx<origin_x+640&&yy>=origin_y&&yy<origin_y+480)continue;
    int u=xx-origin_x,v=yy-origin_y;u=u<0?(u%32+32)%32:u>=640?608+(u-640)%32:u;v=v<0?(v%32+32)%32:v>=480?448+(v-480)%32:v;if(source.repeat_x>0){int raw=xx-origin_x;u=(raw%source.repeat_x+source.repeat_x)%source.repeat_x;}if(source.repeat_y>0){int raw=yy-origin_y;v=(raw%source.repeat_y+source.repeat_y)%source.repeat_y;}auto c=(source.wallpaper.empty()?source.pixels:source.wallpaper)[std::size_t(v)*640+u];if(!keyed||c!=254)pixels[std::size_t(yy)*width+xx]=c;
   }
  }
  x+=origin_x;y+=origin_y;
  if(w<0)w=source.width-sx;if(h<0)h=source.height-sy;
  // Clipping retains source offsets; no stretching or interpolation.
  int left=std::max(0,-x),top=std::max(0,-y);
  int right=std::min(w,width-x),bottom=std::min(h,height-y);
  // 绘制坐标已加上画布偏移，裁剪原始游戏区域时也要使用同一个偏移。
  if(clip_core){left=std::max(left,origin_x-x);top=std::max(top,origin_y-y);right=std::min(right,origin_x+640-x);bottom=std::min(bottom,origin_y+480-y); }
  if(!source.color_pixels.empty()&&border_rgb.empty())border_rgb.assign(pixels.size(),0);
  // Copy opaque tile rows directly. Keyed tiles only need the palette index
  // test when there is no true-colour layer to maintain.
  if(this!=&source&&border_rgb.empty()&&!flip_x&&left<right&&top<bottom&&sx>=-left&&sx<=source.width-right){
#ifdef SHIN_HANDHELD
   if(half_sample){
    // Only the odd samples reach the LCD in nearest-neighbor mode. Align
    // to the destination grid even for clipped sprites and odd camera offsets.
    left+=1-((x+left)&1);
    top=std::max(top,-sy);
    top+=1-((y+top)&1);
    if(left>=right)return;
    for(int j=top;j<std::min(bottom,source.height-sy);j+=2){
     const auto*src=source.pixels.data()+(sy+j)*source.width+(sx+left);
     auto*dst=pixels.data()+(y+j)*width+(x+left);
     for(int k=0;k<right-left;k+=2)if(!keyed||src[k]!=254)dst[k]=src[k];
    }
    return;
   }
#endif
   const int first=int(std::min<int64_t>(bottom,std::max<int64_t>(top,-int64_t(sy))));
   const int last=int(std::min<int64_t>(bottom,int64_t(source.height)-sy));
   for(int j=first;j<last;++j){
    const auto*src=source.pixels.data()+(sy+j)*source.width+(sx+left);
    auto*dst=pixels.data()+(y+j)*width+(x+left);
    if(!keyed)std::memcpy(dst,src,right-left);
    else for(int k=0;k<right-left;++k)if(src[k]!=254)dst[k]=src[k];
   }
   return;
  }
  for(int j=top;j<bottom;++j){int yy=sy+j;if(yy<0||yy>=source.height)continue;
   for(int i=left;i<right;++i){int xx=sx+(flip_x?w-1-i:i);if(xx<0||xx>=source.width)continue;
    auto c=source.pixels[std::size_t(yy)*source.width+xx];
    if(!keyed||c!=0xfe){auto dest=std::size_t(y+j)*width+x+i;pixels[dest]=c;
     if(!border_rgb.empty())border_rgb[dest]=source.color_pixels.empty()?0:source.color_pixels[std::size_t(yy)*source.width+xx];
    }
   }
  }
 }
};
}
