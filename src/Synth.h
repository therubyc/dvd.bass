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
 float p=0, syncTail=0, wrap=-1;
 static float raw(float t,int shape,float width){if(shape==0)return 2*t-1;if(shape==2)return std::sin(2*pi*t);return t<width?1.f:-1.f;}
 float next(float frequency,float rate,int shape,float width,float reset=-1){
  float d=clamp(frequency/rate,0.000001f,0.45f), t=p;
  wrap=(t+d>=1)?(1-t)/d:-1;
  p+=d; if(p>=1)p-=1;
  float y;
  if(shape==0)y=2*t-1-blep(t,d);
  else if(shape==2)y=std::sin(2*pi*t);
  else {float q=t-width;if(q<0)q+=1;y=(t<width?1.f:-1.f)+blep(t,d)-blep(q,d);}
  y+=syncTail;syncTail=0;
  if(reset>=0 && reset<=1){
   float before=t+d*reset;before-=std::floor(before);
   float jump=raw(0,shape,width)-raw(before,shape,width);
   // Fractional reset: correct samples immediately before and after the discontinuity.
   y+=.5f*jump*(1-reset)*(1-reset);
   syncTail=-.5f*jump*reset*reset;p=d*(1-reset);
  }
  return y;
 }
};
// Implicit trapezoidal integration of a normalized nonlinear transistor ladder.
// Newton solves all four capacitor states simultaneously, including feedback.
struct Ladder {
 std::array<float,4> z{}, derivative{};
 float next(float input,float cutoff,float rate,float resonance,float mismatch){
  const float h=std::tan(pi*clamp(cutoff/rate,0.00001f,.095f));
  const float k=4.18f*clamp(resonance,0,1);
  const auto old=z;
  const std::array<float,4> scale{1.f,1.f+mismatch,1.f-mismatch*.7f,1.f+mismatch*.4f};
  for(int iteration=0;iteration<5;++iteration){
   float t[4],d[4],r[4],diag[4],lower[4]={};
   for(int i=0;i<4;++i){t[i]=std::tanh(z[i]);d[i]=1-t[i]*t[i];}
   float in=std::tanh(input-k*z[3]);
   for(int i=0;i<4;++i){
    float a=h*scale[i];
    r[i]=old[i]+a*(derivative[i]+(i?t[i-1]:in)-t[i])-z[i];
    diag[i]=1+a*d[i];
    if(i)lower[i]=-a*d[i-1];
   }
   // Cyclic lower-bidiagonal Jacobian: delta_i = b_i + c_i*delta_3.
   float b[4],c[4];
   b[0]=r[0]/diag[0];c[0]=-h*scale[0]*k*(1-in*in)/diag[0];
   for(int i=1;i<4;++i){b[i]=(r[i]-lower[i]*b[i-1])/diag[i];c[i]=-lower[i]*c[i-1]/diag[i];}
   float last=b[3]/(1-c[3]), maxStep=0;
   for(int i=0;i<4;++i){float delta=clamp(b[i]+c[i]*last,-.8f,.8f);z[i]+=delta;maxStep=std::max(maxStep,std::abs(delta));}
   if(maxStep<1e-6f)break;
  }
  float prev=std::tanh(input-k*z[3]);
  for(int i=0;i<4;++i){float t=std::tanh(z[i]);derivative[i]=prev-t;prev=t;}
  return z[3];
 }
};
// Windowed-sinc lowpass, evaluated only on output samples.
struct Decimator {
 static constexpr int N=95;
 std::array<float,N> taps{},history{};int pos=0;
 Decimator(){
  float sum=0;
  for(int i=0;i<N;++i){
   int x=i-(N-1)/2;
   float sinc=x?std::sin(2*pi*.105f*x)/(pi*x):.21f;
   float window=.42f-.5f*std::cos(2*pi*i/(N-1))+.08f*std::cos(4*pi*i/(N-1));
   taps[i]=sinc*window;sum+=taps[i];
  }
  for(auto& t:taps)t/=sum;
 }
 void push(float x){history[pos]=x;if(++pos==N)pos=0;}
 float output()const{float y=0;int j=pos;for(int i=0;i<N;++i){y+=taps[i]*history[j];if(++j==N)j=0;}return y;}
};
inline float analogVco(float v,int shape,float colour){
 // Continuous curvature at saw/pulse edges; intentionally no phase reset.
 if(shape==0)return v+colour*(v*v-.33f)-.10f*colour*v*v*v;
 if(shape==1)return v+colour*.12f*(v*v-1);
 return v+colour*.10f*(v*v-.5f);
}
struct Params {
 float cutoff=620,res=.35f,drive=1.5f,mix=.4f,pwm=.46f,detune=7,env=2.2f,attack=.005f,decay=.18f,sustain=.45f,release=.12f,sh=0,swing=.12f,gate=.58f,volume=.58f,x=0,y=0,ribbon=0,pad=0;
 float gain1=1,gain2=1,tune1=0,oct1=0,oct2=0,glide=0,fm=0,shSlew=0,shSeed=12345;
 float filterAttack=0,filterDecay=0,filterSustain=0,filterRelease=0;
 float triMix=0,triTone=.5f,triDecay=.07f;
 float sub=0,noise=0,keyTrack=0;
 int modShape=0,modTarget=0,subOct=0,vcaMode=0;
 int ribbonScale=0,ribbonRoot=0,ribbonAction=0;
 int hardSync=0,fmRoute=0,glideMode=0,repeat=0,shRate=0;
 int wave=0,wave2=0,mode=0,arp=0,octaves=1,sync=0,rate=4;
};
struct Synth {
 Params p; float sr=48000,bpm=120,amp=0,fe=0,cut=620,heldRandom=0;
 std::array<bool,128> held{}; std::array<uint64_t,128> order{}; uint64_t serial=0; int note=-1; unsigned step=0; bool wasArp=false;
 bool filterAttacking=false;
 float ribbonPosition=0,pureMakeup=1;
 float triEnvelope=0,triLow=0,triWet=0,triMeter=0;
 bool on=false,attackStage=false,pitchReady=false; float phase=2,shPhase=1,currentPitch=0,shValue=0,lastA=0,lastB=0; unsigned shIndex=0; uint32_t lastSeed=12345; int lastRepeat=0; int64_t hostStep=0; bool hostLocked=false,hostStepReady=false;
 Osc a,b,subOsc; Ladder ladder; Decimator decimator; float oscGainA=1,oscGainB=1,modePure=0,modeFault=0,rail=0; bool circuitInitialized=false; float driftA=0,driftB=0,driftTargetA=0,driftTargetB=0,dc=0; unsigned driftClock=0; uint32_t rng=12345, analogRng=654321, noiseRng=24680;
 float noiseSample(){noiseRng^=noiseRng<<13;noiseRng^=noiseRng>>17;noiseRng^=noiseRng<<5;return float(noiseRng>>8)/8388608.f-1;}
 float analogRandom(){analogRng^=analogRng<<13;analogRng^=analogRng>>17;analogRng^=analogRng<<5;return float(analogRng>>8)/8388608.f-1;}
 float random(){rng^=rng<<13;rng^=rng>>17;rng^=rng<<5;return float(rng>>8)/8388608.f-1;}
 void prepare(float s){*this=Synth{};sr=s;}
 void refreshSH(){
  uint32_t seed=uint32_t(clamp(p.shSeed,1,65535));
  if(seed!=lastSeed||p.repeat!=lastRepeat){lastSeed=seed;lastRepeat=p.repeat;shIndex=0;rng=seed;}
  unsigned length=p.repeat==0?0:unsigned(1<<(p.repeat+1));
  if(length&&shIndex%length==0)rng=seed;
  heldRandom=random();++shIndex;
 }
 void clockHost(double ppq){
  int clock=p.shRate?1<<(p.shRate-1):p.rate;
  const double clockPosition=ppq*clock;
  int64_t index=int64_t(std::floor(clockPosition));
  shPhase=float(clockPosition-std::floor(clockPosition));
  if(!hostStepReady||index!=hostStep){
   // Deterministic host-aligned repeat, even after seeking.
   if(p.repeat){unsigned len=1u<<(p.repeat+1);unsigned slot=unsigned((index%int64_t(len)+len)%len);rng=uint32_t(clamp(p.shSeed,1,65535));lastSeed=rng;lastRepeat=p.repeat;shIndex=0;for(unsigned i=0;i<=slot;++i)refreshSH();}
   else refreshSH();
   hostStep=index;hostStepReady=true;
  }
  hostLocked=true;
 }
 void trigger(int n){
  bool overlap=on;
  if(!pitchReady||p.glide<=0||(p.glideMode==1&&!overlap)){currentPitch=float(n);pitchReady=true;}
  note=n;on=true;
  if(!(p.glideMode==1&&overlap)){
   attackStage=true;
   triEnvelope=1;
   filterAttacking=p.filterAttack>0;
   if(!filterAttacking)fe=1;
  }
  if(p.sync==2){refreshSH();shPhase=0;}
 }
 void midi(int n,bool down){
  if(n<0||n>127)return;
  bool empty=true;for(bool h:held)empty&=!h;
  held[n]=down;if(down){order[n]=++serial;if(!p.arp)trigger(n);else if(empty){phase=2;step=0;}}
  else if(!p.arp){int best=-1;for(int i=0;i<128;++i)if(held[i]&&(best<0||order[i]>order[best]))best=i;
   if(best<0)on=false;else if(best!=note)trigger(best);}
 }
 void panic(){held.fill(false);on=false;}
 void advanceFilterEnvelope(){
  if(on&&filterAttacking&&p.filterAttack>0){
   fe=std::min(1.f,fe+1.f/(sr*p.filterAttack));
   filterAttacking=fe<1;
   return;
  }
  filterAttacking=false;
  float seconds=on?p.filterDecay:p.filterRelease;
  if(seconds<=0)seconds=p.decay;
  float target=on?p.filterSustain:0;
  float coefficient=std::exp(-1/(sr*std::max(.001f,seconds)));
  fe=target+(fe-target)*coefficient;
 }
 static int scalePitch(int note,int degrees,int scale,int root){
  constexpr std::array<unsigned,3> scales{0b101010110101,0b010110101101,0b011010101101};
  const unsigned mask=scales[std::clamp(scale,1,3)-1];
  const int direction=degrees>0?1:-1;
  int pitch=note;
  for(int step=0;step<std::abs(degrees);++step){
   do{pitch+=direction;}while(!(mask&(1u<<((pitch-root+120)%12))));
  }
  return pitch;
 }
 float ribbonOffset() const{
  if(p.ribbonAction==1)return 0;
  if(p.ribbonScale==0)return 12*ribbonPosition;
  const int degrees=int(std::round(7*ribbonPosition));
  if(degrees==0||note<0)return 0;
  return float(scalePitch(note,degrees,p.ribbonScale,p.ribbonRoot)-note);
 }
 float modulationAtPhase()const{
  switch(p.modShape){
   case 1:return std::sin(2*pi*shPhase);
   case 2:return 1.f-4.f*std::abs(shPhase-.5f);
   case 3:return 2.f*shPhase-1.f;
   case 4:return shPhase<.5f?1.f:-1.f;
   default:return heldRandom;
  }
 }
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
  if(!(hostLocked&&p.sync==1)){
   hostStepReady=false;int clock=p.shRate?1<<(p.shRate-1):p.rate;
   shPhase+=bpm/60.f*clock/sr;
   if(shPhase>=1){shPhase-=1;if(p.sync!=2)refreshSH();}
  }
  hostLocked=false;
  const float modulation=modulationAtPhase();
  if(p.shSlew<=0)shValue=modulation;
  else shValue+=(1-std::exp(-1/(sr*std::max(.0001f,p.shSlew))))*(modulation-shValue);
  if(p.vcaMode==1){attackStage=false;amp+=(float(on)-amp)*(1-std::exp(-1/(sr*.002f)));}
  else if(attackStage&&on){amp+=(1.2f-amp)*(1-std::exp(-1.792f/(std::max(.001f,p.attack)*sr)));if(amp>=1){amp=1;attackStage=false;}}
  else {float target=on?p.sustain:0;float tau=on?p.decay:p.release;amp+=(target-amp)*(1-std::exp(-1/(sr*std::max(.001f,tau))));}
  advanceFilterEnvelope();
  float ribbonTarget=clamp(p.ribbon,-1,1);
  const float ribbonTime=ribbonTarget==0?.045f:.003f;
  ribbonPosition+=(1-std::exp(-1/(sr*ribbonTime)))*(ribbonTarget-ribbonPosition);
  if(std::abs(ribbonPosition)<.0001f)ribbonPosition=0;
  if(p.glide<=0||!pitchReady)currentPitch=float(note);
  else currentPitch+=(1-std::exp(-3.f/(sr*std::max(.001f,p.glide))))*(note-currentPitch);
  const float modPitch=p.modTarget==3?p.sh*shValue*3.f:0.f;
  float hz=440*std::exp2((currentPitch-69+ribbonOffset()+modPitch)/12.f);
  // Slow independent VCO drift is separate from musical sample-and-hold.
  if(++driftClock>=unsigned(sr*.04f)){driftClock=0;driftTargetA=analogRandom();driftTargetB=analogRandom();}
  float driftSlew=1-std::exp(-1/(sr*.12f));
  driftA+=driftSlew*(driftTargetA-driftA);driftB+=driftSlew*(driftTargetB-driftB);
  // Phase-continuous oscillator level changes and smoothed circuit switching.
  const float smooth=1-std::exp(-1/(sr*.006f));
  oscGainA+=smooth*(clamp(p.gain1,0,1.5f)-oscGainA);
  oscGainB+=smooth*(clamp(p.gain2,0,1.5f)-oscGainB);
  if(!circuitInitialized){modePure=p.mode==0?1.f:0.f;modeFault=p.mode==2?1.f:0.f;circuitInitialized=true;}
  modePure+=smooth*((p.mode==0?1.f:0.f)-modePure);
  modeFault+=smooth*((p.mode==2?1.f:0.f)-modeFault);
  float colour=.39f-.25f*modePure+.26f*modeFault;
  const float keyOctaves=note>=0?clamp(p.keyTrack,0,1)*(currentPitch-48)/12.f:0.f;
  float goal=clamp(p.cutoff*std::exp2(p.env*fe+(p.modTarget==0?p.sh*shValue:0.f)+p.y*3+keyOctaves),25.f,sr*.38f);
  cut+=(1-std::exp(-1/(sr*.0014f)))*(goal-cut);
  float rate=sr*4;
  float freqA=hz*std::exp2(p.oct1+p.tune1/1200)*(p.wave==3?1:std::exp2((driftA*colour*8)/1200));
  float freqB=hz*std::exp2(p.oct2+(p.detune+driftB*colour*9)/1200);
  triWet+=smooth*(clamp(p.triMix,0,1)-triWet);
  triEnvelope*=std::exp(-1/(sr*std::max(.005f,p.triDecay)));
  const float triAmount=triWet*(.16f+.84f*triEnvelope);
  const float triCutoff=clamp(hz*std::exp2(1.f+3.f*p.triTone),45.f,7000.f);
  const float triPole=1-std::exp(-2*pi*triCutoff/rate);
  triMeter=0;
  const float modPWM=p.modTarget==1?p.sh*shValue*.075f:0.f;
  const float modDrive=p.modTarget==2?p.sh*shValue*.625f:0.f;
  const float driven=clamp(p.drive+modDrive,.5f,5.f)+p.pad*3;
  for(int j=0;j<4;++j){
   float w=clamp(p.pwm+p.x*.25f+modPWM+heldRandom*(p.mode==2?.025f:0),.08f,.92f);
   float fa=freqA,fb=freqB;
   if(p.fmRoute==1&&p.fm>0)fb*=std::exp2(p.fm*lastA);
   if(p.fmRoute==2&&p.fm>0)fa*=std::exp2(p.fm*lastB);
   float v,u;
   if(p.hardSync==2){u=b.next(fb,rate,p.wave2,w);v=a.next(fa,rate,p.wave==3?1:p.wave,w,b.wrap);}
   else {v=a.next(fa,rate,p.wave==3?1:p.wave,w);u=b.next(fb,rate,p.wave2,w,p.hardSync==1?a.wrap:-1);}
   lastA=v;lastB=u;
   if(p.wave!=3)v=analogVco(v,p.wave,colour);
   // VCO pulse has modest AC-coupled ramp/droop; DCO pulse remains phase-stable and uncoloured.
   if(p.wave==1)v+=.14f*(2*a.p-1)*(1-.35f*modePure);
   if(p.wave2==1)u+=.12f*(2*b.p-1)*(1-.35f*modePure);
   u=analogVco(u,p.wave2,colour*.85f);
   float mix=v*(1-p.mix)*oscGainA+u*p.mix*oscGainB;
   // Sub oscillator (square, one or two octaves below VCO 1) and white noise join before the biased mixer.
   if(p.sub>0)mix+=clamp(p.sub,0,1)*.75f*subOsc.next(fa*(p.subOct?.25f:.5f),rate,1,.5f);
   else subOsc.p=a.p*(p.subOct?.25f:.5f);
   if(p.noise>0)mix+=clamp(p.noise,0,1)*.5f*noiseSample();
   // Biased mixer creates even harmonics and intermodulation before filtering.
   float gain=driven*(1+colour*.8f), bias=colour*.22f;
   // IRON is the original 0.2 sound. PURE deliberately has more headroom.
   float ironInput=1.35f*(std::tanh(gain*mix+bias)-std::tanh(bias));
   float pureGain=.35f+.24f*driven;
   float pureInput=.9f*std::tanh(pureGain*mix);
   // FAULT models a biased, low-headroom stage plus slow supply sag.
   float hot=driven*2.1f*mix;
   rail+=(1-std::exp(-1/(rate*.018f)))*(std::min(1.f,std::abs(hot))-rail);
   float faultInput=1.12f*(std::tanh(hot+.62f)-std::tanh(.62f))*(1-.32f*rail);
   float input=ironInput*(1-modePure-modeFault)+pureInput*modePure+faultInput*modeFault;
   float filtered=ladder.next(input,cut*(1-.14f*modeFault*rail),rate,clamp(p.res*(1+.10f*modeFault),0,1),colour*.035f+.07f*modeFault);
   // Asymmetric VCA transfer; output is DC blocked after decimation.
   float signal=filtered*amp*(.85f+.15f*amp);
   float ironOut=std::tanh(signal*(2.3f+colour)+bias)-std::tanh(bias);
   float pureOut=1.35f*std::tanh(signal*1.35f);
   float faultOut=.82f*(std::tanh(signal*4.3f+.35f)-std::tanh(.35f));
   const float dry=ironOut*(1-modePure-modeFault)+pureOut*modePure+faultOut*modeFault;
   // Maintain a dry floor while the clipped branch is carved by subtracting its low-pass copy.
   float out=dry;
   if(triWet>.00001f){
    const float clipped=clamp(dry*(2.5f+2.f*p.triTone),-1.f,1.f);
    triLow+=triPole*(clipped-triLow);
    const float shaped=.70f*clipped-.48f*triLow;
    out=dry+triAmount*(shaped-.40f*dry);
    triMeter+=std::abs(out-dry)*.25f;
   }else triLow=0;
   decimator.push(out);
  }
  float sample=decimator.output();
  dc+=(1-std::exp(-2*pi*8/sr))*(sample-dc);
  // Output trim follows drive in PURE without changing the feedback or saturation stages.
  const float drive=clamp(p.drive,.5f,5.f);
  // Fill the low-drive level gap while leaving room for the louder high-drive signal.
  const float gainDb=modePure*(6.5f+.8f*drive-3.f*(drive-.5f)/4.5f);
  pureMakeup+=smooth*(std::exp2(gainDb/6.0206f)-pureMakeup);
  return clamp((sample-dc)*p.volume*pureMakeup,-.98f,.98f);
 }
};
}
