#include "BodyFacing197.h"
#include "Subtitles138.h"
#include "SlingReticle.h"
#include "FirstPerson195.h"
#include <windows.h>
#include <bcrypt.h>
#include <intrin.h>
#include <atomic>
#include <cstdint>
#include <cstdio>
#include <cstdarg>
#include <cstring>
#include <cmath>
#include "MinHook.h"
#include "ContinuousCapture62.h"
#include "OpenXR200.h"
#include "TrackedCamera78.h"
#include "Config88.h"
#include "Menu88.h"
#include "NativeSettings88.h"
#include "NativeDLSS78.h"
namespace GpuFrame {inline std::atomic<unsigned> calls{};inline std::atomic<bool> requested{},finished{},inside{};bool Initialize(void*,uintptr_t,const wchar_t*,void(*)(const char*,...)){return true;}void Request(){requested=true;}bool TakePair(){if(!requested.load()||!Capture::Healthy())return false;bool claimed=RequiemXR::ClaimFrame();if(!claimed&&Config88::Get().dlss&&RequiemXR::Running()){if(RequiemXR::EventWakeEnabled())claimed=RequiemXR::WaitClaimFrame(50);else{const auto end=GetTickCount64()+50;while(!claimed&&GetTickCount64()<end&&!RequiemXR::Stopped()&&!(GetAsyncKeyState(VK_F10)&0x8000)){Sleep(1);claimed=RequiemXR::ClaimFrame();}}}if(!claimed)return false;++calls;inside=true;return true;}void PairComplete(uint64_t){inside=false;}void EyeComplete(uint64_t,int){}bool Done(){return finished||RequiemXR::Stopped()||!Capture::Healthy();}bool Capturing(){return inside;}unsigned Index(){return calls.load();}}
extern "C" __declspec(dllexport) volatile LONG RequiemVRState=0;
namespace {
HMODULE self{};uintptr_t base{};wchar_t directory[32768]{};
HANDLE output=INVALID_HANDLE_VALUE;SRWLOCK logLock=SRWLOCK_INIT;
std::atomic<uint64_t> frames{},renders{},cameras{},views{},eyes{},finishes{};
thread_local bool pairActive{};
thread_local uint64_t pairFrame{};
thread_local int pairEndGroup{};thread_local void* mainRoot{};
struct PoseSaved{float* address;float value[3];};
thread_local PoseSaved poseSaved[32]{};thread_local unsigned poseSavedCount{};
thread_local void* savedView{};thread_local unsigned char savedViewBytes[0x1f0]{};
thread_local void* savedProjection[2]{};alignas(16) thread_local unsigned char projectionBytes[2][0x480]{};
void restorePose(){for(unsigned j=0;j<2;++j)if(savedProjection[j]){memcpy(savedProjection[j],projectionBytes[j],sizeof(projectionBytes[j]));savedProjection[j]=nullptr;}if(savedView){memcpy(savedView,savedViewBytes,sizeof(savedViewBytes));savedView=nullptr;}for(unsigned i=0;i<poseSavedCount;++i)memcpy(poseSaved[i].address,poseSaved[i].value,12);poseSavedCount=0;}
void shiftPosition(void* target,size_t offset,const float (&axis)[3],float amount){
 auto address=reinterpret_cast<float*>(static_cast<unsigned char*>(target)+offset);unsigned found=poseSavedCount;for(unsigned i=0;i<poseSavedCount;++i)if(poseSaved[i].address==address){found=i;break;}
 if(found==poseSavedCount){if(poseSavedCount>=32)return;auto& entry=poseSaved[poseSavedCount++];entry.address=address;memcpy(entry.value,address,12);}
 for(unsigned k=0;k<3;++k)address[k]=poseSaved[found].value[k]+axis[k]*amount;
}
std::atomic<bool> diagnosticOverrides{},shutdownRequested{};
using FeatureFn=bool(*)(void*,uint64_t);FeatureFn featureOriginal{};
bool featureHook(void* settings,uint64_t mask){return diagnosticOverrides.load() && mask==0x2000 && (Config88::Get().effectMask&0x40)?false:featureOriginal(settings,mask);}
thread_local int pairEye=-1;
using TemporalFn=void(*)(void*,void*);TemporalFn temporalOriginal{};std::atomic<uint64_t> temporalEyes[2]{};
NativeDLSS78::PrepareFn dlssPrepareOriginal{};
bool dlssPrepareHook(void* state,void* data,void* context){return NativeDLSS78::Prepare(state,data,context,dlssPrepareOriginal);}
using DrawFn=void(*)(void*,void*,void*,void*);
DrawFn drawOriginal{};
using FrameFn=void(*)(void*,float);
using RenderFn=void(*)(void*);
using CameraFn=void(*)(void*,void*,void*,void*,void*,bool,bool);
using ViewFn=void(*)(void*,void*);
using EyeFn=void(*)(void*,int,int);
using FinishFn=void(*)(void*,int);
FrameFn frameOriginal{};RenderFn renderOriginal{};CameraFn cameraOriginal{};ViewFn viewOriginal{};EyeFn eyeOriginal{};FinishFn finishOriginal{};
void log(const char* format,...) {
 const char* suppressed[]={"selected context=","primary gameplay root=","single-frame pair trial","projection alias","eye camera separation","pair view packet","pair complete boundary","pair source boundary"};for(auto prefix:suppressed)if(!strncmp(format,prefix,strlen(prefix)))return;
 if(pairActive && GpuFrame::Index()>2 && GpuFrame::Index()!=750 && GpuFrame::Index()!=1500 && strncmp(format,"snapshot",8)!=0 && strncmp(format,"CAM78",5)!=0)return;
 char text[2048];int prefix=_snprintf_s(text,_TRUNCATE,"%llu tid=%lu ",GetTickCount64(),GetCurrentThreadId());if(prefix<0)return;
 va_list args;va_start(args,format);int count=_vsnprintf_s(text+prefix,sizeof(text)-prefix,_TRUNCATE,format,args);va_end(args);
 if(count<0)count=static_cast<int>(strlen(text+prefix));size_t length=prefix+count;if(length+1<sizeof(text))text[length++]='\n';
 AcquireSRWLockExclusive(&logLock);if(output!=INVALID_HANDLE_VALUE){DWORD written{};WriteFile(output,text,static_cast<DWORD>(length),&written,nullptr);}ReleaseSRWLockExclusive(&logLock);
}
void closeLog(){AcquireSRWLockExclusive(&logLock);if(output!=INVALID_HANDLE_VALUE){FlushFileBuffers(output);CloseHandle(output);output=INVALID_HANDLE_VALUE;}ReleaseSRWLockExclusive(&logLock);}
struct LogLifetime{~LogLifetime(){closeLog();}};
template<class T>T read(const void* p,size_t offset,T fallback={}){__try{return *reinterpret_cast<const T*>(static_cast<const unsigned char*>(p)+offset);}__except(EXCEPTION_EXECUTE_HANDLER){return fallback;}}
void dump(const wchar_t*,const void*,size_t){}

void frameHook(void* renderer,float delta){
 const bool menuScreen=Menu88::Refresh();BodyFacing197::Frame();
 RequiemXR::AutomaticScreen(menuScreen);NativeSettings88::Frame(renderer);
 FirstPerson195::Frame(!menuScreen&&diagnosticOverrides.load()&&!shutdownRequested.load()&&RequiemXR::Running()&&RequiemXR::ProjectionEnabled());
 SlingReticle::Active(!menuScreen&&diagnosticOverrides.load()&&!shutdownRequested.load()&&RequiemXR::Running()&&RequiemXR::ProjectionEnabled());
 Subtitles138::Frame(diagnosticOverrides.load()&&!shutdownRequested.load()&&RequiemXR::Running()&&RequiemXR::ProjectionEnabled());
 const auto n=++frames;
 if(n<=2){log("prepare=%llu renderer=%p dt=%.9g flags=%llx root=%p",n,renderer,delta,read<uint64_t>(renderer,0x8fb0),read<void*>(renderer,0x9c8));if(n==1){auto root=read<void*>(renderer,0x9c8);dump(L"root.bin",root,16384);}}
 frameOriginal(renderer,delta);
}
void nativePairTrial(void* renderer,uint64_t frame){
 if(!Capture::BeginFrame(frame)){renderOriginal(renderer);return;}
 struct Saved {void* info;uint64_t flags,rendererFlags;int group;};Saved saved[64]{};unsigned savedCount{};
 auto primary=read<void*>(reinterpret_cast<void*>(base),0x23a5c10);const int count=reinterpret_cast<int(*)(void*)>(base+0xe84620)(renderer);
 if(count>0 && count<=64){for(int g=0;g<count;++g){auto group=reinterpret_cast<void*(*)(void*,int)>(base+0xe84640)(renderer,g);const int items=read<int>(group,4,-1);auto list=read<void*>(group,8);if(items<=0 || items>65536)continue;
  for(int j=0;j<items;++j){auto item=read<void*>(list,j*sizeof(void*));auto info=read<void*>(item,0xb8);if(!info || read<void*>(info,0x740)!=primary)continue;bool duplicate=false;for(unsigned k=0;k<savedCount;++k)if(saved[k].info==info)duplicate=true;if(duplicate || savedCount>=64)continue;
   auto& entry=saved[savedCount++];entry={info,read<uint64_t>(info,0x950),read<uint64_t>(info,0x968),g};log("selected context=%u group=%d item=%d info=%p flags=%llx",savedCount,g,j,info,entry.flags);
  }
 }}
 if(!savedCount){log("pair trial rejected: no primary render-owned context");Capture::Trial(false);renderOriginal(renderer);return;}
 for(unsigned j=0;j<savedCount;++j){auto p=static_cast<unsigned char*>(saved[j].info);*reinterpret_cast<uint64_t*>(p+0x950)=(saved[j].flags|0x40000ull)&~0x20ull;*reinterpret_cast<uint64_t*>(p+0x968)=saved[j].rendererFlags|0x08000000ull;}
 pairEndGroup=0;for(unsigned j=0;j<savedCount;++j)if(saved[j].group>pairEndGroup)pairEndGroup=saved[j].group;
 auto logicalGroups=read<void*>(renderer,0x30);auto primaryGroup=read<void*>(logicalGroups,0);auto rootList=read<void*>(primaryGroup,8);mainRoot=read<void*>(rootList,0);
 log("primary gameplay root=%p",mainRoot);
 poseSavedCount=0;pairFrame=frame;pairActive=true;log("single-frame pair trial start frame=%llu contexts=%u; canonical renderer flags unchanged",frame,savedCount);
 __try{renderOriginal(renderer);}__finally{
  Capture::Trial(false);pairActive=false;restorePose();
  for(unsigned j=0;j<savedCount;++j){auto p=static_cast<unsigned char*>(saved[j].info);*reinterpret_cast<uint64_t*>(p+0x950)=saved[j].flags;*reinterpret_cast<uint64_t*>(p+0x968)=saved[j].rendererFlags;eyeOriginal(renderer,saved[j].group,0);}
  log("single-frame pair trial restored frame=%llu",frame);
 }
}
void renderHook(void* renderer){
 const auto n=++renders;
 if(n<=2){
  const int count=reinterpret_cast<int(*)(void*)>(base+0xe84620)(renderer);
  log("render=%llu renderer=%p flags=%llx groups=%d list=%p sourceBefore=%p",n,renderer,read<uint64_t>(renderer,0x8fb0),count,read<void*>(renderer,0x30),read<void*>(renderer,0x14dcb0));
  if(n==1 && count>=0 && count<=64){
   for(int g=0;g<count && g<8;++g){auto group=reinterpret_cast<void*(*)(void*,int)>(base+0xe84640)(renderer,g);const int items=read<int>(group,4,-1);auto list=read<void*>(group,8);log("group=%d object=%p items=%d list=%p",g,group,items,list);
    if(items<0 || items>4096)continue;
    for(int j=0;j<items && j<4;++j){auto item=read<void*>(list,j*sizeof(void*));auto info=read<void*>(item,0xb8);log("group=%d item=%d object=%p info=%p flags950=%llx flags968=%llx target=%p",g,j,item,info,read<uint64_t>(info,0x950),read<uint64_t>(info,0x968),read<void*>(info,0x740));if(g==0 && j==0){dump(L"render-item.bin",item,4096);dump(L"render-info.bin",info,4096);}}
   }
  }
 }
 if(GpuFrame::TakePair()){nativePairTrial(renderer,n);GpuFrame::PairComplete(n);}else renderOriginal(renderer);
 if(n<=2){auto src=read<void*>(renderer,0x14dcb0);log("renderDone=%llu source=%p target0=%llx target1=%llx targetIndex=%u eye=%u",n,src,read<uint64_t>(renderer,0x14dcb8),read<uint64_t>(renderer,0x14dcc0),read<unsigned>(renderer,0x14dcc8),read<unsigned>(renderer,0xb604));if(n==1){dump(L"render-source.bin",src,0x108);dump(L"renderer-target-state.bin",static_cast<unsigned char*>(renderer)+0x14dca0,0x100);}}
}
void drawHook(void* renderer,void* data,void* groupData,void* commands){
 drawOriginal(renderer,data,groupData,commands);
 if(pairActive && reinterpret_cast<uintptr_t>(_ReturnAddress())==base+0xc106b8 && read<int>(renderer,0x329a8,-1)==pairEndGroup){const auto eye=read<int>(renderer,0xb604,-1);if(eye>=0 && eye<2){log("pair complete boundary frame=%llu group=%d eye=%d",pairFrame,pairEndGroup,eye);Capture::Record(renderer,unsigned(eye),pairFrame,eye);GpuFrame::EyeComplete(pairFrame,eye);}}
}
void cameraHook(void* a,void* b,void* c,void* d,void* e,bool hmdProjection,bool alternateProjection){
 const auto n=++cameras;cameraOriginal(a,b,c,d,e,hmdProjection,alternateProjection);
 if(n<=8){auto record=read<void*>(a,0xd0);log("camera=%llu builder=%p source=%p projection=%p record=%p hmdProjection=%d alternateProjection=%d caller=%llx",n,a,b,c,record,hmdProjection,alternateProjection,reinterpret_cast<uintptr_t>(_ReturnAddress())-base);if(n<=2)dump(n==1?L"camera-1.bin":L"camera-2.bin",record,0x480);}
}
void viewHook(void* a,void* b){TrackedCamera::Audit(b);const auto n=++views;if(n<=2)log("view=%llu object=%p info=%p caller=%llx",n,a,b,reinterpret_cast<uintptr_t>(_ReturnAddress())-base);viewOriginal(a,b);}
void applyEyeSeparation(void* root,void* packet,void* field,int eye){
 if(root!=mainRoot || eye<0 || eye>1 || read<int>(field,0x170)!=1)return;
 auto blocks=read<void*>(field,0x180);auto block=read<void*>(blocks,0);auto view=read<void*>(block,0);
 if(read<uintptr_t>(view,0)!=base+0x1aaff58)return;
 if(savedView && savedView!=view)return;
 if(!savedView){savedView=view;memcpy(savedViewBytes,view,sizeof(savedViewBytes));}else memcpy(view,savedViewBytes,sizeof(savedViewBytes));
 float axis[3]{};for(unsigned k=0;k<3;++k)axis[k]=read<float>(view,0x30+k*4);
 const float norm=axis[0]*axis[0]+axis[1]*axis[1]+axis[2]*axis[2];if(!std::isfinite(norm) || norm<0.9f || norm>1.1f)return;
 TrackedCamera::ApplyEye(view,packet,eye);const auto localEye=TrackedCamera::EyeOffset(eye);const float shift[]={localEye.x,localEye.y,localEye.z};const float amount=shift[0];float eyeWorld[3]{};for(unsigned k=0;k<3;++k)for(unsigned a=0;a<3;++a)eyeWorld[k]+=read<float>(view,0x30+a*16+k*4)*shift[a];
 // These are the actual render-owned projection commands. ViewRecord+1b8
 // is stale allocator content and has no projection-pointer contract.
 for(unsigned j=0;j<2;++j){auto projection=read<void*>(packet,0x978+j*8);
  if(j==1 && projection==savedProjection[0]){log("projection alias eye=%d record=%p; applied once",eye,projection);continue;}

  if(read<uintptr_t>(projection,0)!=base+0x1a54718)return;
  if(savedProjection[j] && savedProjection[j]!=projection)return;
  if(!savedProjection[j]){savedProjection[j]=projection;memcpy(projectionBytes[j],projection,sizeof(projectionBytes[j]));if(j==0)dump(L"central-projection.bin",projection,0x480);}else memcpy(projection,projectionBytes[j],sizeof(projectionBytes[j]));
  for(size_t offset:{size_t(0x10),size_t(0x50),size_t(0x110),size_t(0x150),size_t(0x210),size_t(0x250),size_t(0x310),size_t(0x350)}){
   auto matrix=reinterpret_cast<float*>(static_cast<unsigned char*>(projection)+offset);
   for(unsigned row=0;row<4;++row){float delta=0;for(unsigned k=0;k<3;++k)delta+=matrix[row*4+k]*shift[k];matrix[row*4+3]-=delta;}
  }
  for(size_t offset:{size_t(0x90),size_t(0xd0),size_t(0x190),size_t(0x1d0),size_t(0x290),size_t(0x2d0),size_t(0x390),size_t(0x3d0)}){
   auto matrix=reinterpret_cast<float*>(static_cast<unsigned char*>(projection)+offset);
   for(unsigned row=0;row<3;++row)for(unsigned col=0;col<4;++col)matrix[row*4+col]+=shift[row]*matrix[12+col];
  }
 }
 for(unsigned j=0;j<2;++j){wchar_t name[80];swprintf_s(name,L"eye%d-projection%u.bin",eye,j);if(savedProjection[j])dump(name,savedProjection[j],0x480);}
 // Previous reprojection matrices retain the same camera-relative convention.
 for(size_t offset:{size_t(0xb0),size_t(0x170)}){
  auto matrix=reinterpret_cast<float*>(static_cast<unsigned char*>(view)+offset);
  for(unsigned row=0;row<4;++row){float delta=0;for(unsigned k=0;k<3;++k)delta+=matrix[row*4+k]*eyeWorld[k];matrix[row*4+3]-=delta;}
 }
 log("eye camera separation eye=%d shift=%.4f right=(%.5f,%.5f,%.5f) position=(%.5f,%.5f,%.5f)",eye,amount,axis[0],axis[1],axis[2],read<float>(packet,0x30),read<float>(packet,0x34),read<float>(packet,0x38));
 dump(eye==0?L"eye0-view.bin":L"eye1-view.bin",view,0x1f0);
}
TrackedCamera::UpdateFn updateCameraOriginal{};
void updateCameraHook(void* camera,void* entity){TrackedCamera::Update(camera,entity,updateCameraOriginal);}
TrackedCamera::PrepareFn prepareRootOriginal{};
void prepareRootHook(void* root,bool a,bool b){TrackedCamera::Prepare(root,a,b,prepareRootOriginal);}
void forceSharedEyeResources(void* renderer,int group,int eye){
 auto groups=read<void*>(renderer,0x30);auto g=read<void*>(groups,static_cast<size_t>(group)*8);const int count=read<int>(g,4,-1);auto items=read<void*>(g,8);if(count<0 || count>4096)return;
 for(int j=0;j<count;++j){auto root=read<void*>(items,static_cast<size_t>(j)*8);if(!root)continue;auto buffer=static_cast<unsigned char*>(root)+0xaf0;const int active=read<int>(buffer,0,-1);if(active<0 || active>1)continue;auto field=buffer+(1-active)*0x520;if(read<int>(field,0x470,0)<=0)continue;auto blocks=read<void*>(field,0x480);auto block=read<void*>(blocks,0);auto packet=read<void*>(block,0);if(read<uintptr_t>(packet,0)==base+0x1a5ed90){*reinterpret_cast<unsigned*>(static_cast<unsigned char*>(packet)+0x2cc)=0;applyEyeSeparation(root,packet,field,eye);}}
}
void eyeHook(void* renderer,int group,int eye){if(pairActive){pairEye=eye;Capture::Eye(eye);}const auto n=++eyes;if(n<=12)log("eyeUpdate=%llu render=%llu group=%d eye=%d",n,renders.load(),group,eye);eyeOriginal(renderer,group,eye);if(pairActive)forceSharedEyeResources(renderer,group,eye);if(pairActive && group==0){auto groups=read<void*>(renderer,0x30);auto g=read<void*>(groups,0);auto items=read<void*>(g,8);auto root=read<void*>(items,0);auto buffer=static_cast<unsigned char*>(root)+0xaf0;const int active=read<int>(buffer,0,-1);if(active>=0 && active<=1){auto field=buffer+(1-active)*0x520;auto blocks=read<void*>(field,0x480);auto block=read<void*>(blocks,0);auto packet=read<void*>(block,0);log("pair view packet eye=%d packet=%p selectedEye=%u",eye,packet,read<unsigned>(packet,0x2cc));dump(eye==0?L"eye0-viewport.bin":L"eye1-viewport.bin",packet,0x700);}}}
void finishHook(void* renderer,int eye){const auto n=++finishes;if(pairActive && eye>=0 && eye<2){log("pair source boundary frame=%llu eye=%d",pairFrame,eye);Capture::Record(renderer,unsigned(eye),pairFrame,eye);GpuFrame::EyeComplete(pairFrame,eye);}if(n<=8){auto src=read<void*>(renderer,0x14dcb0);log("eyeFinish=%llu render=%llu eye=%d source=%p",n,renders.load(),eye,src);dump(eye==0?L"eye0-source.bin":L"eye1-source.bin",src,0x108);}finishOriginal(renderer,eye);}
void temporalHook(void* context,void* data){
 auto packet=read<void*>(data,0x6f8);const bool selected=pairActive&&pairEye>=0&&pairEye<2&&NativeSettings88::DLSS()&&read<uintptr_t>(packet,0)==base+0x1a5ed90&&read<int>(packet,0x960)==8;
 if(!selected){temporalOriginal(context,data);return;}
 const auto n=++temporalEyes[pairEye];Streamline15Bridge78::EyeScope scope(pairEye);
 if(n<=2)log("DLSS native temporal eye=%d sharedResourceIndex=%u viewportRoot=%u inputAA=%u",pairEye,read<unsigned>(packet,0x2cc),read<unsigned>(data,0x3ac),read<unsigned>(packet,0x960));
 temporalOriginal(context,data);
}
bool hook(uintptr_t rva,const void* bytes,size_t size,void* callback,void** original){if(memcmp(reinterpret_cast<void*>(base+rva),bytes,size)){log("signature mismatch RVA=%llx",rva);return false;}auto status=MH_CreateHook(reinterpret_cast<void*>(base+rva),callback,original);log("hook RVA=%llx status=%d",rva,status);return status==MH_OK;}
bool hashMatches() {
 wchar_t path[32768];GetModuleFileNameW(nullptr,path,_countof(path));
 HANDLE file=CreateFileW(path,GENERIC_READ,FILE_SHARE_READ|FILE_SHARE_WRITE|FILE_SHARE_DELETE,nullptr,OPEN_EXISTING,0,nullptr);if(file==INVALID_HANDLE_VALUE)return false;
 BCRYPT_ALG_HANDLE algorithm{};BCRYPT_HASH_HANDLE hash{};bool ok=false;
 if(BCryptOpenAlgorithmProvider(&algorithm,BCRYPT_SHA256_ALGORITHM,nullptr,0)>=0 && BCryptCreateHash(algorithm,&hash,nullptr,0,nullptr,0,0)>=0){
  unsigned char block[65536];DWORD got{};bool valid=true;
  for(;;){if(!ReadFile(file,block,sizeof(block),&got,nullptr)){valid=false;break;}if(!got)break;if(BCryptHashData(hash,block,got,0)<0){valid=false;break;}}
  unsigned char digest[32];const unsigned char expected[32]={0xb0,0x1c,0xfe,0xd8,0x34,0x8a,0x46,0xf8,0x3e,0xe1,0xb8,0x18,0xd6,0x86,0x01,0x4f,0xd3,0x69,0xa9,0x63,0x5f,0xd9,0x76,0x91,0xba,0x45,0x45,0xed,0x5d,0x79,0x8b,0x57};
  ok=valid && BCryptFinishHash(hash,digest,sizeof(digest),0)>=0 && !memcmp(digest,expected,sizeof(digest));
 }
 if(hash)BCryptDestroyHash(hash);if(algorithm)BCryptCloseAlgorithmProvider(algorithm,0);CloseHandle(file);return ok;
}
LONG CALLBACK recordException(EXCEPTION_POINTERS* e){
 if(!e||!e->ExceptionRecord||!e->ContextRecord)return EXCEPTION_CONTINUE_SEARCH;
 const auto code=e->ExceptionRecord->ExceptionCode;if(code!=EXCEPTION_ACCESS_VIOLATION&&code!=EXCEPTION_ILLEGAL_INSTRUCTION&&code!=EXCEPTION_ARRAY_BOUNDS_EXCEEDED)return EXCEPTION_CONTINUE_SEARCH;
 if(!TryAcquireSRWLockExclusive(&logLock))return EXCEPTION_CONTINUE_SEARCH;
 if(output!=INVALID_HANDLE_VALUE){char line[512];auto ip=static_cast<uintptr_t>(e->ContextRecord->Rip);const auto accessed=e->ExceptionRecord->NumberParameters>=2?e->ExceptionRecord->ExceptionInformation[1]:0;
 int n=_snprintf_s(line,_TRUNCATE,"EXCEPTION tid=%lu code=%08lx ip=%llx gameRva=%llx access=%llx rsp=%llx\n",GetCurrentThreadId(),code,ip,ip>=base?ip-base:0,accessed,e->ContextRecord->Rsp);if(n>0){DWORD written{};WriteFile(output,line,static_cast<DWORD>(n),&written,nullptr);FlushFileBuffers(output);}}
 ReleaseSRWLockExclusive(&logLock);return EXCEPTION_CONTINUE_SEARCH;
}
DWORD WINAPI worker(void*){
 InterlockedExchange(&RequiemVRState,1);struct ExitState{~ExitState(){if(RequiemVRState!=5)InterlockedExchange(&RequiemVRState,6);}} exitState;
 GetModuleFileNameW(self,directory,_countof(directory));auto slash=wcsrchr(directory,L'\\');if(slash)*slash=0;
 wchar_t path[32768];swprintf_s(path,L"%s\\RequiemVR.log",directory);output=CreateFileW(path,GENERIC_WRITE,FILE_SHARE_READ|FILE_SHARE_WRITE,nullptr,CREATE_ALWAYS,FILE_ATTRIBUTE_NORMAL,nullptr);LogLifetime logLifetime;
 base=reinterpret_cast<uintptr_t>(GetModuleHandleW(nullptr));log("RequiemVR 0.2.7-alpha build214-marked-mist-default-off-event-frame-wake-comparison native same-frame stereo pid=%lu base=%llx XR-demand-paced-native-pairs runtime-eye-poses runtime-FOV native-DLSS game-selected-preset per-eye-history",GetCurrentProcessId(),base);
 if(!hashMatches()){log("unsupported executable; no hooks installed");return 1;}
 Config88::Load(directory,log);RequiemXR::ConfigurePerformance(directory);
 if(Config88::Get().dlss&&!NativeDLSS78::Initialize(base,log)){log("DLSS native API table mismatch; no hooks installed");return 12;}
 if(!Subtitles138::Initialize(base,directory,log)){log("subtitle panel signatures differ; no hooks installed");return 14;}
 if(!Menu88::Initialize(base,log)){log("native menu signature mismatch; no hooks installed");return 10;}
 AddVectoredExceptionHandler(0,recordException);
 if(MH_Initialize()!=MH_OK)return 2;
 const unsigned char f[]={0x48,0x8b,0xc4,0x48,0x89,0x58,0x10};const unsigned char r[]={0x48,0x8b,0xc4,0x55,0x53,0x56,0x57};
 const unsigned char c[]={0x48,0x8b,0xc4,0x48,0x89,0x58,0x08};const unsigned char v[]={0x48,0x89,0x54,0x24,0x10,0x48,0x89,0x4c,0x24,0x08};
 const unsigned char e[]={0x48,0x89,0x5c,0x24,0x08,0x48,0x89,0x74,0x24,0x10};const unsigned char z[]={0x48,0x8b,0xc4,0x55,0x57,0x41,0x54};
 const unsigned char feature[]={0x8b,0x81,0x9c,0x02,0,0,0x48,0x81,0xc1,0xa0,0x02,0,0};
 const unsigned char aa[]={0x8b,0x81,0x9c,0x02,0,0};
 const unsigned char draw[]={0x4c,0x89,0x44,0x24,0x18,0x48,0x89,0x54,0x24,0x10};
 if(!hook(0xebf510,feature,sizeof(feature),reinterpret_cast<void*>(featureHook),reinterpret_cast<void**>(&featureOriginal)) || !hook(0xc08c50,draw,sizeof(draw),reinterpret_cast<void*>(drawHook),reinterpret_cast<void**>(&drawOriginal)) || !hook(0xdec980,f,sizeof(f),reinterpret_cast<void*>(frameHook),reinterpret_cast<void**>(&frameOriginal)) || !hook(0xc0fb00,r,sizeof(r),reinterpret_cast<void*>(renderHook),reinterpret_cast<void**>(&renderOriginal)) || !hook(0xe80c80,c,sizeof(c),reinterpret_cast<void*>(cameraHook),reinterpret_cast<void**>(&cameraOriginal)) || !hook(0xf3c9d0,v,sizeof(v),reinterpret_cast<void*>(viewHook),reinterpret_cast<void**>(&viewOriginal)) || !hook(0xe84680,e,sizeof(e),reinterpret_cast<void*>(eyeHook),reinterpret_cast<void**>(&eyeOriginal)) || !hook(0xc04ed0,z,sizeof(z),reinterpret_cast<void*>(finishHook),reinterpret_cast<void**>(&finishOriginal))){MH_Uninitialize();log("no hooks activated");return 3;}
 const unsigned char dlssPrepareSig[]={0x48,0x8b,0xc4,0x48};
 const unsigned char temporalSig[]={0x48,0x8b,0xc4,0x48,0x89,0x50,0x10,0x48,0x89,0x48,0x08};
 if(!hook(0xc140d0,temporalSig,sizeof(temporalSig),reinterpret_cast<void*>(temporalHook),reinterpret_cast<void**>(&temporalOriginal))||!hook(0xc11d20,dlssPrepareSig,sizeof(dlssPrepareSig),reinterpret_cast<void*>(dlssPrepareHook),reinterpret_cast<void**>(&dlssPrepareOriginal))||!NativeSettings88::Initialize(base,log)){MH_Uninitialize();log("startup configuration missing or changed; relaunch using the new launcher");return 11;}
 void* renderer=nullptr;const auto initDeadline=GetTickCount64()+30000;
 while(GetTickCount64()<initDeadline){renderer=read<void*>(reinterpret_cast<void*>(base),0x23a35d0);if(renderer && read<void*>(renderer,0x30130) && read<unsigned>(renderer,0x97c)>0)break;Sleep(20);}
 if(!GpuFrame::Initialize(renderer,base,directory,log)){MH_Uninitialize();log("frame diagnostic initialization unavailable; no hooks activated");return 7;}
 if(!FirstPerson195::Initialize(base,directory,log)){MH_Uninitialize();log("first-person native layout check failed; no hooks activated");return 15;}
 TrackedCamera::Initialize(base,log);
 if(!BodyFacing197::Initialize(base,directory,log)){MH_Uninitialize();log("character camera consumer check failed; no hooks activated");return 16;}
 const unsigned char rootSignature[]={0x48,0x8b,0xc4,0x48,0x89,0x58,0x08};
 const unsigned char updateSig[]={0x48,0x89,0x5c,0x24,0x08,0x48,0x89,0x74,0x24,0x10};
 if(!hook(0xd02790,rootSignature,sizeof(rootSignature),reinterpret_cast<void*>(prepareRootHook),reinterpret_cast<void**>(&prepareRootOriginal))||!hook(0xcf9ea0,updateSig,sizeof(updateSig),reinterpret_cast<void*>(updateCameraHook),reinterpret_cast<void**>(&updateCameraOriginal))){MH_Uninitialize();return 8;}
 if(!Capture::Initialize(renderer,base,directory,log)){MH_Uninitialize();log("capture initialization failed; no hooks activated");return 5;}
 if(SlingReticle::Initialize(base,log))log("Sling reticle native draw hooks ready");
 else log("Sling reticle signatures or hooks unavailable; original reticle active");
 if(MH_EnableHook(MH_ALL_HOOKS)!=MH_OK){MH_Uninitialize();log("hook activation failed");return 4;}
 if(Config88::Get().dlss&&!NativeDLSS78::Activate()){MH_DisableHook(MH_ALL_HOOKS);log("DLSS API-table activation refused");return 13;}
 InterlockedExchange(&RequiemVRState,2);log("Runtime ready; automatic menu screen, F7 manual screen, F9 recenter, F10 stop; no frame or time cap");
 bool armed=RequiemXR::Start();uint64_t readyFrame=0,nextSummary=GetTickCount64()+10000;
 if(!armed)log("Runtime XR worker launch failed");
 while(armed&&!shutdownRequested.load()){
  Sleep(20);Capture::Poll();
  if(!diagnosticOverrides.load()&&RequiemXR::Running()){diagnosticOverrides=true;NativeSettings88::Active(true);readyFrame=renders.load()+60;log("Runtime headset active; native stereo warm-up target=%llu",readyFrame);}
  if(readyFrame&&renders.load()>=readyFrame)GpuFrame::Request();
  if(RequiemXR::SubmittedPairs())InterlockedExchange(&RequiemVRState,3);
  if((GetAsyncKeyState(VK_F10)&0x8000)||GpuFrame::Done())break;
  if(GetTickCount64()>=nextSummary){log("Runtime summary prepare=%llu render=%llu pairs=%u XR=%llu",frames.load(),renders.load(),GpuFrame::Index(),RequiemXR::SubmittedPairs());nextSummary=GetTickCount64()+10000;}
 }
 InterlockedExchange(&RequiemVRState,4);
 GpuFrame::requested=false;BodyFacing197::Stop();FirstPerson195::Stop();TrackedCamera::Stop();RequiemXR::Stop();
 diagnosticOverrides=false;SlingReticle::Active(false);NativeSettings88::Active(false);
 for(unsigned j=0;j<100 && GpuFrame::Capturing();++j)Sleep(100);
 if(GpuFrame::Capturing()){log("capture still awaiting Present; retained safe observer hooks until Present or process exit");return 0;}
 for(unsigned drain=0;drain<50&&!Capture::Drained();++drain){Capture::Poll();Sleep(100);}if(!Capture::Drained())Capture::Abort();
 const auto drain=frames.load()+4;const auto end=GetTickCount64()+1500;while(frames.load()<drain && GetTickCount64()<end)Sleep(5);
 for(unsigned j=0;armed&&j<50&&!RequiemXR::Stopped();++j){Capture::Poll();Sleep(100);}if(armed&&!RequiemXR::Stopped()){log("XR worker still exiting; retaining hooks and module");return 0;}
 if(!NativeSettings88::Restored()||!Subtitles138::Restored()){log("native settings restoration pending; hooks retained for next game frame");return 0;}
 log("DLSS paired resolves left=%llu right=%llu",temporalEyes[0].load(),temporalEyes[1].load());
 NativeDLSS78::Restore();NativeDLSS78::Summary();
 MH_DisableHook(MH_ALL_HOOKS);Capture::ResultsSucceeded();InterlockedExchange(&RequiemVRState,5);log("Runtime stopped; original rendering restored");return 0;
}
}
extern "C" __declspec(dllexport) DWORD WINAPI RequiemRequestStop(void*){shutdownRequested=true;return 0;}
BOOL WINAPI DllMain(HINSTANCE instance,DWORD reason,LPVOID){if(reason==DLL_PROCESS_ATTACH){self=instance;DisableThreadLibraryCalls(instance);HANDLE thread=CreateThread(nullptr,0,worker,nullptr,0,nullptr);if(thread)CloseHandle(thread);}return TRUE;}
