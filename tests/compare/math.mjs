// The engine's math, the native tool against the WebAssembly one, bit for bit: sin, cos,
// tan, asin, acos, atan2, hypot and round, N samples in all. They must agree: the math is
// openlibm's, built into both (cmake/Dependencies.cmake).
//   node tests/compare/math.mjs N [NATIVE] [WASM]
// NATIVE and WASM default to build/native-release/stomp and build/wasm-test/stomp.js. Each
// is run as `stomp dev math`, which reads (function, a, b) records of doubles and writes one
// double each.
import { spawnSync } from 'node:child_process';
import { dirname, resolve } from 'node:path';
import { fileURLToPath } from 'node:url';

const repo = resolve(dirname(fileURLToPath(import.meta.url)), '..', '..');
const N = +process.argv[2] || 800000;
const tools = [process.argv[3] || 'build/native-release/stomp', process.argv[4] || 'build/wasm-test/stomp.js'].map((p) => resolve(repo, p));

let seed = 12345;
const rnd = () => { seed = (seed * 1103515245 + 12345) % 2147483648; return seed / 2147483648; };
const bits = new BigUint64Array(1), dv = new Float64Array(bits.buffer);
const anyDouble = () => { bits[0] = (BigInt(Math.floor(rnd() * 2 ** 32)) << 32n) | BigInt(Math.floor(rnd() * 2 ** 32)); return dv[0]; };
const specials = [0, -0, Infinity, -Infinity, NaN, 5e-324, -5e-324, 1e-310, Math.PI / 2, -Math.PI / 2, Math.PI, 2 * Math.PI, 1, -1, 0.5, -0.5, 1.5, 2.5, -2.5, 0.49999999999999994, 4503599627370497, 1e300, -1e300];
const sample = (k) => {
  const r = rnd();
  if (k < specials.length * 3) return specials[k % specials.length];
  if (r < 0.3) return (rnd() * 2 - 1) * 10;                  // the everyday range
  if (r < 0.45) return (rnd() * 2 - 1) * 1e6;
  if (r < 0.55) return Math.round(rnd() * 64 - 32) * Math.PI / 4 + (rnd() - 0.5) * 1e-9;   // near multiples of pi/4
  if (r < 0.65) return (rnd() * 2 - 1) * 1e-8;
  if (r < 0.75) return Math.round((rnd() * 2 - 1) * 1e4) / 8; // halves and eighths, for round
  return anyDouble();
};
const NAMES = ['sin', 'cos', 'tan', 'asin', 'acos', 'atan2', 'hypot', 'round'];
const recs = new Float64Array(N * 3);
for (let i = 0; i < N; i++) {
  const fn = i % 8;
  let a = sample(Math.floor(i / 8));
  const b = sample(Math.floor(i / 8) + 7);
  if ((fn === 3 || fn === 4) && rnd() < 0.8) a = rnd() * 2 - 1;   // asin/acos: mostly in domain
  recs[i * 3] = fn; recs[i * 3 + 1] = a; recs[i * 3 + 2] = b;
}
const results = tools.map((tool) => {
  const [cmd, args] = tool.endsWith('.js') ? [process.execPath, [tool]] : [tool, []];
  const r = spawnSync(cmd, [...args, 'dev', 'math'], { input: Buffer.from(recs.buffer), maxBuffer: 1 << 30 });
  if (r.status !== 0) { console.error(`${tool}: ${String(r.stderr || r.error)}`); process.exit(2); }
  return new Float64Array(r.stdout.buffer, r.stdout.byteOffset, r.stdout.length / 8);
});
const [a, b] = results;
const same = (x, y) => Object.is(x, y) || (Number.isNaN(x) && Number.isNaN(y));
const bad = new Array(8).fill(0), shown = [];
for (let i = 0; i < N; i++) {
  if (same(a[i], b[i])) continue;
  bad[i % 8]++;
  if (shown.length < 6) shown.push(`${NAMES[i % 8]}(${recs[i * 3 + 1]}, ${recs[i * 3 + 2]}): ${a[i]} and ${b[i]}`);
}
console.log(`${tools.join(' against ')}: ${N} samples`);
console.log(NAMES.map((n, k) => `${n} ${bad[k]}`).join(' | '), `(differences, of ${N / 8} each)`);
for (const s of shown) console.log('  ' + s);
process.exit(bad.some((x) => x) ? 1 : 0);
