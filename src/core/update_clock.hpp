#pragma once
#include <algorithm>
#include <cstdint>
namespace shin {
// Display and UI always run at 60Hz. Only gameplay update cadence changes.
// Deadlines accumulate rather than adding rendering/sleep overhead each frame.
class UpdateClock {
 std::int64_t next_=0,interval_=0;bool started_=false;
public:
 static constexpr std::int64_t display_ns=1000000000LL/60;
 unsigned due(std::int64_t now,std::int64_t interval,bool synced_mobile=false){
  interval=std::max<std::int64_t>(1,interval);
  // 切换更新间隔时立即执行一次，后续时间点从现在起按新间隔计算。
  if(!started_||interval_!=interval){started_=true;interval_=interval;next_=now;}
  // A slightly early vsync followed by a slightly late one would otherwise
  // repeat a frame then skip a pose. Keep the original fixed-step deadlines.
  const bool paced=synced_mobile && interval==display_ns;
  const auto deadline=now+(paced?display_ns/4:0);
  // Bound catch-up on Android. A stalled driver should not trigger eight
  // complete simulation and raster passes before the next visible frame.
  const unsigned max_steps=paced?2:8;
  unsigned count=0;
  while(deadline>=next_&&count<max_steps){next_+=interval_;++count;}
  if(deadline>=next_)next_=now+interval_; // Never replay an unbounded stall backlog.
  return count;
 }
 void reset(){started_=false;}
};
}
