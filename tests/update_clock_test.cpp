#include "../src/core/update_clock.hpp"
#include <cassert>
int main(){
 for(int hz:{60,90,120}){
  shin::UpdateClock synced;
  unsigned total=0;
  for(int i=0;i<=hz*2;++i){
   const auto jitter=i==0?0:(i%2? -1500000:1500000);
   auto steps=synced.due(i*1000000000LL/hz+jitter,shin::UpdateClock::display_ns,true);
   assert(steps<=1);
   total+=steps;
  }
  assert(total==121);
 }
 shin::UpdateClock mobile;
 const auto interval=shin::UpdateClock::display_ns;
 assert(mobile.due(0,interval,true)==1);
 assert(mobile.due(13*interval,interval,true)==2);
 assert(mobile.due(13*interval+1,interval,true)==0);
 assert(mobile.due(14*interval,interval,true)==1);
 for(int ms:{8,16,32,100,209}){
  shin::UpdateClock clock;unsigned total=0;
  for(int frame=0;frame<=600;++frame)total+=clock.due(frame*shin::UpdateClock::display_ns,ms*1000000LL);
  auto expected=unsigned((600*shin::UpdateClock::display_ns)/(ms*1000000LL))+1;
  assert(total==expected);
 }
 shin::UpdateClock clock;assert(clock.due(0,16000000)==1);assert(clock.due(1000000000,16000000)==8);
 assert(clock.due(1000000001,16000000)==0);
 assert(clock.due(1000000001,32000000)==1); // Settings apply immediately.
 clock.reset();assert(clock.due(0,16000000)==1);
}
