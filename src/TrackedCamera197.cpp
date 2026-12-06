#include "TrackedCamera197.h"
#include "FirstPerson195.h"
#include "FirstPersonBody195.h"
#include "OpenXR78.h"
#include "RenderPolicy78.h"
#include <windows.h>
#include <array>
#include <atomic>
#include <cstring>
using namespace Tracking65;
namespace TrackedCamera {namespace {
uintptr_t game{};LogFn print{};SRWLOCK historyLock=SRWLOCK_INIT;CRITICAL_SECTION updateLock;
Pose reference;bool referenceValid{},recenterDown{};std::atomic<bool> stopping{};
struct History {Matrix world;Sample sample;};std::array<History,128> history;unsigned cursor{};
uint64_t prepared{},matched{},missed{},updates{},restores{},audits{},mismatches{};
thread_local Tracking75::Metadata frameMetadata;thread_local bool pairProjection=true;
template<class T>T read(const void* p,size_t offset,T fallback={}){__try{return *reinterpret_cast<const T*>(static_cast<const unsigned char*>(p)+offset);}__except(EXCEPTION_EXECUTE_HANDLER){return fallback;}}
bool load(void* p,size_t offset,Matrix& m){__try{memcpy(m.m,static_cast<unsigned char*>(p)+offset,64);return true;}__except(EXCEPTION_EXECUTE_HANDLER){return false;}}
void store(void* p,size_t offset,const Matrix& m){memcpy(static_cast<unsigned char*>(p)+offset,m.m,64);}
struct Saved {unsigned char a0[64],e0[64],vectors[36],fov[4],poses[128],position[36],entityPosition[16];};
struct Active {void* root{};void* camera{};void* entity{};void* transform{};Saved native{},applied{};Sample sample;bool valid{};} active;
void save(void* camera,void* transform,Saved& s){auto c=static_cast<unsigned char*>(camera);memcpy(s.a0,c+0xa0,64);memcpy(s.e0,c+0xe0,64);memcpy(s.vectors,c+0x30c,36);memcpy(s.fov,c+0x330,4);memcpy(s.poses,c+0x350,128);memcpy(s.position,c+0x3d0,36);memcpy(s.entityPosition,static_cast<unsigned char*>(transform)+0x30,16);}
void restoreGroup(void* address,const void* native,const void* applied,size_t size){if(!memcmp(address,applied,size))memcpy(address,native,size);}
void restoreActive(){
 FirstPersonBody195::RestoreNativeOnly();
 if(!active.valid)return;
 // Native simulation may already have written a new position. Restore only fields
 // that still contain our exact last value; never replace a newer native write.
 __try{auto c=static_cast<unsigned char*>(active.camera);auto t=static_cast<unsigned char*>(active.transform);
  restoreGroup(c+0xa0,active.native.a0,active.applied.a0,64);restoreGroup(c+0xe0,active.native.e0,active.applied.e0,64);
  for(unsigned i=0;i<3;++i){restoreGroup(c+0x30c+i*12,active.native.vectors+i*12,active.applied.vectors+i*12,12);restoreGroup(c+0x3d0+i*12,active.native.position+i*12,active.applied.position+i*12,12);}
  restoreGroup(c+0x330,active.native.fov,active.applied.fov,4);
  for(unsigned i=0;i<2;++i)restoreGroup(c+0x350+i*64,active.native.poses+i*64,active.applied.poses+i*64,64);
  restoreGroup(t+0x30,active.native.entityPosition,active.applied.entityPosition,12);
 }__except(EXCEPTION_EXECUTE_HANDLER){if(print)print("CAM78 expired camera skipped during restore camera=%p",active.camera);}
 active.valid=false;++restores;
}
void* primaryRoot(){auto renderer=read<void*>(reinterpret_cast<void*>(game),0x23a35d0);auto root=read<void*>(renderer,0x9c8);return read<uintptr_t>(root,0)==game+0x1ae6d18?root:nullptr;}
bool resolve(void* root,void*& entity,void*& camera,void*& transform){auto handle=read<void*>(root,0x68);if(!handle||read<unsigned>(handle,0x18)!=read<unsigned>(root,0x70))return false;entity=read<void*>(handle,0);camera=read<void*>(entity,0x110);transform=read<void*>(entity,0x168);return entity&&camera&&transform;}
bool apply(void* root,void* entity,void* camera,void* transform){
 Sample sample;if(stopping.load()||!RequiemXR::ProjectionEnabled()||!RequiemXR::Running()||!RequiemXR::Latest(sample))return false;
 Matrix baseWorld;if(!load(camera,0x350,baseWorld)||!rigid(baseWorld))return false;
 if(RequiemXR::TakeRecenter())referenceValid=false;const bool down=(GetAsyncKeyState(VK_F9)&0x8000)!=0;
 if((down&&!recenterDown)||!referenceValid){reference=level(sample.head);referenceValid=true;if(print)print("CAM78 reference pose=%llu head=(%g,%g,%g)",sample.id,sample.head.position.x,sample.head.position.y,sample.head.position.z);}recenterDown=down;
 auto firstPersonBase=FirstPerson195::ViewBase(entity,baseWorld);
 auto world=mul(relative(reference,sample.head),firstPersonBase);Matrix view;if(!rigid(world)||!inverse(world,view))return false;
 active.root=root;active.entity=entity;active.camera=camera;active.transform=transform;active.sample=sample;save(camera,transform,active.native);
 auto c=static_cast<unsigned char*>(camera);store(camera,0xa0,world);store(camera,0x350,world);store(camera,0x390,view);
 for(unsigned k=0;k<3;++k){*reinterpret_cast<float*>(c+0x30c+k*4)=world.m[8+k];*reinterpret_cast<float*>(c+0x318+k*4)=world.m[4+k];*reinterpret_cast<float*>(c+0x324+k*4)=world.m[12+k];*reinterpret_cast<float*>(c+0x3d0+k*4)=world.m[12+k];*reinterpret_cast<float*>(c+0x3dc+k*4)=world.m[8+k];*reinterpret_cast<float*>(c+0x3e8+k*4)=world.m[12+k]+world.m[8+k]*1.25f;*reinterpret_cast<float*>(static_cast<unsigned char*>(transform)+0x30+k*4)=world.m[12+k];}
 // Native camera FOV is the sole projection input changed here. The engine's
 // original configure step rebuilds its own focal lengths, aspect and culling.
 const auto rw=read<unsigned>(root,0x20),rh=read<unsigned>(root,0x24);const float aspect=rh?float(rw)/rh:16.f/9.f;
 *reinterpret_cast<float*>(c+0x330)=RenderPolicy78::VerticalFov(sample,aspect);
 save(camera,transform,active.applied);active.valid=true;return true;
}
}
void Initialize(uintptr_t base,LogFn log){game=base;print=log;InitializeCriticalSection(&updateLock);}
void Stop(){stopping=true;}
void Update(void* camera,void* entity,UpdateFn original){
 EnterCriticalSection(&updateLock);
 __try{
  if(active.valid&&active.camera==camera)restoreActive();
  original(camera,entity);
  auto root=primaryRoot();void* currentEntity{};void* currentCamera{};void* transform{};
  if(root&&resolve(root,currentEntity,currentCamera,transform)&&currentEntity==entity&&currentCamera==camera){++updates;apply(root,entity,camera,transform);}
 }__finally{if(AbnormalTermination())restoreActive();LeaveCriticalSection(&updateLock);}
}
void Prepare(void* root,bool a,bool b,PrepareFn original){
 if(root!=primaryRoot()){original(root,a,b);return;}
 EnterCriticalSection(&updateLock);
 __try{
  restoreActive();void* entity{};void* camera{};void* transform{};
  const bool applied=resolve(root,entity,camera,transform)&&apply(root,entity,camera,transform);
  original(root,a,b);
  if(applied&&active.valid){
   // cffde0 inside the original rebuilds the native culling fields. These values
   // remain tracked and must also be restored before the next simulation update.
   save(camera,transform,active.applied);Matrix world;load(camera,0x350,world);
   AcquireSRWLockExclusive(&historyLock);history[cursor++%history.size()]={world,active.sample};++prepared;ReleaseSRWLockExclusive(&historyLock);
   if(print&&(prepared<=2||prepared%240==0))print("CAM78 prepared=%llu updates=%llu restores=%llu pose=%llu headWorld=(%g,%g,%g) retainedCamera=%p",prepared,updates,restores,active.sample.id,world.m[12],world.m[13],world.m[14],camera);
  }
 }__finally{if(AbnormalTermination())restoreActive();LeaveCriticalSection(&updateLock);}
}
void Audit(void* info){
 if(read<void*>(info,0x690)!=primaryRoot())return;
 auto camera=read<void*>(info,0x698);float error=0;
 for(unsigned k=0;k<3;++k)error+=std::abs(read<float>(info,0x410+k*4)-read<float>(camera,0x3d0+k*4));
 ++audits;if(error>.01f)++mismatches;
 if(print&&(audits<=2||(error>.01f&&(mismatches<=6||mismatches%120==0))))print("CAM78 consumer=%llu originError=%g mismatches=%llu camera=%p fov=%g",audits,error,mismatches,camera,read<float>(camera,0x330));
}
bool CharacterHeading(void* viewport,const Matrix* actual,Matrix& out){
 bool ok=false;EnterCriticalSection(&updateLock);
 __try{
  void* entity{};void* camera{};void* transform{};
  if(!stopping.load()&&RequiemXR::Running()&&RequiemXR::ProjectionEnabled()&&
     active.valid&&viewport==active.root&&viewport==primaryRoot()&&
     resolve(viewport,entity,camera,transform)&&entity==active.entity&&camera==active.camera&&
     transform==active.transform&&actual==reinterpret_cast<const Matrix*>(static_cast<unsigned char*>(camera)+0x350)&&
     !memcmp(actual,active.applied.poses,64)){
   Matrix native{};memcpy(native.m,active.native.poses,64);out=*actual;
   if(rigid(native)&&rigid(out)){
    // Only the three basis axes change in this returned copy. Physical camera
    // position stays tracked, and all canonical render/visibility data stays exact.
    for(unsigned row=0;row<3;++row)for(unsigned col=0;col<3;++col)out.m[row*4+col]=native.m[row*4+col];
    ok=rigid(out);
   }
  }
 }__except(EXCEPTION_EXECUTE_HANDLER){ok=false;}
 LeaveCriticalSection(&updateLock);return ok;
}
void BeginPair(){
 frameMetadata={};pairProjection=RequiemXR::ProjectionEnabled();
 // The menu renderer can have no canonical scene view to call ApplyEye.
 if(!pairProjection)RequiemXR::Latest(frameMetadata.sample);
}
bool ApplyEye(void* view,void* packet,int eye){
 if(eye<0||eye>1||read<uintptr_t>(view,0)!=game+0x1aaff58)return false;
 if(!pairProjection){if(eye==0){frameMetadata={};if(!RequiemXR::Latest(frameMetadata.sample))return false;frameMetadata.projection=false;}return frameMetadata.sample.valid;}
 if(eye==0){float rotation[12];for(unsigned i=0;i<3;++i)for(unsigned j=0;j<3;++j)rotation[i*3+j]=read<float>(view,0x30+i*16+j*4);float position[3];for(unsigned i=0;i<3;++i)position[i]=read<float>(view,0x10+i*4);bool found=false;
  AcquireSRWLockShared(&historyLock);for(unsigned k=0;k<history.size();++k){const auto& h=history[(cursor+history.size()-1-k)%history.size()];if(!h.sample.valid||GetTickCount64()-h.sample.tick>1000)continue;float error=0;for(unsigned i=0;i<3;++i){error+=std::abs(position[i]-h.world.m[12+i]);for(unsigned j=0;j<3;++j)error+=std::abs(rotation[i*3+j]-h.world.m[i*4+j]);}if(error<.003f){frameMetadata.sample=h.sample;found=true;break;}}ReleaseSRWLockShared(&historyLock);
  if(!found){++missed;if(print&&(missed<=3||missed%120==0))print("CAM78 render-pose match missing=%llu prepared=%llu",missed,prepared);return false;}
 }
 if(!frameMetadata.sample.valid)return false;
 auto record=read<void*>(packet,0x978);Matrix p;if(read<uintptr_t>(record,0)!=game+0x1a54718||!load(record,0x10,p))return false;
 const float sx=p.m[0],sy=p.m[5];if(!(sx>.1f&&sy>.1f)||std::abs(p.m[2])>.01f||std::abs(p.m[6])>.01f)return false;
 // The unchanged native projection renders parallel eyes at a fixed64mm IPD.
 // Submit those exact rendered poses/FOV, independently of the device's canted views.
 const float horizontal=std::atan(1/sx),vertical=std::atan(1/sy);auto& sample=frameMetadata.sample;
 for(unsigned e=0;e<2;++e){auto& out=frameMetadata.rendered[e];out.pose=sample.eyes[e].pose;out.pose.orientation=sample.head.orientation;out.fov={-horizontal,horizontal,vertical,-vertical};}
 frameMetadata.projection=true;
 if(eye==1){++matched;if(print&&(matched<=2||matched%120==0))print("CAM78 poseOnlyPair=%llu pose=%llu missing=%llu nativeProjectionPreserved=1",matched,frameMetadata.sample.id,missed);}
 return true;
}
Tracking65::Vec EyeOffset(int eye){if(eye<0||eye>1||!frameMetadata.sample.valid)return {eye?.032f:-.032f,0,0};auto& s=frameMetadata.sample;auto p=s.eyes[eye].pose.position;auto local=rotate(conj(s.head.orientation),{p.x-s.head.position.x,p.y-s.head.position.y,p.z-s.head.position.z});return {local.x,local.y,-local.z};}
Tracking75::Metadata Metadata(){return frameMetadata;}
}
