#pragma once
#include "FirstPersonGraph187.h"
namespace FirstPersonGraph195 {
using FirstPersonGraph187::Object;
using FirstPersonGraph187::Type;
enum class Character {Amicia,Hugo};
struct Player {uintptr_t actor{},node{};Tracking65::Matrix world;Character character{};bool crouched{};};
// Exact GOG 1.6 layouts. Resolve handles each time; never carry heap pointers
// through loading. Generic Player_G alone does not identify playable Hugo.
template<class R> uintptr_t Skeleton(R& r,uintptr_t base,uintptr_t node){
 auto lodData=r.template Read<uintptr_t>(node+0x118);if(!lodData)return 0;
 auto list=r.template Read<uintptr_t>(lodData+0x30);auto skel=Object(r,list,0);
 return Type(r,skel,base,0x1a4ad08)?skel:0;
}
template<class R> bool Hugo(R& r,uintptr_t base,uintptr_t node,uintptr_t skel){
 if(r.template Read<unsigned>(skel+0x54)!=408)return false;
 auto lod=r.template Read<uintptr_t>(node+0x110);
 if(!Type(r,lod,base,0x1b66580)||r.template Read<unsigned>(lod+0xf4)!=1)return false;
 auto skins=r.template Read<uintptr_t>(lod+0xf8),skin=Object(r,skins,0);
 if(!Type(r,skin,base,0x1a169c0))return false;
 auto count=r.template Read<unsigned>(skin+0xb4);auto meshes=r.template Read<uintptr_t>(skin+0xb8);
 if(count<2||count>256)return false;
 auto mesh=Object(r,meshes,16);
 // Captured Hugo head, bounded independently of a reused generic player class.
 return Type(r,mesh,base,0x1b67108)&&r.template Read<uint64_t>(mesh+8)==0x67cec77054fd5163ull&&
  std::abs(r.template Read<float>(mesh+0x24)-.8846f)<.02f&&
  std::abs(r.template Read<float>(mesh+0x2c)-.179f)<.02f;
}
template<class R> bool Resolve(R& r,uintptr_t base,uintptr_t scene,uintptr_t actor,Player& out){
 bool amicia=Type(r,actor,base,0x1878d38);
 if((!amicia&&!Type(r,actor,base,0x18eb430))||Object(r,actor,0x160)!=scene)return false;
 auto node=Object(r,actor,0x188),move=Object(r,actor,0x1e0);
 if(!Type(r,node,base,0x1a3b348)||Object(r,node,0x20)!=actor||
    !Type(r,move,base,0x18ed3c8)||Object(r,move,0xf0)!=actor||
    Object(r,move,0xe0)!=node||r.template Read<uintptr_t>(move+0x520)!=actor)return false;
 auto skel=Skeleton(r,base,node);
 if(!skel||Object(r,move,0x2e8)!=skel||(!amicia&&!Hugo(r,base,node,skel)))return false;
 auto transform=r.template Read<uintptr_t>(node+0x168);if(!transform)return false;
 auto world=r.template Read<Tracking65::Matrix>(transform);if(!Tracking65::rigid(world))return false;
 auto crouch=r.template Read<unsigned char>(actor+0x3420);if(crouch>1)return false;
 out={actor,node,world,amicia?Character::Amicia:Character::Hugo,crouch!=0};return true;
}
inline float DistanceSquared(const Player& p,const Tracking65::Matrix& native){
 float sum=0;for(unsigned i=12;i<15;++i){auto d=p.world.m[i]-native.m[i];sum+=d*d;}return sum;
}
template<class R> bool PlayerFor(R& r,uintptr_t base,uintptr_t cameraNode,const Tracking65::Matrix& native,Player& out){
 out={};if(!Tracking65::rigid(native)||!Type(r,cameraNode,base,0x1a3b348))return false;
 auto gui=r.template Read<uintptr_t>(base+0x279c6b0);
 if(!Type(r,gui,base,0x195f410)&&!Type(r,gui,base,0x1b98e98))return false;
 auto dialog=r.template Read<uintptr_t>(gui+0x1e58);if(!Type(r,dialog,base,0x19cf888))return false;
 auto context=r.template Read<uintptr_t>(dialog+0x1a8);if(!Type(r,context,base,0x1bd79a0))return false;
 auto agent=Object(r,context,0x60);if(!Type(r,agent,base,0x18ef900))return false;
 auto scene=Object(r,agent,0x160);if(!Type(r,scene,base,0x1aa2ea0))return false;
 auto count=r.template Read<unsigned>(scene+0x2d0);
 auto players=r.template Read<uintptr_t>(scene+0x300),cameras=r.template Read<uintptr_t>(scene+0x310);
 if(!count||count>8||!players||!cameras)return false;
 bool associated=false;Player candidates[8]{};unsigned valid=0;
 for(unsigned i=0;i<count;++i){
  auto mapped=Object(r,cameras,16*i)==cameraNode;associated|=mapped;
  Player player{};if(!Resolve(r,base,scene,Object(r,players,16*i),player))continue;
  float distance=DistanceSquared(player,native);
  // The mapped Amicia can remain in another region when control moves to Hugo.
  // Only original native camera coordinates are allowed for this guard.
  if(mapped&&distance<=64.f){out=player;return true;}
  if(distance<=36.f)candidates[valid++]=player;
 }
 if(!associated||valid!=1)return false;
 out=candidates[0];return true;
}
}
