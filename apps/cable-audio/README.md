# Sound over the cable

| Program | What it does |
|---|---|
| `WTONE.EXE` | `t` plays three quiet beeps, `i` lists the sound devices. Tells you whether your programs can reach the speakers |
| `CPAUDIO.EXE` | Plays the CarPlay sound the phone sends over the [USB link](../usb-link) |

**Status:** a test, not our everyday setup. With version 0.4, music from CarPlay was heard through the car's speakers over the cable. This source is 0.5, which adds smooth speed correction against skips. It ran on the car, but nobody has judged it by ear. For everyday use we keep the iPhone's Bluetooth.

- Stop: create `\DiskA3\dev\castop.txt` (delete it before the next start). Log: `\DiskA3\dev\cpaudio.log`
- On the reference car you only hear it when the car is on a media source other than Bluetooth
- It never changes the car's volume. Start with the volume low

## What the phone must send (port 7015)
Packets, all numbers little-endian:

| Bytes | Value |
|---|---|
| 0-3 | `AUD1` |
| 4-7 | Sample rate, always 44100 |
| 8-9 | Channels, always 2 |
| 10-11 | Bits, always 16 |
| 12-15 | Length of the sound data that follows, 16384 at most. 0 = still here, send at least one a second |

Then the sound: 16-bit PCM, left and right in turn. One listener at a time. Never let a slow car hold up CarPlay: if it can't keep up, drop sound.

While the car listens, mute the same sound on the phone, or you'll hear it twice.

## Lessons
- Sound buffers must start at an aligned address. Ours was odd once: `waveOutPrepareHeader` returned 11 and there was silence.
- The phone and the car never run at exactly the same speed. Stretch the sound slightly instead of cutting pieces out.
- Wi-Fi between the iPhone and the phone delivers in bursts. A short buffer skips, a long one adds delay.
