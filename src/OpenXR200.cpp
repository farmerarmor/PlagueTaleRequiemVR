#include "OpenXR200.h"
#include "FrameDemand200.h"
#include "PairRing75.h"
#include "ProjectionCompose75.h"
#include "Config88.h"
#include <windows.h>
#include <d3d12.h>
#include <dxgi1_4.h>
#include <openxr/openxr.h>
#include <openxr/openxr_platform.h>
#include <wrl/client.h>
#include <atomic>
#include <vector>
#include <array>
#include <cstring>
#include <cmath>
#include <algorithm>
using Microsoft::WRL::ComPtr;
namespace RequiemXR {namespace {
ComPtr<ID3D12Device> device;ComPtr<ID3D12CommandQueue> queue;ComPtr<ID3D12Fence> copyDone;LogFn print{};
std::atomic<bool> started{},stop{},stopped{},running{},projectionEnabled{true},recenterPending{},autoScreen{};std::atomic<uint64_t> submissions{},recommended{};
FrameDemand200::Demand demand;std::atomic<bool> eventWake{true};wchar_t performanceIni[32768]{};
XrInstance instance{};XrSystemId system{};XrSession session{};XrActionSet actions{};XrSpace space{},headSpace{};XrSwapchain swapchain{};XrSessionState state=XR_SESSION_STATE_UNKNOWN;
std::vector<XrSwapchainImageD3D12KHR> images;
struct Copy {ComPtr<ID3D12CommandAllocator> allocator;ComPtr<ID3D12GraphicsCommandList> list;uint64_t value{};};std::vector<Copy> copies;
SRWLOCK trackingLock=SRWLOCK_INIT;Tracking65::Sample latest;uint64_t trackingCounter{};
unsigned width{},height{};uint64_t nextCopy{},lastUse{},lastFrame{};PairRing::Pair current{};bool anchorValid{};XrPosef anchor{{0,0,0,1},{0,0,-2}};HANDLE gpuEvent{};
bool good(XrResult result,const char* op){if(XR_FAILED(result)){if(print)print("XR88 %s result=%d",op,result);return false;}return true;}
D3D12_RESOURCE_BARRIER barrier(ID3D12Resource* r,D3D12_RESOURCE_STATES a,D3D12_RESOURCE_STATES b){D3D12_RESOURCE_BARRIER v{};v.Type=D3D12_RESOURCE_BARRIER_TYPE_TRANSITION;v.Transition={r,D3D12_RESOURCE_BARRIER_ALL_SUBRESOURCES,a,b};return v;}
bool waitGpu(uint64_t value){if(copyDone->GetCompletedValue()>=value)return true;if(FAILED(copyDone->SetEventOnCompletion(value,gpuEvent)))return false;return WaitForSingleObject(gpuEvent,2000)==WAIT_OBJECT_0;}
bool initialize(){
 uint32_t count=0;if(!good(xrEnumerateInstanceExtensionProperties(nullptr,0,&count,nullptr),"extensions count"))return false;std::vector<XrExtensionProperties> extensions(count,{XR_TYPE_EXTENSION_PROPERTIES});if(!good(xrEnumerateInstanceExtensionProperties(nullptr,count,&count,extensions.data()),"extensions"))return false;
 if(std::none_of(extensions.begin(),extensions.end(),[](const auto& e){return !strcmp(e.extensionName,XR_KHR_D3D12_ENABLE_EXTENSION_NAME);}))return false;
 const char* enabled[]={XR_KHR_D3D12_ENABLE_EXTENSION_NAME};XrInstanceCreateInfo info{XR_TYPE_INSTANCE_CREATE_INFO};strcpy_s(info.applicationInfo.applicationName,"RequiemVR");info.applicationInfo.applicationVersion=88;info.applicationInfo.apiVersion=XR_API_VERSION_1_0;info.enabledExtensionCount=1;info.enabledExtensionNames=enabled;
 if(!good(xrCreateInstance(&info,&instance),"create instance"))return false;XrInstanceProperties props{XR_TYPE_INSTANCE_PROPERTIES};if(good(xrGetInstanceProperties(instance,&props),"instance properties"))print("XR88 runtime=%s",props.runtimeName);
 XrSystemGetInfo systemInfo{XR_TYPE_SYSTEM_GET_INFO};systemInfo.formFactor=XR_FORM_FACTOR_HEAD_MOUNTED_DISPLAY;if(!good(xrGetSystem(instance,&systemInfo,&system),"get connected headset"))return false;
 PFN_xrGetD3D12GraphicsRequirementsKHR requirements{};if(!good(xrGetInstanceProcAddr(instance,"xrGetD3D12GraphicsRequirementsKHR",reinterpret_cast<PFN_xrVoidFunction*>(&requirements)),"D3D12 requirements function"))return false;XrGraphicsRequirementsD3D12KHR required{XR_TYPE_GRAPHICS_REQUIREMENTS_D3D12_KHR};if(!good(requirements(instance,system,&required),"D3D12 requirements"))return false;
 auto luid=device->GetAdapterLuid();if(memcmp(&luid,&required.adapterLuid,sizeof(luid))){print("XR88 game/headset GPU adapter mismatch");return false;}
 XrViewConfigurationView config[2]{{XR_TYPE_VIEW_CONFIGURATION_VIEW},{XR_TYPE_VIEW_CONFIGURATION_VIEW}};uint32_t views=0;if(!good(xrEnumerateViewConfigurationViews(instance,system,XR_VIEW_CONFIGURATION_TYPE_PRIMARY_STEREO,2,&views,config),"view configuration")||views!=2)return false;
 const unsigned rw=std::max(config[0].recommendedImageRectWidth,config[1].recommendedImageRectWidth),rh=std::max(config[0].recommendedImageRectHeight,config[1].recommendedImageRectHeight);recommended.store((uint64_t(rh)<<32)|rw);
 print("XR88 recommendedEye=%ux%u native target requested",rw,rh);
 XrGraphicsBindingD3D12KHR graphics{XR_TYPE_GRAPHICS_BINDING_D3D12_KHR};graphics.device=device.Get();graphics.queue=queue.Get();XrSessionCreateInfo create{XR_TYPE_SESSION_CREATE_INFO};create.next=&graphics;create.systemId=system;
 if(!good(xrCreateSession(instance,&create,&session),"create D3D12 session"))return false;
 XrActionSetCreateInfo ai{XR_TYPE_ACTION_SET_CREATE_INFO};strcpy_s(ai.actionSetName,"session");strcpy_s(ai.localizedActionSetName,"Requiem VR session");if(!good(xrCreateActionSet(instance,&ai,&actions),"create session action set"))return false;
 XrSessionActionSetsAttachInfo attach{XR_TYPE_SESSION_ACTION_SETS_ATTACH_INFO};attach.countActionSets=1;attach.actionSets=&actions;if(!good(xrAttachSessionActionSets(session,&attach),"attach session action set"))return false;
 XrReferenceSpaceCreateInfo reference{XR_TYPE_REFERENCE_SPACE_CREATE_INFO};reference.poseInReferenceSpace.orientation.w=1;reference.referenceSpaceType=XR_REFERENCE_SPACE_TYPE_LOCAL;if(!good(xrCreateReferenceSpace(session,&reference,&space),"create LOCAL space"))return false;reference.referenceSpaceType=XR_REFERENCE_SPACE_TYPE_VIEW;if(!good(xrCreateReferenceSpace(session,&reference,&headSpace),"create head space"))return false;return true;
}
bool poll(){XrEventDataBuffer e{XR_TYPE_EVENT_DATA_BUFFER};XrResult result;while((result=xrPollEvent(instance,&e))==XR_SUCCESS){if(e.type==XR_TYPE_EVENT_DATA_SESSION_STATE_CHANGED){auto& change=*reinterpret_cast<XrEventDataSessionStateChanged*>(&e);if(change.session==session){state=change.state;print("XR88 session state=%d",state);if(state==XR_SESSION_STATE_READY&&!running){XrSessionBeginInfo bi{XR_TYPE_SESSION_BEGIN_INFO};bi.primaryViewConfigurationType=XR_VIEW_CONFIGURATION_TYPE_PRIMARY_STEREO;if(!good(xrBeginSession(session,&bi),"begin session"))return false;running=true;}if(state==XR_SESSION_STATE_STOPPING&&running){xrEndSession(session);running=false;}if(state==XR_SESSION_STATE_EXITING||state==XR_SESSION_STATE_LOSS_PENDING)return false;}}else if(e.type==XR_TYPE_EVENT_DATA_INSTANCE_LOSS_PENDING)return false;else if(e.type==XR_TYPE_EVENT_DATA_REFERENCE_SPACE_CHANGE_PENDING)anchorValid=false;e={XR_TYPE_EVENT_DATA_BUFFER};}return result==XR_EVENT_UNAVAILABLE;}
bool ensureSwapchain(unsigned w,unsigned h){if(swapchain){if(width==w&&height==h)return true;if(!waitGpu(nextCopy))return false;copies.clear();images.clear();if(!good(xrDestroySwapchain(swapchain),"destroy resized swapchain"))return false;swapchain=XR_NULL_HANDLE;print("XR88 rebuilding swapchain %ux%u -> %ux%u",width,height,w,h);}uint32_t n=0;if(!good(xrEnumerateSwapchainFormats(session,0,&n,nullptr),"formats count"))return false;std::vector<int64_t> formats(n);if(!good(xrEnumerateSwapchainFormats(session,n,&n,formats.data()),"formats"))return false;
 int64_t format=DXGI_FORMAT_R8G8B8A8_UNORM_SRGB;if(std::find(formats.begin(),formats.end(),format)==formats.end()){print("XR88 matching sRGB texture family unavailable");return false;}
 XrSwapchainCreateInfo ci{XR_TYPE_SWAPCHAIN_CREATE_INFO};ci.usageFlags=XR_SWAPCHAIN_USAGE_COLOR_ATTACHMENT_BIT|XR_SWAPCHAIN_USAGE_TRANSFER_DST_BIT;ci.format=format;ci.sampleCount=1;ci.width=w;ci.height=h;ci.faceCount=1;ci.arraySize=2;ci.mipCount=1;if(!good(xrCreateSwapchain(session,&ci,&swapchain),"create stereo swapchain"))return false;
 if(!good(xrEnumerateSwapchainImages(swapchain,0,&n,nullptr),"image count")||n>16)return false;images.assign(n,{XR_TYPE_SWAPCHAIN_IMAGE_D3D12_KHR});if(!good(xrEnumerateSwapchainImages(swapchain,n,&n,reinterpret_cast<XrSwapchainImageBaseHeader*>(images.data())),"images"))return false;copies.resize(n);
 for(auto& c:copies){if(FAILED(device->CreateCommandAllocator(D3D12_COMMAND_LIST_TYPE_DIRECT,IID_PPV_ARGS(&c.allocator)))||FAILED(device->CreateCommandList(0,D3D12_COMMAND_LIST_TYPE_DIRECT,c.allocator.Get(),nullptr,IID_PPV_ARGS(&c.list)))||FAILED(c.list->Close()))return false;}
 if(!ProjectionCompose75::Initialize(device.Get(),n,print))return false;
 width=w;height=h;print("XR88 swapchain eye=%ux%u array=2 images=%u format=%lld",w,h,n,format);return true;
}
bool frame(){
 static bool wakeDown=false;const bool wake=(GetAsyncKeyState(VK_CONTROL)&0x8000)&&(GetAsyncKeyState(VK_F8)&0x8000);
 DWORD foreground{};GetWindowThreadProcessId(GetForegroundWindow(),&foreground);
 if(wake&&!wakeDown&&foreground==GetCurrentProcessId()){
  const bool value=!eventWake.load();if(WritePrivateProfileStringW(L"Performance",L"EventFrameWake",value?L"1":L"0",performanceIni)){
   eventWake=value;if(print)print("PACING200 Ctrl+F8 EventFrameWake=%d",value);
  }
 }wakeDown=wake;
 static bool screenDown=false,centerDown=false,manualScreen=false;const bool screen=(GetAsyncKeyState(VK_F7)&0x8000)!=0;if(screen&&!screenDown)manualScreen=!manualScreen;screenDown=screen;const bool enabled=!(autoScreen.load()||manualScreen);if(enabled!=projectionEnabled.exchange(enabled)){anchorValid=false;if(enabled)recenterPending=true;print("XR88 mode=%s automaticMenu=%d manualScreen=%d",enabled?"VR":"stereo screen",autoScreen.load(),manualScreen);}const bool center=(GetAsyncKeyState(VK_F9)&0x8000)!=0;if(center&&!centerDown&&!projectionEnabled.load())anchorValid=false;centerDown=center;
 static bool cross=false,crossDown=false;const bool pressed=(GetAsyncKeyState(VK_F6)&0x8000)!=0;if(pressed&&!crossDown)cross=!cross;crossDown=pressed;XrFrameWaitInfo wi{XR_TYPE_FRAME_WAIT_INFO};XrFrameState fs{XR_TYPE_FRAME_STATE};if(!good(xrWaitFrame(session,&wi,&fs),"wait frame"))return false;XrFrameBeginInfo begin{XR_TYPE_FRAME_BEGIN_INFO};if(!good(xrBeginFrame(session,&begin),"begin frame"))return false;

 Tracking65::Sample sample;sample.id=++trackingCounter;sample.tick=GetTickCount64();sample.time=fs.predictedDisplayTime;
 XrViewLocateInfo locate{XR_TYPE_VIEW_LOCATE_INFO};locate.viewConfigurationType=XR_VIEW_CONFIGURATION_TYPE_PRIMARY_STEREO;locate.displayTime=fs.predictedDisplayTime;locate.space=space;XrViewState viewState{XR_TYPE_VIEW_STATE};XrView views[2]{{XR_TYPE_VIEW},{XR_TYPE_VIEW}};uint32_t viewCount=0;XrSpaceLocation head{XR_TYPE_SPACE_LOCATION};
 if(XR_SUCCEEDED(xrLocateViews(session,&locate,&viewState,2,&viewCount,views))&&viewCount==2&&(viewState.viewStateFlags&3)==3&&XR_SUCCEEDED(xrLocateSpace(headSpace,space,fs.predictedDisplayTime,&head))&&(head.locationFlags&3)==3){
  static_assert(sizeof(Tracking65::Pose)==sizeof(XrPosef));memcpy(&sample.head,&head.pose,sizeof(XrPosef));for(unsigned e=0;e<2;++e){memcpy(&sample.eyes[e].pose,&views[e].pose,sizeof(XrPosef));sample.eyes[e].fov={views[e].fov.angleLeft,views[e].fov.angleRight,views[e].fov.angleUp,views[e].fov.angleDown};}sample.valid=true;
 }
 AcquireSRWLockExclusive(&trackingLock);latest=sample;ReleaseSRWLockExclusive(&trackingLock);
 demand.Offer(fs.shouldRender);PairRing::Pair fresh{};if(PairRing::AcquireQueued(fresh,queue.Get())){if(current.texture)PairRing::Consumed(current.slot,copyDone.Get(),lastUse);current=fresh;lastUse=0;}
 XrCompositionLayerQuad quads[2]{{XR_TYPE_COMPOSITION_LAYER_QUAD},{XR_TYPE_COMPOSITION_LAYER_QUAD}};XrCompositionLayerProjection projection{XR_TYPE_COMPOSITION_LAYER_PROJECTION};XrCompositionLayerProjectionView projected[2]{{XR_TYPE_COMPOSITION_LAYER_PROJECTION_VIEW},{XR_TYPE_COMPOSITION_LAYER_PROJECTION_VIEW}};const XrCompositionLayerBaseHeader* layers[2]{};unsigned layerCount=0;bool ok=true;
 if(fs.shouldRender&&current.texture&&ensureSwapchain(current.width,current.height)){
  uint32_t index=0;XrSwapchainImageAcquireInfo acquire{XR_TYPE_SWAPCHAIN_IMAGE_ACQUIRE_INFO};ok=good(xrAcquireSwapchainImage(swapchain,&acquire,&index),"acquire image");
  if(ok){XrSwapchainImageWaitInfo wait{XR_TYPE_SWAPCHAIN_IMAGE_WAIT_INFO};wait.timeout=XR_INFINITE_DURATION;ok=good(xrWaitSwapchainImage(swapchain,&wait),"wait image");if(ok&&index<copies.size()){
   auto& c=copies[index];ok=waitGpu(c.value);if(ok)ok=SUCCEEDED(c.allocator->Reset())&&SUCCEEDED(c.list->Reset(c.allocator.Get(),nullptr));
   if(ok){if(current.metadata.projection)ok=ProjectionCompose75::Record(c.list.Get(),current.texture,images[index].texture,index,current.metadata,cross);
    else{auto a=barrier(current.texture,D3D12_RESOURCE_STATE_COMMON,D3D12_RESOURCE_STATE_COPY_SOURCE);auto b=barrier(images[index].texture,D3D12_RESOURCE_STATE_RENDER_TARGET,D3D12_RESOURCE_STATE_COPY_DEST);D3D12_RESOURCE_BARRIER before[]={a,b};c.list->ResourceBarrier(2,before);for(unsigned e=0;e<2;++e){D3D12_TEXTURE_COPY_LOCATION from{};from.pResource=current.texture;from.Type=D3D12_TEXTURE_COPY_TYPE_SUBRESOURCE_INDEX;from.SubresourceIndex=e;D3D12_TEXTURE_COPY_LOCATION to{};to.pResource=images[index].texture;to.Type=D3D12_TEXTURE_COPY_TYPE_SUBRESOURCE_INDEX;to.SubresourceIndex=e;c.list->CopyTextureRegion(&to,0,0,0,&from,nullptr);}std::swap(a.Transition.StateBefore,a.Transition.StateAfter);std::swap(b.Transition.StateBefore,b.Transition.StateAfter);D3D12_RESOURCE_BARRIER after[]={a,b};c.list->ResourceBarrier(2,after);}

    if(ok)ok=SUCCEEDED(c.list->Close());if(ok){ID3D12CommandList* list=c.list.Get();queue->ExecuteCommandLists(1,&list);c.value=lastUse=++nextCopy;ok=SUCCEEDED(queue->Signal(copyDone.Get(),c.value));}
   }
  }XrSwapchainImageReleaseInfo release{XR_TYPE_SWAPCHAIN_IMAGE_RELEASE_INFO};if(!good(xrReleaseSwapchainImage(swapchain,&release),"release image"))ok=false;}
  if(ok){if(!anchorValid){XrSpaceLocation location{XR_TYPE_SPACE_LOCATION};if(XR_SUCCEEDED(xrLocateSpace(headSpace,space,fs.predictedDisplayTime,&location))&&(location.locationFlags&3)==3){const auto& q=location.pose.orientation;const float fx=-2*(q.x*q.z+q.w*q.y),fz=-(1-2*(q.x*q.x+q.y*q.y));float yaw=std::atan2(-fx,-fz);anchor.orientation={0,std::sin(yaw*.5f),0,std::cos(yaw*.5f)};anchor.position=location.pose.position;anchor.position.x-=2*std::sin(yaw);anchor.position.z-=2*std::cos(yaw);anchorValid=true;}}

   if(current.metadata.projection&&current.metadata.sample.valid){for(unsigned eye=0;eye<2;++eye){auto& v=projected[eye];auto& source=current.metadata.sample.eyes[eye];memcpy(&v.pose,&source.pose,sizeof(XrPosef));v.fov={source.fov.left,source.fov.right,source.fov.up,source.fov.down};v.subImage.swapchain=swapchain;v.subImage.imageArrayIndex=eye;v.subImage.imageRect={{0,0},{int32_t(width),int32_t(height)}};}projection.space=space;projection.viewCount=2;projection.views=projected;layers[layerCount++]=reinterpret_cast<XrCompositionLayerBaseHeader*>(&projection);}
   else if(anchorValid)for(unsigned eye=0;eye<2;++eye){auto& q=quads[eye];q.space=space;q.eyeVisibility=eye?XR_EYE_VISIBILITY_RIGHT:XR_EYE_VISIBILITY_LEFT;q.subImage.swapchain=swapchain;q.subImage.imageArrayIndex=eye;q.subImage.imageRect={{0,0},{int32_t(width),int32_t(height)}};q.pose=anchor;q.size={3.2f,3.2f/Config88::Get().screenAspect};layers[layerCount++]=reinterpret_cast<XrCompositionLayerBaseHeader*>(&q);}
  }
 }
 XrFrameEndInfo end{XR_TYPE_FRAME_END_INFO};end.displayTime=fs.predictedDisplayTime;end.environmentBlendMode=XR_ENVIRONMENT_BLEND_MODE_OPAQUE;end.layerCount=layerCount;end.layers=layers;ok=good(xrEndFrame(session,&end),"end frame")&&ok;
 if(ok&&layerCount){auto n=++submissions;if(n<=2&&current.metadata.projection)for(unsigned e=0;e<2;++e){auto& src=current.metadata.rendered[e];auto& dst=current.metadata.sample.eyes[e];print("XR88 mapped eye=%u sourceFov=(%g,%g,%g,%g) targetFov=(%g,%g,%g,%g) sourceQ=(%g,%g,%g,%g) targetQ=(%g,%g,%g,%g) eyePosition=(%g,%g,%g)",e,src.fov.left,src.fov.right,src.fov.up,src.fov.down,dst.fov.left,dst.fov.right,dst.fov.up,dst.fov.down,src.pose.orientation.x,src.pose.orientation.y,src.pose.orientation.z,src.pose.orientation.w,dst.pose.orientation.x,dst.pose.orientation.y,dst.pose.orientation.z,dst.pose.orientation.w,dst.pose.position.x,dst.pose.position.y,dst.pose.position.z);}if(n<=2||n%120==0)print("XR88 submitted=%llu sourceFrame=%llu leftFrame=%llu rightFrame=%llu fresh=%d layers=%u tracked=%d pose=%llu",n,current.frame,current.frame,current.frame,current.frame!=lastFrame,layerCount,current.metadata.projection,current.metadata.sample.id);lastFrame=current.frame;}
 PairRing::Poll();return ok;
}
DWORD WINAPI worker(void*){gpuEvent=CreateEventW(nullptr,FALSE,FALSE,nullptr);bool ok=gpuEvent&&initialize();if(ok)print("XR88 session initialized");while(ok&&!stop.load()){ok=poll();if(!ok)break;if(running)ok=frame();else Sleep(10);}
 demand.Stop();if(lastUse)waitGpu(lastUse);if(current.texture)PairRing::Consumed(current.slot,copyDone.Get(),lastUse);current={};PairRing::Poll();if(session&&running)xrRequestExitSession(session);
 if(swapchain)xrDestroySwapchain(swapchain);if(headSpace)xrDestroySpace(headSpace);if(space)xrDestroySpace(space);if(session)xrDestroySession(session);if(actions)xrDestroyActionSet(actions);if(instance)xrDestroyInstance(instance);if(gpuEvent)CloseHandle(gpuEvent);running=false;stopped=true;print("XR88 stopped submitted=%llu success=%d",submissions.load(),ok);return 0;}
}
bool Initialize(ID3D12Device* d,LogFn log){device=d;print=log;D3D12_COMMAND_QUEUE_DESC desc{};desc.Type=D3D12_COMMAND_LIST_TYPE_DIRECT;return SUCCEEDED(device->CreateCommandQueue(&desc,IID_PPV_ARGS(&queue)))&&SUCCEEDED(device->CreateFence(0,D3D12_FENCE_FLAG_NONE,IID_PPV_ARGS(&copyDone)))&&demand.Initialize();}
bool Start(){bool expected=false;if(!started.compare_exchange_strong(expected,true))return false;HANDLE thread=CreateThread(nullptr,0,worker,nullptr,0,nullptr);if(!thread){stopped=true;return false;}CloseHandle(thread);return true;}
void Stop(){stop=true;demand.Stop();}
bool Stopped(){return stopped.load();}
bool ClaimFrame(){return running.load()&&!stop.load()&&demand.TryClaim();}
bool EventWakeEnabled(){return eventWake.load();}
bool WaitClaimFrame(unsigned timeoutMS){return running.load()&&!stop.load()&&demand.WaitClaim(timeoutMS);}
void ConfigurePerformance(const wchar_t* directory){swprintf_s(performanceIni,L"%s\\RequiemVR.ini",directory);eventWake=GetPrivateProfileIntW(L"Performance",L"EventFrameWake",1,performanceIni)!=0;}
bool Latest(Tracking65::Sample& sample){AcquireSRWLockShared(&trackingLock);sample=latest;ReleaseSRWLockShared(&trackingLock);return sample.valid&&GetTickCount64()-sample.tick<500;}
bool ProjectionEnabled(){return projectionEnabled.load();}
void AutomaticScreen(bool on){autoScreen=on;}
bool RecommendedEye(unsigned& w,unsigned& h){auto v=recommended.load();w=unsigned(v);h=unsigned(v>>32);return w>=16&&h>=16;}
bool TakeRecenter(){return recenterPending.exchange(false);}
bool Running(){return running.load()&&!stopped.load();}
uint64_t SubmittedPairs(){return submissions.load();}
}
