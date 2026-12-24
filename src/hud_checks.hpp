#pragma once
#include "hud_probe.hpp"
#include "verify.hpp"
#include <limits>
#include <ostream>
namespace wick::qa {
template<class Check> void pickupChecks(Check check,std::ostream&out,const std::string& captures){
 auto d=std::make_unique<Ink>();bool layoutOK=true;
 for(uint64_t n:std::array<uint64_t,10>{0,8,9,10,99,100,999,1000,123456789012345ULL,std::numeric_limits<uint64_t>::max()}){
  const int goal=12;const auto layout=pickupHUD(n,goal,"..9999");
  d->px.fill(pack(0x734311));drawPickupHUD(*d,layout,3);
  layoutOK&=readsCount(*d,n,goal)&&readsLabel(*d,layout.goalX,11,"ЦЕЛЬ 12",n>=12?0x8ddbbe:0xb3b6b9)
         &&readsLabel(*d,layout.stageX,11,"ЭТАП ..9999",0x8ddbbe)
         &&layout.goalX>63+textW(std::to_string(n))&&layout.divider>=layout.goalX+textW(layout.goal)+3
         &&layout.stageX>layout.divider+2&&layout.x+layout.panelW+2<W-83-7;
 }
 check(layoutOK,"HUD draws full 1- through 20-digit values incl. 999/1000; goal, stage and route never overlap");

 Game game(SAMPLE_SEED);Input enter;enter.start=true;
 bool nine=false,ten=false,ninetynine=false,hundred=false,loaded=false,restarted=false,fresh=false,post=false,shotOK=true;
 int tickTen=0,tickHundred=0;std::string stageAtHundred;
 for(int k=0;k<110000&&!hundred;k++){
  const int before=game.gemsTaken();const Screen prev=game.screen;
  game.step(demoInput(game));const int n=game.gemsTaken();
  if(prev==Screen::Post&&game.screen==Screen::Play&&game.ordinal=="2")fresh=n==0;
  if(prev==Screen::Play&&game.screen==Screen::Post&&game.ordinal=="1"){
   render(*d,game);const auto label="СОБРАНО ИСКР: "+std::to_string(n)+" / "+std::to_string(game.s.gems.size());
   post=n>game.s.required&&game.lastBase==n&&game.total==static_cast<uint64_t>(n)
     &&readsLabel(*d,W/2-textW(label)/2,(H-136)/2+77,label,0xffe6ac,0x243344);
  }
  if(game.screen!=Screen::Play||prev!=Screen::Play||before+1!=n)continue;
  if(n!=9&&n!=10&&n!=99&&n!=100)continue;
  render(*d,game);bool correct=readsCount(*d,n,game.s.required);
  if(n==9)nine|=correct;if(n==99)ninetynine|=correct;
  if(n==10&&!ten){ten=correct;tickTen=k;if(!captures.empty())shotOK&=d->ppm(captures+"/hud-gameplay-10.ppm");}
  if(n==100){
    hundred=correct;tickHundred=k;stageAtHundred=game.ordinal;
    if(!captures.empty())shotOK&=d->ppm(captures+"/hud-gameplay-100.ppm");
    Game restored(42);loaded=restored.restoreRecord(game.saveRecord());restored.step(enter);
    render(*d,restored);loaded&=restored.ordinal==game.ordinal&&restored.seed==game.seed
       &&restored.gemsTaken()==100&&readsCount(*d,100,restored.s.required);
    Input retry;retry.restart=true;restored.step(retry);render(*d,restored);
    restarted=restored.gemsTaken()==100&&readsCount(*d,100,restored.s.required);
  }
 }
 check(nine&&ten,"normal input collects 9 then 10; actual rendered HUD passes the lantern goal");
 check(ninetynine&&hundred,"normal input collects 99 then 100; actual rendered three-digit HUD is intact");
 check(loaded&&restarted,"100 collected items still show 100 after save, reopen and restart at checkpoint");
 check(post&&fresh,"end-of-stage report uses actual count; next stage starts at zero without losing delivered total");
 if(!captures.empty())check(shotOK,"saved actual gameplay HUD screenshots");
 out<<"hud_input_tick_10="<<tickTen<<" tick_100="<<tickHundred<<" stage_100="<<stageAtHundred<<"\n";
}
}
