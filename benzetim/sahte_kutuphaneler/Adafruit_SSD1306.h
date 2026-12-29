#include "Wire.h"
#define SSD1306_WHITE 1
#define SSD1306_SWITCHCAPVCC 2
struct Adafruit_SSD1306 {
  Adafruit_SSD1306(int, int, TW*, int);
  bool begin(int, int);
  void clearDisplay();
  void setTextColor(int);
  void setTextSize(int);
  void setCursor(int, int);
  template <class T>
  void print(T);
  void drawLine(int, int, int, int, int);
  void display();
};
