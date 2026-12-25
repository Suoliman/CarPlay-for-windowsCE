# 03. CarPlay on the old phone

> **In plain words:** first make CarPlay work on the Android phone alone, at home. The car comes later.
>
> **You do:** install the app, pair your iPhone. **Your AI does:** controls the phone over USB if its screen is broken.
> **Prompts for this guide:** [prompts/03-carplay-on-the-old-phone.md](../prompts/03-carplay-on-the-old-phone.md)

## Step 1. Install DiPlay
Get it from [its GitHub page](https://github.com/shihabal3amri/DiPlay). It was made for BYD cars and other devices are unsupported, so don't send its author problems about this setup.

Read its README before you start. It isn't certified by Apple, and it says openly that a future iOS version may stop it working.

## Step 2. Choose how the iPhone connects

| Way | Good | Bad |
|---|---|---|
| **Phone's own hotspot (Wi-Fi Direct)** | No extra device | Your iPhone leaves its other Wi-Fi |
| **Same Wi-Fi** (a small router in the car) | iPhone keeps its internet Wi-Fi | CarPlay dies when the router does |

We used both. The router's battery ran out once, and later the router broke, so the phone's own hotspot is the simpler choice. If you use a router, turn off its 2.4 GHz network: when the phone joined on 2.4 GHz it couldn't find the iPhone.

## Step 3. Make the picture fit
The car's screen is 800x480, wider than it is tall. The phone must send exactly that shape:
- Without changing DiPlay: set the phone's display to 800x480 landscape over ADB. Write down the old values so you can undo it (`adb shell wm size reset`, `adb shell wm density reset`).
- With your own DiPlay build: ask the iPhone for 800x480 directly. Setting the screen's physical width to 100 mm gives big, easy-to-hit icons.

The exit icon inside CarPlay (it says **BYD**) sends DiPlay to the phone's home screen, and the picture turns upright. Something must bring DiPlay back.

## Step 4. Let it run by itself
- DiPlay: switch on start at boot and auto-connect.
- Huawei and Honor phones block apps from starting themselves. In **App launch**, set DiPlay to manual and allow auto-launch and background activity.

## Done when
- [ ] CarPlay shows on the phone, and Maps and Music open
- [ ] It comes back by itself after a phone restart
- [ ] The phone's picture is 800x480 landscape

Next: [04. First picture](04-first-picture.md)
