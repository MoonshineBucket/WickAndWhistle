// Optional Windows encoder. Reuses the original gameplay preview's encoded AAC packets without decoding or composing new audio.
#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <windows.h>
#include <mfapi.h>
#include <mfidl.h>
#include <mfreadwrite.h>
#include <algorithm>
#include <cstdint>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <string>
#include <vector>
#include <cstdlib>
namespace fs=std::filesystem;
static void check(HRESULT h,const char*what){if(FAILED(h)){std::cerr<<what<<": 0x"<<std::hex<<uint32_t(h)<<"\n";std::exit(2);}}
#define OK(c) check((c),#c)
template<class T> struct Com{T*p{};~Com(){if(p)p->Release();}T*operator->()const{return p;}};
void videoType(IMFMediaType*t,GUID subtype){OK(t->SetGUID(MF_MT_MAJOR_TYPE,MFMediaType_Video));OK(t->SetGUID(MF_MT_SUBTYPE,subtype));OK(MFSetAttributeSize(t,MF_MT_FRAME_SIZE,800,448));OK(MFSetAttributeRatio(t,MF_MT_FRAME_RATE,30,1));OK(MFSetAttributeRatio(t,MF_MT_PIXEL_ASPECT_RATIO,1,1));OK(t->SetUINT32(MF_MT_INTERLACE_MODE,MFVideoInterlace_Progressive));}
void audioType(IMFMediaType*t,GUID subtype){OK(t->SetGUID(MF_MT_MAJOR_TYPE,MFMediaType_Audio));OK(t->SetGUID(MF_MT_SUBTYPE,subtype));OK(t->SetUINT32(MF_MT_AUDIO_SAMPLES_PER_SECOND,44100));OK(t->SetUINT32(MF_MT_AUDIO_NUM_CHANNELS,2));OK(t->SetUINT32(MF_MT_AUDIO_BITS_PER_SAMPLE,16));}
void submit(IMFSinkWriter*w,DWORD st,const void*data,DWORD size,int64_t t,int64_t duration){Com<IMFSample>s;Com<IMFMediaBuffer>b;OK(MFCreateSample(&s.p));OK(MFCreateMemoryBuffer(size,&b.p));BYTE*p;OK(b->Lock(&p,nullptr,nullptr));memcpy(p,data,size);OK(b->Unlock());OK(b->SetCurrentLength(size));OK(s->AddBuffer(b.p));OK(s->SetSampleTime(t));OK(s->SetSampleDuration(duration));OK(w->WriteSample(st,s.p));}
int encode(const fs::path& rgb,const fs::path& soundtrack,const fs::path& dest){
 std::ifstream v(rgb,std::ios::binary);if(!v||!fs::is_regular_file(soundtrack))return 1;
 Com<IMFSourceReader> original;OK(MFCreateSourceReaderFromURL(soundtrack.c_str(),nullptr,&original.p));
 OK(original->SetStreamSelection((DWORD)MF_SOURCE_READER_ALL_STREAMS,FALSE));
 OK(original->SetStreamSelection((DWORD)MF_SOURCE_READER_FIRST_AUDIO_STREAM,TRUE));
 Com<IMFSinkWriter>w;OK(MFCreateSinkWriterFromURL(dest.c_str(),nullptr,nullptr,&w.p));DWORD vs,as;
 Com<IMFMediaType>vo,vi,ao,ai;OK(MFCreateMediaType(&vo.p));videoType(vo.p,MFVideoFormat_H264);OK(vo->SetUINT32(MF_MT_AVG_BITRATE,4200000));OK(w->AddStream(vo.p,&vs));
 OK(original->GetNativeMediaType(MF_SOURCE_READER_FIRST_AUDIO_STREAM,0,&ao.p));GUID kind{};
 OK(ao->GetGUID(MF_MT_SUBTYPE,&kind));if(kind!=MFAudioFormat_AAC){std::cerr<<"Expected an existing AAC track.\\n";return 2;}
 OK(original->SetCurrentMediaType(MF_SOURCE_READER_FIRST_AUDIO_STREAM,nullptr,ao.p));OK(w->AddStream(ao.p,&as));
 OK(MFCreateMediaType(&vi.p));videoType(vi.p,MFVideoFormat_NV12);OK(vi->SetUINT32(MF_MT_DEFAULT_STRIDE,800));OK(w->SetInputMediaType(vs,vi.p,nullptr));
 OK(w->SetInputMediaType(as,ao.p,nullptr));OK(w->BeginWriting());
 Com<IMFSample> pending;LONGLONG audioTime=0;bool endAudio=false;int audioPackets=0;
 auto passthrough=[&](int64_t until){
  while(!endAudio){
   if(!pending.p){DWORD stream=0,flags=0;OK(original->ReadSample(MF_SOURCE_READER_FIRST_AUDIO_STREAM,0,&stream,&flags,&audioTime,&pending.p));
    if(flags&MF_SOURCE_READERF_ENDOFSTREAM){endAudio=true;break;}if(!pending.p)continue;}
   if(audioTime>=until)break;
   OK(w->WriteSample(as,pending.p));++audioPackets;pending.p->Release();pending.p=nullptr;
  }
 };
 std::vector<uint8_t> in(400*224*3),nv(800*448*3/2);
 int n=0;int64_t first=0;while(v.read((char*)in.data(),in.size())){
  for(int y=0;y<224;y++)for(int x=0;x<400;x++){
   auto pix=&in[(400*y+x)*3];int r=pix[0],g=pix[1],b=pix[2];auto clip=[](int x){return uint8_t(std::clamp(x,0,255));};
   auto lum=clip(((66*r+129*g+25*b+128)>>8)+16);auto u=clip(((-38*r-74*g+112*b+128)>>8)+128);auto vv=clip(((112*r-94*g-18*b+128)>>8)+128);
   size_t i=(2*y)*800+2*x;nv[i]=nv[i+1]=nv[i+800]=nv[i+801]=lum;size_t c=800*448+y*800+2*x;nv[c]=u;nv[c+1]=vv;
  }
  int64_t next=int64_t(n+1)*10000000/30;submit(w.p,vs,nv.data(),DWORD(nv.size()),first,next-first);
  passthrough(next);first=next;++n;
 }passthrough(INT64_MAX);OK(w->Finalize());std::cout<<"encoded_frames="<<n<<" duration_s="<<n/30.<<" H264=800x448 copied_original_AAC_packets="<<audioPackets<<" AAC=44100x2\n";return n&&audioPackets?0:1;
}
int main(int argc,char**argv){
 if(argc!=4){std::cerr<<"wick-encode new-visuals.rgb original-recording.mp4 output.mp4\n";return 1;}
 OK(CoInitializeEx(nullptr,COINIT_MULTITHREADED));OK(MFStartup(MF_VERSION));int r=encode(argv[1],argv[2],argv[3]);MFShutdown();CoUninitialize();return r;
}
