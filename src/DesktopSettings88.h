#pragma once
#include <string>
#include <regex>
namespace DesktopSettings88 {
inline bool Restore(std::string& text,unsigned eyeWidth,unsigned eyeHeight){
 const std::regex resolution(R"((^|\n)[ \t]*Resolution[ \t]+([0-9]+)[ \t]+([0-9]+)[ \t]*\r?(?=\n|$))"),full(R"((^|\n)[ \t]*FullScreenResolution[ \t]+([0-9]+)[ \t]+([0-9]+)[ \t]*\r?(?=\n|$))");
 std::smatch r,f;if(!std::regex_search(text,r,resolution)||!std::regex_search(text,f,full))return false;
 try {const auto rw=std::stoul(r[2].str()),rh=std::stoul(r[3].str()),fw=std::stoul(f[2].str()),fh=std::stoul(f[3].str());
  if(rw!=eyeWidth||rh!=eyeHeight||(rw==fw&&rh==fh)||fw<16||fh<16||fw>8192||fh>8192)return false;
  const auto first=r.position(2),last=r.position(3)+r.length(3);text.replace(first,last-first,std::to_string(fw)+" "+std::to_string(fh));return true;
 }catch(...){return false;}
}
}
