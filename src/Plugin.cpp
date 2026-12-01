#include <juce_audio_utils/juce_audio_utils.h>
#include "Synth.h"
using namespace juce;
struct Spec{const char* id;float lo,hi,def;};
static constexpr Spec specs[]={
 {"cutoff",25,16000,620},{"res",0,1,.35f},{"drive",.5f,5,1.5f},{"mix",0,1,.4f},{"pwm",.08f,.92f,.46f},{"detune",-1200,1200,7},{"env",0,5,2.2f},{"attack",.001f,1,.005f},{"decay",.02f,2,.18f},{"sustain",0,1,.45f},{"release",.01f,2,.12f},{"sh",0,4,0},{"swing",0,.45f,.12f},{"gate",.1f,1,.58f},{"volume",0,1,.58f},{"x",-1,1,0},{"y",-1,1,0},{"ribbon",-1,1,0},{"pad",0,1,0},{"gain1",0,1.5f,1},{"gain2",0,1.5f,1}};
static AudioProcessorValueTreeState::ParameterLayout layout(){
 AudioProcessorValueTreeState::ParameterLayout l;
 for(auto s:specs){NormalisableRange<float> r(s.lo,s.hi);if(String(s.id)=="cutoff")r.setSkewForCentre(620);l.add(std::make_unique<AudioParameterFloat>(ParameterID{s.id,1},s.id,r,s.def));}
 auto add=[&](const char* id,StringArray a,int d=0){l.add(std::make_unique<AudioParameterChoice>(ParameterID{id,1},id,a,d));};
 add("wave",{"SAW","PULSE","SINE","DCO"});add("wave2",{"SAW","PULSE","SINE"});add("mode",{"PURE","IRON","FAULT"});add("arp",{"OFF","UP"});add("octaves",{"1","2","3"});add("sync",{"FREE","LOCK","NOTE"});add("rate",{"1/4","1/8","1/16","1/32"},2);return l;
}
class Processor final:public AudioProcessor{
public:
 AudioProcessorValueTreeState state{*this,nullptr,"DVD",layout()};dvd::Synth synth;MidiKeyboardState keys;
 Processor():AudioProcessor(BusesProperties().withOutput("Output",AudioChannelSet::stereo(),true)){setCurrentProgram(5);}
 const String getName()const override{return "DVD BASS";}
 bool acceptsMidi()const override{return true;}bool producesMidi()const override{return false;}bool isMidiEffect()const override{return false;}double getTailLengthSeconds()const override{return 3;}
 int getNumPrograms()override{return 8;}int getCurrentProgram()override{return program;}
 const String getProgramName(int i)override{return StringArray{"Electro Pulse","Riot Bass","Knarz","Rubber Bass","Circuit Fault","Raw Circuit","Electro Wire","Electro Square"}[i];}
 void changeProgramName(int,const String&)override{}
 void setCurrentProgram(int i)override{
  if(i<0||i>=8)return;program=i;for(auto s:specs)set(s.id,s.def);
  set("wave",i==0?3:0);set("wave2",i==3?1:0);set("mode",i==4?2:i==0?0:1);set("arp",i==0?1:0);set("octaves",0);set("sync",i==0?1:0);set("rate",2);
  set("cutoff", i==0?470:i==1?950:i==2?290:i==3?350:1200);set("res",i==2?.85f:i==3?.7f:.45f);set("drive",i==4?4.7f:i==1?3.5f:1.6f);set("sh",i==0?1.6f:i==4?2.3f:0);set("detune",i==1?-1200:9);
  // Reference-fitted single stable 50% pulse. MIDI controls the groove; S&H colours held notes.
  if(i==7){set("wave",3);set("mode",0);set("gain1",1);set("gain2",0);set("mix",0);set("pwm",.5f);set("cutoff",1550);set("res",.65f);set("drive",1.2f);set("env",0);set("attack",.001f);set("decay",.12f);set("sustain",1);set("release",.01f);set("sh",2);set("sync",1);set("rate",2);set("arp",0);set("volume",.75f);}
  if(i==6){set("wave",3);set("wave2",1);set("mode",1);set("cutoff",560);set("res",.67f);set("drive",1.25f);set("mix",.28f);set("detune",-1200);set("pwm",.35f);set("env",2.0f);set("decay",.135f);set("sustain",.55f);set("release",.065f);set("arp",1);set("sync",1);set("rate",2);set("sh",.85f);set("gate",.52f);set("swing",.06f);}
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
  P(cutoff);P(res);P(drive);P(mix);P(pwm);P(detune);P(env);P(attack);P(decay);P(sustain);P(release);P(sh);P(swing);P(gate);P(volume);P(x);P(y);P(ribbon);P(pad);P(gain1);P(gain2);
  p.wave=choice("wave");p.wave2=choice("wave2");p.mode=choice("mode");p.arp=choice("arp");p.sync=choice("sync");
#undef P
  p.octaves=1+choice("octaves");p.rate=1<<choice("rate");
  if(auto* ph=getPlayHead())if(auto pos=ph->getPosition()){
   if(auto b=pos->getBpm())synth.bpm=float(jlimit(20.,400.,*b));
   if(p.sync==1&&pos->getIsPlaying())if(auto ppq=pos->getPpqPosition()){float phase=float(*ppq*p.rate-std::floor(*ppq*p.rate));if(phase+0.02f<synth.shPhase)synth.heldRandom=synth.random();synth.shPhase=phase;}
  }
  auto it=midi.begin();for(int i=0;i<buf.getNumSamples();++i){while(it!=midi.end()&&(*it).samplePosition<=i){auto m=(*it).getMessage();if(m.isNoteOn())synth.midi(m.getNoteNumber(),true);else if(m.isNoteOff())synth.midi(m.getNoteNumber(),false);else if(m.isAllNotesOff()||m.isAllSoundOff())synth.panic();++it;}float v=synth.next();for(int c=0;c<buf.getNumChannels();++c)buf.setSample(c,i,v);}
 }
 bool hasEditor()const override{return true;}AudioProcessorEditor* createEditor()override;
 void getStateInformation(MemoryBlock& b)override{auto xml=state.copyState().createXml();copyXmlToBinary(*xml,b);}
 void setStateInformation(const void* d,int n)override{if(auto xml=getXmlFromBinary(d,n))if(xml->hasTagName(state.state.getType()))state.replaceState(ValueTree::fromXml(*xml));}
private:int program=0;
};
class XY final:public Component{
 Processor& p;
public:XY(Processor& x):p(x){}
 void paint(Graphics& g)override{g.fillAll(Colour(0xffe6e8e5));g.setColour(Colours::darkgrey);auto b=getLocalBounds().reduced(8);g.drawRect(b);g.drawLine(float(b.getCentreX()),float(b.getY()),float(b.getCentreX()),float(b.getBottom()));g.drawLine(float(b.getX()),float(b.getCentreY()),float(b.getRight()),float(b.getCentreY()));g.setColour(Colour(0xffdb4d28));g.fillEllipse(b.getCentreX()+p.get("x")*b.getWidth()*.5f-6,b.getCentreY()-p.get("y")*b.getHeight()*.5f-6,12,12);}
 void mouseDown(const MouseEvent& e)override{mouseDrag(e);}void mouseDrag(const MouseEvent& e)override{p.set("x",jlimit(-1.f,1.f,2.f*e.position.x/getWidth()-1));p.set("y",jlimit(-1.f,1.f,1-2.f*e.position.y/getHeight()));repaint();}
};
class Editor final:public AudioProcessorEditor{
 Processor& p;LookAndFeel_V4 lf;OwnedArray<Slider> knobs;OwnedArray<Label> labels;OwnedArray<ComboBox> combos;
 std::vector<std::unique_ptr<AudioProcessorValueTreeState::SliderAttachment>> sa;
 std::vector<std::unique_ptr<AudioProcessorValueTreeState::ComboBoxAttachment>> ca;
 MidiKeyboardComponent keyboard;XY xy;ComboBox presets;TextButton pad{"PUNCH"};
public:Editor(Processor& proc):AudioProcessorEditor(proc),p(proc),keyboard(p.keys,MidiKeyboardComponent::horizontalKeyboard),xy(p){
  lf.setColour(Slider::rotarySliderFillColourId,Colour(0xffdb4d28));lf.setColour(Slider::rotarySliderOutlineColourId,Colour(0xffaeb3ae));lf.setColour(Slider::textBoxTextColourId,Colours::black);lf.setColour(ComboBox::backgroundColourId,Colour(0xffe6e8e5));lf.setColour(ComboBox::textColourId,Colours::black);setLookAndFeel(&lf);
  for(auto s:specs){if(String(s.id)=="x"||String(s.id)=="y"||String(s.id)=="pad")continue;auto* k=knobs.add(new Slider);k->setSliderStyle(String(s.id)=="ribbon"?Slider::LinearHorizontal:Slider::RotaryHorizontalVerticalDrag);k->setTextBoxStyle(Slider::TextBoxBelow,false,70,20);addAndMakeVisible(k);auto* l=labels.add(new Label({},String(s.id)=="gain1"?"VCO 1 GAIN":String(s.id)=="gain2"?"VCO 2 GAIN":String(s.id)=="mix"?"VCO BLEND":String(s.id).toUpperCase()));l->setJustificationType(Justification::centred);l->setColour(Label::textColourId,Colours::black);addAndMakeVisible(l);sa.push_back(std::make_unique<AudioProcessorValueTreeState::SliderAttachment>(p.state,s.id,*k));}
  for(auto id:{"wave","wave2","mode","arp","octaves","sync","rate"}){auto* c=combos.add(new ComboBox);auto* choice=dynamic_cast<AudioParameterChoice*>(p.state.getParameter(id));c->addItemList(choice->choices,1);c->setTooltip(String(id)=="wave"?"VCO 1 waveform (set MIX left or turn GAIN 2 down to solo)":String(id)=="mode"?"PURE: headroom / IRON: original analog drive / FAULT: asymmetric overload":id);addAndMakeVisible(c);ca.push_back(std::make_unique<AudioProcessorValueTreeState::ComboBoxAttachment>(p.state,id,*c));}
  for(int i=0;i<p.getNumPrograms();++i)presets.addItem(p.getProgramName(i),i+1);presets.setSelectedId(p.getCurrentProgram()+1,dontSendNotification);presets.onChange=[this]{p.setCurrentProgram(presets.getSelectedId()-1);};addAndMakeVisible(presets);addAndMakeVisible(keyboard);addAndMakeVisible(xy);addAndMakeVisible(pad);pad.onStateChange=[this]{p.set("pad",pad.isDown()?1.f:0.f);};setSize(860,520);
 }
 ~Editor()override{setLookAndFeel(nullptr);}
 void paint(Graphics& g)override{g.fillAll(Colour(0xfff4f3ef));g.setColour(Colour(0xff1d2424));g.setFont(28);g.drawText("DVD / BASS",24,8,350,44,Justification::centredLeft);g.setFont(13);g.drawText("CIRCUIT LAB 001   /   MONOPHONIC RESEARCH INSTRUMENT",24,52,800,20,Justification::centredLeft);g.setColour(Colour(0xffdb4d28));g.fillRect(24,78,getWidth()-48,2);g.setColour(Colours::black);g.setFont(11);g.drawText("JOYSTICK   /   PWM + CUTOFF",670,226,180,18,Justification::centred);const char* names[]={"VCO 1","VCO 2","CIRCUIT","ARP","OCTAVE","S&H MODE","CLOCK"};for(int i=0;i<7;++i)g.drawText(names[i],24+i*116,90,108,16,Justification::centred);}
 void resized()override{presets.setBounds(605,18,230,30);for(int i=0;i<combos.size();++i)combos[i]->setBounds(24+i*116,108,108,30);for(int i=0;i<knobs.size();++i){int x=24+(i%7)*91,y=148+(i/7)*92;labels[i]->setBounds(x,y,90,16);knobs[i]->setBounds(x,y+17,90,74);}xy.setBounds(680,250,150,112);pad.setBounds(680,373,150,36);keyboard.setBounds(24,438,812,70);}
};
AudioProcessorEditor* Processor::createEditor(){return new Editor(*this);}
AudioProcessor* JUCE_CALLTYPE createPluginFilter(){return new Processor;}
