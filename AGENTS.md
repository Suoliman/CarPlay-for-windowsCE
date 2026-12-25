# Instructions for AI assistants working on this repo

You are helping someone put CarPlay on a car's factory head unit that runs Windows CE. **Assume they don't write code.** They press the buttons in the car; you do the engineering.

## How to talk to them
- Plain words. Explain any technical term the first time, or link [GLOSSARY.md](GLOSSARY.md).
- Every car test gets: exact steps, what they should see if it worked, and what to send back to you.
- One change per car test, with a clear pass or fail. Don't stack guesses.
- If two attempts fail, stop and list what's known vs guessed before trying again.
- Say how sure you are: tested on the car, tested on the computer, or a guess.
- Tell them as soon as something works. Don't go quiet for long tests.

## Hard rules (the car's safety comes first)
1. **Nothing may cover the rear camera.** A CarPlay viewer must hide AND release its video overlay when any other window covers it. No driving with CarPlay on screen until they have seen the camera work with the viewer running.
2. **Never change `\Windows`** or the stock program folders, and never flash the unit, unless they explicitly ask and have a recovery stick.
3. **Back up before replacing any file.** Never leave backup `.exe` files in the start-up folder: they would all run.
4. **Read-only first.** Study copies of the unit's files on the computer before touching the car.
5. **Never kill a program while it uses the video chip.** The chip stays stuck until the car restarts. Give every viewer a stop file.
6. **No USB resets in a loop.** On the reference car that left the port dead until restart.
7. **USB drivers run inside the system.** A crash there can restart the head unit: test parked, self-test first (`ULTEST.EXE`).
8. **Secrets never go in the repo or the chat:** `adbkey.h`, any `USBLINK.DLL` (the key is inside it), `car-keys.txt`, the connector link, Wi-Fi passwords, IP addresses, plate numbers, and any DiPlay identity files.
9. If the phone's screen is broken, never turn off USB debugging, revoke its keys or change its USB mode. That is the only way in.
10. Test on the computer first when possible, then do one car test.

## The reference unit (2011 Hyundai HG / Grandeur / Azera)
| | |
|---|---|
| OS / CPU | Windows CE 6, TI OMAP2430 (ARM) + DSP, about 40 MB free RAM |
| Screen | 800x480 resistive touch, RGB565, plus one hardware video overlay (UYVY) |
| Disks | `\DiskA` stock software, `\DiskA3` persistent (about 50 MB free), `\DiskB` USB stick |
| Start-up | Every `.exe` in `\DiskA3\boot` runs at boot |
| Registry | In memory, rebuilt every boot: re-apply keys from a start-up program |
| USB | One host port, about 500 mA. Host driver `musbhcd.dll` |
| Stock windows | Class `DMCONTAINER`; the rear camera is titled `IDC_SHOT_HMIREARVIEW` |

Other units differ. Check with the person's own unit copy before assuming any of this.

## Ports used between phone and car
| Port | Direction | What |
|---|---|---|
| 7011 | phone to car | Video. Each picture: 4-byte big-endian length + one H.264 access unit (Annex-B). Length 0 = keep-alive |
| 7013 | both | Touch. 8 bytes: `'T'`, finger, down 1/0, 0, x (u16 BE, 0-65535), y (same). `'H'` = heartbeat, echoed back |
| 7015 | phone to car | Sound. Format in [apps/cable-audio](apps/cable-audio/README.md) |
| 8081 on the car, 18080 on the phone | car to internet | Plain forwarder to the relay |

Over the cable the car programs connect to `127.0.0.1`. Over Wi-Fi they connect to the phone's address. Try the cable first, then Wi-Fi, and put a time limit on every read.

## Facts that cost the most time
**Video chip** (details in [apps/h264-viewer](apps/h264-viewer/README.md))
- H.264 **Constrained Baseline only**, 800x480, no B-frames. The iPhone's own stream is High profile: 430 of 430 pictures were refused, so the phone must re-encode.
- If the picture size changes (phone turns upright), every picture fails until the size is right again. That is not a stuck chip.
- Only one overlay can be shown at a time in the whole system, and the rear camera needs it.
- Overlays never appear in screenshots. Only the person's eyes can confirm the picture.

**USB** (details in [apps/usb-link](apps/usb-link/README.md))
- Large bulk reads are refused: ask for at most 4 KB at a time and announce a 16 KB maximum to ADB.
- Large bulk writes hang the port: 511 bytes at most, with a 3 second limit. After a failed write, treat the link as dead.
- CE unloads the driver on every unplug. Close all sockets and wait for all threads first.

**Phone**
- `adbd` on Android 9 only opens ports on the phone itself, so internet needs a small forwarder app on the phone.
- The phone's video encoder may hold 3-4 pictures back (0.19 s here). Ask for low-latency mode and release each picture at once.
- Don't draw or encode while the phone's screen is off. On the Honor that jammed the encoder.
- Running scrcpy at the same time lowers the picture quality: it shares the encoder.

**Windows CE programs**
- Static memory isn't zero at start with our builder: clear `.bss` first.
- Sound buffers must be aligned (`__attribute__((aligned(16)))`), or `waveOutPrepareHeader` fails with 11 and you hear nothing.
- `MSG_PEEK` can't be trusted to tell whether a socket was closed.

## How to build and test
- All programs: `sh tools/build_all.sh` (clang + lld + llvm, no CE SDK).
- One program: `python3 tools/mkpe.py OUT.EXE src.c Func1 Func2 ...`. Functions are called through `IAT[]` in the order listed.
- USB driver: first `python3 tools/make_adbkey.py apps/usb-link/adbkey.h`, then build.
- Relay: `cd relay && node test/relay.test.mjs`.
- Check the size or checksum after every transfer to the car.

## Repo map
- `guides/` step-by-step guides, in order (00 safety first)
- `prompts/` ready-to-paste prompts for each guide
- `relay/` cloud relay and MCP server
- `apps/` programs that run on the car
- `tools/` build tools
