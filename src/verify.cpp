#include "verify.hpp"
#include "audio.hpp"
#include "cast_verify.hpp"
#include "hud_checks.hpp"
#include "brand_checks.hpp"
#include <iostream>
#include <set>
#include <sstream>
#include <limits>
#include <iomanip>
namespace wick {
namespace {
// Look ahead using the courier's actual jump/gravity envelope. This only plans keyboard
// input for QA/capture; it never changes the runner or the game world.
void aimForLanding(const Game&g,Input&k){
 if(g.p.ground>=0||g.p.climbing||g.p.y>215)return;
 float x0=g.p.x,y0=g.p.y;const float mx=g.p.carry>=0?143.f:160.f;
 std::vector<const Platform*> near;for(auto&r:g.s.plats)if(r.x<x0+215&&r.x+r.w>x0-130)near.push_back(&r);
 auto predict=[&](int direction,int frames,bool high){
  float x=x0,y=y0,vx=g.p.vx,vy=g.p.vy;
  for(int t=0;t<72;t++){
   int dir=t<frames?direction:1;float ox=x,oy=y;
   vx=approach(vx,dir*mx,(dir?670.f:350.f)*DT);x+=vx*DT;
   for(auto r:near)if(r->solid&&oy>r->y+.2f){
    if(vx>0&&ox+5<=r->x+.1f&&x+5>r->x){x=r->x-5;vx=0;}
    else if(vx<0&&ox-5>=r->x+r->w-.1f&&x-5<r->x+r->w){x=r->x+r->w+5;vx=0;}}
   vy=std::min(340.f,vy+(vy<0&&!high?1290.f:650.f)*DT);y+=vy*DT;
   const Platform*land=nullptr;if(vy>=0)for(auto r:near)if(x+5>r->x&&x-5<r->x+r->w&&oy<=r->y+.35f&&y>=r->y&&(!land||r->y<land->y))land=r;
   if(land){float margin=std::min(x-land->x,land->x+land->w-x);return float(1000+std::clamp(margin,-5.f,34.f)+(x-x0)*.22f);}
   if(y>H+30)break;
  }return -1000.f;
 };
 if(predict(1,72,true)>995)return;float best=-1e9f;int dir=1;bool keep=true;
 for(int d:{1,0,-1})for(int duration:{6,14,26,48})for(bool hold:{true,false}){float result=predict(d,duration,hold)-duration*.035f-(d!=1)*.35f;
  if(result>best){best=result;dir=d;keep=hold;}}
 if(best>900){k.left=dir<0;k.right=dir>0;k.jump=keep;}
}
}
Input demoInput(const Game&g){
 Input k;if(g.screen==Screen::Title){k.start=true;return k;}if(g.screen==Screen::Post||g.screen==Screen::Over){k.start=g.sceneTick>22;return k;}
 if(g.screen!=Screen::Play)return k;k.right=true;k.jump=true;
 const float nest=g.bossX()-90;
 if(g.level==2&&g.bossHP>0&&g.p.x>=nest-3){
  k.right=g.p.x<nest;bool pick=g.p.carry>=0;
  if(!pick)for(auto&b:g.s.boxes)if(!b.mode&&std::abs(g.p.x-b.x)<25&&std::abs(g.p.y-b.y)<25)pick=true;
  k.action=pick&&g.tick%5==1;
  for(auto&w:g.waves)if(w.dir<0&&w.x>g.p.x&&w.x-g.p.x<34&&g.p.ground>=0)k.jumpTap=true;
  return k;
 }
 if(g.p.ground>=0){
  auto&r=g.s.plats[g.p.ground];float edge=r.x+r.w-g.p.x;
  if(r.solid&&edge<29&&edge>=-5&&g.p.x<g.s.gate-40){
   // Look through a contiguous join that is level or downhill; no jump needed there.
   bool hazard=true;for(auto&next:g.s.plats)if(next.solid&&next.x==r.x+r.w&&next.y>=r.y){hazard=false;break;}if(hazard)k.jumpTap=true;
  }
  if(!r.solid&&edge<18&&edge>=-4&&g.p.x<g.s.gate-40)k.jumpTap=true;
  if(r.solid&&g.p.vx<18&&g.tick%12==0&&g.p.x>35)k.jumpTap=true;
 }
 for(auto&e:g.s.enemies)if(e.alive&&e.x>=g.p.x-4&&e.x-g.p.x<(g.p.carry>=0?78:35)&&std::abs(g.p.y-e.y)<30){
  if(g.p.carry>=0)k.action=true;else if(g.p.ground>=0)k.jumpTap=true;
 }
 if(g.p.carry<0&&!(g.level==2&&g.p.x>nest-80))for(auto&b:g.s.boxes)if(!b.mode&&b.x>=g.p.x&&b.x-g.p.x<8&&std::abs(b.y-g.p.y)<22)k.action=true;
 aimForLanding(g,k);return k;
}
namespace {
uint64_t fingerprint(const Stage&s){
 uint64_t z=7;auto add=[&](uint64_t a){z=(z^a)*1099511628211ULL;};
 for(auto&p:s.plats){add(p.x);add(p.y);add(p.w);add(int(p.kind));add(p.solid);}
 for(auto&l:s.ladders){add(l.x);add(l.top);add(l.bottom);}
 for(auto&v:s.gems){add(int(v.x));add(int(v.y));}
 for(auto&v:s.boxes){add(int(v.ox));add(int(v.oy));}
 for(auto&v:s.enemies){add(int(v.lo));add(int(v.hi));add(int(v.y));add(v.type);}
 for(auto c:s.checks)add(c);add(s.gate);add(s.required);return z;
}
bool geometry(const Stage&s){
 int end=0,yp=178,groundGems=0,cp=0,lastCP=0;bool first=true;
 for(auto&p:s.plats)if(p.solid){
  int gap=p.x-end;if(gap<0||gap>44||p.w<100||yp-p.y>18||p.y-yp>31||p.y<130||p.y>184)return false;
  if(first&&(p.x!=0||p.w<200))return false;first=false;
  for(auto&g:s.gems)if(g.x>=p.x+12&&g.x<p.x+p.w-12&&std::abs(g.y-(p.y-17))<2)groundGems++;
  for(int x:s.checks)if(x>=p.x+30&&x<p.x+p.w-30){cp++;if(x-lastCP>4400)return false;lastCP=x;}
  end=p.x+p.w;yp=p.y;
 }
 std::set<int> beat(s.rooms.begin(),s.rooms.end());
 return end==s.length&&s.gate<end-20&&s.gate>end-120&&groundGems>=s.required*3&&cp==(int)s.checks.size()&&cp>=4&&beat.size()==10
     &&s.rooms.size()>=15&&s.length>=10000&&s.length<=23000&&s.gate-lastCP<800&&s.required>=8&&s.required<=12;
}
}
int verify(std::ostream&out,const std::string&dir){
 int fail=0,passed=0;auto check=[&](bool v,const char*note){out<<(v?"PASS ":"FAIL ")<<note<<'\n';if(!v)++fail;else ++passed;};
 auto shot=[&](const Game&g,const char*s){if(dir.empty())return;Ink d;render(d,g);check(d.ppm(dir+"/"+s+".ppm"),s);};
 qa::classicArtChecks(check);qa::pickupChecks(check,out,dir);Game g;{auto title=std::make_unique<Ink>();render(*title,g);check(qa::titleReadsClassic(*title),"original Wick & Whistle title and Russian subtitle rendered at the intended sizes");}check(qa::classicSlotCompatible(),"classic slot roundtrips checkpoint/73 sparks/bell state and rejects both personalized editions");shot(g,"title");check(g.screen==Screen::Title,"opens at title");Input a;a.start=true;g.step(a);check(g.screen==Screen::Play&&g.ordinal=="1","Enter starts stage 1");g.step({});auto xx=g.p.x;Input pause;pause.pause=true;g.step(pause);Input right;right.right=true;for(int i=0;i<80;i++)g.step(right);check(g.screen==Screen::Pause&&g.p.x==xx,"pause freezes world");g.step(pause);
 Game micro;micro.step(a);micro.step({});Input jump;jump.jumpTap=jump.jump=true;micro.step(jump);float apex=micro.p.y;Input hold;hold.jump=true;for(int i=0;i<60;i++){micro.step(hold);apex=std::min(apex,micro.p.y);}check(apex<126&&micro.p.ground>=0,"full jump arcs then lands");
 Game small;small.step(a);small.step({});small.step(jump);float shortY=small.p.y;for(int i=0;i<60;i++){small.step({});shortY=std::min(shortY,small.p.y);}check(shortY>apex+18,"jump release shortens arc");
 Game ladd;ladd.enter("2",false);for(int i=0;i<80&&ladd.p.x<96;i++)ladd.step(right);int fy=int(ladd.p.y);Input up;up.up=true;for(int i=0;i<48;i++)ladd.step(up);check(ladd.p.y<fy-30,"W climbs from street to first balcony");Input down;down.down=true;for(int i=0;i<48;i++)ladd.step(down);check(ladd.p.y>fy-4,"S descends to street");
 bool shapes=true,stable=true;int minL=999999,maxL=0,minC=99,maxC=0;std::set<uint64_t> layouts;
 const std::string giant(30,'9');
 for(int k=0;k<256;k++){uint64_t key=uint64_t(k)*0x9e3779b97f4a7c15ULL;
  for(auto&name:std::array<std::string,8>{"1","2","3","4","7","16","499",giant}){
   auto st=makeStage(key,name);auto fp=fingerprint(st);shapes&=geometry(st);stable&=fp==fingerprint(makeStage(key,name));layouts.insert(fp);
   minL=std::min(minL,st.length);maxL=std::max(maxL,st.length);minC=std::min(minC,int(st.checks.size()));maxC=std::max(maxC,int(st.checks.size()));
  }}
 check(shapes,"2048 layouts: bounded gaps/rises, safe landing widths, reachable ground crystals and checkpoints");
 check(stable&&layouts.size()==2048,"2048 distinct complete layouts; replay from seed+stage is deterministic");
 check(nextOrdinal(giant)=="1"+std::string(30,'0'),"stage numbering crosses a 30-digit carry without limit");
 out<<"sample_layouts=2048 unique="<<layouts.size()<<" min_length="<<minL<<" max_length="<<maxL<<" checkpoints="<<minC<<".."<<maxC<<'\n';
 bool cp=false,held=false,thrown=false,dead=false,guard=false,sameResp=false,saveOK=false,postSave=false;int deliveries=0;std::array<bool,3> shots{};std::set<int> cues,runnerStates,championStates;uint64_t startFrame=g.runFrames;
 for(int i=0;i<160000 && deliveries<8;i++){
  auto in=demoInput(g);auto prev=g.screen;g.step(in);
  if(prev==Screen::Post&&g.screen==Screen::Play)startFrame=g.runFrames;
  bool tookCP=g.checkpoint>=0;if(tookCP&&!cp){
   cp=true;auto old=g.gemsTaken();auto bound=g.s.checks[g.checkpoint];auto id=fingerprint(g.s);Game saved(999);saveOK=saved.restoreRecord(g.saveRecord());saved.step(a);saveOK&=saved.ordinal==g.ordinal&&saved.seed==g.seed&&fingerprint(saved.s)==id&&saved.gemsTaken()==old&&std::abs(saved.p.x-bound-3)<1;
   Input back;back.restart=true;g.step(back);sameResp=(g.gemsTaken()==old&&std::abs(g.p.x-bound-3)<1&&id==fingerprint(g.s));
  }
  held|=g.p.carry>=0;for(auto&b:g.s.boxes)thrown|=b.mode==1;for(auto&e:g.s.enemies)dead|=!e.alive;guard|=g.level==2&&g.bossHP==0;
  for(auto e:g.sounds)cues.insert((int)e);if(g.screen==Screen::Play){if(g.p.ground<0&&!g.p.climbing)runnerStates.insert(1);if(g.p.ground>=0&&std::abs(g.p.vx)>6)runnerStates.insert(2);if(g.p.carry>=0)runnerStates.insert(3);if(g.level==2&&std::abs(g.p.x-g.bossX())<180)championStates.insert(!g.bossHP?3:g.bossFlash>0?2:(g.bossTimer%125>=45&&g.bossTimer%125<74)?1:0);}
  if(!shots[g.level]&&g.screen==Screen::Play&&g.p.x>(g.level==2?g.bossX()-150:460)){shot(g,g.level==0?"meadow":g.level==1?"city":"tower");shots[g.level]=true;}
  if(prev==Screen::Play&&g.screen==Screen::Post){++deliveries;out<<"delivery "<<g.ordinal<<" length="<<g.s.length<<" frames="<<(g.runFrames-startFrame)<<" crystals="<<g.gemsTaken()<<"/"<<g.s.required<<" hp="<<g.p.hp<<" checkpoints="<<g.s.checks.size()<<" cumulative_respawns="<<g.respawns<<'\n';
   if(deliveries==3){Game saved;postSave=saved.restoreRecord(g.saveRecord())&&saved.ordinal=="4"&&saved.total==g.total&&saved.gemsTaken()==0;}}
 }
 if(deliveries<8)out<<"stalled stage="<<g.ordinal<<" x="<<g.p.x<<" y="<<g.p.y<<" ground="<<g.p.ground<<" gems="<<g.gemsTaken()<<" boss="<<g.bossHP<<" carry="<<g.p.carry<<" hp="<<g.p.hp<<" respawn="<<g.respawns<<" cp="<<g.checkpoint<<'\n';
 for(int i=0;i<25;i++)g.step(a);
 check(cp&&sameResp,"restart at latest physical checkpoint preserves pickups and geometry");check(saveOK,"cold save restore returns to correct seed, route and lamp");check(postSave,"closing after completion resumes next route without duplicate credit");
 check(held&&thrown&&dead,"crate combat plus live enemy traversal");check(guard,"tower bell guardian awakened with thrown crates");check(deliveries==8&&g.ordinal=="9"&&g.screen==Screen::Play,"unmodified inputs traverse eight long stages, including two guardians, then open ninth");
 check(runnerStates.count(1)&&runnerStates.count(2)&&runnerStates.count(3)&&championStates.count(1)&&championStates.count(2)&&championStates.count(3),"input journey exercises running, airborne, carrying, bell charge, hit and awakened states");
 int physicallyCleared=0,physicalFailures=0;uint64_t totalInputs=0;int sampleMin=99999,sampleMax=0;
 for(unsigned sample=0;sample<6;sample++)for(const std::string start:{"1","7","18","999999999999999999999999"}){
  Game tour(uint64_t(sample+11)*0x92821a3469139d93ULL);tour.enter(start,true);int ticks=0;
  while(tour.screen!=Screen::Post&&ticks<24000){tour.step(demoInput(tour));++ticks;}
  bool reached=tour.screen==Screen::Post&&tour.gemsTaken()>=tour.s.required&&tour.checkpoint+1==int(tour.s.checks.size())&&(tour.level!=2||tour.bossHP==0);
  if(!reached){++physicalFailures;out<<"sample_stalled seed_group="<<sample<<" stage="<<start<<" x="<<tour.p.x<<" cp="<<tour.checkpoint<<" resp="<<tour.respawns<<" boss="<<tour.bossHP<<'\n';}
  else {++physicallyCleared;sampleMin=std::min(sampleMin,ticks);sampleMax=std::max(sampleMax,ticks);}
  totalInputs+=ticks;
 }
 check(physicalFailures==0,"24 additional full input routes across six seeds and beginner/capped/24-digit stages");
 out<<"additional_input_routes="<<physicallyCleared<<" ticks="<<totalInputs<<" min_ticks="<<sampleMin<<" max_ticks="<<sampleMax<<'\n';
 Game reset;reset.restoreRecord(g.saveRecord());std::string before=reset.ordinal;auto seedBefore=reset.seed;Input newKey;newKey.newRun=true;reset.step(newKey);
 bool confirm=reset.screen==Screen::Title&&reset.ordinal==before&&reset.seed==seedBefore;reset.step(newKey);
 check(confirm&&reset.screen==Screen::Play&&reset.ordinal=="1"&&reset.seed!=seedBefore,"new route requires two deliberate N presses and starts fresh");
 Game test;check(!test.restoreRecord("WICK-CLASSIC-1 0 ?"),"damaged save rejected without state change");
 Game hazards;hazards.step(a);for(int i=0;i<1400&&hazards.screen==Screen::Play;i++)hazards.step(right);
 check(hazards.screen==Screen::Over,"missing jumps exhausts hearts");for(int i=0;i<24;i++)hazards.step({});hazards.step(a);check(hazards.screen==Screen::Play&&hazards.p.hp==3&&hazards.ordinal=="1","retry restores hearts without reroll");
 Music music;int16_t wave[2048]{};int peak=0;bool stereo=false;for(int n=0;n<60;n++){music.fill(wave,1024,1,Screen::Play,false);for(int j=0;j<2048;j+=2){peak=std::max(peak,std::abs((int)wave[j]));stereo|=wave[j]!=wave[j+1];}}check(peak>1500&&peak<32000&&stereo,"generated stereo music has energy and headroom");
 for(int n=0;n<8;n++)music.fill(wave,1024,1,Screen::Play,true);bool quiet=true;for(auto v:wave)quiet&=v==0;check(quiet,"mute silences both channels after fade");
 out<<"passed="<<passed<<" failed="<<fail<<" unique_effects="<<cues.size()<<'\n';return fail?1:0;
}
}
