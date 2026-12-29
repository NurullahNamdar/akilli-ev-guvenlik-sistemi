import { S, degisince, usbDestek, usbBaglan, wifiBaglan, denemeBaslat, deneme, canliTest, adim, komut, hepsiniKapat, satirCoz, guncelle } from './veri.js';
import { evKur } from './ev.js';
const $ = s => document.querySelector(s);
let ev;
try { ev = evKur($('#tuval')); }
catch (e) { $('#mesaj').textContent = '3D görüntü açılamadı. Chrome ayarlarında "grafik hızlandırma"yı açıp sayfayı yenileyin.'; $('#mesaj').className = 'hata'; throw e; }

const mesaj = (m, tur = '') => { $('#mesaj').textContent = m; $('#mesaj').className = tur; };
const yazi = (el, t) => { if (el.textContent !== t) el.textContent = t; };

const DURUM = {
  COZUK: ['Sistem çözük', 'Yalnızca duman alarm verir.', '#1c7d57', '#dcefe4'],
  KURULUYOR: ['Kuruluyor', '', '#8a5a00', '#fbeac4'],
  KURULU: ['Sistem kurulu', 'Kapı veya hareket alarm verir.', '#2257b8', '#dfe8fb'],
  ALARM: ['ALARM!', '', '#b3261e', '#fbdcd7']
};
const NEDEN = { GAZ: 'Duman algılandı. Kapı açılıyor.', KAPI: 'Kapı zorla açıldı.', HAREKET: 'İçeride hareket var.' };

function olay(t) {
  const li = document.createElement('li'), s = document.createElement('time'), y = document.createElement('span');
  s.textContent = new Date().toLocaleTimeString('tr-TR'); y.textContent = t; li.append(s, y);
  $('#gunluk').prepend(li); while ($('#gunluk').children.length > 14) $('#gunluk').lastChild.remove();
}

function panelCiz() {
  const [ad, alt, renk, zemin] = DURUM[S.durum] || DURUM.COZUK, k = document.documentElement.style;
  k.setProperty('--durum', renk); k.setProperty('--durum-zemin', zemin);
  yazi($('#durum b'), ad);
  yazi($('#durum span'), S.durum === 'KURULUYOR' ? `${S.kalan} saniye kaldı. Evden çıkın.` : S.durum === 'ALARM' ? (NEDEN[S.neden] || 'Alarm çalıyor.') : alt);
  const canli = S.kaynak !== 'deneme', kopuk = canli && !S.bagli;
  $('#kur').disabled = S.durum !== 'COZUK' || kopuk; $('#coz').disabled = S.durum === 'COZUK' || kopuk;
  $('#kes').hidden = !canli;
  const deger = (id, t, c) => { yazi($(id), t); $(id).className = c; };
  deger('#sKapi', S.kapi ? 'Açık' : 'Kapalı', S.kapi && S.durum !== 'COZUK' && S.durum !== 'KURULUYOR' ? 'uyar' : '');
  deger('#sHar', S.hareket ? 'Hareket var' : 'Yok', S.hareket ? 'uyar' : '');
  deger('#sSer', S.servo > 80 ? 'Kapalı konumda' : S.servo < 10 ? 'Kapıyı açtı' : 'Dönüyor', '');
  const esik = S.esik || 0, asti = esik ? S.gaz > esik : S.neden === 'GAZ';
  deger('#sGaz', S.isiniyor ? 'Isınıyor' : String(Math.round(S.gaz)), asti ? 'uyar' : '');
  $('#dolu').style.width = Math.min(100, S.gaz / 40.95) + '%'; $('#dolu').className = asti ? 'uyar' : '';
  $('#esik').hidden = !esik || !!S.isiniyor; $('#esik').style.left = esik / 40.95 + '%'; yazi($('#esik i'), 'alarm sınırı ' + Math.round(esik));
  yazi($('#deneBas'), canli ? 'Gerçek evi kullanın' : 'Deneyin');
  yazi($('#dKapi'), canli ? (canliTest.kapiAcikMi() ? 'Kapıyı kapat' : 'Kapıyı aç') : deneme.elle() ? 'Kapıyı bırak' : 'Kapıyı elle aç');
  yazi($('#dHar'), canli ? 'Hareketi dene' : 'Evde yürü');
  yazi($('#dGaz'), (canli ? S.testDuman : deneme.gazVar()) ? 'Dumanı kes' : canli ? 'Dumanı dene' : 'Mutfağa duman ver');
  for (const d of document.querySelectorAll('#dene button')) d.disabled = canli && (kopuk || !S.sonVeri);
  $('#ayar').hidden = S.kaynak !== 'usb';
}
degisince((s, e) => {
  if (s.kaynak !== e.kaynak) { $('#gunluk').replaceChildren(); return; }
  if (s.durum !== e.durum || (s.durum === 'ALARM' && s.neden !== e.neden)) {
    olay(s.durum === 'ALARM' ? 'Alarm: ' + (NEDEN[s.neden] || 'neden bilinmiyor') : DURUM[s.durum]?.[0] || s.durum);
    if (s.durum === 'ALARM') bakSec(s.neden === 'GAZ' ? 'gaz' : s.neden === 'HAREKET' ? 'hareket' : 'kapi');
    else if (e.durum === 'ALARM') bakSec('genel');
  }
  if (s.kapi !== e.kapi) olay(s.kapi ? 'Kapı açıldı' : 'Kapı kapandı');
  if (s.hareket && !e.hareket) olay('Hareket algılandı');
});

let bakis = 'genel';
const bakSec = (b, hemen) => { bakis = b; ev.bak(b, hemen); for (const d of $('#bakis').querySelectorAll('button')) d.setAttribute('aria-pressed', d.dataset.b === b); };
const catiSec = c => { ev.cati(c); for (const d of $('#cati').querySelectorAll('button')) d.setAttribute('aria-pressed', d.dataset.c === c); };
$('#bakis').onclick = e => e.target.dataset.b && bakSec(e.target.dataset.b);
$('#cati').onclick = e => e.target.dataset.c && catiSec(e.target.dataset.c);

$('#kur').onclick = () => komut('KUR'); $('#coz').onclick = () => komut('COZ');
// Kısa bilgi: 6 saniye sonra bağlantı durumuna döner
let bilgi = 0;
const bildir = (m, tur) => { mesaj(m, tur); clearTimeout(bilgi); bilgi = setTimeout(() => { if (S.kaynak !== 'deneme' && S.bagli && $('#mesaj').textContent === m) mesaj('Bağlı. Ev canlı.', 'iyi'); }, 6000); };
// Bağlıyken düğmeler gerçek sistemi çalıştırır, bağlı değilken yalnızca ekrandaki evi
const engel = () => {   // karttaki kod bu komutu bilmiyorsa söyle
  if (S.kaynak === 'usb' && !S.adim) { bildir('Bu düğme için ESP32\'ye son AlarmUclusu_Maket kodunu yükleyin.', 'uyari'); return true; }
  return false;
};
const motorYok = () => { if (!S.motorYok) return false; bildir('Kapı motoru kodda kapalı. SERVO_VAR değerini true yapıp yeniden yükleyin.', 'uyari'); return true; };
$('#dKapi').onclick = () => {
  if (S.kaynak === 'deneme') return deneme.kapi();
  if (motorYok()) return;
  if (canliTest.kapiAcikMi() && canliTest.gazVar()) return bildir('Duman varken kapı kapatılmaz. Önce duman bitsin.', 'uyari');
  bildir(canliTest.kapiAcikMi() ? 'Kapı kapanıyor.' : 'Kapı açılıyor.', 'iyi'); canliTest.kapi();
};
$('#dHar').onclick = () => {
  if (S.kaynak === 'deneme') return deneme.hareket();
  if (engel()) return;
  bildir(S.durum === 'KURULU' ? 'Hareket denemesi gönderildi.' : 'Hareket denemesi gönderildi. Alarm için önce sistemi kurun.', S.durum === 'KURULU' ? 'iyi' : 'uyari'); canliTest.hareket();
};
$('#dGaz').onclick = () => {
  if (S.kaynak === 'deneme') return deneme.gaz();
  if (engel()) return;
  if (S.isiniyor && !S.testDuman) return bildir('Duman sensörü ısınıyor. Bir dakika bekleyip yeniden deneyin.', 'uyari');
  bildir(S.testDuman ? 'Duman denemesi bitti.' : 'Duman denemesi başladı. Alarm birkaç saniye içinde çalar.', 'iyi'); canliTest.gaz();
};
$('#ayar').onclick = e => { const h = e.target.dataset.h; if (!h || motorYok()) return; canliTest.ayar(h); bildir({ a: 'Kapı bir adım açıldı.', k: 'Kapı bir adım kapandı.', s: 'Kapının şu anki yeri kapalı olarak kaydedildi.' }[h], 'iyi'); };
$('#usb').onclick = async () => { await hepsiniKapat(); if (S.kaynak !== 'deneme') denemeBaslat(); mesaj('Açılan pencereden ESP32\'nin portunu seçin.'); try { await usbBaglan(mesaj); if (S.bagli && !S.sonVeri) mesaj('Bağlandı, karttan veri bekleniyor…'); } catch (e) { mesaj(e.message, 'hata'); } };
$('#wifiAc').onclick = () => { const f = $('#wifi'); f.hidden = !f.hidden; $('#wifiAc').setAttribute('aria-expanded', !f.hidden); if (!f.hidden) $('#ka').focus(); };
$('#wifi').onsubmit = async e => {
  e.preventDefault(); await hepsiniKapat(); mesaj('Adafruit\'e bağlanıyor…');
  try { await wifiBaglan($('#ka').value, $('#ak').value, mesaj, window.__adres); $('#ak').value = ''; $('#wifi').hidden = true; $('#wifiAc').setAttribute('aria-expanded', false); }
  catch (x) { mesaj(x.message, 'hata'); }
};
$('#kes').onclick = async () => { await hepsiniKapat(); denemeBaslat(); mesaj('Deneme modundasınız. Gerçek ev bağlı değil.'); };
if (!usbDestek()) mesaj('Bu tarayıcı USB bağlantısını desteklemiyor. Bilgisayarda Chrome veya Edge ile açın. Deneme modu çalışır.', 'uyari');

const ETIKET = { kapi: 'Kapı sensörü', hareket: 'Hareket sensörü', gaz: 'Duman sensörü', servo: 'Kapı motoru' }, et = {};
for (const k in ETIKET) { const d = document.createElement('div'); d.className = 'etiket'; $('#etiketler').append(d); et[k] = d; }
function etiketCiz(w, h, sol, alt) {
  const y = { kapi: S.kapi ? 'Kapı açık' : 'Kapı kapalı', hareket: S.hareket ? 'Hareket var' : 'Hareket sensörü', gaz: S.neden === 'GAZ' ? 'Duman var!' : 'Duman sensörü', servo: ETIKET.servo };
  const u = { kapi: S.kapi && S.durum !== 'COZUK' && S.durum !== 'KURULUYOR', hareket: S.hareket, gaz: S.neden === 'GAZ' || (S.esik && S.gaz > S.esik), servo: false }, yer = [];
  const goster = { kapi: ['kapi', 'servo'], gaz: ['gaz'], hareket: ['hareket'] }[bakis] || Object.keys(et);
  const kapali = $('#cati [data-c=kapali]').getAttribute('aria-pressed') === 'true';
  for (const k in et) {
    const [x0, yy, on] = ev.ekranda(k, w, h), x = x0 + sol; yazi(et[k], y[k]); et[k].className = 'etiket' + (u[k] ? ' uyar' : '');
    const g = et[k].offsetWidth / 2; let ust = yy - 44;
    for (const p of yer) if (Math.abs(p[0] - x) < p[2] + g + 6 && Math.abs(p[1] - ust) < 28) ust = p[1] - 30;
    yer.push([x, ust, g]);
    et[k].style.visibility = on && !kapali && goster.includes(k) && x - g > sol && x + g < sol + w && ust > 0 && yy < h - alt ? '' : 'hidden';
    et[k].style.transform = `translate(${Math.round(x - g)}px,${Math.round(ust)}px)`;
  }
}
let sb = 0, gw = 0, gh = 0, ab = 0;
function boyut() {
  const dar = innerWidth <= 820; sb = dar ? 0 : 340; gw = innerWidth - sb; gh = Math.round(dar ? innerHeight * .54 : innerHeight); ab = dar ? 90 : 60;
  const t = $('#tuval').style; t.left = sb + 'px'; t.width = gw + 'px'; t.height = gh + 'px'; ev.boyut(gw, gh, 0, ab);
}
addEventListener('resize', boyut);
boyut(); denemeBaslat(); catiSec('acik'); bakSec('genel', true);
const kare = () => { ev.kare(S); etiketCiz(gw, gh, sb, ab); };
let don = true; const dongu = () => { if (!don) return; kare(); requestAnimationFrame(dongu); };
setInterval(() => { adim(); panelCiz(); }, 50); panelCiz(); requestAnimationFrame(dongu);
window.__alarmuclusu = { S, ev, kare, satirCoz, guncelle, dur: () => { don = false; } };
