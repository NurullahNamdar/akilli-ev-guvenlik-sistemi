// Durum + üç veri kaynağı: USB (Web Serial), Wi-Fi (Adafruit IO, MQTT/WebSocket), deneme
export const S = {
  kaynak: 'deneme',      // 'deneme' | 'usb' | 'wifi'
  bagli: false,
  durum: 'COZUK', neden: '', kalan: 0,
  kapi: 0, hareket: 0, gaz: 800, esik: 1400, isiniyor: 0,
  servo: 90, wifi: null, panel: null, adim: 0, testDuman: 0, kapiElle: false, motorYok: false,
  sonVeri: 0
};
const dinle = new Set();
export const degisince = f => dinle.add(f);
export function guncelle(yama) {
  const eski = { ...S };
  Object.assign(S, yama);
  for (const f of dinle) f(S, eski);
}

const uyku = ms => new Promise(r => setTimeout(r, ms));

// ---------------------------------------------------------------- satır çözme
export function satirCoz(satir) {
  const i = satir.indexOf('@{');
  if (i < 0) return null;
  let j;
  try { j = JSON.parse(satir.slice(i + 1).trim()); } catch { return null; }
  if (typeof j.d !== 'string') return null;
  return {
    durum: j.d, neden: j.n || '', kapi: j.k ? 1 : 0, hareket: j.p ? 1 : 0,
    gaz: +j.g || 0, esik: +j.e || 0, isiniyor: j.i ? 1 : 0,
    servo: j.s < 0 ? 90 : +j.s, motorYok: j.s < 0, kalan: +j.t || 0, wifi: !!j.w, panel: !!j.m, adim: +j.a || 0, testDuman: j.x ? 1 : 0, sonVeri: Date.now()
  };
}

// ---------------------------------------------------------------- USB
let port = null, okuyucu = null, usbAcik = false;
export const usbDestek = () => 'serial' in navigator;
export async function usbBaglan(mesaj) {
  if (!usbDestek()) throw new Error('Bu tarayıcı USB bağlantısını desteklemiyor. Sayfayı bilgisayarda Chrome veya Edge ile açın.');
  let p;
  try { p = await navigator.serial.requestPort(); }
  catch { throw new Error('Port seçilmedi. Listeden ESP32\'nin portunu (CP210x, COM…) seçin.'); }
  try { await p.open({ baudRate: 115200 }); }
  catch { throw new Error('Port açılamadı. Arduino IDE\'deki Seri Port Ekranı\'nı kapatıp tekrar deneyin.'); }
  port = p; usbAcik = true;
  try { await p.setSignals({ dataTerminalReady: false, requestToSend: false }); } catch {}
  guncelle({ kaynak: 'usb', bagli: true, sonVeri: 0, adim: 0, testDuman: 0, kapiElle: false, motorYok: false });
  usbOku(p, mesaj);
}
async function usbOku(p, mesaj) {
  const coz = new TextDecoder();
  let tampon = '', veriGeldi = false;
  const basla = Date.now();
  let uyari = false;
  const nobetci = setInterval(() => {
    if (!veriGeldi && !uyari && Date.now() - basla > 6000) {
      uyari = true;
      mesaj('Kart bağlı ama 3D verisi gelmiyor. ESP32\'ye AlarmUclusu_Maket kodunu yükleyin.', 'uyari');
    }
  }, 1000);
  try {
    while (usbAcik && p.readable) {
      okuyucu = p.readable.getReader();
      try {
        for (;;) {
          const { value, done } = await okuyucu.read();
          if (done) break;
          tampon += coz.decode(value, { stream: true });
          const satirlar = tampon.split('\n');
          tampon = satirlar.pop().slice(-2000);
          for (const s of satirlar) {
            const v = satirCoz(s);
            if (v) { if (!veriGeldi) { veriGeldi = true; mesaj('USB bağlı. Ev canlı.', 'iyi'); } guncelle(v); }
          }
        }
      } finally { okuyucu.releaseLock(); okuyucu = null; }
    }
  } catch { /* kablo çekildi */ }
  clearInterval(nobetci);
  if (usbAcik) { usbAcik = false; port = null; guncelle({ bagli: false }); mesaj('USB bağlantısı koptu. Kabloyu takıp tekrar bağlanın.', 'hata'); }
}
async function usbKapat() {
  usbAcik = false;
  try { if (okuyucu) await okuyucu.cancel(); } catch {}
  await uyku(50);
  try { if (port) await port.close(); } catch {}
  port = null;
}

// ---------------------------------------------------------------- Wi-Fi (MQTT 3.1.1, WebSocket)
const enc = new TextEncoder(), dec = new TextDecoder();
const metin = s => { const b = enc.encode(s); return [b.length >> 8, b.length & 255, ...b]; };
const paket = (bas, govde) => {
  const u = []; let n = govde.length;
  do { let b = n % 128; n = n >> 7; if (n) b |= 128; u.push(b); } while (n);
  return new Uint8Array([bas, ...u, ...govde]);
};
let ws = null, wifiKullanici = '', pingSayaci = 0, kurulmaAni = 0, wifiAcik = false;
const FEEDLER = ['durum', 'hareket', 'kapi', 'gaz'];

function mqttAc(adres, kullanici, anahtar, veri) {
  return new Promise((tamam, hata) => {
    let bitti = false, tampon = new Uint8Array(0);
    const w = new WebSocket(adres, 'mqtt');
    w.binaryType = 'arraybuffer';
    const sure = setTimeout(() => { if (!bitti) { bitti = true; w.close(); hata(new Error('zaman')); } }, 9000);
    w.onopen = () => w.send(paket(0x10, [...metin('MQTT'), 4, 0xC2, 0, 60,
      ...metin('alarm3d-' + Math.random().toString(36).slice(2, 9)), ...metin(kullanici), ...metin(anahtar)]));
    w.onerror = () => { if (!bitti) { bitti = true; clearTimeout(sure); hata(new Error('ag')); } };
    w.onclose = () => { if (!bitti) { bitti = true; clearTimeout(sure); hata(new Error('ag')); } else veri.kapandi?.(w); };
    w.onmessage = e => {
      const yeni = new Uint8Array(e.data);
      const t = new Uint8Array(tampon.length + yeni.length); t.set(tampon); t.set(yeni, tampon.length); tampon = t;
      for (;;) {
        if (tampon.length < 2) return;
        let i = 1, kat = 1, boy = 0, b;
        do { if (i >= tampon.length) return; b = tampon[i++]; boy += (b & 127) * kat; kat *= 128; } while (b & 128);
        if (tampon.length < i + boy) return;
        const tur = tampon[0] >> 4, qos = (tampon[0] >> 1) & 3, g = tampon.slice(i, i + boy);
        tampon = tampon.slice(i + boy);
        if (tur === 2) {
          clearTimeout(sure);
          if (bitti) continue;
          bitti = true;
          if (g[1] === 0) tamam(w); else { hata(new Error('kimlik')); w.close(); }
        } else if (tur === 3) {
          const n = (g[0] << 8) | g[1], konu = dec.decode(g.slice(2, 2 + n));
          veri.mesaj(konu, dec.decode(g.slice(2 + n + (qos ? 2 : 0))));
        }
      }
    };
  });
}
const yayinla = (konu, yuk) => ws?.send(paket(0x30, [...metin(konu), ...enc.encode(yuk)]));

export async function wifiBaglan(kullanici, anahtar, mesaj, adresler) {
  kullanici = kullanici.trim(); anahtar = anahtar.trim();
  if (!kullanici || !anahtar) throw new Error('Adafruit kullanıcı adını ve Active Key\'i yazın.');
  const veri = {
    mesaj: (konu, yuk) => wifiMesaj(konu.split('/').pop(), yuk.trim()),
    kapandi: w => {
      if (w !== ws || !wifiAcik) return;
      clearInterval(pingSayaci); ws = null; wifiAcik = false; guncelle({ bagli: false });
      mesaj('Wi-Fi bağlantısı koptu. Tekrar bağlanın.', 'hata');
    }
  };
  let son;
  for (const a of adresler || ['wss://io.adafruit.com:443/mqtt', 'wss://io.adafruit.com:443/mqtt/', 'wss://io.adafruit.com:443/']) {
    try { ws = await mqttAc(a, kullanici, anahtar, veri); break; }
    catch (e) { son = e; if (e.message === 'kimlik') break; }
  }
  if (!ws) throw new Error(son?.message === 'kimlik'
    ? 'Adafruit girişi reddetti. Kullanıcı adını ve Active Key\'i kontrol edin (büyük/küçük harf önemli).'
    : 'Adafruit\'e ulaşılamadı. Bilgisayarın internetini kontrol edin.');
  wifiKullanici = kullanici; wifiAcik = true;
  guncelle({ kaynak: 'wifi', bagli: true, sonVeri: Date.now(), wifi: true, panel: true, isiniyor: 0, esik: 0, adim: 0, testDuman: 0, kapiElle: false, motorYok: false, servo: 90 });
  const govde = [0, 1];
  for (const f of FEEDLER) govde.push(...metin(`${kullanici}/feeds/${f}`), 0);
  ws.send(paket(0x82, govde));
  await uyku(300);
  for (const f of FEEDLER) yayinla(`${kullanici}/feeds/${f}/get`, '\0');   // son değerleri iste
  pingSayaci = setInterval(() => ws?.readyState === 1 && ws.send(new Uint8Array([0xC0, 0])), 30000);
  mesaj('Adafruit bağlı. Ev canlı.', 'iyi');
}
export function wifiMesaj(feed, yuk) {
  const y = { sonVeri: Date.now() };
  if (feed === 'durum') {
    const m = yuk.toUpperCase();
    if (m.startsWith('ALARM')) { y.durum = 'ALARM'; y.neden = m.split('-')[1] || ''; if (y.neden !== 'KAPI') y.kapiElle = false; }
    else if (['COZUK', 'KURULUYOR', 'KURULU'].includes(m)) {
      y.durum = m; y.neden = ''; y.kapiElle = false;
      if (m === 'COZUK') y.testDuman = 0;
      if (m === 'KURULUYOR') kurulmaAni = Date.now();
    } else return;
  } else if (feed === 'kapi') y.kapi = +yuk ? 1 : 0;
  else if (feed === 'hareket') y.hareket = +yuk ? 1 : 0;
  else if (feed === 'gaz') y.gaz = +yuk || 0;
  else return;
  guncelle(y);
}
function wifiKapat() {
  wifiAcik = false; clearInterval(pingSayaci);
  try { ws?.send(new Uint8Array([0xE0, 0])); ws?.close(); } catch {}
  ws = null;
}

// ---------------------------------------------------------------- servo hedefi (koddaki kuralın aynısı)
// Kapı hep kapalı durur, yalnızca gaz alarmında açılır. Gaz bitmeden çözülürse gaz bitene kadar açık kalır.
export function servoHedefi(s) {
  if (s.kapiElle) return 0;
  if (s.durum === 'ALARM' && s.neden === 'GAZ') return 0;
  if (s.servo < 45 && s.esik && s.gaz > s.esik - 200) return 0;
  return 90;
}

// ---------------------------------------------------------------- deneme modu
export const DENEME_SURE = 10;
const D = { kurulma: 0, gazHedef: 800, elle: false, hareketBitis: 0, servo: 90 };
export function denemeBaslat() {
  Object.assign(D, { kurulma: 0, gazHedef: 800, elle: false, hareketBitis: 0, servo: 90 });
  guncelle({ kaynak: 'deneme', bagli: false, durum: 'COZUK', neden: '', kalan: 0, kapi: 0, hareket: 0, gaz: 800, esik: 1400, isiniyor: 0, servo: 90, wifi: null, panel: null, adim: 0, testDuman: 0, kapiElle: false, motorYok: false });
}
export const deneme = {
  kapi() { D.elle = !D.elle; },
  hareket() { D.hareketBitis = Date.now() + 3000; if (S.durum === 'KURULU') guncelle({ hareket: 1, durum: 'ALARM', neden: 'HAREKET' }); },
  gaz() { D.gazHedef = D.gazHedef > 1000 ? 800 : 2700; },
  gazVar: () => D.gazHedef > 1000, elle: () => D.elle
};
// Gerçek sistem bağlıyken aynı düğmeler onu çalıştırır (USB veya Wi-Fi)
let kapiKilit = 0;
export const canliTest = {
  kapiAcikMi: () => S.servo < 45,
  gazVar: () => (S.durum === 'ALARM' && S.neden === 'GAZ') || !!(S.esik && S.gaz > S.esik - 200),
  kapi() {
    if (Date.now() < kapiKilit) return;
    kapiKilit = Date.now() + 1200;
    const ac = S.servo >= 45;
    if (S.kaynak === 'usb' && !S.adim) return komut((ac ? 'a' : 'k').repeat(5));   // eski kod yalnızca adım bilir
    if (S.kaynak === 'wifi') guncelle({ kapiElle: ac });
    return komut(ac ? 'AC' : 'KAPAT');
  },
  hareket() {
    if (S.kaynak === 'wifi') { guncelle({ hareket: 1 }); setTimeout(() => S.kaynak === 'wifi' && guncelle({ hareket: 0 }), 3000); }
    return komut('HAREKET');
  },
  gaz() {
    const ac = !S.testDuman;
    if (S.kaynak === 'wifi') { guncelle({ testDuman: ac ? 1 : 0 }); if (ac) setTimeout(() => S.kaynak === 'wifi' && guncelle({ testDuman: 0 }), 60000); }
    return komut(ac ? 'DUMAN+' : 'DUMAN-');
  },
  ayar: h => komut(h)   // a: bir adım aç, k: bir adım kapat, s: kapı şu an kapalı
};
let sonAdim = Date.now();
export function adim() {
  const simdi = Date.now(), dt = Math.min(0.2, (simdi - sonAdim) / 1000); sonAdim = simdi;
  if (S.kaynak === 'wifi' && S.durum === 'KURULUYOR') {
    const k = Math.max(0, Math.ceil(30 - (simdi - kurulmaAni) / 1000));
    if (k !== S.kalan) guncelle({ kalan: k });
  }
  if (S.kaynak === 'wifi') {
    const h = servoHedefi(S), fark = h - S.servo;
    if (fark) S.servo += Math.sign(fark) * Math.min(Math.abs(fark), 230 * dt);
    return;
  }
  if (S.kaynak !== 'deneme') return;
  const y = {};
  if (S.durum === 'KURULUYOR') {
    y.kalan = Math.max(0, Math.ceil(DENEME_SURE - (simdi - D.kurulma) / 1000));
    if (simdi - D.kurulma >= DENEME_SURE * 1000) y.durum = 'KURULU';
  }
  const h = servoHedefi({ ...S, ...y }), fark = h - S.servo;
  if (fark) y.servo = S.servo + Math.sign(fark) * Math.min(Math.abs(fark), 230 * dt);
  const servo = y.servo ?? S.servo;
  const kapi = (servo < 72 || D.elle) ? 1 : 0;
  if (kapi !== S.kapi) { y.kapi = kapi; if (kapi && (y.durum || S.durum) === 'KURULU') { y.durum = 'ALARM'; y.neden = 'KAPI'; } }
  const har = simdi < D.hareketBitis ? 1 : 0;
  if (har !== S.hareket) y.hareket = har;
  const gaz = S.gaz + (D.gazHedef - S.gaz) * (1 - Math.exp(-dt * 0.9)) + (Math.random() - .5) * 6;
  y.gaz = gaz;
  if (gaz > S.esik && !(S.durum === 'ALARM' && S.neden === 'GAZ') && D.gazHedef > 1000 && !D.sustu) { y.durum = 'ALARM'; y.neden = 'GAZ'; }
  if (gaz < S.esik - 200) D.sustu = false;
  if (Object.keys(y).length) guncelle(y);
}

// ---------------------------------------------------------------- komutlar
export async function komut(k) {
  if (S.kaynak === 'deneme') {
    if (k === 'KUR' && S.durum === 'COZUK') { D.kurulma = Date.now(); guncelle({ durum: 'KURULUYOR', kalan: DENEME_SURE }); }
    if (k === 'COZ' && S.durum !== 'COZUK') { D.elle = false; D.sustu = true; guncelle({ durum: 'COZUK', neden: '', kalan: 0 }); }
    return;
  }
  if (S.kaynak === 'usb' && port?.writable) {
    const y = port.writable.getWriter();
    try { await y.write(enc.encode('\n' + k + '\n')); } finally { y.releaseLock(); }
  } else if (S.kaynak === 'wifi') yayinla(`${wifiKullanici}/feeds/komut`, k);
}
export async function hepsiniKapat() { await usbKapat(); wifiKapat(); }
