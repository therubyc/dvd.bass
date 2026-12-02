#include <juce_audio_utils/juce_audio_utils.h>
#include "Synth.h"
#include <atomic>
using namespace juce;
struct Spec{const char* id;float lo,hi,def;};
static constexpr Spec specs[]={
 {"cutoff",25,16000,620},{"res",0,1,.35f},{"drive",.5f,5,1.5f},{"mix",0,1,.4f},{"pwm",.08f,.92f,.46f},{"detune",-1200,1200,7},{"env",0,5,2.2f},{"attack",.001f,1,.005f},{"decay",.02f,2,.18f},{"sustain",0,1,.45f},{"release",.01f,2,.12f},{"sh",0,4,0},{"swing",0,.45f,.12f},{"gate",.1f,1,.58f},{"volume",0,1,.58f},{"x",-1,1,0},{"y",-1,1,0},{"ribbon",-1,1,0},{"pad",0,1,0},{"gain1",0,1.5f,1},{"gain2",0,1.5f,1},{"tune1",-1200,1200,0},{"glide",0,.5f,0},{"fm",0,2,0},{"shSlew",0,.25f,0},{"shSeed",1,65535,12345},{"filterAttack",0,2,0},{"filterDecay",0,3,0},{"filterSustain",0,1,0},{"filterRelease",0,3,0}};
static AudioProcessorValueTreeState::ParameterLayout layout(){
 AudioProcessorValueTreeState::ParameterLayout l;
 for(auto s:specs){NormalisableRange<float> r(s.lo,s.hi);if(String(s.id)=="shSeed")r.interval=1;if(String(s.id)=="cutoff")r.setSkewForCentre(620);l.add(std::make_unique<AudioParameterFloat>(ParameterID{s.id,1},s.id,r,s.def));}
 auto add=[&](const char* id,StringArray a,int d=0){l.add(std::make_unique<AudioParameterChoice>(ParameterID{id,1},id,a,d));};
 add("wave",{"SAW","PULSE","SINE","DCO"});add("wave2",{"SAW","PULSE","SINE"});add("mode",{"PURE","IRON","FAULT"});add("arp",{"OFF","UP"});add("octaves",{"1","2","3"});add("sync",{"FREE","LOCK","NOTE"});add("rate",{"1/4","1/8","1/16","1/32"},2);
 add("oct1",{"-2","-1","0","+1","+2"},2);add("oct2",{"-2","-1","0","+1","+2"},2);
 add("hardSync",{"OFF","1 > 2","2 > 1"});add("fmRoute",{"OFF","1 > 2","2 > 1"});add("glideMode",{"ALWAYS","LEGATO"});add("repeat",{"OFF","4","8","16","32"});add("shRate",{"LINK","1/4","1/8","1/16","1/32"});add("ribbonScale",{"BEND","MAJOR","MINOR","DORIAN"});add("ribbonRoot",{"C","C#","D","D#","E","F","F#","G","G#","A","A#","B"});return l;
}
class Processor final:public AudioProcessor{
public:
 AudioProcessorValueTreeState state{*this,nullptr,"DVD",layout()};dvd::Synth synth;MidiKeyboardState keys;
 std::array<std::atomic<float>,256> scope{};std::atomic<unsigned> scopePos{0};std::atomic<float> liveCut{620},liveMod{0};unsigned scopeClock=0;
 Processor():AudioProcessor(BusesProperties().withOutput("Output",AudioChannelSet::stereo(),true)){for(auto& x:scope)x.store(0,std::memory_order_relaxed);setCurrentProgram(5);}
 const String getName()const override{return JucePlugin_Name;}
 bool acceptsMidi()const override{return true;}bool producesMidi()const override{return false;}bool isMidiEffect()const override{return false;}double getTailLengthSeconds()const override{return 3;}
 int getNumPrograms()override{return 12;}int getCurrentProgram()override{return program;}
 const String getProgramName(int i)override{return StringArray{"Electro Pulse","Riot Bass","Knarz","Rubber Bass","Circuit Fault","Raw Circuit","Electro Wire","Electro Square","Sync Stab","Glide Circuit","Clockwork","FM Grit"}[i];}
 void changeProgramName(int,const String&)override{}
 void setCurrentProgram(int i)override{
  if(i<0||i>=12)return;program=i;for(auto s:specs)set(s.id,s.def);
  set("wave",i==0?3:0);set("wave2",i==3?1:0);set("mode",i==4?2:i==0?0:1);set("arp",i==0?1:0);set("octaves",0);set("sync",i==0?1:0);set("rate",2);set("oct1",2);set("oct2",2);set("hardSync",0);set("fmRoute",0);set("glideMode",0);set("repeat",0);set("shRate",0);set("ribbonScale",0);set("ribbonRoot",0);
  set("cutoff", i==0?470:i==1?950:i==2?290:i==3?350:1200);set("res",i==2?.85f:i==3?.7f:.45f);set("drive",i==4?4.7f:i==1?3.5f:1.6f);set("sh",i==0?1.6f:i==4?2.3f:0);set("detune",i==1?-1200:9);
  // Reference-fitted single stable 50% pulse. MIDI controls the groove; S&H colours held notes.
  if(i==7){set("wave",3);set("mode",0);set("gain1",1);set("gain2",0);set("mix",0);set("pwm",.5f);set("cutoff",1550);set("res",.65f);set("drive",1.2f);set("env",0);set("attack",.001f);set("decay",.12f);set("sustain",1);set("release",.01f);set("sh",2);set("sync",1);set("rate",2);set("arp",0);set("volume",.75f);}
  if(i==6){set("wave",3);set("wave2",1);set("mode",1);set("cutoff",560);set("res",.67f);set("drive",1.25f);set("mix",.28f);set("detune",-1200);set("pwm",.35f);set("env",2.0f);set("decay",.135f);set("sustain",.55f);set("release",.065f);set("arp",1);set("sync",1);set("rate",2);set("sh",.85f);set("gate",.52f);set("swing",.06f);}
  if(i==8){set("hardSync",1);set("oct2",3);set("detune",510);set("mix",.85f);set("cutoff",800);set("env",2.4f);set("res",.42f);set("drive",1.9f);set("decay",.12f);}
  if(i==9){set("glide",.12f);set("glideMode",1);set("wave",1);set("pwm",.37f);set("oct2",1);set("mix",.28f);set("cutoff",430);set("res",.58f);set("sustain",.78f);}
  if(i==10){set("wave",3);set("gain2",0);set("mix",0);set("mode",0);set("pwm",.5f);set("cutoff",1250);set("res",.68f);set("drive",1.2f);set("env",0);set("sustain",1);set("sh",2.1f);set("sync",1);set("repeat",3);set("shRate",3);set("shSlew",.005f);set("arp",1);set("gate",.8f);}
  if(i==11){set("fmRoute",2);set("fm",.42f);set("wave2",2);set("oct2",3);set("mix",.12f);set("cutoff",1300);set("mode",2);set("res",.32f);set("drive",1.5f);set("env",1.3f);}
  if(i==5){set("cutoff",720);set("res",.52f);set("drive",2.4f);set("mix",.48f);set("detune",-7);set("env",2.5f);set("sustain",.62f);set("decay",.23f);set("volume",.65f);}
 }
 void set(const char* id,float v){if(auto* p=state.getParameter(id))p->setValueNotifyingHost(p->convertTo0to1(v));}
 float get(const char* id){return state.getRawParameterValue(id)->load();}
 int choice(const char* id){auto* c=dynamic_cast<AudioParameterChoice*>(state.getParameter(id));return c?c->getIndex():0;}
 void prepareToPlay(double sr,int)override{synth.prepare(float(sr));setLatencySamples(11);}
 void releaseResources()override{synth.panic();}
 bool isBusesLayoutSupported(const BusesLayout& l)const override{return l.getMainOutputChannelSet()==AudioChannelSet::mono()||l.getMainOutputChannelSet()==AudioChannelSet::stereo();}
 void processBlock(AudioBuffer<float>& buf,MidiBuffer& midi)override{
  ScopedNoDenormals no;buf.clear();keys.processNextMidiBuffer(midi,0,buf.getNumSamples(),true);auto& p=synth.p;
#define P(id) p.id=get(#id)
  P(cutoff);P(res);P(drive);P(mix);P(pwm);P(detune);P(env);P(attack);P(decay);P(sustain);P(release);P(sh);P(swing);P(gate);P(volume);P(x);P(y);P(ribbon);P(pad);P(gain1);P(gain2);P(tune1);P(glide);P(fm);P(shSlew);P(shSeed);P(filterAttack);P(filterDecay);P(filterSustain);P(filterRelease);
  p.wave=choice("wave");p.wave2=choice("wave2");p.mode=choice("mode");p.arp=choice("arp");p.sync=choice("sync");p.oct1=choice("oct1")-2;p.oct2=choice("oct2")-2;p.hardSync=choice("hardSync");p.fmRoute=choice("fmRoute");p.glideMode=choice("glideMode");p.repeat=choice("repeat");p.shRate=choice("shRate");p.ribbonScale=choice("ribbonScale");p.ribbonRoot=choice("ribbonRoot");
#undef P
  p.octaves=1+choice("octaves");p.rate=1<<choice("rate");
  bool lockClock=false;double startPpq=0;
  if(auto* ph=getPlayHead())if(auto pos=ph->getPosition()){
   if(auto b=pos->getBpm())synth.bpm=float(jlimit(20.,400.,*b));
   if(p.sync==1&&pos->getIsPlaying())if(auto ppq=pos->getPpqPosition()){startPpq=*ppq;lockClock=true;}
  }
  auto it=midi.begin();for(int i=0;i<buf.getNumSamples();++i){while(it!=midi.end()&&(*it).samplePosition<=i){auto m=(*it).getMessage();if(m.isNoteOn())synth.midi(m.getNoteNumber(),true);else if(m.isNoteOff())synth.midi(m.getNoteNumber(),false);else if(m.isAllNotesOff()||m.isAllSoundOff())synth.panic();++it;}if(lockClock)synth.clockHost(startPpq+i*double(synth.bpm)/(60*synth.sr));float v=synth.next();if(++scopeClock>=4){scopeClock=0;unsigned n=scopePos.load(std::memory_order_relaxed);scope[n%scope.size()].store(v,std::memory_order_relaxed);scopePos.store(n+1,std::memory_order_release);}for(int c=0;c<buf.getNumChannels();++c)buf.setSample(c,i,v);}
  liveCut.store(synth.cut,std::memory_order_relaxed);liveMod.store(synth.shValue,std::memory_order_relaxed);
 }
 bool hasEditor()const override{return true;}AudioProcessorEditor* createEditor()override;
 void getStateInformation(MemoryBlock& b)override{auto snapshot=state.copyState();for(auto child:snapshot)if(child.getProperty("id").toString()=="ribbon")child.setProperty("value",0.f,nullptr);auto xml=snapshot.createXml();copyXmlToBinary(*xml,b);}
 void setStateInformation(const void* d,int n)override{if(auto xml=getXmlFromBinary(d,n))if(xml->hasTagName(state.state.getType())){auto snapshot=ValueTree::fromXml(*xml);for(auto child:snapshot)if(child.getProperty("id").toString()=="ribbon")child.setProperty("value",0.f,nullptr);state.replaceState(snapshot);}}
private:int program=0;
};
class XY final:public Component{
 Processor& p;
public:XY(Processor& x):p(x){}
 void paint(Graphics& g)override{g.fillAll(Colour(0xffe6e8e5));g.setColour(Colours::darkgrey);auto b=getLocalBounds().reduced(8);g.drawRect(b);g.drawLine(float(b.getCentreX()),float(b.getY()),float(b.getCentreX()),float(b.getBottom()));g.drawLine(float(b.getX()),float(b.getCentreY()),float(b.getRight()),float(b.getCentreY()));g.setColour(Colour(0xffdb4d28));g.fillEllipse(b.getCentreX()+p.get("x")*b.getWidth()*.5f-6,b.getCentreY()-p.get("y")*b.getHeight()*.5f-6,12,12);}
 void mouseDown(const MouseEvent& e)override{mouseDrag(e);}void mouseDrag(const MouseEvent& e)override{p.set("x",jlimit(-1.f,1.f,2.f*e.position.x/getWidth()-1));p.set("y",jlimit(-1.f,1.f,1-2.f*e.position.y/getHeight()));repaint();}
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
  g.setColour(Colour(0xffb7c4a5));g.setFont(12.f);g.drawText("CUTOFF "+String(p.liveCut.load(),0)+" Hz   S&H "+String(m,2),8,getHeight()-20,getWidth()-16,17,Justification::centredLeft);
 }
};
class Editor final:public AudioProcessorEditor{
 Processor& p;LookAndFeel_V4 lf;OwnedArray<Slider> knobs;OwnedArray<Label> labels;OwnedArray<ComboBox> combos;StringArray knobIds,comboIds;
 std::vector<std::unique_ptr<AudioProcessorValueTreeState::SliderAttachment>> sa;
 std::vector<std::unique_ptr<AudioProcessorValueTreeState::ComboBoxAttachment>> ca;
 MidiKeyboardComponent keyboard;XY xy;SignalField field;ComboBox presets;TextButton pad{"PUNCH"};
public:Editor(Processor& proc):AudioProcessorEditor(proc),p(proc),keyboard(p.keys,MidiKeyboardComponent::horizontalKeyboard),xy(p),field(p){
  lf.setColour(Slider::rotarySliderFillColourId,Colour(0xffdb4d28));lf.setColour(Slider::rotarySliderOutlineColourId,Colour(0xffaeb3ae));lf.setColour(Slider::textBoxTextColourId,Colour(0xff171b18));lf.setColour(Slider::textBoxBackgroundColourId,Colour(0xfffaf8ef));lf.setColour(Slider::textBoxOutlineColourId,Colour(0xff777b72));lf.setColour(Label::textColourId,Colour(0xff171b18));lf.setColour(Label::textWhenEditingColourId,Colour(0xff171b18));lf.setColour(TextEditor::textColourId,Colour(0xff171b18));lf.setColour(TextEditor::backgroundColourId,Colour(0xfffaf8ef));lf.setColour(ComboBox::backgroundColourId,Colour(0xffe6e8e5));lf.setColour(ComboBox::textColourId,Colours::black);setLookAndFeel(&lf);
  for(auto s:specs){if(String(s.id)=="x"||String(s.id)=="y"||String(s.id)=="pad")continue;auto* k=knobs.add(new Slider);knobIds.add(s.id);k->setSliderStyle(String(s.id)=="cutoff"?Slider::RotaryHorizontalVerticalDrag:Slider::LinearHorizontal);k->setTextBoxStyle(Slider::TextBoxRight,false,68,20);
   auto id=String(s.id);
   if(id=="ribbon"){k->setTextBoxStyle(Slider::NoTextBox,true,0,0);k->onDragEnd=[k]{k->setValue(0,sendNotificationSync);};}
   else if(id=="detune"||id=="tune1") k->setTextValueSuffix(" ct");
   else if(id=="cutoff") k->setTextValueSuffix(" Hz");
   else if(id=="attack"||id=="decay"||id=="release"||id=="glide"||id=="shSlew"||id.startsWith("filter")&&id!="filterSustain") k->setTextValueSuffix(" ms");
   else if(id=="pwm"||id=="sustain"||id=="filterSustain"||id=="mix"||id=="res"||id=="volume"||id=="gain1"||id=="gain2"||id=="swing"||id=="gate") k->setTextValueSuffix(" %");addAndMakeVisible(k);auto* l=labels.add(new Label({},String(s.id)=="gain1"?"VCO 1 GAIN":String(s.id)=="gain2"?"VCO 2 GAIN":id=="mix"?"VCO BLEND":id=="detune"?"VCO 2 TUNE":id=="tune1"?"VCO 1 TUNE":id=="filterAttack"?"ATTACK":id=="filterDecay"?"DECAY":id=="filterSustain"?"SUSTAIN":id=="filterRelease"?"RELEASE":id.toUpperCase()));l->setJustificationType(Justification::centred);l->setColour(Label::textColourId,Colours::black);addAndMakeVisible(l);sa.push_back(std::make_unique<AudioProcessorValueTreeState::SliderAttachment>(p.state,s.id,*k));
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
  for(auto id:{"wave","wave2","mode","arp","octaves","sync","rate","oct1","oct2","hardSync","fmRoute","glideMode","repeat","shRate","ribbonScale","ribbonRoot"}){auto* c=combos.add(new ComboBox);comboIds.add(id);auto* choice=dynamic_cast<AudioParameterChoice*>(p.state.getParameter(id));c->addItemList(choice->choices,1);c->setTooltip(String(id)=="wave"?"VCO 1 waveform (set MIX left or turn GAIN 2 down to solo)":String(id)=="mode"?"PURE: headroom / IRON: original analog drive / FAULT: asymmetric overload":id);addAndMakeVisible(c);ca.push_back(std::make_unique<AudioProcessorValueTreeState::ComboBoxAttachment>(p.state,id,*c));}
  for(int i=0;i<p.getNumPrograms();++i)presets.addItem(p.getProgramName(i),i+1);presets.setSelectedId(p.getCurrentProgram()+1,dontSendNotification);presets.onChange=[this]{p.setCurrentProgram(presets.getSelectedId()-1);};addAndMakeVisible(presets);addAndMakeVisible(keyboard);addAndMakeVisible(xy);addAndMakeVisible(field);addAndMakeVisible(pad);pad.onStateChange=[this]{p.set("pad",pad.isDown()?1.f:0.f);};setSize(1200,812);
 }
 ~Editor()override{setLookAndFeel(nullptr);}
 void paint(Graphics& g)override{
  g.fillAll(Colour(0xffe6e5df));g.setColour(Colour(0xff080aa8));g.fillRect(0,0,getWidth(),42);
  g.setColour(Colours::white);g.setFont(22.f);g.drawText("dvd.bass  /  CIRCUIT LAB 003",18,0,500,42,Justification::centredLeft);
  auto panel=[&](Rectangle<int> r,const String& title){g.setColour(Colour(0xfff0efe9));g.fillRoundedRectangle(r.toFloat(),5);g.setColour(Colour(0xff262924));g.drawRoundedRectangle(r.toFloat(),5,1.3f);g.fillRect(r.getX()+5,r.getY()+5,r.getWidth()-10,19);g.setColour(Colours::white);g.setFont(13.f);g.drawText(title,r.getX()+11,r.getY()+5,r.getWidth()-22,19,Justification::centredLeft);};
  panel({12,50,294,272},"SOURCE  /  OSCILLATOR CARTRIDGES");panel({884,50,304,272},"CIRCUIT / LADDER");
  panel({12,330,416,164},"MODULATION / CLOCK");panel({436,330,332,164},"CONTOUR / VCA");panel({776,330,412,164},"PLAY / XY");
  panel({12,502,600,108},"ARP / MOTION");panel({620,502,568,108},"PERFORMANCE / RIBBON");
  panel({12,618,1176,94},"FILTER ENVELOPE / ADSR");
  g.setColour(Colours::black);g.setFont(11.f);
  auto label=[&](const String& t,int x,int y,int w){g.drawText(t,x,y,w,14,Justification::centredLeft);};
  label("VCO 1",22,80,120);label("VCO 2",161,80,120);label("OCT 1",22,120,120);label("OCT 2",161,120,120);
  label("HARD SYNC",22,239,120);label("FM ROUTE",161,239,120);label("CIRCUIT",894,80,120);label("GLIDE MODE",1038,80,135);
  label("CLOCK MODE",22,360,122);label("S&H CLOCK",156,360,122);label("REPEAT",290,360,122);
  label("ARP",22,532,125);label("ARP OCT",168,532,125);label("ARP CLOCK",314,532,125);
 }
 void resized()override{
  presets.setBounds(940,7,246,28);
  auto tile=[&](const char* id,int x,int y,int w,int h=42){int i=knobIds.indexOf(id);if(i>=0){labels[i]->setBounds(x,y,w,15);knobs[i]->setBounds(x,y+15,w,h-15);}};
  auto choiceAt=[&](const char* id,int x,int y,int w){int i=comboIds.indexOf(id);if(i>=0)combos[i]->setBounds(x,y,w,24);};
  choiceAt("wave",22,94,130);choiceAt("wave2",161,94,130);choiceAt("oct1",22,134,130);choiceAt("oct2",161,134,130);
  tile("gain1",22,158,130,39);tile("gain2",161,158,130,39);tile("tune1",22,198,130,39);tile("detune",161,198,130,39);choiceAt("hardSync",22,253,130);choiceAt("fmRoute",161,253,130);
  tile("fm",22,278,130,40);tile("pwm",161,278,130,40);
  field.setBounds(314,50,562,272);
  choiceAt("mode",894,94,135);choiceAt("glideMode",1038,94,135);tile("cutoff",894,122,135,100);tile("res",1038,124,135);tile("drive",1038,167,135);tile("mix",894,224,135);tile("glide",1038,224,135);tile("volume",894,268,279);
  choiceAt("sync",22,374,130);choiceAt("shRate",156,374,130);choiceAt("repeat",290,374,126);tile("sh",22,402,130);tile("shSlew",156,402,130);tile("shSeed",290,402,126);
  tile("env",446,362,152);tile("attack",606,362,152);tile("decay",446,405,152);tile("sustain",606,405,152);tile("release",446,448,312);
  xy.setBounds(786,359,280,125);pad.setBounds(1074,359,104,125);
  choiceAt("arp",22,546,138);choiceAt("octaves",168,546,138);choiceAt("rate",314,546,138);tile("gate",460,532,142);tile("swing",22,571,430,36);
  choiceAt("ribbonScale",630,533,140);choiceAt("ribbonRoot",778,533,90);tile("ribbon",630,565,548,38);
  tile("filterAttack",24,654,270);tile("filterDecay",313,654,270);tile("filterSustain",602,654,270);tile("filterRelease",891,654,270);
  keyboard.setBounds(12,722,1176,78);
 }

};
AudioProcessorEditor* Processor::createEditor(){return new Editor(*this);}
AudioProcessor* JUCE_CALLTYPE createPluginFilter(){return new Processor;}
