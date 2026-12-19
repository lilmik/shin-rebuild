#pragma once
#include <future>
#include <chrono>
#include <utility>
namespace shin {
// Only the worker touches resources while the owner pumps platform events.
// Joining before return (including exceptions) keeps referenced owners alive.
template<class Work,class Pump> auto loading_task(Work work,Pump pump){
 auto pending=std::async(std::launch::async,std::move(work));
 // 等待期间主线程只处理平台事件。资源由工作线程独占，完成后由 get() 返回结果或重新抛出异常。
 while(pending.wait_for(std::chrono::milliseconds(5))!=std::future_status::ready)pump();
 return pending.get();
}
}
