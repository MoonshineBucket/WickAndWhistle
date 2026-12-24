#include "scenery.hpp"
#include <cstring>
namespace wick {namespace {
const std::array<Color,256>& palette(){static const auto p=[](){std::array<Color,256>a{};a['#']=0x32283d;a['o']=0x784130;a['r']=0xb65938;a['a']=0xde793e;a['f']=0xf89950;a['y']=0xffc979;a['c']=0xffe6ac;a['w']=0xfff6d2;a['n']=0x192f3e;a['t']=0x227570;a['T']=0x48ae91;a['l']=0x8cddaa;a['b']=0x403853;a['p']=0x6a5271;a['v']=0xa087a0;a['V']=0xd4bac0;a['d']=0x7d514d;a['g']=0xbe8050;a['G']=0xe5a859;a['h']=0xfed681;a['s']=0xffc966;a['x']=0xeb6d58;a['m']=0x9b4959;a['u']=0x698c9b;a['U']=0xa6c8c0;return a;}();return p;}
void glyphmap(Ink&d,int x,int y,int anchor,int facing,int z,const char*const* rows,int n){
 const auto&pal=palette();for(int j=0;j<n;j++){auto*r=rows[j];int len=int(std::strlen(r));for(int i=0;i<len;){char key=r[i];int k=i;while(k<len&&r[k]==key)k++;if(key!='.'){int start=facing>0?anchor+i:-anchor-k+1;d.rect(x+start*z,y+j*z,(k-i)*z,z,pal[(unsigned char)key]);}i=k;}}
}
const char*const tail[]={
".....######","...##yyyfff#","..#yyffffaar#",".#yyffaaaaaar#",".#yffaaarroor#","#yffaarrooorr#","#yffaarr##or#","#yffaar#..##","#fffaaar#.","#ffaaaar#.","#ffaaarr#..","#affaaar#..",".#afaaar##.",".#rfaaaror#","..#rffaarao#","...#raaaaaar#","....#rraaaaor#",".....##rraoor#",".......#######"};
const char*const body[]={
"......##....##",".....#af#..#af#",".....#afy##ayy#",".....#aoayaaa#","....#tttttttt#","...#tTTlllTTtt#","..#ttTTTTtttttt##","...##tt###aaaaoo#","....#faayff###aar#","...#ffaaaff#wn#aa#","...#raafcyc#w##aay##","....#racycccccccccyn#","...##ocycccccccccyy#","..#a##oyyyycooooo##","...#nn####ccco##","..#tTTTTllllln#",".#ttTltTTTttt#",".#nTTgtTTTTTT#",".#nTgGgTTTTtt#",".#ngGhgttTTTtn#","..#gGGggnnnnn#","..#gGgggGGggg#","...#ggggg####","....#####"};
const char*const paws[]={"..###","#aaff#",".#fyc#","..##"};
const char*const shoe[]={"..####",".#oorr#","#orrrra#","########"};
const char*const snail[]={
"......#..#........",".....#h##h#.......","......#GG#........",".....#####...##.##","...##ttTTT#..#h#h#","..#tTTlllTT#.#w#ww#",".#tTlnnnlTT#.#w#ww#",".#tTlnttlTT##ggGGg#",".#ttTllTTTt#gGGGg#","..#ttTTttt#GGg###","...########g##",".##upppuppp#","..##########"};
const char*const scarab[]={
"........##....",".##....#hG#...",".#h####hG#....","..#GGgg##..##.","...#pVVpp##hc#","..#pVuuuu#hhG#",".#puuUTttu#wn#",".#uuUTtTttGwn#","#duuTTTTtGGGg#",".#gggggGGGGg#","..##gGGg###...","..#b#..#b#...."};
}
void wickSprite(Ink&d,int x,int feet,int face,int anim,bool air,bool climbing,bool held,int z){
 int phase=(anim/6)%4,bob=air?0:(phase==1||phase==3?1:0);int coreY=feet-(25+bob)*z;
 auto stamp=[&](int a,int yy,const char*const* s,int n){glyphmap(d,x,yy,a,face,z,s,n);};
 int sway=(anim/12)%3==0?1:0;
 stamp(-15-sway,coreY+(2+sway)*z,tail,19);
 int feetA=air?-5:(phase==1?-4:(phase==3?2:-2)), feetB=air?4:(phase==1?3:(phase==3?-4:3));
 stamp(feetA-2,feet-(air?7:4)*z,shoe,4);stamp(feetB-2,feet-(air?4:(climbing?6:4))*z,shoe,4);
 stamp(-6,coreY-2*z,body,24);
 if(held){stamp(4,coreY+5*z,paws,4);stamp(-5,coreY+6*z,paws,4);}
 else if(climbing){stamp(5,coreY+(phase<2?9:15)*z,paws,4);}
 else stamp(2+(air?4:phase==1?3:1),coreY+(air?12:16)*z,paws,4);
 // Enamel lamp badge and brass button on the messenger bag.
 int sx=x+(face>0?-4:3)*z;d.rect(sx,coreY+17*z,2*z,2*z,0xffd079);
}
void beetle(Ink&d,int x,int feet,int dir,int type,int t){
 int stride=(t/6)%2;if(type){glyphmap(d,x,feet-13-stride,-8,dir,1,snail,13);d.rect(x-6,feet-1,4,1,0x302a3d);d.rect(x+1+stride,feet-1,4,1,0x302a3d);}
 else{glyphmap(d,x,feet-12-stride,-7,dir,1,scarab,12);d.line(x-4,feet-3,x-5-stride,feet-1,0x302938);d.line(x+3,feet-3,x+4+stride,feet-1,0x302938);}
}
void boxInk(Ink&d,int x,int feet,bool pulse){
 int y=feet-14;x-=7;d.rect(x,y,15,14,0x3e3542);d.rect(x+1,y+1,13,12,0xaf6845);d.rect(x+2,y+2,11,10,0x8c533f);
 d.rect(x+3,y+3,9,1,0xc17b4f);d.line(x+4,y+5,x+9,y+5,0x704638);d.line(x+7,y+9,x+11,y+9,0xc17b4f);
 d.line(x+2,y+11,x+12,y+2,0x5b483d);d.line(x+2,y+10,x+12,y+1,0xf0bb72);d.line(x+2,y+11,x+12,y+2,0xd3985f);
 d.rect(x+1,y+1,13,1,0xffcf82);d.rect(x+1,y+1,1,11,0xdfa463);d.rect(x+1,y+12,13,1,0xc08b56);for(int xx:{x+1,x+12})for(int yy:{y+1,y+11}){d.rect(xx,yy,2,2,0x718181);d.dot(xx,yy,0xdcd5a4);}
 if(pulse)d.rect(x+6,y-5,3,1,0xffe4a8);
}
void sparkInk(Ink&d,int x,int y,int t){int phase=(t/7)%8,w=phase==0||phase==4?2:4;d.poly({{x,y-6},{x+w+1,y-2},{x+w,y+3},{x,y+6},{x-w,y+3},{x-w-1,y-2}},0x364753);
 d.poly({{x,y-5},{x+w,y-2},{x+w-1,y+2},{x,y+4},{x-w+1,y+2},{x-w,y-2}},0x66e6d0);d.poly({{x,y-4},{x+1,y-1},{x,y+4},{x-w+1,y}},0xb3ffd9);d.rect(x-1,y-3,2,3,0xfff4c7);if((t/8)%6==1){d.rect(x+5,y-7,1,3,0xfff1af);d.rect(x+4,y-6,3,1,0xfff1af);}}
void lampInk(Ink&d,int x,int floor,bool on,bool grand,int t){
 int ht=grand?48:31,y=floor-ht;d.rect(x-3,y+9,6,ht-10,0x3c3942);d.rect(x-2,y+10,2,ht-10,0xbd8653);
 d.rect(x-5,floor-3,10,3,0x75564f);d.rect(x-6,floor-1,12,2,0xedbe7a);
 d.rect(x-4,y+13,8,2,0xde9d56);int side=grand?9:6;d.poly({{x-side-2,y+2},{x,y-6},{x+side+2,y+2}},0x42424b);d.rect(x-1,y-7,2,4,0xffd18c);
 d.rect(x-side-2,y+2,side*2+5,2,0xf4be72);d.rect(x-side,y+4,side*2+1,10,0x474350);
 d.rect(x-side+2,y+4,side*2-3,8,on?0xffbe55:0x796c73);
 if(on){int b=(t/6)%3;d.ellipse(x,y+8,side-3,4,0xffdf7c);d.rect(x-1,y+5+b,3,5,0xfff5ba);for(int i=0;i<5;i++){int a=(t+i*19)%48;int xx=x-9+int(mixhash(i+33)%19);d.dot(xx+int(std::sin(a*.14f)*3),y+4-a/3,0xffdc83);}}
 d.rect(x-1,y+4,1,9,0x956b4c);d.rect(x-side-1,y+13,side*2+3,2,0x3a3944);d.rect(x-3,y+15,6,1,0xfece77);
 if(grand){d.line(x+1,y-7,x+2,y-17,0x73535b);d.poly({{x+3,y-17},{x+13,y-16},{x+10,y-13},{x+15,y-11},{x+3,y-11}},on?0x57b8a0:0xa95457);}
}
void bellInk(Ink&d,int x,int f,int hp,int flash,int clock){
 if(hp<=0){d.rect(x-15,f-3,30,3,0x59465a);d.ellipse(x,f-5,12,6,0xc49b63);d.rect(x-11,f-7,22,3,0xffce81);return;}
 int bob=int(std::sin(clock*.09f)*1.8f);int y=f-39+bob;bool charge=clock%125>=45&&clock%125<74;
 Color dark=flash?0x956b68:0x493b50, gold=flash?0xfff4ca:0xce914e,hi=flash?0xffffff:0xffdd85,mid=flash?0xffdab0:0xe9ad5b,sh=flash?0xf9b18a:0x986346;
 d.ellipse(x-9,f-3,7,3,dark);d.ellipse(x+9,f-3,7,3,dark);d.rect(x-10,y+30,4,8,dark);d.rect(x+7,y+30,4,8,dark);d.ellipse(x,y+28,5,7,sh);d.ellipse(x,y+28,3,5,hi);
 d.ellipse(x,y+3,5,5,dark);d.ellipse(x,y+3,3,3,gold);d.ellipse(x,y+3,1,1,dark);
 d.poly({{x-19,y+26},{x-13,y+19},{x-11,y+8},{x-7,y+4},{x+8,y+4},{x+12,y+8},{x+14,y+20},{x+20,y+26},{x+20,y+31},{x-19,y+31}},dark);
 d.poly({{x-17,y+26},{x-11,y+19},{x-9,y+9},{x-6,y+6},{x+7,y+6},{x+10,y+9},{x+12,y+20},{x+17,y+26}},gold);
 d.poly({{x-15,y+25},{x-9,y+19},{x-7,y+10},{x-3,y+7},{x-4,y+16},{x-8,y+24}},hi);d.poly({{x+5,y+7},{x+8,y+10},{x+11,y+21},{x+16,y+25},{x+9,y+25}},sh);
 d.rect(x-16,y+26,34,4,mid);d.rect(x-16,y+26,34,1,hi);d.rect(x-10,y+17,21,5,dark);d.rect(x-7,y+18,5,2,charge?0xff8e64:0x89e2cd);d.rect(x+4,y+18,5,2,charge?0xff8e64:0x89e2cd);
 d.rect(x-3,y+8,7,1,sh);for(int i=0;i<hp;i++){d.dot(x-3+i*3,y+11,0xfff2ae);d.dot(x-3+i*3,y+12,0x8e6651);}
 if(charge){int a=clock%5;d.line(x-24-a,y+11,x-21-a,y+8,0xffd873);d.line(x+21+a,y+8,x+24+a,y+11,0xffd873);}
}
}

