// The 3D pictures for the README. The screens on them are real: story.cpp runs Snifr's code and saves what it draws.
import * as THREE from 'three';
import { RoomEnvironment } from 'three/addons/environments/RoomEnvironment.js';
import { RoundedBoxGeometry } from 'three/addons/geometries/RoundedBoxGeometry.js';

const BG = 0x0a0b0d, WIFI = 0xff9a2e, BLE = 0x5bb4ff, BONE = 0xf2efe6, DIM = 0xa09c92, RED = 0xff4b44, GREEN = 0x6cff7a;
const css = c => '#' + c.toString(16).padStart(6, '0');
const clamp = (v, a = 0, b = 1) => Math.min(b, Math.max(a, v)), ease = t => { t = clamp(t); return t * t * (3 - 2 * t); }, lerp = (a, b, t) => a + (b - a) * t;
const at = (deg, r, y = 0) => new THREE.Vector3(Math.sin(deg * Math.PI / 180) * r, y, -Math.cos(deg * Math.PI / 180) * r);  // 0 = away from the viewer, 90 = right

const renderer = new THREE.WebGLRenderer({ antialias: true, preserveDrawingBuffer: true });
renderer.setPixelRatio(devicePixelRatio); renderer.setSize(innerWidth, innerHeight);
renderer.shadowMap.enabled = true; renderer.shadowMap.type = THREE.PCFSoftShadowMap;
document.body.prepend(renderer.domElement);
const scene = new THREE.Scene(); scene.background = new THREE.Color(BG);
scene.environment = new THREE.PMREMGenerator(renderer).fromScene(new RoomEnvironment(), .04).texture; scene.environmentIntensity = .35;
let camera;

// ---- small helpers ----
const mats = {};
const mat = (color, rough = .6, metal = 0) => mats[[color, rough, metal]] ??= new THREE.MeshStandardMaterial({ color, roughness: rough, metalness: metal });
const glow = (color, opacity = 1) => new THREE.MeshBasicMaterial({ color, transparent: true, opacity, depthWrite: false, toneMapped: false, side: THREE.DoubleSide });
function mesh(geo, m, x = 0, y = 0, z = 0, shadow = true) { const o = new THREE.Mesh(geo, m); o.position.set(x, y, z); o.castShadow = o.receiveShadow = shadow; return o; }
const box = (w, h, d, m, x, y, z, r = .4) => mesh(new RoundedBoxGeometry(w, h, d, 3, Math.min(r, w / 2.01, h / 2.01, d / 2.01)), m, x, y, z);
const rod = (r1, r2, h, m, x, y, z, n = 32) => mesh(new THREE.CylinderGeometry(r2, r1, h, n), m, x, y, z);
const add = (parent, ...kids) => { parent.add(...kids); return parent; };

function light(target = [0, 0, 0], size = 260) {
  const key = new THREE.DirectionalLight(0xfff1dc, 2.6); key.position.set(target[0] - 180, target[1] + 320, target[2] + 240); key.target.position.set(...target);
  key.castShadow = true; key.shadow.mapSize.set(2048, 2048); key.shadow.radius = 5; key.shadow.bias = -.0005; key.shadow.normalBias = .6;
  Object.assign(key.shadow.camera, { left: -size, right: size, top: size, bottom: -size, near: 10, far: 1200 });
  const rim = new THREE.DirectionalLight(0x9fc4ff, 1.1); rim.position.set(target[0] + 260, target[1] + 160, target[2] - 260); rim.target.position.set(...target);
  scene.add(key, key.target, rim, rim.target);
}
function view(pos, look, fov = 24) { camera = new THREE.PerspectiveCamera(fov, innerWidth / innerHeight, 5, 6000); camera.position.set(...pos); camera.lookAt(...look); camera.updateMatrixWorld(); }

// The ground is a grid of holes, like the back board.
function ground(size = 700, step = 14, y = 0) {
  const c = document.createElement('canvas'); c.width = c.height = 64; const g = c.getContext('2d'); g.fillStyle = '#101215'; g.fillRect(0, 0, 64, 64); g.fillStyle = '#24272b'; g.beginPath(); g.arc(32, 32, 6, 0, 7); g.fill();
  const t = new THREE.CanvasTexture(c); t.colorSpace = THREE.SRGBColorSpace; t.wrapS = t.wrapT = THREE.RepeatWrapping; t.repeat.set(size * 2 / step, size * 2 / step); t.anisotropy = 16;
  const fade = document.createElement('canvas'); fade.width = fade.height = 256; const f = fade.getContext('2d'), r = f.createRadialGradient(128, 128, 20, 128, 128, 126); r.addColorStop(0, '#fff'); r.addColorStop(.55, '#999'); r.addColorStop(1, '#000'); f.fillStyle = r; f.fillRect(0, 0, 256, 256);
  const o = mesh(new THREE.PlaneGeometry(size * 2, size * 2), new THREE.MeshStandardMaterial({ map: t, alphaMap: new THREE.CanvasTexture(fade), transparent: true, roughness: .95 }), 0, y, 0); o.rotation.x = -Math.PI / 2; o.castShadow = false; o.renderOrder = -1; return o;
}

// Text on a flat sheet in the scene.
function sheet(w, h, scale, paint) {
  const c = document.createElement('canvas'); c.width = w * scale; c.height = h * scale; const g = c.getContext('2d'); g.scale(scale, scale);
  const t = new THREE.CanvasTexture(c); t.colorSpace = THREE.SRGBColorSpace; t.anisotropy = 16;
  const o = mesh(new THREE.PlaneGeometry(w, h), new THREE.MeshBasicMaterial({ map: t, transparent: true, toneMapped: false, depthWrite: false }), 0, 0, 0, false);
  o.paint = (...a) => { g.clearRect(0, 0, w, h); paint(g, ...a); t.needsUpdate = true; }; return o;
}
const font = (px, bold) => `${bold ? 700 : 500} ${px}px "JetBrains Mono", "DejaVu Sans Mono", monospace`;

// ---- the real screen ----
const stories = {};
async function story(name) {
  const [raw, js] = await Promise.all([fetch(`/data/${name}.raw`).then(r => r.arrayBuffer()), fetch(`/data/${name}.json`).then(r => r.json())]);
  return stories[name] = { px: new Uint16Array(raw), info: js };
}
function display() {
  const small = document.createElement('canvas'); small.width = 240; small.height = 320; const big = document.createElement('canvas'); big.width = 960; big.height = 1280;
  const s = small.getContext('2d'), b = big.getContext('2d'); b.imageSmoothingEnabled = false; const img = s.createImageData(240, 320);
  const t = new THREE.CanvasTexture(big); t.colorSpace = THREE.SRGBColorSpace; t.anisotropy = 16;
  const o = mesh(new THREE.PlaneGeometry(43.2, 57.6), new THREE.MeshBasicMaterial({ map: t, toneMapped: false }), 0, 0, 0, false);
  o.show = (st, n) => {
    const from = n * 76800; for (let i = 0; i < 76800; i++) { const p = st.px[from + i], r = p >> 11, g = p >> 5 & 63, l = p & 31; img.data[i * 4] = r << 3 | r >> 2; img.data[i * 4 + 1] = g << 2 | g >> 4; img.data[i * 4 + 2] = l << 3 | l >> 2; img.data[i * 4 + 3] = 255; }
    s.putImageData(img, 0, 0); b.drawImage(small, 0, 0, 960, 1280); t.needsUpdate = true;
  }; return o;
}

// ---- Snifr itself. Sizes in mm, from the 3D model. Front is towards +z ----
const GOLD = () => mat(0xd2a748, .3, .9), STEEL = () => mat(0xc4c8cb, .35, .9), BLACK = () => mat(0x1b1d20, .5);
function antenna(x) {
  const g = new THREE.Group(); g.position.set(x, 93.5, -8);
  return add(g, rod(3.2, 3.2, 20, GOLD(), 0, 0, 0), rod(4.6, 4.6, 2, GOLD(), 0, 1, 0, 6), rod(4.5, 4.5, 8, GOLD(), 0, 6.6, 0, 20), rod(5, 5, 16, mat(0x1f2124, .55), 0, 18.6, 0), rod(4.7, 3.8, 92, mat(0x1f2124, .55), 0, 72.6, 0), mesh(new THREE.SphereGeometry(3.8, 24, 12), mat(0x1f2124, .55), 0, 118.6, 0));
}
function mainBoard() {
  const g = new THREE.Group(), blue = mat(0x1d5fa8, .55), chip = mat(0x191b1e, .4);
  add(g, box(49.9, 69, 1.6, blue, 0, 36.5, .8), box(50.54, 73.06, 3.4, mat(0x15171a, .18), 0, 36.53, 3.3, 1.6));
  for (const [w, h, x, y] of [[7, 7, 14.5, 53.5], [7.5, 5, 14.5, 46.2], [6, 10, -4, 32.5], [6, 6.5, 3, 32.5], [13, 5, 0, 53], [5, 5, -10, 17], [3.5, 3.5, 1, 18]]) g.add(box(w, h, 1, chip, x, y, -.5, .2));
  for (const [w, h, x, y] of [[5, 15, 16.5, 18.5], [4.5, 6, -20.5, 16], [4.5, 10, -20.5, 32], [7, 4.5, 12, 4.6], [7, 4.5, -12, 4.6]]) g.add(box(w, h, 3.4, mat(0xefece2, .7), x, y, -1.7, .3));
  for (const y of [58.9, 51, 43]) g.add(box(3.2, 4.6, 1.4, STEEL(), 22.75, y, -.7, .3), box(1.5, 2.2, 1.1, BLACK(), 25.3, y, -.8, .3));
  g.add(box(8.9, 7.3, 3.2, STEEL(), 0, 4.8, -1.6, 1.4));
  const d = display(); d.position.set(0, 39.6, 5.06); g.add(d); g.display = d; return g;
}
function xiao() {  // lies in the x-y plane, parts towards +z
  const g = add(new THREE.Group(), box(17.8, 21, 1.2, mat(0x23262b, .55), 0, 0, .6, .5), box(12.6, 10.5, 1.7, STEEL(), 0, 2.6, 2.05, .5), box(8.9, 7.3, 3.2, STEEL(), 0, -8.4, 2.8, 1.4), rod(1.2, 1.2, 1.2, GOLD(), 6.4, 9, 1.8));
  g.children.at(-1).rotation.x = Math.PI / 2; for (let i = 0; i < 7; i++) for (const x of [-7.8, 7.8]) g.add(box(1.5, 1.6, .1, GOLD(), x, -7.62 + i * 2.54, 1.25, .04)); return g;
}
function snifr() {
  const g = new THREE.Group(), m = mainBoard(), alu = mat(0xb8bcc0, .35, .85), brass = mat(0xc9a44c, .3, .9); g.add(m); g.display = m.display;
  const holes = document.createElement('canvas'); holes.width = holes.height = 32; const h = holes.getContext('2d'); h.fillStyle = '#2f7d4a'; h.fillRect(0, 0, 32, 32); h.fillStyle = '#c79a4a'; h.beginPath(); h.arc(16, 16, 9, 0, 7); h.fill(); h.fillStyle = '#0c130e'; h.beginPath(); h.arc(16, 16, 5.5, 0, 7); h.fill();
  const t = new THREE.CanvasTexture(holes); t.colorSpace = THREE.SRGBColorSpace; t.wrapS = t.wrapT = THREE.RepeatWrapping; t.repeat.set(19, 35); t.anisotropy = 8;
  g.add(box(50, 90, 1.6, mat(0x2f7d4a, .7), 0, 46.5, -15.8, .5)); for (const [z, r] of [[-14.95, 0], [-16.65, Math.PI]]) { const p = mesh(new THREE.PlaneGeometry(48.3, 88.9), new THREE.MeshStandardMaterial({ map: t, roughness: .6 }), 0, 46.5, z); p.rotation.y = r; g.add(p); }
  g.add(box(50, 20, 1.5, alu, 0, 83.5, .75, .3), box(50, 1.5, 20, alu, 0, 92.75, -8.5, .3), antenna(-14), antenna(14));
  for (const x of [-20.7, 20.7]) { for (const [y, l] of [[6.7, 12], [67.2, 12], [80, 15]]) { const s = rod(2.5, 2.5, l, brass, x, y, -15 + l / 2, 6); s.rotation.x = Math.PI / 2; g.add(s); } const b = rod(2.4, 2, 1.6, STEEL(), x, 80, 2.3); b.rotation.x = Math.PI / 2; g.add(b); }
  g.add(box(21, 77, 15, BLACK(), -7.4, 47, -24.1, 1), rod(9.2, 9.2, 68, mat(0x3aa287, .45), -7.4, 46.6, -28.1));
  const x = xiao(); x.rotation.y = Math.PI; x.position.set(12.9, 40, -19.1); g.add(x);
  g.add(box(22, 1, 20, mat(0x1f3f8a, .5), -7.4, 88, -28.7), box(18, 3.9, 18, mat(0xc9b99a, .8), -7.4, 90.5, -28.7), box(13, .2, 13, STEEL(), -7.4, 92.5, -28.7, .05));
  const n = sheet(30, 10, 20, c => { c.font = 'italic ' + font(8.5, 1); c.fillStyle = '#15171a'; c.textAlign = 'center'; c.fillText('snifr', 15, 7.4); }); n.paint(); n.position.set(0, 83.4, 1.56); g.add(n);
  return g;
}

// ---- things that send signals ----
const SHELL = () => mat(0x3a3d42, .7), PALE = () => mat(0xcfcabd, .75);
const props = {
  router: c => { const g = add(new THREE.Group(), box(34, 7, 22, PALE(), 0, 5, 0, 2.5)); for (const x of [-13, 0, 13]) g.add(rod(1.3, 1.1, 24, SHELL(), x, 18, -9)); for (let i = 0; i < 4; i++) g.add(box(2, 1, .4, glow(c), -8 + i * 5, 5.5, 11.1, .1)); return g; },
  tv: c => add(new THREE.Group(), box(44, 26, 2.4, SHELL(), 0, 19, 0, 1), box(41, 23, .3, mat(0x20262e, .2), 0, 19, 1.3, .1), box(18, 1.5, 9, SHELL(), 0, .9, 0, .6), box(3, 6, 1.5, SHELL(), 0, 4, 0)),
  door: () => { const g = add(new THREE.Group(), box(40, 30, 18, PALE(), 0, 15, 0, 1), box(42, 2, 22, SHELL(), 0, 31, 0, .6)); for (const y of [6, 12, 18, 24]) g.add(box(28, 5, .8, mat(0x8a867b, .8), 0, y - 1, 9.2, .3)); return g; },
  cafe: () => { const g = add(new THREE.Group(), box(34, 32, 20, PALE(), 0, 16, 0, 1), box(9, 17, .8, mat(0x2f62a8, .6), -8, 9, 10.2, .3), box(13, 10, .8, mat(0x22262b, .2), 7, 13, 10.2, .3)); for (let i = 0; i < 6; i++) g.add(box(5.6, 1.2, 7, mat(i % 2 ? 0xcfcabd : 0x2f62a8, .8), -14 + i * 5.6, 23, 13, .3)); return g; },
  watch: () => { const g = add(new THREE.Group(), box(12, 4, 14, SHELL(), 0, 5, 0, 1.8), box(9.5, .5, 11.5, mat(0x11151a, .15), 0, 7.1, 0, .2)); for (const s of [-1, 1]) { const b = box(9, 1.6, 18, mat(0x596069, .85), 0, 3, s * 14.5, .7); b.rotation.x = s * .22; g.add(b); } return g; },
  earbuds: () => { const g = add(new THREE.Group(), box(20, 8, 15, PALE(), 0, 4, 0, 3.6)); for (const s of [-1, 1]) g.add(mesh(new THREE.SphereGeometry(3.4, 24, 16), PALE(), s * 7, 3.4, 15), box(2, 2, 8, PALE(), s * 7, 1.6, 19, .9)); return g; },
  keyboard: () => { const g = add(new THREE.Group(), box(46, 2.4, 17, SHELL(), 0, 1.4, 0, 1)); for (let r = 0; r < 4; r++) for (let i = 0; i < 12; i++) g.add(box(3, 1.2, 3, PALE(), -19.3 + i * 3.5, 3, -5.7 + r * 3.7, .4)); return g; },
  bike: () => { const l = rod(4, 5.2, 11, SHELL(), 0, 6, 0); l.rotation.x = Math.PI / 2; const f = mesh(new THREE.CircleGeometry(4.4, 32), mat(0xe9e4d4, .2), 0, 6, 5.6); return add(new THREE.Group(), l, f, box(5, 3, 7, BLACK(), 0, 1.4, -1)); },
  camera: () => { const g = add(new THREE.Group(), rod(1.6, 1.4, 92, SHELL(), 0, 46, 0)), head = add(new THREE.Group(), box(9, 9, 18, mat(0x2a2d31, .5), 0, 0, 5, 1.5)), lens = rod(2.8, 2.8, 1.2, mat(0x0c0e10, .1), 0, 0, 14.4), sun = box(26, 1, 18, mat(0x1a2536, .25, .3), 0, 95, -4, .3); lens.rotation.x = Math.PI / 2; head.add(lens); head.position.set(0, 80, 2); head.rotation.x = .25; sun.rotation.x = .5; return add(g, head, sun); },
};

// Rings that spread from a sender. phase runs 0 to 1 for each ring.
function waves(color, reach = 60, count = 3) {
  const g = new THREE.Group(); for (let i = 0; i < count; i++) g.add(mesh(new THREE.RingGeometry(.985, 1, 96), glow(color), 0, 0, 0, false));
  g.rotation.x = -Math.PI / 2;
  g.set = (t, strength = 1) => g.children.forEach((r, i) => { const p = (t + i / count) % 1, s = lerp(6, reach, p); r.geometry.dispose(); r.geometry = new THREE.RingGeometry(s - 1.1, s, 96); r.material.opacity = strength * (1 - p) ** .9; }); return g;
}
const orb = (color, r = 2.6) => { const o = mesh(new THREE.SphereGeometry(r, 20, 14), glow(color), 0, 0, 0, false), h = mesh(new THREE.SphereGeometry(r * 2.1, 20, 14), glow(color, .18), 0, 0, 0, false); o.add(h); return o; };
function line(points, color, opacity = .5, radius = .5) { return mesh(new THREE.TubeGeometry(new THREE.CatmullRomCurve3(points, false, 'catmullrom', .1), 80, radius, 6), glow(color, opacity), 0, 0, 0, false); }

// ---- labels on top of the picture ----
const labels = document.getElementById('labels'), svg = document.querySelector('svg');
function spot(v) { const p = v.clone().project(camera); return [(p.x + 1) / 2 * innerWidth, (1 - p.y) / 2 * innerHeight]; }
function label(html, x, y, o = {}) { const d = document.createElement('div'); d.innerHTML = html; labels.append(d); d.place = (x, y) => { d.style.left = x + 'px'; d.style.top = y + 'px'; }; d.style.transform = `translate(${o.x ?? 0}%, ${o.y ?? 0}%)`; if (o.color) d.style.color = css(o.color); if (o.size) d.style.fontSize = o.size + 'px'; if (o.align) d.style.textAlign = o.align; d.place(x, y); return d; }
function tag(text, v, color, o = {}) { const [x, y] = spot(v); return label(text, x + (o.dx ?? 0), y + (o.dy ?? 0), { x: -50, y: -100, color, size: 16, ...o }); }
function leader(v, x, y, color = DIM) { const [a, b] = spot(v), l = document.createElementNS('http://www.w3.org/2000/svg', 'path'); l.setAttribute('d', `M${a},${b}L${x},${y}`); l.setAttribute('stroke', css(color)); l.setAttribute('stroke-width', 1.2); l.setAttribute('fill', 'none'); l.setAttribute('opacity', .7); const c = document.createElementNS('http://www.w3.org/2000/svg', 'circle'); c.setAttribute('cx', a); c.setAttribute('cy', b); c.setAttribute('r', 3); c.setAttribute('fill', css(color)); svg.append(l, c); }

const FPS = 12;
const pictures = {
  // Snifr on a table with things around it.
  async hero() {
    const s = await story('views'); view([-185, 200, 610], [4, 90, 0], 24.5); light(); scene.add(ground());
    const d = snifr(); d.rotation.y = -.16; d.display.show(s, 0); scene.add(d);
    const list = [['router', 'Home', -112, 6, .5, WIFI], ['tv', 'Kitchen TV', -108, -150, .35, WIFI], ['cafe', 'Blue Door Cafe', 122, -170, -.3, WIFI], ['watch', 'Watch', 84, 70, -.5, BLE], ['earbuds', 'Earbuds', -66, 84, .5, BLE], ['keyboard', 'Keyboard', 138, -36, -.35, BLE]];
    list.forEach(([p, name, x, z, r, c], i) => { const g = props[p](c); g.position.set(x, 0, z); g.rotation.y = r; const w = waves(c, 74, 4); w.position.set(x, .6, z); w.set(.13 * i % 1, .8); scene.add(g, w); tag(name, new THREE.Vector3(x, p === 'router' ? 34 : p === 'tv' || p === 'cafe' ? 38 : 14, z), c, { size: 17, dy: -4 }); });
    return () => {};
  },
  // How a signal gets from the air to the screen, floor by floor.
  async signals() {
    const s = await story('arrive'), Y = [0, 92, 172, 232]; view([-150, 540, 790], [76, 156, 0], 29); light([0, 100, 0], 330);
    const plate = (y, w, d, c) => { const p = mesh(new RoundedBoxGeometry(w, 3, d, 3, 1.4), mat(c, .6), 0, y - 1.5, 0); scene.add(p); return p; };
    scene.add(ground(420)); plate(Y[1], 230, 120, 0x1a1d21); plate(Y[2], 230, 120, 0x1a1d21);
    // the senders on the ground, in the order story.cpp makes them heard
    const W = [-62, Y[1] + 4, 8], B = [70, Y[1] + 4, 8];
    const ev = [['router', 'Home', -138, 78, WIFI, -42], ['watch', 'Watch', 34, 96, BLE, -48], ['tv', 'Kitchen TV', -76, 92, WIFI, -66], ['earbuds', 'Earbuds', 78, 84, BLE, -53], ['door', 'Garage', -160, -18, WIFI, -55], ['bike', 'Bike light', 106, 30, BLE, -79], ['cafe', 'Blue Door Cafe', -92, 14, WIFI, -78], ['keyboard', 'Keyboard', 44, 24, BLE, -60], ['camera', 'flock? 9f:a2', -20, 104, WIFI, -70]]
      .map(([p, name, x, z, c, rssi], i) => { const g = props[p](c), w = waves(c, 34, 2), o = orb(c), up = orb(c); g.position.set(x, 0, z); g.scale.setScalar(p === 'camera' ? .72 : .86); g.rotation.y = -.45; w.position.set(x, .7, z); scene.add(g, w, o, up); const ant = c === WIFI ? W : B, t = [1, 1.6, 2.2, 2.8, 3.4, 4, 4.6, 5.2, 6.2][i]; return { name, c, rssi, w, o, up, t, path: new THREE.QuadraticBezierCurve3(new THREE.Vector3(x, 12, z), new THREE.Vector3(lerp(x, ant[0], .35), 62, lerp(z, ant[2], .35)), new THREE.Vector3(...ant)) }; });
    // floor 1: the two boards, lying flat, and the wire between them
    const m = mainBoard(); m.rotation.set(Math.PI / 2, 0, Math.PI / 2); m.position.set(-28, Y[1] + 2.5, 0); m.display.visible = false; m.scale.setScalar(.95); scene.add(m); const x = xiao(); x.rotation.x = -Math.PI / 2; x.scale.setScalar(1.5); x.position.set(70, Y[1] + .5, 8); scene.add(x);
    const wire = new THREE.CatmullRomCurve3([[57, 2, 16], [36, 5, 30], [8, 5, 30], [-21, 4, 11], [-29, 4, 9]].map(p => new THREE.Vector3(p[0], Y[1] + p[1], p[2]))); scene.add(mesh(new THREE.TubeGeometry(wire, 60, 1.1, 8), mat(0x3f7fc0, .5)));
    // floor 2: the shared list and the checks
    const list = sheet(150, 112, 10, (g, rows, scan) => {
      g.font = font(8.2, 1); g.fillStyle = css(BONE); g.fillText('one list', 5, 11); g.font = font(8); rows.forEach((r, i) => { const y = 23 + i * 9.8; g.globalAlpha = r.a; g.fillStyle = css(r.flag ? RED : r.c); g.fillText(r.name, 5 + (1 - r.a) * 8, y); g.fillStyle = css(r.c); g.fillText('='.repeat(Math.round((r.rssi + 98) / 7)), 82, y); g.fillText(String(r.rssi), 129, y); }); g.globalAlpha = 1;
    }); list.rotation.x = -Math.PI / 2; list.position.set(-38, Y[2] + .4, 0); scene.add(list);
    const checks = sheet(66, 112, 10, (g, hit) => { g.font = font(8.2, 1); g.fillStyle = css(BONE); g.fillText('checks', 3, 11); ['tracker?', 'attack?', 'Flock?'].forEach((n, i) => { const on = i === 2 && hit > 0; g.fillStyle = on ? css(RED) : '#3a3d42'; g.fillRect(3, 24 + i * 19, 6, 6); g.font = font(8, on); g.fillStyle = on ? css(RED) : css(DIM); g.fillText(n, 14, 30 + i * 19); }); if (hit > 0) { g.font = font(7, 1); g.fillStyle = css(RED); g.fillText('possible', 14, 78); g.fillText('match', 14, 87); } }); checks.rotation.x = -Math.PI / 2; checks.position.set(78, Y[2] + .4, 0); scene.add(checks);
    // the top: the real screen
    const top = add(new THREE.Group(), box(50.5, 73, 3.4, mat(0x15171a, .2), 0, 0, -1.8, 1.6)), scr = display(); scr.position.set(0, 3, .05); top.add(scr); top.scale.setScalar(2); top.position.set(-14, Y[3] + 62, -30); top.rotation.set(-.5, -.2, 0, 'YXZ'); scene.add(top);
    const X = 660; [[new THREE.Vector3(38, Y[3] + 62, -20), 205, 'The screen draws it', 'screens.cpp'], [new THREE.Vector3(115, Y[2], 20), 432, 'One list, strongest first,\nand checks for warnings', 'signals.cpp, trackers.cpp,\nframes.cpp'], [new THREE.Vector3(115, Y[1], 20), 588, 'Two boards listen,\njoined by one wire', 'wifi_ears.cpp, link.cpp,\nbt_board/main.cpp'], [new THREE.Vector3(112, 0, 84), 752, 'The air: Wi-Fi and\nBluetooth around you', 'made-up signals here']].forEach(([v, y, a, b]) => { leader(v, X - 8, y + 13); label(`${a}\n<small>${b}</small>`, X, y); });
    return f => {
      const t = f / FPS, end = ease((t - 8.6) / .35); scr.show(s, f);
      const rows = []; let hit = 0;
      ev.forEach((e, i) => {
        const air = clamp((t - (e.t - 1.15)) / .6), wireT = clamp((t - (e.t - .55)) / .22), rise = clamp((t - (e.t - .33)) / .33);
        e.w.set((t * .7 + i * .21) % 1, .75); e.o.visible = air > 0 && rise <= 0; if (e.o.visible) { if (air < 1) e.o.position.copy(e.path.getPoint(ease(air))); else if (e.c === BLE) e.o.position.copy(wire.getPoint(ease(wireT))); else e.o.position.set(...W); }
        e.up.visible = rise > 0 && rise < 1; const from = Y[1] + 6; e.up.position.set(-34, lerp(from, Y[2], ease(rise)), 14);
        const a = ease((t - e.t) / .25 + .4); if (t >= e.t - .06) rows.push({ ...e, a: a * (1 - end), flag: i === 8 }); if (i === 8 && t >= e.t) hit = 1 - end;
      });
      rows.sort((a, b) => b.rssi - a.rssi); list.paint(rows); checks.paint(hit > .5 ? 1 : 0);
    };
  },
  // The slow turn: your body blocks what is behind you, so each signal dips once.
  async turn() {
    const s = await story('turn'); view([40, 450, 560], [82, 14, 22], 25); light([0, 0, 0], 300); scene.add(ground(480));
    const me = new THREE.Group(), skin = mat(0xd8d2c4, .8), cloth = mat(0x8e8a80, .85), pants = mat(0x5a5c60, .9); scene.add(me);
    add(me, mesh(new THREE.CapsuleGeometry(11, 22, 8, 24), cloth, 0, 50, 0), mesh(new THREE.SphereGeometry(8.5, 28, 20), skin, 0, 80, 0)); me.children[0].scale.z = .72; for (const k of [-1, 1]) { me.add(mesh(new THREE.CapsuleGeometry(4.6, 30, 6, 16), pants, k * 5.4, 20, 0)); const arm = mesh(new THREE.CapsuleGeometry(3, 15, 6, 14), cloth, k * 9.5, 50, -9); arm.rotation.set(1.05, 0, k * .55); me.add(arm); }
    const mini = snifr(); mini.rotation.y = Math.PI; mini.scale.setScalar(.2); const hold = add(new THREE.Group(), mini); hold.position.set(0, 46, -17); me.add(hold); mini.display.show(s, 0); mini.rotation.y = 0;
    const R = 140, src = [['router', 'Home', 55, WIFI], ['watch', 'Watch', 205, BLE], ['door', 'Garage', 310, WIFI], ['earbuds', 'Earbuds', 130, BLE]].map(([p, name, a, c]) => { const g = props[p](c), v = at(a, R), w = waves(c, 30, 2); g.position.copy(v); g.lookAt(0, 0, 0); w.position.copy(v).setY(.7); scene.add(g, w); tag(name, v.clone().setY(p === 'router' || p === 'door' ? 38 : 14), c, { size: 18, dy: p === 'earbuds' ? -16 : -8 }); const dots = [...Array(6)].map(() => { const o = orb(c, 1.7); scene.add(o); return o; }); return { a, v, w, dots }; });
    // the blocked side
    const shape = new THREE.Shape(); shape.moveTo(0, 0); shape.lineTo(Math.cos(-Math.PI / 2 - .8) * (R - 24), Math.sin(-Math.PI / 2 - .8) * (R - 24)); shape.absarc(0, 0, R - 24, -Math.PI / 2 - .8, -Math.PI / 2 + .8, false); shape.closePath(); const wedge = mesh(new THREE.ShapeGeometry(shape, 40), glow(0xa09c92, .26), 0, 1.2, 0, false); wedge.rotation.x = -Math.PI / 2; const turner = add(new THREE.Group(), wedge); scene.add(turner);
    // one bar for each reading: higher is stronger
    const bars = [[0, 56, WIFI, -48], [1, 70, BLE, -54]].map(([k, r, c, base]) => s.info.slice(0, 96).map(q => { const h = 4 + (q.rssi[k] - base + 6) * 1.7, b = mesh(new THREE.BoxGeometry(r * .055, h, 2.4), new THREE.MeshStandardMaterial({ color: c, emissive: c, emissiveIntensity: .55, roughness: .6 }), 0, 0, 0); b.position.copy(at(q.heading, r, h / 2)); b.rotation.y = -q.heading * Math.PI / 180; b.castShadow = false; scene.add(b); return b; }));
    const arrows = [[55, 62, WIFI], [205, 78, BLE]].map(([a, r, c]) => { const g = new THREE.Group(), n = mesh(new THREE.ConeGeometry(6, 17, 4), glow(c), 0, 0, 0, false); n.rotation.x = -Math.PI / 2; g.add(n); g.position.copy(at(a, 98, 5)); g.rotation.y = -a * Math.PI / 180; scene.add(g); return g; });
    const big = snifr(); big.scale.setScalar(2.55); big.position.set(228, -14, 60); big.rotation.set(-.62, .0, 0); scene.add(big);
    const say = label('', 26, 24), note = label('', 26, 640 - 24, { y: -100 });
    return f => {
      const q = s.info[Math.min(f, s.info.length - 1)], done = f >= 96, h = done ? 360 : q.heading, n = done ? 96 : f + 1; big.display.show(s, f); me.rotation.y = turner.rotation.y = -h * Math.PI / 180; wedge.visible = !done;
      bars.forEach(set => set.forEach((b, i) => { b.visible = i < n; b.material.opacity = 1; })); arrows.forEach(a => { a.visible = done; a.scale.setScalar(1 + .12 * Math.sin(f * .8)); });
      src.forEach((e, i) => { const level = clamp((q.rssi[i] - [-48, -54, -62, -66][i] + 6) / 12); e.w.set((f / FPS * .7 + i * .3) % 1, .8); e.dots.forEach((d, k) => { const p = (f / FPS * .55 + k / 6 + i * .13) % 1; d.position.lerpVectors(e.v.clone().setY(12), at(h, 17, 46), p); const v = done ? 0 : Math.sin(p * Math.PI) * lerp(.06, 1, level); d.visible = v > .02; d.material.opacity = v; d.children[0].material.opacity = v * .2; d.scale.setScalar(lerp(.5, 1.25, level)); }); });
      say.innerHTML = done ? 'After one turn, each signal\ngets a rough side.' : 'Turn once, slowly. Your body\nblocks what is behind you.'; note.innerHTML = '<small>Taller bars: stronger while facing that way.\nMade-up signals, drawn by Snifr\'s own code (radar.cpp).</small>';
    };
  },
  // Two separate things in the Flock view: what is heard now, and what people have reported.
  async flock() {
    const s = await story('flock'); view([30, 345, 640], [66, 54, 0], 26); light([0, 0, 0], 320); scene.add(ground(480));
    const road = mesh(new THREE.PlaneGeometry(74, 900), new THREE.MeshStandardMaterial({ color: 0x1b1d20, roughness: .95 }), -168, .3, 0); road.rotation.set(-Math.PI / 2, 0, -.5); scene.add(road);
    for (let i = -6; i < 7; i++) { const d = mesh(new THREE.PlaneGeometry(2.4, 26), glow(DIM, .5), 0, 0, 0, false); d.rotation.set(-Math.PI / 2, 0, -.5); d.position.set(-168 + Math.sin(.5) * i * 60, .6, -Math.cos(.5) * i * 60); scene.add(d); }
    const cam = props.camera(); cam.scale.setScalar(1.25); cam.position.set(-104, 0, -34); cam.rotation.y = -1.1; scene.add(cam); const w = waves(WIFI, 190, 3); w.position.set(-104, 1, -34); scene.add(w);
    const big = snifr(); big.scale.setScalar(2.55); big.position.set(214, -14, 60); big.rotation.set(-.46, 0, 0); scene.add(big);
    // the saved list, as a small map with pins. Distances are squeezed to fit.
    const map = new THREE.Group(); map.position.set(6, 0, 62); map.scale.setScalar(.92); scene.add(map); const base = rod(66, 66, 3, mat(0x1d2024, .8), 0, 1.5, 0, 64); map.add(base); for (const r of [22, 43, 64]) { const k = mesh(new THREE.RingGeometry(r - .5, r, 96), glow(DIM, .5), 0, 3.3, 0, false); k.rotation.x = -Math.PI / 2; map.add(k); } map.add(mesh(new THREE.SphereGeometry(2.6, 20, 14), glow(BONE), 0, 5, 0, false));
    const pins = [[-23, 17], [-134, 29], [41, 38], [137, 51], [-37, 60]].map(([a, r]) => { const p = at(a, r), g = add(new THREE.Group(), rod(.7, .7, 15, PALE(), 0, 10, 0), mesh(new THREE.SphereGeometry(3.2, 20, 14), mat(0xf2efe6, .5), 0, 19, 0)); g.position.copy(p); map.add(g); return g; });
    const sats = [[34, 124, -190], [100, 150, -200]].map(p => { const g = add(new THREE.Group(), box(9, 9, 12, STEEL(), 0, 0, 0, 1)); for (const k of [-1, 1]) g.add(box(24, 1, 9, mat(0x1f3f8a, .3, .4), k * 18, 0, 0, .3)); g.position.set(...p); g.rotation.set(.5, .4, .2); scene.add(g); return g; });
    const gpsAt = new THREE.Vector3(168, 196, -10), beams = sats.map(g => [...Array(9)].map(() => { const o = orb(BONE, 1.3); scene.add(o); o.from = g.position; return o; }));
    const q = label('?', ...spot(new THREE.Vector3(-104, 138, -34)), { x: -50, y: -100, color: RED, size: 46 });
    const now = tag('heard now', new THREE.Vector3(-104, 0, -34), WIFI, { y: 0, dy: 18, size: 19 }); tag('reported by people', new THREE.Vector3(6, 0, 124), BONE, { y: 0, dy: 6, size: 19 }); tag('GPS', new THREE.Vector3(62, 104, -195), BONE, { size: 19 });
    label('A match is only ever "possible".\n<small>No match never means no camera.</small>', 26, 24); label('<small>Invented place and signals. Reports come from OpenStreetMap.</small>', 26, 640 - 24, { y: -100 });
    return f => {
      const p = f / FPS, hit = s.info.findIndex(e => e.hit), heard = f >= hit; big.display.show(s, f); w.set(p * .5 % 1, heard ? 1 : .55); q.style.opacity = now.style.opacity = heard ? 1 : 0;
      pins.forEach((g, i) => { const k = ease((f - 8 - i * 4) / 6); g.scale.setScalar(.85 + .3 * Math.sin(k * Math.PI)); g.children[1].material = k > 0 ? mat(0xf2efe6, .4) : mat(0x6f6b62, .7); });
      beams.forEach((set, j) => set.forEach((o, i) => { const k = (p * .35 + i / 9 + j * .06) % 1; o.position.lerpVectors(o.from, gpsAt, k); o.material.opacity = Math.sin(k * Math.PI) * .7; o.children[0].material.opacity = o.material.opacity * .2; }));
    };
  },
  // The five views, in the order the top button goes through them.
  async views() {
    const v = await story('views'), t = await story('turn'), k = await story('flock'); view([0, 84, 420], [0, 38, 0], 17.5); light([0, 20, 0], 260); scene.add(ground(420, 9));
    [[v, 0, 'both', BONE], [v, 1, 'Wi-Fi', WIFI], [v, 2, 'BT', BLE], [t, 118, 'radar', GREEN], [k, 60, 'flock', BONE]].forEach(([s, n, name, c], i) => { const a = (i - 2) * .235, m = mainBoard(); m.display.show(s, n); m.position.set(Math.sin(a) * 262, 0, 262 - Math.cos(a) * 262); m.position.z *= 1.2; m.rotation.y = -a * 1.1; scene.add(m); tag(name, m.position.clone().setY(78), c, { size: 24, dy: -4 }); });
    return () => {};
  },
};
window.ready = (async () => { await document.fonts.load('500 20px "JetBrains Mono"'); const draw = await pictures[new URLSearchParams(location.search).get('p')](); window.draw = f => { draw(f); renderer.render(scene, camera); }; window.draw(0); return true; })();
