#include <juce_audio_utils/juce_audio_utils.h>
#include "Effects.h"
#include "GestureLoop.h"
#include <cstring>
#include <mutex>
#include <atomic>
using namespace juce;
struct Spec{const char* id;float lo,hi,def;};
static constexpr Spec specs[]={
 {"cutoff",25,16000,620},{"res",0,1,.35f},{"drive",.5f,5,1.5f},{"mix",0,1,.4f},{"pwm",.08f,.92f,.46f},{"detune",-1200,1200,7},{"env",0,5,2.2f},{"attack",.001f,1,.005f},{"decay",.02f,2,.18f},{"sustain",0,1,.45f},{"release",.01f,2,.12f},{"sh",0,4,0},{"swing",0,.45f,.12f},{"gate",.1f,1,.58f},{"volume",0,1,.58f},{"x",-1,1,0},{"y",-1,1,0},{"ribbon",-1,1,0},{"pad",0,1,0},{"gain1",0,1.5f,1},{"gain2",0,1.5f,1},{"tune1",-1200,1200,0},{"glide",0,.5f,0},{"fm",0,2,0},{"shSlew",0,.25f,0},{"shSeed",1,65535,12345},{"filterAttack",0,2,0},{"filterDecay",0,3,0},{"filterSustain",0,1,0},{"filterRelease",0,3,0},{"triMix",0,1,0},{"triTone",0,1,.5f},{"triDecay",.005f,.3f,.07f},{"echoX",0,1,.45f},{"echoY",0,1,0},{"chorusX",0,1,.35f},{"chorusY",0,1,0},{"spaceX",0,1,.45f},{"spaceY",0,1,0},{"echoHighpass",20,10000,105},{"echoLowpass",25,20000,20000},{"echoFollow",0,3,0},{"echoBandMotion",-3,3,0},{"sub",0,1,0},{"noise",0,1,0},{"keyTrack",0,1,0}};
static AudioProcessorValueTreeState::ParameterLayout layout(){
 AudioProcessorValueTreeState::ParameterLayout l;
 for(auto s:specs){NormalisableRange<float> r(s.lo,s.hi);if(String(s.id)=="shSeed")r.interval=1;if(String(s.id)=="cutoff")r.setSkewForCentre(620);l.add(std::make_unique<AudioParameterFloat>(ParameterID{s.id,1},String(s.id)=="echoBandMotion"?"Echo Band Motion":s.id,r,s.def));}
 auto add=[&](const char* id,StringArray a,int d=0){l.add(std::make_unique<AudioParameterChoice>(ParameterID{id,1},id,a,d));};
 add("wave",{"SAW","PULSE","SINE","DCO"});add("wave2",{"SAW","PULSE","SINE"});add("mode",{"PURE","IRON","FAULT"});add("arp",{"OFF","UP"});add("octaves",{"1","2","3"});add("sync",{"FREE","LOCK","NOTE"});add("rate",{"1/4","1/8","1/16","1/32"},2);
 add("oct1",{"-2","-1","0","+1","+2"},2);add("oct2",{"-2","-1","0","+1","+2"},2);
 add("hardSync",{"OFF","1 > 2","2 > 1"});add("fmRoute",{"OFF","1 > 2","2 > 1"});add("glideMode",{"ALWAYS","LEGATO"});add("repeat",{"OFF","4","8","16","32"});add("shRate",{"LINK","1/4","1/8","1/16","1/32"});add("ribbonScale",{"BEND","MAJOR","MINOR","DORIAN"});add("ribbonRoot",{"C","C#","D","D#","E","F","F#","G","G#","A","A#","B"});add("ribbonAction",{"PITCH","NOTE ECHO"});add("spaceType",{"SPRING","DIFFUSE"});add("modShape",{"S&H","SINE","TRIANGLE","RAMP","SQUARE"});add("modTarget",{"CUTOFF","PWM","DRIVE","PITCH"});add("subOct",{"-1","-2"});add("vcaMode",{"ENV","GATE"});add("punchMode",{"HOLD","TOGGLE"});add("echoBandMode",{"LIVE","PLAYBACK"});return l;
}
class Processor final:public AudioProcessor{
public:
 AudioProcessorValueTreeState state{*this,nullptr,"DVD",layout()};dvd::Synth synth;
 dvd::Effects effects;
 dvd::NoteEcho noteEcho;
 using Loop=dvd::GestureLoop;
 Loop gestureLoop;
 std::atomic<bool> replayRequested{false},gesturePlaying{false};
 std::atomic<int> gestureBars{1};
 std::atomic<float> gestureProgress{0};
 MidiKeyboardState keys;
 std::atomic<bool> strikeRequested{false};
 std::array<std::atomic<float>,4> fxActivity;
 std::atomic<float> liveNoteEcho{0},liveEchoBandwidth{4200},liveEchoHighpass{105},liveEchoLowpass{20000},liveBandMotion{0};
 std::array<std::atomic<float>,256> scope{};std::atomic<unsigned> scopePos{0};std::atomic<float> liveCut{620},liveMod{0},liveOut{0};float outPeak=0;unsigned scopeClock=0;
 Processor():AudioProcessor(BusesProperties().withOutput("Output",AudioChannelSet::stereo(),true)){for(auto& x:scope)x.store(0,std::memory_order_relaxed);for(auto& x:fxActivity)x.store(0,std::memory_order_relaxed);setCurrentProgram(5);}
 const String getName()const override{return JucePlugin_Name;}
 bool acceptsMidi()const override{return true;}bool producesMidi()const override{return false;}bool isMidiEffect()const override{return false;}double getTailLengthSeconds()const override{return 18;}
 int getNumPrograms()override{return 14;}int getCurrentProgram()override{return program;}
 const String getProgramName(int i)override{return StringArray{"Electro Pulse","Riot Bass","Knarz","Rubber Bass","Circuit Fault","Raw Circuit","Electro Wire","Electro Square","Sync Stab","Glide Circuit","Clockwork","FM Grit","House Tri-Saw","Spring Steps"}[i];}
 void changeProgramName(int,const String&)override{}
 void setCurrentProgram(int i)override{
  if(i<0||i>=14)return;program=i;for(auto s:specs)set(s.id,s.def);
  set("wave",i==0?3:0);set("wave2",i==3?1:0);set("mode",i==4?2:i==0?0:1);set("arp",i==0?1:0);set("octaves",0);set("sync",i==0?1:0);set("rate",2);set("oct1",2);set("oct2",2);set("hardSync",0);set("fmRoute",0);set("glideMode",0);set("repeat",0);set("shRate",0);set("ribbonScale",0);set("ribbonRoot",0);set("ribbonAction",0);set("spaceType",0);set("modShape",0);set("modTarget",0);set("punchMode",0);set("echoBandMode",0);set("subOct",0);set("vcaMode",0);
  set("cutoff", i==0?470:i==1?950:i==2?290:i==3?350:1200);set("res",i==2?.85f:i==3?.7f:.45f);set("drive",i==4?4.7f:i==1?3.5f:1.6f);set("sh",i==0?1.6f:i==4?2.3f:0);set("detune",i==1?-1200:9);
  // Reference-fitted single stable 50% pulse. MIDI controls the groove; S&H colours held notes.
  if(i==7){set("wave",3);set("mode",0);set("gain1",1);set("gain2",0);set("mix",0);set("pwm",.5f);set("cutoff",1550);set("res",.65f);set("drive",1.2f);set("env",0);set("attack",.001f);set("decay",.12f);set("sustain",1);set("release",.01f);set("sh",2);set("sync",1);set("rate",2);set("arp",0);set("volume",.75f);}
  if(i==6){set("wave",3);set("wave2",1);set("mode",1);set("cutoff",560);set("res",.67f);set("drive",1.25f);set("mix",.28f);set("detune",-1200);set("pwm",.35f);set("env",2.0f);set("decay",.135f);set("sustain",.55f);set("release",.065f);set("arp",1);set("sync",1);set("rate",2);set("sh",.85f);set("gate",.52f);set("swing",.06f);}
  if(i==8){set("hardSync",1);set("oct2",3);set("detune",510);set("mix",.85f);set("cutoff",800);set("env",2.4f);set("res",.42f);set("drive",1.9f);set("decay",.12f);}
  if(i==9){set("glide",.12f);set("glideMode",1);set("wave",1);set("pwm",.37f);set("oct2",1);set("mix",.28f);set("cutoff",430);set("res",.58f);set("sustain",.78f);}
  if(i==10){set("wave",3);set("gain2",0);set("mix",0);set("mode",0);set("pwm",.5f);set("cutoff",1250);set("res",.68f);set("drive",1.2f);set("env",0);set("sustain",1);set("sh",2.1f);set("sync",1);set("repeat",3);set("shRate",3);set("shSlew",.005f);set("arp",1);set("gate",.8f);}
  if(i==11){set("fmRoute",2);set("fm",.42f);set("wave2",2);set("oct2",3);set("mix",.12f);set("cutoff",1300);set("mode",2);set("res",.32f);set("drive",1.5f);set("env",1.3f);}
  if(i==12){set("wave",2);set("mix",.18f);set("oct2",1);set("cutoff",610);set("env",1.3f);set("triMix",.64f);set("triTone",.45f);set("triDecay",.063f);set("drive",1.6f);set("sustain",.66f);set("volume",.56f);}
  if(i==13){set("wave",3);set("pwm",.44f);set("cutoff",740);set("ribbonScale",3);set("ribbonAction",1);set("echoFollow",2);set("echoHighpass",180);set("echoLowpass",2800);set("spaceY",.38f);set("spaceX",.57f);set("echoY",.24f);set("chorusY",.20f);set("release",.085f);}
  if(i==5){set("cutoff",720);set("res",.52f);set("drive",2.4f);set("mix",.48f);set("detune",-7);set("env",2.5f);set("sustain",.62f);set("decay",.23f);set("volume",.65f);}
 }
 void set(const char* id,float v){if(auto* p=state.getParameter(id))p->setValueNotifyingHost(p->convertTo0to1(v));}
 float get(const char* id){return state.getRawParameterValue(id)->load();}
 int choice(const char* id){auto* c=dynamic_cast<AudioParameterChoice*>(state.getParameter(id));return c?c->getIndex():0;}
 void prepareToPlay(double sr,int)override{synth.prepare(float(sr));effects.prepare(float(sr));noteEcho.prepare(float(sr));gestureLoop.stop();gestureLoop.clearHistory();setLatencySamples(11);}
 void releaseResources()override{synth.panic();noteEcho.cancel();}
 bool isBusesLayoutSupported(const BusesLayout& l)const override{return l.getMainOutputChannelSet()==AudioChannelSet::mono()||l.getMainOutputChannelSet()==AudioChannelSet::stereo();}
 void processBlock(AudioBuffer<float>& buf,MidiBuffer& midi)override{
  ScopedNoDenormals no;buf.clear();keys.processNextMidiBuffer(midi,0,buf.getNumSamples(),true);auto& p=synth.p;
#define P(id) p.id=get(#id)
  P(cutoff);P(res);P(drive);P(mix);P(pwm);P(detune);P(env);P(attack);P(decay);P(sustain);P(release);P(sh);P(swing);P(gate);P(volume);P(x);P(y);P(ribbon);P(pad);P(gain1);P(gain2);P(tune1);P(glide);P(fm);P(shSlew);P(shSeed);P(filterAttack);P(filterDecay);P(filterSustain);P(filterRelease);P(triMix);P(triTone);P(triDecay);P(sub);P(noise);P(keyTrack);p.subOct=choice("subOct");p.vcaMode=choice("vcaMode");p.ribbonAction=choice("ribbonAction");p.modShape=choice("modShape");p.modTarget=choice("modTarget");
  p.wave=choice("wave");p.wave2=choice("wave2");p.mode=choice("mode");p.arp=choice("arp");p.sync=choice("sync");p.oct1=choice("oct1")-2;p.oct2=choice("oct2")-2;p.hardSync=choice("hardSync");p.fmRoute=choice("fmRoute");p.glideMode=choice("glideMode");p.repeat=choice("repeat");p.shRate=choice("shRate");p.ribbonScale=choice("ribbonScale");p.ribbonRoot=choice("ribbonRoot");
#undef P
  p.octaves=1+choice("octaves");p.rate=1<<choice("rate");
  dvd::EffectControls fx{get("echoX"),get("echoY"),get("chorusX"),get("chorusY"),get("spaceX"),get("spaceY"),choice("spaceType")==1,get("echoHighpass"),get("echoLowpass")};
  const bool playBandAutomation=choice("echoBandMode")==1;
  const float echoFollow=get("echoFollow");
  const float recordedBandMotion=get("echoBandMotion");
  bool hostClock=false;
  double startPpq=0;
  if(auto* ph=getPlayHead())if(auto pos=ph->getPosition()){
   if(auto b=pos->getBpm())synth.bpm=float(jlimit(20.,400.,*b));
   if(pos->getIsPlaying())if(auto ppq=pos->getPpqPosition()){startPpq=*ppq;hostClock=true;}
  }
  if(previousHostClock&&!hostClock)noteEcho.cancel();
  previousHostClock=hostClock;
  noteEcho.updatePatch(p,synth.bpm);
  Loop::Frame live{p.x,p.y,p.ribbon,p.pad,p.cutoff,p.res,p.drive,p.triTone,p.triMix,
                   fx.echoX,fx.echoY,fx.echoHighpass,fx.echoLowpass,fx.chorusX,fx.chorusY,fx.spaceX,fx.spaceY,0};
  syncGestureState();
  if(replayRequested.exchange(false,std::memory_order_relaxed))gestureLoop.replay(gestureBars.load(std::memory_order_relaxed));
  auto event=midi.begin();
  const double ppqPerSample=double(synth.bpm)/(60*synth.sr);
  bool strike=buf.getNumSamples()>0&&strikeRequested.exchange(false,std::memory_order_relaxed);
  std::array<float,4> peaks{};
  float echoPeak=0;
  for(int i=0;i<buf.getNumSamples();++i){
   while(event!=midi.end()&&(*event).samplePosition<=i){
    const auto m=(*event).getMessage();
    if(m.isNoteOn())synth.midi(m.getNoteNumber(),true);
    else if(m.isNoteOff())synth.midi(m.getNoteNumber(),false);
    else if(m.isAllNotesOff()||m.isAllSoundOff()){synth.panic();noteEcho.cancel();}
    ++event;
   }
   live[Loop::bandMotion]=playBandAutomation?recordedBandMotion:echoFollow*noteEcho.bandStep;
   const auto motion=gestureLoop.next(live,ppqPerSample);
   if(gestureLoop.playing){
    p.x=motion[Loop::x];p.y=motion[Loop::y];p.ribbon=motion[Loop::ribbon];p.pad=motion[Loop::punch];
    p.cutoff=motion[Loop::cutoff];p.res=motion[Loop::resonance];p.drive=motion[Loop::drive];
    p.triTone=motion[Loop::triX];p.triMix=motion[Loop::triY];
    noteEcho.voice.p.x=p.x;noteEcho.voice.p.y=p.y;noteEcho.voice.p.pad=p.pad;
    noteEcho.voice.p.cutoff=p.cutoff;noteEcho.voice.p.res=p.res;noteEcho.voice.p.drive=p.drive;
    noteEcho.voice.p.triTone=p.triTone;noteEcho.voice.p.triMix=p.triMix;
    fx.echoX=motion[Loop::echoX];fx.echoY=motion[Loop::echoY];
    fx.echoHighpass=motion[Loop::echoHP];fx.echoLowpass=motion[Loop::echoLP];
    fx.chorusX=motion[Loop::chorusX];fx.chorusY=motion[Loop::chorusY];
    fx.spaceX=motion[Loop::spaceX];fx.spaceY=motion[Loop::spaceY];
   }
   const double ppq=startPpq+i*ppqPerSample;
   if(hostClock&&p.sync==1)synth.clockHost(ppq);
   const float dry=synth.next();
   const float notes=noteEcho.next(synth,ppq,hostClock);
   fx.echoBandShift=gestureLoop.playing?motion[Loop::bandMotion]:(playBandAutomation?recordedBandMotion:echoFollow*noteEcho.bandStep);
   const auto stereo=effects.next(dvd::clamp(dry+notes,-.98f,.98f),synth.bpm,fx,strike&&i==0);
   peaks[0]=std::max(peaks[0],synth.triMeter);
   for(std::size_t k=0;k<effects.activity.size();++k)peaks[k+1]=std::max(peaks[k+1],effects.activity[k]);
   echoPeak=std::max(echoPeak,std::abs(notes));
   const float mid=.5f*(stereo[0]+stereo[1]);
   outPeak=std::max(outPeak,std::abs(mid));
   if(++scopeClock>=4){
    scopeClock=0;
    const unsigned n=scopePos.load(std::memory_order_relaxed);
    scope[n%scope.size()].store(mid,std::memory_order_relaxed);
    scopePos.store(n+1,std::memory_order_release);
   }
   buf.setSample(0,i,buf.getNumChannels()==1?mid:stereo[0]);
   if(buf.getNumChannels()>1)buf.setSample(1,i,stereo[1]);
  }
  gesturePlaying.store(gestureLoop.playing,std::memory_order_relaxed);
  gestureProgress.store(gestureLoop.progress(),std::memory_order_relaxed);
  syncGestureState();
  for(std::size_t k=0;k<peaks.size();++k)
   fxActivity[k].store(std::max(peaks[k],fxActivity[k].load(std::memory_order_relaxed)*.88f),std::memory_order_relaxed);
  liveNoteEcho.store(std::max(echoPeak,liveNoteEcho.load(std::memory_order_relaxed)*.88f),std::memory_order_relaxed);
  liveBandMotion.store(fx.echoBandShift,std::memory_order_relaxed);
  liveEchoHighpass.store(effects.echoHighpass,std::memory_order_relaxed);
  liveEchoLowpass.store(effects.echoLowpass,std::memory_order_relaxed);
  liveEchoBandwidth.store(effects.echoBandwidth,std::memory_order_relaxed);
  liveOut.store(std::max(outPeak,liveOut.load(std::memory_order_relaxed)*.85f),std::memory_order_relaxed);outPeak=0;
  liveCut.store(synth.cut,std::memory_order_relaxed);liveMod.store(synth.shValue,std::memory_order_relaxed);
 }
 bool hasEditor()const override{return true;}AudioProcessorEditor* createEditor()override;
 void getStateInformation(MemoryBlock& b)override{
  auto snapshot=state.copyState();
  for(auto child:snapshot)if(child.getProperty("id").toString()=="ribbon")child.setProperty("value",0.f,nullptr);
  {
   const std::lock_guard<std::mutex> guard(gestureMutex);
   if(savedTake.length){
    MemoryBlock data(savedTake.frames.data(),std::size_t(savedTake.length)*sizeof(Loop::Frame));
    snapshot.setProperty("gestureV1",data.toBase64Encoding(),nullptr);
   }
  }
  snapshot.setProperty("gestureBars",gestureBars.load(std::memory_order_relaxed),nullptr);
  auto xml=snapshot.createXml();
  copyXmlToBinary(*xml,b);
 }
 void setStateInformation(const void* data,int bytes)override{
  auto xml=getXmlFromBinary(data,bytes);
  if(!xml||!xml->hasTagName(state.state.getType()))return;
  auto snapshot=ValueTree::fromXml(*xml);
  for(auto child:snapshot)if(child.getProperty("id").toString()=="ribbon")child.setProperty("value",0.f,nullptr);
  const int bars=int(snapshot.getProperty("gestureBars",1));
  gestureBars.store(bars==2||bars==4?bars:1,std::memory_order_relaxed);
  const auto encoded=snapshot.getProperty("gestureV1").toString();
  snapshot.removeProperty("gestureV1",nullptr);
  snapshot.removeProperty("gestureBars",nullptr);
  state.replaceState(snapshot);
  {
   const std::lock_guard<std::mutex> guard(gestureMutex);
   savedTake.length=0;
   MemoryBlock raw;
   if(encoded.length()<int(sizeof(savedTake.frames)*2)&&raw.fromBase64Encoding(encoded)&&
      raw.getSize()>0&&raw.getSize()<=sizeof(savedTake.frames)&&raw.getSize()%(4*Loop::ticksPerBeat*sizeof(Loop::Frame))==0){
    std::memcpy(savedTake.frames.data(),raw.getData(),raw.getSize());
    savedTake.length=int(raw.getSize()/sizeof(Loop::Frame));
    constexpr Loop::Frame minimum{-1,-1,-1,0,25,0,.5f,0,0,0,0,20,25,0,0,0,0,-3};
    constexpr Loop::Frame maximum{1,1,1,1,16000,1,5,1,1,1,1,10000,20000,1,1,1,1,3};
    for(int tick=0;tick<savedTake.length;++tick)
     for(int lane=0;lane<Loop::laneCount;++lane){
      auto& value=savedTake.frames[std::size_t(tick)][std::size_t(lane)];
      value=std::isfinite(value)?dvd::clamp(value,minimum[lane],maximum[lane]):minimum[lane];
     }
   }
   restoreGesture.store(true,std::memory_order_release);
  }
 }
private:
 int program=0;
 bool previousHostClock=false;
 std::mutex gestureMutex;
 Loop::Take savedTake;
 std::atomic<bool> restoreGesture{false};
 unsigned savedGeneration=0;
 void syncGestureState(){
  if(!restoreGesture.load(std::memory_order_acquire)&&savedGeneration==gestureLoop.generation)return;
  const std::unique_lock<std::mutex> guard(gestureMutex,std::try_to_lock);
  if(!guard.owns_lock())return;
  if(restoreGesture.exchange(false,std::memory_order_acq_rel))gestureLoop.restore(savedTake);
  else savedTake=gestureLoop.take;
  savedGeneration=gestureLoop.generation;
 }
};
class XY final:public Component{
 Processor& p;
public:XY(Processor& x):p(x){}
 void paint(Graphics& g)override{g.fillAll(Colour(0xffe6e8e5));g.setColour(Colours::darkgrey);auto b=getLocalBounds().reduced(8);g.drawRect(b);g.drawLine(float(b.getCentreX()),float(b.getY()),float(b.getCentreX()),float(b.getBottom()));g.drawLine(float(b.getX()),float(b.getCentreY()),float(b.getRight()),float(b.getCentreY()));g.setColour(Colour(0xffdb4d28));g.fillEllipse(b.getCentreX()+p.get("x")*b.getWidth()*.5f-6,b.getCentreY()-p.get("y")*b.getHeight()*.5f-6,12,12);}
 void mouseDown(const MouseEvent& e)override{mouseDrag(e);}void mouseDrag(const MouseEvent& e)override{p.set("x",jlimit(-1.f,1.f,2.f*e.position.x/getWidth()-1));p.set("y",jlimit(-1.f,1.f,1-2.f*e.position.y/getHeight()));repaint();}
};
class EffectPad final:public Component,private Timer{
 Processor& processor;
 const char* xId;
 const char* yId;
 String title,xAxis,yAxis;
 Colour accent;
 int slot;
 bool gesturing=false;
 float trail=0;
 void update(const MouseEvent& e){
  const auto grid=getLocalBounds().toFloat().reduced(12).withTrimmedTop(32).withTrimmedBottom(36);
  processor.set(xId,jlimit(0.f,1.f,(e.position.x-grid.getX())/grid.getWidth()));
  processor.set(yId,jlimit(0.f,1.f,(grid.getBottom()-e.position.y)/grid.getHeight()));
  repaint();
 }
public:
 EffectPad(Processor& p,const char* x,const char* y,String name,String horizontal,String vertical,Colour c,int channel)
  :processor(p),xId(x),yId(y),title(name),xAxis(horizontal),yAxis(vertical),accent(c),slot(channel){
  setTitle(title);
 }
 ~EffectPad()override{endGesture();}
 void visibilityChanged()override{if(isShowing())startTimerHz(30);else stopTimer();}
 void timerCallback()override{
  trail=std::max(trail*.84f,jlimit(0.f,1.f,processor.fxActivity[slot].load(std::memory_order_relaxed)*4.f));
  repaint();
 }
 void endGesture(){
  if(!gesturing)return;
  gesturing=false;
  processor.state.getParameter(xId)->endChangeGesture();
  processor.state.getParameter(yId)->endChangeGesture();
 }
 void mouseDown(const MouseEvent& e)override{
  if(e.mods.isPopupMenu())return;
  gesturing=true;
  processor.state.getParameter(xId)->beginChangeGesture();
  processor.state.getParameter(yId)->beginChangeGesture();
  update(e);
 }
 void mouseDrag(const MouseEvent& e)override{if(gesturing)update(e);}
 void mouseUp(const MouseEvent&)override{endGesture();}
 void mouseDoubleClick(const MouseEvent& e)override{
  if(e.mods.isPopupMenu())return;
  const bool wasDragging=gesturing;
  endGesture();
  auto* wet=processor.state.getParameter(yId);
  wet->beginChangeGesture();processor.set(yId,0);wet->endChangeGesture();
  if(wasDragging)repaint();
 }
 void paint(Graphics& g)override{
  const auto shell=getLocalBounds().toFloat().reduced(1);
  g.setColour(Colour(0xff171b18));g.fillRoundedRectangle(shell,7);
  g.setColour(accent);g.setFont(18.f);
  g.drawText(title,12,7,getWidth()-24,27,Justification::centredLeft);
  const auto grid=getLocalBounds().toFloat().reduced(12).withTrimmedTop(32).withTrimmedBottom(36);
  const float x=processor.get(xId),y=processor.get(yId);
  g.setColour(Colour(0xff39433b));
  for(int i=0;i<=6;++i)g.drawVerticalLine(int(grid.getX()+grid.getWidth()*i/6),grid.getY(),grid.getBottom());
  for(int i=0;i<=4;++i)g.drawHorizontalLine(int(grid.getY()+grid.getHeight()*i/4),grid.getX(),grid.getRight());
  const float px=grid.getX()+x*grid.getWidth(),py=grid.getBottom()-y*grid.getHeight();
  {
   Graphics::ScopedSaveState saved(g);
   g.reduceClipRegion(grid.toNearestInt());
   Path response;
   for(int i=0;i<120;++i){
    const float t=float(i)/119.f;
    float wave=0;
    if(slot==0){const float saw=2.f*std::fmod(t*3.f,1.f)-1.f;wave=std::tanh(saw*(2.f+5.f*y))-.45f*saw;}
    if(slot==1)wave=std::sin(t*(15.f+36.f*x))*std::exp(-t*(6.f-4.f*y));
    if(slot==2)wave=.65f*std::sin(t*(14.f+14.f*x))+.30f*std::sin(t*(17.f+19.f*x)+y*3.f);
    if(slot==3)wave=std::sin(t*(52.f+88.f*x)+t*t*62.f)*std::exp(-t*(3.4f-y*2.7f));
    const float yy=grid.getCentreY()-wave*grid.getHeight()*(.09f+.25f*trail);
    if(i==0)response.startNewSubPath(grid.getX(),yy);
    else response.lineTo(grid.getX()+t*grid.getWidth(),yy);
   }
   g.setColour(accent.withAlpha(.25f+.57f*trail));g.strokePath(response,PathStrokeType(1.7f));
   for(int ring=1;ring<=4;++ring){
    const float radius=8.f+ring*(5.f+trail*13.f);
    g.setColour(accent.withAlpha(.12f+trail*.22f));
    g.drawEllipse(px-radius,py-radius,2*radius,2*radius,1.4f);
   }
  }
  g.setColour(accent);g.fillEllipse(px-4,py-4,8,8);
  g.setColour(Colour(0xffe6eadb));g.setFont(12.f);
  g.drawText(xAxis+" "+String(x*100,0)+"%   /   "+yAxis+" "+String(y*100,0)+"%",12,getHeight()-34,getWidth()-24,22,Justification::centredLeft);
 }
};

class EchoFilter final : public Component, public SettableTooltipClient, private Timer{
 Processor& processor;
 enum Drag { none, low, high, band };
 Drag drag=none;
 float anchor=0,initialLow=0,initialHigh=0;
 static constexpr float minHz=20.f,maxHz=20000.f,minRatio=1.122462f;
 Rectangle<float> plot() const{return getLocalBounds().toFloat().reduced(12).withTrimmedTop(19).withTrimmedBottom(19);}
 static float proportion(float hz){return std::log(hz/minHz)/std::log(maxHz/minHz);}
 float hzAt(float pixel) const{
  const auto r=plot();
  return minHz*std::pow(maxHz/minHz,jlimit(0.f,1.f,(pixel-r.getX())/r.getWidth()));
 }
 float pixelAt(float hz) const{const auto r=plot();return r.getX()+r.getWidth()*proportion(hz);}
 void gesture(bool begin){
  for(const auto* id:{"echoHighpass","echoLowpass"})if(drag==band||(drag==low&&String(id)=="echoHighpass")||(drag==high&&String(id)=="echoLowpass")){
   auto* param=processor.state.getParameter(id);
   if(begin)param->beginChangeGesture();else param->endChangeGesture();
  }
 }
 static String hzLabel(float hz){
  return hz>=1000.f?String(hz/1000.f,1)+" kHz":String(hz,0)+" Hz";
 }
public:
 explicit EchoFilter(Processor& p):processor(p){setTitle("Echo feedback filters");setTooltip("Drag either edge to set the cutoff. Drag inside the band to move both cutoffs.");}
 ~EchoFilter() override{gesture(false);}
 void visibilityChanged() override{if(isShowing())startTimerHz(30);else stopTimer();}
 void timerCallback() override{repaint();}
 void mouseDown(const MouseEvent& e) override{
  if(!e.mods.isLeftButtonDown())return;
  initialLow=processor.get("echoHighpass");initialHigh=processor.get("echoLowpass");
  const float x=e.position.x;
  const float left=pixelAt(initialLow),right=pixelAt(initialHigh);
  const float leftDistance=std::abs(x-left),rightDistance=std::abs(x-right);
  if(std::min(leftDistance,rightDistance)<10.f||x<left||x>right)drag=leftDistance<rightDistance?low:high;
  else drag=band;
  anchor=hzAt(x);
  gesture(true);
  if(x<left-10.f||x>right+10.f)mouseDrag(e);
 }
 void mouseDrag(const MouseEvent& e) override{
  const float target=hzAt(e.position.x);
  if(drag==low)processor.set("echoHighpass",jlimit(minHz,std::max(minHz,std::min(10000.f,processor.get("echoLowpass")/minRatio)),target));
  if(drag==high)processor.set("echoLowpass",jlimit(std::max(25.f,processor.get("echoHighpass")*minRatio),maxHz,target));
  if(drag==band){
   const float factor=jlimit(std::max(minHz/initialLow,25.f/initialHigh),std::min(10000.f/initialLow,maxHz/initialHigh),target/anchor);
   processor.set("echoHighpass",initialLow*factor);
   processor.set("echoLowpass",initialHigh*factor);
  }
  repaint();
 }
 void mouseUp(const MouseEvent&) override{gesture(false);drag=none;}
 void paint(Graphics& g) override{
  const auto r=plot();
  const float hp=processor.get("echoHighpass"),lp=processor.get("echoLowpass");
  const float actual=processor.liveEchoBandwidth.load(std::memory_order_relaxed);
  const float actualHp=processor.liveEchoHighpass.load(std::memory_order_relaxed);
  const float actualLp=processor.liveEchoLowpass.load(std::memory_order_relaxed);
  const Colour gold(0xfff5d875);
  g.setColour(Colour(0xff171b18));g.fillRoundedRectangle(getLocalBounds().toFloat().reduced(1),5);
  g.setFont(11.f);g.setColour(gold);
  g.drawText("FEEDBACK BAND",12,4,getWidth()-24,16,Justification::centredLeft);
  g.setColour(Colour(0xff384438));
  for(float freq:{50.f,100.f,250.f,500.f,1000.f,2500.f,5000.f,10000.f})
   g.drawVerticalLine(int(pixelAt(freq)),r.getY(),r.getBottom());
  for(int row=0;row<3;++row)g.drawHorizontalLine(int(r.getY()+r.getHeight()*row*.5f),r.getX(),r.getRight());
  const float lowX=pixelAt(hp),highX=pixelAt(lp);
  g.setColour(gold.withAlpha(.12f));
  if(highX>lowX)g.fillRect(lowX,r.getY(),highX-lowX,r.getHeight());
  Path response;
  for(int i=0;i<100;++i){
   const float fraction=float(i)/99.f;
   const float hz=minHz*std::pow(maxHz/minHz,fraction);
   const float db=-10.f*std::log10((1.f+std::pow(actualHp/hz,2.f))*(1.f+std::pow(hz/actual,2.f)));
   const float x=r.getX()+r.getWidth()*fraction;
   const float y=r.getY()+r.getHeight()*jlimit(0.f,1.f,-db/36.f);
   if(i==0)response.startNewSubPath(x,y);else response.lineTo(x,y);
  }
  g.setColour(gold);g.strokePath(response,PathStrokeType(1.5f));
  for(float x:{lowX,highX}){
   g.setColour(gold.withAlpha(.66f));g.drawLine(x,r.getY(),x,r.getBottom(),1.f);
   g.setColour(gold);g.fillEllipse(x-3,r.getCentreY()-3,6,6);
  }
  g.setColour(Colour(0xffe6eadb));
  g.drawText(hzLabel(actualHp)+"  —  "+hzLabel(actualLp),12,getHeight()-21,getWidth()-24,17,Justification::centredLeft);
 }
};

class SignalField final:public Component,private Timer{
 Processor& p;
public:
 SignalField(Processor& proc):p(proc){startTimerHz(30);}
 void timerCallback()override{repaint();}
 void paint(Graphics& g)override{
  auto bounds=getLocalBounds().toFloat();g.fillAll(Colour(0xff171b18));g.setColour(Colour(0xffb7c4a5));g.setFont(14.f);g.drawText("SIGNAL FIELD / OUTPUT",8,5,getWidth()-16,22,Justification::centredLeft);
  auto r=bounds.reduced(12);r.removeFromTop(25);r.removeFromBottom(30);
  g.setColour(Colour(0xff384438));for(int i=0;i<=12;++i)g.drawVerticalLine(int(r.getX()+r.getWidth()*i/12),r.getY(),r.getBottom());for(int i=0;i<=6;++i)g.drawHorizontalLine(int(r.getY()+r.getHeight()*i/6),r.getX(),r.getRight());
  unsigned n=p.scopePos.load(std::memory_order_acquire);Path trace;for(unsigned i=0;i<256;++i){float y=p.scope[(n+i)%256].load(std::memory_order_relaxed);float x=r.getX()+r.getWidth()*i/255.f;float py=r.getCentreY()-y*r.getHeight()*.47f;if(i==0)trace.startNewSubPath(x,py);else trace.lineTo(x,py);}
  g.setColour(Colour(0xffd5ecab));g.strokePath(trace,PathStrokeType(1.7f));
  g.setColour(Colour(0xffdb4d28));float m=p.liveMod.load();g.fillRect(r.getCentreX()+std::min(0.f,m)*r.getWidth()*.5f,r.getBottom()+8,std::abs(m)*r.getWidth()*.5f,4.f);
  const float noteGlow=jlimit(0.f,1.f,p.liveNoteEcho.load(std::memory_order_relaxed)*6.f);
  g.setColour(Colour(0xfff7ab73).withAlpha(.25f+.75f*noteGlow));
  g.drawText("NOTE ECHO",getWidth()-100,5,90,22,Justification::centredRight);
  if(p.gesturePlaying.load(std::memory_order_relaxed)){
   g.setColour(Colour(0xfff5d875));
   g.fillRect(r.getX(),r.getBottom()+2,r.getWidth()*p.gestureProgress.load(std::memory_order_relaxed),2.f);
  }
  g.setColour(Colour(0xffb7c4a5));g.setFont(12.f);g.drawText("CUTOFF "+String(p.liveCut.load(),0)+" Hz   MOD "+String(m,2)+"   ECHO "+String(p.liveBandMotion.load()*12,1)+" st",8,getHeight()-20,getWidth()-16,17,Justification::centredLeft);
 }
};
class InstrumentLook final : public LookAndFeel_V4{
public:
 Label* createSliderTextBox(Slider& slider) override{
  auto* box=LookAndFeel_V4::createSliderTextBox(slider);
  box->setColour(Label::backgroundColourId,Colour(0xfffaf8ef));
  box->setColour(Label::textColourId,Colour(0xff101513));
  box->setColour(Label::backgroundWhenEditingColourId,Colour(0xfffaf8ef));
  box->setColour(Label::textWhenEditingColourId,Colour(0xff101513));
  box->setColour(TextEditor::backgroundColourId,Colour(0xfffaf8ef));
  box->setColour(TextEditor::textColourId,Colour(0xff101513));
  return box;
 }
};

// The 0.3 control surface, kept as the EXTRA page (effects, gesture loop, tri-saw, every parameter).
class ClassicPanel final:public Component,private Timer{
 Processor& p;InstrumentLook lf;OwnedArray<Slider> knobs;OwnedArray<Label> labels;OwnedArray<ComboBox> combos;StringArray knobIds,comboIds;
 std::vector<std::unique_ptr<AudioProcessorValueTreeState::SliderAttachment>> sa;
 std::vector<std::unique_ptr<AudioProcessorValueTreeState::ComboBoxAttachment>> ca;
 MidiKeyboardComponent keyboard;XY xy;SignalField field;ComboBox presets;
 TextButton pad{"PUNCH"},effectPage{"FX / PLAY"},strike{"STRIKE"},recordBand{"REC BAND"},replayGesture{"REPLAY"};
 ComboBox captureLength;
 bool punchHeld=false,recordingBand=false;
 float lastRecordedBand=0;
 Component rack;
 EffectPad tri{p,"triTone","triMix","TRI-SAW","TONE","AMOUNT",Colour(0xffffa270),0};
 EchoFilter echoFilter{p};
 EffectPad echo{p,"echoX","echoY","ECHO","TIME","REGEN",Colour(0xfff5d875),1};
 EffectPad chorus{p,"chorusX","chorusY","CHORUS","MOTION","MIX",Colour(0xff9ad5b2),2};
 EffectPad space{p,"spaceX","spaceY","SPACE","TENSION","MIX",Colour(0xffbba9fa),3};
 bool showEffects=false;
public:std::function<void()> onBack;TextButton back{"< PANEL"};
 ClassicPanel(Processor& proc):p(proc),keyboard(p.keys,MidiKeyboardComponent::horizontalKeyboard),xy(p),field(p){
  lf.setColour(Slider::rotarySliderFillColourId,Colour(0xffdb4d28));lf.setColour(Slider::rotarySliderOutlineColourId,Colour(0xffaeb3ae));lf.setColour(Slider::textBoxTextColourId,Colour(0xff171b18));lf.setColour(Slider::textBoxBackgroundColourId,Colour(0xfffaf8ef));lf.setColour(Slider::textBoxOutlineColourId,Colour(0xff777b72));lf.setColour(Label::textColourId,Colour(0xff171b18));lf.setColour(Label::textWhenEditingColourId,Colour(0xff171b18));lf.setColour(TextEditor::textColourId,Colour(0xff171b18));lf.setColour(TextEditor::backgroundColourId,Colour(0xfffaf8ef));lf.setColour(ComboBox::backgroundColourId,Colour(0xffe6e8e5));lf.setColour(ComboBox::textColourId,Colours::black);setLookAndFeel(&lf);
  for(auto s:specs){const auto param=String(s.id);
   if(param=="x"||param=="y"||param=="pad"||param=="triMix"||param=="triTone"||param=="echoBandMotion"||(param.startsWith("echo")&&param!="echoFollow")||param.startsWith("chorus")||param.startsWith("space"))continue;auto* k=knobs.add(new Slider);knobIds.add(s.id);k->setSliderStyle(String(s.id)=="cutoff"?Slider::RotaryHorizontalVerticalDrag:Slider::LinearHorizontal);k->setColour(Slider::textBoxTextColourId,Colour(0xff101513));
   k->setColour(Slider::textBoxBackgroundColourId,Colour(0xfffaf8ef));
   k->setTextBoxStyle(Slider::TextBoxRight,false,68,20);
   auto id=String(s.id);
   if(id=="ribbon"){k->setTextBoxStyle(Slider::NoTextBox,true,0,0);k->onDragEnd=[k]{k->setValue(0,sendNotificationSync);};}
   else if(id=="detune"||id=="tune1") k->setTextValueSuffix(" ct");
   else if(id=="cutoff") k->setTextValueSuffix(" Hz");
   else if(id=="attack"||id=="decay"||id=="release"||id=="glide"||id=="shSlew"||id=="triDecay"||id.startsWith("filter")&&id!="filterSustain") k->setTextValueSuffix(" ms");
   else if(id=="pwm"||id=="sustain"||id=="filterSustain"||id=="mix"||id=="res"||id=="volume"||id=="gain1"||id=="gain2"||id=="swing"||id=="gate") k->setTextValueSuffix(" %");addAndMakeVisible(k);auto* l=labels.add(new Label({},String(s.id)=="gain1"?"VCO 1 GAIN":String(s.id)=="gain2"?"VCO 2 GAIN":id=="mix"?"VCO BLEND":id=="detune"?"VCO 2 TUNE":id=="tune1"?"VCO 1 TUNE":id=="echoFollow"?"NOTE FOLLOW":id=="sh"?"MOD DEPTH":id=="filterAttack"?"ATTACK":id=="filterDecay"?"DECAY":id=="filterSustain"?"SUSTAIN":id=="filterRelease"?"RELEASE":id.toUpperCase()));l->setJustificationType(Justification::centred);l->setColour(Label::textColourId,Colours::black);addAndMakeVisible(l);sa.push_back(std::make_unique<AudioProcessorValueTreeState::SliderAttachment>(p.state,s.id,*k));
   // Attachments install parameter text conversion, so apply engineering units afterwards.
   const bool linked=id=="filterDecay"||id=="filterRelease";
   const bool time=k->getTextValueSuffix()==" ms",percent=k->getTextValueSuffix()==" %";
   const int places=(id=="cutoff"||id=="detune"||id=="tune1"||id=="shSeed"||time||percent)?0:2;
   if(id!="ribbon"){
    k->textFromValueFunction=[time,percent,places,linked,suffix=k->getTextValueSuffix()](double value){
     if(linked&&value==0)return String("LINK");
     return String(value*(time?1000:percent?100:1),places)+suffix;
    };
    k->valueFromTextFunction=[time,percent](const String& value){return value.getDoubleValue()/(time?1000:percent?100:1);};
    k->updateText();
   }
  }
  for(auto id:{"wave","wave2","mode","arp","octaves","sync","rate","oct1","oct2","hardSync","fmRoute","glideMode","repeat","shRate","ribbonScale","ribbonRoot","ribbonAction","spaceType","modShape","modTarget","punchMode","echoBandMode"}){auto* c=combos.add(new ComboBox);comboIds.add(id);auto* choice=dynamic_cast<AudioParameterChoice*>(p.state.getParameter(id));c->addItemList(choice->choices,1);c->setTooltip(String(id)=="wave"?"VCO 1 waveform (set MIX left or turn GAIN 2 down to solo)":String(id)=="mode"?"PURE: headroom / IRON: original analog drive / FAULT: asymmetric overload":id);addAndMakeVisible(c);ca.push_back(std::make_unique<AudioProcessorValueTreeState::ComboBoxAttachment>(p.state,id,*c));}
  for(int i=0;i<p.getNumPrograms();++i)presets.addItem(p.getProgramName(i),i+1);presets.setSelectedId(p.getCurrentProgram()+1,dontSendNotification);presets.onChange=[this]{p.setCurrentProgram(presets.getSelectedId()-1);};addAndMakeVisible(presets);addAndMakeVisible(keyboard);addAndMakeVisible(xy);addAndMakeVisible(field);addAndMakeVisible(pad);pad.onStateChange=[this]{
   if(pad.isDown()&&p.choice("punchMode")==0&&!punchHeld){
    punchHeld=true;p.state.getParameter("pad")->beginChangeGesture();p.set("pad",1);
   }else if(!pad.isDown())releasePunch();
  };
  pad.onClick=[this]{
   if(p.choice("punchMode")!=1)return;
   auto* param=p.state.getParameter("pad");
   param->beginChangeGesture();p.set("pad",p.get("pad")>.5f?0.f:1.f);param->endChangeGesture();
  };
  addAndMakeVisible(back);back.onClick=[this]{if(onBack)onBack();};
  addAndMakeVisible(effectPage);
  addAndMakeVisible(replayGesture);
  replayGesture.onClick=[this]{p.replayRequested.store(true,std::memory_order_relaxed);};
  addAndMakeVisible(captureLength);
  captureLength.addItem("1 BAR",1);captureLength.addItem("2 BARS",2);captureLength.addItem("4 BARS",4);
  captureLength.setSelectedId(p.gestureBars.load(),dontSendNotification);
  captureLength.onChange=[this]{p.gestureBars.store(captureLength.getSelectedId(),std::memory_order_relaxed);};
  effectPage.onClick=[this]{showEffects=!showEffects;updatePage();};
  rack.setInterceptsMouseClicks(false,true);
  addChildComponent(rack);
  for(auto* surface:{&tri,&echo,&chorus,&space})rack.addAndMakeVisible(surface);
  rack.addAndMakeVisible(echoFilter);
  rack.addAndMakeVisible(strike);
  rack.addAndMakeVisible(recordBand);
  recordBand.onClick=[this]{setBandRecording(!recordingBand);};
  strike.onClick=[this]{
   if(p.choice("spaceType")!=0)p.set("spaceType",0);
   if(p.get("spaceY")<.2f)p.set("spaceY",.3f);
   p.strikeRequested.store(true,std::memory_order_relaxed);
  };
  setSize(1200,812);
  updatePage();
  startTimerHz(120);
 }
 void updatePage(){
  const auto inRack=[](const Component& c){return c.getY()>=330&&c.getY()<712;};
  for(int i=0;i<knobs.size();++i){
   const bool fxOnly=knobIds[i]=="triDecay"||knobIds[i]=="echoFollow";
   if(fxOnly||inRack(*knobs[i])){knobs[i]->setVisible(fxOnly==showEffects);labels[i]->setVisible(fxOnly==showEffects);}
  }
  for(int i=0;i<combos.size();++i){
   const bool fxOnly=comboIds[i]=="spaceType"||comboIds[i]=="echoBandMode";
   if(fxOnly||inRack(*combos[i]))combos[i]->setVisible(fxOnly==showEffects);
  }
  xy.setVisible(!showEffects);pad.setVisible(!showEffects);
  rack.setVisible(showEffects);
  effectPage.setButtonText(showEffects?"SYNTH":"FX / PLAY");
  repaint();
 }
 void releasePunch(){
  if(!punchHeld)return;
  punchHeld=false;p.set("pad",0);p.state.getParameter("pad")->endChangeGesture();
 }
 void setBandRecording(bool enabled){
  if(enabled==recordingBand)return;
  recordingBand=enabled;
  auto* band=p.state.getParameter("echoBandMotion");
  if(enabled){
   p.set("echoBandMode",0);
   band->beginChangeGesture();
   lastRecordedBand=p.liveBandMotion.load(std::memory_order_relaxed);
   p.set("echoBandMotion",lastRecordedBand);
  }else band->endChangeGesture();
  recordBand.setButtonText(enabled?"REC BAND  ●":"REC BAND");
 }
 void timerCallback()override{
  pad.setToggleState(p.get("pad")>.5f,dontSendNotification);
  const bool replaying=p.gesturePlaying.load(std::memory_order_relaxed);
  replayGesture.setButtonText(replaying?"STOP":"REPLAY");
  replayGesture.setToggleState(replaying,dontSendNotification);
  if(!captureLength.isPopupActive())captureLength.setSelectedId(p.gestureBars.load(std::memory_order_relaxed),dontSendNotification);
  if(!recordingBand)return;
  if(p.choice("echoBandMode")==1){setBandRecording(false);return;}
  const float motion=p.liveBandMotion.load(std::memory_order_relaxed);
  if(motion!=lastRecordedBand){lastRecordedBand=motion;p.set("echoBandMotion",motion);}
 }
 ~ClassicPanel()override{stopTimer();releasePunch();setBandRecording(false);setLookAndFeel(nullptr);}
 void paint(Graphics& g)override{
  g.fillAll(Colour(0xffe6e5df));g.setColour(Colour(0xff080aa8));g.fillRect(0,0,getWidth(),42);
  g.setColour(Colours::white);g.setFont(22.f);g.drawText("dvd.bass  /  CIRCUIT LAB 003",18,0,500,42,Justification::centredLeft);
  auto panel=[&](Rectangle<int> r,const String& title){g.setColour(Colour(0xfff0efe9));g.fillRoundedRectangle(r.toFloat(),5);g.setColour(Colour(0xff262924));g.drawRoundedRectangle(r.toFloat(),5,1.3f);g.fillRect(r.getX()+5,r.getY()+5,r.getWidth()-10,19);g.setColour(Colours::white);g.setFont(13.f);g.drawText(title,r.getX()+11,r.getY()+5,r.getWidth()-22,19,Justification::centredLeft);};
  panel({12,50,294,272},"SOURCE  /  OSCILLATOR CARTRIDGES");panel({884,50,304,272},"CIRCUIT / LADDER");
  if(showEffects){panel({12,330,1176,382},"PLAY / FX");g.setColour(Colour(0xff262924));g.setFont(12.f);g.drawText("DRAG TO PLAY   /   DOUBLE-CLICK A PAD TO ZERO ITS AMOUNT",26,674,670,20,Justification::centredLeft);return;}
  panel({12,330,416,164},"MODULATION / CLOCK");panel({436,330,332,164},"CONTOUR / VCA");panel({776,330,412,164},"PLAY / XY");
  panel({12,502,600,108},"ARP / MOTION");panel({620,502,568,108},"PERFORMANCE / RIBBON");
  panel({12,618,1176,94},"FILTER ENVELOPE / ADSR");
  g.setColour(Colours::black);g.setFont(11.f);
  auto label=[&](const String& t,int x,int y,int w){g.drawText(t,x,y,w,14,Justification::centredLeft);};
  label("VCO 1",22,80,120);label("VCO 2",161,80,120);label("OCT 1",22,120,120);label("OCT 2",161,120,120);
  label("HARD SYNC",22,239,120);label("FM ROUTE",161,239,120);label("CIRCUIT",894,80,120);label("GLIDE MODE",1038,80,135);
  label("SHAPE",22,442,130);label("DESTINATION",156,442,130);
  label("CLOCK MODE",22,360,122);label("MOD CLOCK",156,360,122);label("REPEAT",290,360,122);
  label("ARP",22,532,125);label("ARP OCT",168,532,125);label("ARP CLOCK",314,532,125);
 }
 void resized()override{
  back.setBounds(470,7,108,28);presets.setBounds(940,7,246,28);effectPage.setBounds(804,7,124,28);
  captureLength.setBounds(590,7,86,28);replayGesture.setBounds(684,7,108,28);
  auto tile=[&](const char* id,int x,int y,int w,int h=42){int i=knobIds.indexOf(id);if(i>=0){labels[i]->setBounds(x,y,w,15);knobs[i]->setBounds(x,y+15,w,h-15);}};
  auto choiceAt=[&](const char* id,int x,int y,int w){int i=comboIds.indexOf(id);if(i>=0)combos[i]->setBounds(x,y,w,24);};
  choiceAt("wave",22,94,130);choiceAt("wave2",161,94,130);choiceAt("oct1",22,134,130);choiceAt("oct2",161,134,130);
  tile("gain1",22,158,130,39);tile("gain2",161,158,130,39);tile("tune1",22,198,130,39);tile("detune",161,198,130,39);choiceAt("hardSync",22,253,130);choiceAt("fmRoute",161,253,130);
  tile("fm",22,278,130,40);tile("pwm",161,278,130,40);
  field.setBounds(314,50,562,272);
  choiceAt("mode",894,94,135);choiceAt("glideMode",1038,94,135);tile("cutoff",894,122,135,100);tile("res",1038,124,135);tile("drive",1038,167,135);tile("mix",894,224,135);tile("glide",1038,224,135);tile("volume",894,268,279);
  choiceAt("sync",22,374,130);choiceAt("shRate",156,374,130);choiceAt("repeat",290,374,126);tile("sh",22,402,130);tile("shSlew",156,402,130);tile("shSeed",290,402,126);choiceAt("modShape",22,455,130);choiceAt("modTarget",156,455,130);
  tile("env",446,362,152);tile("attack",606,362,152);tile("decay",446,405,152);tile("sustain",606,405,152);tile("release",446,448,312);
  xy.setBounds(786,359,280,125);pad.setBounds(1074,359,104,91);choiceAt("punchMode",1074,459,104);
  choiceAt("arp",22,546,138);choiceAt("octaves",168,546,138);choiceAt("rate",314,546,138);tile("gate",460,532,142);tile("swing",22,571,430,36);
  choiceAt("ribbonScale",630,533,140);choiceAt("ribbonRoot",778,533,90);choiceAt("ribbonAction",878,533,150);tile("ribbon",630,565,548,38);
  tile("filterAttack",24,654,270);tile("filterDecay",313,654,270);tile("filterSustain",602,654,270);tile("filterRelease",891,654,270);
  rack.setBounds(22,361,1156,302);
  tri.setBounds(0,0,281,246);
  echo.setBounds(291,0,281,150);
  echoFilter.setBounds(291,156,281,90);
  chorus.setBounds(582,0,281,246);
  space.setBounds(873,0,281,246);
  strike.setBounds(1040,251,114,31);
  choiceAt("spaceType",895,614,150);
  tile("triDecay",24,612,270,42);
  tile("echoFollow",313,612,145,42);
  choiceAt("echoBandMode",464,628,118);
  recordBand.setBounds(568,264,135,31);
  keyboard.setBounds(12,722,1176,78);
 }

};
#include "WebPanel.h"
AudioProcessorEditor* Processor::createEditor(){return new Editor(*this);}
AudioProcessor* JUCE_CALLTYPE createPluginFilter(){return new Processor;}
