#include "BodyFacing197.h"
#include "TrackedCamera197.h"
#include <windows.h>
#include <MinHook.h>
#include <array>
#include <cstring>
#include <cstdio>
#include <stdexcept>
namespace {bool valid=true;unsigned copies{};Tracking65::Matrix originalHeading=Tracking65::identity();void expect(bool b,const char* s){if(!b)throw std::runtime_error(s);}template<class T>void put(void* p,size_t o,T v){memcpy(static_cast<char*>(p)+o,&v,sizeof(v));}}
namespace TrackedCamera {bool CharacterHeading(void*,const Tracking65::Matrix* actual,Tracking65::Matrix& out){if(!valid)return false;++copies;out=*actual;for(unsigned r=0;r<3;++r)for(unsigned c=0;c<3;++c)out.m[r*4+c]=originalHeading.m[r*4+c];return true;}}
int main(){wchar_t tmp[MAX_PATH],dir[MAX_PATH],ini[MAX_PATH];GetTempPathW(MAX_PATH,tmp);GetTempFileNameW(tmp,L"rqf",0,dir);DeleteFileW(dir);CreateDirectoryW(dir,nullptr);swprintf_s(ini,L"%s\\RequiemVR.ini",dir);
 try{
 auto image=static_cast<char*>(VirtualAlloc(nullptr,0xe00000,MEM_RESERVE|MEM_COMMIT,PAGE_EXECUTE_READWRITE));expect(image,"allocation");auto base=reinterpret_cast<uintptr_t>(image);
 const unsigned char getter[]={0x48,0x8b,0x51,0x68,0x48,0x85,0xd2,0x75,0x10,0x33,0xc0,0x48,0x8b,0x80,0x10,0x01,0,0,0x48,0x05,0x50,0x03,0,0,0xc3,0x8b,0x41,0x70,0x39,0x42,0x18,0x75,0xe8,0x48,0x8b,0x02,0x48,0x8b,0x80,0x10,0x01,0,0,0x48,0x05,0x50,0x03,0,0,0xc3};
 memcpy(image+0xd00d90,getter,sizeof(getter));
 // This actual CALL returns at850f92, exactly as the game's converter does.
 const unsigned char caller[]={0x48,0x83,0xec,0x28,0x48,0x8b,0x0c,0xd1,0xe8,0xfe,0xfd,0x4a,0,0x48,0x83,0xc4,0x28,0xc3};memcpy(image+0x850f85,caller,sizeof(caller));
 // A second native caller must still receive the tracked canonical pointer.
 memcpy(image+0x860f85,caller,sizeof(caller));auto displacement=int32_t(0xd00d90-(0x860f8d+5));put(image,0x860f8e,displacement);
 std::array<char,0x80> viewport{};std::array<char,0x20> handle{};std::array<char,0x120> node{};std::array<char,0x400> camera{};
 auto root=viewport.data(),hp=handle.data(),np=node.data(),cp=camera.data();put(root,0x68,hp);put(root,0x70,7u);put(hp,0,np);put(hp,0x18,7u);put(np,0x110,cp);
 auto tracked=Tracking65::identity();tracked.m[0]=0;tracked.m[2]=1;tracked.m[8]=-1;tracked.m[10]=0;tracked.m[12]=12;put(cp,0x350,tracked);
 expect(MH_Initialize()==MH_OK,"MH init");expect(BodyFacing197::Initialize(base,dir,nullptr),"native guard");expect(MH_EnableHook(image+0xd00d90)==MH_OK,"hook enable");FlushInstructionCache(GetCurrentProcess(),image,0xe00000);
 using Fn=Tracking65::Matrix*(*)(void**,uintptr_t);auto control=reinterpret_cast<Fn>(image+0x850f85),other=reinterpret_cast<Fn>(image+0x860f85);void* roots[]={root};auto canonical=reinterpret_cast<Tracking65::Matrix*>(cp+0x350);
 auto result=control(roots,0);expect(result!=canonical&&result->m[0]==1&&result->m[12]==12&&copies==1,"native character call not redirected");expect(!memcmp(canonical,&tracked,64),"canonical tracked camera changed");expect(other(roots,0)==canonical&&copies==1,"visibility/other caller decoupled");
 valid=false;expect(control(roots,0)==canonical,"invalid/expired camera did not fall back");valid=true;
 WritePrivateProfileStringW(L"Camera",L"BodyFollowsHead",L"1",ini);BodyFacing197::Frame();expect(control(roots,0)==canonical,"comparison toggle did not restore original");
 WritePrivateProfileStringW(L"Camera",L"BodyFollowsHead",L"0",ini);Sleep(210);BodyFacing197::Frame();expect(control(roots,0)!=canonical,"decoupling setting did not reload");
 BodyFacing197::Stop();expect(control(roots,0)==canonical,"stop did not restore original getter");expect(MH_DisableHook(MH_ALL_HOOKS)==MH_OK,"disable");MH_Uninitialize();DeleteFileW(ini);RemoveDirectoryW(dir);
 puts("FACING197 PASS actual native getter/MinHook and CALL return filter, unmodified visibility pointer and canonical camera, invalid-camera fallback, live INI and stop");return 0;
 }catch(const std::exception& e){DeleteFileW(ini);RemoveDirectoryW(dir);printf("FACING197 FAIL %s\n",e.what());return 1;}}
