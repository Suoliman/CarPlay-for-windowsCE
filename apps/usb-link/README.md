# USB link (USBLINK.DLL)

A Windows CE USB driver that speaks ADB. It makes the car act like a computer running `adb forward`, so car programs reach the phone at `127.0.0.1`. The phone needs no app, only USB debugging.

| On the car | On the phone | Used for |
|---|---|---|
| 7011 | 7011 | Video |
| 7013 | 7013 | Touch |
| 7015 | 7015 | Sound |
| 8081 | 18080 | Internet forwarder |

**Status:** used every day on the reference car with an Honor Play (Android 9).

## Build
```
pip install cryptography
python3 tools/make_adbkey.py apps/usb-link/adbkey.h     # your own key, once
sh tools/build_all.sh                                    # results in build/
```
> **Never share the DLL you built.** Your private key is inside it. Anyone with it can log in to your phone.

## Files
| File | What it is |
|---|---|
| `usblink.c` | The driver |
| `rsa.h` | The ADB login signature. Takes no library |
| `reglink.c` | `REGLINK.EXE add` / `del`: tells Windows to use the driver. The vendor number is in decimal: 4817 = `0x12D1` (Huawei and Honor), 6353 = `0x18D1` (Google). Change it for your phone |
| `ultest.c` | `ULTEST.EXE`: loads the driver as a normal program and checks it. **Stop it afterwards**, it holds the ports |

## Commands on the phone
- `\DiskA3\dev\honorcmd.txt`: shell commands that run on the phone each time the cable connects, one per line. Output in `honorout.txt`. Use it to start the CarPlay app or the forwarder.
- `\DiskA3\dev\honornow.txt`: write this file while the cable is in, and its lines run at once. Output in `honornow.out`.

Anything that can write these files controls the phone. Keep that in mind if you also connect Claude.

With no `honorcmd.txt`, the driver tries to open the app named in `PHONE_APP` at the top of `usblink.c`. Change it to yours.

## Lessons inside the code
- Announce a 16 KB maximum to ADB, and read at most 4 KB at a time. Bigger reads are refused by this unit's USB driver.
- Write at most 511 bytes at a time, with a 3 second limit. A 4095-byte write hung the port and froze everything.
- After one failed write, give up on the link and wait for a replug.
- Never reuse a stream number quickly. A late "close" for an old stream can hit the new one.
- Windows unloads the driver on every unplug. Close sockets and wait for threads, or the next plug-in finds its ports taken.
- Don't reset the device to fix a failed login. That looped, and the port needed a car restart.
- Wait 1.5 seconds after the phone attaches before saying hello.
- To replace the driver file, unplug the phone first. A loaded driver can't be renamed.

The driver creates an empty `\DiskB` folder while the phone is attached. That tells our own USB watchdog program to leave the port alone. It's harmless without that program, but if your unit mounts USB sticks there, remove those lines.
