#include "Diagnostics.h"
#include <Arduino.h>
#include <Preferences.h>
#include <cmath>
#include <ctime>

namespace dungeon {
namespace {
constexpr uint32_t IntervalMs=300000, CheckpointMs=900000, Magic=0x49444831;
struct Store {
 uint32_t magic,head,count;
 HistoryPoint points[HistoryCapacity];
};
Store history{},checkpoint{};
portMUX_TYPE historyMux=portMUX_INITIALIZER_UNLOCKED;
uint32_t bucketStart=0,saveAt=0,samples=0,tempSamples=0;
uint64_t rateSum=0;
double tempSum=0;
}
void diagnosticsBegin() {
 diagnosticsDailyBegin();
 diagnosticsEventsBegin();
 Preferences p;
 if(p.begin("dungeon-diag",true)) {
  if(p.getBytesLength("history")==sizeof(checkpoint) &&
     p.getBytes("history",&checkpoint,sizeof(checkpoint))==sizeof(checkpoint) &&
     checkpoint.magic==Magic && checkpoint.head<HistoryCapacity && checkpoint.count<=HistoryCapacity)
   history=checkpoint;
  p.end();
 }
}
void diagnosticsRecord(const DiagnosticsSnapshot& s) {
 diagnosticsDailyRecord(s);
 diagnosticsEventsCheckpoint();
 uint32_t now=millis();
 if(!bucketStart) bucketStart=now;
 rateSum+=s.rate;samples++;
 if(std::isfinite(s.temperature)) {tempSum+=s.temperature;tempSamples++;}
 if(uint32_t(now-bucketStart)>=IntervalMs) {
  time_t t=time(nullptr);
  HistoryPoint point{t>=1700000000 ? uint32_t(t):0u,uint32_t(s.uptimeMs/1000),
    uint32_t(rateSum/samples),int16_t(tempSamples ? lround(tempSum*10/tempSamples):INT16_MIN),0};
  portENTER_CRITICAL(&historyMux);
  history.magic=Magic;history.points[history.head]=point;
  history.head=(history.head+1)%HistoryCapacity;
  if(history.count<HistoryCapacity)history.count++;
  portEXIT_CRITICAL(&historyMux);
  bucketStart=now;rateSum=0;tempSum=0;samples=0;tempSamples=0;
 }
 if(history.count && uint32_t(now-saveAt)>=CheckpointMs) {
  portENTER_CRITICAL(&historyMux);checkpoint=history;portEXIT_CRITICAL(&historyMux);
  Preferences p;
  if(p.begin("dungeon-diag",false)) {
   if(p.putBytes("history",&checkpoint,sizeof(checkpoint))==sizeof(checkpoint))saveAt=now;
   p.end();
  }
  // Avoid retrying a failed flash write every second.
  if(uint32_t(now-saveAt)>=CheckpointMs)saveAt=now;
 }
}
size_t diagnosticsHistory(HistoryPoint* out,size_t capacity) {
 if(!out || !capacity)return 0;
 portENTER_CRITICAL(&historyMux);
 size_t n=history.count<capacity ? history.count:capacity;
 size_t start=(history.head+HistoryCapacity-n)%HistoryCapacity;
 for(size_t i=0;i<n;i++)out[i]=history.points[(start+i)%HistoryCapacity];
 portEXIT_CRITICAL(&historyMux);
 return n;
}
}
