import { buildSync } from 'esbuild'; import fs from 'fs';
const r = buildSync({ entryPoints: ['src/main.js'], bundle: true, minify: true, format: 'iife', target: 'chrome100', charset: 'utf8', write: false, legalComments: 'inline' });
const kod = r.outputFiles[0].text.replace(/<\/script/gi, '<\\/script');
const F = 'node_modules/@fontsource/barlow/files/barlow-', css = [];
for (const a of [500, 600, 700]) for (const [b, u] of [['latin', 'U+0000-00FF,U+2013-2026'], ['latin-ext', 'U+0100-024F']])
  css.push(`@font-face{font-family:Barlow;font-weight:${a};src:url(data:font/woff2;base64,${fs.readFileSync(`${F}${b}-${a}-normal.woff2`).toString('base64')}) format("woff2");unicode-range:${u}}`);
const h = fs.readFileSync('src/index.html', 'utf8').replace('/*FONT*/', () => css.join('\n')).replace('/*KOD*/', () => kod);
fs.writeFileSync('AlarmUclusu_Canli_3D.html', h); console.log((h.length / 1024 | 0) + ' KB');
