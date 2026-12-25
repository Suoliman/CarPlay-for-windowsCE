// node make-keys.mjs  -> makes car-keys.txt with fresh random keys. Keep that file private.
import { writeFileSync } from 'node:fs';
import { keys, hex } from './src/crypt.js';
const rnd = () => hex(crypto.getRandomValues(new Uint8Array(32))), car = rnd(), token = rnd();
writeFileSync('car-keys.txt', `CAR_KEY=${car}\nBOX_ID=${(await keys(car)).box}\nMCP_TOKEN=${token}\n`, { flag: 'wx', mode: 0o600 });
console.log('Wrote car-keys.txt. Keep it private: whoever has it can control your car screen.');
