// Karton maketin 3D ikizi. Ölçüler yapım planıyla aynı (mm / 100).
import * as THREE from 'three';
import { OrbitControls } from 'three/examples/jsm/controls/OrbitControls.js';

const T = 0.03, RAD = Math.PI / 180;
const azHareket = matchMedia('(prefers-reduced-motion: reduce)').matches;

export function evKur(tuval) {
  const cizici = new THREE.WebGLRenderer({ canvas: tuval, antialias: true, preserveDrawingBuffer: false });
  cizici.setPixelRatio(Math.min(devicePixelRatio, 2));
  cizici.shadowMap.enabled = true;
  cizici.shadowMap.type = THREE.PCFSoftShadowMap;
  cizici.toneMapping = THREE.NeutralToneMapping;
  cizici.toneMappingExposure = 1.08;
  const sahne = new THREE.Scene();
  const kamera = new THREE.PerspectiveCamera(34, 1, 0.1, 60);
  const kontrol = new OrbitControls(kamera, tuval);
  kontrol.enableDamping = true; kontrol.maxPolarAngle = 86 * RAD; kontrol.minDistance = 2; kontrol.maxDistance = 14;

  // ---- ışık
  const gok = new THREE.HemisphereLight(0xffffff, 0x8a8f80, 1.4); sahne.add(gok);
  const gunes = new THREE.DirectionalLight(0xfff3dc, 2.4);
  gunes.position.set(-4, 7, 5); gunes.castShadow = true;
  gunes.shadow.mapSize.set(2048, 2048);
  Object.assign(gunes.shadow.camera, { left: -4, right: 4, top: 4, bottom: -4, near: 1, far: 18 });
  gunes.shadow.bias = -0.0004; gunes.shadow.normalBias = 0.02;
  sahne.add(gunes);

  // ---- malzemeler
  const kartonDoku = kartonYap();
  const kenar = new THREE.MeshStandardMaterial({ color: 0xb88a56, map: kartonDoku, roughness: 1 });
  const mat = (renk, ek = {}) => new THREE.MeshStandardMaterial({ color: renk, roughness: .92, ...ek });
  const DUVAR = mat(0xf3ede2), ONDUVAR = mat(0xf3ede2, { transparent: true }), onKenar = kenar.clone(), BOLME = mat(0xcaa87d), CATI = mat(0xb9573f, { transparent: true }), KAPI = mat(0x1f7a80);
  const catiKenar = kenar.clone(); catiKenar.transparent = true; onKenar.transparent = true;

  const ekle = (geo, m, ust = sahne, golge = true) => { const o = new THREE.Mesh(geo, m); o.castShadow = golge; o.receiveShadow = true; ust.add(o); return o; };
  const kutu = (w, h, d, m, x, y, z, ust, golge) => { const o = ekle(new THREE.BoxGeometry(w, h, d), m, ust, golge); o.position.set(x, y, z); return o; };
  const sekil = (noktalar, delikler = []) => {
    const s = new THREE.Shape(noktalar.map(p => new THREE.Vector2(...p)));
    for (const d of delikler) {
      const h = new THREE.Path();
      if (d.r) h.absarc(d.x, d.y, d.r, 0, Math.PI * 2, true);
      else { h.moveTo(d[0], d[1]); h.lineTo(d[0], d[3]); h.lineTo(d[2], d[3]); h.lineTo(d[2], d[1]); h.closePath(); }
      s.holes.push(h);
    }
    return s;
  };
  const levha = (s, m, k = T, ust = sahne, ken = kenar) => ekle(new THREE.ExtrudeGeometry(s, { depth: k, bevelEnabled: false }), [m, ken], ust);

  // ---- masa ve bahçe
  const masa = ekle(new THREE.CircleGeometry(14, 64), new THREE.MeshStandardMaterial({ color: 0xcfd8d6, roughness: 1 }), sahne, false);
  masa.rotation.x = -Math.PI / 2; masa.position.y = -T - .002;
  const zemin = new THREE.Group(); sahne.add(zemin);
  const cim = mat(0x8fb07a);
  const z = ekle(new THREE.BoxGeometry(3.5, T, 3.5), [kenar, kenar, cim, kenar, kenar, kenar], zemin); z.position.set(0, -T / 2, .4);
  const yol = ekle(new THREE.PlaneGeometry(.84, .95), mat(0xd8d2c4), zemin, false); yol.rotation.x = -Math.PI / 2; yol.position.set(-.75, .003, 1.675);

  // ---- duvarlar
  const on = levha(sekil([[-1.5, 0], [-1.1, 0], [-1.1, 1.2], [-.4, 1.2], [-.4, 0], [1.5, 0], [1.5, 1.5], [0, 2.5], [-1.5, 1.5]],
    [[.15, .55, 1.15, 1.15], [-.125, 1.78, .125, 1.92], { x: -.25, y: 1, r: .026 }]), ONDUVAR, T, sahne, onKenar);
  on.position.z = 1.17;
  const arka = levha(sekil([[-1.5, 0], [-.25, 0], [-.25, .4], [.25, .4], [.25, 0], [1.5, 0], [1.5, 1.5], [0, 2.5], [-1.5, 1.5]],
    [66, 78, 90, 102].map(x => ({ x: x / 100, y: .8, r: .03 }))), DUVAR);
  arka.position.z = -1.2;
  const sol = levha(sekil([[-1.17, 0], [1.17, 0], [1.17, 1.5], [-1.17, 1.5]]), DUVAR); sol.rotation.y = Math.PI / 2; sol.position.x = -1.5;
  const sag = levha(sekil([[-1.17, 0], [1.17, 0], [1.17, 1.5], [-1.17, 1.5]], [[-.45, .83, .05, 1.33]]), DUVAR); sag.rotation.y = Math.PI / 2; sag.position.x = 1.47;
  const bolme = levha(sekil([[-1.17, 0], [1.47, 0], [1.47, 1.5], [-1.47, 1.5], [-1.47, .2], [-1.17, .2]],
    [{ x: -.2, y: 1, r: .12 }, { x: .95, y: 1.08, r: .1 }]), BOLME);
  bolme.position.z = -.2;

  // ---- pencereler, saçak
  const beyaz = mat(0xffffff), onBeyaz = mat(0xffffff, { transparent: true });
  const cer = levha(sekil([[.07, .47], [1.23, .47], [1.23, 1.23], [.07, 1.23]], [[.15, .55, .625, .825], [.675, .55, 1.15, .825], [.15, .875, .625, 1.15], [.675, .875, 1.15, 1.15]]), onBeyaz, .012, sahne, onBeyaz);
  cer.position.z = 1.2;
  const cam = ekle(new THREE.PlaneGeometry(1, .6), new THREE.MeshStandardMaterial({ color: 0xbfe0ea, transparent: true, opacity: .22, roughness: .1 }), sahne, false); cam.position.set(.65, .85, 1.168);
  const mut = levha(sekil([[-.53, .75], [.13, .75], [.13, 1.41], [-.53, 1.41]], [[-.45, .83, .05, 1.33]]), beyaz, .012, sahne, beyaz); mut.rotation.y = Math.PI / 2; mut.position.x = 1.5;
  const sacakMat = mat(0xb9573f);
  kutu(.94, .17, T, sacakMat, -.75, 1.345, 1.215);
  const sa = kutu(.94, T, .3, sacakMat, -.75, 1.245, 1.355); sa.rotation.x = 9 * RAD;

  // ---- çatı
  const cati = new THREE.Group(); sahne.add(cati);
  const catiS = [];
  for (const yon of [-1, 1]) {
    const e = Math.atan2(1, 1.5), boy = Math.hypot(1.65, 1.1);
    const g = ekle(new THREE.BoxGeometry(boy, T, 2.7), [catiKenar, catiKenar, CATI, CATI, catiKenar, catiKenar], cati);
    g.position.set(yon * .825, 2.5 - .55 + T * .62, 0); g.rotation.z = -yon * e; catiS.push(g);
  }

  // ---- kapı (menteşe solda, dışa açılır)
  const kapi = new THREE.Group(); kapi.position.set(-1.1, 0, 1.2); sahne.add(kapi);
  kutu(.685, 1.16, T, [kenar, kenar, kenar, kenar, KAPI, KAPI], .3475, .6, -T / 2, kapi);
  const sus = mat(0x3f9aa0);
  for (const y of [.32, .88]) { const p = ekle(new THREE.PlaneGeometry(.44, .38), sus, kapi, false); p.position.set(.3475, y, .002); }
  const kol = ekle(new THREE.SphereGeometry(.04, 20, 14), mat(0xe2b84a, { roughness: .35, metalness: .3 }), kapi); kol.position.set(.58, .6, .03);
  const plastik = mat(0xfafaf8, { roughness: .5 });
  const miknatis = kutu(.28, .14, .09, plastik.clone(), .49, 1.09, -.075, kapi);
  const reed = kutu(.28, .14, .09, plastik.clone(), -.61, 1.3, 1.125);

  const isaret = () => { const h = new THREE.Sprite(new THREE.SpriteMaterial({ map: haleYap(), transparent: true, depthWrite: false, depthTest: false })); h.renderOrder = 5; sahne.add(h); return h; };
  const kapiIsaret = isaret(); kapiIsaret.position.set(-.61, 1.3, 1.17);

  // ---- servo + çubuk + lastik
  const mavi = mat(0x2f62c9, { roughness: .5 });
  for (let i = 0; i < 5; i++) kutu(.36, .028, .24, kenar, -1.09, .015 + i * .03, 1.02);
  kutu(.228, .227, .122, mavi, -1.075, .2635, 1.02); kutu(.322, .025, .122, mavi, -1.075, .3215, 1.02);
  const mil = ekle(new THREE.CylinderGeometry(.059, .059, .05, 20), mavi); mil.position.set(-1.02, .395, 1.02);
  const servoKol = new THREE.Group(); servoKol.position.set(-1.02, .45, 1.02); sahne.add(servoKol);
  const cubuk = mat(0xe3c391);
  kutu(.5, .02, .1, cubuk, .25, 0, 0, servoKol);
  for (const x of [0, .5]) { const c = ekle(new THREE.CylinderGeometry(.05, .05, .02, 20), cubuk, servoKol); c.position.x = x; }
  const lastikGeo = new THREE.BufferGeometry().setAttribute('position', new THREE.BufferAttribute(new Float32Array(6), 3));
  sahne.add(new THREE.Line(lastikGeo, new THREE.LineBasicMaterial({ color: 0x8c4a3a })));

  // ---- PIR
  const pirKubbe = mat(0xf7f9fa, { roughness: .35, emissive: 0xffa51f, emissiveIntensity: 0 });
  const kb = ekle(new THREE.SphereGeometry(.115, 32, 20, 0, Math.PI * 2, 0, Math.PI / 2), pirKubbe); kb.rotation.x = Math.PI / 2; kb.position.set(-.2, 1, -.165);
  kutu(.32, .24, .016, mat(0x2e7d4f), -.2, 1, -.21);
  const koniMat = new THREE.MeshBasicMaterial({ color: 0xffb02e, transparent: true, opacity: 0, side: THREE.DoubleSide, depthWrite: false });
  const koni = new THREE.Mesh(new THREE.CylinderGeometry(.92, .08, 1.2, 40, 1, true), koniMat); koni.rotation.x = Math.PI / 2; koni.position.set(-.2, .93, .47); koni.scale.z = .78; sahne.add(koni);
  const halkalar = [0, 1, 2].map(() => { const h = new THREE.Mesh(new THREE.RingGeometry(.94, 1, 48), new THREE.MeshBasicMaterial({ color: 0xffb02e, transparent: true, opacity: 0, side: THREE.DoubleSide, depthWrite: false })); sahne.add(h); return h; });

  // ---- MQ-2 ve duman
  const mqMat = mat(0xc4c8cd, { roughness: .35, metalness: .55, emissive: 0xff3a1f, emissiveIntensity: 0 });
  const mq = ekle(new THREE.CylinderGeometry(.095, .095, .11, 32), mqMat); mq.rotation.x = Math.PI / 2; mq.position.set(.95, 1.08, -.145);
  kutu(.32, .2, .016, mat(0x2456a6), .95, 1.08, -.21);
  const mqIsik = new THREE.PointLight(0xff4a26, 0, 2.2); mqIsik.position.set(.95, 1.08, .1); sahne.add(mqIsik);
  const dumanDoku = dumanYap(), duman = [];
  for (let i = 0; i < 70; i++) {
    const m = new THREE.Sprite(new THREE.SpriteMaterial({ map: dumanDoku, transparent: true, opacity: 0, depthWrite: false }));
    m.userData = { f: i / 70, x: Math.random(), y: Math.random(), z: Math.random(), h: .6 + Math.random() * .7 }; sahne.add(m); duman.push(m);
  }

  // ---- LED
  const ledMat = new THREE.MeshStandardMaterial({ color: 0xffffff, roughness: .3, emissive: 0x35c08a, emissiveIntensity: 1 });
  const led = ekle(new THREE.SphereGeometry(.034, 20, 14), ledMat, sahne, false); led.position.set(-.25, 1, 1.215);
  const ledIsik = new THREE.PointLight(0x35c08a, 0, 2.6, 1.6); ledIsik.position.set(-.25, 1, 1.42); sahne.add(ledIsik);
  const hale = new THREE.Sprite(new THREE.SpriteMaterial({ map: haleYap(), transparent: true, depthWrite: false, })); hale.position.set(-.25, 1, 1.25); hale.scale.setScalar(.34); sahne.add(hale);

  // ---- OLED
  const ot = document.createElement('canvas'); ot.width = 512; ot.height = 256; const oc = ot.getContext('2d');
  const oDoku = new THREE.CanvasTexture(ot); oDoku.colorSpace = THREE.SRGBColorSpace; oDoku.anisotropy = 8;
  const oled = new THREE.Mesh(new THREE.PlaneGeometry(.25, .125), new THREE.MeshBasicMaterial({ map: oDoku, toneMapped: false })); oled.position.set(0, 1.85, 1.175); sahne.add(oled);
  kutu(.27, .27, .016, mat(0x1d3f8f), 0, 1.85, 1.155);

  // ---- devre
  const bb = mat(0xeef0ee, { roughness: .6 });
  for (const x of [-.2675, .2675]) { kutu(.46, .09, .82, bb, x, .045, -.69); kutu(.03, .004, .82, mat(0xc7ccca), x, .091, -.69, sahne, false); }
  kutu(.28, .016, .52, mat(0x20242b, { roughness: .5 }), 0, .185, -.64);
  kutu(.18, .032, .18, mat(0xc7cbd0, { metalness: .6, roughness: .35 }), 0, .21, -.52);
  const espIsik = ekle(new THREE.SphereGeometry(.014, 10, 8), new THREE.MeshStandardMaterial({ color: 0xff2a1a, emissive: 0xff2a1a, emissiveIntensity: 2 }), sahne, false); espIsik.position.set(-.08, .2, -.78);
  const buzzer = ekle(new THREE.CylinderGeometry(.06, .06, .09, 24), mat(0x23262b)); buzzer.position.set(.38, .135, -.62);
  const siren = [0, 1, 2].map(() => { const h = new THREE.Mesh(new THREE.RingGeometry(.96, 1, 48), new THREE.MeshBasicMaterial({ color: 0xff5a4a, transparent: true, opacity: 0, side: THREE.DoubleSide, depthWrite: false })); h.position.set(.38, .3, -.62); sahne.add(h); return h; });
  const tel = (renk, ...p) => ekle(new THREE.TubeGeometry(new THREE.CatmullRomCurve3(p.map(q => new THREE.Vector3(...q))), 40, .011, 6), mat(renk, { roughness: .6 }));
  tel(0xd2382e, [-.4, .1, -.5], [-.42, .55, -.42], [-.26, .85, -.32], [-.24, .9, -.22]);
  tel(0xf4f4f4, [-.1, .1, -.6], [-.16, .5, -.4], [-.2, .8, -.3], [-.2, .9, -.22]);
  tel(0x22262c, [-.46, .1, -.5], [-.4, .6, -.38], [-.2, .84, -.33], [-.16, .9, -.22]);
  tel(0x8a4fd1, [-.3, .1, -.95], [.3, .7, -.5], [.8, .8, -.35], [.92, 1, -.22]);
  tel(0xd2382e, [-.44, .1, -.9], [.3, .5, -.6], [.9, .65, -.4], [.98, 1, -.22]);
  tel(0xe5c02a, [.1, .1, -.95], [.2, 1.1, -.5], [.05, 1.72, -.15], [.03, 1.95, .7], [.03, 1.95, 1.1]);
  tel(0x3f9a4c, [.1, .1, -.85], [.26, 1.1, -.45], [.1, 1.7, -.1], [.07, 1.95, .7], [.07, 1.95, 1.1]);
  tel(0xe07b28, [-.15, .1, -.6], [-.9, .12, -.5], [-1.3, .06, -.1], [-1.36, .06, .8], [-1.2, .2, 1.02]);
  tel(0xeeeeee, [-.15, .1, -.75], [-.95, .2, -.6], [-1.34, .07, -.1], [-1.42, .4, .9], [-1.1, 1.28, 1.12], [-.75, 1.3, 1.12]);

  // ---- durum
  const RENK = { COZUK: 0x35c08a, KURULUYOR: 0xf2b33d, KURULU: 0x4f8ef7, ALARM: 0xf0483e };
  const ORTAM = {
    COZUK: { arka: 0xd3e2e4, masa: 0xc4d2d0, gok: 1.5, gunes: 2.5, gunesRenk: 0xfff3dc },
    KURULUYOR: { arka: 0xf1deba, masa: 0xe0cba6, gok: 1.35, gunes: 2.2, gunesRenk: 0xffdca8 },
    KURULU: { arka: 0x3c5578, masa: 0x4a648a, gok: .95, gunes: 1.35, gunesRenk: 0xc2d5ff },
    ALARM: { arka: 0x7a3a38, masa: 0x8a4a46, gok: 1.05, gunes: 1.5, gunesRenk: 0xffd0c4 }
  };
  sahne.background = new THREE.Color(ORTAM.COZUK.arka);
  sahne.fog = new THREE.Fog(ORTAM.COZUK.arka, 11, 24);
  let kapiAci = 0, servo = 0, catiMod = 'acik', catiY = 1.9, catiOp = 1, onOp = 1, gazYum = 0, harYum = 0, oledYazi = '';
  const bakislar = {
    genel: [[-3.5, 5.7, 6.4], [0, .72, .3]], kapi: [[-2.7, 2.0, 4.6], [-.7, .75, .9]],
    gaz: [[1.9, 4.6, 4.3], [.5, .95, .15]], hareket: [[-1.3, 5.6, 4.2], [-.2, .75, .3]], ust: [[0, 8.2, .9], [0, 0, .25]]
  };
  let bakis = null;
  const bak = (ad, aninda) => { const [k, h] = bakislar[ad]; bakis = { k: new THREE.Vector3(...k), h: new THREE.Vector3(...h) }; oranUygula(bakis); if (aninda) { kamera.position.copy(bakis.k); kontrol.target.copy(bakis.h); bakis = null; } };
  const oranUygula = b => { const o = kamera.aspect; if (o < 1.35) b.k.sub(b.h).multiplyScalar(Math.min(2, 1.35 / o)).add(b.h); };
  kontrol.addEventListener('start', () => { bakis = null; });

  // servo açısından kapı açısı: çubuğun ucu kapının iç yüzüne dayanır
  const kapiServodan = a => { const w = a * RAD, x = 8 + 50 * Math.sin(w), y = -18 + 50 * Math.cos(w), r = Math.hypot(x, y); return Math.max(0, (Math.atan2(y, x) + Math.asin(Math.min(1, 8 / r))) / RAD); };

  function oledCiz(s) {
    const alt = s.durum === 'KURULUYOR' ? `Kalan sure: ${s.kalan} sn` : `Kapi:${s.kapi ? 'ACIK' : 'KAPALI'} Gaz:${s.isiniyor ? 'isin.' : Math.round(s.gaz / 10) * 10}`;
    const ad = s.durum === 'ALARM' ? 'ALARM!' : s.durum, an = ad + alt;
    if (an === oledYazi) return; oledYazi = an;
    oc.fillStyle = '#05080d'; oc.fillRect(0, 0, 512, 256);
    oc.fillStyle = '#ffd83a'; oc.font = '600 40px Consolas, monospace'; oc.fillText('ALARMUCLUSU GUVENLIK', 18, 44); oc.fillRect(0, 58, 512, 4);
    oc.fillStyle = '#7fd2ff'; oc.font = '700 82px Consolas, monospace'; oc.fillText(ad, 16, 146);
    oc.font = '500 34px Consolas, monospace'; oc.fillText(alt, 18, 206);
    oDoku.needsUpdate = true;
  }

  const saat = new THREE.Clock(), rk = new THREE.Color(), v = new THREE.Vector3();
  function kare(s) {
    const dt = Math.min(.05, saat.getDelta()), t = performance.now() / 1000, yum = h => 1 - Math.exp(-dt * h);
    const o = ORTAM[s.durum] || ORTAM.COZUK, alarm = s.durum === 'ALARM';
    // en çok 1.5 Hz, yumuşak nabız
    const nabiz = azHareket ? .6 : .5 + .5 * Math.sin(t * Math.PI * 2 * 1.3);
    rk.setHex(o.arka); if (alarm) rk.lerp(new THREE.Color(0xb8433b), nabiz * .55);
    sahne.background.lerp(rk, yum(4)); sahne.fog.color.copy(sahne.background);
    masa.material.color.lerp(rk.setHex(o.masa), yum(4));
    gok.intensity += (o.gok - gok.intensity) * yum(3); gunes.intensity += (o.gunes - gunes.intensity) * yum(3); gunes.color.lerp(rk.setHex(o.gunesRenk), yum(3));

    // LED
    const lr = RENK[s.durum] || 0xffffff, yan = s.durum === 'KURULUYOR' || alarm ? .25 + .75 * nabiz : 1;
    ledMat.emissive.setHex(lr); ledMat.color.setHex(lr); ledMat.emissiveIntensity = 2.4 * yan; ledIsik.color.setHex(lr); ledIsik.intensity = .45 * yan; hale.material.color.setHex(lr); hale.material.opacity = .9 * yan;

    // servo ve kapı: kapı sensörü son sözü söyler
    servo += (s.servo - servo) * yum(14); servoKol.rotation.y = -(90 - servo) * RAD;
    const sk = kapiServodan(servo);
    const hedef = s.kapi ? Math.max(sk, sk > 12 ? sk : 48) : 0;
    kapiAci += (hedef - kapiAci) * yum(s.kapi && sk <= 12 ? 11 : 9); kapi.rotation.y = -kapiAci * RAD;
    v.set(.55, .25, -.03).applyAxisAngle(kapi.up, kapi.rotation.y).add(kapi.position);
    lastikGeo.attributes.position.setXYZ(0, v.x, v.y, v.z); lastikGeo.attributes.position.setXYZ(1, -.55, .25, -.17); lastikGeo.attributes.position.needsUpdate = true;
    const kr = s.kapi ? 0xf0483e : 0x35c08a;
    for (const m of [reed.material, miknatis.material]) { m.emissive.setHex(kr); m.emissiveIntensity = s.kapi ? .45 + .35 * nabiz : .18; }

    kapiIsaret.material.color.setHex(kr); kapiIsaret.material.opacity = s.kapi ? .55 + .4 * nabiz : .4; kapiIsaret.scale.setScalar(s.kapi ? .42 + .14 * nabiz : .26);

    // hareket
    harYum += ((s.hareket || (alarm && s.neden === 'HAREKET') ? 1 : 0) - harYum) * yum(6); pirKubbe.emissiveIntensity = harYum * 1.1; koniMat.opacity = .05 + harYum * .2;
    halkalar.forEach((h, i) => { const f = azHareket ? (i + 1) / 3 : (t * .7 + i / 3) % 1; h.position.set(-.2, 1 - f * .1, -.1 + f * 1.15); h.scale.setScalar(.1 + f * .8); h.material.opacity = harYum * (1 - f) * .9; });

    // gaz: eşiğe göre duman miktarı
    const esik = s.esik || 1400, taban = esik - 600; const gh = s.isiniyor ? 0 : THREE.MathUtils.clamp((s.gaz - taban) / 600, 0, 2);
    const gazAlarm = alarm && s.neden === 'GAZ'; gazYum += (Math.max(gh > .25 ? gh / 2 : 0, gazAlarm ? .8 : 0) - gazYum) * yum(2.2);
    mqMat.emissiveIntensity = gazYum * (.5 + .7 * nabiz); mqIsik.intensity = gazYum * 3.2 * (.6 + .4 * nabiz);
    for (const d of duman) { const u = d.userData, f = (u.f + t * .07 * u.h) % 1; // mutfak penceresinden girip odaya yayılır
      d.position.set(1.5 - f * (1.1 + u.x * 1.5), 1.02 + (u.y - .5) * .45 * (.4 + f) + f * .75, .2 + (u.z - .5) * (.4 + f * 1.3));
      d.scale.setScalar(.22 + f * .75); d.material.opacity = Math.min(1, gazYum * 1.5) * Math.sin(f * Math.PI) * .42; d.visible = d.material.opacity > .004; }

    // siren halkaları
    siren.forEach((h, i) => { const f = azHareket ? (i + 1) / 3 : (t * .8 + i / 3) % 1; h.scale.setScalar(.12 + f * .9); h.quaternion.copy(kamera.quaternion); h.material.opacity = alarm ? (1 - f) * .85 : 0; });

    // çatı
    const cy = catiMod === 'acik' ? 1.9 : 0, co = catiMod === 'saydam' ? .16 : catiMod === 'acik' ? 0 : 1;
    catiY += (cy - catiY) * yum(4); catiOp += (co - catiOp) * yum(5); cati.position.y = catiY; CATI.opacity = catiKenar.opacity = catiOp; cati.visible = catiOp > .02;
    onOp += ((catiMod === 'saydam' ? .2 : 1) - onOp) * yum(5); for (const m of [ONDUVAR, onKenar, onBeyaz]) { m.opacity = onOp; m.depthWrite = onOp > .9; }
    on.castShadow = onOp > .9;
    for (const g of catiS) g.castShadow = catiOp > .9; CATI.depthWrite = catiKenar.depthWrite = catiOp > .9;

    if (bakis) { kamera.position.lerp(bakis.k, yum(3)); kontrol.target.lerp(bakis.h, yum(3)); if (kamera.position.distanceTo(bakis.k) < .02) bakis = null; }
    kontrol.update(); oledCiz(s); cizici.render(sahne, kamera);
  }
  function boyut(w, h, solBosluk = 0, altBosluk = 0) {
    cizici.setSize(w, h, false);
    kamera.aspect = (w - solBosluk) / Math.max(1, h - altBosluk);
    kamera.setViewOffset(w - solBosluk, h - altBosluk, -solBosluk, 0, w, h); kamera.updateProjectionMatrix();
  }
  const YERLER = { kapi: new THREE.Vector3(-.61, 1.38, 1.17), hareket: new THREE.Vector3(-.2, 1.13, -.1), gaz: new THREE.Vector3(.95, 1.2, -.1), servo: new THREE.Vector3(-1.05, .5, 1.02) };
  const ekranda = (ad, w, h) => { v.copy(YERLER[ad]).project(kamera); return [(v.x + 1) / 2 * w, (1 - v.y) / 2 * h, v.z < 1]; };
  return { kare, boyut, bak, ekranda, cati: m => { catiMod = m; }, _: { kapiServodan, kapiAcisi: () => kapiAci } };
}

function kartonYap() { const c = document.createElement('canvas'); c.width = 64; c.height = 64; const x = c.getContext('2d'); x.fillStyle = '#fff'; x.fillRect(0, 0, 64, 64); x.strokeStyle = 'rgba(70,40,10,.35)'; for (let i = 0; i < 64; i += 8) { x.beginPath(); x.moveTo(i, 0); x.lineTo(i + 4, 64); x.stroke(); } const d = new THREE.CanvasTexture(c); d.wrapS = d.wrapT = THREE.RepeatWrapping; d.repeat.set(4, 4); return d; }
function dumanYap() { const c = document.createElement('canvas'); c.width = c.height = 128; const x = c.getContext('2d'), g = x.createRadialGradient(64, 64, 4, 64, 64, 62); g.addColorStop(0, 'rgba(228,222,214,.85)'); g.addColorStop(.5, 'rgba(188,180,172,.35)'); g.addColorStop(1, 'rgba(160,150,145,0)'); x.fillStyle = g; x.fillRect(0, 0, 128, 128); return new THREE.CanvasTexture(c); }
function haleYap() { const c = document.createElement('canvas'); c.width = c.height = 128; const x = c.getContext('2d'), g = x.createRadialGradient(64, 64, 0, 64, 64, 64); g.addColorStop(0, 'rgba(255,255,255,.9)'); g.addColorStop(.25, 'rgba(255,255,255,.35)'); g.addColorStop(1, 'rgba(255,255,255,0)'); x.fillStyle = g; x.fillRect(0, 0, 128, 128); return new THREE.CanvasTexture(c); }
