#pragma once
#include "game.hpp"
#include <cstddef>
namespace wick {
constexpr int SR=22050;
struct Voice{Sfx fx=Sfx::Click;int age=0,dur=0;double phase=0;};
struct Music{
 std::array<double,128> notes{};std::array<Voice,12> v{};uint64_t clock=0;uint32_t noise=1;int stage=-1,slot=0;double lowL=0,lowR=0,volume=1,kickphase=0;
 Music();void cue(Sfx);void fill(int16_t*,int,int stage,Screen,bool mute);
};
#ifdef _WIN32
struct Speaker{struct Impl;Impl* p=nullptr;Speaker();~Speaker();void pump(Music&,int,Screen,bool);bool ok()const;int submitted()const;};
#endif
}

