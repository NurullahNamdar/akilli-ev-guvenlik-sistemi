// Servo ayar kodu: kapi kolunu takmak ve kapiyi denemek icin
// Seri Port Ekrani (115200) acikken yazip Enter'a basin:
//   k = kapat (90)   a = ac (0)   t = 5 kez ac-kapat   0-180 = o aciya git
#include <ESP32Servo.h>

const int SERVO_PIN = 13;
const int ADIM_MS   = 25;   // buyudukce yavaslar

Servo motor;
int aci = 90;
int sayi = -1;              // yazilan sayi

void git(int hedef) {
  while (aci != hedef) {
    aci += (hedef > aci) ? 1 : -1;
    motor.write(aci);
    delay(ADIM_MS);
  }
  Serial.print("Aci: ");
  Serial.println(aci);
}

void setup() {
  Serial.begin(115200);
  motor.setPeriodHertz(50);
  motor.attach(SERVO_PIN, 500, 2400);
  motor.write(aci);
  delay(1000);
  Serial.println("Hazir. k = kapat, a = ac, t = 5 kez dene, 0-180 = aci");
}

void loop() {
  while (Serial.available()) {
    char c = (char)Serial.read();
    if (c >= '0' && c <= '9') {
      sayi = (sayi < 0 ? 0 : sayi) * 10 + (c - '0');
      if (sayi > 999) sayi = 999;
    } else if (c == 'k') {
      git(90);
    } else if (c == 'a') {
      git(0);
    } else if (c == 't') {
      for (int i = 0; i < 5; i++) { git(0); delay(1500); git(90); delay(1500); }
    } else if (c == '\n' || c == '\r') {
      if (sayi >= 0 && sayi <= 180) git(sayi);
      sayi = -1;
    }
  }
}
