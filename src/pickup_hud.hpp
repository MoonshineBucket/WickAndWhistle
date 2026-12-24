#pragma once
#include "ink.hpp"
namespace wick {
// Actual pickups and the minimum needed at the lantern are different values.
// Measure the unpadded strings before placing adjacent controls; never clip a digit.
struct PickupHUD {
 static constexpr int x=7, countX=63, y=11;
 std::string number, goal, stage;
 int goalX=0, divider=0, stageX=0, panelW=0;
 bool reached=false;
};
inline PickupHUD pickupHUD(uint64_t taken, int required, const std::string& stageBadge) {
 PickupHUD h;
 h.number=std::to_string(taken); h.goal="ЦЕЛЬ "+std::to_string(required); h.stage="ЭТАП "+stageBadge;
 h.goalX=h.countX+textW(h.number)+5;
 h.divider=h.goalX+textW(h.goal)+4; h.stageX=h.divider+5;
 h.panelW=std::max(163,h.stageX+textW(h.stage)+6-h.x);
 h.reached=taken>=static_cast<uint64_t>(required);
 return h;
}
void drawPickupHUD(Ink&,const PickupHUD&,int hearts);
}
