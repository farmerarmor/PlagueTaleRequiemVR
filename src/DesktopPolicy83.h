#pragma once
namespace DesktopPolicy83 {
// The native stereo desktop expansion doubles both offscreen dimensions.
// Keep its previous physical dimensions; ordinary video changes pass through.
inline bool Keep(unsigned& w,unsigned& h,unsigned eyeW,unsigned eyeH,unsigned currentW,unsigned currentH,bool stereoCaller){
 if(!stereoCaller||!eyeW||!eyeH||w!=eyeW*2||h!=eyeH*2||currentW<16||currentH<16||currentW>16384||currentH>16384)return false;
 w=currentW;h=currentH;return true;
}
}
