#pragma once
#include "Synth.h"
#include <vector>

namespace dvd {
struct DelayBuffer {
 std::vector<float> samples;
 std::size_t writeIndex=0;
 void prepare(float sampleRate,float seconds){
  samples.assign(std::size_t(std::ceil(sampleRate*seconds))+4,0);
  writeIndex=0;
 }
 float read(float delay)const{
  delay=clamp(delay,1.f,float(samples.size()-2));
  const auto whole=std::size_t(delay);
  const auto index=(writeIndex+samples.size()-whole)%samples.size();
  const auto older=index==0?samples.size()-1:index-1;
  return samples[index]+(delay-float(whole))*(samples[older]-samples[index]);
 }
 void push(float sample){
  samples[writeIndex]=sample;
  if(++writeIndex==samples.size())writeIndex=0;
 }
 float allpass(float input,float delay,float gain){
  const float delayed=read(delay);
  const float output=delayed-gain*input;
  push(input+gain*output);
  return output;
 }
};

struct EffectControls {
 float echoX=.45f,echoY=0,chorusX=.35f,chorusY=0,spaceX=.45f,spaceY=0;
 bool diffuse=false;
 float echoHighpass=105.f,echoLowpass=20000.f,echoBandShift=0;
};

struct Effects {
 float rate=48000,phase=0,echoTime=0,chorusLow=0,chorusDC=0,spaceDC=0;
 float echoHighpass=105.f,echoLowpass=20000.f,echoBandwidth=4200.f;
 std::array<float,2> echoLow{},echoDC{};
 float echoLevel=0,chorusLevel=0,spaceLevel=0,tankBlend=0;
 std::array<float,2> springDamp{},diffuseDamp{};
 std::array<float,3> activity{};
 DelayBuffer echo,chorus;
 std::array<DelayBuffer,2> springLoop,diffuseLoop;
 std::array<std::array<DelayBuffer,4>,2> springDispersion;
 std::array<std::array<DelayBuffer,2>,2> diffusion;
 void prepare(float sampleRate){
  *this=Effects{};
  rate=sampleRate;
  echo.prepare(rate,3.1f);
  chorus.prepare(rate,.055f);
  for(int side=0;side<2;++side){
   springLoop[side].prepare(rate,.1f);
   diffuseLoop[side].prepare(rate,.19f);
   for(auto& stage:springDispersion[side])stage.prepare(rate,.012f);
   for(auto& stage:diffusion[side])stage.prepare(rate,.025f);
  }
  echoTime=rate*.25f;
 }
 float pole(float hz)const{return 1-std::exp(-2*pi*hz/rate);}
 std::array<float,2> next(float dry,float bpm,const EffectControls& p,bool strike=false){
  if(echo.samples.empty())return {dry,dry};
  const float smoothing=pole(20);
  echoLevel+=smoothing*(p.echoY-echoLevel);
  chorusLevel+=smoothing*(p.chorusY-chorusLevel);
  spaceLevel+=smoothing*(p.spaceY-spaceLevel);
  tankBlend+=smoothing*((p.diffuse?1.f:0.f)-tankBlend);
  phase+= (.15f+1.6f*p.chorusX)/rate;
  if(phase>=1)phase-=1;
  const float lfo=std::sin(2*pi*phase);
  const float beat=60.f/clamp(bpm,20,400);
  const float targetDelay=rate*beat*(.125f+.875f*p.echoX);
  echoTime+=pole(4)*(targetDelay-echoTime);
  const float delayed=echo.read(echoTime+rate*.0025f*lfo);
  const float bandRatio=std::exp2(clamp(p.echoBandShift,-3.f,3.f));
  echoHighpass+=smoothing*(clamp(p.echoHighpass*bandRatio,20.f,10000.f)-echoHighpass);
  const float highCut=clamp(p.echoLowpass*bandRatio,25.f,20000.f);
  echoLowpass+=smoothing*(highCut-echoLowpass);
  const float clockBandwidth=clamp(4200.f*rate/std::max(1.f,4*echoTime),650.f,6500.f);
  echoBandwidth=std::min(echoLowpass,clockBandwidth);
  const float hp=pole(echoHighpass),lp=pole(echoBandwidth);
  const std::array<float,2> taps{delayed,echo.read(echoTime*.77f)};
  for(std::size_t channel=0;channel<taps.size();++channel){
   echoDC[channel]+=hp*(taps[channel]-echoDC[channel]);
   echoLow[channel]+=lp*(taps[channel]-echoDC[channel]-echoLow[channel]);
  }
  const float feedback=.22f+.65f*echoLevel;
  echo.push(std::tanh(dry*echoLevel+feedback*echoLow[0]));
  const float echoLeft=echoLow[0]*echoLevel*.74f;
  const float echoRight=echoLow[1]*echoLevel*.48f;

  chorusDC+=pole(160)*(dry-chorusDC);
  chorusLow+=pole(4900)*((dry-chorusDC)-chorusLow);
  const float depth=.001f+.0045f*p.chorusX;
  const float chorusLeft=chorus.read(rate*(.013f+depth*lfo))*chorusLevel*.55f;
  const float chorusRight=chorus.read(rate*(.017f-depth*lfo))*chorusLevel*.55f;
  chorus.push(std::tanh((dry-chorusDC)*.12f+chorusLow));

  spaceDC+=pole(145)*(dry-spaceDC);
  const float input=(dry-spaceDC)*spaceLevel;
  const float excitation=input+(strike?.50f:0.f);
  std::array<float,2> spring{},room{},space{};
  for(int side=0;side<2;++side){
   spring[side]=springLoop[side].read(rate*(side==0?.047f:.061f));
   const float wobble=(side==0?lfo:-lfo)*.0011f;
   room[side]=diffuseLoop[side].read(rate*((side==0?.092f:.123f)+wobble));
  }
  for(int side=0;side<2;++side){
   springDamp[side]+=pole(1800+3200*p.spaceX)*(spring[side]-springDamp[side]);
   float dispersing=std::tanh(excitation+(.48f+.31f*p.spaceX)*springDamp[side]);
   constexpr std::array<float,4> lengths{.00082f,.00173f,.00319f,.00637f};
   for(std::size_t stage=0;stage<lengths.size();++stage)
    dispersing=springDispersion[side][stage].allpass(dispersing,rate*lengths[stage]*(1.f+.17f*float(side)),.48f+.25f*p.spaceX);
   springLoop[side].push(dispersing);

   diffuseDamp[side]+=pole(2400+3600*p.spaceX)*(room[1-side]-diffuseDamp[side]);
   float diffusing=input+(.57f+.31f*p.spaceX)*diffuseDamp[side];
   diffusing=diffusion[side][0].allpass(diffusing,rate*(.0063f+.0017f*float(side)),.62f);
   diffusing=diffusion[side][1].allpass(diffusing,rate*(.0149f-.0031f*float(side)),-.57f);
   diffuseLoop[side].push(diffusing);
   space[side]=spaceLevel*((1-tankBlend)*(.73f*spring[side]+.22f*dispersing)+tankBlend*room[side]);
  }
  activity={std::max(std::abs(echoLeft),std::abs(echoRight)),std::max(std::abs(chorusLeft),std::abs(chorusRight)),std::max(std::abs(space[0]),std::abs(space[1]))};
  return {clamp(dry+echoLeft+chorusLeft+space[0],-.98f,.98f),
          clamp(dry+echoRight+chorusRight+space[1],-.98f,.98f)};
 }
};

struct NoteEcho {
 Synth voice;
 int anchor=-1,direction=1,remaining=0,gateSamples=0;
 int64_t until=0;
 bool latched=false,active=false;
 float level=0,bandStep=0;
 void prepare(float rate){*this=NoteEcho{};voice.prepare(rate);}
 void cancel(){remaining=0;gateSamples=0;active=false;bandStep=0;voice.panic();voice.amp=0;}
 void updatePatch(const Params& patch,float bpm){
  voice.p=patch;
  voice.p.arp=0;
  voice.p.ribbon=0;
  voice.p.ribbonAction=0;
  voice.p.glide=0;
  voice.p.glideMode=0;
  voice.p.attack=std::min(patch.attack,.012f);
  voice.p.release=std::min(patch.release,.12f);
  voice.bpm=bpm;
 }
 float next(const Synth& source,double ppq,bool hostClock){
  if(source.p.ribbonAction!=1){cancel();latched=false;return 0;}
  const float gesture=source.p.ribbon;
  const int grid=4;
  const float interval=voice.sr*60.f/clamp(voice.bpm,20,400)/grid;
  if(std::abs(gesture)<.09f)latched=false;
  if(std::abs(gesture)>.24f&&!latched&&source.on&&source.note>=0){
   latched=true;
   anchor=source.note;
   direction=gesture>0?1:-1;
   remaining=3;
   bandStep=0;
   const double beatsToGrid=hostClock?1.0-(ppq*grid-std::floor(ppq*grid)):1.0;
   until=std::max<int64_t>(1,int64_t(std::llround(interval*beatsToGrid)));
  }
  if(gateSamples>0&&--gateSamples==0)voice.on=false;
  if(remaining>0&&--until<=0){
   const int repeat=4-remaining;
   const int scale=source.p.ribbonScale==0?2:source.p.ribbonScale;
   const int pitch=Synth::scalePitch(anchor,direction*repeat,scale,source.p.ribbonRoot);
   if(pitch>=0&&pitch<128){
    voice.trigger(pitch);
    bandStep=float(pitch-anchor)/12.f;
    level=.44f*std::pow(.63f,float(repeat-1));
    active=true;
    gateSamples=std::max(1,int(interval*.42f));
   }
   --remaining;
   until=std::max<int64_t>(1,int64_t(std::llround(interval)));
  }
  if(!active){if(remaining==0)bandStep=0;return 0;}
  const float sample=voice.next()*level;
  if(!voice.on&&voice.amp<.0001f){active=false;if(remaining==0)bandStep=0;}
  return sample;
 }
};
}
