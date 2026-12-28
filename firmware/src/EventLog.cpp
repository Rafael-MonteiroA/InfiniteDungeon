#include "Diagnostics.h"
#include <Arduino.h>
#include <Preferences.h>
#include <ctime>
#include <esp_timer.h>
namespace dungeon {
namespace {
constexpr uint32_t Magic=0x49444531;
struct Store {uint32_t magic,head,count;DiagnosticEvent events[EventCapacity];};
Store logStore{},saved{};
portMUX_TYPE eventMux=portMUX_INITIALIZER_UNLOCKED;
uint32_t revision=0,savedRevision=0,lastSave=0;
}
const char* diagnosticsEventName(EventCode c) {
 switch(c) {
 case EventCode::WifiLost:return "Conexão Wi-Fi perdida";
 case EventCode::WifiConnectFailed:return "Falha ao conectar ao Wi-Fi";
 case EventCode::PoolConnectFailed:return "Falha de conexão com a pool";
 case EventCode::TlsFailed:return "Falha de conexão segura TLS com a pool";
 case EventCode::PoolRejected:return "Identificador recusado pela pool";
 case EventCode::PoolDisconnected:return "Sessão da pool encerrada";
 case EventCode::ThermalPause:return "Mineração pausada por temperatura";
 case EventCode::ThermalResume:return "Temperatura normalizada";
 }
 return "Evento desconhecido";
}
void diagnosticsEventsBegin() {
 Preferences p;
 if(p.begin("dungeon-diag",true)) {
  if(p.getBytesLength("events")==sizeof(saved) &&
     p.getBytes("events",&saved,sizeof(saved))==sizeof(saved) &&
     saved.magic==Magic && saved.head<EventCapacity && saved.count<=EventCapacity)logStore=saved;
  p.end();
 }
}
void diagnosticsEvent(EventCode code) {
 if(code!=EventCode::ThermalResume && code!=EventCode::ThermalPause)diagnosticsFailure();
 uint32_t up=uint32_t(esp_timer_get_time()/1000000),epoch=0;
 time_t t=time(nullptr);if(t>=1700000000)epoch=uint32_t(t);
 portENTER_CRITICAL(&eventMux);
 bool merged=false;
 if(logStore.count) {
  auto &e=logStore.events[(logStore.head+EventCapacity-1)%EventCapacity];
  if(e.code==code && up>=e.uptimeSeconds && up-e.uptimeSeconds<60 &&
     (!e.epoch || !epoch || epoch>=e.epoch)) {e.count++;e.uptimeSeconds=up;e.epoch=epoch;merged=true;}
 }
 if(!merged) {
  logStore.magic=Magic;logStore.events[logStore.head]={epoch,up,1,code,{0,0,0}};
  logStore.head=(logStore.head+1)%EventCapacity;
  if(logStore.count<EventCapacity)logStore.count++;
 }
 revision++;
 portEXIT_CRITICAL(&eventMux);
}
size_t diagnosticsEvents(DiagnosticEvent* out,size_t capacity) {
 if(!out)return 0;
 portENTER_CRITICAL(&eventMux);
 size_t n=logStore.count<capacity?logStore.count:capacity;
 for(size_t i=0;i<n;i++)out[i]=logStore.events[(logStore.head+EventCapacity-1-i)%EventCapacity];
 portEXIT_CRITICAL(&eventMux);return n;
}
void diagnosticsEventsCheckpoint() {
 uint32_t now=millis(),r;
 portENTER_CRITICAL(&eventMux);r=revision;portEXIT_CRITICAL(&eventMux);
 if(r==savedRevision || uint32_t(now-lastSave)<300000)return;
 portENTER_CRITICAL(&eventMux);saved=logStore;r=revision;portEXIT_CRITICAL(&eventMux);
 Preferences p;
 if(p.begin("dungeon-diag",false)) {
  if(p.putBytes("events",&saved,sizeof(saved))==sizeof(saved))savedRevision=r;
  p.end();
 }
 lastSave=now;
}
}
