// Render the classic actors from the exact game code, never from an illustration.
#include "scenery.hpp"
#include <iostream>
#include <memory>
using namespace wick;
namespace {
void zoom(Ink&d,const Ink&src,int x,int y,int sx,int sy,int w,int h,int z){for(int j=0;j<h;j++)for(int i=0;i<w;i++){auto c=src.px[(sy+j)*W+sx+i];if(c>>24)d.rect(x+i*z,y+j*z,z,z,((c&255)<<16)|(c&0xff00)|((c>>16)&255));}}
}
int main(int argc,char**argv){if(argc!=2){std::cerr<<"wick-cast output.ppm\\n";return 1;}auto d=std::make_unique<Ink>(),s=std::make_unique<Ink>();d->px.fill(pack(0x1d2b37));for(int y=0;y<H;y+=4)d->rect(0,y,W,1,0x20313a);
 d->rect(0,0,W,3,0xe6b37c);d->rect(0,H-3,W,3,0xe6b37c);text(*d,13,9,"WICK & WHISTLE",0xffdfa8,2,true);text(*d,247,15,"ПОСЛЕДНИЙ ФОНАРЬ",0xa0c7bf);
 auto panel=[&](int x,int w,Color fill){d->rect(x,39,w,138,0xa48b65);d->rect(x+1,40,w-2,136,fill);d->rect(x+6,63,w-12,1,0x667872);};panel(10,125,0x2d464b);panel(139,122,0x433f4e);panel(265,125,0x30474d);
 center(*d,72,48,"ПОЧТАЛЬОН ФИТИЛЬ",0xffdd9d);center(*d,200,48,"ГУЛКИЙ КОЛОКОЛ",0xffdd9d);center(*d,327,48,"ИСКРА",0xffdd9d);
 wickSprite(*d,74,144,1,6,false,false,false,2);s->px.fill(0);bellInk(*s,64,80,3,0,61);zoom(*d,*s,145,67,37,35,55,47,2);
 s->px.fill(0);sparkInk(*s,64,80,8);zoom(*d,*s,284,72,56,71,17,17,5);
 center(*d,72,161,"ЛЕСНАЯ ПОЧТА",0xa7cbbb);center(*d,200,161,"СТРАЖ БАШНИ",0xdac6a0);center(*d,327,161,"ДЛЯ ФОНАРЯ",0xb4e4cc);
 d->rect(12,188,376,20,0x375355);center(*d,200,195,"СОБИРАЙ ИСКРЫ   /   БУДИ КОЛОКОЛ   /   ЗАЖИГАЙ ФОНАРИ",0xf5ddb0);
 return d->ppm(argv[1])?0:2;
}
