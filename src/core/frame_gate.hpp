#pragma once
#include <cstdint>
#include <cstring>
namespace shin {
// Reconstructed from 00433890. Defaults are neutral; caller loads initial globals.
struct FrameGate {
 std::int32_t speed=1,delta=0,effective=1,count=0;
 bool present_flag=false;
 // 用无符号运算保留低 32 位，再按原位模式读回有符号值，复现计数器回绕。
 static std::int32_t wrap(std::uint32_t x){std::int32_t out;std::memcpy(&out,&x,4);return out;}
 template<class Update,class HideCursor,class Present>
 void tick(Update update,HideCursor hide,Present present){
 effective=speed;if(speed!=1)effective=wrap(std::uint32_t(speed)-std::uint32_t(delta));
 // 每次都更新游戏逻辑，只有计数周期的第一步提交画面。判断依据是递增前的计数值。
 update();present_flag=count==0;count=wrap(std::uint32_t(count)+1u);
 if(effective<=count)count=0;hide();if(present_flag)present();
 }
};
}
