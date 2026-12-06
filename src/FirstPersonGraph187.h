#pragma once
#include "TrackingMath65.h"
#include <cstdint>
#include <cstddef>
namespace FirstPersonGraph187 {
struct Player {uintptr_t actor{},node{};Tracking65::Matrix world;};
// Exact GOG 1.6.0.0 layout, verified against Requiem's live Game_Z arrays.
// No heap addresses are cached across frames or loading transitions.
template<class Reader> uintptr_t Object(Reader& r,uintptr_t owner,size_t offset){
 if(!owner)return 0;
 auto ref=r.template Read<uintptr_t>(owner+offset);
 return ref&&r.template Read<unsigned>(ref+0x18)==r.template Read<unsigned>(owner+offset+8)
   ?r.template Read<uintptr_t>(ref):0;
}
template<class Reader> bool Type(Reader& r,uintptr_t p,uintptr_t base,uintptr_t vt){
 return p&&r.template Read<uintptr_t>(p)==base+vt;
}
template<class Reader> bool PlayerFor(Reader& r,uintptr_t base,uintptr_t cameraNode,Player& out){
 out={};if(!Type(r,cameraNode,base,0x1a3b348))return false;
 auto gui=r.template Read<uintptr_t>(base+0x279c6b0);
 if(!Type(r,gui,base,0x195f410)&&!Type(r,gui,base,0x1b98e98))return false;
 auto dialog=r.template Read<uintptr_t>(gui+0x1e58);
 if(!Type(r,dialog,base,0x19cf888))return false;
 auto context=r.template Read<uintptr_t>(dialog+0x1a8);
 if(!Type(r,context,base,0x1bd79a0))return false;
 auto agent=Object(r,context,0x60);
 if(!Type(r,agent,base,0x18ef900))return false;
 auto scene=Object(r,agent,0x160);
 if(!Type(r,scene,base,0x1aa2ea0))return false;
 auto count=r.template Read<unsigned>(scene+0x2d0);
 auto players=r.template Read<uintptr_t>(scene+0x300),cameras=r.template Read<uintptr_t>(scene+0x310);
 if(!count||count>8||!players||!cameras)return false;
 for(unsigned i=0;i<count;++i){
  if(Object(r,cameras,16*i)!=cameraNode)continue;
  auto actor=Object(r,players,16*i);
  if(!Type(r,actor,base,0x1878d38)||Object(r,actor,0x160)!=scene)return false;
  auto node=Object(r,actor,0x188);
  if(!Type(r,node,base,0x1a3b348)||Object(r,node,0x20)!=actor)return false;
  auto transform=r.template Read<uintptr_t>(node+0x168);if(!transform)return false;
  auto world=r.template Read<Tracking65::Matrix>(transform);
  if(!Tracking65::rigid(world))return false;
  out={actor,node,world};return true;
 }
 return false;
}
}
