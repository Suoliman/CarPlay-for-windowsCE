# H.264 viewer (HV.EXE) and the video chip

Shows live H.264 video on the car using the DSP, with touch through VNC. The simple version: easy to read and to change.

```
HV.EXE <phone address> 7011 f [VNC port 5900]
```

- `7011 f`: video where each picture starts with a 4-byte length (big-endian). Without `f` it takes a raw H.264 stream
- Touch goes to droidVNC-NG. HV can't log in with a password, so touch needs a server without one. Use that only on a private network
- Log: `\DiskA3\dev\hv.log`. Close: hold the top-left corner for 2 seconds. **Never kill it while it runs**

**Status:** version 0.1 ran on the reference car: 22 ms decode, about 6 pictures a second shown. This source is 0.2, with a faster colour conversion. It builds, but was never run on the car, because the overlay version below replaced it.

`DSPINFO.EXE <log file>` asks the chip for its version and changes nothing. Run it first.

## Calling the chip
On this unit (Windows CE 6, TI OMAP2430) the stock driver is `videodev.dll`. Open `VID1:` with `CreateFileW`, then use `DeviceIoControl`. This was worked out by reading the stock player's code. **Check every number against your own unit.**

| Code | What |
|---|---|
| `0x220800` / `0x220804` | Get / free a shared memory buffer: {address, physical address, size}, 12 bytes. Input data must be in one |
| `0x220808` | Start the video decoder |
| `0x22080C` | Decode one picture |
| `0x220810` | Stop the decoder |
| `0x220854` | Chip version, 24 bytes |
| `0x220884`, `0x220838`, `0x22083C`, `0x220868` | Images (JPEG): query, start, decode, stop |

The command block is 556 bytes:

| Offset | Value |
|---|---|
| `0x00` | Type: 6 = H.264, 1 = MPEG-4, 8 = MPEG-2, 10 = JPEG |
| `0x08`, `0x0C` | Width, height in |
| `0x14`, `0x18` | Width, height out |
| `0x1C` | Bytes per row out (width x 2) |
| `0x20`, `0x28` | Input address, input length |
| `0x2C` | Output address |
| `0x78`, `0x7C` | 128, 128 |

- One complete picture per call. Put the stream headers (SPS and PPS) in front of each keyframe. Add 64 zero bytes at the end.
- The output is UYVY 4:2:2, not RGB.
- Only Constrained Baseline works. High profile returns `0x80004001`.
- Killing a program mid-decode leaves the chip stuck (`0x80004005` on start) until the car restarts.

## The fast version: straight into the overlay
This is what reaches 28 pictures a second. Our final viewer isn't in the repo yet, but this is the recipe:

1. Paint the window in the **key colour**, `COLORREF 0xC600FF` on this unit. The video layer sits under the windows and shows only there.
2. With DirectDraw, create an 800x480 UYVY **overlay with 2 back buffers**. Get the hidden one with `EnumAttachedSurfaces`.
3. For each picture: `Lock` the hidden buffer, use its address as the decoder's output address (`0x2C`), decode, `Unlock`, `Flip`. No copy, no colour conversion.
4. Show it with `UpdateOverlay` (flag `0x400`), hide it with `0x20`.
5. If another picture is already waiting, decode this one but don't show it.

**Give the overlay back.** Only one can be shown at a time in the whole system, and the rear camera needs it. Our viewer checks every 10 ms whether another window covers it. If so, it hides the overlay at once and releases it. That took 4-68 ms in our tests. It comes back 0.6 s after its window is on top again.

Offsets in the CE 6 DirectDraw tables, if you call them without headers: `CreateSurface` 0x14, `GetCaps` 0x24, `SetCooperativeLevel` 0x44. On a surface: `EnumAttachedSurfaces` 0x14, `Flip` 0x1C, `Lock` 0x4C, `Unlock` 0x68, `UpdateOverlay` 0x6C.

## The phone side
Serve port 7011 on the phone: Constrained Baseline, level 3.1, 800x480, 1.2 to 2.5 Mbit/s, a keyframe every 1-2 seconds.

- **With stock DiPlay:** use scrcpy's server to record the screen, and wrap each picture in the 4-byte length.
- **In your own DiPlay build:** `AndroidMediaSink.setMirrorSurface` gives you the CarPlay picture. Feed it to a `MediaCodec` encoder. Send taps to `CarPlayController.sendTouch`. DiPlay is GPL-3.0, so if you share your build, share its source under the same licence. Its [build guide](https://github.com/shihabal3amri/DiPlay/blob/main/docs/BUILD.md) explains the authentication files a build needs. This repo has none and can't help with them.
- When the car connects, send a keyframe first, even if the iPhone's screen is still. Otherwise the car waits for a picture that never comes.
