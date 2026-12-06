#include "Mist204.h"
#include <windows.h>
#include <atomic>
#include <unordered_map>
#include <cstdio>
#include <cstring>
namespace Mist204 {namespace {
SRWLOCK lock=SRWLOCK_INIT;std::unordered_map<ID3D12GraphicsCommandList*,bool> lists;
std::atomic<bool> disabled{true},stopping{};std::atomic<uint64_t> skipped{};LogFn print{};wchar_t ini[32768]{};uint64_t lastPoll{},nextLog{};
bool target(void* shader){if(!shader)return false;__try{auto blob=*reinterpret_cast<const unsigned char**>(static_cast<unsigned char*>(shader)+0xaa8);if(!blob)return false;auto code=*reinterpret_cast<const unsigned char* const*>(blob+8);auto bytes=*reinterpret_cast<const size_t*>(blob+0x10);constexpr unsigned char id[]={0x44,0x58,0x42,0x43,0x76,0x4e,0xc5,0x44,0x84,0xe6,0xad,0x37,0x36,0x4a,0x57,0x6c,0xcc,0x82,0x69,0xe6};return bytes==12496&&code&&!memcmp(code,id,sizeof(id))&&*reinterpret_cast<const unsigned*>(code+24)==12496;}__except(EXCEPTION_EXECUTE_HANDLER){return false;}}
}
void Initialize(uintptr_t,const wchar_t* directory,LogFn log){print=log;swprintf_s(ini,L"%s\\RequiemVR.ini",directory);stopping=false;Poll();if(print)print("snapshot MIST214 exact marked mist PS614a25cedc0672c0 disabled=%u; DisableMistParticles defaults1, set0 to restore; INI only",disabled.load());}
void Native(ID3D12GraphicsCommandList* list,unsigned stage,void* shader,void*){if(!list||stopping||(stage!=0&&stage!=5))return;bool match=stage==0&&target(shader);AcquireSRWLockExclusive(&lock);if(lists.size()<2048||lists.contains(list))lists[list]=match;ReleaseSRWLockExclusive(&lock);}
void Viewports(ID3D12GraphicsCommandList*,UINT,const D3D12_VIEWPORT*){}
void Scissors(ID3D12GraphicsCommandList*,UINT,const D3D12_RECT*){}
void Reset(ID3D12GraphicsCommandList* list){AcquireSRWLockExclusive(&lock);lists.erase(list);ReleaseSRWLockExclusive(&lock);}
void Forget(ID3D12GraphicsCommandList* list){Reset(list);}
bool Suppress(ID3D12GraphicsCommandList* list){if(stopping.load(std::memory_order_relaxed)||!disabled.load(std::memory_order_relaxed))return false;bool match=false;AcquireSRWLockShared(&lock);auto i=lists.find(list);if(i!=lists.end())match=i->second;ReleaseSRWLockShared(&lock);if(match)++skipped;return match;}
void Poll(){auto now=GetTickCount64();if(lastPoll&&now-lastPoll<250)return;lastPoll=now;bool on=GetPrivateProfileIntW(L"Effects",L"DisableMistParticles",1,ini)!=0;if(on!=disabled.exchange(on)&&print)print("snapshot MIST214 DisableMistParticles=%u",on);if(print&&now>=nextLog){nextLog=now+10000;print("snapshot MIST214 disabled=%u skippedDraws=%llu",disabled.load(),skipped.load());}}
void Stop(){stopping=true;disabled=false;}
}
