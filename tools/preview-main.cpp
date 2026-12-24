/* Developer-only deterministic gameplay capture; no game state is set directly.
   Usage: wick-preview video.rgb (RGB24 400x224 at 30 fps). Audio is copied from the original release recording by wick-encode. */
#include "verify.hpp"
#include <fstream>
#include <vector>
#include <iostream>
using namespace wick;
int main(int argc,char**argv){
 if(argc!=2)return 1;std::ofstream rgb(argv[1],std::ios::binary);if(!rgb)return 2;
 Game g;Ink d;std::vector<uint8_t> frame(W*H*3);int captured=0,frames=0;
 auto sample=[&](bool keep){
 if(!keep)return;if(captured++%2==0){render(d,g);for(size_t i=0;i<d.px.size();i++){auto c=d.px[i];frame[i*3]=c;frame[i*3+1]=c>>8;frame[i*3+2]=c>>16;}rgb.write((char*)frame.data(),frame.size());frames++;}};
 for(int i=0;i<72;i++){g.step({});sample(true);}bool got[4]{};int fourthWindow=0;
 for(int i=0;i<90000&&g.ordinal!="5";i++){int n=g.level;auto in=demoInput(g);g.step(in);
 // Four excerpts from live play: the meadow, balconies, the bell guardian and the following route.
 int clip=-1;if(g.screen==Screen::Play){
 if(g.ordinal=="1"&&g.sceneTick>=70&&g.sceneTick<280)clip=0;
 if(g.ordinal=="2"&&g.sceneTick>=135&&g.sceneTick<330)clip=1;
 if(g.ordinal=="3"&&g.bossTimer>0&&g.bossTimer<=200)clip=2;
 if(g.ordinal=="4"&&g.p.x>g.s.checks[1]-120&&fourthWindow<178){++fourthWindow;clip=3;}
 }bool keep=clip>=0;if(keep)got[clip]=true;sample(keep);(void)n;}
 std::cerr<<"frames="<<frames<<" seconds="<<frames/30.<<" captured_ticks="<<captured<<" zones="<<got[0]<<got[1]<<got[2]<<got[3]<<" complete="<<(g.ordinal=="5")<<"\n";
 return g.ordinal=="5"&&got[0]&&got[1]&&got[2]&&got[3]?0:3;
}
