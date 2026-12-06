#pragma once
#include <cmath>
#include <cstdint>
namespace HeadMeshes195 {
// Captured Requiem Amicia and Hugo mesh identities. Bounds guard rejects a reused name
// on incompatible geometry. Hands, arms, torso and equipment are not selected.
// Classification is staged for headset confirmation, including hair variants.
struct Entry {uint64_t name;float centerY,radius;};
inline constexpr Entry entries[]={
 {0xb87297f9737a4c74ull,1.11489952f,0.15871374f}, // captured mesh0
 {0xcc66f92e4b85e2adull,1.34384048f,0.19767210f}, // captured mesh4
 {0x540c0dca4abce337ull,1.45549393f,0.10760538f}, // captured mesh9
 {0xc3b7654b363a09c2ull,1.45549393f,0.10760538f}, // captured mesh10
 {0xe75508a8a16583e9ull,1.45949054f,0.10925450f}, // captured mesh11
 {0xf8a47570fda283f4ull,1.45949054f,0.10925450f}, // captured mesh12
 {0xd913a4bc2b7e2889ull,1.27942550f,0.17428371f}, // captured mesh13
 {0x246cfe29823befa1ull,1.41254807f,0.12787953f}, // captured mesh15
 {0xc4261b7773299f31ull,1.41254807f,0.12805679f}, // captured mesh16
 {0x84c3a540e77c7accull,1.11498499f,0.14905819f}, // captured mesh17
 {0xaf6972cafba279c7ull,1.42142510f,0.13376923f}, // captured mesh18
 {0xb35d5aaf4a5d6efull,1.43347800f,0.14475508f}, // captured mesh21
 {0x2785acc466db8c4cull,1.45714045f,0.09798039f}, // captured mesh22
 {0xa0450e9d36180491ull,1.45745039f,0.09574210f}, // captured mesh23
 {0x72386d3ec77379c2ull,1.42436647f,0.04272710f}, // captured mesh32
 {0x27e9fa8bf1c99258ull,1.42682648f,0.04058002f}, // captured mesh37
 {0x623bc2e0d1abf2d4ull,1.36066604f,0.03949766f}, // captured mesh38
 {0x95c1c6832ee38772ull,1.42791343f,0.04231763f}, // captured mesh39
 {0x9fa5b74978bd1a2aull,1.44201100f,0.05615440f}, // captured mesh40
 {0x82e4d9d2766e635full,1.42162108f,0.04488391f}, // captured mesh41
 {0x2ec734a45f9ca8efull,1.42570305f,0.02142127f}, // captured mesh42
 {0x93f00031247965f8ull,1.43041897f,0.04614070f}, // captured mesh43
 {0x67cec77054fd5163ull,0.884652019f,0.178618610f}, // captured Hugo mesh1
 {0x5a3fdadda1699d43ull,0.960596502f,0.038937129f}, // captured Hugo mesh2
 {0x82e4d9d2766e635full,0.955308974f,0.040477607f}, // captured Hugo mesh3
 {0x93f00031247965f8ull,0.962978482f,0.042930551f}, // captured Hugo mesh4
 {0x9fa5b74978bd1a2aull,0.972692490f,0.051165003f}, // captured Hugo mesh5
 {0xa0755e6c09767e95ull,0.973139048f,0.128184482f}, // captured Hugo mesh6
 {0x2cebf75a88610738ull,0.968912005f,0.104650512f}, // captured Hugo mesh7
 {0x6fc88a7eff8faadbull,0.988850951f,0.098269731f}, // captured Hugo mesh8
 {0xebfad566725f5c8dull,0.980260968f,0.105655268f}, // captured Hugo mesh9
 {0x2db6d06e639277fbull,0.966645956f,0.105201989f}, // captured Hugo mesh10
 {0x7337f030b1bcf66dull,0.924310505f,0.062943988f}, // captured Hugo mesh11
 {0x31c711db1856c0feull,0.927726507f,0.062809005f}, // captured Hugo mesh12
 {0xa90a348ddbb56a1eull,0.992599010f,0.116090402f}, // captured Hugo mesh13
 {0x272870f42fc9dd74ull,1.016375065f,0.098286673f}, // captured Hugo mesh14
 {0x65d8911f8623ebe7ull,0.993877053f,0.078027934f}, // captured Hugo mesh15
 {0x64b90ed38bc70f5cull,1.016756058f,0.117375664f}, // captured Hugo mesh16
 {0xa3a82cef71f954e9ull,1.017099500f,0.095029011f}, // captured Hugo mesh17
 {0xab26f7730c48c5c9ull,0.957276464f,0.038145408f}, // captured Hugo mesh21
 {0xcb31fac32d7fad8dull,0.961274028f,0.037372246f}, // captured Hugo mesh22
 {0x96b1b02f5560995ull,0.961531997f,0.037505973f}, // captured Hugo mesh23
 {0x7e3445efa8182038ull,1.011728525f,0.117548279f}, // captured Hugo mesh29
 {0x6beda025754f8f91ull,0.904284000f,0.045179322f}, // captured Hugo mesh30
};
inline int Index(uint64_t name,float y,float radius){
 if(!std::isfinite(y)||!std::isfinite(radius))return -1;
 for(unsigned i=0;i<sizeof(entries)/sizeof(entries[0]);++i)
  if(name==entries[i].name&&std::abs(y-entries[i].centerY)<.02f&&std::abs(radius-entries[i].radius)<.02f)return int(i);
 return -1;
}
}
