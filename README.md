# Akıllı Ev Güvenlik Sistemi

Takım **AlarmUclusu** · Balıkesir Üniversitesi, Bilgisayar Mühendisliği · Gömülü Sistemler final projesi, 2026–2027 Güz

ESP32 ile hareketi, kapıyı ve gazı izleyen, tehlikede siren çalıp Telegram'a haber veren bir ev güvenlik sistemi. Alarm kararını kart kendisi verir, internet kesilse de siren çalışır.

![Sistem blok diyagramı](gorseller/blok.png)

## Özellikler

- Hareket (HC-SR501), kapı (MC-38) ve gaz (MQ-2) algılama
- Siren, RGB durum ışığı, OLED ekran
- Kapı normalde kapalı durur, gaz alarmında servo kapıyı kendiliğinden açar
- Adafruit IO paneli (MQTT) ile izleme ve KUR / COZ komutları
- Telegram botu: `/kur`, `/coz`, `/durum`
- Wi-Fi yokken olayları flaş bellekte saklama, bağlantı gelince gönderme
- Bilgisayarda USB üzerinden canlı 3B ev görünümü

## Klasörler

| Klasör | İçerik |
|---|---|
| `AlarmUclusu_Maket/` | ESP32'ye yüklenen ana program |
| `canli_3b/` | Chrome'da açılan canlı 3B ev sayfası, `kaynak/` içinde kaynak kodu |
| `araclar/` | Servoyu tek başına denemek için iki küçük program |
| `benzetim/` | Ana programı bilgisayarda yapay sensör girişiyle çalıştıran test |
| `gorseller/` | Blok diyagramı, devre şeması, durum diyagramı |

## Bağlantılar

| Parça | ESP32 pini |
|---|---|
| HC-SR501 hareket sensörü | GPIO27 |
| MC-38 kapı kontağı | GPIO26 |
| MQ-2 analog çıkış (gerilim bölücüyle) | GPIO34 |
| Buton | GPIO4 |
| Buzzer (2N2222A üzerinden) | GPIO23 |
| Servo (sürekli dönen, 360°) | GPIO13 |
| RGB LED: kırmızı, yeşil, mavi | GPIO25, 33, 32 |
| OLED: SDA, SCL | GPIO21, 22 |

Sensörler ve servo 5 V adaptörden, ESP32 USB'den beslenir. İki kaynağın yalnızca GND hatları ortaktır.

![Devre şeması](gorseller/devre.png)

## Kurulum

1. Arduino IDE'de kart olarak **ESP32 Dev Module**, Partition Scheme olarak **Huge APP (3MB No OTA/1MB SPIFFS)** seçin.
2. Kütüphane Yöneticisi'nden şunları kurun: Adafruit MQTT Library, UniversalTelegramBot, ArduinoJson, Adafruit GFX, Adafruit SSD1306, ESP32Servo.
3. `AlarmUclusu_Maket.ino` dosyasının başındaki `BURAYA_...` yazan yerlere kendi Wi-Fi, Adafruit IO ve Telegram bilgilerinizi yazın. **Bu bilgileri depoya yüklemeyin.**
4. Servoyu takmadan önce kapıyı kapatın. Servo ilk komuta kadar dönmez.
5. Önce adaptörü, sonra USB'yi takın ve kodu yükleyin. MQ-2'nin ısınması 60 saniye sürer.
6. 3B görünüm için Seri Port Ekranı'nı kapatın, `canli_3b/AlarmUclusu_Canli_3D.html` dosyasını Chrome'da açıp **USB ile bağlan** deyin.

## 3B sayfadaki düğmeler

Sayfa ESP32'ye USB veya Wi-Fi ile bağlıyken düğmeler gerçek sistemi çalıştırır:

| Düğme | Karta giden komut |
|---|---|
| Sistemi kur / çöz | `KUR`, `COZ` |
| Kapıyı aç / kapat | `AC`, `KAPAT` |
| Hareketi dene | `HAREKET` |
| Dumanı dene / kes | `DUMAN+`, `DUMAN-` (en çok 1 dakika) |

Deneme alarmları Telegram'da "düğmeyle deneme" notuyla görünür, sensör ölçümü yerine geçmez. Gaz varken kapı düğmeyle kapatılamaz.

## Çalışma mantığı

![Durum diyagramı](gorseller/durum.png)

Gaz, her durumdan ALARM'a geçirir. Çöz komutu, her durumdan ÇÖZÜK'e döndürür. Gaz dağılmadan çözülürse kapı, gaz bitene kadar açık kalır.

## Servo ayarı

Sürekli dönen servo açı komutu almaz, bu yüzden kapı adım adım hareket eder. Kodun başındaki `KAPI_ADIM` kapının kaç adımda açıldığını, `SERVO_HIZ` hızı belirler. Normal 180° servo için `SERVO_TIPI = 180` yapın.

Seri Port Ekranı'ndan elle ayar: `a` bir adım açar, `k` bir adım kapatır, `s` "kapı şu an kapalı" demektir.

## Bilgisayar benzetimi

```
cd benzetim
g++ -std=c++17 -O2 -w -I sahte_kutuphaneler benzetim.cpp -o benzetim && ./benzetim
```

| Ölçüm | Sonuç |
|---|---|
| Hareket → alarm (1000 deneme) | en çok 47 ms |
| Kapı açılması → alarm (1000 deneme) | en çok 116 ms |
| Gaz 800 → 2600 → alarm | 2,02 s |
| Kapının açılması (5 servo adımı) | 0,39 s |
| Wi-Fi kesikken 5 olay | 5'i saklandı, 5'i iletildi |
| 1 saat gürültülü temiz hava | 0 yanlış alarm |

Bu değerler karttaki ölçüm değildir. Ağ gecikmesini ve sensörün kendi tepki süresini içermez.
