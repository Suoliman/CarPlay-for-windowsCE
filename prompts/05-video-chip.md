# Prompts: the hidden video chip

## Learn the chip
```
Read guides/05-video-chip.md and apps/h264-viewer/README.md. Those numbers are for a 2011 Hyundai HG. From my own copy of the unit, work out how my stock player talks to its video decoder: device name, control codes, command layout, buffers, output format. Mark each item as confirmed in the code or guessed. Change nothing on the car.
```

## Test the chip with nothing on screen
```
Write a small program that decodes one H.264 Constrained Baseline picture at [screen size] on the chip, saves the result to a file and logs the time. We'll compare it with the same picture decoded on this computer. It must close the decoder properly even when something fails.
```

## Send video from the phone
```
Make my phone send its CarPlay picture as H.264 Constrained Baseline at [screen size] on port 7011, in the format described in AGENTS.md. Start with scrcpy's server so we don't have to change DiPlay. Record 10 seconds on this computer, check the profile and size with ffprobe, and show me a frame before we use the car.
```

## Make it fast
```
Read "The fast version" in apps/h264-viewer/README.md. Write a viewer that decodes straight into a DirectDraw overlay with hidden buffers. Find my unit's key colour in the stock player first. It must hide and release the overlay as soon as any other window covers it, stop cleanly with a stop file, and log pictures per second. Then give me the rear camera test from guides/00-safety-and-undo.md.
```
