// =====================================================================
//  ALARMUCLUSU - Akilli Ev Guvenlik Sistemi (maket ev + canli 3D surumu)
//  ESP32 | PIR + kapi kontagi + MQ-2 gaz | RGB LED + pasif buzzer
//  + OLED + servo kilit | Adafruit IO (MQTT) + Telegram botu
//  + Wi-Fi kesintisinde olaylari hafizada (LittleFS) tutma
//  + USB uzerinden bilgisayardaki canli 3D eve veri gonderme
// =====================================================================
#include <WiFi.h>
#include <WiFiClientSecure.h>
#include <Wire.h>
#include <LittleFS.h>
#include <Preferences.h>
#include <time.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>
#include "Adafruit_MQTT.h"
#include "Adafruit_MQTT_Client.h"
#include <UniversalTelegramBot.h>
#include <ESP32Servo.h>

// ---------- KENDI BILGILERINIZI YAZIN ----------
#define WIFI_ADI      "BURAYA_HOTSPOT_ADI"
#define WIFI_SIFRE    "BURAYA_HOTSPOT_SIFRESI"
#define AIO_KULLANICI "BURAYA_ADAFRUIT_USERNAME"
#define AIO_ANAHTAR   "BURAYA_ADAFRUIT_ACTIVE_KEY"
#define BOT_TOKEN     "BURAYA_BOT_TOKEN"
#define CHAT_ID       "BURAYA_GRUP_CHAT_ID"      // ornek: "-4012345678"
// -----------------------------------------------

// ---------- AYARLAR ----------
const bool SERVO_VAR = true;    // servo + adaptor bagli degilse false yapin
const bool KAPI_TERS = false;   // kapi ters calisiyorsa (miknatis yanindayken ACIK) true yapin
const int GAZ_FARK   = 600;     // temiz havaya gore bu kadar artis = gaz alarmi
const int GAZ_TAVAN  = 3900;    // esik bundan yukari cikmaz (olcum siniri 4095)
const int GAZ_HISTEREZIS = 200; // esigin bu kadar altina inince gaz "normal" sayilir
const unsigned long CIKIS_SURESI = 30000;  // kurulunca cikis icin 30 sn
const unsigned long GAZ_ISINMA   = 60000;  // MQ-2 ilk 60 sn isinir, alarm vermez
const int  SERVO_TIPI  = 360;    // surekli donen servo = 360, normal SG90 = 180
// --- 360 derecelik servo (Servo_360_Dene ile bulunan degerler) ---
const int  KAPI_ADIM   = 5;      // kapi kac "a" adiminda tam aciliyor (5 a = yaklasik 90 derece)
const int  SERVO_HIZ   = 150;    // denemede kullandiginiz hiz
const bool YON_TERS    = false;  // acarken kapatma yonune donuyorsa true yapin
const int  DUR_US      = 1500;   // servonun durma noktasi (mikrosaniye)
const int  ADIM_DARBE  = 4;      // bir adim = 4 darbe (yaklasik 0,08 sn)
// --- 180 derecelik servo ---
const int KAPI_ACIK_ACI   = 0;   // servo bu acida kapiyi iter ve acar
const int KAPI_KAPALI_ACI = 90;  // servo bu acida geri cekilir, lastik kapiyi kapatir
const bool GAZDA_KAPI_AC = true; // gaz alarminda kapi acilsin (disari cikilabilsin)
const bool CANLI_3D = true;      // USB'den canli 3D eve veri gonder (@{...} satirlari)
const int SERVO_ADIM_MS = 15;   // servonun her derecede bekledigi sure (buyudukce yavaslar)
// -----------------------------

// --- Pinler ---
const int PIR       = 27;
const int BUTON     = 4;
const int KAPI      = 26;
const int GAZ       = 34;
const int BUZZER    = 23;
const int SERVO_PIN = 13;
const int LED_R     = 25;
const int LED_G     = 33;
const int LED_B     = 32;

// --- Adafruit IO (MQTT) ---
WiFiClient wifiIstemci;
Adafruit_MQTT_Client mqtt(&wifiIstemci, "io.adafruit.com", 1883, AIO_KULLANICI, AIO_ANAHTAR);
Adafruit_MQTT_Publish   feedDurum  (&mqtt, AIO_KULLANICI "/feeds/durum");
Adafruit_MQTT_Publish   feedHareket(&mqtt, AIO_KULLANICI "/feeds/hareket");
Adafruit_MQTT_Publish   feedKapi   (&mqtt, AIO_KULLANICI "/feeds/kapi");
Adafruit_MQTT_Publish   feedGaz    (&mqtt, AIO_KULLANICI "/feeds/gaz");
Adafruit_MQTT_Subscribe feedKomut  (&mqtt, AIO_KULLANICI "/feeds/komut");

unsigned long sonMqttDeneme = 0;
unsigned long sonPing = 0;
bool durumGonderilecek = true;
int  gonderilenHareket = -1;
unsigned long sonHareketGonderim = 0;
int  gonderilenKapi = -1;
unsigned long sonKapiGonderim = 0;
unsigned long sonGazGonderim = 0;

// --- Telegram ---
WiFiClientSecure tgIstemci;
UniversalTelegramBot bot(BOT_TOKEN, tgIstemci);
QueueHandle_t mesajKuyrugu;            // ana dongu -> Telegram gorevi
const int MESAJ_BOYU = 160;
volatile int telegramKomut = 0;        // Telegram gorevi -> ana dongu (1 = kur, 2 = coz)

// --- Yerel tampon (Wi-Fi yokken olaylar buraya yazilir) ---
const char* TAMPON = "/tampon.txt";
bool fsVar = false;
SemaphoreHandle_t dosyaKilidi;

// --- Ekran ---
Adafruit_SSD1306 ekran(128, 64, &Wire, -1);
bool ekranVar = false;
bool ekranYenile = true;
unsigned long sonEkranZamani = 0;
String sonOlay = "Acilis";

// --- Servo ---
Preferences hafiza;                   // servonun son acisi kart kapansa da saklanir
Servo kilit;
int servoAci = -1;                     // servonun su anki acisi (-1: henuz bilinmiyor)
unsigned long sonServoAdim = 0;
volatile int  servoKonum = 0;          // 360 servo: su an kac adim acik (0 = kapali)
volatile int  servoIstenen = 0;        // 360 servo: gidilecek adim
bool servoUygula = false;              // bir komut geldi, kapiyi duruma gore ayarla
bool servoHazir  = false;              // ilk komuta kadar servo hic donmez
unsigned long sonSeriZaman = 0;

// --- 3D sayfadaki dugmeler ---
bool kapiElle = false;                 // kapi dugmeyle acildi
unsigned long testDumanBitis = 0;      // bu ana kadar gaz degeri yuksekmis gibi okunur
unsigned long testHareketBitis = 0;

// --- Durumlar ---
enum Durum { COZUK, KURULUYOR, KURULU, ALARM };
volatile Durum durum = COZUK;
unsigned long kurulmaZamani = 0;
char alarmNedeni[8] = "";              // "GAZ", "KAPI" veya "HAREKET"

// --- Sensor durumlari ---
volatile bool kapiAcik = false;
volatile int  gazDeger = 0;
volatile int  GAZ_ESIK = GAZ_TAVAN;   // isinma bitince temiz havaya gore otomatik hesaplanir
float gazTaban = 0;                   // temiz havadaki deger (otomatik olculur)
bool gazYuksek = false;
unsigned long sonGazOkuma = 0;
unsigned long sonHataAyiklama = 0;
unsigned long son3dZamani = 0;
bool canliYenile = true;              // bir sey degisince 3D eve hemen haber ver
String seriKomut = "";

// --- Kesmeler ---
volatile bool butonBasildi = false;
volatile bool hareketVar = false;
volatile bool kapiDegisti = false;
volatile unsigned long sonBasma = 0;
volatile unsigned long kapiKesmeZamani = 0;

void IRAM_ATTR butonKesmesi() {
  unsigned long simdi = millis();
  if (simdi - sonBasma > 300) {
    butonBasildi = true;
    sonBasma = simdi;
  }
}

void IRAM_ATTR pirKesmesi() {
  hareketVar = true;
}

void IRAM_ATTR kapiKesmesi() {
  kapiDegisti = true;
  kapiKesmeZamani = millis();
}

// --- Pasif buzzer ---
int sonFrekans = 0;
void ses(int frekans) {
  if (frekans == sonFrekans) return;
  sonFrekans = frekans;
  if (frekans > 0) tone(BUZZER, frekans);
  else             noTone(BUZZER);
}

// --- Yardimcilar ---
const char* durumAdi(Durum d) {
  switch (d) {
    case COZUK:     return "COZUK";
    case KURULUYOR: return "KURULUYOR";
    case KURULU:    return "KURULU";
    default:        return "ALARM!";
  }
}

bool kapiOku() {
  bool yuksek = digitalRead(KAPI) == HIGH;   // INPUT_PULLUP: kontak acikken HIGH
  return KAPI_TERS ? !yuksek : yuksek;
}

String zamanDamgasi() {
  struct tm t;
  if (getLocalTime(&t, 0)) {
    char tampon[12];
    strftime(tampon, sizeof(tampon), "%H:%M:%S", &t);
    return String(tampon);
  }
  return String(millis() / 1000) + ". sn";
}

void telegramaGonder(const char* metin) {
  char tampon[MESAJ_BOYU];
  strncpy(tampon, metin, MESAJ_BOYU - 1);
  tampon[MESAJ_BOYU - 1] = '\0';
  xQueueSend(mesajKuyrugu, tampon, 0);    // kuyruk doluysa atlanir, sistem beklemez
}

void tamponaYaz(const String& satir) {
  if (!fsVar) return;
  xSemaphoreTake(dosyaKilidi, portMAX_DELAY);
  File f = LittleFS.open(TAMPON, FILE_APPEND);
  if (f) {
    f.println(satir);
    f.close();
  }
  xSemaphoreGive(dosyaKilidi);
  Serial.print("Wi-Fi yok, olay hafizaya yazildi: ");
  Serial.println(satir);
}

// Panele giden durum yazisi: alarmda nedeni de yazar (ALARM-GAZ gibi)
String durumYazisi() {
  if (durum == ALARM) return String("ALARM-") + alarmNedeni;
  return String(durumAdi(durum));
}

void durumDegistir(Durum yeni, const char* olay) {
  if (yeni == ALARM) {
    if (strcmp(olay, "GAZ!") == 0)              strcpy(alarmNedeni, "GAZ");
    else if (strcmp(olay, "Kapi acildi!") == 0) strcpy(alarmNedeni, "KAPI");
    else                                        strcpy(alarmNedeni, "HAREKET");
  } else {
    alarmNedeni[0] = '\0';
  }
  durum = yeni;
  // Acilista servo donmez. Kapi alarminda da kipirdamaz, acilan kapi /coz ile kapanir.
  if (strcmp(olay, "Acilis") != 0 && strcmp(olay, "Kapi acildi!") != 0) {
    servoUygula = true;
    kapiElle = false;
  }
  canliYenile = true;
  sonOlay = olay;
  ekranYenile = true;
  durumGonderilecek = true;
  Serial.print(">>> Durum: ");
  Serial.print(durumAdi(yeni));
  Serial.print("  (");
  Serial.print(olay);
  Serial.println(")");

  char m[MESAJ_BOYU];
  switch (yeni) {
    case KURULUYOR:
      snprintf(m, sizeof(m), "⏳ Sistem kuruluyor (%s). %lu saniye içinde çıkın.",
               olay, CIKIS_SURESI / 1000);
      break;
    case KURULU:
      if (kapiAcik) snprintf(m, sizeof(m), "🔒 Sistem kuruldu. ⚠️ Dikkat: kapı açık görünüyor!");
      else          snprintf(m, sizeof(m), "🔒 Sistem kuruldu. Kapı kapalı.");
      break;
    case ALARM:
      if (strcmp(olay, "GAZ!") == 0)
        snprintf(m, sizeof(m), "🔥 GAZ ALARMI! Duman/gaz algılandı (değer: %d).%s", (int)gazDeger,
                 millis() < testDumanBitis ? " (düğmeyle deneme)" : "");
      else if (strcmp(olay, "Kapi acildi!") == 0)
        snprintf(m, sizeof(m), "🚪 ALARM! Kapı açıldı!");
      else
        snprintf(m, sizeof(m), "🚨 ALARM! Hareket algılandı!%s",
                 millis() < testHareketBitis ? " (düğmeyle deneme)" : "");
      break;
    default:
      if (strcmp(olay, "Acilis") == 0)
        snprintf(m, sizeof(m), "✅ AlarmUclusu çevrimiçi. Sistem çözük.");
      else
        snprintf(m, sizeof(m), "🔓 Sistem çözüldü (%s).", olay);
  }

  // Wi-Fi varsa hemen gonder, yoksa hafizaya yaz (acilis mesaji hep kuyruga)
  if (WiFi.status() == WL_CONNECTED || strcmp(olay, "Acilis") == 0) {
    telegramaGonder(m);
  } else {
    tamponaYaz(String("[") + zamanDamgasi() + "] " + String(m));
  }
}

void kur(const char* kaynak) {
  if (durum == COZUK) {
    kurulmaZamani = millis();
    durumDegistir(KURULUYOR, kaynak);
  }
}

void coz(const char* kaynak) {
  testDumanBitis = 0;                  // duman denemesi de biter
  if (durum != COZUK) durumDegistir(COZUK, kaynak);
  else servoUygula = true;             // zaten cozukse kapi acik kaldiysa kapatir
}

// =====================================================================
//  TELEGRAM GOREVI (cekirdek 0'da calisir, ana donguyu bekletmez)
// =====================================================================
void telegramMesajiIsle(int i) {
  if (bot.messages[i].chat_id != CHAT_ID) return;   // sadece kendi grubumuz

  String metin = bot.messages[i].text;
  int at = metin.indexOf('@');                       // "/kur@botadi" -> "/kur"
  if (at > 0) metin = metin.substring(0, at);
  metin.trim();
  metin.toLowerCase();

  if (metin == "/kur") {
    if (durum == COZUK) telegramKomut = 1;
    else bot.sendMessage(CHAT_ID, String("Sistem zaten ") + durumAdi(durum), "");
  } else if (metin == "/coz" || metin == "/çöz") {
    bool zatenCozuk = (durum == COZUK);
    telegramKomut = 2;                 // zaten cozukse kapi acik kaldiysa kapatir
    if (zatenCozuk) bot.sendMessage(CHAT_ID, "Sistem zaten çözük.", "");
  } else if (metin == "/durum") {
    String cevap = String("ℹ️ Durum: ") + durumAdi(durum) +
                   "\n🚪 Kapı: " + (kapiAcik ? "AÇIK" : "kapalı") +
                   "\n🔥 Gaz: " + String((int)gazDeger) + " (eşik " + String((int)GAZ_ESIK) + ")";
    bot.sendMessage(CHAT_ID, cevap, "");
  } else if (metin == "/start" || metin == "/yardim") {
    bot.sendMessage(CHAT_ID,
      "AlarmUclusu komutları:\n/kur - Sistemi kur\n/coz - Sistemi çöz\n/durum - Durumu göster", "");
  }
}

void tamponuGonder() {
  if (!fsVar) return;
  xSemaphoreTake(dosyaKilidi, portMAX_DELAY);
  String icerik = "";
  if (LittleFS.exists(TAMPON)) {
    File f = LittleFS.open(TAMPON, FILE_READ);
    if (f) {
      icerik = f.readString();
      f.close();
    }
  }
  xSemaphoreGive(dosyaKilidi);
  if (icerik.length() == 0) return;

  if (icerik.length() > 3500) icerik = icerik.substring(icerik.length() - 3500);  // Telegram siniri
  bool gitti = bot.sendMessage(CHAT_ID, String("📋 Bağlantı kesikken yaşananlar:\n") + icerik, "");
  if (gitti) {
    xSemaphoreTake(dosyaKilidi, portMAX_DELAY);
    LittleFS.remove(TAMPON);
    xSemaphoreGive(dosyaKilidi);
    Serial.println("Hafizadaki olaylar Telegram'a gonderildi.");
  }
}

void telegramGorevi(void* parametre) {
  tgIstemci.setInsecure();   // sertifika dogrulamasi atlanir (proje icin yeterli)
  bool ilkOkuma = true;      // acilistan once yazilmis eski komutlari calistirma
  unsigned long sonKontrol = 0;
  unsigned long sonTamponKontrol = 0;
  char metin[MESAJ_BOYU];

  for (;;) {
    if (WiFi.status() != WL_CONNECTED) {
      vTaskDelay(pdMS_TO_TICKS(1000));
      continue;
    }

    // Bekleyen bildirimler
    while (xQueueReceive(mesajKuyrugu, metin, 0) == pdTRUE) {
      bot.sendMessage(CHAT_ID, metin, "");
    }

    // Wi-Fi yokken hafizaya yazilan olaylar (10 sn'de bir bakilir)
    if (millis() - sonTamponKontrol > 10000) {
      sonTamponKontrol = millis();
      tamponuGonder();
    }

    // Yeni komutlar (2 sn'de bir)
    if (millis() - sonKontrol > 2000) {
      sonKontrol = millis();
      int yeni = bot.getUpdates(bot.last_message_received + 1);
      while (yeni) {
        for (int i = 0; i < yeni; i++) {
          if (!ilkOkuma) telegramMesajiIsle(i);
        }
        yeni = bot.getUpdates(bot.last_message_received + 1);
      }
      ilkOkuma = false;
    }
    vTaskDelay(pdMS_TO_TICKS(100));
  }
}

// =====================================================================
//  3D SAYFADAN VE PANELDEN GELEN KOMUTLAR
// =====================================================================
int servoHedefi();

void kapiKomut(bool ac) {
  if (!SERVO_VAR) { Serial.println("SERVO_VAR false, kapi motoru kapali"); return; }
  if (!ac && servoHedefi() == KAPI_ACIK_ACI) { Serial.println("Gaz varken kapi kapatilmaz"); return; }
  kapiElle = ac;
  if (SERVO_TIPI == 360) servoIstenen = ac ? KAPI_ADIM : 0;
}

// KUR, COZ, AC, KAPAT, HAREKET (deneme), DUMAN+ / DUMAN- (deneme)
void komutIsle(const String& k, bool panel) {
  if (k == "KUR")          kur(panel ? "Panel: kur" : "PC: kur");
  else if (k == "COZ")     coz(panel ? "Panel: coz" : "PC: coz");
  else if (k == "AC")      kapiKomut(true);
  else if (k == "KAPAT")   kapiKomut(false);
  else if (k == "HAREKET") { testHareketBitis = millis() + 3000; hareketVar = true; }
  else if (k == "DUMAN+")  testDumanBitis = millis() + 60000;   // en cok 1 dk surer
  else if (k == "DUMAN-")  testDumanBitis = 0;
}

// =====================================================================
//  ADAFRUIT IO
// =====================================================================
void agKontrol() {
  if (WiFi.status() != WL_CONNECTED) return;
  if (!mqtt.connected()) {
    if (millis() - sonMqttDeneme < 5000) return;
    sonMqttDeneme = millis();
    Serial.print("Adafruit IO'ya baglaniyor... ");
    int8_t sonuc = mqtt.connect();
    if (sonuc == 0) {
      Serial.println("BAGLANDI");
      durumGonderilecek = true;
      gonderilenKapi = -1;
      sonPing = millis();
      ekranYenile = true;
    } else {
      Serial.println(mqtt.connectErrorString(sonuc));
      mqtt.disconnect();
    }
    return;
  }

  // Panelden gelen komutlar
  Adafruit_MQTT_Subscribe* abonelik;
  while ((abonelik = mqtt.readSubscription(10))) {
    if (abonelik == &feedKomut) {
      String komut = String((char*)feedKomut.lastread);
      komut.trim();
      komut.toUpperCase();
      Serial.print("Panelden komut: ");
      Serial.println(komut);
      komutIsle(komut, true);
    }
  }

  // Durum (sadece degisince)
  if (durumGonderilecek) {
    if (feedDurum.publish(durumYazisi().c_str())) durumGonderilecek = false;
  }

  // Hareket (degisince, en sik 5 sn'de bir)
  int pirSimdi = digitalRead(PIR);
  if (pirSimdi != gonderilenHareket && millis() - sonHareketGonderim >= 5000) {
    if (feedHareket.publish((int32_t)pirSimdi)) {
      gonderilenHareket = pirSimdi;
      sonHareketGonderim = millis();
    }
  }

  // Kapi (degisince, en sik 3 sn'de bir) 1 = acik, 0 = kapali
  int kapiSimdi = kapiAcik ? 1 : 0;
  if (kapiSimdi != gonderilenKapi && millis() - sonKapiGonderim >= 3000) {
    if (feedKapi.publish((int32_t)kapiSimdi)) {
      gonderilenKapi = kapiSimdi;
      sonKapiGonderim = millis();
    }
  }

  // Gaz (15 sn'de bir)
  if (millis() - sonGazGonderim >= 15000) {
    sonGazGonderim = millis();
    feedGaz.publish((int32_t)gazDeger);
  }

  // Baglantiyi canli tut
  if (millis() - sonPing > 60000) {
    sonPing = millis();
    if (!mqtt.ping()) mqtt.disconnect();
  }
}

// =====================================================================
//  SERVO VE CANLI 3D EV
// =====================================================================
// Kapi hep kapali durur. Yalnizca gaz alarminda acilir.
// Gaz normale donmeden sistem cozulurse kapi, gaz bitene kadar acik kalir.
int servoHedefi() {
  if (GAZDA_KAPI_AC && ((durum == ALARM && strcmp(alarmNedeni, "GAZ") == 0) || gazYuksek)) return KAPI_ACIK_ACI;
  return KAPI_KAPALI_ACI;
}

// 360 derecelik servo: tek adim. Darbeler bitince sinyal kesilir ve servo durur.
void servoAdimAt(int yon) {
  int us = DUR_US - yon * SERVO_HIZ * (YON_TERS ? -1 : 1);
  for (int i = 0; i < ADIM_DARBE; i++) {
    digitalWrite(SERVO_PIN, HIGH);
    delayMicroseconds(us);
    digitalWrite(SERVO_PIN, LOW);
    delay(18);
  }
}

// Istenen konuma kadar adim atar, sonra durur. Hareket yoksa hicbir sinyal gondermez.
void servoKonumaGit() {
  bool dondu = false;
  while (servoKonum != servoIstenen) {
    int yon = (servoIstenen > servoKonum) ? 1 : -1;
    servoAdimAt(yon);
    servoKonum = servoKonum + yon;
    dondu = true;
  }
  if (dondu) {
    hafiza.putInt("adim", servoKonum);
    canliYenile = true;
    Serial.print("Servo durdu. Konum: ");
    Serial.print((int)servoKonum);
    Serial.println(" adim");
  }
}

// Ayri gorev: internet yavaslasa bile servo tam adiminda durur, ana dongu beklemez
void servoGorevi(void*) {
  for (;;) {
    servoKonumaGit();
    vTaskDelay(pdMS_TO_TICKS(20));
  }
}

// 3D ev icin aci: 0 = acik, 90 = kapali, -1 = servo yok
int servoGorunenAci() {
  if (!SERVO_VAR || SERVO_TIPI != 360) return servoAci;
  return constrain(90 - servoKonum * 90 / KAPI_ADIM, 0, 90);
}

// Elle ayar (Seri Port Ekrani): a = bir adim ac, k = bir adim kapat, s = kapi su an kapali
bool servoElleKomut(const String& m) {
  if (!SERVO_VAR || SERVO_TIPI != 360 || m.length() == 0) return false;
  const char* c = m.c_str();
  int fark = 0;
  for (int i = 0; c[i]; i++) {
    if (c[i] == 'a')      fark++;
    else if (c[i] == 'k') fark--;
    else if (c[i] == 's' && c[1] == 0) {
      servoKonum = 0;
      servoIstenen = 0;
      hafiza.putInt("adim", 0);
      Serial.println("Servo sayaci sifirlandi (kapi kapali)");
      return true;
    } else return false;
  }
  servoIstenen = servoIstenen + fark;
  return true;
}

// Gaz degeri. Duman testi aciksa sensor yerine esigin ustunde bir deger verir.
int gazOku() {
  if (millis() < testDumanBitis) return min((int)GAZ_ESIK + 1200, 4095);
  return analogRead(GAZ);
}

// Tek satir gonderir: @{"d":"KURULU","n":"","k":0,"p":0,"g":812,"e":1412,...}
void canliGonder() {
  unsigned long gecen = millis() - kurulmaZamani;
  int kalan = (durum == KURULUYOR && gecen < CIKIS_SURESI) ? (int)((CIKIS_SURESI - gecen + 999) / 1000) : 0;
  char j[200];
  snprintf(j, sizeof(j),
           "@{\"d\":\"%s\",\"n\":\"%s\",\"k\":%d,\"p\":%d,\"g\":%d,\"e\":%d,\"i\":%d,\"s\":%d,\"t\":%d,\"w\":%d,\"m\":%d,\"a\":%d,\"x\":%d}",
           durum == ALARM ? "ALARM" : durumAdi(durum), alarmNedeni,
           kapiAcik ? 1 : 0, (digitalRead(PIR) || millis() < testHareketBitis) ? 1 : 0, (int)gazDeger, (int)GAZ_ESIK,
           millis() < GAZ_ISINMA ? 1 : 0, servoGorunenAci(), kalan,
           WiFi.status() == WL_CONNECTED ? 1 : 0, mqtt.connected() ? 1 : 0,
           KAPI_ADIM, millis() < testDumanBitis ? 1 : 0);
  Serial.println(j);
}

void seriKomutUygula() {
  seriKomut.trim();
  if (!servoElleKomut(seriKomut)) {
    seriKomut.toUpperCase();
    komutIsle(seriKomut, false);
  }
  seriKomut = "";
}

void seriKomutOku() {
  while (Serial.available()) {
    char c = (char)Serial.read();
    sonSeriZaman = millis();
    if (c == '\n' || c == '\r')         seriKomutUygula();
    else if (seriKomut.length() < 16)   seriKomut += c;
  }
  // Satir sonu gonderilmediyse 0,3 sn sonra yine de uygula
  if (seriKomut.length() > 0 && millis() - sonSeriZaman > 300) seriKomutUygula();
}

// =====================================================================
//  EKRAN
// =====================================================================
void ekranGuncelle() {
  if (!ekranVar) return;
  ekran.clearDisplay();
  ekran.setTextColor(SSD1306_WHITE);

  ekran.setTextSize(1);
  ekran.setCursor(0, 0);
  ekran.print("ALARMUCLUSU GUVENLIK");
  ekran.drawLine(0, 10, 127, 10, SSD1306_WHITE);

  ekran.setTextSize(2);
  ekran.setCursor(0, 16);
  ekran.print(durumAdi(durum));

  ekran.setTextSize(1);
  ekran.setCursor(0, 36);
  if (durum == KURULUYOR) {
    unsigned long gecen = millis() - kurulmaZamani;
    unsigned long kalan = gecen >= CIKIS_SURESI ? 0 : (CIKIS_SURESI - gecen + 999) / 1000;
    ekran.print("Kalan sure: ");
    ekran.print(kalan);
    ekran.print(" sn");
  } else {
    ekran.print("Kapi:");
    ekran.print(kapiAcik ? "ACIK" : "KAPALI");
    ekran.print(" Gaz:");
    if (millis() < GAZ_ISINMA) ekran.print("isin.");
    else                       ekran.print((int)gazDeger);
  }

  ekran.setCursor(0, 45);
  ekran.print("WiFi:");
  ekran.print(WiFi.status() == WL_CONNECTED ? "OK" : "--");
  ekran.print("  Panel:");
  ekran.print(mqtt.connected() ? "OK" : "--");

  ekran.setCursor(0, 55);
  ekran.print("Son: ");
  ekran.print(sonOlay);
  ekran.display();
}

// =====================================================================
//  KURULUM
// =====================================================================
void setup() {
  pinMode(SERVO_PIN, OUTPUT);
  digitalWrite(SERVO_PIN, LOW);        // servo sinyali kapali: acilista donmez
  Serial.begin(115200);

  pinMode(PIR, INPUT);
  pinMode(BUTON, INPUT_PULLUP);
  pinMode(KAPI, INPUT_PULLUP);
  pinMode(GAZ, INPUT);
  pinMode(LED_R, OUTPUT);
  pinMode(LED_G, OUTPUT);
  pinMode(LED_B, OUTPUT);
  pinMode(BUZZER, OUTPUT);

  Wire.begin(21, 22);
  if (ekran.begin(SSD1306_SWITCHCAPVCC, 0x3C)) ekranVar = true;
  else Serial.println("OLED bulunamadi! Sistem ekransiz calisiyor.");

  fsVar = LittleFS.begin(true);
  if (!fsVar) Serial.println("LittleFS acilamadi, olay tamponu kapali.");
  dosyaKilidi = xSemaphoreCreateMutex();

  if (SERVO_VAR) {
    hafiza.begin("servo", false);
    if (SERVO_TIPI == 360) {
      // Kapi kapaliysa konum 0, aciksa son kayitli konum
      servoKonum = kapiOku() ? hafiza.getInt("adim", KAPI_ADIM) : 0;
      servoIstenen = servoKonum;
      xTaskCreatePinnedToCore(servoGorevi, "servo", 4096, NULL, 2, NULL, 1);
    } else {
      kilit.setPeriodHertz(50);
      kilit.attach(SERVO_PIN, 500, 2400);
    }
  }

  ses(2000); delay(150); ses(0);

  kapiAcik = kapiOku();
  gazDeger = analogRead(GAZ);

  mesajKuyrugu = xQueueCreate(8, MESAJ_BOYU);

  WiFi.mode(WIFI_STA);
  WiFi.setAutoReconnect(true);
  WiFi.begin(WIFI_ADI, WIFI_SIFRE);
  configTime(3 * 3600, 0, "pool.ntp.org", "time.google.com");   // Turkiye saati
  mqtt.subscribe(&feedKomut);

  xTaskCreatePinnedToCore(telegramGorevi, "telegram", 10000, NULL, 1, NULL, 0);

  attachInterrupt(digitalPinToInterrupt(BUTON), butonKesmesi, FALLING);
  attachInterrupt(digitalPinToInterrupt(PIR), pirKesmesi, RISING);
  attachInterrupt(digitalPinToInterrupt(KAPI), kapiKesmesi, CHANGE);

  durumDegistir(COZUK, "Acilis");
}

// =====================================================================
//  ANA DONGU
// =====================================================================
void loop() {
  // Buton
  if (butonBasildi) {
    butonBasildi = false;
    if (durum == COZUK) kur("Buton: kur");
    else                coz("Buton: coz");
  }

  // Telegram komutu
  int tk = telegramKomut;
  if (tk) {
    telegramKomut = 0;
    if (tk == 1) kur("Telegram: kur");
    else         coz("Telegram: coz");
  }

  // PIR: sadece kuruluyken alarm
  if (hareketVar) {
    hareketVar = false;
    canliYenile = true;
    Serial.println("Hareket algilandi");
    if (durum == KURULU) durumDegistir(ALARM, "Hareket!");
  }

  // Kapi: kesmeden 50 ms sonra oku (kontak titresimini yok say)
  if (kapiDegisti && millis() - kapiKesmeZamani > 50) {
    kapiDegisti = false;
    bool acik = kapiOku();
    if (acik != kapiAcik) {
      kapiAcik = acik;
      ekranYenile = true;
      canliYenile = true;
      Serial.println(acik ? "Kapi ACILDI" : "Kapi kapandi");
      if (acik && durum == KURULU) durumDegistir(ALARM, "Kapi acildi!");
    }
  }

  // Gaz: 0.5 sn'de bir oku, yumusat; isinma bitince kontrol et (sistem cozukken de calisir)
  if (millis() - sonGazOkuma >= 500) {
    sonGazOkuma = millis();
    gazDeger = (gazDeger * 7 + gazOku()) / 8;
    if (millis() > GAZ_ISINMA) {
      // Temiz hava degerini ilk kez olc, sonra temiz havadayken yavasca takip et
      if (gazTaban == 0) {
        gazTaban = gazDeger;
        Serial.print("Gaz taban degeri (temiz hava): ");
        Serial.println((int)gazTaban);
      } else if (!gazYuksek && gazDeger < gazTaban + GAZ_FARK / 2) {
        gazTaban = gazTaban * 0.995 + gazDeger * 0.005;
      }
      GAZ_ESIK = min((int)gazTaban + GAZ_FARK, GAZ_TAVAN);

      if (!gazYuksek && gazDeger > GAZ_ESIK) {
        gazYuksek = true;
        sonGazGonderim = millis() - 15000;          // panele hemen gonder
        if (strcmp(alarmNedeni, "GAZ") != 0) durumDegistir(ALARM, "GAZ!");
      } else if (gazYuksek && gazDeger < GAZ_ESIK - GAZ_HISTEREZIS) {
        gazYuksek = false;
        canliYenile = true;
        Serial.println("Gaz seviyesi normale dondu");
      }
    }
  }

  // Cikis suresi
  if (durum == KURULUYOR && millis() - kurulmaZamani >= CIKIS_SURESI) {
    durumDegistir(KURULU, "Kurulum bitti");
  }

  // Adafruit IO
  agKontrol();

  // RGB LED + buzzer
  bool hizli = (millis() / 150) % 2;
  bool yavas = (millis() / 500) % 2;
  bool r = false, g = false, b = false;
  switch (durum) {
    case COZUK:     g = true;           break;   // yesil
    case KURULUYOR: r = g = yavas;      break;   // sari, yanip soner
    case KURULU:    b = true;           break;   // mavi
    case ALARM:     r = hizli;          break;   // kirmizi, hizli
  }
  digitalWrite(LED_R, r);
  digitalWrite(LED_G, g);
  digitalWrite(LED_B, b);
  ses(durum == ALARM ? (yavas ? 1800 : 1200) : 0);

  // Servo: kapi normalde kapali durur, gaz alarminda acilir.
  // Gaz bitip sistem cozulunce yeniden kapanir.
  if (SERVO_VAR && SERVO_TIPI == 360) {
    // Hedef yalnizca degisince verilir, donme isini servoGorevi yapar
    static int sonHedef = -1;
    if (servoUygula) { servoUygula = false; servoHazir = true; sonHedef = -1; }
    int hedef = (servoHedefi() == KAPI_ACIK_ACI) ? KAPI_ADIM : 0;
    if (servoHazir && hedef != sonHedef) {
      sonHedef = hedef;
      servoIstenen = hedef;
    }
  } else if (SERVO_VAR) {
    int hedef = kapiElle ? KAPI_ACIK_ACI : servoHedefi();
    if (servoAci < 0) {                       // acilista son bilinen acidan basla, yavasca git
      servoAci = hafiza.getInt("aci", hedef);
      kilit.write(servoAci);
      sonServoAdim = millis();
    } else if (servoAci != hedef && millis() - sonServoAdim >= SERVO_ADIM_MS) {
      sonServoAdim = millis();
      servoAci += (hedef > servoAci) ? 1 : -1;
      kilit.write(servoAci);
      if (servoAci == hedef) hafiza.putInt("aci", servoAci);
    }
  }

  // Bilgisayardaki 3D evden gelen KUR / COZ komutlari
  seriKomutOku();

  // Canli 3D ev: saniyede 5 kez, bir sey degisince hemen
  if (CANLI_3D && (canliYenile || millis() - son3dZamani >= 200)) {
    canliYenile = false;
    son3dZamani = millis();
    canliGonder();
  }

  // Hata ayiklama satiri (2 sn'de bir)
  if (millis() - sonHataAyiklama >= 2000) {
    sonHataAyiklama = millis();
    Serial.print("PIR:");
    Serial.print(digitalRead(PIR));
    Serial.print("  KAPI:");
    Serial.print(kapiAcik ? "ACIK" : "kapali");
    Serial.print("  GAZ:");
    Serial.print((int)gazDeger);
    if (millis() < GAZ_ISINMA) {
      Serial.print(" (isiniyor)");
    } else {
      Serial.print(" (esik ");
      Serial.print((int)GAZ_ESIK);
      Serial.print(")");
    }
    Serial.print("  DURUM:");
    Serial.println(durumAdi(durum));
  }

  // Ekran
  if (ekranYenile || millis() - sonEkranZamani >= 250) {
    ekranYenile = false;
    sonEkranZamani = millis();
    ekranGuncelle();
  }
}
