# VNC viewer (VNCV.EXE)

Shows any VNC server's screen on the car, with touch. The first version of CarPlay on the car, about 2 pictures a second.

```
VNCV.EXE <phone address> [port 5900] [JPEG quality 0-9, default 6]
```

- Password: first line of `\DiskA3\dev\vnc.pw`, 8 characters at most (a limit of VNC itself)
- Log: `\DiskA3\dev\vnc.log`
- Close: hold the top-left corner for 2 seconds

**Status:** ran on the reference car.

It draws in a normal window, so it doesn't take the video layer the rear camera needs. Still do the [rear camera test](../../guides/00-safety-and-undo.md#the-rear-camera-rule).

| File | What it is |
|---|---|
| `vncv.c` | The viewer |
| `tightdec.h` | Unpacks the "Tight" picture format, including a small JPEG decoder |
| `vncdes.h` | VNC's password check |

Build: `sh tools/build_all.sh` from the main folder.
