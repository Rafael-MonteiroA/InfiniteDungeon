#pragma once
#include <cstdint>
#include <cstddef>
namespace dungeon {
struct Game;
struct DiagnosticsSnapshot {
 uint64_t uptimeMs;
 uint64_t sessionMs,miningMs;
 uint32_t rate,heap,minimumHeap,largestHeap,totalHeap,freePsram,totalPsram,level,floor,kills;
 uint32_t accepted,rejected;
 double difficulty;
 float temperature,hp,maxHp;
 bool paused,sessionActive,hashing,poolConnected;
};
void diagnosticsTick(const Game&);
DiagnosticsSnapshot diagnosticsSnapshot();
struct HistoryPoint {
 uint32_t epoch,uptimeSeconds,rate;
 int16_t temperatureDeci;
 uint16_t reserved;
};
constexpr size_t HistoryCapacity=288;
size_t diagnosticsHistory(HistoryPoint* out,size_t capacity);
void diagnosticsBegin();
void diagnosticsRecord(const DiagnosticsSnapshot&);
enum class EventCode : uint8_t {
 WifiLost=1,WifiConnectFailed,PoolConnectFailed,TlsFailed,PoolRejected,
 PoolDisconnected,ThermalPause,ThermalResume
};
struct DiagnosticEvent {
 uint32_t epoch,uptimeSeconds,count;
 EventCode code;
 uint8_t padding[3];
};
constexpr size_t EventCapacity=32;
void diagnosticsEvent(EventCode);
size_t diagnosticsEvents(DiagnosticEvent*,size_t);
const char* diagnosticsEventName(EventCode);
void diagnosticsEventsBegin();
void diagnosticsEventsCheckpoint();
void diagnosticsPoolConnected(bool);
void diagnosticsPoolDifficulty(double);
void diagnosticsShare(bool accepted);
struct DailyReport {
 uint32_t observedSeconds,hashingSeconds,accepted,rejected,failures;
 double averageRate,averageTemperature;
 float minimumTemperature,maximumTemperature;
 bool hasTemperature,clockReady;
};
void diagnosticsDailyBegin();
void diagnosticsDailyRecord(const DiagnosticsSnapshot&);
DailyReport diagnosticsDailyReport();
void diagnosticsFailure();
}
