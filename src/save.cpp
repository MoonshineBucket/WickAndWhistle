#include "game.hpp"
#include <sstream>
namespace wick {
std::string Game::saveRecord()const{
 // A delivery already credited is saved as the next route, never credited twice on resume.
 if(screen==Screen::Post){Game after(seed);after.enter(nextOrdinal(ordinal),false);after.total=total;after.totalStomps=totalStomps;after.runFrames=runFrames;after.respawns=respawns;after.mute=mute;return after.saveRecord();}
 std::ostringstream o;o<<"WICK-CLASSIC-1 "<<seed<<' '<<ordinal<<' '<<checkpoint<<' '<<bossHP<<' '<<total<<' '<<totalStomps<<' '<<runFrames<<' '<<respawns<<' '<<int(mute)<<' ';
 for(auto&v:s.gems)o<<(v.taken?'1':'0');o<<' ';for(auto&v:s.enemies)o<<(v.alive?'1':'0');return o.str();
}
bool Game::restoreRecord(const std::string& data){
 if(data.size()>131072)return false;
 std::istringstream i(data);std::string magic,n,gems,live,extra;uint64_t sd,tot,stomps,time,resp;int cp,boss,quiet;
 if(!(i>>magic>>sd>>n>>cp>>boss>>tot>>stomps>>time>>resp>>quiet>>gems>>live)||(i>>extra)||magic!="WICK-CLASSIC-1"||n.empty()||n[0]=='0'||n.find_first_not_of("0123456789")!=std::string::npos||boss<0||boss>3||(quiet!=0&&quiet!=1))return false;
 Game tmp(sd);tmp.enter(n,false);
 if(cp< -1||cp>=int(tmp.s.checks.size())||gems.size()!=tmp.s.gems.size()||live.size()!=tmp.s.enemies.size()||gems.find_first_not_of("01")!=std::string::npos||live.find_first_not_of("01")!=std::string::npos)return false;
 for(size_t j=0;j<gems.size();++j)tmp.s.gems[j].taken=gems[j]=='1';
 for(size_t j=0;j<live.size();++j){tmp.s.enemies[j].alive=live[j]=='1';tmp.defeated+=live[j]=='0';}
 tmp.mute=quiet;tmp.checkpoint=cp;tmp.bossHP=boss;tmp.total=tot;tmp.totalStomps=stomps;tmp.runFrames=time;tmp.respawns=resp;tmp.respawn();
 tmp.hasSave=true;tmp.saveDirty=false;tmp.screen=Screen::Title;*this=std::move(tmp);return true;
}
}
