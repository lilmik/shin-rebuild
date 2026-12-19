#pragma once
#include <algorithm>
#include <cmath>
namespace shin {
struct ViewportLayout {
 int logical_width=640,logical_height=480,origin_x=0,origin_y=0;
 double scale=1;
 static ViewportLayout for_client(int w,int h){
  ViewportLayout out;if(w<=0||h<=0)return out;
  // 以 640×480 为基准，取宽、高两个缩放倍数中较小的一个，保证原画面完整可见。
  // 将剩余空间换算成逻辑像素，宽屏向左右扩展，窄屏向上下扩展。
  out.scale=std::min(double(w)/640,double(h)/480);
  out.logical_width=std::max(640,int(std::lround(w/out.scale)));
  out.logical_height=std::max(480,int(std::lround(h/out.scale)));
  // 原游戏坐标仍从 (0, 0) 开始。绘制时加上这组偏移，原画面就会落在扩展画布中央。
  out.origin_x=(out.logical_width-640)/2;out.origin_y=(out.logical_height-480)/2;
  return out;
 }
};
}
