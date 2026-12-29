// AlarmUclusu - bilgisayar benzetimi
// Karta yuklenen .ino dosyasinin aynisini bilgisayarda calistirir, sensorlere yapay giris verir.
// Derleme ve calistirma (benzetim klasorunde):
//   g++ -std=c++17 -O2 -w -I sahte_kutuphaneler benzetim.cpp -o benzetim && ./benzetim
// Ag gecikmesini, sensorun kendi tepki suresini ve Telegram sunucusunu icermez.
#include <random>

#include "../AlarmUclusu_Maket/AlarmUclusu_Maket.ino"
#include "Arduino.h"
#include "sahte_donanim.h"
std::mt19937 rng(7);
int gurultu = 0, hedefGaz = 800;
void adim() {
  gazv = hedefGaz + (gurultu ? int(rng() % (2 * gurultu + 1)) - gurultu : 0);
  loop();
  T += 1;
  // Servo gorevi kartta ayri calisir ve ana donguyu bekletmez. Burada suresi zamana eklenmez.
  unsigned long z = T;
  servoKonumaGit();
  T = z;
}
void bekle(double s) {
  unsigned long e = T + (unsigned long)(s * 1000);
  while (T < e) adim();
}
void door(int open) {
  if (pinv[26] != open) {
    pinv[26] = open;
    if (isr[26]) isr[26]();
  }
}
void ist(const char* ad, std::vector<double> v) {
  std::sort(v.begin(), v.end());
  double t = 0;
  for (double x : v) t += x;
  printf("%s: n=%zu ort=%.1f medyan=%.1f p95=%.1f enb=%.1f\n", ad, v.size(), t / v.size(), v[v.size() / 2],
         v[size_t(v.size() * .95)], v.back());
}
void kurul() {
  kur("t");
  while (durum != KURULU) adim();
}
int main() {
  pinv[4] = 1;
  pinv[26] = 0;
  setup();
  bekle(70);
  // 1 kurulum: kapi hep kapali kalmali
  unsigned long t0 = T;
  kurul();
  printf("kurulum=%.2f s, servo darbesi=%d, kapi acisi=%.0f\n", (T - t0) / 1000., servoDarbe, servoAcisi);
  bekle(1);
  // 2 hareket gecikmesi
  std::vector<double> h, k;
  for (int i = 0; i < 1000; i++) {
    if (durum != KURULU) {
      coz("t");
      kurulmaZamani = 0;
      durumDegistir(KURULU, "Kurulum bitti");
    }
    bekle((rng() % 700) / 1000.);
    unsigned long a = T - (rng() % 12);
    pinv[27] = 1;
    isr[27]();
    while (durum != ALARM) adim();
    h.push_back(T - a);
    pinv[27] = 0;
  }
  ist("hareket->alarm ms", h);
  for (int i = 0; i < 1000; i++) {
    door(0);
    bekle(.3);
    coz("t");
    durumDegistir(KURULU, "Kurulum bitti");
    bekle((rng() % 700) / 1000.);
    unsigned long a = T;
    door(1);
    while (durum != ALARM) adim();
    k.push_back(T - a);
  }
  ist("kapi->alarm ms", k);
  coz("t");
  door(0);
  bekle(5);
  // 3 gaz: temiz havadan basamak
  FILE* f = fopen("gaz_sure.csv", "w");
  fprintf(f, "seviye,ort,enk,enb\n");
  for (int s = 1500; s <= 4000; s += 100) {
    std::vector<double> v;
    for (int r = 0; r < 40; r++) {
      hedefGaz = 800;
      gazDeger = 800;
      gazTaban = 800;
      gazYuksek = false;
      if (durum != COZUK) coz("t");
      bekle(1 + (rng() % 500) / 1000.);
      unsigned long a = T;
      hedefGaz = s;
      while (durum != ALARM && T - a < 60000) adim();
      v.push_back((T - a) / 1000.);
    }
    double t = 0, mi = 1e9, ma = 0;
    for (double x : v) {
      t += x;
      mi = min(mi, x);
      ma = max(ma, x);
    }
    fprintf(f, "%d,%.2f,%.2f,%.2f\n", s, t / v.size(), mi, ma);
  }
  fclose(f);
  // 4 zaman egrisi 800->2600->800
  hedefGaz = 800;
  coz("t");
  gazDeger = 800;
  gazTaban = 800;
  gazYuksek = false;
  bekle(1);
  gurultu = 25;
  f = fopen("gaz_egri.csv", "w");
  fprintf(f, "t,ham,suz,esik,alarm\n");
  unsigned long b = T;
  long al = -1, ns = -1;
  while (T - b < 40000) {
    double t = (T - b) / 1000.;
    hedefGaz = (t >= 5 && t < 20) ? 2600 : 800;
    adim();
    fprintf(f, "%.3f,%d,%d,%d,%d\n", (T - b) / 1000., gazv, (int)gazDeger, (int)GAZ_ESIK, durum == ALARM);
    if (al < 0 && durum == ALARM) al = T - b;
    if (al > 0 && ns < 0 && !gazYuksek) ns = T - b;
  }
  fclose(f);
  printf("gaz 800->2600: alarm %.2f s sonra; kesildikten %.2f s sonra normal\n", al / 1000. - 5,
         ns / 1000. - 20);
  printf("gaz alarminda kapi acisi=%.0f", servoAcisi);
  coz("t");
  bekle(2);
  printf(", cozulunce=%.0f\n", servoAcisi);
  gurultu = 0;
  hedefGaz = 800;
  // 5 hirsiz alarminda gaz
  coz("t");
  gazDeger = 800;
  gazYuksek = false;
  bekle(3);
  kurul();
  door(0);
  bekle(1);
  door(1);
  bekle(1);
  printf("neden=%s, kapi acisi=%.0f\n", alarmNedeni, servoAcisi);
  int darbe0 = servoDarbe;
  hedefGaz = 2600;
  unsigned long c = T;
  while (strcmp(alarmNedeni, "GAZ")) adim();
  unsigned long d = T;
  bekle(1);
  darbe0 = servoDarbe - darbe0;
  printf("gaz devraldi %.2f s, kapi acisi=%.0f, %d darbe = %.2f s\n", (d - c) / 1000., servoAcisi, darbe0,
         darbe0 * (DUR_US - SERVO_HIZ + 18000) / 1e6);
  hedefGaz = 800;
  coz("t");
  bekle(20);
  printf("cozulunce durum=%s, kapi acisi=%.0f\n", durumAdi(durum), servoAcisi);
  // 6 Wi-Fi kesintisi
  kurul();
  door(0);
  bekle(2);
  wifiVar = false;
  cn = false;
  int tg0 = tgSay;
  unsigned long e = T;
  pinv[27] = 1;
  isr[27]();
  while (durum != ALARM) adim();
  printf("Wi-Fi yok: alarm %lu ms, ", T - e);
  pinv[27] = 0;
  bekle(10);
  coz("Buton: coz");
  bekle(5);
  kurul();
  bekle(3);
  door(1);
  bekle(2);
  int sat = std::count(dosya.begin(), dosya.end(), '\n');
  printf("tampon satiri=%d, kuyruga giden=%d\n", sat, tgSay - tg0);
  wifiVar = true;
  bekle(1);
  tamponuGonder();
  printf("%s\ntampon kaldi=%zu bayt\n", sonTg.c_str(), dosya.size());
  // 7 bir saat, gurultulu temiz hava, kurulu
  coz("t");
  door(0);
  gazDeger = 800;
  gazTaban = 800;
  bekle(3);
  kurul();
  gurultu = 60;
  int p0 = pubs;
  unsigned long g = T;
  long al2 = 0;
  while (T - g < 3600000UL) {
    hedefGaz = 800 + int(300.0 * (T - g) / 3600000.0);
    adim();
    if (durum == ALARM) {
      al2++;
      durumDegistir(KURULU, "Kurulum bitti");
    }
  }
  printf("1 saat: yanlis alarm=%ld, panel mesaji/dk=%.1f, taban=%d esik=%d\n", al2, (pubs - p0) / 60.0,
         (int)gazTaban, (int)GAZ_ESIK);
}
