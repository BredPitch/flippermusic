# Build the Music Studio Shield yourself

You can build the shield without the kit and without our PCB, for example on perfboard or a breadboard.
All parts are through-hole. The circuit is the same as on the Rev 2.5 board.

- **[schematic.pdf](schematic.pdf)**: circuit diagram on one A4 page
- **[WIRING.md](WIRING.md)**: every connection as a checklist
- KiCad project (schematic and board): [`../music_shield_v2_5/`](../music_shield_v2_5/)
- Order the original PCB instead: Gerber files in [`../fertigung/music_shield_rev2_5_gerber.zip`](../fertigung/music_shield_rev2_5_gerber.zip) (70 × 56 mm, 2 layers, 1.6 mm)
- Assembly of the PCB version and how to play it: [manual (PDF)](../../kit_docs/Music_Studio_Shield_Manual_EN.pdf)
- App files: [`../../firmware/build/`](../../firmware/build/)

The PCB version is built and running. The perfboard version uses the same circuit but **has not been built by us yet**.

![Circuit diagram](schematic.svg)

## Parts

| Qty | Name | Part | Can I use something else? |
|---|---|---|---|
| 3 | R1, R2, R3 | 10 kΩ | needed: the app also uses them to detect the shield |
| 2 | R9, R10 | 1 kΩ | R9: keep the value, see "Knobs" |
| 2 | R4, R5 | 470 Ω | up to 1 kΩ, LEDs get dimmer |
| 1 | R6 | 47 kΩ | keep the value |
| 1 | R7 | 2.2 kΩ | keep the value |
| 1 | R8 | 10 Ω | keep the value |
| 1 | C1 | 1 µF ceramic | film works too |
| 1 | C2 | 10 nF ceramic | keep the value |
| 1 | C3 | 100 nF ceramic | place it close to U1 pin 6 |
| 1 | C7 | 47 nF ceramic | keep the value |
| 1 | C4 | 100 µF, 16 V electrolytic | 100 to 220 µF, 10 V or more |
| 1 | C5 | 10 µF, 16 V electrolytic | any voltage from 16 V |
| 1 | C6 | 220 µF, 16 V electrolytic | 220 to 470 µF, 10 V or more |
| 1 | U1 | LM386N-1 (DIP-8) with socket | LM386N-3 works too |
| 4 | RV1 to RV4 | potentiometer 10 kΩ **linear** (kit: Alps RK09L1140A2U) | any 10 kΩ linear type |
| 4 | SW1 to SW4 | push button, normally open | any type |
| 1 | LED1 | LED 3 mm green | any colour |
| 1 | LED2 | LED 3 mm red | any colour |
| 1 | J1A, J1B | pin headers 2.54 mm, 1×8 and 1×10, right-angled | jumper wires on a breadboard |
| 1 | J2 | screw terminal, 2 poles, 5.08 mm | solder the speaker wires directly |
| 1 | J3 | pin header 1×6 (optional) | only for the [MIDI cable](../midi_kabel/MIDI_KABEL.md) (German) or the theremin add-on |
| 1 | – | speaker 8 Ω | not below 8 Ω |

Manufacturer part numbers: [`../music_shield_v2_5/bom.csv`](../music_shield_v2_5/bom.csv).

## Header spacing

The Flipper's GPIO row fits a 2.54 mm perfboard. Count the holes in one row:

```
pins 1 to 8        6 free holes      pins 9 to 18
o o o o o o o o    . . . . . .    o o o o o o o o o o
5V                                3V3
```

From the middle of pin 8 to the middle of pin 9 it is 17.78 mm, that is 7 hole steps. The whole row needs 24 holes.
**Check pin 1 (5V) twice.** If the board is plugged in the wrong way round, 5 V ends up on a signal pin and can destroy the Flipper.

## Build order

1. **Sound first.** Headers, U1 socket, C1, R6, R7, C2, C3, C4, C5, C6, R8, C7, J2, plus the pull-ups R1 to R3.
   With R1 to R3 in place the app recognises the shield and plays through your speaker.
2. **Test** (see below), insert the LM386, connect the speaker and play the demo pattern.
3. **Buttons:** SW1 to SW4 and R10.
4. **Knobs:** R9 and RV1 to RV4.
5. **LEDs:** R4, R5, LED1, LED2.

You can stop after step 2 and control everything with the Flipper's own keys. Without knobs, set *SOUND → Knobs* to off, otherwise open
inputs change the sound at random.

## Tips for perfboard

- Keep the amplifier compact. C3 goes directly between U1 pins 6 and 4, C5 close to pin 7.
- Lay a thick bare wire as ground rail. Let U1 pin 4, C7, C4 and the speaker return meet close to each other,
  and bring the ground of the knobs and buttons to the rail separately. That keeps hum and noise out of the sound.
- Keep the wire from R6, R7 and C2 to U1 pin 3 short, and away from the speaker wires.
- 12 × 12 mm buttons with plastic pegs need two extra holes. Types without pegs are easier. On 4-pin buttons use two **diagonal** pins;
  those are always the two different sides of the switch.
- The mounting tabs of the kit's potentiometers do not fit the 2.54 mm grid. Drill two holes or use panel types on wires.
- Clean off sticky flux afterwards. Residue can leak enough current to "press" buttons by itself.

## Knobs

R9 and the four potentiometers form a divider: 3.3 V becomes about 2.36 V at the top of the knobs, because the Flipper's ADC only reads up to 2.5 V.
Pin 3 goes to R9, pin 1 to ground. If a knob works backwards, swap pins 1 and 3.

## Test before you plug it in

LM386 **not** in the socket, multimeter on resistance or continuity, nothing connected to the Flipper:

| Measure between | Expected |
|---|---|
| Flipper pin 1 (5V) and pin 8 (GND) | no short (the value climbs slowly while C4 charges) |
| pin 9 (3V3) and pin 8 (GND) | no short, about 3.5 kΩ with all knobs fitted |
| pin 1 (5V) and pin 9 (3V3) | no connection |
| pin 1 (5V) and every signal pin | no connection |

Then insert the LM386 (notch as in the drawing of the socket, pin 1 top left), close all apps, plug the shield in and start Music Studio.
The app switches on the 5 V on pin 1 by itself.

| Problem | Look at |
|---|---|
| Sound comes from the Flipper, not from the shield | R1 to R3 missing or not connected to 3V3; or *SOUND → Output* |
| No sound at all | *SOUND → 5V Pin 1* on? 5 V at U1 pin 6? About half of that at pin 5? Polarity of C6 |
| Whistling or hiss | C3 too far away, R8 and C7 missing, long input wires |
| A button triggers by itself | flux residue, or the wrong pins of a 4-pin button |

## Safety

- The Flipper pins are 3.3 V signals. 5 V belongs to U1 pin 6, C3 and C4 only.
- Plug in and unplug only while the app is closed.
- This is a hobby project without any warranty. You build and use it at your own risk.
