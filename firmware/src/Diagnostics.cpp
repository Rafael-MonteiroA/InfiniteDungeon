#include "Diagnostics.h"
#include "Game.h"
#include "Mining.h"
#include <Arduino.h>
#include <esp_timer.h>
#include <esp_heap_caps.h>
#include <cmath>
namespace dungeon {
namespace {
portMUX_TYPE mux=portMUX_INITIALIZER_UNLOCKED;
DiagnosticsSnapshot snapshot{};
uint32_t lastMs=0,lastHashes=0;
uint64_t sessionStart=0,miningMs=0;
bool wasRunning=false,wasHashing=false;
bool wasThermal=false;
uint32_t accepted=0,rejected=0;
double difficulty=0;
bool poolConnected=false;
}
void diagnosticsTick(const Game& g) {
 uint32_t now=millis();
 if(uint32_t(now-lastMs)<1000) return;
 uint32_t hashes=miningHashes();
 DiagnosticsSnapshot next{};
 next.uptimeMs=uint64_t(esp_timer_get_time())/1000;
 next.sessionActive=miningRunning();next.hashing=miningActive();
 bool thermal=next.sessionActive && miningThermalPause();
 if(thermal && !wasThermal)diagnosticsEvent(EventCode::ThermalPause);
 if(wasThermal && !thermal && next.sessionActive)diagnosticsEvent(EventCode::ThermalResume);
 wasThermal=thermal;
 if(next.sessionActive && !wasRunning)sessionStart=next.uptimeMs;
 if(wasHashing)miningMs+=uint32_t(now-lastMs);
 next.sessionMs=next.sessionActive ? next.uptimeMs-sessionStart:0;
 next.miningMs=miningMs;
 wasRunning=next.sessionActive;wasHashing=next.hashing;
 next.rate=miningActive()?uint32_t(uint64_t(uint32_t(hashes-lastHashes))*1000/uint32_t(now-lastMs)):0;
 next.heap=ESP.getFreeHeap();next.minimumHeap=ESP.getMinFreeHeap();
 next.largestHeap=heap_caps_get_largest_free_block(MALLOC_CAP_INTERNAL|MALLOC_CAP_8BIT);
 next.totalHeap=heap_caps_get_total_size(MALLOC_CAP_INTERNAL|MALLOC_CAP_8BIT);
 next.freePsram=heap_caps_get_free_size(MALLOC_CAP_SPIRAM|MALLOC_CAP_8BIT);
 next.totalPsram=heap_caps_get_total_size(MALLOC_CAP_SPIRAM|MALLOC_CAP_8BIT);
 next.temperature=temperatureRead();next.level=g.progress.level;next.floor=g.progress.mapX+1;
 next.kills=g.progress.kills;next.hp=g.hero.hp;next.maxHp=g.hero.maxHp;next.paused=g.paused;
 lastMs=now;lastHashes=hashes;
 portENTER_CRITICAL(&mux);
 next.accepted=accepted;next.rejected=rejected;next.difficulty=difficulty;next.poolConnected=poolConnected;
 snapshot=next;portEXIT_CRITICAL(&mux);
 diagnosticsRecord(next);
}
DiagnosticsSnapshot diagnosticsSnapshot() {
 portENTER_CRITICAL(&mux);auto copy=snapshot;portEXIT_CRITICAL(&mux);return copy;
}
void diagnosticsPoolConnected(bool connected) {
 portENTER_CRITICAL(&mux);poolConnected=connected;if(!connected)difficulty=0;portEXIT_CRITICAL(&mux);
}
void diagnosticsPoolDifficulty(double d) {
 if(!std::isfinite(d) || d<=0)return;
 portENTER_CRITICAL(&mux);difficulty=d;portEXIT_CRITICAL(&mux);
}
void diagnosticsShare(bool ok) {
 portENTER_CRITICAL(&mux);if(ok)accepted++;else rejected++;portEXIT_CRITICAL(&mux);
}
}
