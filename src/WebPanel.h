#pragma once
// Round 6 front panel: ui/index.html in the system web view (WebView2 on Windows, WKWebView on macOS).
// JS -> C++ event "dvd": {op:"ready"|"setn"|"begin"|"end"|"program"|"page", id, n, g, d}
// C++ -> JS events: "full" (every parameter with range) and "tick" (changed values + output level).
// Without a usable web view the editor shows only the classic 0.3 panel.
#include <juce_gui_extra/juce_gui_extra.h>
#include "BinaryData.h"
#include <cstring>
#include <limits>

class Editor final:public AudioProcessorEditor,private Timer{
public:
 explicit Editor(Processor& proc):AudioProcessorEditor(proc),p(proc),classic(proc){
  for(auto* param:p.getParameters())if(auto* r=dynamic_cast<RangedAudioParameter*>(param))params.add(r);
  last.assign(size_t(params.size()),std::numeric_limits<float>::quiet_NaN());
  classic.onBack=[this]{showClassic(false);};
  addChildComponent(classic);
  if(webSupported()){
   browser=std::make_unique<WebBrowserComponent>(options());
   addAndMakeVisible(*browser);
   browser->goToURL(WebBrowserComponent::getResourceProviderRoot());
  }
  showClassic(browser==nullptr);
  startTimerHz(30);
 }
 ~Editor()override{stopTimer();}
 void resized()override{
  if(browser)browser->setBounds(getLocalBounds());
  classic.setBounds(0,0,1200,812);
 }
private:
 Processor& p;
 ClassicPanel classic;
 std::unique_ptr<WebBrowserComponent> browser;
 Array<RangedAudioParameter*> params;
 std::vector<float> last;
 bool ready=false,classicShown=false;
 int lastProgram=-1;
 static constexpr int panelW=1120,panelH=840; // 4:3, drag the corner; 1280x960 is pixel-exact 2x

 static auto backend(){
 #if JUCE_WINDOWS
  return WebBrowserComponent::Options::Backend::webview2;
 #else
  return WebBrowserComponent::Options::Backend::defaultBackend;
 #endif
 }
 static bool webSupported(){
 #if JUCE_WEB_BROWSER
  return WebBrowserComponent::areOptionsSupported(WebBrowserComponent::Options{}.withBackend(backend()).withNativeIntegrationEnabled());
 #else
  return false;
 #endif
 }
 WebBrowserComponent::Options options(){
  return WebBrowserComponent::Options{}
   .withBackend(backend())
   .withWinWebView2Options(WebBrowserComponent::Options::WinWebView2{}
     .withUserDataFolder(File::getSpecialLocation(File::tempDirectory).getChildFile("dvd.bass-webview"))
     .withStatusBarDisabled()
     .withBackgroundColour(Colour(0xff0000aa)))
   .withNativeIntegrationEnabled()
   .withKeepPageLoadedWhenBrowserIsHidden()
   .withEventListener("dvd",[this](const var& v){handle(v);})
   .withResourceProvider([](const String& url){return resource(url);});
 }
 static std::optional<WebBrowserComponent::Resource> resource(const String& url){
  auto path=url.upToFirstOccurrenceOf("?",false,false).fromLastOccurrenceOf("/",false,false);
  if(path.isEmpty())path="index.html";
  for(int i=0;i<BinaryData::namedResourceListSize;++i){
   if(path!=BinaryData::originalFilenames[i])continue;
   int size=0;const char* data=BinaryData::getNamedResource(BinaryData::namedResourceList[i],size);
   if(data==nullptr)return std::nullopt;
   std::vector<std::byte> bytes(static_cast<size_t>(size));std::memcpy(bytes.data(),data,size_t(size));
   const char* mime=path.endsWith(".html")?"text/html; charset=utf-8":path.endsWith(".woff2")?"font/woff2":"application/octet-stream";
   return WebBrowserComponent::Resource{std::move(bytes),mime};
  }
  return std::nullopt;
 }
 void showClassic(bool on){
  classicShown=on;
  classic.setVisible(on);
  if(browser)browser->setVisible(!on);
  if(on){setResizable(false,false);setSize(1200,812);}
  else{
   setResizable(true,true);
   setResizeLimits(640,480,1920,1440);
   if(auto* c=getConstrainer())c->setFixedAspectRatio(4.0/3.0);
   setSize(panelW,panelH);
  }
 }
 RangedAudioParameter* find(const var& id)const{
  const auto s=id.toString();
  for(auto* q:params)if(q->getParameterID()==s)return q;
  return nullptr;
 }
 void handle(const var& v){
  const auto op=v["op"].toString();
  if(op=="ready"){ready=true;sendFull();return;}
  if(op=="page"){showClassic(true);return;}
  if(op=="program"){
   const int n=p.getNumPrograms(),d=int(v["d"]);
   p.setCurrentProgram(((p.getCurrentProgram()+(d==0?1:d))%n+n)%n);
   return;
  }
  auto* q=find(v["id"]);
  if(q==nullptr)return;
  if(op=="begin")q->beginChangeGesture();
  else if(op=="end")q->endChangeGesture();
  else if(op=="setn"){
   const bool once=bool(v["g"]);
   if(once)q->beginChangeGesture();
   q->setValueNotifyingHost(jlimit(0.f,1.f,float(double(v["n"]))));
   if(once)q->endChangeGesture();
  }
 }
 var programInfo(){
  auto* o=new DynamicObject();
  o->setProperty("program",p.getCurrentProgram());
  o->setProperty("name",p.getProgramName(p.getCurrentProgram()));
  return var(o);
 }
 void sendFull(){
  if(!browser)return;
  Array<var> list;
  for(size_t i=0;i<size_t(params.size());++i){
   auto* q=params[int(i)];
   const auto& r=q->getNormalisableRange();
   auto* e=new DynamicObject();
   e->setProperty("id",q->getParameterID());
   e->setProperty("n",q->getValue());
   e->setProperty("lo",r.start);e->setProperty("hi",r.end);e->setProperty("skew",r.skew);
   e->setProperty("d",q->getDefaultValue());
   last[i]=q->getValue();
   list.add(var(e));
  }
  auto* o=new DynamicObject();
  o->setProperty("params",list);
  o->setProperty("preset",programInfo());
  lastProgram=p.getCurrentProgram();
  browser->emitEventIfBrowserIsVisible("full",var(o));
 }
 void timerCallback()override{
  if(!browser||!ready||classicShown)return;
  Array<var> changed;
  for(size_t i=0;i<size_t(params.size());++i){
   const float n=params[int(i)]->getValue();
   if(n==last[i])continue;
   last[i]=n;
   auto* e=new DynamicObject();
   e->setProperty("id",params[int(i)]->getParameterID());
   e->setProperty("n",n);
   changed.add(var(e));
  }
  auto* o=new DynamicObject();
  o->setProperty("params",changed);
  o->setProperty("out",p.liveOut.load(std::memory_order_relaxed));
  o->setProperty("cut",p.liveCut.load(std::memory_order_relaxed));
  o->setProperty("mod",p.liveMod.load(std::memory_order_relaxed));
  o->setProperty("bpm",p.synth.bpm);
  if(p.getCurrentProgram()!=lastProgram){lastProgram=p.getCurrentProgram();o->setProperty("preset",programInfo());}
  browser->emitEventIfBrowserIsVisible("tick",var(o));
 }
};
