#include "ShaderHunter139.h"
#include <atomic>
#include <array>
#include <algorithm>
#include <memory>
#include <set>
#include <mutex>
#include <unordered_map>
#include <vector>
#include <string>
#include <cstdio>
#include <cstring>
namespace Hunter { namespace {
constexpr unsigned Stages=3; // Native bytecode wrappers independently verified for PS, VS, CS.
const char* labels[]={"PS","VS","CS"};
struct Shader {uint64_t hash{};unsigned stage{};std::vector<unsigned char> bytes;std::atomic<bool> held{};std::atomic<uint64_t> hits[3]{},skipped[3]{};};
struct NativeKey{void* shader{};unsigned stage{};bool operator==(const NativeKey&)const=default;};
struct KeyHash{size_t operator()(const NativeKey& k)const{return (reinterpret_cast<uintptr_t>(k.shader)>>3)^(k.stage*0x9e3779b9u);}};
using Pipeline=std::array<Shader*,Stages>;
std::mutex mutex;
std::vector<std::unique_ptr<Shader>> shaders;
struct CacheEntry{const void* code{};size_t bytes{};Shader* entry{};std::array<unsigned char,20> signature{};};
std::unordered_map<NativeKey,CacheEntry,KeyHash> cache;
std::unordered_map<ID3D12GraphicsCommandList*,Pipeline> lists;
std::vector<Shader*> catalog;
std::vector<unsigned> commands;
struct Mark {Shader* shader;uint64_t frame;bool held;};std::vector<Mark> marks;std::set<std::pair<unsigned,uint64_t>> heldKeys;bool heldDirty{};
std::atomic<bool> wanted{},collecting{};
std::atomic<Shader*> selection{};
std::atomic<uint64_t> total{},outside{},unknown{},indirectInferred{},bundles{},unsupported{};
thread_local bool inside{};thread_local int eye{};
uint64_t currentFrame{},scanStart{};bool scanning{},dirty=true;int cursor=-1;
wchar_t folder[32768]{};LogFn print{};HWND overlay{};std::wstring display=L"Requiem VR shader hunter";bool keyWas[5]{};uint64_t keyRepeat[5]{};
std::wstring path(const wchar_t* name){return std::wstring(folder)+L"\\"+name;}
void persistHeld(){if(!heldDirty)return;auto output=path(L"shader-hunter-held.txt"),temp=output+L".tmp";FILE* f{};if(_wfopen_s(&f,temp.c_str(),L"wb"))return;for(auto key:heldKeys)fprintf(f,"%s %016llx\n",labels[key.first],key.second);fclose(f);if(MoveFileExW(temp.c_str(),output.c_str(),MOVEFILE_REPLACE_EXISTING))heldDirty=false;}
bool codeFor(void* shader,unsigned stage,const void*& code,size_t& bytes){
 if(!shader)return false;
 const size_t offset=stage==0?0xaa8:stage==1?0xa28:0xa98;
 __try{auto blob=*reinterpret_cast<unsigned char**>(static_cast<unsigned char*>(shader)+offset);if(!blob)return false;code=*reinterpret_cast<const void**>(blob+8);bytes=*reinterpret_cast<size_t*>(blob+0x10);return code&&bytes>=32&&bytes<=16*1024*1024&&!memcmp(code,"DXBC",4)&&*reinterpret_cast<const unsigned*>(static_cast<const unsigned char*>(code)+24)==bytes;}__except(EXCEPTION_EXECUTE_HANDLER){return false;}
}
bool copyCode(void* dst,const void* src,size_t n){__try{memcpy(dst,src,n);return true;}__except(EXCEPTION_EXECUTE_HANDLER){return false;}}
bool validRaw(const void* code,size_t bytes){__try{return code&&bytes>=32&&bytes<=16*1024*1024&&!memcmp(code,"DXBC",4)&&*reinterpret_cast<const unsigned*>(static_cast<const unsigned char*>(code)+24)==bytes;}__except(EXCEPTION_EXECUTE_HANDLER){return false;}}
Shader* registerRaw(const void* code,size_t bytes,NativeKey key,unsigned stage){if(!validRaw(code,bytes))return nullptr;std::array<unsigned char,20> signature{};if(!copyCode(signature.data(),code,signature.size()))return nullptr;{std::lock_guard guard(mutex);auto it=cache.find(key);if(it!=cache.end()&&it->second.code==code&&it->second.bytes==bytes&&it->second.signature==signature)return it->second.entry;}
 std::vector<unsigned char> data(bytes);if(!copyCode(data.data(),code,bytes))return nullptr;
 uint64_t hash=14695981039346656037ull;for(auto b:data){hash^=b;hash*=1099511628211ull;}
 std::lock_guard guard(mutex);for(auto& s:shaders)if(s->hash==hash&&s->stage==stage){cache[key]={code,bytes,s.get(),signature};return s.get();}
 auto s=std::make_unique<Shader>();s->stage=stage;s->hash=hash;s->held=heldKeys.contains({stage,hash});s->bytes=std::move(data);auto result=s.get();shaders.push_back(std::move(s));cache[key]={code,bytes,result,signature};dirty=true;return result;
}
Shader* registerShader(void* shader,unsigned nativeStage,unsigned stage){const void* code{};size_t bytes{};if(!codeFor(shader,nativeStage,code,bytes))return nullptr;return registerRaw(code,bytes,{shader,nativeStage},stage);}

void saveStatus(){
 std::lock_guard guard(mutex);persistHeld();auto s=cursor>=0&&size_t(cursor)<catalog.size()?catalog[cursor]:nullptr;
 unsigned held=0;for(auto& entry:shaders)held+=entry->held.load();wchar_t line[1024];
 if(!wanted)swprintf_s(line,L"Requiem VR shader hunter OFF\nEnd: scan   Home: restore all\nPgUp/PgDn: preview   Delete: keep hidden + mark\nRegistered: %zu   held: %u",shaders.size(),held);
 else if(scanning)swprintf_s(line,L"Requiem VR shader hunter scanning...\nHome restores all; VR and DLSS stay active\nRegistered: %zu   held: %u",shaders.size(),held);
 else swprintf_s(line,L"HIDDEN %d / %zu   %hs %016llx\nPgUp/PgDn: preview (hold to repeat)\nDelete: keep hidden + mark   Home: restore all\nHeld: %u   skipped L/R: %llu / %llu",cursor+1,catalog.size(),s?labels[s->stage]:"--",s?s->hash:0,held,s?s->skipped[0].load():0,s?s->skipped[1].load():0);display=line;
 FILE* f{};auto output=path(L"shader-hunter-status.json"),temp=output+L".tmp";
 if(!_wfopen_s(&f,temp.c_str(),L"wb")){fprintf(f,"{\"enabled\":%s,\"scanning\":%s,\"frame\":%llu,\"index\":%d,\"count\":%zu,\"stage\":\"%s\",\"hash\":\"%016llx\",\"registered\":%zu,\"held\":%u,\"skippedLeft\":%llu,\"skippedRight\":%llu,\"skippedOutside\":%llu,\"unknownCommands\":%llu,\"inferredIndirect\":%llu,\"unfilteredBundles\":%llu,\"unsupportedBindings\":%llu}\n",wanted?"true":"false",scanning?"true":"false",currentFrame,cursor+1,catalog.size(),s?labels[s->stage]:"",s?s->hash:0,shaders.size(),held,s?s->skipped[0].load():0,s?s->skipped[1].load():0,s?s->skipped[2].load():0,unknown.load(),indirectInferred.load(),bundles.load(),unsupported.load());fclose(f);MoveFileExW(temp.c_str(),output.c_str(),MOVEFILE_REPLACE_EXISTING);}
 if(dirty){dirty=false;f=nullptr;if(!_wfopen_s(&f,path(L"shader-hunter-catalog.json").c_str(),L"wb")){fputs("{\"shaders\":[",f);bool first=true;for(auto entry:catalog){fprintf(f,"%s{\"stage\":\"%s\",\"hash\":\"%016llx\",\"bytes\":%zu,\"left\":%llu,\"right\":%llu,\"outsidePair\":%llu,\"held\":%s}",first?"":",",labels[entry->stage],entry->hash,entry->bytes.size(),entry->hits[0].load(),entry->hits[1].load(),entry->hits[2].load(),entry->held?"true":"false");first=false;}fputs("]}\n",f);fclose(f);}}
 for(auto mark:marks){auto entry=mark.shader;wchar_t name[100];swprintf_s(name,L"marked-%hs-%016llx.cso",labels[entry->stage],entry->hash);f=nullptr;if(!_wfopen_s(&f,path(name).c_str(),L"wb")){fwrite(entry->bytes.data(),1,entry->bytes.size(),f);fclose(f);}f=nullptr;if(!_wfopen_s(&f,path(L"shader-hunter-marks.jsonl").c_str(),L"ab")){fprintf(f,"{\"frame\":%llu,\"stage\":\"%s\",\"hash\":\"%016llx\",\"held\":%s,\"skippedLeft\":%llu,\"skippedRight\":%llu,\"skippedOutside\":%llu}\n",mark.frame,labels[entry->stage],entry->hash,mark.held?"true":"false",entry->skipped[0].load(),entry->skipped[1].load(),entry->skipped[2].load());fclose(f);}if(print)print("HUNTER139 MARKED frame=%llu stage=%s hash=%016llx held=%u",mark.frame,labels[entry->stage],entry->hash,mark.held);}
 marks.clear();
}
LRESULT CALLBACK overlayProc(HWND h,UINT msg,WPARAM w,LPARAM l){if(msg==WM_PAINT){PAINTSTRUCT ps;auto dc=BeginPaint(h,&ps);RECT r;GetClientRect(h,&r);FillRect(dc,&r,static_cast<HBRUSH>(GetStockObject(BLACK_BRUSH)));SetBkMode(dc,TRANSPARENT);SetTextColor(dc,RGB(220,245,220));auto old=SelectObject(dc,GetStockObject(DEFAULT_GUI_FONT));r.left=10;r.top=8;DrawTextW(dc,display.c_str(),-1,&r,DT_LEFT|DT_NOPREFIX);SelectObject(dc,old);EndPaint(h,&ps);return 0;}return DefWindowProcW(h,msg,w,l);}
}
bool Initialize(const wchar_t* directory,LogFn log){wcscpy_s(folder,directory);print=log;{FILE* file{};if(!_wfopen_s(&file,path(L"shader-hunter-held.txt").c_str(),L"rb")){char stage[8]{};unsigned long long hash{};while(fscanf_s(file,"%7s %llx",stage,unsigned(sizeof(stage)),&hash)==2)for(unsigned i=0;i<Stages;++i)if(!strcmp(stage,labels[i]))heldKeys.insert({i,hash});fclose(file);}}WNDCLASSW cls{};cls.lpfnWndProc=overlayProc;cls.hInstance=GetModuleHandleW(nullptr);cls.lpszClassName=L"RequiemVRHunter139";RegisterClassW(&cls);overlay=CreateWindowExW(WS_EX_TOPMOST|WS_EX_TOOLWINDOW|WS_EX_NOACTIVATE|WS_EX_LAYERED|WS_EX_TRANSPARENT,cls.lpszClassName,L"Requiem VR shader hunter",WS_POPUP,0,0,510,112,nullptr,nullptr,cls.hInstance,nullptr);if(overlay)SetLayeredWindowAttributes(overlay,0,220,LWA_ALPHA);if(print)print("HUNTER139 native late-attach registry ready, no AA/preset/camera overrides; End/PgUp/PgDn/Delete/Home");return true;}
void Native(ID3D12GraphicsCommandList* list,unsigned stage,void* shader){if(!list)return;unsigned slot;if(stage==0)slot=0;else if(stage==1)slot=1;else if(stage==5)slot=2;else{if(shader)++unsupported;return;}auto entry=shader?registerShader(shader,stage,slot):nullptr;std::lock_guard guard(mutex);auto& pipeline=lists[list];if(slot==2){pipeline[0]=pipeline[1]=nullptr;}else pipeline[2]=nullptr;pipeline[slot]=entry;}
void ActualCompute(ID3D12GraphicsCommandList* list,const void* code,size_t bytes){if(!list)return;auto entry=registerRaw(code,bytes,{const_cast<void*>(code),0x100},2);std::lock_guard guard(mutex);auto& pipeline=lists[list];pipeline[0]=pipeline[1]=nullptr;pipeline[2]=entry;}
void Clear(ID3D12GraphicsCommandList* list){std::lock_guard guard(mutex);lists[list]={};}
void Forget(ID3D12GraphicsCommandList* list){std::lock_guard guard(mutex);lists.erase(list);}
bool Suppress(ID3D12GraphicsCommandList* list,bool compute){if(!wanted.load())return false;auto selected=selection.load();unsigned bucket=inside?unsigned(eye):2;std::lock_guard guard(mutex);++total;if(!inside)++outside;auto it=lists.find(list);if(it==lists.end()){++unknown;return false;}bool known=false,skip=false;for(unsigned stage=0;stage<Stages;++stage){if((stage==2)!=compute)continue;auto s=it->second[stage];if(!s)continue;known=true;if(collecting)++s->hits[bucket];if(s==selected||s->held){skip=true;++s->skipped[bucket];}}if(!known)++unknown;return skip;}
bool Indirect(ID3D12GraphicsCommandList* list){bool compute=false,known=false;{std::lock_guard guard(mutex);auto it=lists.find(list);if(it!=lists.end()){compute=bool(it->second[2]);known=compute||it->second[0]||it->second[1];}}if(!known){if(wanted)++unknown;return false;}if(wanted)++indirectInferred;return Suppress(list,compute);}
void Bundle(){if(wanted)++bundles;}
void Command(unsigned command){if(command&16){wanted=false;selection=nullptr;collecting=false;}if(command&1)wanted=true;std::lock_guard guard(mutex);if(command&16){for(auto& s:shaders)s->held=false;heldKeys.clear();heldDirty=true;persistHeld();}commands.push_back(command);}
void Begin(uint64_t frame){inside=wanted.load();eye=0;std::lock_guard guard(mutex);currentFrame=frame;for(auto command:commands){if(command&16){scanning=false;cursor=-1;for(auto& s:shaders)s->held=false;dirty=true;continue;}if(command&1){scanning=true;selection=nullptr;collecting=false;scanStart=frame+60;cursor=-1;catalog.clear();unknown=0;bundles=0;outside=0;total=0;indirectInferred=0;unsupported=0;for(auto& s:shaders)for(unsigned b=0;b<3;++b){s->hits[b]=0;s->skipped[b]=0;}dirty=true;if(print)print("HUNTER139 scan requested frame=%llu",frame);continue;}if(!scanning&&!catalog.empty()){if(command&2)cursor=(cursor-1+int(catalog.size()))%int(catalog.size());if(command&4)cursor=(cursor+1)%int(catalog.size());if(cursor>=0&&(command&8)){auto s=catalog[cursor];bool held=!s->held.load();s->held=held;if(held)heldKeys.insert({s->stage,s->hash});else heldKeys.erase({s->stage,s->hash});heldDirty=true;persistHeld();marks.push_back({s,frame,held});dirty=true;}if(cursor>=0&&(command&6)&&print)print("HUNTER139 selected index=%d stage=%s hash=%016llx",cursor+1,labels[catalog[cursor]->stage],catalog[cursor]->hash);}}
 commands.clear();if(!wanted){inside=false;selection=nullptr;collecting=false;return;}if(scanning&&frame>=scanStart)collecting=true;if(!scanning&&cursor>=0)selection=catalog[cursor];}
void Eye(int value){if(value>=0&&value<2)eye=value;}
void End(){inside=false;std::lock_guard guard(mutex);if(scanning&&currentFrame>=scanStart+30){scanning=false;collecting=false;for(auto& s:shaders)if(s->hits[0]||s->hits[1]||s->hits[2])catalog.push_back(s.get());std::sort(catalog.begin(),catalog.end(),[](Shader* a,Shader* b){const unsigned rank[]={0,2,1};return a->stage!=b->stage?rank[a->stage]<rank[b->stage]:a->hash<b->hash;});cursor=catalog.empty()?-1:0;dirty=true;if(print)print("HUNTER139 scan complete shaders=%zu unknown=%llu inferredIndirect=%llu bundles=%llu unsupported=%llu",catalog.size(),unknown.load(),indirectInferred.load(),bundles.load(),unsupported.load());}}
void Poll(){DWORD pid{};auto foreground=GetForegroundWindow();GetWindowThreadProcessId(foreground,&pid);const bool focused=pid==GetCurrentProcessId();const int keys[]={VK_END,VK_PRIOR,VK_NEXT,VK_DELETE,VK_HOME};const unsigned actions[]={1,2,4,8,16};auto now=GetTickCount64();for(unsigned i=0;i<5;++i){const bool down=(GetAsyncKeyState(keys[i])&0x8000)!=0;const bool repeat=(i==1||i==2)&&down&&now>=keyRepeat[i];if(down&&(!keyWas[i]||repeat)&&(focused||i==4)){Command(actions[i]);keyRepeat[i]=now+500;}keyWas[i]=down;}
 FILE* f{};auto control=path(L"hunter-command.txt");if(!_wfopen_s(&f,control.c_str(),L"rb")){unsigned command{};if(fscanf_s(f,"%u",&command)==1)Command(command);fclose(f);DeleteFileW(control.c_str());}
 static uint64_t last{};if(now-last>250){last=now;saveStatus();if(overlay){RECT r{};if(focused&&GetWindowRect(foreground,&r)){SetWindowPos(overlay,HWND_TOPMOST,(std::max)(r.left,r.right-520),r.top+35,510,112,SWP_NOACTIVATE|SWP_SHOWWINDOW);InvalidateRect(overlay,nullptr,FALSE);}else ShowWindow(overlay,SW_HIDE);}}
 MSG msg;while(PeekMessageW(&msg,nullptr,0,0,PM_REMOVE)){TranslateMessage(&msg);DispatchMessageW(&msg);}}
void Shutdown(){wanted=false;selection=nullptr;collecting=false;{std::lock_guard guard(mutex);for(auto& s:shaders)s->held=false;}saveStatus();if(overlay){DestroyWindow(overlay);overlay=nullptr;}}
}
