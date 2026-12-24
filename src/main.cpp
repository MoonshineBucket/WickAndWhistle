#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <windows.h>
#include <shellapi.h>
#include <GL/gl.h>
#define GLFW_INCLUDE_NONE
#include <GLFW/glfw3.h>
#define GLFW_EXPOSE_NATIVE_WIN32
#include <GLFW/glfw3native.h>
#include "verify.hpp"
#include "audio.hpp"
#include "scenery.hpp"
#include "hud_probe.hpp"
#include "brand.hpp"
#include "brand_checks.hpp"
#include <chrono>
#include <filesystem>
#include <sstream>
#include <thread>
#include <cwchar>
#include <cstdlib>
#include <fstream>
#include <limits>
using namespace wick;
namespace{
struct Keys{bool onceJump=false,onceGrab=false,start=false,pause=false,back=false,full=false,mute=false,lost=false,newRun=false;
 bool left=false,right=false,up=false,down=false,jump=false;uint64_t presses=0;std::array<bool,GLFW_KEY_LAST+1> held{};
 void on(int key,int action){if(key<0||key>GLFW_KEY_LAST||action==GLFW_REPEAT)return;held[key]=action==GLFW_PRESS;
 auto is=[&](int a,int b){return held[a]||held[b];};left=is(GLFW_KEY_A,GLFW_KEY_LEFT);right=is(GLFW_KEY_D,GLFW_KEY_RIGHT);up=is(GLFW_KEY_W,GLFW_KEY_UP);down=is(GLFW_KEY_S,GLFW_KEY_DOWN);jump=is(GLFW_KEY_SPACE,GLFW_KEY_Z);
 if(action==GLFW_PRESS){presses++;switch(key){case GLFW_KEY_SPACE:case GLFW_KEY_Z:onceJump=true;break;case GLFW_KEY_X:case GLFW_KEY_E:onceGrab=true;break;case GLFW_KEY_ENTER:case GLFW_KEY_KP_ENTER:start=true;break;case GLFW_KEY_P:case GLFW_KEY_ESCAPE:pause=true;break;case GLFW_KEY_R:back=true;break;case GLFW_KEY_N:newRun=true;break;case GLFW_KEY_F11:full=true;break;case GLFW_KEY_M:mute=true;break;default:break;}}}
 Input read(){Input a{left,right,up,down,jump,onceJump,onceGrab,start,pause,back,newRun};onceJump=onceGrab=start=pause=back=newRun=false;return a;}
 void reset(){held.fill(false);left=right=up=down=jump=false;onceJump=onceGrab=start=pause=back=newRun=false;}
};
std::string glfwError;
void err(int,const char* s){glfwError=s?s:"GLFW error";}
struct Display{
 GLuint tex=0;int x=0,y=0,w=0,h=0;
 void setup(){glGenTextures(1,&tex);glBindTexture(GL_TEXTURE_2D,tex);glTexImage2D(GL_TEXTURE_2D,0,GL_RGBA,W,H,0,GL_RGBA,GL_UNSIGNED_BYTE,nullptr);
 glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MAG_FILTER,GL_NEAREST);glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MIN_FILTER,GL_NEAREST);
 glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_WRAP_S,GL_CLAMP);glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_WRAP_T,GL_CLAMP);
 glTexEnvi(GL_TEXTURE_ENV,GL_TEXTURE_ENV_MODE,GL_REPLACE);glPixelStorei(GL_UNPACK_ALIGNMENT,4);
 glDisable(GL_DITHER);glDisable(GL_BLEND);glDisable(GL_DEPTH_TEST);glEnable(GL_TEXTURE_2D);}
 void draw(Ink&d,int fw,int fh){if(fw==0||fh==0)return;float sc=std::min(float(fw)/W,float(fh)/H);if(sc>=1)sc=std::floor(sc);
 w=std::max(1,int(W*sc));h=std::max(1,int(H*sc));x=(fw-w)/2;y=(fh-h)/2;
 glViewport(0,0,fw,fh);glClearColor(.055f,.066f,.094f,1);glClear(GL_COLOR_BUFFER_BIT);glViewport(x,y,w,h);
 glMatrixMode(GL_PROJECTION);glLoadIdentity();glOrtho(0,W,H,0,-1,1);glMatrixMode(GL_MODELVIEW);glLoadIdentity();glBindTexture(GL_TEXTURE_2D,tex);
 glTexSubImage2D(GL_TEXTURE_2D,0,0,0,W,H,GL_RGBA,GL_UNSIGNED_BYTE,d.px.data());
 glBegin(GL_QUADS);glTexCoord2f(0,0);glVertex2i(0,0);glTexCoord2f(1,0);glVertex2i(W,0);glTexCoord2f(1,1);glVertex2i(W,H);glTexCoord2f(0,1);glVertex2i(0,H);glEnd();}
};
std::unique_ptr<Ink> readLogicalBackBuffer(const Display& display){
 std::vector<uint32_t> gpu(size_t(display.w)*display.h);
 glReadPixels(display.x,display.y,display.w,display.h,GL_RGBA,GL_UNSIGNED_BYTE,gpu.data());
 auto sampled=std::make_unique<Ink>();for(int y=0;y<H;y++)for(int x=0;x<W;x++){
  const int xx=(2*x+1)*display.w/(2*W),yy=(2*(H-1-y)+1)*display.h/(2*H);
  sampled->px[y*W+x]=gpu[size_t(yy)*display.w+xx];
 }
 return sampled;
}
struct WinRect{int x=0,y=0,w=0,h=0;bool active=false;
 void toggle(GLFWwindow*win){if(!active){GLFWmonitor*m=glfwGetPrimaryMonitor();if(!m)return;auto*md=glfwGetVideoMode(m);if(!md)return;glfwGetWindowPos(win,&x,&y);glfwGetWindowSize(win,&w,&h);glfwSetWindowMonitor(win,m,0,0,md->width,md->height,md->refreshRate);active=true;}
 else{glfwSetWindowMonitor(win,nullptr,x,y,w,h,GLFW_DONT_CARE);active=false;}glfwSwapInterval(1);}
};
void setIcon(GLFWwindow*win){Ink d;uint32_t blank=0;d.px.fill(blank);wickSprite(d,25,38,1,0,false,false,false);std::array<unsigned char,48*48*4>a{};for(int y=0;y<48;y++)for(int x=0;x<48;x++){auto p=d.px[y*W+x];auto i=(y*48+x)*4;a[i]=p;a[i+1]=p>>8;a[i+2]=p>>16;a[i+3]=p>>24;}GLFWimage im{48,48,a.data()};glfwSetWindowIcon(win,1,&im);}
namespace fs=std::filesystem;
// The restored classic has its own slot; it never probes the two personalized editions or imports their records.
fs::path slotPath(){const wchar_t*base=_wgetenv(L"LOCALAPPDATA");return base&&*base?fs::path(base)/L"WickAndWhistleClassic"/L"endless-v1.sav":fs::path();}
void loadSlot(Game&g,const fs::path&p){if(p.empty())return;std::error_code ec;auto bytes=fs::file_size(p,ec);if(ec||bytes>131072)return;std::ifstream f(p,std::ios::binary);if(f){std::string data((std::istreambuf_iterator<char>(f)),{});g.restoreRecord(data);}}
bool writeSlot(const Game&g,const fs::path&p){
 if(p.empty()||!g.hasSave)return false;std::error_code ec;fs::create_directories(p.parent_path(),ec);if(ec)return false;
 fs::path temp=p;temp+=L".tmp-"+std::to_wstring(GetCurrentProcessId());{std::ofstream f(temp,std::ios::binary|std::ios::trunc);if(!f)return false;f<<g.saveRecord();f.close();if(!f)return false;}
 if(!MoveFileExW(temp.c_str(),p.c_str(),MOVEFILE_REPLACE_EXISTING|MOVEFILE_WRITE_THROUGH)){fs::remove(temp,ec);return false;}return true;
}
int run(bool smoke,std::ostream& out,uint64_t runSeed,bool persist,const fs::path& capture={}){
 glfwSetErrorCallback(err);if(!glfwInit()){out<<"GLFW init failed: "<<glfwError<<"\n";if(!smoke)MessageBoxW(nullptr,L"Не удалось инициализировать GLFW.",brand::caption,MB_OK|MB_ICONERROR);return 2;}
 glfwWindowHint(GLFW_VISIBLE,GLFW_FALSE);glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR,1);glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR,1);
 glfwWindowHint(GLFW_DEPTH_BITS,0);glfwWindowHint(GLFW_STENCIL_BITS,0);glfwWindowHint(GLFW_SAMPLES,0);
 GLFWmonitor*mon=glfwGetPrimaryMonitor();int ax=0,ay=0,aw=1280,ah=720;if(mon)glfwGetMonitorWorkarea(mon,&ax,&ay,&aw,&ah);int z=std::clamp(std::min((aw-32)/W,(ah-56)/H),1,3);
 GLFWwindow*win=glfwCreateWindow((smoke?2:z)*W,(smoke?2:z)*H,brand::window,nullptr,nullptr);
 if(!win){out<<"Window failed: "<<glfwError<<"\n";glfwTerminate();if(!smoke)MessageBoxW(nullptr,L"Не удалось создать окно OpenGL. Проверьте драйвер видеокарты.",brand::caption,MB_OK|MB_ICONERROR);return 3;}
 glfwSetWindowSizeLimits(win,W,H,GLFW_DONT_CARE,GLFW_DONT_CARE);glfwSetWindowPos(win,ax+(aw-z*W)/2,ay+(ah-z*H)/2);setIcon(win);
 Keys k;glfwSetWindowUserPointer(win,&k);
 glfwSetKeyCallback(win,[](GLFWwindow*w,int key,int,int a,int){static_cast<Keys*>(glfwGetWindowUserPointer(w))->on(key,a);});
 glfwSetWindowFocusCallback(win,[](GLFWwindow*w,int on){if(!on){auto&k=*static_cast<Keys*>(glfwGetWindowUserPointer(w));k.reset();k.lost=true;}});
 glfwMakeContextCurrent(win);glfwSwapInterval(smoke?0:1);Display display;display.setup();Game g(runSeed);fs::path slot=(persist&&!smoke)?slotPath():fs::path();if(persist&&!smoke)loadSlot(g,slot);Ink d;Music music;Speaker speaker;WinRect full;
 if(!smoke)glfwShowWindow(win);
 auto update=[&](){if(k.mute){g.mute=!g.mute;k.mute=false;}if(k.full){full.toggle(win);k.full=false;}if(k.lost){if(g.screen==Screen::Play)g.screen=Screen::Pause;k.lost=false;}
 Input in=k.read();if(in.pause&&g.screen==Screen::Title){glfwSetWindowShouldClose(win,GLFW_TRUE);return;}g.step(in);if(g.saveDirty&&!smoke&&persist){if(!writeSlot(g,slot))g.signal("НЕ УДАЛОСЬ СОХРАНИТЬ ПРОГРЕСС",160);g.saveDirty=false;}for(auto ev:g.sounds)music.cue(ev);};
 auto draw=[&](){int fw,fh;glfwGetFramebufferSize(win,&fw,&fh);render(d,g);display.draw(d,fw,fh);};
 int result=0;
 if(smoke){
 // Messages target only this diagnostic's own hidden game window. Exercise the normal GLFW keyboard callbacks.
 auto nativeKey=[&](UINT vk,bool pressed){auto scan=MapVirtualKeyW(vk,MAPVK_VK_TO_VSC);LPARAM lp=1|(scan<<16);if(!pressed)lp|=LPARAM(0xC0000000U);SendMessageW(glfwGetWin32Window(win),pressed?WM_KEYDOWN:WM_KEYUP,vk,lp);glfwPollEvents();};
 out<<"GLFW "<<glfwGetVersionString()<<"\nGL "<<glGetString(GL_VERSION)<<" | "<<glGetString(GL_RENDERER)<<"\n";
 wchar_t nativeTitle[128]{};int nativeLen=GetWindowTextW(glfwGetWin32Window(win),nativeTitle,128);
 const bool captionOK=nativeLen>0&&std::wcscmp(nativeTitle,L"Wick & Whistle | Последний фонарь")==0;
 draw();glFinish();auto titlePixels=readLogicalBackBuffer(display);
 const bool titleOK=qa::titleReadsClassic(*titlePixels);
 const bool titleSaved=capture.empty()||titlePixels->ppm((capture/"classic-title.ppm").string());
 const bool slotNameOK=slotPath().filename()==L"endless-v1.sav"&&slotPath().parent_path().filename()==L"WickAndWhistleClassic";
 out<<"native_window_caption="<<(captionOK?brand::window:"MISMATCH")<<" title_pixels="<<titleOK<<" separate_slot_name="<<slotNameOK<<"\n";
 g.mute=true;nativeKey(VK_RETURN,true);update();nativeKey(VK_RETURN,false);update();bool entered=g.screen==Screen::Play;float start=g.p.x;
 nativeKey('D',true);for(int i=0;i<18;i++)update();nativeKey(VK_SPACE,true);update();for(int i=0;i<7;i++)update();
 bool jumped=g.p.y<g.floorAt(g.p.x)-10&&g.p.x>start+15;nativeKey('D',false);nativeKey(VK_SPACE,false);draw();glFinish();
 int nonmatch=0,n=0;const int step=17;for(int j=9;j<H;j+=step)for(int i=7;i<W;i+=step){unsigned char p[4]={};glReadPixels(display.x+i*display.w/W+display.w/(W*2),display.y+(H-1-j)*display.h/H+display.h/(H*2),1,1,GL_RGBA,GL_UNSIGNED_BYTE,p);auto expect=d.px[j*W+i];if(p[0]!=(expect&255)||p[1]!=((expect>>8)&255)||p[2]!=((expect>>16)&255))nonmatch++;n++;}
 glFlush();glfwSwapBuffers(win);nativeKey('P',true);update();nativeKey('P',false);bool paused=g.screen==Screen::Pause;nativeKey(VK_ESCAPE,true);update();nativeKey(VK_ESCAPE,false);bool resumed=g.screen==Screen::Play;
 // Collect real pickups through this window's GLFW callbacks, then read the
 // actual OpenGL back buffer rather than trusting the score in memory.
 auto setKey=[&](UINT vk,int key,bool pressed){if(k.held[key]!=pressed)nativeKey(vk,pressed);};
 int routeTicks=0;
 auto playOne=[&](){
  const auto in=demoInput(g);
  setKey('D',GLFW_KEY_D,in.right);setKey('A',GLFW_KEY_A,in.left);
  setKey('W',GLFW_KEY_W,in.up);setKey('S',GLFW_KEY_S,in.down);
  if(in.jumpTap)setKey(VK_SPACE,GLFW_KEY_SPACE,false);
  setKey(VK_SPACE,GLFW_KEY_SPACE,in.jump||in.jumpTap);
  if(in.start)nativeKey(VK_RETURN,true);if(in.action)nativeKey('X',true);
  update();if(in.start)nativeKey(VK_RETURN,false);if(in.action)nativeKey('X',false);
 };
 for(;routeTicks<12000&&g.gemsTaken()<10&&g.ordinal=="1";++routeTicks)playOne();
 draw();glFinish();auto sampled=readLogicalBackBuffer(display);
 const bool hudOK=g.screen==Screen::Play&&g.gemsTaken()==10&&qa::readsCount(*sampled,10,g.s.required);
 bool captured=true;if(!capture.empty())captured=sampled->ppm((capture/"hud-gpu-10.ppm").string());
 out<<"native_input_to_10_frames="<<routeTicks<<" collected="<<g.gemsTaken()<<" goal="<<g.s.required<<" gpu_full_count="<<hudOK<<"\n";
 // Do not play audible startup sound on the user's desktop.
 music.volume=0;speaker.pump(music,g.level,g.screen,true);const GLenum ge=glGetError();
 out<<"title_enter="<<entered<<" jump_and_right="<<jumped<<" pause_resume="<<(paused&&resumed)<<" key_presses="<<k.presses<<" framebuffer_matches="<<(n-nonmatch)<<"/"<<n<<" gl_error="<<ge<<" audio_device="<<speaker.ok()<<" silent_blocks="<<speaker.submitted()<<"\n";
 std::error_code fileErr;fs::path scratch=fs::temp_directory_path(fileErr);bool slotOK=false;
 if(!fileErr){scratch/=L"wick-classic-smoke-"+std::to_wstring(GetCurrentProcessId())+L"-"+std::to_wstring(GetTickCount64())+L".sav";
  if(!fs::exists(scratch,fileErr)&&!fileErr&&writeSlot(g,scratch)){Game copy(0);loadSlot(copy,scratch);slotOK=copy.hasSave&&copy.seed==g.seed&&copy.ordinal==g.ordinal&&copy.gemsTaken()==10;Input resume;resume.start=true;copy.step(resume);render(d,copy);slotOK&=qa::readsCount(d,10,copy.s.required);fs::remove(scratch,fileErr);}}
 bool oldSlotOK=false,medkitSlotOK=false;if(!fileErr&&!scratch.empty()){
  fs::path golden=scratch;golden+=L".fixture211";if(!fs::exists(golden,fileErr)&&!fileErr){
   {std::ofstream f(golden,std::ios::binary);if(f)f<<qa::prior211;}
   Game old(1);loadSlot(old,golden);oldSlotOK=!old.hasSave&&old.ordinal=="1";
   {std::ofstream f(golden,std::ios::binary|std::ios::trunc);if(f)f<<qa::editionRecord("MEDKIT-RUN-1");}
   Game garden(1);loadSlot(garden,golden);medkitSlotOK=!garden.hasSave&&garden.ordinal=="1";
   fs::remove(golden,fileErr);
  }}
 out<<"isolated_save_roundtrip="<<slotOK<<" dumbbell_record_rejected="<<oldSlotOK<<" medkit_record_rejected="<<medkitSlotOK<<"\n";
 bool arenaOK=false;int arenaTicks=0;
 for(;arenaTicks<35000&&!arenaOK;++arenaTicks){
  playOne();
  if(g.screen!=Screen::Play||g.level!=2||g.bossTimer<12||g.bossHP<=0||std::abs(g.p.x-g.bossX())>142)continue;
  draw();glFinish();auto actual=readLogicalBackBuffer(display);arenaOK=actual->px==d.px;
  if(arenaOK&&!capture.empty())arenaOK=actual->ppm((capture/"classic-arena.ppm").string());
 }
 out<<"native_stage3_bell_frame="<<arenaOK<<" input_frames_to_arena="<<arenaTicks<<"\n";
 result=(arenaOK&&entered&&jumped&&paused&&resumed&&!nonmatch&&ge==GL_NO_ERROR&&slotOK&&hudOK&&captured&&captionOK&&titleOK&&titleSaved&&slotNameOK&&oldSlotOK&&medkitSlotOK)?0:4;
 }else{
 auto prev=std::chrono::steady_clock::now();double acc=0;
 while(!glfwWindowShouldClose(win)){glfwPollEvents();auto now=std::chrono::steady_clock::now();acc+=std::min(.12,std::chrono::duration<double>(now-prev).count());prev=now;
 while(acc>=1./FPS){update();acc-=1./FPS;}speaker.pump(music,g.level,g.screen,g.mute);
 if(glfwGetWindowAttrib(win,GLFW_ICONIFIED)){glfwWaitEventsTimeout(.05);continue;}draw();glfwSwapBuffers(win);std::this_thread::sleep_for(std::chrono::milliseconds(1));}
 }
 if(!smoke&&persist&&g.hasSave&&g.screen!=Screen::Title)writeSlot(g,slot);
 glDeleteTextures(1,&display.tex);glfwDestroyWindow(win);glfwTerminate();return result;
}
}
int WINAPI WinMain(HINSTANCE,HINSTANCE,LPSTR,int){
 int argc=0;auto args=CommandLineToArgvW(GetCommandLineW(),&argc);int answer=0;
 if(argc>=3&&(!std::wcscmp(args[1],L"--smoke")||!std::wcscmp(args[1],L"--verify"))){std::ofstream log{std::filesystem::path(args[2])};if(!log){LocalFree(args);return 7;}answer=(!std::wcscmp(args[1],L"--verify"))?verify(log):run(true,log,SAMPLE_SEED,false,argc>=4?fs::path(args[3]):fs::path{});}
 else{uint64_t seed=uint64_t(std::chrono::steady_clock::now().time_since_epoch().count())^(uint64_t(GetTickCount64())<<21);bool persist=true;
 if(argc>=2&&!std::wcscmp(args[1],L"--seed")){persist=false;seed=0;bool ok=argc==3&&*args[2];if(ok)for(auto p=args[2];*p;p++){unsigned d=unsigned(*p-L'0');if(d>9||seed>(UINT64_MAX-d)/10){ok=false;break;}seed=seed*10+d;}
 if(!ok){MessageBoxW(nullptr,L"--seed: укажите целое число от 0 до 18446744073709551615.",brand::caption,MB_OK);LocalFree(args);return 5;}}
 std::ostringstream unused;answer=run(false,unused,seed,persist);}if(args)LocalFree(args);return answer;
}
