// A pretend car, so you can test the relay with no car. It is also the shortest description of what the real car agent does.
import { keys, seal, unseal } from '../src/crypt.js';
const te = new TextEncoder(), td = new TextDecoder(), join = (a, b) => { const o = new Uint8Array(a.length + b.length); o.set(a); o.set(b, a.length); return o; };
export class FakeCar {
  constructor(send, key) { this.send = send; this.key = key; this.ses = crypto.randomUUID().slice(0, 8); this.last = 0; this.files = new Map([['/DiskA3/dev/hello.txt', te.encode('hello from the car')]]); this.parts = new Map(); this.taps = []; this.ran = []; }
  async start() { this.K = await keys(this.key); this.on = true; this.loop = (async () => { let out = null; while (this.on) { out = await this.turn(out); if (!out) await new Promise((d) => setTimeout(d, 50)); } })(); }
  async stop() { this.on = false; await this.loop; }
  async turn(result) { // send status (or the last result), get the next job
    const head = `CL1 ${this.ses} ${this.last} ${result ? 'result' : 'idle'}\n`, body = result ? join(te.encode(head), result) : te.encode(head);
    const r = await this.send(`/v1/${this.K.box}/car`, await seal(this.K.car, body), result ? { 'x-cl': 'result' } : {});
    if (r.status !== 200) return null;
    const job = await unseal(this.K.cmd, new Uint8Array(await r.arrayBuffer())); if (!job) return null;
    const e1 = job.indexOf(10), e2 = job.indexOf(10, e1 + 1), [ses, n] = td.decode(job.subarray(0, e1)).split(' ');
    if (ses !== this.ses || +n <= this.last) return null; // old or repeated job: never run twice
    this.last = +n; let a; try { a = await this.run(td.decode(job.subarray(e1 + 1, e2)), job.subarray(e2 + 1)); } catch (e) { a = te.encode('err ' + e.message); }
    return join(te.encode(n + '\n'), typeof a === 'string' ? te.encode(a) : a);
  }
  async run(line, data) {
    const w = line.split(' ');
    switch (w[0]) {
      case 'shot': return join(te.encode('ok\n'), new Uint8Array([0x89, 0x50, 0x4e, 0x47]));
      case 'tap': this.taps.push([+w[1], +w[2]]); return 'ok';
      case 'ls': return 'ok\n' + [...this.files].filter(([p]) => p.startsWith(w[1] + '/')).map(([p, d]) => `F\t${d.length}\t2026-01-01\t${p.split('/').pop()}`).join('\n');
      case 'get': { const f = this.files.get(w[1]); if (!f) throw Error('no such file'); return join(te.encode(`ok ${f.length}\n`), f.subarray(+w[2], +w[2] + +w[3])); }
      case 'rm': if (!this.parts.delete(w[1])) throw Error('cannot delete'); return 'ok';
      case 'chunk': { const old = this.parts.get(w[1]) || new Uint8Array(0); if (old.length !== +w[2]) throw Error('wrong offset'); this.parts.set(w[1], join(old, data)); return 'ok'; }
      case 'commit': {
        const f = this.parts.get(w[1]), sum = [...new Uint8Array(await crypto.subtle.digest('SHA-256', f))].map((b) => b.toString(16).padStart(2, '0')).join('');
        if (sum !== w[2]) throw Error('checksum differs'); if (!/^\/DiskA3\/(home|dev|carlink)\//.test(w[3]) || w[3].includes('..')) throw Error('this folder is not allowed');
        if (this.files.has(w[3])) this.files.set(w[3] + '.bak', this.files.get(w[3])); this.files.set(w[3], f); this.parts.delete(w[1]); return 'ok';
      }
      case 'ps': return 'ok\nHGdmedia.exe'; case 'log': return 'ok\njoined'; case 'run': this.ran.push(line.slice(4)); return 'ok pid 42'; case 'stop': return 'ok';
    }
    throw Error('unknown job');
  }
}
