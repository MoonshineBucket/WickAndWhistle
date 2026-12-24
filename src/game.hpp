#pragma once
#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <string>
#include <vector>

namespace wick {
constexpr int W=400,H=224,FPS=60;
constexpr float DT=1.f/FPS;
constexpr uint64_t SAMPLE_SEED=0x70c7a11ULL;
std::string nextOrdinal(std::string n);
enum class Screen{Title,Play,Pause,Over,Post};
enum class Sfx{Jump,Pick,Throw,Thud,Spark,Hurt,Check,Gate,Stomp,Bell,Win,Click};
struct Input{bool left=false,right=false,up=false,down=false,jump=false,jumpTap=false,action=false,start=false,pause=false,restart=false,newRun=false;};
struct Rect{float x,y,w,h;};
inline bool hit(Rect a,Rect b){return a.x<b.x+b.w&&a.x+a.w>b.x&&a.y<b.y+b.h&&a.y+a.h>b.y;}
inline float approach(float a,float b,float d){return a<b?std::min(a+d,b):std::max(a-d,b);}
inline uint32_t mixhash(uint32_t x){x^=x>>16;x*=0x7feb352du;x^=x>>15;x*=0x846ca68bu;return x^(x>>16);}
enum class Surface{Earth,Beam,Metal,Bellstone};
struct Platform{int x,y,w;Surface kind;bool solid;};
struct Ladder{int x,top,bottom;};
struct Spark{float x,y;bool taken=false;};
struct Box{float ox,oy,x,y,vx=0,vy=0;int mode=0,timer=0;}; // waiting, thrown, broken, carried
struct Enemy{float x,y,lo,hi;int dir=1,type=0;bool alive=true;};
struct Particle{float x,y,vx,vy;int age,life,type;};
struct Wave{float x,y;int dir;bool alive;};
struct Stage{std::vector<Platform> plats;std::vector<Ladder> ladders;std::vector<Spark> gems;std::vector<Box> boxes;std::vector<Enemy> enemies;std::vector<int> checks; std::vector<uint8_t> rooms; int length=1000,gate=950,required=8,biome=0,grade=0,sceneryShift=0;uint64_t layout=0;};
struct Runner{float x=24,y=130,vx=0,vy=0;int face=1,hp=3,inv=0,carry=-1,coyote=0,buffer=0,ground=-1;bool climbing=false;};
Stage makeStage(uint64_t seed,const std::string& ordinal);
struct Game{
 Screen screen=Screen::Title; int level=0,tick=0,sceneTick=0,frame=0,notice=0,banner=0,shake=0,hits=0,defeated=0,lastBase=0; uint64_t total=0,totalStomps=0,runFrames=0,respawns=0,seed=SAMPLE_SEED; std::string ordinal="1";
 int bossHP=3,bossTimer=0,bossFlash=0,checkpoint=-1,menu=0; bool mute=false,hasSave=false,saveDirty=false; float cam=0,limX=0; std::string message;
 Runner p;Stage s;std::vector<Particle> motes;std::vector<Wave>waves;std::vector<Sfx>sounds;
 explicit Game(uint64_t runSeed=SAMPLE_SEED); void enter(const std::string& n,bool fresh); std::string saveRecord()const; bool restoreRecord(const std::string&); void respawn(bool refill=true); void signal(const std::string& str,int time=120);
 void burst(float x,float y,int type,int n); void sound(Sfx fx){sounds.push_back(fx);}
 void step(Input in); void play(Input in); void injury(float from); void lightGate();
 float floorAt(float x)const; int gemsTaken()const; void dropBox();
 float bossX()const{return s.gate-90.f;} int bossFloor()const{return 172;}
};
}
