// 360 derece (surekli donen) servo ile kapi denemesi
// Seri Port Ekrani (115200) acikken yazip Enter'a basin:
//   a     = acma yonunde bir adim don ve dur   (aaa = uc adim)
//   k     = kapatma yonunde bir adim don ve dur (kkk = uc adim)
//   s     = sayaci sifirla (kapi kapaliyken basin)
//   50-400 arasi sayi = hiz (kucuk sayi yavas)

const int  SERVO_PIN  = 13;
const bool YON_TERS   = false;  // a yazinca kapatma yonune donuyorsa true yapin
const int  DUR_US     = 1500;   // servonun durma noktasi (mikrosaniye)
const int  ADIM_DARBE = 4;      // bir adimin uzunlugu (4 darbe = yaklasik 0,08 sn)

int hiz   = 150;
int konum = 0;                  // kac adim acildi
int sayi  = -1;

// Servoya darbe gonderir. Darbe kesilince servo durur.
void adimAt(int yon) {
  int us = DUR_US - yon * hiz * (YON_TERS ? -1 : 1);
  for (int i = 0; i < ADIM_DARBE; i++) {
    digitalWrite(SERVO_PIN, HIGH);
    delayMicroseconds(us);
    digitalWrite(SERVO_PIN, LOW);
    delay(18);
  }
  konum += yon;
  Serial.print("Konum: ");
  Serial.print(konum);
  Serial.println(" adim");
}

void setup() {
  Serial.begin(115200);
  pinMode(SERVO_PIN, OUTPUT);
  digitalWrite(SERVO_PIN, LOW);
  delay(500);
  Serial.println("Hazir. a = ac, k = kapat, s = sifirla, 50-400 = hiz");
}

void loop() {
  while (Serial.available()) {
    char c = (char)Serial.read();
    if (c >= '0' && c <= '9') {
      sayi = (sayi < 0 ? 0 : sayi) * 10 + (c - '0');
      if (sayi > 999) sayi = 999;
    } else if (c == 'a') {
      adimAt(+1);
    } else if (c == 'k') {
      adimAt(-1);
    } else if (c == 's') {
      konum = 0;
      Serial.println("Sayac sifirlandi");
    } else if (c == '\n' || c == '\r') {
      if (sayi >= 50 && sayi <= 400) {
        hiz = sayi;
        Serial.print("Hiz: ");
        Serial.println(hiz);
      }
      sayi = -1;
    }
  }
}
