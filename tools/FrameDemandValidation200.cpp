#include "FrameDemand200.h"
#include <thread>
#include <future>
#include <cstdio>
#include <stdexcept>
namespace {void check(bool v,const char* why){if(!v)throw std::runtime_error(why);}}
int main(){try{
 FrameDemand200::Demand d;check(d.Initialize(),"create event");check(!d.TryClaim(),"invented demand");check(!d.WaitClaim(5),"idle timeout claimed");
 d.Offer(true);check(d.TryClaim(),"immediate claim");check(!d.WaitClaim(5),"stale event double-claimed");d.Offer(false);check(!d.WaitClaim(5),"shouldRender=false claimed");
 HANDLE ack=CreateEventW(nullptr,FALSE,TRUE,nullptr);check(ack,"ack event");std::atomic<unsigned> payload{},failure{};
 std::thread producer([&]{for(unsigned i=1;i<=256;++i){if(WaitForSingleObject(ack,2000)!=WAIT_OBJECT_0){failure=1;return;}payload=i;d.Offer(true);}});
 for(unsigned i=1;i<=256;++i){if(!d.WaitClaim(2000)||payload.load()!=i||d.TryClaim()){failure=2;SetEvent(ack);break;}SetEvent(ack);}
 producer.join();CloseHandle(ack);check(!failure.load(),"threaded demand/payload ordering");
 FrameDemand200::Demand competing;check(competing.Initialize(),"second event");std::atomic<unsigned> claims{};std::thread one([&]{if(competing.WaitClaim(100))++claims;});std::thread two([&]{if(competing.WaitClaim(100))++claims;});competing.Offer(true);one.join();two.join();check(claims==1,"two consumers claimed one frame");
 std::promise<void> entered;bool stoppedClaim=true;std::thread waiter([&]{entered.set_value();stoppedClaim=d.WaitClaim(5000);});entered.get_future().wait();Sleep(5);auto start=GetTickCount64();d.Stop();waiter.join();check(!stoppedClaim&&GetTickCount64()-start<500,"stop did not wake waiter");d.Offer(true);check(!d.TryClaim()&&!d.WaitClaim(1),"demand revived after stop");
 puts("PACING200 PASS actual Win32 event, immediate/stale/no-render claims,256 threaded payloads,competing consumers,timeout and stop wake; one pair per demand");return 0;
 }catch(const std::exception& e){printf("PACING200 FAIL %s\n",e.what());return 1;}}
