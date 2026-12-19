// Runs the card's code without a browser and saves raw frames for
// tools/gen_images.py. You don't need to run this one yourself.
import { readFileSync, writeFileSync } from 'node:fs';
const [, , root, out] = process.argv;
const b64 = readFileSync(`${root}/simulator/card.js`, 'utf8').match(/"([^"]+)"/)[1];
const none = new Proxy({}, { get: () => () => 0 });
async function load(theme = 0) {
  const { instance } = await WebAssembly.instantiate(Buffer.from(b64, 'base64'), { wasi_snapshot_preview1: none });
  const s = instance.exports;
  if (s._initialize) s._initialize();
  s.begin(theme);
  return s;
}
const DT = 1 / 40;
const save = (s, name) => {
  s.draw();
  writeFileSync(`${out}/${name}.big`, Buffer.from(s.memory.buffer, s.bigPixels(), 120 * 140 * 4));
  writeFileSync(`${out}/${name}.small`, Buffer.from(s.memory.buffer, s.smallPixels(), 128 * 64));
};
// feel(t) gives [right, up, out] in g; presses = how often NEXT is pressed first
async function shot(name, seconds, feel, { theme = 0, presses = 1 } = {}) {
  const s = await load(theme);
  for (let i = 0; i < seconds / DT; i++) s.step(DT, ...feel(i * DT), i < presses ? 1 : 0);
  save(s, name);
  return s.mood();
}
const still = () => [0, 1, 0], walk = t => [.2 * Math.sin(t * 5.5), 1 + .15 * Math.sin(t * 11), 0];
const moods = {
  calm: await shot('screen-calm', 2, still),
  whee: await shot('screen-whee', 4.13, walk),
  dizzy: await shot('screen-dizzy', 3, t => t < 2 ? [3 * Math.sin(t * 25), 1, 0] : [0, 1, 0]),
  asleep: await shot('screen-asleep', 33, still, { theme: 0 }),
  floating: await shot('screen-floating', 3, () => [.02, .03, 1]),
  upsidedown: await shot('screen-upside-down', 4, () => [.05, -1, 0]),
};
console.log(JSON.stringify(moods));
for (let i = 0; i < 5; i++) await shot(`theme-${i}`, 2, still, { theme: i });
await shot('screen-photo', 2, still, { presses: 0 });
await shot('screen-qr', 2, still, { presses: 2 });
// the animation in the README: walking, a shake, then calming down
const s = await load(0);
let f = 0;
for (let i = 0; i < 40 * 11; i++) {
  const t = i * DT;
  const a = t < 5 ? walk(t) : t < 6.4 ? [2.6 * Math.sin(t * 24), 1 + Math.sin(t * 17), 0] : [0, 1, 0];
  s.step(DT, ...a, i === 0 ? 1 : 0);
  if (i % 3 === 0) save(s, `gif-${String(f++).padStart(3, '0')}`);
}
