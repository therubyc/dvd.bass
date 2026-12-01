#include "Synth.h"
#include <iostream>
#include <cstdlib>
void require(bool v){if(!v)std::abort();}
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
 std::cout<<"DSP stability, release, arp octave and panic passed\n";
}
