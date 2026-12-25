# CarLink relay

A Cloudflare Worker that is two things at once: a mailbox the car checks, and an MCP server that gives Claude the tools.

| Tool | What it does |
|---|---|
| `car_status` | Is the car online? |
| `car_screen`, `car_tap` | See the screen, tap it |
| `car_list_files`, `car_read_file`, `car_write_file` | Files |
| `car_run`, `car_stop`, `car_processes` | Programs |
| `car_log` | The car's Wi-Fi log |

This is a trimmed version of the relay used on the reference car, without its phone web page and big-file links. It passes its test with the pretend car. **This exact version has not been run against a real car.**

## Test on your computer
Needs Node.js 20 or newer.
```
node test/relay.test.mjs
```

## Put it online
Needs a free Cloudflare account.
```
node make-keys.mjs                         # writes car-keys.txt. Keep it private
cp wrangler.example.toml wrangler.toml
npx wrangler login
npx wrangler deploy
npx wrangler secret put CAR_KEY            # paste each value from car-keys.txt
npx wrangler secret put BOX_ID
npx wrangler secret put MCP_TOKEN
```
Your private connector link is `https://<address wrangler printed>/mcp/<MCP_TOKEN>`. Add it in Claude under [Connectors](https://claude.ai/customize/connectors) > Add > Add custom connector.

If a key leaks, delete `car-keys.txt`, make new keys, and set all three secrets again. The car needs the new `CAR_KEY` too.

## What the car program must do
Everything here is also working code in [`test/fake-car.mjs`](test/fake-car.mjs) and [`src/crypt.js`](src/crypt.js).

**Keys.** From the 32-byte `CAR_KEY`: `HMAC-SHA256(CAR_KEY, label)` with the labels `enc:car`, `mac:car` (car to relay), `enc:cmd`, `mac:cmd` (relay to car). `BOX_ID` is the first 16 bytes of the label `box`, as hex.

**Sealed message.** `"CL1\0"` + 16 random bytes (nonce) + encrypted text + 32-byte signature.
- Message key = `HMAC(enc key, nonce)`. Encrypt with ChaCha20, counter 0, nonce zero.
- Signature = `HMAC(mac key, everything before it)`. Check it **before** decrypting. Drop anything that doesn't match.

**Loop.** `POST http://<relay>/v1/<BOX_ID>/car` every few seconds. The body is a sealed message:
- Nothing to report: `CL1 <session> <last job number> idle\n`
- A result, with the header `x-cl: result`: `CL1 <session> <last job number> result\n<job number>\n<answer>`

`<session>` is random and new at every start. The reply is `204` (nothing to do) or `200` with a sealed job: `<session> <job number>\n<command>\n<data>`. **Ignore a job with another session or a number you already ran.**

The relay counts the car as offline after 75 seconds of silence.

**Commands.** The answer starts with `ok` or `err <reason>`, then a newline, then data.

| Command | Answer |
|---|---|
| `shot` | `ok`, then a PNG |
| `tap X Y` | `ok` |
| `ls DIR` | `ok`, then lines of `F` or `D`, size, date, name, separated by tabs |
| `get PATH OFFSET LENGTH` | `ok <file size>`, then the bytes |
| `rm NAME` | Deletes an unfinished upload. `err cannot delete` if there is none |
| `chunk NAME OFFSET` + data | Adds a piece to an upload |
| `commit NAME SHA256 PATH` | Checks the whole file, keeps the old one as `.bak`, moves the new one in |
| `ps`, `log` | `ok`, then text |
| `run PATH ARGS`, `stop PID` | `ok` and the pid |

**The folder rules live in the car program**, not in the relay. Refuse `..`, `\Windows` and the start-up folder there.

Don't half-close the connection after sending (`shutdown`): Cloudflare then drops the request.
