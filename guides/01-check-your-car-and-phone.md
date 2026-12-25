# 01. Check your car and phone

> **In plain words:** find out in one evening whether this can work for you, before you build anything.
>
> **You do:** copy files from the car, check the phone. **Your AI does:** reads the copy and gives you a yes or no.
> **Prompts for this guide:** [prompts/01-check-your-car-and-phone.md](../prompts/01-check-your-car-and-phone.md)

## Step 1. Get in, and get online
Do guides 00 to 03 of [Windows CE car mod](https://github.com/Suoliman/WindowsCE-car-mod#start-here) first. They get you into the Windows desktop, make a full copy of the unit, put the car on Wi-Fi and show how to send it a program. You need all four here.

## Step 2. Does the car have a video chip?
Give your AI the copy of the unit. It should look for:
- A video driver in `\Windows` (here `videodev.dll` and `dsp_bridge.dll`)
- The names of video formats inside those files, especially **H.264**
- The library the stock video player uses (here `LibMMCodec.dll`)
- `ddraw.dll`, which shows video on the screen

A quick sign without any of that: **the car plays video files from a USB stick**. A processor this slow can't do that alone.

On the HG, [`DSPINFO.EXE`](../apps/h264-viewer) then asked the chip for its version. It only reads.

## Step 3. Is the phone good enough?
| Need | Why |
|---|---|
| Android 7 or newer | DiPlay's minimum. Wireless on Android 7-9 is less tested: it works on our Android 9 phone |
| USB debugging can be switched on | This is how everything talks to the phone |
| 5 GHz Wi-Fi | CarPlay sound and picture stutter on 2.4 GHz |
| A battery that holds a charge | The car's USB port charges slowly |

**Broken screen?** Ours is fully dead. That works if USB debugging is **already on**, or if you can switch it on with a USB mouse and a display adapter. Then you control the phone from your computer with `scrcpy`. Remove the screen lock while you're in there: a locked phone can't start CarPlay after a restart.

If cracked glass makes ghost touches, your AI can block the touch panel over ADB.

## Done when
- [ ] You can send a program to the car and run it
- [ ] Your AI found an H.264 decoder in your copy of the unit, or told you plainly there isn't one
- [ ] `adb devices` on your computer shows the phone

Next: [02. Let Claude into the car](02-let-claude-into-the-car.md)
