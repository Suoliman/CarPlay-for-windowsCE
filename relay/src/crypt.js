// Sealed messages between Claude's side and the car. The car talks plain HTTP (Windows CE 6 is too old for today's TLS),
// so every message is encrypted (ChaCha20) and signed (HMAC-SHA-256) with keys made from one 32-byte car key.
// Layout: "CL1\0" | nonce 16 | encrypted text | HMAC 32
const te = new TextEncoder();
export const hmac = async (k, ...parts) => {
  const d = new Uint8Array(parts.reduce((a, p) => a + p.length, 0)); let o = 0;
  for (const p of parts) { d.set(p, o); o += p.length; }
  const key = await crypto.subtle.importKey('raw', k, { name: 'HMAC', hash: 'SHA-256' }, false, ['sign']);
  return new Uint8Array(await crypto.subtle.sign('HMAC', key, d));
};
export function chacha(key, d) { // 32-byte key, counter from 0, nonce 0 (the key itself is new for every message)
  const s = new Uint32Array(16), x = new Uint32Array(16), v = new DataView(key.buffer, key.byteOffset);
  s.set([0x61707865, 0x3320646e, 0x79622d32, 0x6b206574]);
  for (let i = 0; i < 8; i++) s[4 + i] = v.getUint32(4 * i, true);
  const r = (z, n) => (z << n) | (z >>> (32 - n));
  const q = (a, b, c, e) => { x[a] += x[b]; x[e] = r(x[e] ^ x[a], 16); x[c] += x[e]; x[b] = r(x[b] ^ x[c], 12); x[a] += x[b]; x[e] = r(x[e] ^ x[a], 8); x[c] += x[e]; x[b] = r(x[b] ^ x[c], 7); };
  for (let p = 0; p < d.length; p += 64) {
    x.set(s);
    for (let i = 0; i < 10; i++) { q(0, 4, 8, 12); q(1, 5, 9, 13); q(2, 6, 10, 14); q(3, 7, 11, 15); q(0, 5, 10, 15); q(1, 6, 11, 12); q(2, 7, 8, 13); q(3, 4, 9, 14); }
    for (let j = 0; j < 64 && p + j < d.length; j++) d[p + j] ^= ((x[j >> 2] + s[j >> 2]) >>> (8 * (j & 3))) & 255;
    s[12]++;
  }
  return d;
}
export const hex = (u) => [...u].map((b) => b.toString(16).padStart(2, '0')).join('');
const unhex = (h) => { if (!/^([0-9a-f]{2})+$/i.test(h)) throw Error('bad hex'); return Uint8Array.from(h.match(/../g), (x) => parseInt(x, 16)); };
export async function keys(hexKey) {
  const k = unhex(hexKey.trim()); if (k.length !== 32) throw Error('the key must be 64 hex digits');
  const f = (s) => hmac(k, te.encode(s));
  return { car: { enc: await f('enc:car'), mac: await f('mac:car') }, cmd: { enc: await f('enc:cmd'), mac: await f('mac:cmd') }, box: hex((await f('box')).subarray(0, 16)) };
}
export async function seal(dir, text) {
  const nonce = crypto.getRandomValues(new Uint8Array(16)), n = text.length, b = new Uint8Array(n + 52);
  b.set([67, 76, 49, 0]); b.set(nonce, 4); b.set(chacha(await hmac(dir.enc, nonce), text.slice()), 20);
  b.set(await hmac(dir.mac, b.subarray(0, 20 + n)), 20 + n); return b;
}
export async function unseal(dir, b) { // null = not ours or changed on the way
  const n = b.length - 52; if (n < 0 || b[0] !== 67 || b[1] !== 76 || b[2] !== 49 || b[3] !== 0) return null;
  const t = await hmac(dir.mac, b.subarray(0, 20 + n)); let d = 0;
  for (let i = 0; i < 32; i++) d |= t[i] ^ b[20 + n + i];
  return d ? null : chacha(await hmac(dir.enc, b.subarray(4, 20)), b.slice(20, 20 + n));
}
