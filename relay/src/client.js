// Sends jobs to the car through the mailbox and waits for the answers. One job at a time.
import { keys, seal, unseal, hex } from './crypt.js';
const te = new TextEncoder(), td = new TextDecoder();
const un64 = (s) => Uint8Array.from(atob(s), (c) => c.charCodeAt(0));
export class Car {
  constructor(base, K, f) { this.url = base + '/v1/' + K.box + '/phone'; this.K = K; this.f = f; this.after = 0; this.n = 0; this.ses = null; this.chain = Promise.resolve(); this.got = new Map(); }
  static async open(base, key, f) { return new Car(base, await keys(key), f); }
  async sync() { // read the mailbox: the car's status and new answers
    const r = await this.f(this.url + '?after=' + this.after); if (!r.ok) throw Error('Relay answered ' + r.status);
    const j = await r.json(); this.seen = j.seen_ms;
    const text = j.status && await unseal(this.K.car, un64(j.status));
    if (text) { const h = td.decode(text).split('\n')[0].split(' '); if (h[0] === 'CL1' && h[3] === 'idle') { if (this.ses !== h[1]) { this.ses = h[1]; this.n = 0; } this.n = Math.max(this.n, +h[2]); } }
    for (const x of j.results) {
      this.after = Math.max(this.after, x.n); const d = await unseal(this.K.car, un64(x.b)); if (!d) continue;
      const e1 = d.indexOf(10), e2 = d.indexOf(10, e1 + 1), h = td.decode(d.subarray(0, e1)).split(' ');
      if (h[3] === 'result' && h[1] === this.ses) this.got.set(+td.decode(d.subarray(e1 + 1, e2)), d.subarray(e2 + 1));
    }
    return { queued: j.queued, online: this.seen !== null && this.seen < 75000 && !!this.ses, seen: this.seen };
  }
  job(line, data, ms = 90000) { const p = this.chain.then(() => this.one(line, data, ms)); this.chain = p.catch(() => {}); return p; }
  async one(line, data, ms) {
    if (/[^\x20-\x7e]/.test(line)) throw Error('Only plain English letters work in names here');
    if (!(await this.sync()).online) throw Error('The car is not online');
    const n = ++this.n, ses = this.ses, head = te.encode(ses + ' ' + n + '\n' + line + '\n'), t = new Uint8Array(head.length + (data ? data.length : 0));
    t.set(head); if (data) t.set(data, head.length);
    const blob = await seal(this.K.cmd, t);
    const post = async () => { const r = await this.f(this.url, { method: 'POST', body: blob.slice() }); if (r.status !== 202) throw Error('Relay answered ' + r.status); };
    await post(); let again = Date.now() + 15000; const end = Date.now() + ms;
    while (Date.now() < end) {
      await new Promise((d) => setTimeout(d, 700)); let up; try { up = await this.sync(); } catch { continue; }
      if (Date.now() > again && up.queued === 0 && !this.got.has(n)) { again = Date.now() + 15000; await post(); } // the car runs a job number only once, so sending it again is safe
      if (this.ses !== ses) throw Error('The car restarted before it answered');
      if (this.got.has(n)) {
        const d = this.got.get(n); this.got.delete(n); let e = d.indexOf(10); if (e < 0) e = d.length;
        const l = td.decode(d.subarray(0, e)); if (!/^ok\b/.test(l)) throw Error(l.replace(/^err /, 'Car: '));
        return { line: l, data: d.subarray(Math.min(e + 1, d.length)) };
      }
    }
    throw Error('No answer from the car');
  }
  async ls(dir) {
    return td.decode((await this.job('ls ' + dir)).data).split('\n').filter(Boolean).map((l) => { const [k, size, date, name] = l.replace(/\r$/, '').split('\t'); return { dir: k !== 'F', size: +size, date, name }; });
  }
  async put(data, target) { // sent in pieces, then the car checks the SHA-256 of the whole file before it replaces anything
    const sum = hex(new Uint8Array(await crypto.subtle.digest('SHA-256', data))), name = 'up-' + sum.slice(0, 16); let off = 0;
    try { await this.job('rm ' + name); } catch (e) { if (!/cannot delete/.test(e.message)) throw e; }
    do { const part = data.subarray(off, off + 131072); await this.job(`chunk ${name} ${off}`, part); off += part.length; } while (off < data.length);
    await this.job(`commit ${name} ${sum} ${target}`);
  }
}
