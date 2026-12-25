# 06. One USB cable

> **In plain words:** replace the car's slow Wi-Fi with a cable to the phone. Windows CE has no idea what an Android phone is, so we give it a driver that speaks ADB, the language computers use to control Android phones.
>
> **You do:** plug and unplug, and tap "Always allow" once. **Your AI does:** builds the driver with your own key.
> **Prompts for this guide:** [prompts/06-usb-cable.md](../prompts/06-usb-cable.md)

Technical details: [`apps/usb-link`](../apps/usb-link).

## Why the cable
- The car's Wi-Fi stops at about 200 KB/s. Our everyday picture now peaks near 290 KB/s.
- No dropouts from a weak signal.
- The phone charges a little.
- The phone needs no new app, only USB debugging.

## Steps
1. **Make your own key:** `python3 tools/make_adbkey.py apps/usb-link/adbkey.h`. Then build with `sh tools/build_all.sh`.
2. **Send** `USBLINK.DLL`, `REGLINK.EXE` and `ULTEST.EXE` to `\DiskA3\dev`.
3. **Self-test with no phone:** run `ULTEST.EXE`. `ultest.txt` should say `selftest 42 OK`. Then **stop ULTEST**, because it holds the ports the driver needs.
4. **Register the driver:** `REGLINK.EXE add`. It covers Huawei and Honor phones. For another brand, change the vendor number in `reglink.c`.
5. **Plug the phone in**, straight into the port. Tap **Always allow** on the phone (with `scrcpy` over Wi-Fi if its screen is broken).
6. **Read** `\DiskA3\dev\usblink.log`. You want `ADB: connected to`.
7. **Point the viewer at the cable:** address `127.0.0.1`.

If the car has one USB port, the Wi-Fi adapter must come out, so the car is offline until [guide 07](07-internet-and-sound.md). Have the viewer running or starting by itself before you swap.

The registry resets at every restart, so `REGLINK.EXE add` has to run at each start. Undo: `REGLINK.EXE del`.

## If it connects but freezes
We hit each of these. The driver already handles the first three:

| What you see | Cause |
|---|---|
| Touch works, video never starts | The car refuses big USB reads |
| Everything freezes after about a minute | A big USB write hangs the port |
| Works once, dead after replugging | Old connections left behind when Windows unloads the driver |
| Link drops after a fixed time | Another program resets the port, like a "Wi-Fi adapter watchdog" you added earlier. Teach it to leave the phone alone |
| A stock "USB error" page covers CarPlay | The car doesn't recognise the phone. Press another source button |

## Done when
- [ ] CarPlay picture and touch work with no Wi-Fi adapter in the car
- [ ] It survives unplugging and plugging back in
- [ ] It runs for 10 minutes without freezing

Next: [07. Internet and sound](07-internet-and-sound.md)
