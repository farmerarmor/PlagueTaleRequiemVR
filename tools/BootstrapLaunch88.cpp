#include "BootstrapLaunch88.h"
#include "BootstrapProtocol88.h"
#include "Config88.h"
#include <windows.h>
#include <shlobj.h>
#include "DesktopSettings88.h"
#include <tlhelp32.h>
#include <openxr/openxr.h>
#include <vector>
#include <fstream>
#include <stdexcept>
#include <cstring>
#include <algorithm>
#include <cmath>
namespace fs=std::filesystem;
namespace BootstrapLaunch88 {namespace {
struct Handle{HANDLE h{};Handle(HANDLE v=nullptr):h(v){}~Handle(){if(h&&h!=INVALID_HANDLE_VALUE)CloseHandle(h);}operator HANDLE()const{return h;}explicit operator bool()const{return h&&h!=INVALID_HANDLE_VALUE;}Handle(const Handle&)=delete;};
void expect(bool b,const char* m){if(!b)throw std::runtime_error(m);}
uintptr_t module(DWORD pid,const wchar_t* name){Handle snapshot(CreateToolhelp32Snapshot(TH32CS_SNAPMODULE|TH32CS_SNAPMODULE32,pid));MODULEENTRY32W m{sizeof(m)};if(snapshot&&Module32FirstW(snapshot,&m))do{if(!_wcsicmp(m.szModule,name))return reinterpret_cast<uintptr_t>(m.modBaseAddr);}while(Module32NextW(snapshot,&m));return 0;}
DWORD exportRva(const fs::path& dll,const char* name){std::ifstream f(dll,std::ios::binary|std::ios::ate);expect(bool(f),"Startup DLL missing");auto size=f.tellg();expect(size>512&&size<64*1024*1024,"Invalid startup DLL size");std::vector<unsigned char> b(static_cast<size_t>(size));f.seekg(0);f.read(reinterpret_cast<char*>(b.data()),b.size());auto raw=[&](size_t o,size_t n){expect(o<=b.size()&&n<=b.size()-o,"Invalid startup PE range");return b.data()+o;};auto dos=reinterpret_cast<const IMAGE_DOS_HEADER*>(raw(0,sizeof(IMAGE_DOS_HEADER)));expect(dos->e_magic==IMAGE_DOS_SIGNATURE&&dos->e_lfanew>0,"Invalid startup DLL");auto nt=reinterpret_cast<const IMAGE_NT_HEADERS64*>(raw(dos->e_lfanew,sizeof(IMAGE_NT_HEADERS64)));expect(nt->Signature==IMAGE_NT_SIGNATURE&&nt->FileHeader.Machine==IMAGE_FILE_MACHINE_AMD64,"Startup DLL is not x64");auto sections=reinterpret_cast<const IMAGE_SECTION_HEADER*>(raw(dos->e_lfanew+offsetof(IMAGE_NT_HEADERS64,OptionalHeader)+nt->FileHeader.SizeOfOptionalHeader,nt->FileHeader.NumberOfSections*sizeof(IMAGE_SECTION_HEADER)));
 auto at=[&](DWORD r,size_t n){for(unsigned j=0;j<nt->FileHeader.NumberOfSections;++j){auto& s=sections[j];if(r>=s.VirtualAddress&&uint64_t(r)-s.VirtualAddress<s.SizeOfRawData){auto d=r-s.VirtualAddress;expect(n<=s.SizeOfRawData-d,"Invalid export size");return raw(s.PointerToRawData+d,n);}}throw std::runtime_error("Startup export outside PE");};auto table=reinterpret_cast<const IMAGE_EXPORT_DIRECTORY*>(at(nt->OptionalHeader.DataDirectory[IMAGE_DIRECTORY_ENTRY_EXPORT].VirtualAddress,sizeof(IMAGE_EXPORT_DIRECTORY)));expect(table->NumberOfNames<4096&&table->NumberOfFunctions<4096,"Invalid export table");auto names=reinterpret_cast<const DWORD*>(at(table->AddressOfNames,table->NumberOfNames*4));auto ord=reinterpret_cast<const WORD*>(at(table->AddressOfNameOrdinals,table->NumberOfNames*2));auto funcs=reinterpret_cast<const DWORD*>(at(table->AddressOfFunctions,table->NumberOfFunctions*4));for(unsigned j=0;j<table->NumberOfNames;++j){std::string s;for(unsigned k=0;k<128;++k){auto c=*at(names[j]+k,1);if(!c)break;s+=char(c);}if(s==name){expect(ord[j]<table->NumberOfFunctions,"Invalid export ordinal");auto address=funcs[ord[j]];auto prefix=reinterpret_cast<const uint32_t*>(at(address,8));expect(prefix[0]==Bootstrap88::Magic&&prefix[1]==Bootstrap88::Version,"Startup DLL protocol mismatch");return address;}}throw std::runtime_error("Startup protocol export missing");}
void desktopSettings(unsigned w,unsigned h){
 wchar_t docs[MAX_PATH];if(FAILED(SHGetFolderPathW(nullptr,CSIDL_PERSONAL,nullptr,SHGFP_TYPE_CURRENT,docs)))return;
 auto file=fs::path(docs)/L"My Games"/L"A Plague Tale Requiem"/L"ENGINESETTINGS";std::ifstream in(file,std::ios::binary|std::ios::ate);if(!in)return;auto size=in.tellg();expect(size>=0&&size<2*1024*1024,"Unexpected native settings size");std::string text(size_t(size),'\0');in.seekg(0);in.read(text.data(),text.size());expect(bool(in),"Cannot read native settings");in.close();if(!DesktopSettings88::Restore(text,w,h))return;
 auto backup=file;backup+=L".RequiemVR-desktop.bak";if(!fs::exists(backup))fs::copy_file(file,backup);
 auto temporary=file;temporary+=L".RequiemVR-tmp-"+std::to_wstring(GetCurrentProcessId());{std::ofstream out(temporary,std::ios::binary|std::ios::trunc);out.write(text.data(),text.size());out.close();expect(bool(out),"Cannot write desktop settings");}
 expect(MoveFileExW(temporary.c_str(),file.c_str(),MOVEFILE_REPLACE_EXISTING|MOVEFILE_WRITE_THROUGH),"Cannot restore desktop resolution");
}
void eyeSize(unsigned& w,unsigned& h){XrInstance instance{};XrInstanceCreateInfo ci{XR_TYPE_INSTANCE_CREATE_INFO};strcpy_s(ci.applicationInfo.applicationName,"RequiemVR launcher");ci.applicationInfo.apiVersion=XR_API_VERSION_1_0;expect(XR_SUCCEEDED(xrCreateInstance(&ci,&instance)),"Cannot query OpenXR runtime");XrSystemGetInfo si{XR_TYPE_SYSTEM_GET_INFO};si.formFactor=XR_FORM_FACTOR_HEAD_MOUNTED_DISPLAY;XrSystemId system{};auto a=xrGetSystem(instance,&si,&system);XrViewConfigurationView v[2]{{XR_TYPE_VIEW_CONFIGURATION_VIEW},{XR_TYPE_VIEW_CONFIGURATION_VIEW}};uint32_t n=0;auto b=XR_FAILED(a)?a:xrEnumerateViewConfigurationViews(instance,system,XR_VIEW_CONFIGURATION_TYPE_PRIMARY_STEREO,2,&n,v);xrDestroyInstance(instance);expect(XR_SUCCEEDED(b)&&n==2,"Connect PC VR before launching with headset resolution");w=std::max(v[0].recommendedImageRectWidth,v[1].recommendedImageRectWidth);h=std::max(v[0].recommendedImageRectHeight,v[1].recommendedImageRectHeight);}
}
void Check(const fs::path& bootstrap){exportRva(bootstrap,"RequiemBootstrapInfo");}
void CheckRunning(uint32_t pid,const fs::path& bootstrap){const auto rva=exportRva(bootstrap,"RequiemBootstrapInfo");const auto loaded=module(pid,bootstrap.filename().c_str());expect(loaded!=0,"Close and relaunch Requiem through the updated launcher first");Handle process(OpenProcess(PROCESS_QUERY_INFORMATION|PROCESS_VM_READ,FALSE,pid));expect(bool(process),"Cannot inspect startup state");Bootstrap88::Info info;SIZE_T read{};expect(ReadProcessMemory(process,reinterpret_cast<void*>(loaded+rva),&info,sizeof(info),&read)&&read==sizeof(info)&&info.magic==Bootstrap88::Magic&&info.version==Bootstrap88::Version&&info.state==3,"Startup settings are missing or from an older build; relaunch through the updated launcher");}
bool Ready(uint32_t pid,const fs::path& bootstrap){
 const auto rva=exportRva(bootstrap,"RequiemBootstrapInfo");
 const auto loaded=module(pid,bootstrap.filename().c_str());
 if(!loaded)return false;
 Handle process(OpenProcess(PROCESS_QUERY_INFORMATION|PROCESS_VM_READ,FALSE,pid));
 if(!process)return false;
 auto read=[&](uintptr_t address,auto& value){
  SIZE_T got{};return ReadProcessMemory(process,reinterpret_cast<const void*>(address),&value,sizeof(value),&got)&&got==sizeof(value);
 };
 Bootstrap88::Info info;
 if(!read(loaded+rva,info))return false;
 expect(info.magic==Bootstrap88::Magic&&info.version==Bootstrap88::Version&&info.state<6,"Startup rendering setup failed; see RequiemVRBootstrap.log");
 if(info.state!=3)return false;
 const auto image=module(pid,L"APlagueTaleRequiem_x64.exe");
 uintptr_t renderer{},device{};unsigned targets{};
 if(!image||!read(image+0x23a35d0,renderer)||!renderer||
    !read(renderer+0x30130,device)||!device||!read(renderer+0x97c,targets)||!targets)return false;
 if(info.dlss){
  uintptr_t callback{};
  if(!module(pid,L"sl.interposer.dll")||!read(image+0x23a6270,callback)||!callback)return false;
 }
 return true;
}
void Start(const fs::path& game,const fs::path& bootstrap,const fs::path& directory){expect(fs::is_regular_file(bootstrap),"RequiemVRBootstrap.dll is missing");auto infoRva=exportRva(bootstrap,"RequiemBootstrapInfo");Config88::Load(directory.c_str(),nullptr);auto cfg=Config88::Get();Bootstrap88::Parameters params;params.dlss=cfg.dlss;params.useHeadset=cfg.headsetResolution;if(params.useHeadset){unsigned w{},h{};eyeSize(w,h);params.width=std::clamp(unsigned(std::lround(w*cfg.resolutionScale)),16u,8192u);params.height=std::clamp(unsigned(std::lround(h*cfg.resolutionScale)),16u,8192u);desktopSettings(params.width,params.height);}
 std::wstring command=L"\""+game.wstring()+L"\"";STARTUPINFOW si{sizeof(si)};PROCESS_INFORMATION pi{};expect(CreateProcessW(game.c_str(),command.data(),nullptr,nullptr,FALSE,0,nullptr,game.parent_path().c_str(),&si,&pi),"Cannot launch Requiem");Handle process(pi.hProcess),primary(pi.hThread);params.pid=pi.dwProcessId;
 wchar_t name[96];swprintf_s(name,L"Local\\RequiemVR88-%lu",params.pid);Handle mapping(CreateFileMappingW(INVALID_HANDLE_VALUE,nullptr,PAGE_READWRITE,0,sizeof(params),name));expect(bool(mapping),"Cannot create startup configuration");auto shared=MapViewOfFile(mapping,FILE_MAP_WRITE,0,0,sizeof(params));expect(shared!=nullptr,"Cannot map startup configuration");memcpy(shared,&params,sizeof(params));UnmapViewOfFile(shared);
 auto load=GetProcAddress(GetModuleHandleW(L"kernel32.dll"),"LoadLibraryW");HMODULE owner{};expect(GetModuleHandleExW(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS|GET_MODULE_HANDLE_EX_FLAG_UNCHANGED_REFCOUNT,reinterpret_cast<LPCWSTR>(load),&owner),"Cannot identify Windows loader");wchar_t path[32768];GetModuleFileNameW(owner,path,32768);uintptr_t remoteOwner{};for(unsigned k=0;k<200&&!remoteOwner;++k){remoteOwner=module(params.pid,fs::path(path).filename().c_str());if(!remoteOwner)Sleep(5);}expect(remoteOwner!=0,"Windows loader is not ready; game left running");auto value=fs::absolute(bootstrap).wstring();const auto bytes=(value.size()+1)*sizeof(wchar_t);auto memory=VirtualAllocEx(process,nullptr,bytes,MEM_RESERVE|MEM_COMMIT,PAGE_READWRITE);SIZE_T n{};expect(memory&&WriteProcessMemory(process,memory,value.c_str(),bytes,&n)&&n==bytes,"Cannot stage startup module");Handle thread(CreateRemoteThread(process,nullptr,0,reinterpret_cast<LPTHREAD_START_ROUTINE>(remoteOwner+reinterpret_cast<uintptr_t>(load)-reinterpret_cast<uintptr_t>(owner)),memory,0,nullptr));expect(bool(thread),"Cannot attach startup module");auto result=WaitForSingleObject(thread,10000);expect(result==WAIT_OBJECT_0,"Startup module load timed out; game left running");VirtualFreeEx(process,memory,0,MEM_RELEASE);
 uintptr_t loaded{};for(unsigned k=0;k<200&&!loaded;++k){loaded=module(params.pid,bootstrap.filename().c_str());if(!loaded)Sleep(5);}expect(loaded!=0,"Startup module did not load");Bootstrap88::Info info;auto end=GetTickCount64()+5000;do{SIZE_T got{};expect(ReadProcessMemory(process,reinterpret_cast<void*>(loaded+infoRva),&info,sizeof(info),&got)&&got==sizeof(info),"Cannot read startup status");if(info.state>=2)break;Sleep(5);}while(GetTickCount64()<end);expect(info.magic==Bootstrap88::Magic&&info.state>=2&&info.state<6,"Startup setup was refused; see RequiemVRBootstrap.log. Game left running");
}
}
