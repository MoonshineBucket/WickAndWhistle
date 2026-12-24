#include "game.hpp"
#include <limits>
namespace wick {
Game::Game(uint64_t runSeed):seed(runSeed){enter("1",true);hasSave=saveDirty=false;screen=Screen::Title;}
void Game::signal(const std::string& str,int time){message=str;notice=time;}
void Game::enter(const std::string& n,bool fresh){
 if(fresh){total=totalStomps=lastBase=respawns=runFrames=0;}
 ordinal=n;s=makeStage(seed,n);level=s.biome;p=Runner{};hits=defeated=0;checkpoint=-1;bossTimer=0;bossHP=3;bossFlash=0;cam=0;shake=0;limX=0;banner=126;notice=0;sceneTick=0;motes.clear();waves.clear();respawn();screen=Screen::Play;hasSave=saveDirty=true;
}
float Game::floorAt(float x)const{float f=H+80;for(auto& r:s.plats)if(r.solid&&x>=r.x&&x<r.x+r.w)f=std::min(f,float(r.y));return f;}
int Game::gemsTaken()const{int count=0;for(auto&g:s.gems)count+=g.taken;return count;}
void Game::burst(float x,float y,int type,int n){
 for(int i=0;i<n;++i){auto h=mixhash((unsigned(frame)*45u+unsigned(i*313+type*17)));motes.push_back({x,y,((int)(h%100)-50)*1.3f,-float(20+(h>>9)%95),0,17+int((h>>16)%18),type});}
}
void Game::dropBox(){if(p.carry>=0){auto&b=s.boxes[p.carry];b.mode=2;b.timer=70;p.carry=-1;}}
void Game::respawn(bool refill){
 dropBox();float xx=checkpoint>=0?s.checks[checkpoint]+3.f:24.f;p.x=xx;p.y=floorAt(xx);p.vx=p.vy=0;p.face=1;p.climbing=false;p.buffer=0;p.inv=65;p.ground=-1;p.coyote=0;if(refill)p.hp=3;cam=std::clamp(p.x-W*.36f,0.f,float(s.length-W));limX=0;waves.clear();
}
void Game::injury(float from){
 if(p.inv>0||screen!=Screen::Play)return;
 p.hp--;hits++;p.inv=100;p.vy=-176;p.vx=p.x<from?-128:128;p.ground=-1;p.climbing=false;shake=8;dropBox();burst(p.x,p.y-10,2,12);sound(Sfx::Hurt);
 if(p.hp<=0){screen=Screen::Over;sceneTick=0;}
}
void Game::lightGate(){total+=gemsTaken();totalStomps+=defeated;lastBase=gemsTaken();screen=Screen::Post;sceneTick=0;saveDirty=true;sound(level==2?Sfx::Win:Sfx::Bell);burst(float(s.gate),floorAt(s.gate)-32,0,26);}
void Game::step(Input in){
 frame=(frame+1)%3600000;sounds.clear();if(screen==Screen::Title){
 if(in.newRun&&hasSave){if(menu==0){menu=1;return;}seed=(uint64_t(mixhash(uint32_t(seed)))<<32)^mixhash(uint32_t(seed>>32)^uint32_t(frame));menu=0;enter("1",true);sound(Sfx::Click);return;}
 if(in.start||in.jumpTap){if(hasSave){screen=Screen::Play;menu=0;}else enter("1",true);sound(Sfx::Click);}return;}
 if(screen==Screen::Pause){if(in.pause||in.start){screen=Screen::Play;sound(Sfx::Click);}return;}
 if(screen==Screen::Over){sceneTick=(sceneTick+1)%3600000;if((in.start||in.jumpTap)&&sceneTick>12){respawns++;respawn();screen=Screen::Play;signal("ЕЩЁ ОДНА ПОПЫТКА",60);}return;}
 if(screen==Screen::Post){sceneTick=(sceneTick+1)%3600000;if((in.start||in.jumpTap||in.action)&&sceneTick>15){enter(nextOrdinal(ordinal),false);sound(Sfx::Click);}return;}
 if(in.pause){screen=Screen::Pause;return;}if(in.restart){respawn();respawns++;signal("ВОЗВРАТ К ФОНАРЮ",65);return;}
 tick=(tick+1)%3600000;sceneTick=(sceneTick+1)%3600000;++runFrames;play(in);
}
void Game::play(Input in){
 if(notice>0)--notice;if(banner>0)--banner;if(p.inv)--p.inv;if(shake)--shake;if(bossFlash)--bossFlash;
 float oldx=p.x,oldy=p.y;int hdir=int(in.right)-int(in.left);bool jumped=false;
 if(hdir)p.face=hdir;
 if(in.jumpTap)p.buffer=7;else if(p.buffer>0)--p.buffer;
 if(p.ground>=0)p.coyote=6;else if(p.coyote>0)--p.coyote;
 const Ladder* ladder=nullptr;
 for(auto&l:s.ladders)if(std::abs(p.x-l.x)<10&&p.y>=l.top-1&&p.y<=l.bottom+1){ladder=&l;break;}
 if(!ladder||hdir||p.buffer)p.climbing=false;
 if(ladder&&!hdir&&!p.buffer&&((in.up&&p.y>ladder->top+.4f)||(in.down&&p.y<ladder->bottom-.4f)))p.climbing=true;
 if(p.climbing&&ladder){
 p.x=approach(p.x,ladder->x,1.8f);p.vx=p.vy=0;p.ground=-1;p.coyote=4;p.y=std::clamp(p.y+float(int(in.down)-int(in.up))*1.65f,(float)ladder->top,(float)ladder->bottom);
 if((in.up&&p.y<=ladder->top)||(in.down&&p.y>=ladder->bottom)){p.climbing=false;p.coyote=5;}
 }else{
 if(p.buffer&&p.coyote){p.buffer=p.coyote=0;p.ground=-1;p.vy=-290;jumped=true;sound(Sfx::Jump);burst(p.x,p.y,3,4);}
 float vmax=p.carry>=0?143.f:160.f;
 p.vx=approach(p.vx,float(hdir)*vmax,(hdir?(p.ground>=0?970:670):(p.ground>=0?1100:350))*DT);
 p.x+=p.vx*DT;
 for(auto&r:s.plats)if(r.solid&&p.y>r.y+.2f&&oldy-18<H+35){
 if(p.vx>0&&oldx+5<=r.x+.1f&&p.x+5>r.x){p.x=r.x-5;p.vx=0;}
 else if(p.vx<0&&oldx-5>=r.x+r.w-.1f&&p.x-5<r.x+r.w){p.x=r.x+r.w+5;p.vx=0;}}
 p.x=std::clamp(p.x,6.f,float(s.length-9));
 p.vy=std::min(340.f,p.vy+(p.vy<0&&!in.jump&&!jumped?1290.f:650.f)*DT);
 p.y+=p.vy*DT;p.ground=-1;
 float surface=H+1000;int ground=-1;
 if(p.vy>=0)for(int j=0;j<int(s.plats.size());++j){auto&r=s.plats[j];
 if(p.x+5>r.x&&p.x-5<r.x+r.w&&oldy<=r.y+.35f&&p.y>=r.y&&r.y<surface){ground=j;surface=r.y;}}
 if(ground>=0){if(p.vy>220)burst(p.x,p.y,3,5);p.y=surface;p.vy=0;p.ground=ground;}
 }
 if(p.y>H+30){++hits;--p.hp;sound(Sfx::Hurt);if(p.hp<=0){screen=Screen::Over;sceneTick=0;}else{++respawns;respawn(false);signal("НЕ СДАВАЙСЯ!",55);}return;}
 if(checkpoint+1<int(s.checks.size())&&p.x>=s.checks[checkpoint+1]-7){int c=s.checks[++checkpoint];p.hp=3;burst(float(c),floorAt(c)-25,0,18);signal("МАЯК "+std::to_string(checkpoint+1)+" / "+std::to_string(s.checks.size())+"   СЕРДЦА ВОССТАНОВЛЕНЫ",110);sound(Sfx::Check);saveDirty=true;}
 if(in.action){
 if(p.carry>=0){auto& b=s.boxes[p.carry];b.mode=1;b.x=p.x+p.face*11;b.y=p.y-12;b.vx=p.face*217.f;b.vy=-104.f;b.timer=95;p.carry=-1;sound(Sfx::Throw);}
 else{int best=-1;float near=28;for(int i=0;i<int(s.boxes.size());++i){auto&b=s.boxes[i];float d=std::abs(p.x-b.x);if(!b.mode&&d<near&&std::abs(p.y-b.y)<27){best=i;near=d;}}if(best>=0){p.carry=best;s.boxes[best].mode=3;sound(Sfx::Pick);}}
 }
 for(auto&g:s.gems)if(!g.taken&&std::abs(p.x-g.x)<12&&std::abs((p.y-12)-g.y)<17){g.taken=true;sound(Sfx::Spark);burst(g.x,g.y,0,10);}
 for(auto&e:s.enemies)if(e.alive){
 e.x+=e.dir*(e.type==0?29.f:40.f)*DT;if(e.x<=e.lo){e.x=e.lo;e.dir=1;}if(e.x>=e.hi){e.x=e.hi;e.dir=-1;}
 if(std::abs(p.x-e.x)<13&&p.y>=e.y-13&&p.y-19<e.y-1){
 if(oldy<=e.y-8&&p.vy>=0){e.alive=false;defeated++;p.vy=in.jump?-220:-159;p.ground=-1;burst(e.x,e.y-5,1,13);sound(Sfx::Stomp);}
 else injury(e.x);}
 }
 for(auto&b:s.boxes){
 if(b.mode==3){b.x=p.x;b.y=p.y-26;}
 else if(b.mode==2){if(--b.timer<=0){b.mode=0;b.x=b.ox;b.y=b.oy;b.vx=b.vy=0;}}
 else if(b.mode==1){
 float ox=b.x,oy=b.y;b.x+=b.vx*DT;b.vy+=410*DT;b.y+=b.vy*DT;bool broke=--b.timer<=0;
 for(auto&e:s.enemies)if(e.alive&&std::abs(e.x-b.x)<17&&std::abs(e.y-5-(b.y-5))<17){e.alive=false;defeated++;broke=true;burst(e.x,e.y-6,1,13);sound(Sfx::Stomp);}
 if(level==2&&bossHP>0&&!bossFlash&&std::abs(b.x-bossX())<24&&std::abs((b.y-7)-(bossFloor()-20))<29){
 --bossHP;bossFlash=21;shake=7;broke=true;burst(bossX(),bossFloor()-15,0,22);sound(Sfx::Bell);
 if(!bossHP){waves.clear();signal("КОЛОКОЛ ПРОСНУЛСЯ!   К ФОНАРЮ",145);}
 }
 for(auto&r:s.plats){
 if(b.x+5>r.x&&b.x-5<r.x+r.w&&b.vy>=0&&oy<=r.y+1&&b.y>=r.y)broke=true;
 if(r.solid&&b.y>r.y&&((ox+5<=r.x&&b.x+5>r.x)||(ox-5>=r.x+r.w&&b.x-5<r.x+r.w)))broke=true;}
 if(broke){b.mode=2;b.timer=level==2?65:160;burst(b.x,b.y-5,1,7);sound(Sfx::Thud);}
 }
 }
 if(level==2&&bossHP>0&&p.x>bossX()-170){
 bossTimer=bossTimer<200000?bossTimer+1:201;
 const int cycle=125;
 if(bossTimer%cycle==1&&bossTimer<cycle)signal("БРОСЬ ЯЩИК В КОЛОКОЛ   [X]",125);
 if(bossTimer%cycle==74){waves.push_back({bossX()-8.f,(float)bossFloor(),-1,true});waves.push_back({bossX()+8.f,(float)bossFloor(),1,true});burst(bossX(),bossFloor(),1,12);sound(Sfx::Thud);shake=4;}
 if(std::abs(p.x-bossX())<19&&p.y>bossFloor()-36)injury(bossX());
 }
 for(auto&w:waves)if(w.alive){
 w.x+=w.dir*118*DT;if(w.x<bossX()-185||w.x>s.gate+5)w.alive=false;
 if(std::abs(p.x-w.x)<9&&p.y>w.y-10&&p.y-17<w.y){injury(w.x);w.alive=false;}}
 waves.erase(std::remove_if(waves.begin(),waves.end(),[](auto&w){return !w.alive;}),waves.end());
 if(screen==Screen::Play&&p.ground>=0&&p.x>=s.gate-16){
 if(gemsTaken()>=s.required&&(! (level==2&&bossHP>0))) {lightGate();return;}
 if(notice<1)signal(gemsTaken()<s.required?"НУЖНО ИСКР: "+std::to_string(s.required):"СНАЧАЛА РАЗБУДИ КОЛОКОЛ!",95);
 }
 for(auto&m:motes){++m.age;m.x+=m.vx*DT;m.y+=m.vy*DT;m.vy+=(m.type==0?70:220)*DT;}
 motes.erase(std::remove_if(motes.begin(),motes.end(),[](auto&m){return m.age>=m.life;}),motes.end());
 float ideal=std::clamp(p.x-W*.38f+p.face*16,0.f,float(s.length-W));cam+=(ideal-cam)*.063f;
}
}
