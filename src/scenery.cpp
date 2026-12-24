#include "scenery.hpp"
namespace wick { namespace {
int rad(int seed,int n){return int(mixhash((uint32_t)seed)%n);}
void mountain(Ink&d,float camera,int base,int amp,int step,int seed,Color dark,Color light){
 int left=int(camera);int idx=left/step-2;for(int j=idx;j<=idx+W/step+5;j++){int x=j*step-left;
 int t=base-amp/3-rad(j*71+seed,amp),t2=base-amp/3-rad((j+1)*71+seed,amp);
 d.poly({{x,t},{x+step,t2},{x+step,base+8},{x,base+8}},dark);
 if(t<t2){int k=step/3;d.poly({{x,t},{x+k,t+(t2-t)/3},{x+k+6,t+(t2-t)/3+13},{x+k-8,t+(t2-t)/2+11},{x+10,t+9}},light);}
 }}
void cloud(Ink&d,int x,int y,int u,int type){
 Color shadow=type==0?0xaaceda:(type==1?0x585278:0xca859b);Color mid=type==0?0xe2eddf:(type==1?0x73718d:0xfab69e);Color top=type==0?0xfff8db:(type==1?0x9990a5:0xffe6bc);
 d.ellipse(x,y+3*u,19*u,4*u,shadow);d.ellipse(x-9*u,y+1*u,9*u,4*u,mid);d.ellipse(x+2*u,y-2*u,9*u,7*u,mid);d.ellipse(x+12*u,y,7*u,4*u,mid);d.ellipse(x+1*u,y-4*u,6*u,5*u,top);d.rect(x-12*u,y-u,6*u,u,top);d.rect(x+11*u,y-2*u,5*u,u,top);d.rect(x-22*u,y+3*u,9*u,u,mid);d.rect(x+13*u,y+3*u,11*u,u,shadow);
}
void fir(Ink&d,int x,int y,int size,Color c,Color hl){
 d.rect(x-1,y-size,3,size,c);for(int a=0;a<3;a++){int h=size*(6-a)/8,w=size*(4-a)/10,top=y-size+a*size/5;
 d.poly({{x,top},{x+w,top+h},{x+1,top+h-2},{x-w,top+h}},c);d.poly({{x,top},{x-1,top+h/2},{x-w+2,top+h-2}},hl);}
}
void mill(Ink&d,int x,int y,int t){
 d.poly({{x-8,y},{x-6,y-30},{x-1,y-38},{x+5,y-30},{x+9,y}},0x759a8a);
 d.poly({{x-8,y-29},{x-1,y-39},{x+7,y-29}},0x5d8982);d.rect(x-2,y-14,4,10,0x598480);
 for(int n=0;n<4;n++){float a=t*.008f+n*1.570796f;int cx=x-1,cy=y-29;
 int xx=int(std::cos(a)*22),yy=int(std::sin(a)*22),ox=int(-std::sin(a)*5),oy=int(std::cos(a)*5);
 d.line(cx,cy,cx+xx,cy+yy,0x688d85);d.poly({{cx+xx/3,cy+yy/3},{cx+xx,cy+yy},{cx+xx+ox,cy+yy+oy},{cx+xx/3+ox,cy+yy/3+oy}},0xf6d9a1);}
 d.rect(x-3,y-31,5,5,0xb28972);
}
void building(Ink&d,int x,int y,int w,int kind,int seed, bool sunset){
 Color bg=sunset?0x795b77:0x365370,trim=sunset?0x5b455f:0x253851,dim=sunset?0x916a77:0x445d77,gl=sunset?0xffcf96:0xefbb78;
 d.rect(x,y,w,H-y,bg);d.rect(x,y,w,3,trim);d.rect(x+3,y+3,w-6,1,dim);if(kind==1){d.rect(x+5,y-10,w/2,10,bg);d.rect(x+3,y-13,w/2+4,3,trim);}
 for(int a=6;a<w-5;a+=12)for(int b=y+9;b<H;b+=21){
 int r=rad(a*31+b*45+seed,8);d.rect(x+a-1,b-1,7,12,trim);d.rect(x+a,b,5,9,r<3?gl:(sunset?0x947d88:0x4c6a83));d.rect(x+a+2,b,1,9,trim);d.rect(x+a,b+4,5,1,trim);}
}
void facade(Ink&d,int x,int y,int w,int seed,bool sunset){
 Color base=sunset?0x805976:0x51637a,edge=sunset?0x654661:0x3d4d67,light=sunset?0x9e7483:0x657387;
 if(x+w<0||x>W)return;
 d.rect(x,y,w,H-y,base);d.rect(x-2,y-3,w+4,4,edge);d.rect(x-1,y+1,w+2,2,light);d.rect(x+7,y-8,w/4,5,edge);
 for(int j=0;j<20;j++){int yy=y+j*10+5;if(yy>=H)break;for(int k=0;k<w;k+=20){int xx=x+k+(j%2)*9;int ww=std::min(x+w-xx,14);if(ww<=0)continue;int z=rad(j*717+k+seed,6);if(z<3){d.rect(xx,yy,ww,1,edge);d.rect(xx,yy-3,1,3,edge);if(z==0)d.rect(xx+2,yy-5,std::max(1,ww-3),1,light);}}}
 for(int a=x+12;a<x+w-15;a+=30)for(int j=y+12;j<H;j+=35){
 bool lit=rad(a-x+j-y+seed,5)<=2;d.rect(a,j+3,13,16,edge);d.ellipse(a+6,j+3,6,5,edge);
 d.rect(a+2,j+4,9,13,lit?0xde9d66:0x34445e);d.ellipse(a+6,j+4,4,3,lit?0xffc777:0x34445e);
 if(lit){d.rect(a+3,j+4,2,12,0xffd793);d.rect(a+8,j+7,2,9,0xc28361);}d.rect(a+6,j+2,1,15,edge);d.rect(a+1,j+8,11,2,edge);d.rect(a-2,j+18,17,2,light);d.rect(a-2,j+20,17,1,edge);
 }}
void belfry(Ink&d,int x,int base,int h,Color a,Color sh,Color hi){
 int y=base-h;
 d.rect(x-10,y+13,21,h-13,a);d.rect(x+5,y+13,6,h-13,sh);d.rect(x-12,y+10,25,4,sh);
 d.poly({{x-15,y+9},{x,y-9},{x+15,y+9}},sh);d.poly({{x-13,y+8},{x,y-7},{x-2,y+8}},hi);d.rect(x,y-16,1,10,sh);
 d.rect(x-6,y+22,5,11,sh);d.rect(x+1,y+22,5,11,sh);d.ellipse(x,y+49,5,5,hi);d.line(x,y+45,x,y+49,sh);d.line(x,y+49,x+3,y+50,sh);d.rect(x-12,y+37,25,2,sh);
}
} // namespace
void scenery(Ink&d,int stage,float scroll,int t){
 Color sky0[]={0x427fc0,0x252948,0x765084},sky1[]={0xf7e5b3,0xba9298,0xffc08e};
 for(int y=0;y<H;y++){int f=std::min(255,y*255/172);f=(f/7)*7;d.rect(0,y,W,1,blend(sky0[stage],sky1[stage],f));}
 if(stage){for(int i=0;i<60;i++){int x=(rad(i*43+3,600)-int(scroll*.06f))%430;if(x<0)x+=430;int y=rad(i*19+51,86);Color c=rad(i*2,4)==1?0xd4bac0:0xa598af;d.dot(x,y,c);if((t/19+i)%23==1){d.rect(x-1,y,3,1,c);d.rect(x,y-1,1,3,c);}}}
 int sunX=stage==0?W-70-int(scroll*.025f):(stage==1?W-72-int(scroll*.035f):W-102-int(scroll*.035f));
 int sunY=stage==0?43:(stage==1?36:55);
 if(stage==1){d.ellipse(sunX,sunY,15,15,0xc2b0b6);d.ellipse(sunX,sunY-1,12,12,0xffe6b7);d.ellipse(sunX-5,sunY-4,9,10,0x66628a);}
 else {d.ellipse(sunX,sunY,stage?21:15,stage?21:15,stage?0xed9c83:0xd9e4c9);d.ellipse(sunX,sunY,stage?16:12,stage?16:12,stage?0xffe9ad:0xffebad);if(stage)d.rect(sunX-17,sunY+7,35,2,0xf4ac91);}
 for(int i=-1;i<6;i++){int x=i*109+22+rad(i*211+8,32)-int(scroll*.12f)+int((t/27)%4200);x%=545;if(x< -42)x+=545;if(x<W+44)cloud(d,x,25+rad(i+53,48),rad(i+8,7)==4?2:1,stage);}
 if(stage==0){
 mountain(d,scroll*.17f,135,58,56,8,0x93bac5,0xbacdc1);mountain(d,scroll*.28f,151,47,45,97,0x78a9ad,0x91b6b1);
 for(int j=-1;j<12;j++){int x=j*75-int(scroll*.32f)%75;fir(d,x+7,153,23+rad(j+(int(scroll*.32f)/75),16),0x6a9c9b,0x80afa1);}
 mill(d,174-int(scroll*.24f)%500,141,t);mill(d,440-int(scroll*.24f)%560,137,t+100);
 for(int i=-2;i<15;i++){int wx=int(scroll*.43f)/41+i;int x=wx*41-int(scroll*.43f);int y=157-rad(wx*13,12);d.ellipse(x,y,34,14,0x669a89);d.ellipse(x-4,y-4,23,10,0x80ac88);d.rect(x-27,y+2,53,36,0x669a89);}
 d.rect(0,161,W,H-161,0x508479);for(int i=-1;i<12;i++){int wx=int(scroll*.6f)/49+i;int x=wx*49-int(scroll*.6f);fir(d,x,177,25+rad(wx+19,22),0x477f73,0x599780);}
 d.rect(0,181,W,45,0x549799);
 for(int i=0;i<35;i++){int x=(i*67+13+t/6-int(scroll*.75f))%410;if(x<0)x+=410;d.rect(x,184+rad(i+4,38),4+rad(i*5,12),1,i%3?0x7db2a4:0xa7c8ae);}
 }else{
 if(stage==2)mountain(d,scroll*.16f,128,56,52,10,0xbb8396,0xd3989e);
 int far=int(scroll*.21f);for(int j=far/33-2;j<far/33+16;j++){int x=j*33-far;int y=94-rad(j+37,28);
 d.rect(x,y,32,89,stage==1?0x69667f:0xb18092);d.poly({{x-2,y},{x+14,y-10},{x+34,y}},stage==1?0x575973:0x9c6f88);}
 int mid=int(scroll*.34f);for(int j=mid/48-1;j<mid/48+12;j++){int x=j*48-mid;int y=104-rad(j+31,31);building(d,x,y,44,j%3,j*17,stage==2);if(stage==2&&j%3==1)belfry(d,x+22,153,73+rad(j*56,15),0x916780,0x75516d,0xb38a89);}
 int near=int(scroll*.54f);
 for(int j=near/103-2;j<near/103+7;j++){int x=j*103-near;int y=102-rad(j*39+12,22)+(stage==2?23:0);facade(d,x,y,82+rad(j*17+2,14),j*111,stage==2);}
 if(stage==2){int xx=73-int(scroll*.31f)%590;belfry(d,xx,177,118,0xad8183,0x865f75,0xd89a87);}
 // strings of lamps between the chimneys
 for(int j=-1;j<8;j++){int unit=int(scroll*.58f)/86+j;int x=unit*86-int(scroll*.58f);int y=84+rad(unit+7,10);int y2=84+rad(unit+8,10);
 d.line(x,y,x+42,(y+y2)/2+8,0x45495f);d.line(x+42,(y+y2)/2+8,x+86,y2,0x45495f);
 for(int k=1;k<=3;k++){int xx=x+k*21,yy=k==2?(y+y2)/2+8:(k==1?(3*y+y2)/4+4:(y+3*y2)/4+4);d.rect(xx,yy,1,3,0x45495f);d.rect(xx-1,yy+3,3,2,(k+unit)%3?0xffcb86:0xd5a3a2);}}
 }
}
void platformInk(Ink&d,const Platform&r,int cam,int stage,int t){
 int x=r.x-cam,y=r.y,w=r.w;if(x+w<0||x>W)return;
 if(r.solid&&r.kind==Surface::Earth){
 d.rect(x,y,w,H-y,0x663c43);
 int start=std::max(0,(-x-24)/14),end=std::min(w/14+2,(W-x+26)/14+1);
 for(int c=start;c<end;c++)for(int row=0;row<8;row++){
 int sx=std::min(x+w-1,x+c*14),sy=y+7+row*13,seed=(c+r.x)*81+row*196;int xx=sx+rad(seed,4);if(sy>H||xx>=x+w-3)continue;
 int rw=std::min(10+rad(seed+1,5),x+w-1-xx),rh=8+rad(seed+2,5);
 Color mid=std::array<Color,5>{0x98513d,0xb36342,0x975346,0x864446,0xb8734e}[rad(seed+3,5)];
 d.poly({{xx,sy+3},{xx+3,sy},{xx+rw-3,sy+1},{xx+rw,sy+5},{xx+rw-2,sy+rh-2},{xx+4,sy+rh}},mid);
 d.line(xx+1,sy+3,xx+4,sy+1,0xd58a53);d.line(xx+4,sy+1,xx+rw-4,sy+2,0xbc7650);d.line(xx+4,sy+rh,xx+rw-2,sy+rh-2,0x744147);
 if(rad(seed+4,4)==0){d.rect(xx+5,sy+4,3,1,0xd79668);d.dot(xx+9,sy+7,0x754148);}
 }
 d.rect(x,y,w,7,0x36694b);d.rect(x,y,w,2,0xc5d75b);d.rect(x,y+2,w,3,0x8dbf53);
 for(int c=start;c<end;c++){int xx=x+c*14,seed=c+r.x;int v=std::min(w-14*c,7+rad(seed,6));if(v<=0)continue;
 d.poly({{xx,y+4},{xx+v,y+4},{xx+v-2,y+7},{xx+v/2,y+6},{xx+3,y+10}},0x59974f);
 if(rad(seed+5,3)!=1){d.line(xx+2,y,xx,y-3,0xa0c859);d.line(xx+3,y,xx+4,y-5,0xe0df69);}
 if(rad(seed+13,7)==0){d.line(xx+8,y,xx+7,y-6,0x3e8752);d.rect(xx+5,y-8,4,3,0xffda73);d.dot(xx+7,y-7,0xf18956);}}
 // Wildflower clusters and wind-bent grass make each ridge readable against the distant hills.
 for(int c=start;c<end;c++){int xx=x+c*14,seed=int(r.x)+c*29;if(xx+9>=x+w||rad(seed+37,8)>2)continue;
 int z=rad(seed+41,5);d.line(xx+6,y-1,xx+4,y-6-z,0x538054);d.line(xx+6,y-1,xx+9,y-4,0x709247);
 if(z<2){d.rect(xx+2,y-8-z,2,2,0xffd69a);d.rect(xx+5,y-8-z,2,2,0xffcb98);d.rect(xx+4,y-9-z,1,1,0xfff0ae);d.dot(xx+4,y-7-z,0xf39757);}
 else if(z==2){d.ellipse(xx+4,y-6,3,2,0xd97559);d.rect(xx+3,y-5,2,4,0xffce81);d.dot(xx+3,y-7,0xffecb2);}
 else{d.line(xx+5,y-1,xx+4,y-6,0xc0cf5f);d.line(xx+6,y-1,xx+8,y-7,0xaec657);}}
 // Break the silhouette with a few shale outcrops; collision still follows the grass lip.
 for(int j=0;j<5;j++){int yy=y+11+j*11;if(yy>H)break;int rj=rad(r.x+j,4);
 d.poly({{x,yy},{x-2-rj,yy+3},{x-1-rj,yy+8},{x+1,yy+9},{x+3,yy+3}},0x9a6147);
 d.line(x,yy+1,x-1-rj,yy+3,0xda965c);
 d.poly({{x+w-2,yy+4},{x+w+2+rj,yy+6},{x+w+rj,yy+11},{x+w-2,yy+12}},0x794847);}
 }else if(r.solid){
 Color bg=stage==1?0x59465a:0x624967,hi=stage==1?0x93685f:0xa17573,md=stage==1?0x785561:0x886575,dk=stage==1?0x40394d:0x4c3956;
 d.rect(x,y,w,H-y,bg);
 for(int row=0;row<9;row++){int yy=y+9+row*10,offset=(row%2)*9;for(int c=std::max(-1,(-x-30)/19);c<std::min(w/19+2,(W-x+35)/19);c++){
 int xx=x+c*19-offset;int x1=std::max(x+1,xx),x2=std::min(x+w-1,xx+17);if(x2<=x1||yy>=H)continue;int seed=r.x+row*810+c*17;
 d.rect(x1,yy,x2-x1,8,rad(seed,5)?md:hi);d.rect(x1+1,yy,std::max(1,x2-x1-3),1,hi);d.rect(x1,yy+7,x2-x1,1,dk);
 if(rad(seed+8,4)==0){d.rect(x1+2,yy+3,4,1,bg);d.dot(x1+3,yy+4,dk);}}}
 d.rect(x-1,y,w+2,3,0xf6bd82);d.rect(x-1,y+3,w+2,3,0x8d636a);d.rect(x+1,y+6,w-2,2,dk);
 for(int j=std::max(0,(-x-8)/18);j<std::min(w/18+1,(W-x+18)/18);j++)d.rect(x+j*18,y,1,4,0x92696b);
 }else if(r.kind==Surface::Beam){
 d.rect(x-1,y,w+2,6,0x593b3c);d.rect(x,y,w,4,0xbf8656);d.rect(x,y,w,1,0xf4c580);d.line(x+4,y+6,x+11,y+13,0x784c42);d.line(x+w-5,y+6,x+w-12,y+13,0x784c42);
 for(int j=2;j<w;j+=10){d.rect(x+j,y,2,5,0x805543);d.dot(x+j+3,y+2,0xf7ce86); }d.rect(x+11,y+6,3,10,0x805543);d.rect(x+w-14,y+6,3,10,0x805543);
 }else{
 // one-way fire escape: walk line is the grating, railing is deliberately low-contrast
 for(int j=1;j<w;j+=8){d.rect(x+j,y-11,1,11,0x445064);if(j%24==1)d.rect(x+j,y-12,2,12,0x61596b);}
 d.rect(x-1,y-12,w+2,2,0x596071);d.rect(x-2,y,w+4,2,0xe3aa81);d.rect(x-1,y+2,w+2,4,0x344151);d.rect(x,y+3,w,1,0x829397);
 for(int j=3;j+12<w;j+=29){d.line(x+j,y+6,x+j+8,y+13,0x394857);d.line(x+j+8,y+13,x+j+17,y+6,0x394857);d.dot(x+j,y+3,0xe9bc89);}
 }
 (void)t;
}
void ladderInk(Ink&d,const Ladder&l,int cam){int x=l.x-cam;d.rect(x-6,l.top,2,l.bottom-l.top,0x283a4b);d.rect(x+4,l.top,2,l.bottom-l.top,0x283a4b);for(int y=l.bottom-2;y>=l.top;y-=7){d.rect(x-6,y,12,2,0x263344);d.rect(x-5,y,11,1,0xb39284);}d.rect(x-6,l.top,1,l.bottom-l.top,0xa79c97);d.rect(x+5,l.top,1,l.bottom-l.top,0x94838b);}
}

