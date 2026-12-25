# 04. First picture on the car screen

> **In plain words:** share the phone's screen to the car the simple way. It will be slow, about 2 pictures a second. The point is to prove the whole chain works, including your finger.
>
> **You do:** look at the screen and tap. **Your AI does:** builds the viewer and starts it.
> **Prompts for this guide:** [prompts/04-first-picture.md](../prompts/04-first-picture.md)

## Steps
1. On the phone, install **droidVNC-NG** (free, no root) and give it its permissions. Set a password: the network is shared.
2. Build the car's viewer: [`apps/vnc-viewer`](../apps/vnc-viewer).
3. Put the password in `\DiskA3\dev\vnc.pw`, then start `VNCV.EXE <phone address>`.
4. Tap a CarPlay icon on the car screen.

Hold the top-left corner for 2 seconds to close the viewer.

## Why it's slow
Two limits, and fixing one doesn't help without the other:

| Limit | Measured |
|---|---|
| The car's Wi-Fi | About 200 KB/s at best |
| The car's processor | About 75 ms for each JPEG tile, and a picture has several |

Better JPEG code wasn't going to fix this. That's why the next guide uses a different chip.

## Done when
- [ ] You see CarPlay on the car screen
- [ ] A tap on the car screen opens an app

Next: [05. The hidden video chip](05-video-chip.md)
