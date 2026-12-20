# Wiring

## UNO pin map

| UNO pin | Connected to | Purpose |
|---|---|---|
| VIN | Top of voltage divider | Battery voltage (after barrel-jack diode) |
| A0 | Divider tap | Voltage sense |
| A1 | Reset button (to GND) | Operator reset, internal pull-up |
| 2, 3, 4, 5 | LCD D7, D6, D5, D4 | LCD data (4-bit) |
| 11 | LCD E | LCD enable |
| 12 | LCD RS | LCD register select |
| 6 | Active buzzer + | Alarm |
| 7 | PN2222 base via 1 kΩ | Relay driver (fan) |
| 8, 9 | Green LEDs via 220 Ω | Stage 1 load |
| 10 | Red LED via 220 Ω | Trip alarm |
| 5V / GND | Breadboard rails | Power for LCD, relay coil, loads |

## Circuit blocks

**Voltage divider**

```
VIN ── 10k ── 10k ──┬── A0
                    │
                   10k
                    │
                   GND
```

A0 sees one third of VIN. Battery voltage = 3 × V(A0) + 0.7 V (barrel-jack diode drop, estimated).

**Relay driver and fan**

```
Pin 7 ── 1k ── B (PN2222)     E ── GND
                              C ── relay coil ── 5V
                                   diode across coil (stripe to 5V)

VIN ── relay COM    relay NO ── fan + ;  fan − ── GND
                                   diode across fan (stripe to fan +)
```

The fan runs from battery power through the relay's normally-open contact, so it is a real load on the battery and turns off whenever the relay is de-energized (including on a reset or power loss).

**LCD (LCD1602, 4-bit)**

| LCD pin | Connection |
|---|---|
| 1 VSS | GND |
| 2 VDD | 5V |
| 3 V0 | GND (fixed contrast) |
| 4 RS | Pin 12 |
| 5 RW | GND |
| 6 E | Pin 11 |
| 7–10 | Not used |
| 11–14 D4–D7 | Pins 5, 4, 3, 2 |
| 15 A | 5V via 220 Ω |
| 16 K | GND |
