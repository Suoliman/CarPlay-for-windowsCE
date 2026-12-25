# 07. Internet and sound

> **In plain words:** the cable can carry more than the picture. It can also put the car online, and it can carry music.
>
> **You do:** listen, and choose which sound you prefer. **Your AI does:** the forwarder and the sound player.
> **Prompts for this guide:** [prompts/07-internet-and-sound.md](../prompts/07-internet-and-sound.md)

## Internet for the car
With the Wi-Fi adapter out, Claude can't reach the car. The phone can pass the car's messages on:

1. The car program sends its messages to `127.0.0.1:8081`.
2. The USB driver carries them to port `18080` on the phone.
3. A tiny forwarder on the phone sends them to your relay.

The forwarder is a few lines of Java, started over ADB each time the cable connects. It's needed because Android doesn't let ADB open connections to other computers. Ours isn't in the repo yet, but the prompt describes it.

The phone needs internet itself: a SIM card or a Wi-Fi network. **A phone with no SIM, acting as the CarPlay hotspot, has no internet to share.**

This gives internet only to programs that use the forwarder, not to all of Windows.

Let the car program try the cable first, then Wi-Fi, each time it checks in. Then swapping cables needs no restart.

## Sound: two ways

| | iPhone Bluetooth to the car | Over the cable |
|---|---|---|
| Set-up | None. Pair the iPhone with the car | A sound tap in your own DiPlay build, plus [`CPAUDIO.EXE`](../apps/cable-audio) |
| Delay | About 0.2 s (estimate) | About 0.4 to 0.9 s, because of the buffer that prevents skips |
| Calls and Siri | Calls work as usual | Not covered |
| Status on our car | **Used every day** | Tested: music played through the car's speakers |

Start with Bluetooth. If the car sits on the radio when CarPlay opens, your AI can look for the message that switches the source. On the HG it exists, and a small program now sends it.

**To try the cable:** first run [`WTONE.EXE`](../apps/cable-audio) (`WTONE.EXE t`). It plays three quiet beeps. On our car they're silent while the source is Bluetooth and audible on another media source, because Bluetooth takes a different path to the speakers.

## Done when
- [ ] Claude can reach the car with only the phone cable plugged in
- [ ] Music plays through the car's speakers
- [ ] A phone call works

Next: [08. Everyday use](08-everyday-use.md)
