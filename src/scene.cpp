#include "scenery.hpp"
#include "pickup_hud.hpp"
namespace wick {namespace {
const std::string stages[3]={"МЕДОВЫЙ ЯР","ЛУННЫЕ БАЛКОНЫ","ЧАСОВАЯ БАШНЯ"};
std::string badge(const std::string& n){return n.size()>6?".."+n.substr(n.size()-4):n;}
constexpr Color ink=0x252c43,deep=0x182338,cream=0xffe6ac,amber=0xf5b95e,cyan=0x8ddbbe,muted=0xb3b6b9;
void panel(Ink&d,int x,int y,int w,int h,Color edge=0xb18a61,Color fill=ink){
 d.rect(x+2,y+2,w,h,0x26303c);d.rect(x+2,y,w-4,h,edge);d.rect(x,y+2,w,h-4,edge);d.rect(x+2,y+1,w-4,h-2,fill);d.rect(x+1,y+2,w-2,h-4,fill);
}
void key(Ink&d,int x,int y,const std::string&k){int w=textW(k)+6;d.rect(x,y,w,11,0x78858e);d.rect(x,y,w,9,0xcac5ad);d.rect(x+1,y+1,w-2,7,0xf9dfaa);text(d,x+3,y+1,k,ink);}
void heart(Ink&d,int x,int y,bool on){constexpr int rows[]={0x36,0x7f,0x7f,0x7f,0x3e,0x1c,8};for(int j=0;j<7;j++)for(int i=0;i<7;i++)if(rows[j]&(64>>i))d.dot(x+i,y+j,on?(j<4?0xf38164:0xc65959):0x555264);if(on){d.rect(x+1,y+1,2,1,0xffdb9c);d.dot(x+5,y+1,0xffb779);}}
void twig(Ink&d,int x,int y,int side){for(int i=0;i<4;i++){d.line(x,y,x+i*4*side,y-5-i,0x88755b);d.rect(x+i*4*side-1,y-7-i,3,2,i%2?0xa9cb8b:0x79a783);}}
void crest(Ink&d,int x,int y){d.line(x-25,y,x-9,y,0xb99868);d.line(x+9,y,x+25,y,0xb99868);d.poly({{x,y-3},{x+4,y},{x,y+3},{x-4,y}},amber);d.dot(x,y,cream);}
void ui(Ink&d,const Game&g){
 drawPickupHUD(d,pickupHUD(static_cast<uint64_t>(g.gemsTaken()),g.s.required,badge(g.ordinal)),g.p.hp);
 int w=83;panel(d,W-w-7,6,w,17,0x8d7a69);text(d,W-w-1,11,"ПУТЬ",muted);int x=W-w+28;d.rect(x,13,39,2,0x555469);int k=std::clamp(int(38*g.p.x/g.s.gate),0,38);d.rect(x,13,k,2,0xe3aa66);for(size_t i=0;i<g.s.checks.size();++i){int u=x+38*g.s.checks[i]/g.s.gate;d.dot(u,12,int(i)<=g.checkpoint?cyan:0x9c8170);}d.rect(x+k-1,11,3,5,0xffe1a3);d.rect(W-14,10,1,8,amber);d.rect(W-13,10,3,2,cyan);
 if(g.bossTimer>0&&g.bossHP>0&&g.level==2&&g.p.x>g.bossX()-170){
 panel(d,144,26,112,13,0x80707a);text(d,148,29,"ГУЛКИЙ КОЛОКОЛ",cream);for(int i=0;i<3;i++)d.rect(232+i*6,30,4,5,i<g.bossHP?0xfaa767:0x675463);}
}
void world(Ink&d,const Game&g){
 int cam=int(std::round(g.cam));if(g.shake>0)cam+=((g.tick/2)%2?1:-1)*std::min(2,g.shake/3);
 int t=g.tick;scenery(d,g.level,cam+g.s.sceneryShift,t);
 // A sparse seed-dependent float of pollen, fireflies or falling brass dust; parallax only.
 for(int i=0;i<10;i++){unsigned u=mixhash(unsigned(g.s.sceneryShift)+i*937u);int xx=(int(u%700)+W*8+(t%(W*8))/((i&1)?3:5)-cam/4)%(W+40);if(xx<0)xx+=W+40;
  int yy=35+int((u>>12)%113)+int(std::sin(t*.022+i*2.7)*3);if(g.level==1&&(t/13+i)%5<2)continue;
  Color c=g.level==0?0xffdfa1:g.level==1?0x9cddd0:0xf4c286;d.dot(xx-10,yy,c);if(g.level==0&&i%3==0)d.dot(xx-9,yy-1,0xffedc4);}
 // A route sign is part of the world, not a blocking tutorial.
 int sx=40-cam,sy=int(g.floorAt(40));d.rect(sx-1,sy-17,3,17,0x775951);d.poly({{sx-7,sy-21},{sx+7,sy-21},{sx+11,sy-18},{sx+7,sy-15},{sx-7,sy-15}},0xa96e47);d.line(sx-5,sy-20,sx+6,sy-20,0xffc882);d.line(sx-3,sy-18,sx+6,sy-18,0xf1d598);
 for(auto&p:g.s.plats)if(p.solid)platformInk(d,p,cam,g.level,t);for(auto&l:g.s.ladders)ladderInk(d,l,cam);for(auto&p:g.s.plats)if(!p.solid)platformInk(d,p,cam,g.level,t);
 for(int a=0;a<int(g.s.checks.size());a++){const int x=g.s.checks[a]-cam;if(x>-20&&x<W+20)lampInk(d,x,int(g.floorAt(g.s.checks[a])),a<=g.checkpoint,false,t);}
 lampInk(d,g.s.gate-cam,int(g.floorAt(g.s.gate)),g.gemsTaken()>=g.s.required&&!(g.level==2&&g.bossHP>0),true,t);
 for(auto&a:g.s.gems)if(!a.taken&&std::abs(a.x-cam-W*.5f)<W*.5f+8)sparkInk(d,int(a.x)-cam,int(a.y+std::sin((t+a.x)*.055f)*2),t+int(a.x));
 for(auto&e:g.s.enemies)if(e.alive&&e.x-cam>=-14&&e.x-cam<W+14)beetle(d,int(e.x)-cam,int(e.y),e.dir,e.type,t+int(e.lo));
 if(g.level==2)bellInk(d,int(g.bossX())-cam,g.bossFloor(),g.bossHP,g.bossFlash,g.bossTimer);
 for(auto&w:g.waves)if(w.alive){int xx=int(w.x)-cam,yy=int(w.y);d.poly({{xx-8,yy-1},{xx-4,yy-4},{xx-1,yy-11},{xx+2,yy-6},{xx+6,yy-8},{xx+7,yy}},0xed9560);d.rect(xx-3,yy-4,5,3,0xffe9ad);}
 for(auto&b:g.s.boxes)if((b.mode==0||b.mode==1)&&b.x-cam>-12&&b.x-cam<W+12)boxInk(d,int(b.x)-cam,int(b.y));
 if(g.p.inv<=0||g.p.inv>51||(g.tick/5)%2==0){
 int an=g.p.climbing?t:(std::abs(g.p.vx)>6?t:0);wickSprite(d,int(g.p.x)-cam,int(g.p.y),g.p.face,an,g.p.ground<0&&!g.p.climbing,g.p.climbing,g.p.carry>=0);
 if(g.p.carry>=0)boxInk(d,int(g.p.x)-cam,int(g.p.y)-25);}
 for(auto&p:g.motes){Color v=p.type==0?(p.age%4?0xadedc1:0xffe5a0):(p.type==1?0xe7a563:(p.type==2?0xf59377:0xdfbe8a));int size=p.life-p.age>9?2:1;d.rect(int(p.x)-cam,int(p.y),size,size,v);}
 ui(d,g);
 if(g.banner>0){int yy=g.banner>111?H-6-(126-g.banner):H-21;if(g.banner<15)yy+=15-g.banner;auto a="ЭТАП "+badge(g.ordinal)+" / "+stages[g.level];int w=textW(a)+20;panel(d,(W-w)/2,yy,w,16,amber);center(d,W/2,yy+4,a,cream);}
 else if(g.notice>0){int w=std::min(W-12,textW(g.message)+14);panel(d,(W-w)/2,H-19,w,13,0x91786a);center(d,W/2,H-16,g.message,cream);}
 else if(g.level==0&&g.p.x<205){std::string a="A D  ХОД     SPACE  ПРЫЖОК     X  ЯЩИК";int w=textW(a)+14;panel(d,(W-w)/2,H-17,w,13,0x8c816b);center(d,W/2,H-14,a,cream);}
 else if(g.level==1&&g.p.x<195){std::string a="ЛЕСТНИЦА  W / S";int w=textW(a)+14;panel(d,(W-w)/2,H-17,w,13,0x8c816b);center(d,W/2,H-14,a,cream);}
}
void medallion(Ink&d,int x,int y,int r){d.ellipse(x,y,r+3,r+3,0x242b3d);d.ellipse(x,y,r+1,r+1,0xe7b571);d.ellipse(x,y,r-1,r-1,0x84645a);d.ellipse(x,y,r-3,r-3,0x243b4c);d.ellipse(x-2,y,r-6,r-6,0x32565b);for(int i=0;i<18;i++){float a=i*.349066;d.dot(x+int((r-5)*std::cos(a)),y+int((r-5)*std::sin(a)),0xbd9d6d);}}
void title(Ink&d,const Game&g){
 scenery(d,0,float(50+g.frame/15%3000),g.frame);d.shade(0x424d59,34);
 // Framed travelling-poster on a platform; the badges and skyline remain pixel art at any window size.
 d.rect(0,0,W,4,0x263045);d.rect(0,4,W,1,amber);d.rect(0,H-4,W,4,ink);d.rect(0,H-5,W,1,amber);
 panel(d,12,17,376,188,0x915e52,0x203040);d.outline(16,21,368,180,0x9f8465);d.outline(18,23,364,176,0x415957);
 for(int i=0;i<4;i++){int x=i%2?376:22,y=i/2?194:27;d.rect(x-1,y-1,3,3,amber);}
 text(d,31,34,"ПОЧТОВАЯ АРКАДА",cyan);d.line(31,46,213,46,0x63706b);
 text(d,28,54,"WICK",cream,5,true);text(d,164,62,"&",amber,3,true);text(d,30,100,"WHISTLE",amber,4,true);
 text(d,32,140,"ПОСЛЕДНИЙ ФОНАРЬ",cream,1);d.rect(31,152,183,1,0x746d67);
 text(d,32,160,"БЕСКОНЕЧНЫЙ ПОЧТОВЫЙ ТРАКТ",muted);
 medallion(d,294,94,52);wickSprite(d,305,128,1,g.frame/4,false,false,false,3);
 twig(d,257,142,-1);twig(d,333,142,1);center(d,295,150,"ПОЧТАЛЬОН ФИТИЛЬ",cyan);
 panel(d,29,177,185,17,(g.frame/32)%2?0xefc678:0xca975e,0x315e5c);center(d,121,182,g.hasSave?("ENTER   ЭТАП "+badge(g.ordinal)):"ENTER   В ПУТЬ",cream);
 if(g.hasSave){center(d,295,176,g.menu?"ЕЩЁ РАЗ N":"N   НОВЫЙ МАРШРУТ",g.menu?amber:cream);center(d,295,186,g.menu?"СБРОСИТЬ ПРОГРЕСС?":"ПРОГРЕСС СОХРАНЁН",muted);}else{center(d,295,176,"A / D   ХОД",cream);center(d,295,186,"SPACE   ПРЫЖОК",cream);}
}
void modal(Ink&d,const Game&g){
 d.shade(0x192238,175);int w=276,h=136,x=(W-w)/2,y=(H-h)/2;if(g.screen==Screen::Pause){h=154;y=(H-h)/2;}
 panel(d,x,y,w,h,amber,0x243344);d.outline(x+4,y+4,w-8,h-8,0x736b65);crest(d,W/2,y+15);
 if(g.screen==Screen::Pause){center(d,W/2,y+25,"ПРИВАЛ",cream,2,true);center(d,W/2,y+49,"A / D  ИЛИ  СТРЕЛКИ   ХОД",muted);center(d,W/2,y+62,"SPACE / Z   ПРЫЖОК    X   ЯЩИК",cream);center(d,W/2,y+75,"W / S   ЛЕСТНИЦА    R   К ФОНАРЮ",cream);center(d,W/2,y+88,"F11   ВЕСЬ ЭКРАН    M   ЗВУК",cream);center(d,W/2,y+103,g.mute?"ЗВУК: ВЫКЛ":"ЗВУК: ВКЛ",cyan);center(d,W/2,y+115,"КОД: "+std::to_string(g.seed),muted);center(d,W/2,y+133,"ENTER / ESC   ПРОДОЛЖИТЬ",amber);}
 else if(g.screen==Screen::Over){center(d,W/2,y+27,"ОГОНЁК ПОГАС",cream,2,true);center(d,W/2,y+65,"ИСКРЫ ОСТАЛИСЬ В СУМКЕ.",cyan);center(d,W/2,y+80,"ПЕРЕДОХНИ И ПОПРОБУЙ СНОВА.",muted);center(d,W/2,y+108,"ENTER   К ФОНАРЮ",amber);}
 else if(g.screen==Screen::Post){center(d,W/2,y+28,"ФОНАРЬ ЗАЖЖЁН!",cream,2,true);center(d,W/2,y+58,stages[g.level]+"  /  ПОЧТА ДОСТАВЛЕНА",cyan);center(d,W/2,y+77,"СОБРАНО ИСКР: "+std::to_string(g.lastBase)+" / "+std::to_string(g.s.gems.size()),cream);center(d,W/2,y+91,"СЛЕДУЮЩИЙ МАРШРУТ: "+badge(nextOrdinal(g.ordinal)),muted);center(d,W/2,y+108,"ENTER   ДАЛЬШЕ",amber);}
}
}
void drawPickupHUD(Ink&d,const PickupHUD&h,int hp){
 panel(d,h.x,6,h.panelW,17,0xab8766);
 heart(d,13,11,hp>0);heart(d,23,11,hp>1);heart(d,33,11,hp>2);
 d.rect(45,9,1,11,0x5e5863);sparkInk(d,55,14,0);
 text(d,h.countX,h.y,h.number,h.reached?0xffca8b:cream);
 text(d,h.goalX,h.y,h.goal,h.reached?cyan:muted);
 d.rect(h.divider,9,1,11,0x5e5863);text(d,h.stageX,h.y,h.stage,cyan);
}
void render(Ink&d,const Game&g){if(g.screen==Screen::Title){title(d,g);return;}world(d,g);if(g.screen!=Screen::Play)modal(d,g);}
}
