# 08. Everyday use

> **In plain words:** make it start by itself, get out of the way when it should, and not drain the phone overnight.
>
> **You do:** normal driving, and tell your AI what annoyed you. **Your AI does:** the fixes.
> **Prompts for this guide:** [prompts/08-everyday-use.md](../prompts/08-everyday-use.md)

![A CarPlay button on the home screen](../docs/images/carplay-button.png)

## Start with the car
Add things to the start-up folder **one at a time**, with a full car restart after each:
1. The driver's registry keys (`REGLINK.EXE add`)
2. The car program from guide 02
3. The viewer

Good manners for the viewer:
- Stay hidden until the phone really sends a picture. Don't show a black "connecting" page.
- Hide again after 8 seconds with no picture.
- Hold the top-left corner for 2 seconds to go back to the car's own screen.
- A button on your home screen brings it back.

On our car, over the cable, CarPlay is on the screen about 95 seconds after a cold start.

## The phone dies overnight
Ours was dead every morning. The cause: when the car turns off, the phone notices the charger is gone, turns its screen **on**, and the CarPlay app keeps it on. The screen used 83% of all the battery.

What fixed most of it:
- Screen brightness at the minimum
- In our DiPlay build: 90 seconds after the power goes, stop CarPlay and let the phone sleep. When the power is back, start again. CarPlay returns in about 10 seconds
- Don't make video while the phone's screen is off. That jammed the phone's video encoder until the app restarted

## When something stops
Check in this order:

| Check | Fix |
|---|---|
| Is the Wi-Fi router alive (if you use one)? | Charge it |
| Does the iPhone still show CarPlay? | iPhone Wi-Fi off and on |
| Does the phone still run DiPlay? | Restart DiPlay |
| Does `usblink.log` say `connected`? | Unplug and replug the phone |
| None of these | Restart the car |

Most of our freezes were between the iPhone and the phone, not in the car.

## Done when
- [ ] Start the car, touch nothing, and CarPlay appears
- [ ] The rear camera still works
- [ ] The phone still has battery the next morning
