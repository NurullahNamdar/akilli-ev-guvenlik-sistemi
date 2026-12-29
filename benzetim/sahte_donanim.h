// ESP32 donaniminin ve kutuphanelerin bilgisayardaki basit karsiliklari.
// Zaman gercek degildir: T degiskeni milisaniye sayar.
#pragma once
#include <algorithm>
#include <functional>
#include <map>
#include <vector>
unsigned long T = 0;
int tgSay = 0;
long basT = -1, bitT = -1;
int sonAci = 0;
std::map<int, int> pinv;
int gazv = 800;
void (*isr[40])();
unsigned long millis() { return T; }
void delay(unsigned long d) { T += d; }
int digitalRead(int p) { return pinv.count(p) ? pinv[p] : 0; }
bool servoSinyali = false;
double servoAcisi = 0;  // 0 = kapali, 90 = acik (olculen: 20 darbe = 90 derece)
int servoDarbe = 0;
void digitalWrite(int p, int v) {
  if (p == 13) servoSinyali = v;
}
int analogRead(int) { return gazv; }
void pinMode(int, int) {}
void tone(int, unsigned) {}
void noTone(int) {}
int digitalPinToInterrupt(int p) { return p; }
void attachInterrupt(int p, void (*f)(), int) { isr[p] = f; }
Ser Serial;
void Ser::begin(long) {}
std::string inbuf;
int Ser::available() { return inbuf.size(); }
int Ser::read() {
  int c = inbuf[0];
  inbuf.erase(0, 1);
  return c;
}
bool getLocalTime(struct tm*, uint32_t) { return false; }
void configTime(long, int, const char*, const char*) {}
int xQueueSend(QueueHandle_t, const void* m, uint32_t) {
  tgSay++;
  return 1;
}
int xQueueReceive(QueueHandle_t, void*, uint32_t) { return 0; }
QueueHandle_t xQueueCreate(int, int) { return 0; }
SemaphoreHandle_t xSemaphoreCreateMutex() { return 0; }
int xSemaphoreTake(SemaphoreHandle_t, uint32_t) { return 1; }
int xSemaphoreGive(SemaphoreHandle_t) { return 1; }
void vTaskDelay(uint32_t) {}
int xTaskCreatePinnedToCore(void (*)(void*), const char*, int, void*, int, void*, int) { return 1; }
WiFiC WiFi;
bool wifiVar = true;
int WiFiC::status() { return wifiVar ? 3 : 0; }
void WiFiC::mode(int) {}
void WiFiC::setAutoReconnect(bool) {}
void WiFiC::begin(const char*, const char*) {}
void WiFiClientSecure::setInsecure() {}
TW Wire;
void TW::begin(int, int) {}
LFS LittleFS;
bool LFS::begin(bool) { return true; }
std::string dosya;
File LFS::open(const char*, const char*) { return File(); }
bool LFS::exists(const char*) { return dosya.size() > 0; }
bool LFS::remove(const char*) {
  dosya = "";
  return true;
}
void File::println(const String& s) { dosya += s.v + "\n"; }
void File::close() {}
String File::readString() { return String(dosya); }
Adafruit_SSD1306::Adafruit_SSD1306(int, int, TW*, int) {}
bool Adafruit_SSD1306::begin(int, int) { return true; }
void Adafruit_SSD1306::clearDisplay() {}
void Adafruit_SSD1306::setTextColor(int) {}
void Adafruit_SSD1306::setTextSize(int) {}
void Adafruit_SSD1306::setCursor(int, int) {}
void Adafruit_SSD1306::drawLine(int, int, int, int, int) {}
void Adafruit_SSD1306::display() { T += 25; }
template <class X>
void Adafruit_SSD1306::print(X) {}
template void Adafruit_SSD1306::print(const char*);
template void Adafruit_SSD1306::print(int);
template void Adafruit_SSD1306::print(unsigned long);
template void Adafruit_SSD1306::print(String);
Adafruit_MQTT_Subscribe::Adafruit_MQTT_Subscribe(Adafruit_MQTT_Client*, const char*) {}
struct PN {
  std::string n;
};
std::map<void*, std::string>& PNF() {
  static std::map<void*, std::string> m;
  return m;
}
#define pn PNF()
Adafruit_MQTT_Publish::Adafruit_MQTT_Publish(Adafruit_MQTT_Client*, const char* n) { pn[this] = n; }
int pubs = 0;
bool Adafruit_MQTT_Publish::publish(const char* s) {
  pubs++;
  return true;
}
bool Adafruit_MQTT_Publish::publish(int32_t v) {
  pubs++;
  return true;
}
Adafruit_MQTT_Client::Adafruit_MQTT_Client(WiFiClient*, const char*, int, const char*, const char*) {}
bool cn = false;
bool Adafruit_MQTT_Client::connected() { return cn; }
int8_t Adafruit_MQTT_Client::connect() {
  cn = true;
  return 0;
}
const char* Adafruit_MQTT_Client::connectErrorString(int8_t) { return ""; }
void Adafruit_MQTT_Client::disconnect() {}
Adafruit_MQTT_Subscribe* Adafruit_MQTT_Client::readSubscription(int ms) {
  T += ms;
  return 0;
}
bool Adafruit_MQTT_Client::ping() { return true; }
void Adafruit_MQTT_Client::subscribe(Adafruit_MQTT_Subscribe*) {}
UniversalTelegramBot::UniversalTelegramBot(const char*, WiFiClient&) {}
std::string sonTg;
bool UniversalTelegramBot::sendMessage(const char*, const String& m, const char*) {
  sonTg = m.v;
  return true;
}
int UniversalTelegramBot::getUpdates(long) { return 0; }
int sv = -1;
void Servo::setPeriodHertz(int) {}
void Servo::attach(int, int, int) {}
void Servo::write(int a) {
  if (a != sv) {
    if (sonAci == sv && basT < 0) basT = T;
    bitT = T;
  }
  sv = a;
}
std::map<std::string, int> nvs;  // Preferences (kalici hafiza) yerine
void delayMicroseconds(unsigned us) {
  if (servoSinyali) {
    servoAcisi += (1500.0 - us) / 150.0 * 4.5;
    servoDarbe++;
  }
}
