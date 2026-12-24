#include "audio.hpp"
#include <limits>
#ifdef _WIN32
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#include <mmsystem.h>
#endif
namespace wick {namespace {
double frac(double x){return x-std::floor(x);}double tri(double x){return 1.-4.*std::abs(frac(x)-.5);}double env(double t,double dur,double fall){return std::max(0.,std::min(t*160.,1.))*std::exp(-t*fall)*std::min(1.,std::max(0.,(dur-t)*65.));}
constexpr int lead[][32]={
 {76,0,79,81,0,79,76,74,72,76,0,74,71,0,74,0,76,79,83,0,81,79,76,0,74,0,71,72,0,67,0,0},
 {74,0,77,0,81,79,0,77,76,0,72,74,0,0,69,0,74,77,81,84,0,81,0,79,77,76,74,0,72,0,0,0},
 {79,82,0,86,84,0,82,79,77,0,81,84,0,82,79,0,79,0,86,89,87,86,0,82,84,0,81,77,79,0,0,0}};
constexpr int bass[][4]={{48,53,45,43},{50,46,53,48},{43,51,48,50}};
}
Music::Music(){for(int i=0;i<128;i++)notes[i]=440.*std::pow(2.,(i-69)/12.);}
void Music::cue(Sfx fx){double d=.17;switch(fx){case Sfx::Bell:case Sfx::Check:d=.62;break;case Sfx::Win:d=1.03;break;case Sfx::Hurt:d=.34;break;case Sfx::Spark:d=.23;break;default:break;}
 v[slot]={fx,0,int(SR*d),0};slot=(slot+1)%int(v.size());}
void Music::fill(int16_t* out,int frames,int n,Screen screen,bool mute){
 if(n!=stage){clock=0;stage=n;}
 const int bpm=std::array<int,3>{128,106,138}[n];const double one=30./bpm;
 for(int k=0;k<frames;k++,++clock){double tm=double(clock)/SR;int st=int(tm/one);double stT=tm-st*one;int bar=(st/8)%4;
 auto tone=[&](int note,double time,double pulse){if(note<=0)return 0.;double q=time*notes[note];return .57*tri(q)+.29*(frac(q)<pulse?1.:-pulse/(1.-pulse))+.14*tri(q*2);};
 int note=lead[n][st%32];if(((st/32)%2)==1&&st%8>=6&&note)note+=12;
 double mel=note?tone(note,stT,.30)*env(stT,one*.92,6)*.19:0;
 const int root=bass[n][bar];int bn=root+(st%4==3?7:0);double bt=std::fmod(tm,one*2);
 double bs=tone(bn,bt,.4)*env(bt,one*1.93,4.4)*.21;
 int interv[4]={12,19,(n==1||n==2)?15:16,19};double ar=tone(root+interv[st%4]+12,stT,.20)*env(stT,one*.73,13)*.067;
 noise=noise*1664525u+1013904223u;double nz=double(noise>>15)/65536.-1.;
 double hat=nz*env(stT,one*.43,57)*((st%2)?.064:.025);
 double kick=0;if(st%4==0){kickphase+=2*3.1415926535*(45+95*std::exp(-stT*30))/SR;kick=std::sin(kickphase)*env(stT,.19,21)*.17;}
 if(st%4==2)hat+=nz*env(stT,.13,24)*.082;
 double fx=0;
 for(auto&u:v)if(u.age<u.dur){double t=double(u.age)/SR,q=double(u.age)/u.dur;double hz=400,a=.15;bool fuzz=false;
 switch(u.fx){case Sfx::Jump:hz=250+620*q;a=.11;break;case Sfx::Pick:hz=390+160*q;break;case Sfx::Throw:hz=360-235*q;break;case Sfx::Thud:hz=130-73*q;fuzz=true;break;case Sfx::Spark:hz=q<.38?880:1320;a=.18;break;case Sfx::Hurt:hz=220-148*q;fuzz=true;break;case Sfx::Check:hz=notes[std::array<int,4>{72,76,79,84}[std::min(3,int(q*4))]];break;case Sfx::Stomp:hz=350-240*q;break;case Sfx::Bell:hz=659.25;a=.20;break;case Sfx::Win:hz=notes[std::array<int,6>{72,76,79,81,83,84}[std::min(5,int(q*6))]];break;case Sfx::Click:hz=530;a=.07;break;default:break;}
 u.phase+=hz/SR;double wave=tri(u.phase)+.25*tri(u.phase*2.01);if(fuzz)wave=.65*wave+.35*nz;
 fx+=a*wave*env(t,double(u.dur)/SR,2.4);++u.age;}
 double atten=screen==Screen::Pause?.36:(screen==Screen::Over?.53:1.);
 double L=(mel*.94+ar*.65+bs+kick+hat*.8)*atten+fx*.9;
 double R=(mel*.79+ar*1.15+bs*.91+kick+hat)*atten+fx;
 lowL+=(L-lowL)*.48;lowR+=(R-lowR)*.48;volume+=(double(!mute)-volume)*.006;
 out[k*2]=int16_t(std::clamp(lowL*volume,-.98,.98)*30000);out[k*2+1]=int16_t(std::clamp(lowR*volume,-.98,.98)*30000);
 }}
#ifdef _WIN32
struct Speaker::Impl{static constexpr int N=5,FR=512;HWAVEOUT dev=nullptr;WAVEHDR hdr[N]{};int16_t pcm[N][FR*2]{};int count=0;};
Speaker::Speaker():p(new Impl){WAVEFORMATEX f{};f.wFormatTag=WAVE_FORMAT_PCM;f.nChannels=2;f.nSamplesPerSec=SR;f.wBitsPerSample=16;f.nBlockAlign=4;f.nAvgBytesPerSec=SR*4;
 if(waveOutOpen(&p->dev,WAVE_MAPPER,&f,0,0,CALLBACK_NULL)!=MMSYSERR_NOERROR){p->dev=nullptr;return;}
 for(int j=0;j<Impl::N;j++){auto&h=p->hdr[j];h.lpData=(LPSTR)p->pcm[j];h.dwBufferLength=sizeof p->pcm[j];waveOutPrepareHeader(p->dev,&h,sizeof h);}
}
void Speaker::pump(Music&m,int n,Screen s,bool mute){if(!p->dev)return;for(int j=0;j<Impl::N;j++){auto&h=p->hdr[j];if(!(h.dwFlags&WHDR_PREPARED)||(h.dwFlags&WHDR_INQUEUE))continue;m.fill(p->pcm[j],Impl::FR,n,s,mute);if(waveOutWrite(p->dev,&h,sizeof h)==MMSYSERR_NOERROR)p->count++;}}
Speaker::~Speaker(){if(p->dev){waveOutReset(p->dev);for(auto&h:p->hdr)if(h.dwFlags&WHDR_PREPARED)waveOutUnprepareHeader(p->dev,&h,sizeof h);waveOutClose(p->dev);}delete p;}
bool Speaker::ok()const{return p->dev!=nullptr;}int Speaker::submitted()const{return p->count;}
#endif
}

