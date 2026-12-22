# Wiring list

Generated from the netlist of the Rev 2.5 board by `music_shield_v2_5/schematic.py`; do not edit by hand.
Everything in one row is connected together. Resistors and ceramic capacitors have no direction: one leg goes to each of their two rows.
Parts for the accessory port (J3) are optional.

| Done | Net | What it is | Connect all of these |
|---|---|---|---|
| [ ] | **GND** | ground | Flipper pin 8 · Flipper pin 11 · Flipper pin 18 · C2 · C3 · C4 minus · C5 minus · C7 · J2 pin 2 · J3 pin 2 · J3 pin 6 · LED1 cathode (short leg) · LED2 cathode (short leg) · R7 · RV1 pin 1 · RV2 pin 1 · RV3 pin 1 · RV4 pin 1 · SW1 pin 4 · SW2 pin 4 · SW3 pin 4 · SW4 pin 4 · U1 pin 2 · U1 pin 4 |
| [ ] | **+5V** | 5 V from the Flipper (amplifier only) | Flipper pin 1 · C3 · C4 + · U1 pin 6 |
| [ ] | **+3V3** | 3.3 V from the Flipper | Flipper pin 9 · J3 pin 1 · R1 · R2 · R3 · R4 · R9 |
| [ ] | **VPOT** | knob supply, about 2.36 V | R9 · RV1 pin 3 · RV2 pin 3 · RV3 pin 3 · RV4 pin 3 |
| [ ] | **PA7** | audio PWM | Flipper pin 2 · C1 |
| [ ] | **AIN_C** | between C1 and R6 | C1 · R6 |
| [ ] | **AIN** | amplifier input | C2 · R6 · R7 · U1 pin 3 |
| [ ] | **BYP** | amplifier bypass | C5 + · U1 pin 7 |
| [ ] | **AOUT** | amplifier output | C6 + · R8 · U1 pin 5 |
| [ ] | **ZOB** | between R8 and C7 | C7 · R8 |
| [ ] | **SPK_P** | speaker + | C6 minus · J2 pin 1 |
| [ ] | **PA6** | knob FILTER | Flipper pin 3 · RV1 pin 2 |
| [ ] | **PA4** | knob RESO | Flipper pin 4 · RV2 pin 2 |
| [ ] | **PC1** | knob ATTACK | Flipper pin 15 · RV3 pin 2 |
| [ ] | **PC0** | knob RELEASE | Flipper pin 16 · RV4 pin 2 |
| [ ] | **PB3** | button PLAY | Flipper pin 5 · R1 · SW1 pin 1 |
| [ ] | **PB2** | button REC | Flipper pin 6 · R2 · SW2 pin 1 |
| [ ] | **PC3** | button SHIFT | Flipper pin 7 · R3 · SW3 pin 1 |
| [ ] | **PB7** | button CHAOS | Flipper pin 14 · R10 |
| [ ] | **CHAOS_SW** | between R10 and SW4 | R10 · SW4 pin 1 |
| [ ] | **LED1_A** | PWR LED | LED1 anode (long leg) · R4 |
| [ ] | **PB14** | REC LED signal | Flipper pin 17 · R5 |
| [ ] | **LED2_A** | REC LED | LED2 anode (long leg) · R5 |
| [ ] | **PA14** | accessory port | Flipper pin 10 · J3 pin 3 |
| [ ] | **PA13** | accessory port | Flipper pin 12 · J3 pin 4 |
| [ ] | **PB6** | accessory port | Flipper pin 13 · J3 pin 5 |

Not connected: U1 pins 1 and 8. Buttons: SW pin 1 and pin 4 are the two sides of the switch.
Knobs seen from the front with the pins at the bottom: pin 1 left, pin 2 middle (wiper), pin 3 right.
