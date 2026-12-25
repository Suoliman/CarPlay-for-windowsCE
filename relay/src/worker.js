// CarLink relay: a Cloudflare Worker with one Durable Object used as a mailbox between Claude and the car.
//   POST /mcp/<MCP_TOKEN>      Claude's connector (MCP)
//   POST /v1/<BOX_ID>/car      the car: hands in its status or a result, gets the next job back (204 = nothing to do)
import { Mcp } from './mcp.js';
const LIMIT = { job: 280000, result: 1300000, jobs: 20, results: 20, bytes: 12000000, ttl: 600000 };
const b64 = (u) => { let s = ''; for (let i = 0; i < u.length; i += 32768) s += String.fromCharCode.apply(null, u.subarray(i, i + 32768)); return btoa(s); };
const no = (code, t) => new Response(t + '\n', { status: code, headers: { 'cache-control': 'no-store' } });
export class Mailbox { // in memory only: the relay sees sealed messages and stores nothing on disk
  constructor() { this.jobs = []; this.results = []; this.n = Date.now(); this.status = null; this.seen = 0; }
  tidy() {
    const old = Date.now() - LIMIT.ttl; let sum = 0; this.jobs = this.jobs.filter((j) => j.t > old);
    this.results = this.results.filter((r) => r.t > old).slice(-LIMIT.results).reverse().filter((r) => (sum += r.b.length) <= LIMIT.bytes).reverse();
  }
  async handle(req, side, url) {
    this.tidy(); const t = Date.now();
    if (req.method === 'POST') {
      const max = side === 'car' ? LIMIT.result : LIMIT.job; if (+(req.headers.get('content-length') || 0) > max) return no(413, 'too big');
      const b = new Uint8Array(await req.arrayBuffer()); if (b.length > max) return no(413, 'too big');
      if (b.length < 52 || b[0] !== 67 || b[1] !== 76 || b[2] !== 49 || b[3] !== 0) return no(400, 'not a CarLink message');
      if (side === 'phone') { if (this.jobs.length >= LIMIT.jobs) return no(429, 'too many jobs are waiting'); this.jobs.push({ t, b }); return no(202, 'queued'); }
      this.seen = t; if (req.headers.get('x-cl') === 'result') { this.results.push({ t, n: ++this.n, b }); this.tidy(); } else this.status = b;
      const j = this.jobs.shift(), h = { 'cache-control': 'no-store, no-transform', 'content-type': 'application/octet-stream' };
      return j ? new Response(j.b, { headers: { ...h, 'content-length': String(j.b.length) } }) : new Response(null, { status: 204, headers: h });
    }
    if (req.method === 'GET' && side === 'phone') {
      const after = +(url.searchParams.get('after') || 0);
      return Response.json({ seen_ms: this.seen ? t - this.seen : null, status: this.status && b64(this.status), queued: this.jobs.length, results: this.results.filter((r) => r.n > after).map((r) => ({ n: r.n, b: b64(r.b) })) });
    }
    return no(405, 'no');
  }
}
export class Box {
  constructor(state, env) { this.env = env; this.m = new Mailbox(); }
  fetch(req) {
    const url = new URL(req.url); if (url.pathname.startsWith('/v1/')) return this.m.handle(req, 'car', url);
    this.c ||= new Mcp(this.m, this.env.CAR_KEY, this.env.BOX_ID); return this.c.handle(req);
  }
}
const same = (a, b) => { let d = a.length ^ b.length; for (let i = 0; i < b.length; i++) d |= a.charCodeAt(i) ^ b.charCodeAt(i); return !d; };
export default {
  async fetch(req, env) {
    const url = new URL(req.url), p = url.pathname.split('/');
    const hexed = (v, n) => typeof v === 'string' && v.length === n && /^[0-9a-f]+$/.test(v);
    if (!hexed(env.BOX_ID, 32) || !hexed(env.CAR_KEY, 64) || !hexed(env.MCP_TOKEN, 64)) return no(500, 'secrets are not set');
    const car = p.length === 4 && p[1] === 'v1' && p[3] === 'car' && same(p[2], env.BOX_ID), claude = p.length === 3 && p[1] === 'mcp' && same(p[2], env.MCP_TOKEN);
    if (!car && !claude) return no(404, 'nothing here');
    if (claude && url.protocol !== 'https:') return no(403, 'https only'); // the car may use http: its messages are sealed
    return env.BOX.get(env.BOX.idFromName(env.BOX_ID)).fetch(req);
  }
};
