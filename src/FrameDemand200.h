#pragma once
#include <windows.h>
#include <atomic>
#include <cstdint>
namespace FrameDemand200 {
// One native pair per XR demand, identical to the existing atomic flag. The
// event avoids millisecond polling; it never changes GPU waits or pair lifetime.
class Demand {
 HANDLE event{};std::atomic<bool> wanted{},stopping{};
public:
 Demand()=default;Demand(const Demand&)=delete;Demand& operator=(const Demand&)=delete;
 ~Demand(){if(event)CloseHandle(event);}
 bool Initialize(){if(event)return false;event=CreateEventW(nullptr,FALSE,FALSE,nullptr);return event!=nullptr;}
 void Offer(bool render){if(stopping.load())return;wanted.store(render);if(render&&event)SetEvent(event);}
 bool TryClaim(){bool expected=true;return !stopping.load()&&wanted.compare_exchange_strong(expected,false);}
 bool WaitClaim(unsigned timeout){
  if(TryClaim())return true;if(!event||stopping.load()||!timeout)return false;
  const auto deadline=GetTickCount64()+timeout;
  while(!stopping.load()){
   auto now=GetTickCount64();if(now>=deadline)return false;
   if(WaitForSingleObject(event,DWORD(deadline-now))!=WAIT_OBJECT_0)return false;
   if(TryClaim())return true; // A stale event is not another demand.
  }
  return false;
 }
 void Stop(){stopping=true;wanted=false;if(event)SetEvent(event);}
 // The event remains alive after Stop until module/process destruction, so a
 // render-thread wait can exit without racing a CloseHandle on the XR thread.
};
}
