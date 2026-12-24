#include "game.hpp"
#include <limits>
#include <sstream>
namespace wick {
std::string nextOrdinal(std::string n){
 for(auto i=n.size();i>0;){char&d=n[--i];if(d<'9'){++d;return n;}d='0';}return "1"+n;
}
namespace {
uint64_t stir(uint64_t a){a=(a^(a>>30))*0xbf58476d1ce4e5b9ULL;a=(a^(a>>27))*0x94d049bb133111ebULL;return a^(a>>31);}
struct Dice{uint64_t state;uint64_t next(){state+=0x9e3779b97f4a7c15ULL;return stir(state);}int get(int lo,int hi){return lo+int(next()%uint64_t(hi-lo+1));}};
constexpr int rhythms[10][4]={
 {0,0,1,1},{1,2,2,0},{0,-1,-1,1},{1,2,0,-1},{0,1,0,1},
 {1,-1,0,2},{0,0,0,0},{2,1,-1,0},{-1,1,2,1},{1,0,-1,0}};
constexpr int widths[10][4]={
 {195,148,175,155},{146,168,122,191},{192,125,158,167},{163,138,178,150},{174,174,145,145},
 {144,211,154,180},{225,167,202,163},{161,141,175,201},{189,132,147,178},{152,182,193,138}};
}
Stage makeStage(uint64_t seed,const std::string& n){
 Stage s;int mod=0,gradeN=0;uint64_t hash=1469598103934665603ULL;
 for(char c:n){mod=(mod*10+(c-'0'))%3;gradeN=std::min(17,gradeN*10+(c-'0'));hash=(hash^uint8_t(c))*1099511628211ULL;}
 s.biome=(mod+2)%3;s.grade=std::min(8,(gradeN-1)/2);s.layout=stir(seed^stir(hash));Dice rng{s.layout};
 s.sceneryShift=rng.get(0,8000);int parts=15+std::min(5,s.grade)+rng.get(0,2);
 auto land=[&](int x,int y,int w){s.plats.push_back({x,y,w,s.biome==0?Surface::Earth:s.biome==1?Surface::Metal:Surface::Bellstone,true});};
 auto shelf=[&](int x,int y,int w){s.plats.push_back({x,y,w,s.biome==0?Surface::Beam:Surface::Metal,false});};
 auto gem=[&](int x,int y){s.gems.push_back({float(x),float(y)});};
 auto box=[&](int x,int y){s.boxes.push_back({float(x),float(y),float(x),float(y)});};
 auto bug=[&](int x,int y,int a,int b,int type){s.enemies.push_back({float(x),float(y),float(a),float(b),1,type,true});};
 // The courier always has a ground route. Optional shelves and ladders never obstruct it.
 land(0,178,240);gem(67,160);gem(210,160);box(153,178);shelf(76,138,88);gem(124,121);
 if(s.biome==1)s.ladders.push_back({97,138,178});
 int x=240,lastY=178,previous=-1,previous2=-1,untilPost=3;
 std::vector<int> bag; // Sample without replacement in each set of ten, including room topology, not just decoration.
 for(int i=0;i<parts;i++){
  if(bag.empty()){for(int a=0;a<10;a++)bag.push_back(a);}
  int id;do{id=rng.get(0,int(bag.size())-1);}while(bag.size()>2&&(bag[id]==previous||bag[id]==previous2));
  int motif=bag[id];bag.erase(bag.begin()+id);s.rooms.push_back(uint8_t(motif));previous2=previous;previous=motif;
  int datum=rng.get(160,177), mirror=rng.get(0,1);bool relay=--untilPost==0;
  if(relay)untilPost=rng.get(3,4);
  for(int j=0;j<4;j++){
   int ix=mirror?3-j:j;bool safe=(relay&&j==0);
   int gap=(safe||((motif==0||motif==6)&&j%2==0))?0:rng.get(23,36+std::min(8,s.grade));
   // 160 px/s, 290 px/s jump impulse. Even carrying a box, each gap/rise has generous clearance.
   int y=std::clamp(datum-rhythms[motif][ix]*9+rng.get(-4,4),142,183);
   y=std::clamp(y,lastY-17,lastY+20);
   int w=widths[motif][ix]+rng.get(-16,25)+(safe?50:0);
   x+=gap;land(x,y,w);int centre=x+w/2;
   gem(x+rng.get(28,38),y-17);
   if(safe){s.checks.push_back(centre);gem(centre+18,y-17);}
   bool freight=(motif==6||motif==4);
   if(!safe && ((j+motif)%3==0||freight&&j%2==0))box(x+w/3,y);
   bool upper=(!safe&&((j+motif)%3!=0||s.biome==1||motif==8));
   if(upper){
    int u=x+rng.get(30,46),uy=y-rng.get(34,45),uw=rng.get(50,std::max(50,std::min(w-52,103)));
    shelf(u,uy,uw);gem(u+uw/2,uy-15);
    if(s.biome==1||(s.biome==2&&(motif==2||motif==8)))s.ladders.push_back({u+uw/3,uy,y});
    if((motif==1||motif==7||s.biome==1&&motif==8)&&j%2==0){int vx=u+uw-15,vy=uy-rng.get(24,36);shelf(vx,vy,66);gem(vx+39,vy-15);
     if(s.biome!=0)s.ladders.push_back({vx+8,vy,uy});}
   }
   if((motif==2||motif==5||motif==9)&&j%2==1&&gap>=23){
    // A real optional bridge straddles the last gap, separate from the rolling ground route.
    int by=std::min(lastY,y)-43;shelf(x-gap-18,by,gap+36);gem(x-gap/2,by-16);
   }
   bool encounter=!safe&&w>=152&&((j==(motif+i)%4)||(s.grade>=3&&j==(motif+i+2)%4&&rng.get(0,2)==0));
   if(encounter){int a=x+50,b=x+w-45;bug((a+b)/2,y,a,b,rng.get(0,1));}
   if(freight&&!encounter&&!safe)gem(x+w-37,y-17);
   x+=w;lastY=y;
  }
 }
 // Flat final staging area, fresh checkpoint and guaranteed renewable ammunition on guardian routes.
 land(x,172,510);s.checks.push_back(x+64);s.gate=x+458;s.length=x+510;
 gem(x+94,155);box(x+170,172);if(s.biome==2){box(x+257,172);box(x+287,172);}else{shelf(x+190,133,91);gem(x+239,117);}
 s.required=8+std::min(4,s.grade);return s;
}
} // namespace wick
