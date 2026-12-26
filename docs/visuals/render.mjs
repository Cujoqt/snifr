// Draws the README's 3D pictures. Needs Node, Playwright with Chromium, three.js, ffmpeg and a C++ compiler.
//   node docs/visuals/render.mjs all          (or one name: hero, signals, turn, flock, views)
import { createServer } from 'node:http';
import { execFileSync } from 'node:child_process';
import { mkdirSync, readFileSync, readdirSync, rmSync } from 'node:fs';
import { dirname, extname, join, resolve } from 'node:path';
import { createRequire } from 'node:module';
import { fileURLToPath } from 'node:url';

const here = dirname(fileURLToPath(import.meta.url)), root = resolve(here, '../..'), work = join(root, 'build/visuals'), data = join(work, 'data');
const require = createRequire(join(process.env.NODE_MODULES_FROM ?? root, 'x.js')), three = resolve(dirname(require.resolve('three')), '..');
let playwright; try { playwright = require('playwright'); } catch { playwright = createRequire(import.meta.url)('playwright'); }
const SHOTS = { hero: { w: 1200, h: 800, scale: 2 }, views: { w: 1200, h: 460, scale: 2 }, signals: { w: 1000, h: 900, frames: 108 }, turn: { w: 1000, h: 640, frames: 144 }, flock: { w: 1000, h: 640, frames: 84 } };

mkdirSync(data, { recursive: true });
const core = join(root, 'lib/snifr_core/src');
const names = process.argv[2] === 'all' || !process.argv[2] ? Object.keys(SHOTS) : [process.argv[2]], only = process.argv[3]?.split(',').map(Number);
if (!process.env.KEEP_STORY) { execFileSync('g++', ['-std=c++17', '-O2', '-I' + core, join(here, 'story.cpp'), ...readdirSync(core).filter(f => f.endsWith('.cpp')).map(f => join(core, f)), '-o', join(work, 'story')]); execFileSync(join(work, 'story'), [data]); }

const types = { '.js': 'text/javascript', '.html': 'text/html', '.json': 'application/json' };
const server = createServer((q, r) => { const p = new URL(q.url, 'http://x').pathname, f = p.startsWith('/three/') ? join(three, p.slice(6)) : p.startsWith('/data/') ? join(data, p.slice(5)) : join(here, p === '/' ? 'index.html' : p); try { r.setHeader('content-type', types[extname(f)] ?? 'application/octet-stream'); r.end(readFileSync(f)); } catch { r.statusCode = 404; r.end(); } }).listen(0);
const url = `http://127.0.0.1:${server.address().port}/`, browser = await playwright.chromium.launch({ args: ['--use-angle=swiftshader', '--enable-unsafe-swiftshader', '--ignore-gpu-blocklist'] });
for (const name of names) {
  const { w, h, scale = 1, frames } = SHOTS[name], dir = join(work, name); rmSync(dir, { recursive: true, force: true }); mkdirSync(dir, { recursive: true });
  const todo = only ?? (frames ? [...Array(frames).keys()] : [0]), pages = await Promise.all([...Array(Math.min(2, todo.length))].map(async () => { const p = await browser.newPage({ viewport: { width: w, height: h }, deviceScaleFactor: scale }); p.on('pageerror', e => console.error(e.message)); p.on('console', m => m.type() === 'error' && console.error(m.text())); await p.goto(`${url}?p=${name}`); await p.evaluate(() => window.ready); return p; }));
  await Promise.all(pages.map(async (p, k) => { for (let i = k; i < todo.length; i += pages.length) { await p.evaluate(f => window.draw(f), todo[i]); await p.screenshot({ path: join(dir, String(todo[i]).padStart(4, '0') + '.png') }); } await p.close(); }));
  if (only) continue;
  const out = join(root, 'docs', name + (frames ? '.gif' : '.png'));
  if (!frames) execFileSync('cp', [join(dir, '0000.png'), out]);
  else execFileSync('ffmpeg', ['-v', 'error', '-y', '-framerate', '12', '-i', join(dir, '%04d.png'), '-filter_complex', 'split[a][b];[a]palettegen=max_colors=200:stats_mode=full[p];[b][p]paletteuse=dither=bayer:bayer_scale=4:diff_mode=rectangle', out]);
  console.log(out);
}
await browser.close(); server.close();
