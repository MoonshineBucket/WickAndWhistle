// Verified against corresponding transparent frames from the archived original endless source.
#pragma once
#include "scenery.hpp"
#include "verify.hpp"
#include <array>
#include <memory>
namespace wick::qa {
namespace {
enum class Art { Squirrel, Bell, Crystal };
struct Sample{Art art;int a,b,c;};
constexpr Sample samples[]={
 {Art::Squirrel,0,1,0},{Art::Squirrel,6,1,0},{Art::Squirrel,18,-1,0},
 {Art::Squirrel,17,1,1},{Art::Squirrel,7,1,2},{Art::Squirrel,19,-1,2},{Art::Squirrel,15,1,4},
 {Art::Bell,3,0,0},{Art::Bell,3,0,61},{Art::Bell,2,8,90},{Art::Bell,0,0,150},
 {Art::Crystal,0,0,0},{Art::Crystal,8,0,0},{Art::Crystal,26,0,0}
};
inline uint64_t captured(wick::Ink&d,Sample s) {
 d.px.fill(0);constexpr int x=64,y=80;
 if(s.art==Art::Squirrel)wick::wickSprite(d,x,y,s.b,s.a,s.c&1,s.c&2,s.c&4);
 if(s.art==Art::Bell)wick::bellInk(d,x,y,s.a,s.b,s.c);
 if(s.art==Art::Crystal)wick::sparkInk(d,x,y,s.a);
 uint64_t n=14695981039346656037ULL;
 for(int v=24;v<90;v++)for(int u=24;u<104;u++){n^=d.px[v*wick::W+u];n*=1099511628211ULL;}return n;
}
}

template<class Check> void classicArtChecks(Check check){
 // Each number is the indexed positions AND colors from an actual archived renderer, not from this re-build.
 constexpr std::array<uint64_t,14> reference={0xf2cd8a31d878db28ULL,0xd2b3ecd78d053c2aULL,0x39754ea05ff6c72eULL,0x69de94ff858794a9ULL,0xe0f44947133d2437ULL,0x0afea260792bb385ULL,0x85b865c3e8efc9cdULL,0x1df1a1f5982a733dULL,0xc858bab018c4ac31ULL,0xc109f7d06c5355cfULL,0xde6f1af352061930ULL,0x81ebc8773f21936fULL,0xd2329b9d5a8ee0ceULL,0xb900970895ee4897ULL};
 auto d=std::make_unique<Ink>();bool squirrel=true,bell=true,spark=true;
 for(size_t n=0;n<reference.size();n++){const bool same=captured(*d,samples[n])==reference[n];
  if(n<7)squirrel&=same;else if(n<11)bell&=same;else spark&=same;}
 check(squirrel,"archived squirrel pixels match for idle, both directions, stride, airborne, climb and carry");
 check(bell,"archived bronze tower bell pixels match in idle, ring warning, hit and defeated states");
 check(spark,"archived cyan crystal pixels and glint match at all sampled phases");
}
}
