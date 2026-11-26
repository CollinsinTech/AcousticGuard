# AcousticGuard
### Experimental Smart Acoustic Fire-Suppression Prototype

**Created by: Collins Koech**

AcousticGuard is an individual experimental engineering project exploring the use of controlled low-frequency sound and speaker-generated air movement to influence and suppress small flames.

The prototype combines infrared flame detection, Arduino-based control, electronic signal generation, audio amplification and a high-power electroacoustic actuator.

> **Experimental status:** AcousticGuard is a prototype developed for experimentation and demonstration. It is not a certified fire-suppression product and must not replace approved fire alarms, extinguishers or professional firefighting systems. Any reported flame-suppression result applies only to the conditions under which the prototype was tested.

## Project development

The project developed through practical experimentation:

1. **Initial sensor experiment:** A homemade infrared flame-detection circuit was assembled using a photodiode and BC547 transistor.
2. **Sensor testing:** The handmade circuit did not provide the detection performance needed at the desired distance.
3. **Final prototype:** A dedicated flame-sensor module was used for the final implementation.
4. **System integration:** The sensor, Arduino control firmware, signal generation, amplifier and speaker-based actuator were integrated into the AcousticGuard prototype.

## Main features

- Active-LOW digital flame detection on D2.
- Manual VORTEX, BASS and DUAL operating modes.
- Automatic response when the flame sensor is activated.
- Approximately 60 Hz square-wave generation using direct digital synthesis.
- Timer1 interrupt-driven signal updates and Timer2 PWM output.

## Hardware and pin assignments

| Arduino Nano pin | Function |
|---|---|
| D2 | Digital flame sensor input (active LOW) |
| D3 | VORTEX button |
| D4 | BASS button |
| D5 | DUAL button |
| D11 | PWM audio output |

The buttons use `INPUT_PULLUP`; each button should connect its input pin to GND when pressed.

The prototype also uses an amplifier and speaker assembly. Confirm the exact wiring and component ratings against your physical build before reproducing it.

## Operating modes

| Mode | Description |
|---|---|
| STANDBY | Audio output disabled |
| VORTEX | Intermittent acoustic bursts |
| BASS | Continuous low-frequency output |
| DUAL | Continuous output combined with intermittent bursts |
| AUTOMATIC | Sensor-triggered acoustic response |

## Circuit diagram

The supplied complete circuit connection diagram is available at:

`docs/circuit-diagram.pdf`

It illustrates the four-pin IR flame sensor (AO left unconnected; DO to D2), the three active-LOW pushbuttons, Arduino Nano, PWM audio-conditioning components, CD7379 amplifier, speaker and 12V supply. Treat this as the documented prototype drawing and verify all physical terminal labels and wiring against the actual hardware before building or modifying the circuit.

**Power note:** The drawing shows the 12V supply connected to the Nano VIN and the Nano 5V pin supplying the sensor. It does not show a separate L78M05 regulator. Do not add or assume a regulator connection unless it matches the hardware actually used.

## Firmware

The Arduino sketch is located at:

`code/acousticguard.ino`

### Uploading

1. Open the sketch in Arduino IDE.
2. Select the Arduino Nano board.
3. Select the correct processor/bootloader option for your board.
4. Select the correct serial port.
5. Upload the sketch.

## Experimental observations

The prototype was tested as an experimental flame-suppression system. The creator reports successful flame suppression during prototype testing.

For reproducibility, add test records with:
- Flame type and approximate size.
- Distance between the actuator and flame.
- Time taken to suppress the flame.
- Number of trials and successful outcomes.
- Environmental conditions.
- Photographs or video of the test setup.

Do not generalize a small-scale demonstration into a claim of effectiveness for all fire types, distances or environments.

## Repository structure

```text
AcousticGuard/
├── code/
│   └── acousticguard.ino
├── docs/
│   ├── testing-notes.md
│   └── circuit-diagram.pdf
├── hardware/
│   └── components.md
├── media/
│   └── (add prototype photos and video links)
├── README.md
├── LICENSE
└── .gitignore
```

## Author

**Collins Koech**

This repository documents the design, firmware and experimental development of AcousticGuard.
