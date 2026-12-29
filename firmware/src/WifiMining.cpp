#include "WifiMining.h"
#include "WifiSetupPage.h"
#include "TlsRoots.h"
#include "Mining.h"
#include "Dashboard.h"
#include "Diagnostics.h"
#include <Arduino.h>
#include <ArduinoJson.h>
#include <WiFi.h>
#include <WiFiClientSecure.h>
#include <WebServer.h>
#include <DNSServer.h>
#include <Preferences.h>
#include <mbedtls/sha256.h>
#include <esp_system.h>
#include <cmath>
#include <cstring>
#include <ctime>
#include <atomic>

namespace dungeon {
namespace {
portMUX_TYPE displayMux=portMUX_INITIALIZER_UNLOCKED;
WifiDisplay displayState{};
std::atomic<bool> setupRequested{false};
TaskHandle_t taskHandle=nullptr;
uint32_t buttonDown=0;
bool buttonFired=false;
struct Settings {
 String ssid,pass,host,user,workerPass;
 uint16_t port=3333;
 bool tls=false;
};
void display(bool setup,bool connected,const char* message,const char* net="",const char* pass="",const char* ip="") {
 portENTER_CRITICAL(&displayMux);
 displayState.setup=setup;displayState.connected=connected;
 strlcpy(displayState.message,message,sizeof(displayState.message));
 strlcpy(displayState.network,net,sizeof(displayState.network));
 strlcpy(displayState.password,pass,sizeof(displayState.password));
 strlcpy(displayState.address,ip,sizeof(displayState.address));
 portEXIT_CRITICAL(&displayMux);
}
bool load(Settings& s) {
 Preferences p;if(!p.begin("dungeon-wifi",true)) return false;
 s.ssid=p.getString("ssid","");s.pass=p.getString("pass","");
 s.host=p.getString("host","pool.nerdminers.org");s.user=p.getString("user","");
 s.workerPass=p.getString("workerPass","x");s.port=p.getUShort("port",3333);
 s.tls=p.getBool("tls",false);p.end();
 // Public Pool raised its minimum difficulty and no longer serves micro-miners.
 // Move legacy LilyGO profiles to the pool maintained for low-hash devices.
 if(s.host.equalsIgnoreCase("public-pool.io")) {
  s.host="pool.nerdminers.org";s.port=3333;s.tls=false;
  if(s.user.indexOf('.')<0)s.user+=".lilygo";
  Preferences migration;
  if(migration.begin("dungeon-wifi",false)) {
   migration.putString("host",s.host);migration.putUShort("port",s.port);
   migration.putBool("tls",s.tls);migration.putString("user",s.user);migration.end();
  }
 }
 return s.ssid.length() && s.host.length() && s.user.length() && s.port;
}
bool validHost(const String& s) {
 if(!s.length() || s.length()>120 || s[0]=='.' || s[s.length()-1]=='.') return false;
 for(size_t i=0;i<s.length();i++) if(!isalnum((unsigned char)s[i]) && s[i]!='.' && s[i]!='-') return false;
 return true;
}
String randomText(unsigned n) {
 const char alphabet[]="ABCDEFGHJKLMNPQRSTUVWXYZ23456789";
 String s;s.reserve(n);
 for(unsigned i=0;i<n;i++) s+=alphabet[esp_random()%(sizeof(alphabet)-1)];
 return s;
}
void portal() {
 dashboardStop();
 miningStop();
 WiFi.disconnect(true,false);WiFi.mode(WIFI_AP);
 String name="InfiniteDungeon-"+randomText(4),pass=randomText(12),token=randomText(24);
 if(!WiFi.softAP(name.c_str(),pass.c_str())) {
  display(false,false,"Falha ao abrir configuracao");return;
 }
 String ip=WiFi.softAPIP().toString();
 Serial.println("Infinite Dungeon: Wi-Fi setup ready.");
 display(true,false,"Configure pelo celular",name.c_str(),pass.c_str(),ip.c_str());
 DNSServer dns;dns.start(53,"*",WiFi.softAPIP());
 WebServer web(80);
 web.on("/",HTTP_GET,[&](){
  String page=FPSTR(WifiSetupPage);page.replace("%TOKEN%",token);
  web.sendHeader("Cache-Control","no-store");web.send(200,"text/html; charset=utf-8",page);
 });
 web.on("/save",HTTP_POST,[&](){
  if(web.arg("token")!=token) {web.send(403,"text/plain","Token invalido.");return;}
  String ssid=web.arg("ssid"),passIn=web.arg("wifiPass"),host=web.arg("host");
  String user=web.arg("user"),pw=web.arg("poolPass"),portText=web.arg("port"),tls=web.arg("tls");
  unsigned long port=portText.toInt();
  if(!ssid.length() || ssid.length()>32 || passIn.length()>63 || !validHost(host) ||
     !user.length() || user.length()>128 || pw.length()>64 || port<1 || port>65535 ||
     (tls!="1" && tls!="0")) {
   web.send(400,"text/plain","Dados invalidos. Volte e confira os campos.");return;
  }
  Preferences p;
  if(!p.begin("dungeon-wifi",false)) {web.send(500,"text/plain","Falha ao salvar.");return;}
  bool ok=p.putString("ssid",ssid)>0;
  p.putString("pass",passIn);p.putString("host",host);p.putString("user",user);
  p.putString("workerPass",pw.length()?pw:"x");p.putUShort("port",port);p.putBool("tls",tls=="1");
  p.putBool("wifiMode",true);p.end();
  if(!ok) {web.send(500,"text/plain","Falha ao salvar.");return;}
  web.send(200,"text/html; charset=utf-8","<h2>Configuracao salva</h2><p>A placa vai reiniciar.</p>");
  delay(800);ESP.restart();
 });
 web.onNotFound([&](){web.sendHeader("Location","http://"+ip+"/",true);web.send(302,"text/plain","");});
 web.begin();
 while(true) {dns.processNextRequest();web.handleClient();vTaskDelay(pdMS_TO_TICKS(10));}
}
int hexDigit(char c) {
 if(c>='0'&&c<='9')return c-'0';
 if(c>='a'&&c<='f')return c-'a'+10;
 if(c>='A'&&c<='F')return c-'A'+10;
 return -1;
}
bool decodeHex(const char* s,uint8_t* out,size_t n) {
 if(!s || strlen(s)!=2*n)return false;
 for(size_t i=0;i<n;i++) {int a=hexDigit(s[i*2]),b=hexDigit(s[i*2+1]);if(a<0||b<0)return false;out[i]=uint8_t(a*16+b);}
 return true;
}
String encodeHex(const uint8_t* b,size_t n) {
 const char h[]="0123456789abcdef";String s;s.reserve(n*2);
 for(size_t i=0;i<n;i++){s+=h[b[i]>>4];s+=h[b[i]&15];}return s;
}
bool shaD(const uint8_t* data,size_t n,uint8_t out[32]) {
 uint8_t first[32];
 return !mbedtls_sha256_ret(data,n,first,0) && !mbedtls_sha256_ret(first,32,out,0);
}
bool makeTarget(double difficulty,uint8_t target[32]) {
 if(!std::isfinite(difficulty) || difficulty<=0 || difficulty>1e30) return false;
 // DIFF1 = 0xffff * 256^26. Divide its leading mantissa in base 256.
 double q=65535.0/difficulty;
 memset(target,0,32);
 if(!std::isfinite(q) || q>=281474976710656.0) {memset(target,255,32);return true;}
 for(int i=5;i>=0;i--) {target[i]=uint8_t(fmod(q,256.0));q=floor(q/256.0);}
 q=65535.0/difficulty; q-=floor(q);
 for(int i=6;i<32;i++) {q*=256.0;target[i]=uint8_t(q);q-=floor(q);}
 for(int i=0;i<32;i++) if(target[i]) return true;
 return false;
}
struct Work {
 String id,time,extra,params;
 uint8_t header[80],target[32];
 bool valid=false;
};
bool buildWork(JsonArrayConst p,const String& extra1,unsigned extraSize,uint64_t counter,double diff,Work& w) {
 if(p.size()<9 || extraSize<1 || extraSize>16 || !p[4].is<JsonArrayConst>())return false;
 const char* id=p[0].as<const char*>();const char* c1=p[2].as<const char*>();const char* c2=p[3].as<const char*>();
 const char* prev=p[1].as<const char*>();const char* ver=p[5].as<const char*>();
 const char* bits=p[6].as<const char*>();const char* time=p[7].as<const char*>();
 if(!id||!c1||!c2||!prev||!ver||!bits||!time) return false;
 uint8_t extraBytes[16]={};
 for(unsigned i=0;i<extraSize && i<8;i++) extraBytes[extraSize-1-i]=uint8_t(counter>>(8*i));
 String extra=encodeHex(extraBytes,extraSize);
 size_t chars=strlen(c1)+extra1.length()+extra.length()+strlen(c2);
 if(chars>16384 || chars%2) return false;
 String coin=String(c1)+extra1+extra+c2;
 uint8_t* raw=(uint8_t*)malloc(chars/2 ? chars/2 : 1);
 if(!raw) return false;
 bool ok=decodeHex(coin.c_str(),raw,chars/2);
 uint8_t root[32];if(ok) ok=shaD(raw,chars/2,root);free(raw);
 if(!ok) return false;
 for(JsonVariantConst branch:p[4].as<JsonArrayConst>()) {
  uint8_t pair[64];memcpy(pair,root,32);
  if(!decodeHex(branch.as<const char*>(),pair+32,32) || !shaD(pair,64,root)) return false;
 }
 uint8_t v[4],ph[32],t[4],b[4];
 if(!decodeHex(ver,v,4)||!decodeHex(prev,ph,32)||!decodeHex(time,t,4)||!decodeHex(bits,b,4)||
    !makeTarget(diff,w.target)) return false;
 for(int i=0;i<4;i++) w.header[i]=v[3-i];
 for(int i=0;i<32;i++) w.header[4+i]=ph[(i/4)*4+3-i%4];
 memcpy(w.header+36,root,32);
 for(int i=0;i<4;i++){w.header[68+i]=t[3-i];w.header[72+i]=b[3-i];w.header[76+i]=0;}
 w.id=id;w.time=time;w.extra=extra;w.valid=true;return true;
}
bool send(Client& client,uint32_t id,const char* method,JsonDocument& params) {
 JsonDocument msg;msg["id"]=id;msg["method"]=method;msg["params"]=params.as<JsonVariant>();
 String line;serializeJson(msg,line);line+='\n';
 return client.write((const uint8_t*)line.c_str(),line.length())==line.length();
}
bool beginWork(const Work& w) {
 String h=encodeHex(w.header,80),t=encodeHex(w.target,32);
 return miningJob(h.c_str(),t.c_str(),0);
}
void poolSession(const Settings& s,Client& client) {
 JsonDocument sub;sub.add("NerdMinerV2/1.8.3");
 JsonDocument auth;auth.add(s.user);auth.add(s.workerPass);
 if(!send(client,1,"mining.subscribe",sub)||!send(client,2,"mining.authorize",auth)) return;
 String extra1,line,pendingNotify;unsigned extraSize=0;uint64_t counter=0;
 bool authorized=false;double difficulty=1;
 uint32_t pendingShares[32]={};
 Work work;uint32_t seq=3,lastStatus=millis(),lastMessage=millis();
 display(false,true,"Aguardando trabalho da pool");
 while(WiFi.status()==WL_CONNECTED && client.connected() && !setupRequested.load()) {
  dashboardPoll();
  uint32_t now=millis();
  for(unsigned budget=0;client.available() && budget<4096;budget++) {
   int c=client.read();if(c<0)break;
   if(c!='\n') {if(line.length()>=32768)return;line+=char(c);continue;}
   if(!line.length())continue;
   JsonDocument msg;
   if(deserializeJson(msg,line)) {line="";return;}
   line="";lastMessage=now;
   uint32_t id=msg["id"]|0u;
   const char* method=msg["method"]|"";
   if(id>=3) {
    for(auto &pending:pendingShares)if(pending==id) {
     diagnosticsShare(msg["result"].is<bool>() && msg["result"].as<bool>() && msg["error"].isNull());
     pending=0;break;
    }
   }
   if(id==1) {
    if(!msg["error"].isNull() || !msg["result"].is<JsonArrayConst>()) {
     diagnosticsEvent(EventCode::PoolRejected);display(false,true,"Pool recusou este minerador");return;
    }
    JsonArrayConst r=msg["result"].as<JsonArrayConst>();
    if(r.size()<3) {diagnosticsEvent(EventCode::PoolRejected);display(false,true,"Resposta Stratum invalida");return;}
    extra1=r[1].as<String>();extraSize=r[2]|0u;
    if(!extra1.length() || extraSize<1 || extraSize>16) return;
   } else if(id==2) {
    if(!(msg["result"]|false)) {diagnosticsEvent(EventCode::PoolRejected);display(false,true,"Identificador recusado");return;}
    authorized=true;diagnosticsPoolConnected(true);diagnosticsPoolDifficulty(difficulty);
   } else if(!strcmp(method,"mining.set_difficulty")) {
    difficulty=msg["params"][0].as<double>();
    diagnosticsPoolDifficulty(difficulty);
   } else if(!strcmp(method,"mining.set_extranonce")) {
    extra1=msg["params"][0].as<String>();extraSize=msg["params"][1]|0u;
   } else if(!strcmp(method,"mining.notify")) {
    pendingNotify="";serializeJson(msg["params"],pendingNotify);
   } else if(!strcmp(method,"client.reconnect")) return;
  }
  if(authorized && extraSize && pendingNotify.length()) {
   JsonDocument params;
   if(deserializeJson(params,pendingNotify) ||
      !buildWork(params.as<JsonArrayConst>(),extra1,extraSize,counter++,difficulty,work) || !beginWork(work)) {
    display(false,true,"Trabalho invalido da pool");return;
   }
   pendingNotify="";display(false,true,"Minerando por Wi-Fi");
  }
  if(uint32_t(now-lastMessage)>300000) return;
  if(uint32_t(now-lastStatus)>=2000) {
   lastStatus=now;
   if(work.valid) {
    miningHeartbeat();
    if(miningFound()) {
     uint32_t nonce=miningNonce();char n[9];snprintf(n,sizeof(n),"%08lx",(unsigned long)nonce);
     JsonDocument submit;submit.add(s.user);submit.add(work.id);submit.add(work.extra);submit.add(work.time);submit.add(n);
     uint32_t shareId=seq++;
     if(!send(client,shareId,"mining.submit",submit))return;
     pendingShares[shareId%32]=shareId;
     uint32_t next=miningNextNonce();
     if(next!=UINT32_MAX) {
      String h=encodeHex(work.header,80),t=encodeHex(work.target,32);
      if(!miningJob(h.c_str(),t.c_str(),next))return;
     } else return;
    } else if(!miningActive() && !miningThermalPause()) return;
   }
  }
  vTaskDelay(pdMS_TO_TICKS(10));
 }
}
void wifiTask(void*) {
 Settings s;if(!load(s)) {portal();vTaskDelete(nullptr);return;}
 WiFi.persistent(false);WiFi.mode(WIFI_STA);WiFi.setAutoReconnect(true);
 WiFi.begin(s.ssid.c_str(),s.pass.c_str());
 uint32_t started=millis();
 display(false,false,"Conectando ao Wi-Fi");
 while(WiFi.status()!=WL_CONNECTED && uint32_t(millis()-started)<25000 && !setupRequested.load()) {
  vTaskDelay(pdMS_TO_TICKS(250));
 }
 if(WiFi.status()!=WL_CONNECTED || setupRequested.load()) {
  if(!setupRequested.load())diagnosticsEvent(EventCode::WifiConnectFailed);
  portal();vTaskDelete(nullptr);return;
 }
 dashboardBegin();
 configTime(0,0,"pool.ntp.org","time.google.com");
 if(s.tls) {
  display(false,true,"Ajustando horario para TLS");
  started=millis();
  while(time(nullptr)<1700000000 && uint32_t(millis()-started)<45000 && !setupRequested.load()) {
   dashboardPoll();vTaskDelay(pdMS_TO_TICKS(20));
  }
 }
 bool hadWifi=true;
 while(!setupRequested.load()) {
  if(WiFi.status()!=WL_CONNECTED) {
   if(hadWifi)diagnosticsEvent(EventCode::WifiLost);
   hadWifi=false;
   dashboardStop();miningStop();display(false,false,"Reconectando ao Wi-Fi");
   WiFi.reconnect();vTaskDelay(pdMS_TO_TICKS(5000));continue;
  }
  hadWifi=true;
  dashboardBegin();dashboardPoll();
  if(s.tls && time(nullptr)<1700000000) {
   configTime(0,0,"pool.ntp.org","time.google.com");
   display(false,true,"Falha no horario TLS");
   for(int i=0;i<500 && !setupRequested.load();i++){dashboardPoll();vTaskDelay(pdMS_TO_TICKS(20));}
   continue;
  }
  display(false,true,"Conectando a pool");
  if(s.tls) {
   WiFiClientSecure client;client.setCACert(DungeonTlsRoots);client.setHandshakeTimeout(10);
   if(client.connect(s.host.c_str(),s.port,8000)) {
    poolSession(s,client);diagnosticsPoolConnected(false);client.stop();
    if(!setupRequested.load())diagnosticsEvent(EventCode::PoolDisconnected);
   } else {diagnosticsEvent(EventCode::TlsFailed);display(false,true,"Falha TLS ou conexao");}
  } else {
   WiFiClient client;
   if(client.connect(s.host.c_str(),s.port,8000)) {
    poolSession(s,client);diagnosticsPoolConnected(false);client.stop();
    if(!setupRequested.load())diagnosticsEvent(EventCode::PoolDisconnected);
   } else {diagnosticsEvent(EventCode::PoolConnectFailed);display(false,true,"Falha ao conectar a pool");}
  }
  miningStop();
  for(int i=0;i<250 && !setupRequested.load();i++){dashboardPoll();vTaskDelay(pdMS_TO_TICKS(20));}
 }
 portal();vTaskDelete(nullptr);
}
}
bool wifiDefaultMode() {
 Preferences p;if(!p.begin("dungeon-wifi",true))return false;
 bool v=p.getBool("wifiMode",false);p.end();return v;
}
void wifiRememberMode(bool wifi) {
 Preferences p;if(p.begin("dungeon-wifi",false)){p.putBool("wifiMode",wifi);p.end();}
}
void wifiBegin() {
 if(!taskHandle) xTaskCreatePinnedToCore(wifiTask,"dungeon-wifi",16384,nullptr,1,&taskHandle,0);
}
void wifiButtonPoll() {
 bool down=digitalRead(0)==LOW;uint32_t now=millis();
 if(down) {
  if(!buttonDown) buttonDown=now;
  if(!buttonFired && uint32_t(now-buttonDown)>=3000) {setupRequested.store(true);buttonFired=true;}
 } else {buttonDown=0;buttonFired=false;}
}
WifiDisplay wifiDisplay() {
 portENTER_CRITICAL(&displayMux);WifiDisplay d=displayState;portEXIT_CRITICAL(&displayMux);return d;
}
}
