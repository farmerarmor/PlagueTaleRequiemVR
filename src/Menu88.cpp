#include "Menu88.h"
#include "Config88.h"
#include <windows.h>
#include <cstring>
namespace Menu88 {namespace {
uintptr_t base{},imageSize{};LogFn print{};bool active{},validBefore=true;uint64_t releaseAfter{};unsigned focusCount{};
template<class T>T at(uintptr_t p,size_t n=0){return *reinterpret_cast<T*>(p+n);}
bool inside(uintptr_t p,size_t n){return p>=base&&p-base<imageSize&&n<=imageSize-(p-base);}
bool named(uintptr_t td,const char* name){return inside(td,16+strlen(name)+1)&&!strcmp(reinterpret_cast<const char*>(td+16),name);}
bool menuType(uintptr_t td){
 if(named(td,".?AVCDialog_PLG_MenuBase_G@@")||named(td,".?AVCDialog_PLG_CraftUpgradeCodex_G@@")||
    named(td,".?AVCDialog_Loading_G@@")||named(td,".?AVCDialog_PLG_MainMenu_G@@")||
    named(td,".?AVCDialog_PLG_StartMenu_G@@"))return true;
 // Loading dialogs do not all share MenuBase. Names remain exact game RTTI.
 if(!inside(td,17))return false;const auto* name=reinterpret_cast<const char*>(td+16);
 return inside(td,80)&&(!strncmp(name,".?AVCDialog_PLG_Loading",sizeof(".?AVCDialog_PLG_Loading")-1)||!strncmp(name,".?AVCDialog_PLG_MessageBox",sizeof(".?AVCDialog_PLG_MessageBox")-1));
}
bool dialog(uintptr_t object){
 const auto vt=at<uintptr_t>(object);if(!inside(vt-8,8))return false;
 const auto col=at<uintptr_t>(vt-8);if(!inside(col,24)||at<uint32_t>(col)!=1||at<uint32_t>(col,20)!=col-base)return false;
 if(menuType(base+at<uint32_t>(col,12)))return true;
 const auto hierarchy=base+at<uint32_t>(col,16);if(!inside(hierarchy,16))return false;
 const auto n=at<uint32_t>(hierarchy,8);const auto array=base+at<uint32_t>(hierarchy,12);if(n>64||!inside(array,size_t(n)*4))return false;
 for(unsigned j=0;j<n;++j){const auto desc=base+at<uint32_t>(array,j*4);if(!inside(desc,4))return false;if(menuType(base+at<uint32_t>(desc)))return true;}
 return false;
}
bool query(bool& menu){__try{
 menu=false;focusCount=0;const auto gui=at<uintptr_t>(base+0x279c6b0);if(!gui)return true;
 if(at<uintptr_t>(gui)!=base+0x195f410&&at<uintptr_t>(gui)!=base+0x1b98e98)return false;
 const auto focus=at<uintptr_t>(gui,0xa40);if(!focus)return true;if(at<uintptr_t>(focus)!=base+0x1bb3960)return false;
 const int n=at<int>(focus,0x44);if(n<0||n>64)return false;focusCount=unsigned(n);const auto entries=at<uintptr_t>(focus,0x48);if(n&&!entries)return false;
 for(int j=0;j<n;++j){auto handle=at<uintptr_t>(entries,j*8);if(!handle)continue;auto object=at<uintptr_t>(handle,16);if(object&&dialog(object)){menu=true;break;}}
 return true;
 }__except(EXCEPTION_EXECUTE_HANDLER){return false;}}
}
bool Initialize(uintptr_t image,LogFn log){base=image;print=log;const auto* dos=reinterpret_cast<const IMAGE_DOS_HEADER*>(image);const auto* nt=reinterpret_cast<const IMAGE_NT_HEADERS64*>(image+dos->e_lfanew);imageSize=nt->OptionalHeader.SizeOfImage;
 const unsigned char getter[]={0x48,0x8b,0x05,0xc9,0xf8,0x3f,0x01,0xc3};
 const unsigned char focus[]={0x49,0x8b,0x47,0x48,0x48,0x8b,0x08};
 return !memcmp(reinterpret_cast<void*>(image+0x139cde0),getter,sizeof(getter))&&!memcmp(reinterpret_cast<void*>(image+0x1424526),focus,sizeof(focus));
}
#ifdef REQUIEM_MENU_TESTING
bool TestQuery(bool& menu){return query(menu);}
#endif
bool Refresh(){bool native=false;const auto now=GetTickCount64();bool valid=query(native);bool next=active;
 if(!Config88::Get().autoMenu)next=false;
 else if(valid&&native){next=true;releaseAfter=0;}
 else if(valid){if(active&&!releaseAfter)releaseAfter=now+180;if(!active||now>=releaseAfter)next=false;}
 // Hold the last mode across a transient invalid handle while a dialog is replaced.
 if((next!=active||valid!=validBefore)&&print)print("MENU native=%d valid=%d focusCount=%u screen=%d",native,valid,focusCount,next);
 active=next;validBefore=valid;return active;
}
}
