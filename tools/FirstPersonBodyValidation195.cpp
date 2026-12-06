#include "FirstPersonBody195.h"
#include "HeadMeshes195.h"
#include <windows.h>
#include <MinHook.h>
#include <array>
#include <cstdio>
#include <cstring>
#include <stdexcept>
using namespace FirstPersonGraph195;
extern "C" {int FirstPerson195TestBranch=-1;
struct Registers {uint64_t rax,rcx,rdx,r8,r9,r10,r11,r12,r13,rbx,r15,padding;uint32_t xmm[6][4];};
int FirstPerson195Harness(void*,void*,void*,void*,Registers*,void*);
void FirstPerson195Kept();void FirstPerson195Skipped();}
namespace {
template<class T>void put(void* p,size_t off,const T& value){memcpy(static_cast<unsigned char*>(p)+off,&value,sizeof(value));}
template<class T>T get(void* p,size_t off){T v;memcpy(&v,static_cast<unsigned char*>(p)+off,sizeof(v));return v;}
void expect(bool b,const char* why){if(!b)throw std::runtime_error(why);}
void jump(void* from,void* to){const unsigned char prefix[]={0xff,0x25,0,0,0,0};memcpy(from,prefix,6);put(from,6,to);}
}
int main(){try{
 auto image=static_cast<unsigned char*>(VirtualAlloc(nullptr,0x27a0000,MEM_RESERVE|MEM_COMMIT,PAGE_EXECUTE_READWRITE));expect(image,"fixture allocation");auto base=reinterpret_cast<uintptr_t>(image);
 std::array<unsigned char,0x2700> actor{};std::array<unsigned char,0x200> node{};std::array<unsigned char,0x160> skel{};
 std::array<unsigned char,0x50> lodData{};std::array<unsigned char,0x10> skelList{};
 std::array<unsigned char,0x980> info{};std::array<unsigned char,0x60> packet{};std::array<unsigned char,0x80> mesh{},meshData{};
 std::array<unsigned char,0x80> root{};std::array<unsigned char,0x180> cameraNode{};std::array<unsigned char,0x500> camera{};std::array<unsigned char,0xa00> renderer{};std::array<std::array<unsigned char,0x20>,5> refs{};
 auto type=[&](void* object,uintptr_t vtable){put(object,0,base+vtable);};
 auto link=[&](void* object,size_t off,void* target,unsigned i){auto ref=refs[i].data();put(object,off,ref);put(object,off+8,7u+i);put(ref,0,target);put(ref,0x18,7u+i);};
 type(actor.data(),0x1878d38);type(node.data(),0x1a3b348);type(skel.data(),0x1a4ad08);type(mesh.data(),0x1b67108);type(meshData.data(),0x1b672c8);type(root.data(),0x1ae6d18);type(cameraNode.data(),0x1a3b348);type(camera.data(),0x1a476e8);
 link(actor.data(),0x188,node.data(),0);link(node.data(),0x20,actor.data(),1);link(node.data(),0x10,node.data(),2);auto ld=lodData.data(),sl=skelList.data();put(node.data(),0x118,ld);put(ld,0x30,sl);link(sl,0,skel.data(),3);link(root.data(),0x68,cameraNode.data(),4);auto cameraPtr=camera.data();put(cameraNode.data(),0x110,cameraPtr);put(info.data(),0x698,cameraPtr);
 auto rp=renderer.data(),rootPtr=root.data(),source=actor.data(),infoPtr=info.data(),nodePtr=node.data();
 put(image,0x23a35d0,rp);put(rp,0x9c8,rootPtr);put(image,0x23a5c10,source);put(info.data(),0x690,rootPtr);put(info.data(),0x740,source);put(info.data(),0x950,uint64_t(0x40000));put(packet.data(),0,infoPtr);put(packet.data(),0x50,nodePtr);
 auto entry=HeadMeshes195::entries[1];put(mesh.data(),8,entry.name);put(mesh.data(),0x24,entry.centerY);put(mesh.data(),0x2c,entry.radius);put(meshData.data(),0x20,8u);put(meshData.data(),0x28,1.f);
 // Execute the actual native TEST/JNE/MOVSS bytes through MinHook's real
 // mid-block trampoline, not a replacement implementation of the branch.
 const unsigned char bytes[]={0x44,0x85,0x79,0x20,0x0f,0x85,0x9f,0x08,0,0,0xf3,0x0f,0x10,0x41,0x28};
 memcpy(image+0xf9773f,bytes,sizeof(bytes));jump(image+0xf9774e,reinterpret_cast<void*>(FirstPerson195Kept));
 const unsigned char skip[]={0xff,0x44,0x24,0x60,0x48,0x83,0xc2,0x10};memcpy(image+0xf97fe8,skip,sizeof(skip));
 // Initialize checks the native skip prefix before replacing the fixture's
 // loop-increment destination with an observation stub.
 expect(MH_Initialize()==MH_OK,"MinHook initialization");expect(FirstPersonBody195::Initialize(base,nullptr),"exact visibility hook guards");
 jump(image+0xf97fe8,reinterpret_cast<void*>(FirstPerson195Skipped));expect(MH_EnableHook(image+0xf9773f)==MH_OK,"mid-block hook activation");FlushInstructionCache(GetCurrentProcess(),image+0xf9773f,0x8c0);
 Player player{reinterpret_cast<uintptr_t>(actor.data()),reinterpret_cast<uintptr_t>(node.data()),Tracking65::identity()};
 auto verify=[&](int expected){Registers regs{};FirstPerson195TestBranch=-1;int branch=FirstPerson195Harness(packet.data(),skel.data(),mesh.data(),meshData.data(),&regs,image+0xf9773f);expect(branch==expected,"wrong native head/body branch");
  expect(regs.rax==0x8899aabbccddeeffull&&regs.rcx==reinterpret_cast<uintptr_t>(meshData.data())&&regs.rdx==0x1122334455667788ull&&regs.r8==0x2233445566778899ull&&regs.r9==0x33445566778899aaull&&regs.r10==0x445566778899aabbull&&regs.r11==0x5566778899aabbccull,"live volatile register corrupted");
  expect(regs.r12==reinterpret_cast<uintptr_t>(skel.data())&&regs.r13==reinterpret_cast<uintptr_t>(packet.data())&&regs.rbx==reinterpret_cast<uintptr_t>(mesh.data())&&regs.r15==2,"live nonvolatile register corrupted");
  for(unsigned x=0;x<6;++x)for(unsigned k=0;k<4;++k)expect(regs.xmm[x][k]==((!expected&&!x&&k)?0u:0x3f800000u),"native XMM state corrupted");};
 put(node.data(),0x8c,0.f);FirstPersonBody195::Apply(&player,true,true);expect(get<float>(node.data(),0x8c)==1,"body visibility not restored");verify(1);
 put(mesh.data(),8,uint64_t(0xbc983c8a4f32c0d4ull));verify(0);put(mesh.data(),8,entry.name); // body/hands mesh remains native
 put(mesh.data(),0x24,entry.centerY+.2f);verify(0);put(mesh.data(),0x24,entry.centerY); // incompatible name reuse
 put(info.data(),0x950,uint64_t(0));verify(1); // geometry record has no render-context flags
 void* none{};put(info.data(),0x690,none);verify(0);put(info.data(),0x690,rootPtr);
 put(info.data(),0x740,none);verify(1); // geometry record has no render-source field
 put(info.data(),0x698,none);verify(0);put(info.data(),0x698,cameraPtr); // foreign/shadow camera
 put(packet.data(),0x50,none);verify(0);put(packet.data(),0x50,nodePtr); // other actor fast path
 put(refs[3].data(),0x18,0u);verify(0);put(refs[3].data(),0x18,10u); // expired skeleton handle
 // A locally selected Hugo uses the same generation and primary-camera guards.
 type(actor.data(),0x18eb430);auto originalEntry=entry;entry=HeadMeshes195::entries[22];
 put(mesh.data(),8,entry.name);put(mesh.data(),0x24,entry.centerY);put(mesh.data(),0x2c,entry.radius);verify(1);
 type(actor.data(),0x1878d38);entry=originalEntry;put(mesh.data(),8,entry.name);put(mesh.data(),0x24,entry.centerY);put(mesh.data(),0x2c,entry.radius);
 FirstPersonBody195::Apply(&player,true,false);verify(0);expect(get<float>(node.data(),0x8c)==1,"head toggle hid body");
 put(meshData.data(),0x20,10u);verify(1);put(meshData.data(),0x20,8u); // displaced native JNE taken, no head mask
 FirstPersonBody195::Apply(&player,false,true);verify(0);expect(get<float>(node.data(),0x8c)==0,"body OFF did not restore native fade");
 FirstPersonBody195::Apply(&player,true,true);put(node.data(),0x8c,.375f);FirstPersonBody195::Restore();expect(get<float>(node.data(),0x8c)==.375f,"new native visibility write overwritten");
 FirstPersonBody195::Apply(&player,true,true);FirstPersonBody195::RestoreNativeOnly();expect(get<float>(node.data(),0x8c)==.375f,"camera-source restoration");verify(1); // active head scope survives canonical camera restoration
 FirstPersonBody195::Apply(nullptr,true,true);verify(0);
 put(node.data(),0x8c,NAN);FirstPersonBody195::Apply(&player,true,true);expect(std::isnan(get<float>(node.data(),0x8c)),"invalid alpha touched");verify(0);
 put(node.data(),0x8c,.25f);FirstPersonBody195::Apply(&player,true,true);put(refs[2].data(),0x18,0u);FirstPersonBody195::Restore();expect(get<float>(node.data(),0x8c)==1,"expired node ownership overwritten");put(refs[2].data(),0x18,9u);
 put(node.data(),0x8c,.5f);FirstPersonBody195::Apply(&player,true,true);FirstPersonBody195::Stop();expect(get<float>(node.data(),0x8c)==.5f,"stop visibility restoration");verify(0);
 expect(MH_DisableHook(MH_ALL_HOOKS)==MH_OK,"disable");MH_Uninitialize();
 puts("FP195 PASS actual mid-block MinHook TEST/JNE relocation, GPR/XMM preservation, local head/body isolation, geometry viewport/camera guards, stale generations, native-update ownership, toggle and stop restoration");return 0;
 }catch(const std::exception& e){printf("FP195 FAIL %s\n",e.what());return 1;}}
