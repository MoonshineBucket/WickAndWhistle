#pragma once
#include "pickup_hud.hpp"
#include <memory>
namespace wick::qa {
// An independent bitmap expectation for the actual status row, including its
// trailing gap. This fails on the previous min(collected, required) rendering.
inline bool readsLabel(const Ink& image,int x,int y,const std::string& value,Color fg,Color bg=0x252c43){
 const int w=textW(value)+2; if(x<0||y<0||x+w>W||y+7>H)return false;
 auto expected=std::make_unique<Ink>();expected->rect(x,y,w,7,bg);text(*expected,x,y,value,fg);
 for(int j=0;j<7;j++)for(int i=0;i<w;i++)if(expected->px[(y+j)*W+x+i]!=image.px[(y+j)*W+x+i])return false;
 return true;
}
inline bool readsCount(const Ink& image,uint64_t collected,int goal){
 return readsLabel(image,63,11,std::to_string(collected),collected>=static_cast<uint64_t>(goal)?0xffca8b:0xffe6ac);
}
}
