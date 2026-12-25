# 05. The hidden video chip

> **In plain words:** the car has a separate chip for playing movies from a USB stick. We send it live video from the phone instead. This is the step that turns 2 pictures a second into 28.
>
> **You do:** say what you see, because screenshots can't show it. **Your AI does:** studies the stock player, builds the viewer and the phone side.
> **Prompts for this guide:** [prompts/05-video-chip.md](../prompts/05-video-chip.md)

Technical details, with the exact calls: [`apps/h264-viewer`](../apps/h264-viewer).

## Step 1. Learn how the stock player does it
Nobody documents this chip. Your AI reads the stock player's files from your copy and works out which calls it makes. On the HG that gave the full list in one evening.

## Step 2. Test the chip on its own
Decode one picture and compare it with the same picture decoded on your computer. No screen changes yet. We started with a JPEG: 13-31 ms for a full screen.

## Step 3. Send live video from the phone
The chip is picky:
- **H.264 Constrained Baseline**, exactly 800x480
- A full picture (keyframe) every second or two
- No B-frames

Two ways to make that on the phone:

| Way | Notes |
|---|---|
| **scrcpy's server** | No change to DiPlay. Records the phone's screen. About 13 pictures a second on a calm map |
| **Inside your own DiPlay build** | Faster. Encodes the CarPlay picture directly, and takes your taps directly. This is what we use every day |

**Can't the iPhone's own video go straight to the car?** We tried. The iPhone sends the "High" kind of H.264, and the chip refused 430 of 430 pictures.

## Step 4. Put it on the screen without the processor
[`HV.EXE`](../apps/h264-viewer) is the simple version: the chip decodes in 22 ms, then the processor spends about 100 ms converting colours. Result: about 6 a second.

The fast version skips the processor. The chip writes straight into a hidden page of the screen's **video layer**, and the hardware flips to it. Two things cost us an evening each:
- **The picture was there but invisible.** The video layer sits *under* the normal windows. It shows only where the window is painted one exact shade of pink.
- **It flickered.** We drew on the page being shown. The fix is several pages, drawing on a hidden one.

## Step 5. Send taps directly
Touch through VNC is slow and sometimes stops. Sending taps straight into the CarPlay app brought the answer down to 12 ms.

## Step 6. Test the rear camera
Do the [rear camera test](00-safety-and-undo.md#the-rear-camera-rule) now. Our first fast version failed it.

## What we measured
| | |
|---|---|
| Pictures shown | Up to 28 a second. It follows the iPhone: a still screen sends fewer |
| Decode time | About 27 ms on average |
| Bad pictures | 0 |
| Tap answer | 12 ms |

## Done when
- [ ] CarPlay moves smoothly on the car screen
- [ ] Reverse shows the camera, three times out of three, with the viewer running
- [ ] CarPlay comes back by itself after reverse

Next: [06. One USB cable](06-usb-cable.md)
