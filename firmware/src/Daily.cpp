#include "Diagnostics.h"
#include <Arduino.h>
#include <Preferences.h>
#include <ctime>
#include <cmath>
#include <algorithm>
namespace dungeon {
namespace {
constexpr uint32_t Magic=0x49444431;
struct Hour {
 uint32_t hour,observed,hashing,accepted,rejected,failures,tempCount;
 uint64_t rateSum;
 double tempSum;
 float tempMin,tempMax;
};
struct Store {uint32_t magic;Hour hours[25];};
Store daily{},saved{};
portMUX_TYPE dailyMux=portMUX_INITIALIZER_UNLOCKED;
uint32_t failures=0,previousFailures=0,previousAccepted=0,previousRejected=0,lastSave=0,lastTick=0;
bool initialized=false;
}
void diagnosticsDailyBegin() {
 Preferences p;
 if(p.begin("dungeon-diag",true)) {
  if(p.getBytesLength("daily")==sizeof(saved) &&
     p.getBytes("daily",&saved,sizeof(saved))==sizeof(saved) && saved.magic==Magic) daily=saved;
  p.end();
 }
}
void diagnosticsFailure() {
 portENTER_CRITICAL(&dailyMux);failures++;portEXIT_CRITICAL(&dailyMux);
}
void diagnosticsDailyRecord(const DiagnosticsSnapshot& s) {
 time_t wall=time(nullptr);uint32_t now=millis();
 uint32_t elapsed=initialized ? std::min(uint32_t(now-lastTick)/1000,2u):1;
 initialized=true;lastTick=now;
 portENTER_CRITICAL(&dailyMux);
 uint32_t a=s.accepted-previousAccepted,r=s.rejected-previousRejected,f=failures-previousFailures;
 previousAccepted=s.accepted;previousRejected=s.rejected;previousFailures=failures;
 if(wall>=1700000000) {
  uint32_t hour=uint32_t(wall/3600);Hour &h=daily.hours[hour%25];
  if(h.hour!=hour) {h=Hour{};h.hour=hour;}
  daily.magic=Magic;h.observed+=elapsed;if(s.hashing)h.hashing+=elapsed;
  h.rateSum+=uint64_t(s.rate)*elapsed;h.accepted+=a;h.rejected+=r;h.failures+=f;
  if(std::isfinite(s.temperature)) {
   if(!h.tempCount)h.tempMin=h.tempMax=s.temperature;
   h.tempMin=std::min(h.tempMin,s.temperature);h.tempMax=std::max(h.tempMax,s.temperature);
   h.tempSum+=s.temperature*elapsed;h.tempCount+=elapsed;
  }
 }
 bool save=wall>=1700000000 && uint32_t(now-lastSave)>=900000;
 if(save){saved=daily;lastSave=now;}
 portEXIT_CRITICAL(&dailyMux);
 if(save) {
  Preferences p;if(p.begin("dungeon-diag",false)){p.putBytes("daily",&saved,sizeof(saved));p.end();}
 }
}
DailyReport diagnosticsDailyReport() {
 DailyReport out{};time_t wall=time(nullptr);
 if(wall<1700000000)return out;
 out.clockReady=true;uint32_t hour=uint32_t(wall/3600),second=uint32_t(wall%3600);
 double rate=0,temp=0,tempCount=0,observed=0,hashing=0,a=0,r=0,f=0;
 portENTER_CRITICAL(&dailyMux);
 for(const Hour &h:daily.hours) {
  if(!h.hour || h.hour>hour || hour-h.hour>24 || !h.observed)continue;
  // The oldest hour overlaps the 24h boundary. Estimate its remaining share.
  double weight=hour-h.hour==24 ? (3600-second)/3600.0:1.0;
  observed+=h.observed*weight;hashing+=h.hashing*weight;rate+=h.rateSum*weight;
  a+=h.accepted*weight;r+=h.rejected*weight;f+=h.failures*weight;
  temp+=h.tempSum*weight;tempCount+=h.tempCount*weight;
  if(h.tempCount && weight>0) {
   if(!out.hasTemperature)out.minimumTemperature=h.tempMin,out.maximumTemperature=h.tempMax;
   out.hasTemperature=true;out.minimumTemperature=std::min(out.minimumTemperature,h.tempMin);
   out.maximumTemperature=std::max(out.maximumTemperature,h.tempMax);
  }
 }
 portEXIT_CRITICAL(&dailyMux);
 out.observedSeconds=uint32_t(std::min(86400.0,observed));out.hashingSeconds=uint32_t(hashing);
 out.accepted=uint32_t(a+0.5);out.rejected=uint32_t(r+0.5);out.failures=uint32_t(f+0.5);
 out.averageRate=observed?rate/observed:0;out.averageTemperature=tempCount?temp/tempCount:0;
 return out;
}
}
