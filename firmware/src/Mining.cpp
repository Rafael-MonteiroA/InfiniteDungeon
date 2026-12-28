#include "Mining.h"
#include <Arduino.h>
#include <mbedtls/sha256.h>
#include <cstring>
#include <cmath>
namespace dungeon {
static uint8_t headerBytes[80],targetBytes[32];
static bool enabled=false,found=false,thermal=false,exhausted=false,sampled=false;
static uint32_t next=0,solution=0,hashes=0,lastContact=0,lastTemp=0,generation=0;
static portMUX_TYPE miningMux=portMUX_INITIALIZER_UNLOCKED;
static TaskHandle_t workerHandle=nullptr;
static int hex(char c) {
 if(c>='0'&&c<='9') return c-'0';
 if(c>='a'&&c<='f') return c-'a'+10;
 if(c>='A'&&c<='F') return c-'A'+10;
 return -1;
}
static bool decode(const char* s,uint8_t* out,unsigned len) {
 if(!s || strlen(s)!=len*2) return false;
 for(unsigned i=0;i<len;i++) {
  int a=hex(s[2*i]),b=hex(s[2*i+1]); if(a<0||b<0) return false;
  out[i]=uint8_t(a*16+b);
 }
 return true;
}
bool miningMeetsTarget(const uint8_t digest[32],const uint8_t target[32]) {
 for(unsigned i=0;i<32;i++) {
  if(digest[31-i]<target[i]) return true;
  if(digest[31-i]>target[i]) return false;
 }
 return true;
}
bool miningJob(const char* header,const char* target,uint32_t nonce) {
 uint8_t h[80],t[32];
 if(!decode(header,h,80) || !decode(target,t,32)) return false;
 bool nonzero=false; for(auto b:t) if(b) nonzero=true;
 if(!nonzero) return false;
 portENTER_CRITICAL(&miningMux);
 memcpy(headerBytes,h,80); memcpy(targetBytes,t,32);
 next=nonce; found=false; exhausted=false; enabled=true; lastContact=millis(); generation++;
 portEXIT_CRITICAL(&miningMux);
 return true;
}
void miningStop() {
 portENTER_CRITICAL(&miningMux);
 enabled=false;found=false;generation++;
 portEXIT_CRITICAL(&miningMux);
}
void miningHeartbeat() {
 portENTER_CRITICAL(&miningMux);lastContact=millis();portEXIT_CRITICAL(&miningMux);
}
bool miningActive() {
 portENTER_CRITICAL(&miningMux);bool v=enabled && !thermal;portEXIT_CRITICAL(&miningMux);return v;
}
bool miningRunning() {
 portENTER_CRITICAL(&miningMux);bool v=enabled || found;portEXIT_CRITICAL(&miningMux);return v;
}
bool miningFound() {
 portENTER_CRITICAL(&miningMux);bool v=found;portEXIT_CRITICAL(&miningMux);return v;
}
uint32_t miningNonce() {
 portENTER_CRITICAL(&miningMux);uint32_t v=solution;portEXIT_CRITICAL(&miningMux);return v;
}
uint32_t miningNextNonce() {
 portENTER_CRITICAL(&miningMux);uint32_t v=next;portEXIT_CRITICAL(&miningMux);return v;
}
uint32_t miningHashes() {
 portENTER_CRITICAL(&miningMux);uint32_t v=hashes;portEXIT_CRITICAL(&miningMux);return v;
}
bool miningThermalPause() {
 portENTER_CRITICAL(&miningMux);bool v=thermal;portEXIT_CRITICAL(&miningMux);return v;
}
// Run bounded batches on core 0, leaving the Arduino game loop on core 1.
static void miningWorker(void*) {
 for(;;) {
  uint8_t header[80],target[32];
  uint32_t nonce,gen;
  portENTER_CRITICAL(&miningMux);
  bool ready=enabled && sampled && !thermal && !found && !exhausted;
  if(ready) {
   memcpy(header,headerBytes,80);memcpy(target,targetBytes,32);
   nonce=next;gen=generation;
  }
  portEXIT_CRITICAL(&miningMux);
  if(!ready) {vTaskDelay(pdMS_TO_TICKS(20));continue;}
  TickType_t batchTick=xTaskGetTickCount();
  mbedtls_sha256_context base,ctx;
  mbedtls_sha256_init(&base);mbedtls_sha256_init(&ctx);
  bool mid=!mbedtls_sha256_starts_ret(&base,0) && !mbedtls_sha256_update_ret(&base,header,64);
  bool hit=false,done=false,failed=false;
  uint32_t count=0,hitNonce=0,start=micros();
  do {
   uint32_t n=nonce;
   for(unsigned i=0;i<4;i++) header[76+i]=uint8_t(n>>(8*i));
   uint8_t first[32],digest[32];
   int err=0;
   if(mid) {
    mbedtls_sha256_clone(&ctx,&base);
    err=mbedtls_sha256_update_ret(&ctx,header+64,16) || mbedtls_sha256_finish_ret(&ctx,first);
   } else err=mbedtls_sha256_ret(header,80,first,0);
   // Verify the cloned state against the complete hash before using it.
   if(mid && count==0 && !err) {
    uint8_t reference[32];
    if(mbedtls_sha256_ret(header,80,reference,0) || memcmp(reference,first,32)) {
     mid=false;memcpy(first,reference,32);
     err=mbedtls_sha256_ret(header,80,first,0);
    }
   }
   if(err || mbedtls_sha256_ret(first,32,digest,0)) {failed=true;break;}
   count++;
   if(nonce==UINT32_MAX) done=true; else nonce++;
   if(miningMeetsTarget(digest,target)) {hit=true;hitNonce=n;break;}
  } while(!done && count<100 && uint32_t(micros()-start)<8000);
  mbedtls_sha256_free(&ctx);mbedtls_sha256_free(&base);
  portENTER_CRITICAL(&miningMux);
  if(gen==generation && enabled) {
   hashes+=count;next=nonce;
   if(hit) {solution=hitNonce;found=true;enabled=false;}
   else if(done || failed) {exhausted=done;enabled=false;}
  }
  portEXIT_CRITICAL(&miningMux);
  // Limit to 100 hashes per 10 ms, yielding to system tasks between batches.
  vTaskDelayUntil(&batchTick,pdMS_TO_TICKS(10));
 }
}
void miningPoll() {
 uint32_t now=millis();
 if(!sampled || uint32_t(now-lastTemp)>=1000) {
  lastTemp=now;float temp=temperatureRead();
  portENTER_CRITICAL(&miningMux);
  sampled=true;
  if(!std::isfinite(temp) || temp>=55) thermal=true;
  else if(temp<=50) thermal=false;
  portEXIT_CRITICAL(&miningMux);
 }
 portENTER_CRITICAL(&miningMux);
 if(enabled && uint32_t(now-lastContact)>10000) {enabled=false;generation++;}
 bool startWorker=enabled && !thermal && !workerHandle;
 portEXIT_CRITICAL(&miningMux);
 if(startWorker) {
  // Only the game loop creates the worker.
  xTaskCreatePinnedToCore(miningWorker,"dungeon-sha",6144,nullptr,1,&workerHandle,0);
 }
}
}
