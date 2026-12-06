#include "Grass195.h"
#include <windows.h>
#include <atomic>
#include <cstring>
#include <unordered_map>
namespace Grass195 {namespace {
SRWLOCK lock=SRWLOCK_INIT;
std::unordered_map<ID3D12GraphicsCommandList*,bool> lists;
std::atomic<bool> enabled{},stopping{};
std::atomic<uint64_t> skipped{};
wchar_t ini[32768]{};LogFn print{};uint64_t lastPoll{},nextLog{};
// User-marked VS c4e6b4bdea4c7bad (14832 bytes). Match the embedded
// DXBC128-bit content digest plus size; no address-based shader cache.
bool grass(void* shader){
 if(!shader)return false;
 __try{
  auto blob=*reinterpret_cast<const unsigned char**>(static_cast<unsigned char*>(shader)+0xa28);
  if(!blob)return false;
  auto code=*reinterpret_cast<const unsigned char* const*>(blob+8);
  auto bytes=*reinterpret_cast<const size_t*>(blob+0x10);
  constexpr unsigned char digest[]={0x8a,0x55,0x1a,0x70,0x94,0xfe,0x21,0xf1,0x26,0x48,0x51,0xb1,0x5b,0x8b,0x9b,0x88};
  return bytes==14832&&code&&!memcmp(code,"DXBC",4)&&!memcmp(code+4,digest,16)&&
   *reinterpret_cast<const unsigned*>(code+24)==14832;
 }__except(EXCEPTION_EXECUTE_HANDLER){return false;}
}
}
void Initialize(const wchar_t* directory,LogFn log){
 print=log;swprintf_s(ini,L"%s\\RequiemVR.ini",directory);Poll();
}
void Poll(){
 auto now=GetTickCount64();if(lastPoll&&now-lastPoll<250)return;lastPoll=now;
 bool on=GetPrivateProfileIntW(L"Effects",L"DisableGrass",0,ini)!=0;
 if(on!=enabled.exchange(on)&&print)print("GRASS195 DisableGrass=%d exact marked VS=c4e6b4bdea4c7bad",on);
 if(print&&now>=nextLog){nextLog=now+10000;print("GRASS195 disabled=%d skippedDraws=%llu",enabled.load(),skipped.load());}
}
void Native(ID3D12GraphicsCommandList* list,unsigned stage,void* shader){
 if(!list||(stage!=1&&stage!=5))return;
 bool matches=stage==1&&grass(shader);
 AcquireSRWLockExclusive(&lock);if(lists.size()<2048||lists.contains(list))lists[list]=matches;ReleaseSRWLockExclusive(&lock);
}
void Compute(ID3D12GraphicsCommandList* list){Reset(list);}
void Reset(ID3D12GraphicsCommandList* list){AcquireSRWLockExclusive(&lock);lists.erase(list);ReleaseSRWLockExclusive(&lock);}
void Forget(ID3D12GraphicsCommandList* list){Reset(list);}
bool Suppress(ID3D12GraphicsCommandList* list){
 if(!enabled.load(std::memory_order_relaxed)||stopping.load(std::memory_order_relaxed))return false;
 AcquireSRWLockShared(&lock);auto i=lists.find(list);bool skip=i!=lists.end()&&i->second;ReleaseSRWLockShared(&lock);
 if(skip)++skipped;return skip;
}
void Stop(){stopping=true;}
}
