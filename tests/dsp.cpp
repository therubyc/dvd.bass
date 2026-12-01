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
 std::cout<<"DSP stability, release, arp octave and panic passed\n";
}
