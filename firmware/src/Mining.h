#pragma once
#include <cstdint>
namespace dungeon {
void miningPoll();
bool miningJob(const char* header,const char* target,uint32_t nonce);
void miningStop();
void miningHeartbeat();
bool miningActive();
bool miningRunning();
bool miningFound();
uint32_t miningNonce();
uint32_t miningNextNonce();
uint32_t miningHashes();
bool miningThermalPause();
// Compare a raw SHA256d digest, interpreted as a Bitcoin uint256, to a big-endian target.
bool miningMeetsTarget(const uint8_t digest[32],const uint8_t target[32]);
}
