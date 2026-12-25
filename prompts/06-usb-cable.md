# Prompts: one USB cable

## Prepare
```
Read guides/06-usb-cable.md and apps/usb-link/README.md. My phone's USB ID is [VID:PID]. Make my own ADB key without printing it here, set the right vendor number in reglink.c, set my CarPlay app's package name, and build. Then give me the steps for the self-test with no phone plugged in.
```

## It connects, then stops
```
Here is usblink.log from my car: [paste]. Compare it with "Lessons inside the code" in apps/usb-link/README.md. Tell me the last thing that worked, the first thing that failed, and one test that tells us why. No USB resets.
```
