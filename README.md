# Bone-Conduction Hearing Aid 🥣🦻

My grandpa threw away his hearing aid because it was too loud. So I built one that sends sound through your skull instead.

Two microphones pick up the sound around you, an ESP32 processes it, and two small transducers vibrate it into the bone behind your ears.

![Front of the board with both transducers connected](images/front.jpg)

## How it works

```
2x INMP441 mics  ->  ESP32  ->  2x MAX98357A amps  ->  2x bone-conduction transducers
```

Normal hearing aids push sound into the ear canal. Bone conduction skips the outer and middle ear and sends vibrations to the inner ear through the skull.

## Parts

| Part | Qty |
|---|---|
| ESP32 30-pin DevKit | 1 |
| INMP441 I2S microphone | 2 |
| MAX98357A I2S amplifier | 2 |
| Bone-conduction transducer | 2 |
| 9 x 15 cm perfboard | 1 |

## Wiring

The mics and amps share the same two clock lines.

| ESP32 pin | Goes to |
|---|---|
| GPIO14 | SCK on both mics, BCLK on both amps |
| GPIO15 | WS on both mics, LRC on both amps |
| GPIO32 | SD (data out) on both mics |
| GPIO22 | DIN on both amps |
| 3V3 | VDD on both mics |
| VIN (5V) | VIN on both amps |
| GND | GND on everything |

Left mic: L/R pin to GND. Right mic: L/R pin to 3V3.

The other side of the board, where the magic (spaghetti) happens:

![Back of the board with the hand-soldered wiring](images/back.jpg)

## Code

| Sketch | What it does |
|---|---|
| [`hearing_aid_simple`](hearing_aid_simple/hearing_aid_simple.ino) | **The one that runs on the board.** Averages both mics, adds gain, limits the output |
| [`mic_passthrough`](experiments/mic_passthrough/mic_passthrough.ino) | Early version with a level meter for testing each mic |
| [`hearing_aid_v3`](experiments/hearing_aid_v3/hearing_aid_v3.ino) | Adds a high-pass filter, a low-pass filter and a noise gate |

To run it, open the sketch in Arduino IDE, choose **ESP32 Dev Module** and upload. If it's too quiet, raise `GAIN` a little at a time. If it squeals, lower it.

## What went wrong

- A short between the two clock lines (GPIO14 and GPIO15)
- A dead amplifier, fixed by swapping in a spare
- Transducer wires that kept snapping

## What's next

- [ ] Clearer sound with less noise
- [ ] A proper PCB instead of the wire jungle
- [ ] A 3D-printed headband

## Honest notes

- I built, soldered, tested and debugged the hardware. The sketches were written with help from Claude (AI).
- This is a student prototype, **not a medical device**. If you build one, start with the volume low.

Made by **processed.cereal** on TikTok, Instagram and YouTube.
