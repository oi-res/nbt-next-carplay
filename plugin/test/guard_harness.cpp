#include <stdint.h>
#include <stdio.h>
#include <unistd.h>
#include <stdlib.h>
#include <time.h>
#include <string.h>
#include <string>
#include <sys/stat.h>
namespace bmw {
template<class T> class BasicString { public: BasicString(const T*); BasicString(const BasicString&); ~BasicString(); T* data_; };
template<> BasicString<unsigned short>::BasicString(const unsigned short* s){ size_t n=0; while(s[n])++n; data_=new unsigned short[n+1]; memcpy(data_,s,(n+1)*2); }
template<> BasicString<unsigned short>::~BasicString(){ delete[] data_; }
template<> BasicString<char>::BasicString(const char*){} template<> BasicString<char>::BasicString(const BasicString&){} template<> BasicString<char>::~BasicString(){}
class Runnable { public: virtual ~Runnable(){} virtual void run()=0; };
class IDispatcher; class Bundle; class IPluginApp;
class Parcel { public: Parcel(){} explicit Parcel(bool); bool readBool(bool&) const; void setDataPos(unsigned); bool v; uint32_t pad_[5]; };
Parcel::Parcel(bool b){ v=b; } void Parcel::setDataPos(unsigned){}
bool Parcel::readBool(bool& o) const { o=v; return true; }
template<class R,class A1,class A2,class A3,class A4> struct Delegate { void* object; R (*stub)(void*,A1); };
typedef Delegate<bool,const Parcel&,void,void,void> ActionDelegate;
typedef Delegate<bool,const BasicString<unsigned short>&,void,void,void> CdsDelegate;
class TextID { public: explicit TextID(unsigned); private: uint32_t s_[4]; };
TextID::TextID(unsigned){}
class PluginApp { public: PluginApp(IDispatcher&,BasicString<char>,const Bundle&,const Bundle&); ~PluginApp(); void post(Runnable*,unsigned); void triggerEvent(unsigned); void triggerEvent(unsigned,const Parcel&);
  void updateModel(unsigned,const TextID&); void updateModel(unsigned,bool); void updateModel(unsigned,const BasicString<unsigned short>&); void addHandler(unsigned,const ActionDelegate&); void addHandler(unsigned,unsigned,const ActionDelegate&); void setProperty(unsigned,unsigned,const Parcel&); bool start(); void cdsAddPropertyChangedEventHandler(BasicString<char>&,unsigned,const CdsDelegate&); private: uint32_t o_[1024]; };
PluginApp::PluginApp(IDispatcher&,BasicString<char>,const Bundle&,const Bundle&){} PluginApp::~PluginApp(){}
void PluginApp::post(Runnable*,unsigned){}
void PluginApp::triggerEvent(unsigned){}
void PluginApp::triggerEvent(unsigned,const Parcel&){}
void PluginApp::updateModel(unsigned,const TextID&){}
void PluginApp::updateModel(unsigned,bool){}
void PluginApp::updateModel(unsigned,const BasicString<unsigned short>&){}
void PluginApp::addHandler(unsigned,const ActionDelegate&){}
void PluginApp::addHandler(unsigned,unsigned,const ActionDelegate&){}
void PluginApp::setProperty(unsigned,unsigned,const Parcel&){}
bool PluginApp::start(){ return true; }
void PluginApp::cdsAddPropertyChangedEventHandler(BasicString<char>&,unsigned,const CdsDelegate&){}
}
struct PluginAppInfo { uint16_t major,minor; const char* name; const char* vendor;
  bmw::IPluginApp*(*create)(bmw::IDispatcher&,const char*,const bmw::Bundle&,const bmw::Bundle&); void(*destroy)(bmw::IPluginApp*); };
extern "C" PluginAppInfo pluginAppInfo;
static const char* const kDir="/var/opt/hmi/data/rw/Plugins/NbtCarPlay";
static const char* const kLive="/dev/shmem/cpd-live";
static int bad=0;
static void ck(bool ok,const char* what){ printf("%s: %s\n",ok?"ok  ":"FAIL",what); if(!ok)bad=1; }
static std::string statePath(const char* name){ return std::string(kDir)+"/"+name; }
static std::string get(const char* path){ FILE* f=fopen(path,"r"); if(!f)return ""; char b[65536]; size_t n=fread(b,1,sizeof(b)-1,f); fclose(f); return std::string(b,n); }
static std::string getState(const char* name){ return get(statePath(name).c_str()); }
static void put(const char* path,const char* text){ FILE* f=fopen(path,"w"); if(f){fputs(text,f);fclose(f);} }
static void putState(const char* name,const char* text){ put(statePath(name).c_str(),text); }
static int number(const char* name){ return atoi(getState(name).c_str()); }
static void clearLog(){ put("/var/carplay.log",""); }
static void prepare(){
  mkdir("/var/opt",0755); mkdir("/var/opt/hmi",0755); mkdir("/var/opt/hmi/data",0755); mkdir("/var/opt/hmi/data/rw",0755);
  mkdir("/var/opt/hmi/data/rw/Plugins",0755); mkdir(kDir,0755);
}
static void clean(){
  const char* const names[]={"boots","boots.tmp","cpd-boots","cpd-boots.tmp","proven","proven.tmp"};
  for(size_t i=0;i<sizeof(names)/sizeof(names[0]);++i)unlink(statePath(names[i]).c_str());
  unlink(kLive); clearLog();
}
static bmw::IPluginApp* start(){ return pluginAppInfo.create(*(bmw::IDispatcher*)0,"x",*(bmw::Bundle*)0,*(bmw::Bundle*)0); }
static void stop(bmw::IPluginApp* app){ if(app)pluginAppInfo.destroy(app); unlink(kLive); }
static bool waitText(const char* path,const char* text,int timeoutMs){
  for(int t=0;t<timeoutMs;t+=25){ if(get(path).find(text)!=std::string::npos)return true; usleep(25000); }
  return get(path).find(text)!=std::string::npos;
}
static bool waitState(const char* name,const char* text,int timeoutMs){ return waitText(statePath(name).c_str(),text,timeoutMs); }
static bool waitNumber(const char* name,int value,int timeoutMs){
  char b[24]; snprintf(b,sizeof(b),"%d\n",value); return waitState(name,b,timeoutMs);
}
static bool waitLog(const char* event,int timeoutMs=3000){ return waitText("/var/carplay.log",event,timeoutMs); }
static void proven(){ putState("proven","fps60-test1-2026.12.23\n"); }
int main(){
  prepare();
  clean();
  for(int i=1;i<=3;++i){
    bmw::IPluginApp* app=start(); ck(app!=0&&number("boots")==i,"unproven short start is counted"); stop(app); usleep(50000);
  }
  bmw::IPluginApp* blocked=start();
  ck(blocked==0,"three short unproven starts keep the menu disabled");
  ck(number("boots")==3,"menu guard preserves the terminal counter");
  ck(waitLog("event=start refused by menu protection value=3"),"menu refusal is journaled");

  clean();
  bmw::IPluginApp* app=start();
  ck(app!=0,"proof session creates the plugin");
  ck(waitState("proven","fps60-test1-2026.12.23",5000),"stable start writes the build marker");
  ck(waitNumber("boots",0,3000),"stable start clears boots");
  ck(waitLog("event=version marked proven value=1"),"proof event is journaled");
  stop(app);
  for(int i=0;i<3;++i){ app=start(); ck(app!=0,"proven short start is allowed"); stop(app); usleep(50000); }
  ck(number("boots")==0,"proven short starts never arm the menu guard");
  app=start(); ck(waitLog("event=proven build: menu protection bypassed value=0"),"proven build bypass is journaled"); stop(app);

  clean(); putState("proven","another-build\n");
  app=start(); ck(app!=0&&number("boots")==1,"a different build must prove itself again"); stop(app);

  clean(); proven();
  app=start(); usleep(200000); stop(app);
  ck(number("cpd-boots")==0,"an HMI session without a phone does not arm the cpd guard");

  clean(); proven();
  for(int i=1;i<=3;++i){
    app=start(); put(kLive,""); ck(waitNumber("cpd-boots",i,3000),"phone session increments cpd-boots once"); stop(app); usleep(50000);
  }
  app=start();
  ck(app!=0,"cpd guard leaves the plugin menu alive");
  ck(waitLog("event=cpd start refused by restart guard value=3"),"the fourth cpd launch is refused");
  ck(waitNumber("cpd-boots",0,3000),"cpd guard rearms itself for the next HMI session");
  stop(app);
  clearLog(); app=start();
  ck(waitLog("event=cpd previous restart count value=0"),"next HMI session starts with a rearmed cpd guard");
  ck(!waitLog("event=cpd start refused by restart guard",300),"rearmed session does not refuse cpd");
  stop(app);

  clean(); proven(); putState("cpd-boots","2\n");
  app=start(); put(kLive,"");
  ck(waitNumber("cpd-boots",3,3000),"stability test counts its phone session");
  ck(waitLog("event=cpd stable timer started value=0"),"cpd stable timer starts after the proof interval");
  ck(waitLog("event=cpd restart counter cleared value=0",8000),"stable phone session clears cpd-boots");
  ck(number("cpd-boots")==0,"cpd-boots is zero after the stable interval");
  stop(app);

  clean(); proven();
  app=start(); usleep(2500000); put(kLive,"");
  ck(waitNumber("cpd-boots",1,3000),"phone appearing after the proof interval is still counted");
  ck(waitLog("event=cpd stable timer started value=0"),"late phone starts the stability timer");
  stop(app);

  clean();
  app=start(); stop(app); usleep(3000000);
  ck(getState("proven").empty(),"destroyed session cannot write proven later");
  ck(number("boots")==1,"destroyed session cannot clear boots later");
  ck(get("/var/carplay.log").find("event=version marked proven")==std::string::npos,"no late proof event after destroy");
  ck(get("/var/carplay.log").find("event=destroy completed value=0")!=std::string::npos,"destroy completion is journaled");

  clean();
  puts(bad?"GUARD RESULT: FAIL":"GUARD RESULT: PASS");
  return bad;
}
