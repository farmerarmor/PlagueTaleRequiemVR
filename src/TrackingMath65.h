#pragma once
#include <cstdint>
#include <cmath>
#include <algorithm>
namespace Tracking65 {
struct Vec {float x{},y{},z{};};struct Quat {float x{},y{},z{},w{1};};struct Pose {Quat orientation;Vec position;};struct Fov {float left{},right{},up{},down{};};struct Eye {Pose pose;Fov fov;};
struct Sample {uint64_t id{},tick{};int64_t time{};Pose head;Eye eyes[2];bool valid{};};
struct Metadata {Sample sample;bool projection{};};
struct Matrix {float m[16]{};};
inline Matrix identity(){Matrix r;for(unsigned i=0;i<4;++i)r.m[i*5]=1;return r;}
inline Matrix mul(const Matrix& a,const Matrix& b){Matrix r;for(unsigned i=0;i<4;++i)for(unsigned j=0;j<4;++j){double v=0;for(unsigned k=0;k<4;++k)v+=double(a.m[i*4+k])*b.m[k*4+j];r.m[i*4+j]=float(v);}return r;}
inline Matrix transpose(const Matrix& a){Matrix r;for(unsigned i=0;i<4;++i)for(unsigned j=0;j<4;++j)r.m[i*4+j]=a.m[j*4+i];return r;}
inline bool inverse(const Matrix& m,Matrix& r){double a[4][8]{};for(unsigned i=0;i<4;++i)for(unsigned j=0;j<4;++j){a[i][j]=m.m[i*4+j];a[i][j+4]=i==j;}for(unsigned i=0;i<4;++i){unsigned p=i;for(unsigned j=i+1;j<4;++j)if(std::abs(a[j][i])>std::abs(a[p][i]))p=j;if(!std::isfinite(a[p][i])||std::abs(a[p][i])<1e-12)return false;for(unsigned j=0;j<8;++j)std::swap(a[i][j],a[p][j]);double d=a[i][i];for(unsigned j=0;j<8;++j)a[i][j]/=d;for(unsigned j=0;j<4;++j)if(j!=i){d=a[j][i];for(unsigned k=0;k<8;++k)a[j][k]-=d*a[i][k];}}for(unsigned i=0;i<4;++i)for(unsigned j=0;j<4;++j){r.m[i*4+j]=float(a[i][j+4]);if(!std::isfinite(r.m[i*4+j]))return false;}return true;}
inline Quat conj(Quat q){return {-q.x,-q.y,-q.z,q.w};}
inline Quat mul(Quat a,Quat b){return {a.w*b.x+a.x*b.w+a.y*b.z-a.z*b.y,a.w*b.y-a.x*b.z+a.y*b.w+a.z*b.x,a.w*b.z+a.x*b.y-a.y*b.x+a.z*b.w,a.w*b.w-a.x*b.x-a.y*b.y-a.z*b.z};}
inline Vec rotate(Quat q,Vec v){auto a=mul(mul(q,{v.x,v.y,v.z,0}),conj(q));return {a.x,a.y,a.z};}
inline Pose level(Pose p){auto f=rotate(p.orientation,{0,0,-1});float yaw=std::atan2(-f.x,-f.z);p.orientation={0,std::sin(yaw*.5f),0,std::cos(yaw*.5f)};return p;}
// Row-vector transform from a yaw-aligned OpenXR reference into the native right/up/forward camera space.
inline Matrix relative(Pose reference,Pose pose){auto q=mul(conj(reference.orientation),pose.orientation);auto p=rotate(conj(reference.orientation),{pose.position.x-reference.position.x,pose.position.y-reference.position.y,pose.position.z-reference.position.z});q={-q.x,-q.y,q.z,q.w};Matrix r=identity();Vec axes[]={{1,0,0},{0,1,0},{0,0,1}};for(unsigned i=0;i<3;++i){auto v=rotate(q,axes[i]);r.m[i*4]=v.x;r.m[i*4+1]=v.y;r.m[i*4+2]=v.z;}r.m[12]=p.x;r.m[13]=p.y;r.m[14]=-p.z;return r;}
inline bool rigid(const Matrix& a){for(float v:a.m)if(!std::isfinite(v))return false;if(std::abs(a.m[3])+std::abs(a.m[7])+std::abs(a.m[11])+std::abs(a.m[15]-1)>.01f)return false;for(unsigned i=0;i<3;++i)for(unsigned j=i;j<3;++j){float v=0;for(unsigned k=0;k<3;++k)v+=a.m[i*4+k]*a.m[j*4+k];if(std::abs(v-(i==j?1.f:0.f))>.01f)return false;}return true;}
inline bool projection(const Matrix& native,const Sample& s,unsigned eye,Matrix& p,Matrix& inv){if(eye>1||!s.valid)return false;auto f=s.eyes[eye].fov;float l=std::tan(f.left),r=std::tan(f.right),u=std::tan(f.up),d=std::tan(f.down);if(!(r-l>.1f&&u-d>.1f))return false;Matrix frustum;frustum.m[0]=2/(r-l);frustum.m[2]=-(r+l)/(r-l);frustum.m[5]=2/(u-d);frustum.m[6]=-(u+d)/(u-d);frustum.m[10]=native.m[10];frustum.m[11]=native.m[11];frustum.m[14]=1;
 Matrix eyeView;if(!inverse(transpose(relative(s.head,s.eyes[eye].pose)),eyeView))return false;p=mul(frustum,eyeView);return inverse(p,inv);
}
}
