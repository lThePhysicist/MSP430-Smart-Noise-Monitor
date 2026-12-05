# 🔊 MSP430 Smart Noise Monitor

A classroom/library noise watchdog on the **MSP430G2553**. A microphone is sampled at 1 kHz by a timer interrupt, the **mean-square level** of each 256-sample window is computed, and a small **state machine** raises a two-level alarm (buzzer pattern + LCD) while streaming live scores and alarm logs to a phone over **Bluetooth (HC-05)**. A custom single-sided PCB was designed in **Altium Designer**.

<p align="center"><img src="docs/pcb_copper.png" width="380" alt="Altium PCB copper layer"></p>

## ⚙️ How it works
```
mic + amp ─► ADC10 (A0) ─► Timer_A ISR @ 1 kHz: x = ADC − 512, Σx²
                              every 256 samples ─► mean square ─► state machine
   MONITORING ──► ≥ 20 000 ─► ALARM_MID  (3 s, 1 Hz beeps)  ─┐
              └─► ≥ 60 000 ─► ALARM_HIGH (5 s, 2 Hz beeps)  ─┴─► COOLDOWN (5 s) ─► MONITORING
   LCD: live score + state     ·     HC-05 UART: "Score: … - State: …" + heartbeat logs every second
```
* **Non-blocking alarms** — buzzer patterns are derived from a millisecond tick (`state_timer`), so logging and the LCD keep running during an alarm.
* **Cooldown state** prevents one loud event from re-triggering the alarm continuously.
* **DC-offset removal** before squaring makes the score proportional to acoustic power.

## 📁 Repository
```
firmware/   main.c (ADC + timer ISR + state machine), lcd.c/h, uart_bt.c/h, linker command file
hardware/   Altium project (.PrjPcb, schematic .SchDoc, PCB .PcbDoc) + copper-layer PDF
```
Build: Code Composer Studio → new MSP430G2553 project → add `firmware/` sources.

## 🐞 Fixes in this version
* `current_state` is shared with the timer ISR → declared `volatile`.
* Timer period corrected to exactly 1 ms (`CCR0 = 999` at 1 MHz, the period is CCR0 + 1).

## 👤 Author
**Mert Konyar** · [Portfolio](https://mert-portfolio.web.app/) · [GitHub](https://github.com/lThePhysicist)

## Hardware (designed by Mert Konyar)

<p align="center"><img src="docs/hardware/pcb_3d.jpg" width="48%" alt="PCB 3D render"> <img src="docs/hardware/pcb_top.jpg" width="48%" alt="PCB top view"></p>

<p align="center"><img src="docs/hardware/schematic.jpg" width="95%" alt="Schematic"></p>

**Interactive 3D:** open [`docs/hardware/pcb.stl`](docs/hardware/pcb.stl) on GitHub to rotate and zoom the assembled board in the browser, or view it in color on [mert-portfolio.web.app](https://mert-portfolio.web.app/portfolio.html).
