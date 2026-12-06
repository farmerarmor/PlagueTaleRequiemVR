#include "Mist204.h"
#include <windows.h>
#include <array>
#include <cstdio>
#include <cstring>
#include <stdexcept>
namespace {void check(bool b,const char* why){if(!b)throw std::runtime_error(why);}template<class T>void put(void* p,size_t o,T v){memcpy(static_cast<char*>(p)+o,&v,sizeof(v));}}
int main(){wchar_t root[MAX_PATH],name[MAX_PATH];GetTempPathW(MAX_PATH,root);GetTempFileNameW(root,L"rqg",0,name);DeleteFileW(name);CreateDirectoryW(name,nullptr);wchar_t ini[MAX_PATH];swprintf_s(ini,L"%s\\RequiemVR.ini",name);
 try{
 std::array<char,0xb00> wrapper{};std::array<char,0x20> blob{},code{};auto bp=blob.data(),cp=code.data();put(wrapper.data(),0xaa8,bp);put(bp,8,cp);put(bp,0x10,size_t(12496));memcpy(cp,"DXBC",4);
 const unsigned char digest[]={0x76,0x4e,0xc5,0x44,0x84,0xe6,0xad,0x37,0x36,0x4a,0x57,0x6c,0xcc,0x82,0x69,0xe6};memcpy(cp+4,digest,16);put(cp,24,12496u);
 auto a=reinterpret_cast<ID3D12GraphicsCommandList*>(1),b=reinterpret_cast<ID3D12GraphicsCommandList*>(2);
 Mist204::Initialize(0,name,nullptr);Mist204::Native(a,0,wrapper.data(),nullptr);check(Mist204::Suppress(a),"default must disable marked mist");
 WritePrivateProfileStringW(L"Effects",L"DisableMistParticles",L"0",ini);Sleep(260);Mist204::Poll();check(!Mist204::Suppress(a),"INI0 must restore marked mist");
 WritePrivateProfileStringW(L"Effects",L"DisableMistParticles",L"1",ini);Sleep(260);Mist204::Poll();check(Mist204::Suppress(a),"marked native PS not skipped");check(!Mist204::Suppress(b),"foreign list suppressed");
 Mist204::Native(a,1,nullptr,nullptr);check(Mist204::Suppress(a),"vertex bind lost selected PS");Mist204::Native(a,0,nullptr,nullptr);check(!Mist204::Suppress(a),"next PS inherited mist mask");
 Mist204::Native(a,0,wrapper.data(),nullptr);Mist204::Native(a,5,nullptr,nullptr);check(!Mist204::Suppress(a),"compute inherited graphics skip");
 Mist204::Native(a,0,wrapper.data(),nullptr);Mist204::Reset(a);check(!Mist204::Suppress(a),"reset inherited previous recording");
 Mist204::Native(a,0,wrapper.data(),nullptr);Mist204::Forget(a);check(!Mist204::Suppress(a),"closed list inherited mist mask");
 cp[4]^=1;Mist204::Native(a,0,wrapper.data(),nullptr);check(!Mist204::Suppress(a),"different digest suppressed");cp[4]^=1;put(bp,0x10,size_t(12495));Mist204::Native(a,0,wrapper.data(),nullptr);check(!Mist204::Suppress(a),"different size suppressed");put(bp,0x10,size_t(12496));
 Mist204::Native(a,0,reinterpret_cast<void*>(1),nullptr);check(!Mist204::Suppress(a),"invalid wrapper suppressed");Mist204::Native(a,0,wrapper.data(),nullptr);Mist204::Stop();check(!Mist204::Suppress(a),"stop did not release mist skip");
 DeleteFileW(ini);RemoveDirectoryW(name);puts("MIST214 PASS default removal and INI0 restoration, live INI, exact signature, per-list/native stage isolation, reset/close/compute/stop");return 0;
 }catch(const std::exception& e){DeleteFileW(ini);RemoveDirectoryW(name);printf("MIST214 FAIL %s\n",e.what());return 1;}}
