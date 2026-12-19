#pragma once
#include <algorithm>
#include <array>
#include <cmath>

namespace dvd {
struct GestureLoop {
 enum Lane { x,y,ribbon,punch,cutoff,resonance,drive,triX,triY,echoX,echoY,echoHP,echoLP,chorusX,chorusY,spaceX,spaceY,bandMotion,laneCount };
 static constexpr int ticksPerBeat=96, maxFrames=16*ticksPerBeat;
 using Frame=std::array<float,laneCount>;
 struct Take {
  std::array<Frame,maxFrames> frames{};
  int length=0;
 };
 Take take;
 std::array<Frame,maxFrames> history{};
 int writeIndex=0,available=0;
 double tickRemaining=0,position=0;
 bool playing=false,preferRestored=false,baselineReady=false;
 Frame restoredBaseline{};
 unsigned generation=0;

 void stop(){
  playing=false;
  position=0;
 }
 void clearHistory(){
  writeIndex=available=0;
  tickRemaining=0;
 }
 void restore(const Take& restored){
  stop();
  clearHistory();
  take=restored;
  preferRestored=take.length>0;
  baselineReady=false;
 }
 void replay(int bars){
  if(playing){stop();return;}
  if(available>0&&!preferRestored){
   const int requested=std::clamp(bars,1,4)*4*ticksPerBeat;
   const int count=std::min(requested,available);
   const int oldest=(writeIndex+maxFrames-count)%maxFrames;
   const int padding=requested-count;
   std::fill_n(take.frames.begin(),padding,history[std::size_t(oldest)]);
   for(int tick=0;tick<count;++tick)
    take.frames[std::size_t(padding+tick)]=history[std::size_t((oldest+tick)%maxFrames)];
   take.length=requested;
   ++generation;
  }
  position=0;
  playing=take.length>0;
 }
 float progress() const {
  return playing?float(position/take.length):0.f;
 }
 Frame next(const Frame& live,double beatsPerSample){
  const double ticks=beatsPerSample*ticksPerBeat;
  if(!playing){
   if(tickRemaining<=0){
    if(preferRestored){
     if(!baselineReady){restoredBaseline=live;baselineReady=true;}
     for(int lane=0;lane<bandMotion;++lane)
      if(std::abs(live[lane]-restoredBaseline[lane])>.002f)preferRestored=false;
    }
    history[std::size_t(writeIndex)]=live;
    writeIndex=(writeIndex+1)%maxFrames;
    available=std::min(maxFrames,available+1);
    tickRemaining+=1;
   }
   tickRemaining-=ticks;
   return live;
  }
  const int tick=int(position);
  Frame value=take.frames[std::size_t(tick)];
  if(tick+1<take.length){
   const auto& nextFrame=take.frames[std::size_t(tick+1)];
   const float fraction=float(position-tick);
   for(int lane=0;lane<laneCount;++lane)
    if(lane!=punch&&lane!=bandMotion)value[lane]+=fraction*(nextFrame[lane]-value[lane]);
  }
  position+=ticks;
  if(position>=take.length)position=std::fmod(position,double(take.length));
  return value;
 }
};
}
