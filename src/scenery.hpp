#pragma once
#include "ink.hpp"
namespace wick {
void scenery(Ink&,int stage,float scroll,int t);
void platformInk(Ink&,const Platform&,int cam,int stage,int t);
void ladderInk(Ink&,const Ladder&,int cam);
void wickSprite(Ink&,int x,int feet,int facing,int anim,bool air,bool climbing,bool held,int scale=1);
void beetle(Ink&,int x,int feet,int dir,int type,int t);
void boxInk(Ink&,int,int,bool=false);
void sparkInk(Ink&,int,int,int);
void lampInk(Ink&,int,int,bool,bool,int);
void bellInk(Ink&,int,int,int,int,int);
}

