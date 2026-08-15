# Ultrasonic Radar Detector

Bare-metal AVR firmware for an Arduino Uno that sweeps an ultrasonic sensor on a servo and streams live range data to a polar radar display on your PC.

No Arduino framework. No libraries for PWM, ADC, UART, or the HC-SR04. Everything is register-level C on the ATmega328P, with a Python client for visualization.

<img width="4284" height="5712" alt="IMG_1758" src="https://github.com/user-attachments/assets/53b54a1a-3e4a-4f1f-a1a2-d3353319f6ab" />


---

## What it does

| Mode | Behavior |
|------|----------|
| **Manual** | Turn a potentiometer to aim the servo; distance updates live |
| **Sweep** | Servo scans `0° ↔ 180°` automatically and paints a radar arc |

The MCU streams readings over USB serial. A Matplotlib polar plot fades echoes in real time — classic green radar vibe.

---

## Hardware

| Part | Role |
|------|------|
| Arduino Uno (or Elegoo Uno R3) | ATmega328P @ 16 MHz |
| HC-SR04 | Ultrasonic ranging |
| SG90 (or compatible) servo | Aim / sweep |
| Potentiometer (10kΩ recommended) | Manual angle control |
| Breadboard + jumper wires | Wiring |

### Pin map

| Component | Uno pin | MCU pin |
|-----------|---------|---------|
| HC-SR04 **Trig** | D2 | `PD2` |
| HC-SR04 **Echo** | D5 | `PD5` |
| Servo **signal** | D9 | `PB1` / `OC1A` |
| Potentiometer **wiper** | A0 | `ADC0` |

### Wiring

<img width="4284" height="5712" alt="IMG_1752" src="https://github.com/user-attachments/assets/a51852db-b433-48b2-96b6-1067f259e3af" />


```
HC-SR04
  VCC  → 5V
  GND  → GND
  Trig → D2
  Echo → D5

SG90 servo
  Red (VCC)    → 5V   (external 5V supply preferred if the servo draws hard)
  Brown (GND)  → GND  (common ground with Uno)
  Orange (SIG) → D9

Potentiometer
  One outer leg → 5V
  Other outer   → GND
  Wiper (middle)→ A0
```

**Tips**

- Share **GND** between the Uno, sensor, and servo.
- If the Uno browns out when the servo moves, power the servo from a separate 5V supply and only share ground + signal with the board.
- Mount the HC-SR04 on the servo horn so the sensor faces the same direction as the sweep.

---

## Firmware (PlatformIO)

### Requirements

- [PlatformIO](https://platformio.org/) (VS Code / Cursor extension or CLI)
- USB cable to the Uno

### Build & upload

```bash
pio run -t upload
```

PlatformIO usually auto-detects the port. To force one:

```bash
pio run -t upload --upload-port COM3    # Windows
pio run -t upload --upload-port /dev/ttyACM0   # Linux
pio run -t upload --upload-port /dev/cu.usbmodem*  # macOS
```

On success the board prints `READY` over serial at **9600 baud**.

---

## Desktop radar UI

### Setup

```bash
python -m venv .venv

# Windows
.venv\Scripts\activate

# macOS / Linux
source .venv/bin/activate

pip install -r requirements.txt
```

### Run

```bash
python web/graph.py
```

If several serial ports show up:

```bash
python web/graph.py --port COM3
```

Useful flags:

| Flag | Default | Description |
|------|---------|-------------|
| `--port` | auto | Serial device |
| `--baud` | `9600` | Must match firmware |
| `--mode` | `manual` | Start in `manual` or `sweep` |
| `--max-distance` | `30` | Outer ring in cm |
| `--fade` | `1.5` | How long blips linger (seconds) |
| `--hint` | — | Substring match for port name/description |

Example:

```bash
python web/graph.py --port COM3 --mode sweep --max-distance 50 --fade 2.0
```

Use the **Manual / Sweep** radio buttons on the plot to switch modes live.

---

## Serial protocol

Baud: **9600**, 8N1. Lines end with `\r\n`.

### MCU → PC

| Message | Meaning |
|---------|---------|
| `READY` | Boot complete |
| `P,<angle>,<cm>` | Reading (`angle` 0–180; `cm` is distance, or `-1` if no echo / out of range) |
| `OK,MANUAL` / `OK,SWEEP` | Mode change acknowledged |

Example: `P,90,24` → aimed at 90°, object ~24 cm away.

### PC → MCU

| Command | Effect |
|---------|--------|
| `MODE,MANUAL` | Potentiometer controls angle |
| `MODE,SWEEP` | Continuous 0° ↔ 180° scan |

---

## Project layout

```
radarDetector/
├── platformio.ini          # Uno / ATmega328P env
├── requirements.txt        # Python UI deps
├── src/
│   ├── main.cpp            # UART, modes, control loop
│   ├── ultra.h / ultra.cpp # HC-SR04 trigger + echo timing
│   └── servo_control.h/.cpp# Timer1 PWM servo + ADC pot
└── web/
    └── graph.py            # Live polar radar plot
```

---

## How the firmware works (short)

- **Servo** — Timer1 Fast PWM (mode 14), 50 Hz on `OC1A` (D9); pulse width maps 0–180°.
- **Pot** — ADC channel 0, 10-bit reading scaled to degrees.
- **Ultrasonic** — 10 µs trigger on D2; echo high-time on D5 converted with `duration / 58` → cm.
- **Control** — Cooperative loop: poll UART while delaying so mode switches stay responsive during sweep.

---

## License

Use freely for portfolios, demos, and learning. Credit appreciated but not required.
