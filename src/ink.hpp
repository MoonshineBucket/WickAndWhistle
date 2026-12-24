#pragma once
#include "game.hpp"
#include <fstream>
#include <initializer_list>
#include <string_view>
#include <utility>
namespace wick {
using Color=uint32_t;
using Pt=std::pair<int,int>;
inline Color pack(Color c){return 0xff000000u|((c&255)<<16)|(c&0xff00)|((c>>16)&255);}
inline Color blend(Color a,Color b,int t){t=std::clamp(t,0,255);int u=255-t;return ((((a>>16)*u+(b>>16)*t)/255)<<16)|(((((a>>8)&255)*u+((b>>8)&255)*t)/255)<<8)|(((a&255)*u+(b&255)*t)/255);}
struct Ink{
 std::array<uint32_t,W*H> px{};
 void dot(int x,int y,Color c){if(unsigned(x)<W&&unsigned(y)<H)px[y*W+x]=pack(c);}
 void rect(int x,int y,int w,int h,Color c){int a=std::max(0,x),b=std::min(W,x+w),t=std::max(0,y),d=std::min(H,y+h);if(a>=b||t>=d)return;uint32_t z=pack(c);for(int i=t;i<d;i++)std::fill_n(px.begin()+i*W+a,b-a,z);}
 void line(int x,int y,int X,int Y,Color c){int dx=std::abs(X-x),sx=x<X?1:-1,dy=-std::abs(Y-y),sy=y<Y?1:-1,e=dx+dy;for(;;){dot(x,y,c);if(x==X&&y==Y)break;int e2=e*2;if(e2>=dy){e+=dy;x+=sx;}if(e2<=dx){e+=dx;y+=sy;}}}
 void ellipse(int x,int y,int rx,int ry,Color c){if(rx<=0||ry<=0){dot(x,y,c);return;}for(int k=std::max(-ry,-y);k<=std::min(ry,H-1-y);k++){int v=int(rx*std::sqrt(std::max(0.f,1.f-float(k*k)/(ry*ry))));rect(x-v,y+k,2*v+1,1,c);}}
 void poly(std::initializer_list<Pt> pts,Color c){if(pts.size()<3||pts.size()>30)return;auto p=pts.begin();int cnt=int(pts.size()),lo=H,hi=0;for(auto q:pts){lo=std::min(lo,q.second);hi=std::max(hi,q.second);}for(int y=std::max(0,lo);y<=std::min(hi,H-1);++y){int xs[32],n=0;for(int a=0,b=cnt-1;a<cnt;b=a++){auto [x1,y1]=p[a];auto [x2,y2]=p[b];if((y1<=y&&y2>y)||(y2<=y&&y1>y))xs[n++]=x1+(y-y1)*(x2-x1)/(y2-y1);}std::sort(xs,xs+n);for(int i=1;i<n;i+=2)rect(xs[i-1],y,xs[i]-xs[i-1]+1,1,c);}}
 void outline(int x,int y,int w,int h,Color c){rect(x,y,w,1,c);rect(x,y+h-1,w,1,c);rect(x,y,1,h,c);rect(x+w-1,y,1,h,c);}
 void shade(Color c,int amount){for(auto&v:px){Color n=((v&255)<<16)|(v&0xff00)|((v>>16)&255);v=pack(blend(n,c,amount));}}
 bool ppm(const std::string& path)const{std::ofstream f(path,std::ios::binary);if(!f)return false;f<<"P6\n"<<W<<" "<<H<<"\n255\n";for(auto v:px){char rgb[]={char(v),char(v>>8),char(v>>16)};f.write(rgb,3);}return bool(f);}
};
void text(Ink&,int,int,const std::string&,Color,int=1,bool=false);
int textW(const std::string&,int=1);
inline void center(Ink&d,int x,int y,const std::string&s,Color c,int z=1,bool shadow=false){text(d,x-textW(s,z)/2,y,s,c,z,shadow);}
void render(Ink&,const Game&);
}

