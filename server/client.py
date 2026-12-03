#!/usr/bin/env python3
"""Test client that plays the Wi-Fi chip.

  python3 client.py [host]        one line per step, Ctrl-D to quit
      /wake         the chip heard a wake word      -> SESSION_START
      /timeout      the chip left serving mode      -> SESSION_END
      /mic <sec>    mic audio: a 440 Hz tone        -> AUDIO_UP, one 10 ms frame every 10 ms
      any text      one user sentence               -> TEXT_IN, prints the reply
"""
import math
import socket
import struct
import sys
import time

from adapter import (AUDIO_UP, DONE, LISTEN_ADDR, SAMPLE_RATE, SESSION_END, SESSION_START, TEXT_IN, TEXT_OUT,
                     read_frame, write_frame)

CHIP_EVENTS = {"/wake": SESSION_START, "/timeout": SESSION_END}
FRAME_SAMPLES = SAMPLE_RATE // 100      # 10 ms, as the CI13162 sends


def ask(sock, text):
    write_frame(sock, TEXT_IN, text.encode())
    while True:
        frame_type, payload = read_frame(sock)
        if frame_type == DONE:
            break
        if frame_type == TEXT_OUT:
            print(payload.decode(), end="", flush=True)
    print()


def send_mic(sock, seconds):
    start = time.monotonic()
    for sequence in range(int(seconds * 100)):
        first = sequence * FRAME_SAMPLES
        tone = [int(3000 * math.sin(2 * math.pi * 440 * (first + i) / SAMPLE_RATE)) for i in range(FRAME_SAMPLES)]
        write_frame(sock, AUDIO_UP, struct.pack(f"<H{FRAME_SAMPLES}h", sequence & 0xFFFF, *tone))
        time.sleep(max(0.0, start + (sequence + 1) * 0.01 - time.monotonic()))


if __name__ == "__main__":
    host = sys.argv[1] if len(sys.argv) > 1 else "127.0.0.1"
    with socket.create_connection((host, LISTEN_ADDR[1])) as sock:
        for line in sys.stdin:
            line = line.strip()
            if line in CHIP_EVENTS:
                write_frame(sock, CHIP_EVENTS[line])
            elif line.startswith("/mic "):
                send_mic(sock, float(line.split()[1]))
            elif line:
                ask(sock, line)
