#include "Arduino.h"
#define FILE_APPEND "a"
#define FILE_READ "r"
struct File {
  operator bool() { return true; }
  void println(const String&);
  void close();
  String readString();
};
struct LFS {
  bool begin(bool);
  File open(const char*, const char*);
  bool exists(const char*);
  bool remove(const char*);
};
extern LFS LittleFS;
