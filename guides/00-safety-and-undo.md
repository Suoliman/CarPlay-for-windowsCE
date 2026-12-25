# 00. Safety and undo (read this first)

> **In plain words:** nothing here replaces the car's own software, and a restart undoes most of it. The one serious risk is hiding the rear camera. Read this page before you change anything.

## The rear camera rule
The screen can show only **one** video layer at a time. The rear camera uses it, and so does fast CarPlay. In an early version, CarPlay was on screen when the car went into reverse, and the camera picture was **black**.

So:
1. The CarPlay program must step aside the moment another window covers it, and give the video layer back.
2. **Test it parked, with the viewer running: put it in reverse three times** and look for the camera picture each time.
3. Until all three pass, don't drive with CarPlay on the screen.
4. Test again after every change to the viewer.

## Your ways back

| If this happens | Do this |
|---|---|
| A program froze the screen | Press the **reset pinhole**, or switch the car fully off until the screen goes dark |
| Video is black after stopping a viewer | The video chip is stuck. Restart the car |
| The USB port stopped answering | Restart the car |
| A program you added starts at boot and misbehaves | Delete it from the start-up folder (`\DiskA3\boot` on this car) |
| CarPlay stopped but the car is fine | Restart the CarPlay app on the phone. Then turn the iPhone's Wi-Fi off and on |
| The car software itself is broken | Use the **recovery stick**, see [the first project's safety page](https://github.com/Suoliman/WindowsCE-car-mod/blob/main/guides/00-safety-and-undo.md) |

## Rules
1. **Back up before every change**, but never leave a backup `.exe` in the start-up folder. Everything in there runs.
2. **Stop viewers with their stop file**, not by killing them.
3. **Test the USB driver parked.** It runs deep inside the system, and a crash can restart the screen.
4. **One change at a time.**
5. **Never work on the screen while driving.**

## Keep these private
You will make a few keys. Anyone who has them can get into your phone or your car screen.

| Keep private | Why |
|---|---|
| `adbkey.h` and **the `USBLINK.DLL` you build** | The key to your phone is inside both |
| `car-keys.txt` and your connector link | They control your car screen |
| Wi-Fi names and passwords | They end up in logs and screenshots |

They're in `.gitignore`, so Git skips them. Don't paste them into a chat or a post.

Next: [01. Check your car and phone](01-check-your-car-and-phone.md)
