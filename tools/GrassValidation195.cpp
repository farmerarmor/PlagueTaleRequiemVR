#include "Grass195.h"
#include <windows.h>
#include <array>
#include <cstdio>
#include <cstring>
#include <stdexcept>
namespace {void check(bool b,const char* why){if(!b)throw std::runtime_error(why);}template<class T>void put(void* p,size_t o,T v){memcpy(static_cast<char*>(p)+o,&v,sizeof(v));}}
int main(){wchar_t root[MAX_PATH],name[MAX_PATH];GetTempPathW(MAX_PATH,root);GetTempFileNameW(root,L"rqg",0,name);DeleteFileW(name);CreateDirectoryW(name,nullptr);wchar_t ini[MAX_PATH];swprintf_s(ini,L"%s\\RequiemVR.ini",name);
 try{
 std::array<char,0xb00> wrapper{};std::array<char,0x20> blob{},code{};auto bp=blob.data(),cp=code.data();put(wrapper.data(),0xa28,bp);put(bp,8,cp);put(bp,0x10,size_t(14832));memcpy(cp,"DXBC",4);
 const unsigned char digest[]={0x8a,0x55,0x1a,0x70,0x94,0xfe,0x21,0xf1,0x26,0x48,0x51,0xb1,0x5b,0x8b,0x9b,0x88};memcpy(cp+4,digest,16);put(cp,24,14832u);
 auto a=reinterpret_cast<ID3D12GraphicsCommandList*>(1),b=reinterpret_cast<ID3D12GraphicsCommandList*>(2);
 Grass195::Initialize(name,nullptr);Grass195::Native(a,1,wrapper.data());check(!Grass195::Suppress(a),"default must retain grass");
 WritePrivateProfileStringW(L"Effects",L"DisableGrass",L"1",ini);Sleep(260);Grass195::Poll();check(Grass195::Suppress(a),"marked native VS not skipped");check(!Grass195::Suppress(b),"foreign list suppressed");
 Grass195::Native(a,0,nullptr);check(Grass195::Suppress(a),"pixel bind lost selected VS");Grass195::Native(a,1,nullptr);check(!Grass195::Suppress(a),"next VS inherited grass mask");
 Grass195::Native(a,1,wrapper.data());Grass195::Compute(a);check(!Grass195::Suppress(a),"compute inherited graphics skip");
 Grass195::Native(a,1,wrapper.data());Grass195::Reset(a);check(!Grass195::Suppress(a),"reset inherited previous recording");
 Grass195::Native(a,1,wrapper.data());Grass195::Forget(a);check(!Grass195::Suppress(a),"closed list inherited grass mask");
 cp[4]^=1;Grass195::Native(a,1,wrapper.data());check(!Grass195::Suppress(a),"different digest suppressed");cp[4]^=1;put(bp,0x10,size_t(14831));Grass195::Native(a,1,wrapper.data());check(!Grass195::Suppress(a),"different size suppressed");put(bp,0x10,size_t(14832));
 Grass195::Native(a,1,reinterpret_cast<void*>(1));check(!Grass195::Suppress(a),"invalid wrapper suppressed");Grass195::Native(a,1,wrapper.data());Grass195::Stop();check(!Grass195::Suppress(a),"stop did not release grass skip");
 DeleteFileW(ini);RemoveDirectoryW(name);puts("GRASS195 PASS default opt-in, live INI, exact signature, per-list/native stage isolation, reset/close/compute/stop");return 0;
 }catch(const std::exception& e){DeleteFileW(ini);RemoveDirectoryW(name);printf("GRASS195 FAIL %s\n",e.what());return 1;}}
