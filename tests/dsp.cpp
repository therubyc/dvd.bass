#include "Effects.h"
#include "GestureLoop.h"
#include <iostream>
#include <cstdlib>
#define require(v) do{if(!(v)){std::cerr<<"FAIL line "<<__LINE__<<"\n";std::abort();}}while(0)
int main(){
 {dvd::Synth s; require(s.note==-1);s.midi(60,true);s.midi(64,true);require(s.note==64);s.midi(64,false);require(s.note==60);s.midi(60,false);require(!s.on);}
 for(float rate:{44100.f,48000.f,96000.f})for(int mode=0;mode<3;++mode){
  dvd::Synth s;s.prepare(rate);s.p.mode=mode;s.p.res=1;s.p.drive=5;s.p.cutoff=16000;s.p.sh=4;s.p.wave=3;s.midi(36,true);
  double energy=0;for(int i=0;i<rate;++i){float x=s.next();require(std::isfinite(x)&&std::abs(x)<1);energy+=x*x;}require(energy>1);
  s.midi(36,false);for(int i=0;i<rate*3;++i)s.next();require(s.amp<.001);
  s.p.arp=1;s.p.octaves=2;s.midi(36,true);s.midi(43,true);bool seen[4]={};for(int i=0;i<rate*2;++i){s.next();for(int j=0;j<4;++j)if(s.note==36+(j%2)*7+(j/2)*12)seen[j]=true;}for(bool v:seen)require(v);
  s.panic();s.next();require(!s.on);
 }
 { dvd::Osc osc; double corrected=0,naive=0,cs=0,ns=0; constexpr int N=256; for(int i=0;i<N;++i){float t=float((i*37)%N)/N, a=osc.next(48000.f*37/N,48000,0,.5f); double v=std::cos(2*dvd::pi*108*i/N); corrected+=a*v;naive+=(2*t-1)*v; double w=std::sin(2*dvd::pi*108*i/N);cs+=a*w;ns+=(2*t-1)*w;} require(std::hypot(corrected,cs)<0.6*std::hypot(naive,ns)); }
 // Frequency selectivity and resonance in the actual nonlinear ladder.
 auto response=[](float freq,float res){dvd::Ladder f;double energy=0;for(int i=0;i<48000;++i){float y=f.next(.025f*std::sin(2*dvd::pi*freq*i/48000),1000,48000,res,.01f);if(i>24000)energy+=y*y;}return energy;};
 require(response(100,.0f)>100*response(6000,.0f));
 require(response(1000,.93f)>4*response(1000,.0f));
 // Internal-rate tone above the output Nyquist must be rejected.
 auto decimate=[](float freq){dvd::Decimator d;double energy=0;for(int i=0;i<24000;++i){for(int j=0;j<4;++j)d.push(std::sin(2*dvd::pi*freq*(i*4+j)/192000));if(i>500)energy+=d.output()*d.output();}return energy;};
 require(decimate(30000)<.00001*decimate(1000));
 // DCO fundamental is independent of analog drift and circuit mode.
 {dvd::Synth s;s.prepare(48000);s.p.wave=3;s.p.mode=2;s.midi(69,true);for(int i=0;i<48000;++i)s.next();require(std::min(s.a.p,1-s.a.p)<.02f);}
 // Exercise live wave and circuit selection through the real DSP path.
 auto render=[](int shape,int mode,float ga,float gb){dvd::Synth s;s.prepare(48000);s.p.wave=shape;s.p.mode=mode;s.p.mix=.48f;s.p.gain1=ga;s.p.gain2=gb;s.p.cutoff=16000;s.p.env=0;s.p.res=.3f;s.p.sustain=1;s.p.drive=2.4f;s.midi(36,true);std::array<float,4096> a{};for(int i=0;i<24000;++i)s.next();for(auto& x:a)x=s.next();return a;};
 auto rms=[](const auto& a){double v=0;for(float x:a)v+=x*x;return std::sqrt(v/a.size());};
 auto difference=[&](const auto& a,const auto& b){double aa=rms(a),bb=rms(b),d=0;for(size_t i=0;i<a.size();++i){double x=a[i]/aa-b[i]/bb;d+=x*x;}return std::sqrt(d/a.size());};
 auto saw=render(0,1,1,0),pulse=render(1,1,1,0),sine=render(2,1,1,0),dco=render(3,1,1,0);
 require(difference(saw,pulse)>.15&&difference(saw,sine)>.15&&difference(pulse,sine)>.15&&difference(pulse,dco)>.05);
 auto pure=render(0,0,1,1),iron=render(0,1,1,1),fault=render(0,2,1,1);
 require(difference(pure,iron)>.08&&difference(iron,fault)>.08&&difference(pure,fault)>.08);
 require(rms(render(0,1,0,0))<.0001);
 require(rms(render(0,1,1,0))>.01&&rms(render(0,1,0,1))>.01);
 {dvd::Synth s;s.prepare(48000);s.p.cutoff=10000;s.p.mix=0;s.midi(36,true);for(int i=0;i<4800;++i)s.next();s.p.wave=2;s.p.mode=2;for(int i=0;i<4800;++i)require(std::isfinite(s.next()));s.p.gain1=0;for(int i=0;i<24000;++i)s.next();require(s.oscGainA<.0001);}
 {dvd::Synth a,b;a.prepare(48000);b.prepare(48000);for(auto* s:{&a,&b}){s->p.cutoff=16000;s->p.mix=0;s->p.env=0;s->p.mode=1;s->midi(36,true);}for(int i=0;i<24000;++i){a.next();b.next();}b.p.wave=1;double delta=0;for(int i=0;i<4096;++i){float d=a.next()-b.next();delta+=d*d;}require(delta>1);}
 // Hard sync resets at fractional master wrap; oscillator modulation is phase-continuous.
 {dvd::Osc a,b;a.p=.9f;b.p=.3f;a.next(200,1000,0,.5);require(a.wrap>=0&&a.wrap<=1);b.next(300,1000,0,.5,a.wrap);require(std::abs(b.p-.15f)<.001f);}
 {dvd::Synth s;s.prepare(48000);s.p.glide=.1f;s.p.glideMode=1;s.midi(36,true);for(int i=0;i<1000;++i)s.next();s.midi(48,true);require(s.currentPitch==36);for(int i=0;i<2400;++i)s.next();require(s.currentPitch>44&&s.currentPitch<48);s.midi(48,false);require(s.note==36);}
 {dvd::Synth s;s.p.repeat=2;s.p.shSeed=3456;float vals[8];for(auto& x:vals){s.refreshSH();x=s.heldRandom;}for(float x:vals){s.refreshSH();require(s.heldRandom==x);}s.p.sync=1;s.clockHost(0);float first=s.heldRandom;s.clockHost(2);require(s.heldRandom==first);s.clockHost(0);require(s.heldRandom==first);}
 {dvd::Synth a,b;a.prepare(48000);b.prepare(48000);for(auto* s:{&a,&b}){s->p.wave=0;s->p.mix=1;s->p.oct2=1;s->p.detune=500;s->p.cutoff=16000;s->p.env=0;s->midi(36,true);}b.p.hardSync=1;double d=0;for(int i=0;i<12000;++i){float y=a.next()-b.next();d+=y*y;}require(d>1);b.p.fmRoute=1;b.p.fm=1.5f;for(int i=0;i<24000;++i)require(std::isfinite(b.next()));}
 {dvd::Synth s;s.prepare(48000);s.p.filterAttack=.05f;s.p.filterDecay=.04f;s.p.filterSustain=.4f;s.p.filterRelease=.025f;s.trigger(36);
  for(int i=0;i<1200;++i)s.advanceFilterEnvelope();require(std::abs(s.fe-.5f)<.002f);
  for(int i=0;i<15000;++i)s.advanceFilterEnvelope();require(std::abs(s.fe-.4f)<.002f);
  s.on=false;for(int i=0;i<6000;++i)s.advanceFilterEnvelope();require(s.fe<.004f);}
 {dvd::Synth s;s.trigger(36);s.p.ribbonScale=1;s.ribbonPosition=3.f/7;require(s.ribbonOffset()==5);s.ribbonPosition=-3.f/7;require(s.ribbonOffset()==-5);s.p.ribbonScale=2;s.ribbonPosition=2.f/7;require(s.ribbonOffset()==3);s.p.ribbon=0;for(int i=0;i<24000;++i)s.next();require(s.ribbonPosition==0);}
 // FX bypass is sample-identical, and each audible route remains bounded.
 for(float rate:{44100.f,48000.f,96000.f}){
  dvd::Effects effects;
  effects.prepare(rate);
  dvd::EffectControls settings;
  for(int i=0;i<1000;++i){const auto out=effects.next(.2f,120,settings);require(out[0]==.2f&&out[1]==.2f);}
  for(int path=0;path<4;++path){
   effects.prepare(rate);settings={};
   if(path==0)settings.echoY=1;
   if(path==1)settings.chorusY=1;
   if(path>=2){settings.spaceY=1;settings.spaceX=1;settings.diffuse=path==3;}
   double wet=0,stereo=0,tail=0;
   for(int i=0;i<int(rate*4);++i){
    const float input=i<int(rate*.22f)?.23f*std::sin(2*dvd::pi*280*i/rate):0;
    const auto out=effects.next(input,120,settings);
    require(std::isfinite(out[0])&&std::isfinite(out[1])&&std::abs(out[0])<=.98f&&std::abs(out[1])<=.98f);
    wet+=std::abs(out[0]-input);stereo+=std::abs(out[0]-out[1]);
    if(i>int(rate*3.9f))tail+=std::abs(out[0])+std::abs(out[1]);
   }
   require(wet>1&&stereo>1&&tail<rate*.025);
  }
 }
 {dvd::Synth dry,drive;dry.prepare(48000);drive.prepare(48000);dry.trigger(36);drive.trigger(36);
  drive.p.triMix=.8f;double delta=0;
  for(int i=0;i<10000;++i)delta+=std::abs(dry.next()-drive.next());
  require(delta>1);}
 {dvd::Synth source;source.prepare(48000);source.trigger(36);
  dvd::NoteEcho echo;echo.prepare(48000);source.p.ribbonAction=1;source.p.ribbonScale=2;
  source.p.ribbon=.9f;echo.updatePatch(source.p,120);
  for(int i=0;i<6000;++i)echo.next(source,0,false);
  require(echo.voice.note==38&&echo.remaining==2);
  source.p.ribbon=0;
  for(int i=0;i<6000;++i)echo.next(source,0,false);
  require(echo.voice.note==39&&echo.remaining==1);
  for(int i=0;i<6000;++i)echo.next(source,0,false);
  require(echo.voice.note==41&&echo.remaining==0);
  echo.cancel();require(echo.next(source,0,false)==0);}
 // The selected band shapes both stereo taps and the recirculating signal.
 for(float frequency:{90.f,800.f,6000.f}){
  auto wetRms=[&](float hp,float lp){
   dvd::Effects effects;
   effects.prepare(48000);
   dvd::EffectControls settings;
   settings.echoY=.72f;settings.echoHighpass=hp;settings.echoLowpass=lp;
   double energy=0;
   for(int i=0;i<64000;++i){
    const float dry=.08f*std::sin(2*dvd::pi*frequency*i/48000);
    const auto stereo=effects.next(dry,120,settings);
    if(i>40000)for(float output:stereo)energy+=(output-dry)*(output-dry);
   }
   return energy;
  };
  require(wetRms(350,1500)<wetRms(20,20000)*(frequency==800.f?1.2:.32));
  if(frequency==800.f)require(wetRms(350,1500)>wetRms(20,20000)*.3);
 }
 {double level[2]{};
  for(int index=0;index<2;++index){
   dvd::Synth synth;synth.prepare(48000);synth.p.mode=0;synth.p.drive=index?4.5f:.5f;
   synth.p.env=0;synth.p.sustain=.75f;synth.midi(36,true);
   for(int i=0;i<24000;++i){const float sample=synth.next();if(i>=12000)level[index]+=sample*sample;}
  }
  require(level[1]>level[0]*2);
 }
 {dvd::Synth synth;synth.p.modShape=1;synth.p.sync=1;synth.p.shRate=3;
  synth.clockHost(.0625);require(std::abs(synth.modulationAtPhase()-1)<.0001f);
  synth.p.modShape=2;synth.clockHost(.125);require(std::abs(synth.modulationAtPhase()-1)<.0001f);
  synth.p.modShape=3;require(std::abs(synth.modulationAtPhase())<.0001f);
  synth.p.modShape=4;require(synth.modulationAtPhase()==-1);}
 {dvd::Synth source;source.prepare(48000);source.trigger(36);
  dvd::NoteEcho echo;echo.prepare(48000);source.p.ribbonAction=1;source.p.ribbonScale=2;
  source.p.ribbon=-.9f;echo.updatePatch(source.p,120);
  for(int i=0;i<6000;++i)echo.next(source,0,false);
  require(echo.bandStep<0);
  echo.cancel();require(echo.bandStep==0);}
 {dvd::Effects fx;fx.prepare(48000);dvd::EffectControls settings;
  settings.echoHighpass=180;settings.echoLowpass=2400;settings.echoBandShift=1;
  for(int i=0;i<12000;++i)fx.next(0,120,settings);
  require(std::abs(fx.echoHighpass-360)<.1f&&std::abs(fx.echoLowpass-4800)<1);}
 {dvd::GestureLoop loop;
  dvd::GestureLoop::Frame live{};
  constexpr double beat=1.0/dvd::GestureLoop::ticksPerBeat;
  for(int tick=0;tick<2000;++tick){
   live[dvd::GestureLoop::x]=float(tick);
   live[dvd::GestureLoop::bandMotion]=float(tick%3);
   loop.next(live,beat);
  }
  loop.replay(1);require(loop.playing&&loop.take.length==384);
  require(loop.next(live,beat)[dvd::GestureLoop::x]==1616);
  for(int tick=1;tick<384;++tick)loop.next(live,beat);
  require(loop.next(live,beat)[dvd::GestureLoop::x]==1616);
  loop.replay(1);require(!loop.playing);
  dvd::GestureLoop restored;restored.restore(loop.take);
  restored.next(live,beat);restored.replay(1);
  require(restored.next(live,beat*.5)[dvd::GestureLoop::x]==1616);
  require(restored.next(live,beat*.5)[dvd::GestureLoop::x]==1616.5f);
 }
 std::cout<<"DSP stability, release, arp octave and panic passed\n";
 // 0.4: sub oscillator, noise, VCA gate, key tracking and pitch modulation.
 {auto run=[](float sub,float noise,int subOct){dvd::Synth s;s.prepare(48000);s.p.gain1=0;s.p.gain2=0;s.p.sub=sub;s.p.noise=noise;s.p.subOct=subOct;s.p.cutoff=16000;s.p.env=0;s.p.sustain=1;s.midi(36,true);double e=0;for(int i=0;i<24000;++i){float x=s.next();require(std::isfinite(x));if(i>4800)e+=x*x;}return e;};
  require(run(0,0,0)<1e-3);require(run(1,0,0)>1);require(run(1,0,1)>1);require(run(0,1,0)>1);}
 {dvd::Synth s;s.prepare(48000);s.p.vcaMode=1;s.p.attack=1;s.p.sustain=.1f;s.midi(36,true);for(int i=0;i<960;++i)s.next();require(s.amp>.99f);s.midi(36,false);for(int i=0;i<960;++i)s.next();require(s.amp<.01f);}
 {auto cutAt=[](int note,float key){dvd::Synth s;s.prepare(48000);s.p.keyTrack=key;s.p.env=0;s.p.cutoff=500;s.midi(note,true);for(int i=0;i<4800;++i)s.next();return s.cut;};
  require(std::abs(cutAt(72,0)-cutAt(48,0))<1);require(cutAt(72,1)>3.5f*cutAt(48,1));}
 {dvd::Synth s;s.prepare(48000);s.p.modTarget=3;s.p.sh=4;s.p.modShape=4;s.midi(60,true);for(int i=0;i<48000;++i)require(std::isfinite(s.next()));}
}
