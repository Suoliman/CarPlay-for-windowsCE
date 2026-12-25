# CarPlay on a Windows CE car screen

**Get CarPlay on an old factory car screen, without replacing it, and without knowing how to code. Then let Claude work on the car from your phone.**

A 2011 car screen running Windows CE can't do CarPlay. It has no Apple chip, about 40 MB of free memory and a processor too slow for video. But an old Android phone can receive CarPlay, and it turns out the car has a video chip that was only used for playing movies from USB sticks. This project joins the two: the phone receives CarPlay, sends the picture down a USB cable, and the car's own video chip shows it at up to 28 pictures a second, with touch.

It was built on a 2011 Hyundai HG (Grandeur / Azera) by someone who doesn't write code, working with Claude. This repo is written so you can do the same: follow the guides, and hand the technical parts to your AI.

![CarPlay on the factory screen](docs/images/carplay-on-car-screen.png)

*A screenshot from the car itself, taken during an early version.*

This is the second part of [Windows CE car mod](https://github.com/Suoliman/WindowsCE-car-mod), which covers getting into Windows CE, Wi-Fi, a new home screen, a music player and a map.

## How it works

```mermaid
flowchart LR
  iPhone -- "wireless CarPlay" --> Phone["Old Android phone<br/>(DiPlay)"]
  Phone -- "USB cable: picture, internet" --> Car["Car screen<br/>(Windows CE)"]
  Car -- "USB cable: your taps" --> Phone
  Claude["Claude on your phone"] <-- "cloud relay" --> Car
```

## From 2 to 28 pictures a second

| Step | What changed | Result on the car |
|---|---|---|
| 1. Screen sharing (VNC) | The phone sends still pictures over Wi-Fi | **About 2 per second.** The car's Wi-Fi tops out near 200 KB/s, and its processor needs about 75 ms per picture tile |
| 2. The hidden video chip | The phone sends H.264 video, and the car's video chip decodes it | **About 6 shown per second.** The chip needs only about 22 ms, but the processor still had to convert the colours |
| 3. Straight to the screen | The chip writes directly into the screen's video layer. The phone app sends its picture and takes taps directly | **Up to 28 per second**, 0 bad pictures, about 27 ms each. A tap gets its answer in 12 ms |
| 4. USB cable instead of Wi-Fi | The car talks to the phone over the cable | No Wi-Fi limit. Later the picture quality went from **1.2 to about 2.5 Mbit/s** |

## Will this work on my car?

You're a good fit if:
- [ ] Your factory screen runs **Windows CE** and you can [reach its desktop](https://github.com/Suoliman/WindowsCE-car-mod/blob/main/guides/01-get-into-windows-ce.md)
- [ ] It has a **USB port** that accepts USB sticks
- [ ] It can **play video files** from a USB stick (a good sign that it has a video chip)
- [ ] You have a **spare Android phone** (Android 7 or newer). A broken screen is fine, if USB debugging is already on
- [ ] You have an **iPhone** that supports CarPlay
- [ ] You're OK spending evenings in a parked car

No video chip? You can still get as far as step 1, a slow picture.

## Start here

1. **Read [00. Safety and undo](guides/00-safety-and-undo.md).**
2. **Open this repo with your AI.** An AI coding tool (Claude Code, Cursor, Codex...) reads [`AGENTS.md`](AGENTS.md) by itself. In a plain chat, paste the intro from [`prompts/`](prompts/README.md).
3. **Follow the guides in order.** Each one says what you do, what your AI does, and how you know it worked.

| # | Guide | What you get |
|---|---|---|
| 00 | [Safety and undo](guides/00-safety-and-undo.md) | Your way back, and the rear camera rule |
| 01 | [Check your car and phone](guides/01-check-your-car-and-phone.md) | A clear yes or no before you spend evenings on it |
| 02 | [Let Claude into the car](guides/02-let-claude-into-the-car.md) | Claude sees the screen, taps, sends files and starts programs, from your phone |
| 03 | [CarPlay on the old phone](guides/03-carplay-on-the-old-phone.md) | CarPlay running on the Android phone |
| 04 | [First picture](guides/04-first-picture.md) | CarPlay on the car screen. Slow, but it's there |
| 05 | [The hidden video chip](guides/05-video-chip.md) | **The big jump.** Smooth video |
| 06 | [One USB cable](guides/06-usb-cable.md) | Picture and touch over the cable, no Wi-Fi needed |
| 07 | [Internet and sound](guides/07-internet-and-sound.md) | The car online through the phone, and two ways to get sound |
| 08 | [Everyday use](guides/08-everyday-use.md) | It starts with the car and behaves |

Stuck on a word? See the [glossary](GLOSSARY.md). Something broke? [This prompt](prompts/99-something-broke.md).

## What's in the repo

| Folder | What's there |
|---|---|
| [`guides/`](guides) | Step-by-step guides, in order |
| [`prompts/`](prompts) | Prompts to paste into your AI for each guide |
| [`relay/`](relay) | The Cloudflare Worker that connects Claude to the car, with a pretend car for testing |
| [`apps/vnc-viewer`](apps/vnc-viewer) | First viewer: still pictures |
| [`apps/h264-viewer`](apps/h264-viewer) | Second viewer: the video chip, plus how to make it fast |
| [`apps/usb-link`](apps/usb-link) | The USB driver that lets the car talk to an Android phone |
| [`apps/cable-audio`](apps/cable-audio) | Sound over the cable |
| [`tools/`](tools) | Build the car programs without the Windows CE SDK |
| [`AGENTS.md`](AGENTS.md) | Rules and hard-won facts your AI reads automatically |

**Not here yet:** the car's own CarLink program, the final fast viewer, and the changes made to DiPlay. The guides describe each one closely enough for your AI to build it.

## What to expect

- **It's a hobby project on one car.** Other units will differ. The guides say what was tested and what is a guess.
- **Sound:** the iPhone's own Bluetooth to the car is the everyday choice. Music over the cable works too, but runs behind the picture.
- **Siri and calls** go through Bluetooth, not through the cable.
- **DiPlay isn't certified by Apple**, and an iOS update could stop it working. Read [its notes](https://github.com/shihabal3amri/DiPlay#readme) first. This repo contains no DiPlay code and no Apple or accessory keys.

## The reference setup

| | |
|---|---|
| Car | 2011 Hyundai HG (Grandeur / Azera) |
| Head unit | Mobis, Windows CE 6, TI OMAP2430 (ARM) with a DSP video chip, 800x480 touch screen |
| Phone in the car | Honor Play (2018), Android 9, broken screen |
| CarPlay app | [DiPlay](https://github.com/shihabal3amri/DiPlay) (GPL-3.0) |

## Disclaimer

This changes your car's head unit. You do it at your own risk. Keep backups, test while parked, and never work on the screen while driving. Not connected to Apple, Hyundai or DiPlay. CarPlay is a trademark of Apple Inc.
