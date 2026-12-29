#pragma once
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <ctime>
#include <string>
using std::max;
using std::min;
#define IRAM_ATTR
#define HIGH 1
#define LOW 0
#define INPUT 0
#define OUTPUT 1
#define INPUT_PULLUP 2
#define FALLING 1
#define RISING 2
#define CHANGE 3
struct String {
  std::string v;
  String(const char* c = "") : v(c ? c : "") {}
  String(const std::string& s) : v(s) {}
  explicit String(int i) : v(std::to_string(i)) {}
  explicit String(unsigned long i) : v(std::to_string(i)) {}
  explicit String(char c) : v(1, c) {}
  int length() const { return v.size(); }
  const char* c_str() const { return v.c_str(); }
  int indexOf(char c) const {
    auto p = v.find(c);
    return p == std::string::npos ? -1 : (int)p;
  }
  String substring(int a, int b = -1) const { return String(b < 0 ? v.substr(a) : v.substr(a, b - a)); }
  void trim() {
    while (!v.empty() && isspace((unsigned char)v.back())) v.pop_back();
    while (!v.empty() && isspace((unsigned char)v[0])) v.erase(0, 1);
  }
  void toLowerCase() {}
  void toUpperCase() {
    for (auto& c : v) c = toupper(c);
  }
  String& operator+=(char c) {
    v += c;
    return *this;
  }
  bool operator==(const char* c) const { return v == c; }
  bool operator!=(const char* c) const { return v != c; }
};
inline String operator+(const String& a, const String& b) { return String(a.v + b.v); }
inline String operator+(const String& a, const char* b) { return String(a.v + b); }
inline String operator+(const char* a, const String& b) { return String(a + b.v); }
unsigned long millis();
void delay(unsigned long);
int digitalRead(int);
void digitalWrite(int, int);
int analogRead(int);
void pinMode(int, int);
void tone(int, unsigned);
void noTone(int);
int digitalPinToInterrupt(int);
void attachInterrupt(int, void (*)(), int);
struct Ser {
  void begin(long);
  template <class T>
  void print(T) {}
  void print(const String&) {}
  template <class T>
  void println(T) {}
  void println(const String&) {}
  void println() {}
  int available();
  int read();
};
extern Ser Serial;
bool getLocalTime(struct tm*, uint32_t = 5000);
void configTime(long, int, const char*, const char*);
typedef void* QueueHandle_t;
typedef void* SemaphoreHandle_t;
typedef int BaseType_t;
#define pdTRUE 1
#define portMAX_DELAY 0xffffffffUL
#define pdMS_TO_TICKS(x) (x)
int xQueueSend(QueueHandle_t, const void*, uint32_t);
int xQueueReceive(QueueHandle_t, void*, uint32_t);
QueueHandle_t xQueueCreate(int, int);
SemaphoreHandle_t xSemaphoreCreateMutex();
int xSemaphoreTake(SemaphoreHandle_t, uint32_t);
int xSemaphoreGive(SemaphoreHandle_t);
void vTaskDelay(uint32_t);
int xTaskCreatePinnedToCore(void (*)(void*), const char*, int, void*, int, void*, int);
void delayMicroseconds(unsigned);
template <class A, class B, class C>
auto constrain(A x, B enAz, C enCok) {
  return x < enAz ? enAz : (x > enCok ? enCok : x);
}
