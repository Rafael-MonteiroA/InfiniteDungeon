#pragma once
#include <cstdint>
#include <cstring>
#include <map>
#include <string>
#include <vector>
class Preferences {
public:
 inline static bool failWrites=false;
 inline static std::map<std::string,std::vector<uint8_t>> store;
 bool begin(const char*,bool=false) { return true; }
 void end() {}
 bool clear() { store.clear(); return true; }
 size_t getBytesLength(const char* key) { return store[key].size(); }
 size_t getBytes(const char* key,void* out,size_t len) {
  if(store[key].size()!=len) return 0;
  std::memcpy(out,store[key].data(),len);return len;
 }
 size_t putBytes(const char* key,const void* data,size_t len) {
  if(failWrites)return 0;
  auto p=static_cast<const uint8_t*>(data);store[key]={p,p+len};return len;
 }
};
