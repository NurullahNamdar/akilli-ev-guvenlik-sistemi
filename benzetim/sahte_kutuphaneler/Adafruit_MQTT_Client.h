#include "WiFi.h"
struct Adafruit_MQTT_Client;
struct Adafruit_MQTT_Subscribe {
  Adafruit_MQTT_Subscribe(Adafruit_MQTT_Client*, const char*);
  uint8_t lastread[100];
};
struct Adafruit_MQTT_Publish {
  Adafruit_MQTT_Publish(Adafruit_MQTT_Client*, const char*);
  bool publish(const char*);
  bool publish(int32_t);
};
struct Adafruit_MQTT_Client {
  Adafruit_MQTT_Client(WiFiClient*, const char*, int, const char*, const char*);
  bool connected();
  int8_t connect();
  const char* connectErrorString(int8_t);
  void disconnect();
  Adafruit_MQTT_Subscribe* readSubscription(int);
  bool ping();
  void subscribe(Adafruit_MQTT_Subscribe*);
};
