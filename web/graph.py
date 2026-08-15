import argparse
import math
import time
from collections import deque

import matplotlib.pyplot as plt
import matplotlib.animation as animation
from matplotlib.widgets import RadioButtons
import numpy as np
import serial
import serial.tools.list_ports


def find_serial_port(name_hint=None):
    ports = list(serial.tools.list_ports.comports())
    if not ports:
        raise SystemExit("No serial ports found. Plug in the Arduino and try again.")
    if name_hint:
        hint = name_hint.lower()
        for port in ports:
            if hint in port.device.lower() or hint in port.description.lower():
                return port.device
    if len(ports) == 1:
        return ports[0].device
    for port in ports:
        print(f"Found port: {port.device} - {port.description}")
    raise SystemExit("Multiple serial ports found. Use --port to select one.")


def parse_line(line):
    line = line.strip()
    if not line or not line.startswith("P,"):
        return None
    parts = line.split(",")
    if len(parts) != 3:
        return None
    try:
        angle = float(parts[1])
        distance = float(parts[2])
    except ValueError:
        return None
    return angle, distance


def send_mode(ser, mode):
    cmd = f"MODE,{mode.upper()}\n"
    ser.write(cmd.encode("ascii"))
    ser.flush()
    print(f"Sent: {cmd.strip()}")


def open_serial(port, baudrate=9600):
    ser = serial.Serial(port, baudrate=baudrate, timeout=0.05)
    time.sleep(2.0)
    ser.reset_input_buffer()
    return ser


def run(port, fade_seconds=1.5, max_distance=30.0, baudrate=9600, mode="manual"):
    ser = open_serial(port, baudrate=baudrate)
    send_mode(ser, mode)

    state = {"mode": mode}
    history = deque()

    fig = plt.figure(figsize=(9, 6.2), facecolor="#0b1a0b")
    ax = fig.add_axes([0.08, 0.26, 0.84, 0.68], projection="polar", facecolor="#0b1a0b")

    ax.set_theta_zero_location("W")
    ax.set_theta_direction(-1)
    ax.set_thetamin(0)
    ax.set_thetamax(180)
    ax.set_ylim(0, max_distance)
    title = ax.set_title(
        f"Radar detector  |  {mode.capitalize()}",
        color="#9cff9c",
        pad=16,
    )
    ax.set_thetagrids([0, 30, 60, 90, 120, 150, 180], fontsize=8)
    ax.tick_params(axis="both", colors="#6a9f6a", labelsize=8)
    ax.grid(True, color="#1f4d1f", linestyle="--", linewidth=0.7)
    for spine in ax.spines.values():
        spine.set_color("#2e6b2e")

    scatter = ax.scatter([], [], s=40, zorder=3)
    sweep_line, = ax.plot([0, 0], [0, max_distance], color="#33ff66", alpha=0.35, linewidth=1.5)

    mode_ax = fig.add_axes([0.32, 0.03, 0.36, 0.16], facecolor="#122412")
    mode_ax.set_title("Mode", color="#9cff9c", fontsize=10, pad=4)
    mode_radio = RadioButtons(
        mode_ax,
        ("Manual", "Sweep"),
        active=0 if mode == "manual" else 1,
    )
    for label in mode_radio.labels:
        label.set_color("#c8f0c8")

    def refresh_title():
        title.set_text(f"Radar detector  |  {state['mode'].capitalize()}")
        fig.canvas.draw_idle()

    def on_mode(label):
        state["mode"] = label.lower()
        send_mode(ser, state["mode"])
        refresh_title()

    mode_radio.on_clicked(on_mode)

    def drain_serial():
        latest = None
        while ser.in_waiting:
            raw = ser.readline()
            if not raw:
                break
            text = raw.decode(errors="ignore").strip()
            if text.startswith("OK,"):
                print(f"Arduino: {text}")
                continue
            parsed = parse_line(text)
            if parsed is not None:
                latest = parsed
        if latest is None:
            raw = ser.readline()
            if raw:
                text = raw.decode(errors="ignore").strip()
                if text.startswith("OK,"):
                    print(f"Arduino: {text}")
                else:
                    latest = parse_line(text)
        return latest

    def update(_frame):
        now = time.time()
        sample = drain_serial()

        if sample is not None:
            angle, distance = sample
            angle = max(0.0, min(180.0, angle))
            theta = math.radians(angle)
            sweep_line.set_data([theta, theta], [0, max_distance])

            if distance >= 0:
                distance = min(distance, max_distance)
                history.append((theta, distance, now))

        alive = [p for p in history if now - p[2] <= fade_seconds]
        history.clear()
        history.extend(alive)

        if alive:
            thetas = np.array([p[0] for p in alive])
            radii = np.array([p[1] for p in alive])
            ages = np.array([now - p[2] for p in alive])
            alphas = np.clip(1.0 - ages / fade_seconds, 0.0, 1.0)
            colors = np.column_stack(
                (np.zeros(len(alive)), np.ones(len(alive)), np.zeros(len(alive)), alphas)
            )
            scatter.set_offsets(np.column_stack((thetas, radii)))
            scatter.set_facecolors(colors)
            scatter.set_edgecolors(colors)
            scatter.set_sizes(np.full(len(alive), 45.0))
        else:
            scatter.set_offsets(np.empty((0, 2)))
            scatter.set_facecolors(np.empty((0, 4)))
            scatter.set_edgecolors(np.empty((0, 4)))
            scatter.set_sizes([])

        return scatter, sweep_line

    ani = animation.FuncAnimation(
        fig, update, interval=50, blit=False, cache_frame_data=False
    )
    fig._radar_controls = (mode_radio, ani)

    plt.show()
    ser.close()
    return ani


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description="Radar detector polar graph from serial data.")
    parser.add_argument("--port", help="Serial port device name (e.g. COM3)")
    parser.add_argument("--baud", type=int, default=9600, help="Serial baud rate (must match firmware)")
    parser.add_argument("--max-distance", type=float, default=30.0, help="Maximum radial distance in cm")
    parser.add_argument("--fade", type=float, default=1.5, help="Fade-out duration in seconds")
    parser.add_argument("--hint", help="Serial port name hint when multiple ports are available")
    parser.add_argument("--mode", choices=["manual", "sweep"], default="manual", help="Initial control mode")
    args = parser.parse_args()

    port = args.port or find_serial_port(args.hint)
    print(f"Listening on {port} @ {args.baud} baud")
    print("Click Sweep on the graph to auto-scan 0 <-> 180 degrees.")
    run(
        port,
        fade_seconds=args.fade,
        max_distance=args.max_distance,
        baudrate=args.baud,
        mode=args.mode,
    )
