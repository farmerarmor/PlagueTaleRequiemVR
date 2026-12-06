#include "TrackedCamera197.h"
#include "FirstPerson195.h"
#include "FirstPersonGraph195.h"
#include "FirstPersonMath187.h"
#include "OpenXR78.h"
#include <windows.h>
#include <array>
#include <cstdio>
#include <cstring>
#include <stdexcept>
using namespace Tracking65;
namespace {Sample latest;bool running=true,projectionMode=true;void* root;void* camera;void* entity;void* transform;Matrix nativeWorld;bool sawNativeUpdate{};
template<class T>void put(void* p,size_t off,const T& value){memcpy(static_cast<unsigned char*>(p)+off,&value,sizeof(value));}
template<class T>T get(void* p,size_t off){T v;memcpy(&v,static_cast<unsigned char*>(p)+off,sizeof(v));return v;}
void expect(bool b,const char* m){if(!b)throw std::runtime_error(m);}
void same(const Matrix& a,const Matrix& b,const char* msg){for(unsigned i=0;i<16;++i)expect(std::abs(a.m[i]-b.m[i])<.0001f,msg);}
void setCamera(const Matrix& w){put(camera,0x350,w);Matrix inv;expect(inverse(w,inv),"inverse");put(camera,0x390,inv);for(unsigned k=0;k<3;++k){put(camera,0x3d0+k*4,w.m[12+k]);put(camera,0x30c+k*4,w.m[8+k]);put(camera,0x318+k*4,w.m[4+k]);put(camera,0x324+k*4,w.m[12+k]);put(camera,0x3dc+k*4,w.m[8+k]);const float f=w.m[12+k]+w.m[8+k]*1.25f;put(camera,0x3e8+k*4,f);}}
void prepare(void* r,bool,bool){expect(r==root,"root");if(running&&projectionMode)expect(std::abs(get<float>(camera,0x330)-1.66f)<.00001f,"native vertical FOV coverage");auto w=get<Matrix>(camera,0x350);put(camera,0xa0,w);auto cull=get<Matrix>(camera,0xe0);cull.m[15]=2;put(camera,0xe0,cull);auto info=static_cast<unsigned char*>(root)+0x39e0;put(info,0x80,w);put(info,0x690,root);put(info,0x698,camera);for(unsigned k=0;k<3;++k)put(info,0x410+k*4,get<float>(transform,0x30+k*4));}
void update(void* c,void* e){expect(c==camera&&e==entity,"updater identity");same(get<Matrix>(camera,0x350),nativeWorld,"native updater saw tracked matrix feedback");expect(std::abs(get<float>(transform,0x30)-101)<.0001f,"new native entity position overwritten");for(unsigned k=0;k<3;++k)nativeWorld.m[12+k]=get<float>(transform,0x30+k*4);setCamera(nativeWorld);sawNativeUpdate=true;}
}
namespace RequiemXR {bool ProjectionEnabled(){return projectionMode;}bool TakeRecenter(){return false;}bool Running(){return running;}bool Latest(Sample& s){s=latest;return s.valid;}}
int main(){try{
 auto base=static_cast<unsigned char*>(VirtualAlloc(nullptr,0x27a0000,MEM_RESERVE|MEM_COMMIT,PAGE_READWRITE));expect(base!=nullptr,"allocation");std::array<unsigned char,0x9000> renderer{};std::array<unsigned char,0x4800> rootData{};std::array<unsigned char,0x180> entityData{};std::array<unsigned char,0x40> handle{};std::array<unsigned char,0x500> cameraData{};std::array<unsigned char,0x80> transformData{};
 root=rootData.data();camera=cameraData.data();entity=entityData.data();transform=transformData.data();auto rp=renderer.data();put(base,0x23a35d0,rp);put(rp,0x9c8,root);const auto game=reinterpret_cast<uintptr_t>(base);put(root,0,game+0x1ae6d18);auto hp=handle.data();put(root,0x68,hp);put(root,0x70,7u);put(hp,0,entity);put(hp,0x18,7u);put(entity,0x110,camera);put(entity,0x168,transform);
 nativeWorld=identity();nativeWorld.m[10]=-1;nativeWorld.m[12]=100;nativeWorld.m[13]=2;nativeWorld.m[14]=50;setCamera(nativeWorld);for(unsigned k=0;k<3;++k)put(transform,0x30+k*4,nativeWorld.m[12+k]);put(camera,0xa0,nativeWorld);const float nativeFov=1.047199f;put(camera,0x330,nativeFov);
 // Requiem-specific generation handles and camera/player association; index1 is Amicia.
 std::array<unsigned char,0x2000> gui{};std::array<unsigned char,0x600> dialog{};
 std::array<unsigned char,0x80> context{};std::array<unsigned char,0x180> agent{};
 std::array<unsigned char,0x340> scene{};std::array<unsigned char,0x3500> actor{};std::array<unsigned char,0x180> playerNode{};
 std::array<unsigned char,0x80> playerTransform{};std::array<unsigned char,0x20> players{},gameCameras{};
 std::array<std::array<unsigned char,0x20>,12> refs{};
 std::array<unsigned char,0x600> move{};std::array<unsigned char,0x200> skel{};std::array<unsigned char,0x50> lodData{};std::array<unsigned char,0x10> skelList{};
 auto link=[&](void* owner,size_t offset,void* target,unsigned i){auto ref=refs[i].data();put(owner,offset,ref);put(owner,offset+8,90u+i);put(ref,0,target);put(ref,0x18,90u+i);};
 auto vp=[&](void* object,uintptr_t vt){put(object,0,game+vt);};
 auto guiPtr=gui.data();put(base,0x279c6b0,guiPtr);vp(gui.data(),0x195f410);
 auto dlg=dialog.data();put(gui.data(),0x1e58,dlg);vp(dlg,0x19cf888);
 auto ctx=context.data();put(dlg,0x1a8,ctx);vp(ctx,0x1bd79a0);link(ctx,0x60,agent.data(),0);vp(agent.data(),0x18ef900);
 link(agent.data(),0x160,scene.data(),1);vp(scene.data(),0x1aa2ea0);put(scene.data(),0x2d0,2u);
 auto pl=players.data(),ca=gameCameras.data();put(scene.data(),0x300,pl);put(scene.data(),0x310,ca);
 link(pl,16,actor.data(),2);link(ca,16,entity,3);vp(entity,0x1a3b348);vp(actor.data(),0x1878d38);
 link(actor.data(),0x160,scene.data(),4);link(actor.data(),0x188,playerNode.data(),5);vp(playerNode.data(),0x1a3b348);
 link(playerNode.data(),0x20,actor.data(),6);auto pt=playerTransform.data();put(playerNode.data(),0x168,pt);
 auto playerWorld=identity();playerWorld.m[12]=105;playerWorld.m[14]=49;put(pt,0,playerWorld);
 vp(move.data(),0x18ed3c8);vp(skel.data(),0x1a4ad08);
 link(actor.data(),0x1e0,move.data(),7);link(move.data(),0xf0,actor.data(),8);link(move.data(),0xe0,playerNode.data(),9);link(move.data(),0x2e8,skel.data(),10);
 auto actorPtr=actor.data(),ld=lodData.data(),sl=skelList.data();put(move.data(),0x520,actorPtr);put(playerNode.data(),0x118,ld);put(ld,0x30,sl);link(sl,0,skel.data(),11);
 // The expected native bytes are checked by Initialize, including exact GUI getter.
 const unsigned char signature[]={0x48,0x89,0x5c,0x24,0x08,0x48,0x89,0x74,0x24,0x10};
 const unsigned char getter[]={0x48,0x8b,0x05,0xc9,0xf8,0x3f,0x01,0xc3};
 const unsigned char crouchGetter[]={0x0f,0xb6,0x81,0x20,0x34,0,0,0xc3};memcpy(base+0x102b40,crouchGetter,sizeof(crouchGetter));
 memcpy(base+0xcf9ea0,signature,sizeof(signature));memcpy(base+0x139cde0,getter,sizeof(getter));
 expect(FirstPerson195::Initialize(game,L".",nullptr),"first-person layout guards");FirstPerson195::TestSettings(false,true);FirstPerson195::TestClock(1000);
 latest.valid=true;latest.id=1;latest.tick=GetTickCount64();for(auto& e:latest.eyes)e.fov={-.8f,.8f,.8f,-.8f};TrackedCamera::Initialize(game,nullptr);TrackedCamera::Prepare(root,true,false,prepare);same(get<Matrix>(camera,0x350),nativeWorld,"reference");
 latest.id=2;latest.head.position={.25f,.1f,-.3f};for(unsigned i=0;i<2;++i){latest.eyes[i].pose=latest.head;latest.eyes[i].pose.position.x+=i?.032f:-.032f;}auto expected=mul(relative({},latest.head),nativeWorld);TrackedCamera::Prepare(root,true,false,prepare);same(get<Matrix>(camera,0x350),expected,"camera restored too early");TrackedCamera::Audit(static_cast<unsigned char*>(root)+0x39e0);expect(std::abs(get<float>(camera,0x3d0)-expected.m[12])<.0001f,"late consumer lost tracked origin");
 latest.id=3;TrackedCamera::Prepare(root,true,false,prepare);same(get<Matrix>(camera,0x350),expected,"head movement accumulated on repeated preparation");
 put(transform,0x30,101.f);TrackedCamera::Update(camera,entity,update);expect(sawNativeUpdate,"updater");expected=mul(relative({},latest.head),nativeWorld);same(get<Matrix>(camera,0x350),expected,"update lost tracking");TrackedCamera::Prepare(root,true,false,prepare);same(get<Matrix>(camera,0x350),expected,"post-update feedback");
 std::array<unsigned char,0x1f0> view{};std::array<unsigned char,0x480> proj{};std::array<unsigned char,0xa00> packet{};put(view.data(),0,game+0x1aaff58);for(unsigned i=0;i<3;++i){put(view.data(),0x10+i*4,expected.m[12+i]);for(unsigned j=0;j<3;++j)put(view.data(),0x30+i*16+j*4,expected.m[i*4+j]);}auto pr=proj.data();put(pr,0,game+0x1a54718);put(packet.data(),0x978,pr);put(packet.data(),0x980,pr);Matrix depth;depth.m[0]=depth.m[5]=1;depth.m[10]=-.00001475f;depth.m[11]=.059000876f;depth.m[14]=1;for(auto off:{0x10,0x50,0x110,0x150,0x210,0x250,0x310,0x350})put(pr,off,depth);TrackedCamera::BeginPair();expect(TrackedCamera::ApplyEye(view.data(),packet.data(),0),"left pose/projection");expect(TrackedCamera::ApplyEye(view.data(),packet.data(),1),"right pose/projection");expect(TrackedCamera::Metadata().projection,"projection layer");auto md=TrackedCamera::Metadata();expect(std::abs(md.rendered[0].fov.left+std::atan(1/depth.m[0]))<.00001f,"rendered horizontal FOV");expect(std::abs(md.rendered[1].fov.up-std::atan(1/depth.m[5]))<.00001f,"rendered vertical FOV");expect(std::abs(md.sample.eyes[1].pose.position.x-md.sample.eyes[0].pose.position.x-.064f)<.00001f,"rendered64mm IPD");same(get<Matrix>(pr,0x10),depth,"native projection changed during pose-only test");expect(std::abs(md.sample.eyes[0].fov.left+.8f)<.00001f,"runtime FOV overwritten");auto eyeOffset=TrackedCamera::EyeOffset(0);expect(std::abs(eyeOffset.x+.032f)<.00001f,"runtime IPD offset");
 FirstPerson195::TestSettings(true,true);Matrix anchored{};
 expect(FirstPersonMath187::Anchor(nativeWorld,playerWorld,1.5f,.18f,0,anchored),"player anchor");
 expected=mul(relative({},latest.head),anchored);
 for(unsigned i=0;i<24;++i){TrackedCamera::Prepare(root,true,false,prepare);same(get<Matrix>(camera,0x350),expected,"first-person camera feedback");}
 auto inv=get<Matrix>(camera,0x390);same(mul(expected,inv),identity(),"first-person inverse view");
 auto info=static_cast<unsigned char*>(root)+0x39e0;
 expect(std::abs(get<float>(info,0x410)-expected.m[12])<.0001f,"first-person origin not visible to culling");
 // A head turn rotates around the player-anchored view, not the old third-person camera.
 latest.head.orientation={0,std::sin(.25f),0,std::cos(.25f)};
 for(auto& eye:latest.eyes)eye.pose.orientation=latest.head.orientation;
 expected=mul(relative({},latest.head),anchored);TrackedCamera::Prepare(root,true,false,prepare);
 same(get<Matrix>(camera,0x350),expected,"head rotation used wrong pivot");
 // The character-only heading copy must never remove tracking from visibility.
 Matrix heading;auto canonical=get<Matrix>(camera,0x350),canonicalView=get<Matrix>(camera,0x390),cullBefore=get<Matrix>(camera,0xe0),infoBefore=get<Matrix>(static_cast<unsigned char*>(root)+0x39e0,0x80);
 expect(TrackedCamera::CharacterHeading(root,reinterpret_cast<const Matrix*>(static_cast<unsigned char*>(camera)+0x350),heading),"character heading copy unavailable");
 for(unsigned row=0;row<3;++row)for(unsigned col=0;col<3;++col)expect(std::abs(heading.m[row*4+col]-nativeWorld.m[row*4+col])<.0001f,"character inherited HMD rotation");
 for(unsigned k=12;k<15;++k)expect(heading.m[k]==canonical.m[k],"heading copy changed tracked camera origin");
 same(get<Matrix>(camera,0x350),canonical,"character read changed shared world");same(get<Matrix>(camera,0x390),canonicalView,"character read changed shared inverse");same(get<Matrix>(camera,0xe0),cullBefore,"character read changed culling");same(get<Matrix>(static_cast<unsigned char*>(root)+0x39e0,0x80),infoBefore,"character read changed render visibility record");
 expect(!TrackedCamera::CharacterHeading(nullptr,reinterpret_cast<const Matrix*>(static_cast<unsigned char*>(camera)+0x350),heading),"foreign viewport redirected");
 expect(!TrackedCamera::CharacterHeading(root,&canonical,heading),"foreign camera pointer redirected");
 auto newer=canonical;newer.m[12]+=1;put(camera,0x350,newer);expect(!TrackedCamera::CharacterHeading(root,reinterpret_cast<const Matrix*>(static_cast<unsigned char*>(camera)+0x350),heading),"new native camera write ignored");put(camera,0x350,canonical);
 // Native crouch controls camera height without shifting aim or feeding HMD pose back.
 put(actor.data(),0x3420,static_cast<unsigned char>(1));FirstPerson195::TestClock(1090);TrackedCamera::Prepare(root,true,false,prepare);
 auto crouch=anchored;crouch.m[13]=playerWorld.m[13]+1.225f;auto half=mul(relative({},latest.head),crouch);
 same(get<Matrix>(camera,0x350),half,"crouch transition midpoint");
 FirstPerson195::TestClock(1180);TrackedCamera::Prepare(root,true,false,prepare);crouch.m[13]=playerWorld.m[13]+.95f;
 same(get<Matrix>(camera,0x350),mul(relative({},latest.head),crouch),"native crouch height");
 put(actor.data(),0x3420,static_cast<unsigned char>(0));FirstPerson195::TestClock(1270);TrackedCamera::Prepare(root,true,false,prepare);
 FirstPerson195::TestClock(1360);TrackedCamera::Prepare(root,true,false,prepare);same(get<Matrix>(camera,0x350),expected,"standing height restored");
 // A stale association many kilometres away must never teleport the camera.
 auto farWorld=playerWorld;farWorld.m[12]+=3000;put(pt,0,farWorld);TrackedCamera::Prepare(root,true,false,prepare);
 same(get<Matrix>(camera,0x350),mul(relative({},latest.head),nativeWorld),"dormant distant Amicia accepted");put(pt,0,playerWorld);
 // The same mapped generic type is accepted only with the captured Hugo signature.
 std::array<unsigned char,0x110> lod{};std::array<unsigned char,0xd0> skin{};std::array<unsigned char,0x20> skins{},meshes{};std::array<unsigned char,0x40> hugoHead{};std::array<std::array<unsigned char,0x20>,2> hugoRefs{};
 auto hlink=[&](void* at,size_t off,void* target,unsigned i){auto ref=hugoRefs[i].data();put(at,off,ref);put(at,off+8,110u+i);put(ref,0,target);put(ref,0x18,110u+i);};
 auto lp=lod.data(),sp=skins.data(),mp=meshes.data();put(playerNode.data(),0x110,lp);vp(lp,0x1b66580);put(lp,0xf4,1u);put(lp,0xf8,sp);hlink(sp,0,skin.data(),0);vp(skin.data(),0x1a169c0);put(skin.data(),0xb4,2u);put(skin.data(),0xb8,mp);hlink(mp,16,hugoHead.data(),1);vp(hugoHead.data(),0x1b67108);put(hugoHead.data(),8,uint64_t(0x67cec77054fd5163ull));put(hugoHead.data(),0x24,.885f);put(hugoHead.data(),0x2c,.179f);put(skel.data(),0x54,408u);vp(actor.data(),0x18eb430);
 TrackedCamera::Prepare(root,true,false,prepare);auto boy=anchored;boy.m[13]=playerWorld.m[13]+1.03f;
 same(get<Matrix>(camera,0x350),mul(relative({},latest.head),boy),"Hugo eye height/identity");
 // Reproduce camera[1] still naming dormant Amicia while the valid boy is player[0].
 // Move the existing valid Hugo handle to player0; expire only camera1's player.
 auto ph=get<void*>(pl,16);auto pg=get<unsigned>(pl,24);put(pl,0,ph);put(pl,8,pg);put(pl,16,nullptr);
 TrackedCamera::Prepare(root,true,false,prepare);same(get<Matrix>(camera,0x350),mul(relative({},latest.head),boy),"unmapped active Hugo not selected");
 put(pl,0,nullptr);put(pl,16,ph);put(pl,24,pg);
 vp(actor.data(),0x1878d38);TrackedCamera::Prepare(root,true,false,prepare);same(get<Matrix>(camera,0x350),expected,"Amicia role return inherited Hugo height");
 // Stale generations, wrong local player, missing dialogs and menus must restore native origin.
 put(refs[5].data(),0x18,0u);TrackedCamera::Prepare(root,true,false,prepare);
 auto fallback=mul(relative({},latest.head),nativeWorld);same(get<Matrix>(camera,0x350),fallback,"expired player handle accepted");put(refs[5].data(),0x18,95u);
 put(skel.data(),0x54,435u);vp(actor.data(),0x18eb430);TrackedCamera::Prepare(root,true,false,prepare);same(get<Matrix>(camera,0x350),fallback,"other actor accepted");vp(actor.data(),0x1878d38);
 auto originalCam=get<void*>(refs[3].data(),0);put(refs[3].data(),0,nullptr);TrackedCamera::Prepare(root,true,false,prepare);same(get<Matrix>(camera,0x350),fallback,"unmatched camera accepted");put(refs[3].data(),0,originalCam);
 put(scene.data(),0x2d0,9u);TrackedCamera::Prepare(root,true,false,prepare);same(get<Matrix>(camera,0x350),fallback,"unbounded player array accepted");put(scene.data(),0x2d0,2u);
 auto bad=playerWorld;bad.m[12]=NAN;put(pt,0,bad);TrackedCamera::Prepare(root,true,false,prepare);same(get<Matrix>(camera,0x350),fallback,"non-finite player matrix accepted");put(pt,0,playerWorld);
 FirstPerson195::TestSettings(true,false);TrackedCamera::Prepare(root,true,false,prepare);same(get<Matrix>(camera,0x350),fallback,"menu did not release first person");
 FirstPerson195::TestSettings(false,true);TrackedCamera::Prepare(root,true,false,prepare);same(get<Matrix>(camera,0x350),fallback,"third-person toggle restoration");
 FirstPerson195::TestSettings(true,true);TrackedCamera::Prepare(root,true,false,prepare);same(get<Matrix>(camera,0x350),expected,"first-person toggle resume");
 Matrix steep=identity();steep.m[5]=0;steep.m[6]=1;steep.m[9]=-1;steep.m[10]=0;
 expect(FirstPersonMath187::Anchor(steep,playerWorld,1.5f,.18f,0,anchored),"vertical aim fallback");
 expect(std::abs(anchored.m[14]-(playerWorld.m[14]+.18f))<.0001f,"vertical aim must use player heading");
 expect(!FirstPersonMath187::Anchor(nativeWorld,playerWorld,INFINITY,0,0,anchored),"invalid settings accepted");
 projectionMode=false;TrackedCamera::Prepare(root,true,false,prepare);expect(get<float>(camera,0x330)==nativeFov,"screen FOV restoration");TrackedCamera::BeginPair();expect(TrackedCamera::ApplyEye(view.data(),packet.data(),0),"screen pair");expect(!TrackedCamera::Metadata().projection,"screen layer metadata");projectionMode=true;TrackedCamera::Prepare(root,true,false,prepare);expect(get<float>(camera,0x330)>nativeFov,"VR FOV restored after menu");running=false;FirstPerson195::Stop();TrackedCamera::Stop();TrackedCamera::Prepare(root,true,false,prepare);same(get<Matrix>(camera,0x350),nativeWorld,"stop restoration");expect(get<float>(camera,0x330)==nativeFov,"stop FOV restoration");expect(get<float>(transform,0x30)==101,"stop position restoration");
 std::puts("FP195 CAMERA PASS exact Requiem handles/player ownership, early anchored origin, head rotation pivot, repeated updates, invalid/loading/menu fallback, mode toggle, both eye projections and stop restoration");return 0;
 }catch(const std::exception& e){std::printf("CAM78 FAIL %s\n",e.what());return 1;}}
