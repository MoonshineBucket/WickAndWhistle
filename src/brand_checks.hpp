#pragma once
#include "ink.hpp"
#include <memory>
namespace wick::qa {
// The exact legacy record below was emitted by 2.1.1 along an input-only run on the sample seed.
// No personal save or photograph is used in this fixture.
inline constexpr char prior211[]="WICK-ENDLESS-1 118258193 3 4 2 161 1 16801 0 0 1100010100101010101110011000010101110101111110110001110001110101010101010101001010011011010110101001101001110100101101100100110011001010101 11111111101111";
inline std::string editionRecord(const char* signature){
 return std::string(signature)+std::string(prior211).substr(sizeof("WICK-ENDLESS-1")-1);
}
inline bool classicSlotCompatible(){
 Game g(1);const std::string classic=editionRecord("WICK-CLASSIC-1");
 if(g.restoreRecord(prior211)||g.restoreRecord(editionRecord("MEDKIT-RUN-1"))||g.hasSave
   ||!g.restoreRecord(classic)||g.saveRecord()!=classic)return false;
 Input start;start.start=true;g.step(start);
 const int count=g.gemsTaken();return g.screen==Screen::Play&&g.seed==118258193&&g.ordinal=="3"&&g.checkpoint==4
   &&g.p.x==g.s.checks[4]+3.f&&g.bossHP==2&&count==73&&g.total==161&&g.runFrames==16801;
}
// Verify the actual rendered word masks at their intended scales without depending on the background art.
inline bool titleReadsClassic(const Ink& image){
 auto layer=std::make_unique<Ink>();bool okay=true;
 auto word=[&](int x,int y,const char* s,Color c,int z){
  layer->px.fill(0);text(*layer,x,y,s,c,z);auto p=pack(c);int hits=0;
  for(int j=y;j<y+7*z;j++)for(int i=x;i<x+textW(s,z);i++){
   const auto at=j*W+i;bool want=layer->px[at]==p;hits+=want;okay&=(image.px[at]==p)==want;}
  okay&=hits>12;
 };
 word(28,54,"WICK",0xffe6ac,5);word(164,62,"&",0xf5b95e,3);word(30,100,"WHISTLE",0xf5b95e,4);word(32,140,"ПОСЛЕДНИЙ ФОНАРЬ",0xffe6ac,1);
 return okay;
}
}
