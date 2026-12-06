#include "FirstPersonBody195.h"
#include "HeadMeshes195.h"
#include <windows.h>
#include <MinHook.h>
#include <atomic>
#include <cstring>
extern "C" {
alignas(8) uintptr_t FirstPersonHeadNode195{};
void* FirstPersonHeadOriginal195{};
void* FirstPersonHeadSkip195{};
}
namespace FirstPersonBody195 {namespace {
uintptr_t base{};LogFn print{};SRWLOCK lock=SRWLOCK_INIT;
std::atomic<uintptr_t> owner{};std::atomic<bool> stopping{};
std::atomic<uint64_t> attempts{},headHits{},scopeMisses{},identityMisses{},meshHits[64]{};
uint64_t writes{},restores{},nativeWrites{},nextLog{};
struct Owned {uintptr_t actor{},node{},ref{};unsigned generation{},native{};bool valid{};} owned;
struct Reader {template<class T>T Read(uintptr_t p){return *reinterpret_cast<const T*>(p);}};
uintptr_t headNode(){return reinterpret_cast<uintptr_t>(InterlockedCompareExchangePointer(reinterpret_cast<void* volatile*>(&FirstPersonHeadNode195),nullptr,nullptr));}
void publish(uintptr_t node,uintptr_t actor){owner=actor;InterlockedExchangePointer(reinterpret_cast<void* volatile*>(&FirstPersonHeadNode195),reinterpret_cast<void*>(node));}
bool local(Reader& r,uintptr_t actor,uintptr_t node){
 return (FirstPersonGraph195::Type(r,actor,base,0x1878d38)||FirstPersonGraph195::Type(r,actor,base,0x18eb430))&&FirstPersonGraph195::Type(r,node,base,0x1a3b348)&&
  FirstPersonGraph195::Object(r,actor,0x188)==node&&FirstPersonGraph195::Object(r,node,0x20)==actor;
}
void restore(){
 if(!owned.valid)return;
 __try{Reader r;
  if(local(r,owned.actor,owned.node)&&r.Read<uintptr_t>(owned.node+0x10)==owned.ref&&
     r.Read<unsigned>(owned.ref+0x18)==owned.generation&&r.Read<uintptr_t>(owned.ref)==owned.node){
   auto field=reinterpret_cast<unsigned*>(owned.node+0x8c);
   if(*field==0x3f800000u){*field=owned.native;++restores;}else ++nativeWrites;
  }
 }__except(EXCEPTION_EXECUTE_HANDLER){}
 owned={};
}
bool apply(const FirstPersonGraph195::Player& player){
 __try{Reader r;if(!local(r,player.actor,player.node))return false;
  auto ref=r.Read<uintptr_t>(player.node+0x10);
  if(!ref||r.Read<uintptr_t>(ref)!=player.node||r.Read<unsigned>(ref+0x18)!=r.Read<unsigned>(player.node+0x18))return false;
  auto field=reinterpret_cast<float*>(player.node+0x8c);if(!std::isfinite(*field)||*field<0||*field>1)return false;
  owned={player.actor,player.node,ref,r.Read<unsigned>(ref+0x18),r.Read<unsigned>(player.node+0x8c),true};
  *field=1.f;++writes;return true;
 }__except(EXCEPTION_EXECUTE_HANDLER){return false;}
}
}
bool Initialize(uintptr_t game,LogFn log){
 base=game;print=log;
 const unsigned char guard[]={0x44,0x85,0x79,0x20,0x0f,0x85,0x9f,0x08,0,0,0xf3,0x0f,0x10,0x41,0x28};
 const unsigned char skip[]={0xff,0x44,0x24,0x60,0x48,0x83,0xc2,0x10};
 if(memcmp(reinterpret_cast<const void*>(base+0xf9773f),guard,sizeof(guard))||
    memcmp(reinterpret_cast<const void*>(base+0xf97fe8),skip,sizeof(skip)))return false;
 FirstPersonHeadSkip195=reinterpret_cast<void*>(base+0xf97fe8);
 auto status=MH_CreateHook(reinterpret_cast<void*>(base+0xf9773f),reinterpret_cast<void*>(FirstPersonHeadGuard195),&FirstPersonHeadOriginal195);
 if(print)print("CAM78 FP195 native mesh guard status=%u; local main stereo colour scope; no shared shader/mesh edits",unsigned(status));
 return status==MH_OK;
}
void Apply(const FirstPersonGraph195::Player* player,bool showBody,bool hideHead){
 AcquireSRWLockExclusive(&lock);
 auto wanted=player&&showBody&&hideHead&&!stopping.load()?player->node:0;
 if(headNode()!=wanted)publish(0,0);restore();
 if(player&&showBody&&!stopping.load()&&apply(*player))publish(wanted,player->actor);else publish(0,0);
 ReleaseSRWLockExclusive(&lock);
}
void Restore(){AcquireSRWLockExclusive(&lock);publish(0,0);restore();ReleaseSRWLockExclusive(&lock);}
void RestoreNativeOnly(){AcquireSRWLockExclusive(&lock);restore();ReleaseSRWLockExclusive(&lock);}
void Stop(){stopping=true;Restore();}
void Poll(){auto now=GetTickCount64();if(now<nextLog)return;nextLog=now+10000;
 AcquireSRWLockShared(&lock);auto w=writes,r=restores,n=nativeWrites;ReleaseSRWLockShared(&lock);
 if(print)print("CAM78 FP195 bodyWrites=%llu restores=%llu newerNativeWrites=%llu headAttempts=%llu headMeshes=%llu scopeMisses=%llu identityMisses=%llu headNode=%p",w,r,n,attempts.load(),headHits.load(),scopeMisses.load(),identityMisses.load(),reinterpret_cast<void*>(headNode()));
}
void TestSetup(uintptr_t game,void* original,void* skip){base=game;FirstPersonHeadOriginal195=original;FirstPersonHeadSkip195=skip;}
}
extern "C" bool FirstPersonShouldHideHead195(void* rawPacket,void* rawSkel,void* rawMesh,void* rawMeshData){
 using namespace FirstPersonBody195;
 ++attempts;
 __try{
  Reader r;auto node=headNode(),actor=owner.load();if(!node||stopping.load())return false;
  auto packet=reinterpret_cast<uintptr_t>(rawPacket),skel=reinterpret_cast<uintptr_t>(rawSkel),mesh=reinterpret_cast<uintptr_t>(rawMesh),meshData=reinterpret_cast<uintptr_t>(rawMeshData);
  if(!FirstPersonGraph195::Type(r,mesh,base,0x1b67108))return false;
  int index=HeadMeshes195::Index(r.Read<uint64_t>(mesh+8),r.Read<float>(mesh+0x24),r.Read<float>(mesh+0x2c));
  if(index<0)return false;
  if(r.Read<uintptr_t>(packet+0x50)!=node||!local(r,actor,node)||
     FirstPersonGraph195::Skeleton(r,base,node)!=skel||!FirstPersonGraph195::Type(r,skel,base,0x1a4ad08)||
     !FirstPersonGraph195::Type(r,mesh,base,0x1b67108)||!FirstPersonGraph195::Type(r,meshData,base,0x1b672c8)){++identityMisses;return false;}
  auto renderer=r.Read<uintptr_t>(base+0x23a35d0),root=r.Read<uintptr_t>(renderer+0x9c8),info=r.Read<uintptr_t>(packet);
  // This is the geometry-view record, not the larger render-owned context.
  // Its owning viewport and Camera_Z fields were verified in the live draw.
  auto cameraNode=FirstPersonGraph195::Object(r,root,0x68);
  auto camera=cameraNode?r.Read<uintptr_t>(cameraNode+0x110):0;
  if(!FirstPersonGraph195::Type(r,root,base,0x1ae6d18)||
     !FirstPersonGraph195::Type(r,cameraNode,base,0x1a3b348)||!FirstPersonGraph195::Type(r,camera,base,0x1a476e8)||
     r.Read<uintptr_t>(info+0x690)!=root||r.Read<uintptr_t>(info+0x698)!=camera){
   auto missed=++scopeMisses;if(print&&missed<=3)print("CAM78 FP195 geometry scope rejected info=%p root=%p backRoot=%p camera=%p expectedCamera=%p",reinterpret_cast<void*>(info),reinterpret_cast<void*>(root),reinterpret_cast<void*>(r.Read<uintptr_t>(info+0x690)),reinterpret_cast<void*>(r.Read<uintptr_t>(info+0x698)),reinterpret_cast<void*>(camera));return false;
  }
  if(headNode()!=node)return false;
  ++headHits;auto n=++meshHits[index];if(n==1&&print)print("CAM78 FP195 head-only skip name=%llx node=%p mesh=%p",HeadMeshes195::entries[index].name,reinterpret_cast<void*>(node),rawMesh);
  return true;
 }__except(EXCEPTION_EXECUTE_HANDLER){return false;}
}
