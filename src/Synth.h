#pragma once
#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
namespace dvd {
constexpr float pi=3.14159265358979323846f;
inline float clamp(float x,float a,float b){return std::clamp(x,a,b);}
inline float blep(float t,float d){
 if(t<d){t/=d;return t+t-t*t-1;}
 if(t>1-d){t=(t-1)/d;return t*t+t+t+1;}
 return 0;
}
struct Osc {
 float p=0;
 float next(float frequency,float rate,int shape,float width){
  float d=clamp(frequency/rate,0.000001f,0.45f), t=p;
  p+=d; if(p>=1)p-=1;
  if(shape==0)return 2*t-1-blep(t,d);
  if(shape==2)return std::sin(2*pi*t);
  float q=t-width; if(q<0)q+=1;
  return (t<width?1.f:-1.f)+blep(t,d)-blep(q,d);
 }
};
struct Params {
 float cutoff=620,res=.35f,drive=1.5f,mix=.4f,pwm=.46f,detune=7,env=2.2f,attack=.005f,decay=.18f,sustain=.45f,release=.12f,sh=0,swing=.12f,gate=.58f,volume=.58f,x=0,y=0,ribbon=0,pad=0;
 int wave=0,wave2=0,mode=0,arp=0,octaves=1,sync=0,rate=4;
};
struct Synth {
 Params p; float sr=48000,bpm=120,amp=0,fe=0,cut=620,heldRandom=0;
 std::array<bool,128> held{}; std::array<uint64_t,128> order{}; uint64_t serial=0; int note=-1; unsigned step=0; bool wasArp=false;
 bool on=false,attackStage=false; float phase=2,shPhase=1;
 Osc a,b; std::array<float,4> z{}; uint32_t rng=12345;
 float random(){rng^=rng<<13;rng^=rng>>17;rng^=rng<<5;return float(rng>>8)/8388608.f-1;}
 void prepare(float s){*this=Synth{};sr=s;}
 void trigger(int n){note=n;on=true;attackStage=true;fe=1;if(p.sync==2){heldRandom=random();shPhase=0;}}
 void midi(int n,bool down){
  if(n<0||n>127)return;
  bool empty=true;for(bool h:held)empty&=!h;
  held[n]=down;if(down){order[n]=++serial;if(!p.arp)trigger(n);else if(empty){phase=2;step=0;}}
  else if(!p.arp){int best=-1;for(int i=0;i<128;++i)if(held[i]&&(best<0||order[i]>order[best]))best=i;
   if(best<0)on=false;else if(best!=note)trigger(best);}
 }
 void panic(){held.fill(false);on=false;}
 float next(){
  int count=0;for(bool h:held)count+=h;
  float inc=bpm/60.f*p.rate/sr;
  if(bool(p.arp)!=wasArp){wasArp=bool(p.arp);phase=2;step=0;if(!wasArp){int best=-1;for(int i=0;i<128;++i)if(held[i]&&(best<0||order[i]>order[best]))best=i;if(best>=0)trigger(best);else on=false;}}
  if(p.arp){
   if(!count){on=false;phase=2;step=0;}
   else{
    float length=1+((step&1)?p.swing:-p.swing);
    if(phase>=length){phase=0;int k=step% (count*p.octaves),oct=k/count;k%=count;
     for(int i=0;i<128;++i)if(held[i]&&k--==0){trigger(std::min(127,i+12*oct));break;}++step;}
    if(phase>=p.gate*(1+((step&1)?p.swing:-p.swing)))on=false;
    phase+=inc;
   }
  }
  shPhase+=inc;
  if(shPhase>=1){shPhase-=1;if(p.sync!=2)heldRandom=random();}
  if(attackStage&&on){amp+=1/(std::max(.001f,p.attack)*sr);if(amp>=1){amp=1;attackStage=false;}}
  else {float target=on?p.sustain:0;float tau=on?p.decay:p.release;amp+=(target-amp)*(1-std::exp(-1/(sr*std::max(.001f,tau))));}
  fe*=std::exp(-1/(sr*std::max(.001f,p.decay)));
  float hz=440*std::exp2((note-69+p.ribbon*12)/12.f);
  float drift=p.mode==0?0: .0015f*heldRandom;
  float goal=clamp(p.cutoff*std::exp2(p.env*fe+p.sh*heldRandom+p.y*3),25.f,sr*.38f);
  cut+=.015f*(goal-cut);
  float g=1-std::exp(-2*pi*cut/(sr*4)), sum=0;
  for(int j=0;j<4;++j){
   float w=clamp(p.pwm+p.x*.25f+heldRandom*(p.mode==2?.025f:0),.08f,.92f);
   float v=a.next(hz*(p.wave==3?1:1+drift),sr*4,p.wave==3?1:p.wave,w);
   float u=b.next(hz*std::exp2(p.detune/1200)*(1-drift),sr*4,p.wave2,w);
   float input=std::tanh((v*(1-p.mix)+u*p.mix)*(p.drive+p.pad*3)*(p.mode==0?1:1.5f));
   float prev=std::tanh(input-3.8f*p.res*z[3]);
   for(auto& stage:z){float old=std::tanh(stage);stage+=g*(prev-old);prev=old;}
   sum+=z[3];
  }
  return std::tanh(sum*.5f)*amp*p.volume;
 }
};
}
