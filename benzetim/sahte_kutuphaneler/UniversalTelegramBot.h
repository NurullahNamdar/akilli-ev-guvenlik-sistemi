#include "WiFi.h"
struct Msg {
  String chat_id, text;
};
struct UniversalTelegramBot {
  UniversalTelegramBot(const char*, WiFiClient&);
  Msg messages[5];
  long last_message_received;
  bool sendMessage(const char*, const String&, const char*);
  int getUpdates(long);
};
