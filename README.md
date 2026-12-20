# DC Battery Monitoring & Two-Stage Load-Shedding System

An Arduino-based protection system for a 9 V battery. It measures battery voltage, estimates state of charge, and sheds loads in two stages as the voltage falls, using the same ideas as under-voltage load shedding in power systems: trip setpoints, a time delay, lockout and a supervised manual reset.

<p>
  <img src="photos/lockout_lcd_closeup.jpg" width="48%" alt="LCD showing SHED 2 - LOCKOUT">
  <img src="photos/normal_operation.jpg" width="48%" alt="Normal operation with stage 1 load on">
</p>

![Discharge test](docs/discharge_graph.png)

## Demo

<img src="media/reset_and_restore.gif" width="300" alt="Operator reset restoring the loads"> 

Operator reset after a lockout: the red alarm LED clears, the green stage 1 load and the fan come back on.

Videos: [normal operation](media/normal_operation.mp4) · [stage 1 trip and lockout](media/stage1_lockout.mp4) · [reset and restore](media/reset_and_restore.mp4)

## What it does

| Feature | How it works |
|---|---|
| Voltage sensing | A 3:1 resistor divider (3 × 10 kΩ) scales the battery voltage into the ATmega328P's 10-bit ADC. Each reading averages 16 samples. |
| State of charge | Voltage-to-SoC lookup table with linear interpolation between points. |
| Stage 1 shedding | Non-critical load (2 LEDs) is shed below **7.5 V**. |
| Stage 2 shedding | Motor load (fan) is disconnected by a relay below **7.0 V**. |
| Trip delay | Voltage must stay below a setpoint for **3 s** before tripping, so short dips (e.g. motor inrush) are ignored. |
| Lockout | After a trip, loads stay off even if the battery voltage recovers. |
| Supervised reset | The reset button only restores loads if the voltage has recovered above a restore level (7.7 V / 7.2 V). Otherwise the reset is refused with a long beep. |
| Loss of supply | Below 5.3 V the system treats the supply as lost, trips everything and shows **NO BATTERY**. |
| Alarms | Red LED during any trip. Buzzer: 2 beeps for stage 1, 3 beeps for stage 2. |
| Display & logging | 16×2 LCD shows voltage, SoC and status. CSV log over serial every 10 s, plus an instant line at every trip. |

## Results: logged discharge test

Fan and LEDs running from a 9 V battery until both stages tripped. Raw data: [`data/discharge.csv`](data/discharge.csv).

| Event | Time | Voltage | Setpoint |
|---|---|---|---|
| Start (no load → fan load) | 0 min | 8.47 V → 7.89 V | — |
| Stage 1 trip (LEDs shed) | 4.9 min | 7.49 V | 7.5 V |
| Stage 2 trip (fan shed) | 16.6 min | 6.99 V | 7.0 V |
| Recovery after shedding | 19.0 min | 7.68 V | — |

**Observations**

- Both stages tripped within 0.01 V of their setpoints.
- Starting the fan caused an immediate 0.58 V drop, showing the battery's internal resistance under load.
- After the fan was shed, the battery recovered by about 0.7 V. Without lockout, the fan would have been re-energized and the system would have cycled on and off. An earlier version with automatic restore did exactly that, which is why the lockout and supervised reset were added.

<p>
  <img src="photos/overview_shed2_lockout.jpg" width="48%" alt="Full setup in SHED 2 lockout with red alarm LED">
  <img src="photos/no_battery_trip.jpg" width="48%" alt="Loss-of-supply trip showing NO BATTERY">
</p>

Left: stage 2 lockout, fan and LEDs off, red alarm on. Right: loss-of-supply trip with the battery disconnected.

## Hardware

ELEGOO UNO R3 kit parts:

- UNO R3 (ATmega328P)
- 16×2 LCD (LCD1602), 4-bit mode
- 5 V relay driven by a PN2222 transistor, with a 1 kΩ base resistor and a flyback diode across the coil
- DC fan motor with a flyback diode across it
- 3 × 10 kΩ resistors (voltage divider)
- 2 green LEDs (stage 1 load), 1 red LED (alarm), 220 Ω resistors
- Active buzzer, push button (reset)
- 9 V battery into the UNO barrel jack

Pin assignments and breadboard layout: [`docs/wiring.md`](docs/wiring.md).

## Problems solved during the build

1. **Relay chatter.** With automatic restore, the battery sagged under the fan load, tripped, recovered once the load was removed, and restored again in a loop. Fixed with lockout plus a supervised reset that checks the voltage has recovered.
2. **Motor noise corrupting the LCD.** With the fan running, the LCD showed random characters. Confirmed by disconnecting the motor (screen became clean). Fixed with a flyback diode across the motor and re-initializing the LCD every second.

   <img src="photos/lcd_motor_noise.jpg" width="48%" alt="LCD corrupted by motor noise before the fix">
3. **Supply collapse treated as "no battery".** A weak battery collapsed below the no-battery threshold under load, which bypassed the lockout. Changed so loss of supply counts as a trip and locks out.
4. **Unplugged battery read as 5.1 V.** USB power back-feeds the VIN pin. Added a no-battery threshold so the display shows NO BATTERY instead of a false reading.

## Limitations and next steps

- The 0.7 V barrel-jack diode drop is an estimate. Next step: calibrate against a multimeter and report the measurement error.
- The SoC table is approximate and voltage-based. Coulomb counting would need a current sensor.
- The LCD fix is in software. A filter capacitor across the motor and separate ground returns would reduce the noise at its source.

## Repository layout

```
firmware/battery_load_shedding/battery_load_shedding.ino   Arduino code
data/discharge.csv                                          Logged test data (time_s, vbat, soc, stage)
docs/discharge_graph.png                                    Discharge plot with trip points
docs/wiring.md                                              Pin map and breadboard layout
photos/                                                     Build photos
media/                                                      Demo GIF and video clips
```

## Author

Adam El Haj, Electrical Engineering (Co-op), Toronto Metropolitan University
