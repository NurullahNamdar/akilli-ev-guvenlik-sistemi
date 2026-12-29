#pragma once
#include <map>
#include <string>
extern std::map<std::string, int> nvs;
struct Preferences {
  bool begin(const char*, bool) { return true; }
  int getInt(const char* k, int d) { return nvs.count(k) ? nvs[k] : d; }
  size_t putInt(const char* k, int v) {
    nvs[k] = v;
    return 4;
  }
};
