# Prompts: internet and sound

## Internet over the cable
```
Read guides/07-internet-and-sound.md. Write a tiny forwarder for my phone in Java, started over adb with app_process. It listens on 127.0.0.1:18080 only, and passes every connection to [my relay's host name] port 80 and nowhere else. It must survive the end of the adb command that started it, and never run twice. Test it from this computer with adb forward. Then make the car program try 127.0.0.1:8081 first and Wi-Fi second at every check-in.
```

## Can my programs make sound?
```
Read apps/cable-audio. Give me the steps to run WTONE.EXE on my car, once on each audio source, with the volume low. I'll tell you on which ones I heard three beeps.
```

## Change the source by itself
```
When CarPlay opens, my car stays on the radio. From my copy of the unit, find how the stock software changes the audio source. Read-only. Give me a list of messages that are safe to try and a list that must never be sent. We test one at a time, parked.
```
