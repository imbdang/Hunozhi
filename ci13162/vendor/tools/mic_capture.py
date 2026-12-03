#!/usr/bin/env python3
"""Record the microphone stream a CI13LC chip sends on its UART and measure it.

Sources (raw 16-bit little-endian PCM, 16 kHz, two channels, 921600 baud):

  - our firmware with APP_MIC_STREAM_ENABLE 1 (app_config.h), on PA2:
      LOG_ENABLE 1: channel 1 is the audio the recogniser gets, channel 2 a
        data channel carrying the debug log and the VAD start / end, frame by
        frame (APP_MIC_STREAM_LOG, audio_pre_rslt_out.c);
      LOG_ENABLE 0: both channels audio, one of them with the VAD marks.
  - the vendor's capture firmware ("串口0采音"), on UART0.

Wiring: chip TX -> adapter RX, GND -> GND. Nothing is sent to the chip.

    python vendor/tools/mic_capture.py --port COM7 --seconds 20

    python vendor/tools/mic_capture.py --port COM7 --seconds 20 --name gain20_quiet

Each recording gets its own folder, recordings/<date>_<time>_<name>/ (--dir
changes the parent), holding:
  audio.wav        mono audio with the VAD start (+30000) and end (-30000)
                   marks drawn in, as the firmware marks them
  audio_clean.wav  the same audio without the marks (they click when played)
  labels.txt       Audacity labels (File > Import > Labels): VAD segments,
                   microphone muted during prompts, every log line at its time
  log.txt          the same events and log lines as text, with times
  report.txt       everything printed: timeline, peak, clipping, noise floor,
                   speech level, one line per second
  stream.pcm       the bytes as received; --from-file measures them again
and recordings/index.txt gets one line per recording, to compare them.

Vendor's noise-floor test: record a few seconds, then take the microphone
signal away (unplug it, or short its two pins) and record ten more seconds.
Without the microphone the samples must stay within +/-200.
"""

from __future__ import annotations

import argparse
import math
import re
import sys
import time
import wave
from array import array
from datetime import datetime
from pathlib import Path

FULL_SCALE = 32768.0
CLIP_LEVEL = 32760          # |sample| at or above this counts as clipped
WINDOW_MS = 100             # level is measured over windows of this length
VENDOR_NOISE_LIMIT = 200    # vendor limit for the noise floor, microphone unplugged
VAD_MARK_LEVEL = 30000      # our firmware marks VAD start (+) and end (-) with this value
VAD_MARK_MIN_RUN = 100      # a mark is one 160-sample frame; shorter runs are sound

# Data channel (APP_MIC_STREAM_LOG), one header per 10 ms frame:
#   [0] magic, [1] seq << 8 | flags, [2] log byte count, [3..] log bytes
STREAM_MAGIC = -23296       # 0xA500: its low byte 0x00 never occurs in log text
STREAM_HEAD = 3
FLAG_VAD_START = 0x01
FLAG_VAD_END = 0x02
FLAG_LOG_LOST = 0x04


def dbfs(value: float) -> float:
    return 20.0 * math.log10(value / FULL_SCALE) if value > 0 else float("-inf")


def parse_port(text: str, default_baud: int) -> tuple[str, str, int]:
    """'COM7', 'mine=COM7' or 'vendor=COM3:921600' -> (label, port, baud)."""
    label, _, rest = text.rpartition("=")
    port, _, baud = rest.partition(":")
    port = port.strip()
    label = "".join(c if (c.isalnum() or c in "-_") else "_" for c in (label.strip() or port))
    return label, port, int(baud) if baud else default_baud


def capture(specs: list[tuple[str, str, int]], seconds: float, rate: int, channels: int) -> list[bytes]:
    """Record every port at once, one reader thread each, all started together."""
    import threading
    try:
        import serial
    except ImportError:
        raise SystemExit("pyserial is missing: pip install pyserial")

    opened = []
    for label, port, baud in specs:
        try:
            ser = serial.Serial(port, baud, timeout=0.2)
        except serial.SerialException as exc:
            for other in opened:
                other.close()
            raise SystemExit(f"cannot open {port} ({label}): {exc}\n"
                             "Close any other program that has the port open (terminal, flashing tool).")
        if hasattr(ser, "set_buffer_size"):
            ser.set_buffer_size(rx_size=1 << 20)
        opened.append(ser)

    received = [bytearray() for _ in specs]
    gate = threading.Barrier(len(specs) + 1)
    stop_at = [0.0]

    def reader(index: int) -> None:
        ser = opened[index]
        gate.wait()
        ser.reset_input_buffer()
        while time.monotonic() < stop_at[0]:
            chunk = ser.read(65536)
            if chunk:
                received[index] += chunk

    threads = [threading.Thread(target=reader, args=(i,), daemon=True) for i in range(len(specs))]
    for thread in threads:
        thread.start()
    expected = rate * channels * 2
    names = ", ".join(f"{label} on {port} at {baud}" for label, port, baud in specs)
    print(f"recording {seconds:g} s: {names} (a healthy stream is about {expected} bytes/s each)")
    start = time.monotonic()
    stop_at[0] = start + seconds
    gate.wait()
    mark = start
    last = [0] * len(specs)
    while any(thread.is_alive() for thread in threads):
        time.sleep(0.1)
        now = time.monotonic()
        if now - mark >= 1.0:
            cells = []
            for i, (label, _, _) in enumerate(specs):
                cells.append(f"{label} {len(received[i]) - last[i]:7d} B/s")
                last[i] = len(received[i])
            print(f"  {now - start:5.1f} s   " + "   ".join(cells))
            mark = now
    for ser in opened:
        ser.close()
    return [bytes(r) for r in received]


def split_channels(data: bytes, offset: int, count: int) -> list[array]:
    usable = (len(data) - offset) // (2 * count) * (2 * count)
    samples = array("h")
    samples.frombytes(data[offset:offset + usable])
    if sys.byteorder != "little":
        samples.byteswap()
    return [samples[i::count] for i in range(count)]


def level_of(channels: list[array]) -> float:
    total = 0
    seen = 0
    for chan in channels:
        step = max(1, len(chan) // 100000)
        part = chan[::step]
        total += sum(abs(s) for s in part)
        seen += len(part)
    return total / max(1, seen)


def find_data_channel(channels: list[array], frame: int) -> tuple[int, int, int] | None:
    """(channel, phase, frames) of the log data channel, if there is one."""
    best = None
    for index, chan in enumerate(channels):
        phases: dict[int, int] = {}
        for i, value in enumerate(chan):
            if value == STREAM_MAGIC:
                phases[i % frame] = phases.get(i % frame, 0) + 1
        if not phases:
            continue
        phase, hits = max(phases.items(), key=lambda kv: kv[1])
        # Every frame carries the magic. Misaligned audio can hit the value by
        # chance, but never in most frames at one phase.
        if hits >= max(10, len(chan) // frame // 2) and (best is None or hits > best[2]):
            best = (index, phase, hits)
    return best


def decode_stream(chan: array, phase: int, frame: int, rate: int):
    """VAD starts, VAD ends, log lines (time, text) and transfer errors from the data channel.

    A line gets the time of the frame that carried its first byte. The log
    waits in a queue until the next frame, so it trails the event by up to
    10 ms; the recogniser runs in its own task, so "[ASR] heard" comes a bit
    after the speech ends.
    """
    starts: list[float] = []
    ends: list[float] = []
    lines: list[tuple[float, str]] = []
    lost_frames = 0
    lost_lines = 0
    bad = 0
    pending = bytearray()
    first = None
    previous = None
    room = 2 * (frame - STREAM_HEAD)
    for p in range(phase, len(chan) - STREAM_HEAD + 1, frame):
        if chan[p] != STREAM_MAGIC:
            bad += 1
            continue
        word = chan[p + 1] & 0xFFFF
        seq = (word >> 8) & 0x7F
        flags = word & 0xFF
        count = chan[p + 2] & 0xFFFF
        if count > room:
            bad += 1
            continue
        t = p / rate
        if previous is not None:
            lost_frames += (seq - previous - 1) & 0x7F
        previous = seq
        if flags & FLAG_VAD_START:
            starts.append(t)
        if flags & FLAG_VAD_END:
            ends.append(t)
        if flags & FLAG_LOG_LOST:
            lost_lines += 1
        raw = bytearray()
        for value in chan[p + STREAM_HEAD:p + STREAM_HEAD + (count + 1) // 2]:
            value &= 0xFFFF
            raw.append(value & 0xFF)
            raw.append(value >> 8)
        for byte in raw[:count]:
            if first is None:
                first = t
            if byte == 0x0A:
                lines.append((first, pending.decode("utf-8", "replace").rstrip("\r")))
                pending.clear()
                first = None
            else:
                pending.append(byte)
    if pending:
        lines.append((first, pending.decode("utf-8", "replace").rstrip("\r") + "  (cut at the end)"))
    return starts, ends, lines, lost_frames, lost_lines, bad


def strip_vad_marks(samples: array, rate: int) -> tuple[array, list[float], list[float]]:
    """Remove the VAD marks the firmware writes into one channel (LOG_ENABLE 0).

    set_pcm_vad_mark_flag() (asr_process_callback.c) overwrites one 10 ms frame
    with +30000 where a VAD segment starts and with -30000 where it ends.
    Returns the samples with the marked frames set to 0, and the times (s) of
    the start and end marks.
    """
    clean = array("h", samples)
    starts: list[float] = []
    ends: list[float] = []
    count = len(samples)
    i = 0
    while i < count:
        value = samples[i]
        if value in (VAD_MARK_LEVEL, -VAD_MARK_LEVEL):
            j = i
            while j < count and samples[j] == value:
                j += 1
            if j - i >= VAD_MARK_MIN_RUN:
                (starts if value > 0 else ends).append(i / rate)
                for k in range(i, j):
                    clean[k] = 0
            i = j
        else:
            i += 1
    return clean, starts, ends


def draw_marks(samples: array, starts: list[float], ends: list[float], rate: int, frame: int) -> array:
    """The audio with each VAD start / end frame overwritten by +/-30000, like the firmware does."""
    marked = array("h", samples)
    for times, value in ((starts, VAD_MARK_LEVEL), (ends, -VAD_MARK_LEVEL)):
        for t in times:
            begin = int(round(t * rate))
            for i in range(begin, min(len(marked), begin + frame)):
                marked[i] = value
    return marked


def is_flat(block) -> bool:
    return len(block) > 0 and max(block) == min(block)


def muted_spans(samples: array, rate: int) -> list[tuple[float, float]]:
    """Stretches where every 10 ms frame holds one constant value.

    The SDK mutes the microphone while the chip plays a prompt
    (PAUSE_VOICE_IN_WITH_PLAYING), so the stream carries a constant there.
    """
    frame = rate // 100
    spans: list[list[int]] = []
    for begin in range(0, len(samples) - frame + 1, frame):
        if is_flat(samples[begin:begin + frame]):
            if spans and spans[-1][1] == begin:
                spans[-1][1] = begin + frame
            else:
                spans.append([begin, begin + frame])
    return [(s / rate, e / rate) for s, e in spans if e - s >= 30 * frame]


def vad_segments(starts: list[float], ends: list[float], duration: float) -> list[tuple[float, float, str]]:
    """Pair start and end marks into (start, end, label)."""
    events = sorted([(t, 1) for t in starts] + [(t, 0) for t in ends])
    out = []
    open_at = None
    for t, is_start in events:
        if is_start:
            if open_at is not None:
                out.append((open_at, t, "VAD (no end mark)"))
            open_at = t
        else:
            out.append((open_at if open_at is not None else 0.0, t,
                        "VAD" if open_at is not None else "VAD (started before the recording)"))
            open_at = None
    if open_at is not None:
        out.append((open_at, duration, "VAD (still open)"))
    return out


def find_ticks(samples: array, rate: int, muted: list[tuple[float, float]]) -> tuple[list[float], float, int]:
    """Short negative pulses that repeat at a fixed spacing.

    Returns all pulse times, the most common spacing (s) and how many pulses
    have a neighbour at that spacing.
    """
    n = len(samples)
    if n < rate:
        return [], 0.0, 0
    half = 32
    prefix = [0]
    for v in samples:
        prefix.append(prefix[-1] + v)
    mute = bytearray(n)
    for s, e in muted:
        for i in range(int(s * rate), min(n, int(e * rate) + rate // 10)):
            mute[i] = 1
    high = array("f", (0.0,) * n)
    for i in range(n):
        lo = max(0, i - half)
        hi = min(n, i + half)
        high[i] = samples[i] - (prefix[hi] - prefix[lo]) / (hi - lo)
    live = sorted(abs(high[i]) for i in range(0, n, 7) if not mute[i])
    if not live:
        return [], 0.0, 0
    threshold = max(8 * live[len(live) // 2], 400)
    ms = rate // 1000
    pulses: list[float] = []
    i = 20 * ms
    while i < n - 20 * ms:
        if not mute[i] and high[i] < -threshold and high[i] <= min(high[i - 2:i + 3]):
            # A tick stands alone: within 20 ms on each side (outside the
            # pulse itself) nothing reaches half its size. Speech does.
            around = max(max(abs(v) for v in high[i - 20 * ms:i - 3 * ms]),
                         max(abs(v) for v in high[i + 5 * ms:i + 20 * ms]))
            if around < -high[i] / 2:
                pulses.append(i / rate)
            i += 20 * ms
        else:
            i += 1
    best = (0, 0.0)
    for period_ms in range(80, 501):
        period = period_ms / 1000
        hits = 0
        for a, t in enumerate(pulses):
            for u in pulses[a + 1:a + 6]:
                if abs(u - t - period) < 0.004:
                    hits += 1
                    break
        if hits > best[0]:
            best = (hits, period)
    return pulses, best[1], best[0]


def window_levels(samples: array, rate: int) -> list[tuple[float, int]]:
    """(rms, peak) of each WINDOW_MS window, DC offset removed. Muted windows are skipped."""
    size = rate * WINDOW_MS // 1000
    out = []
    for begin in range(0, len(samples) - size + 1, size):
        block = samples[begin:begin + size]
        if is_flat(block):
            continue
        mean = sum(block) / size
        energy = sum((s - mean) * (s - mean) for s in block) / size
        peak = max(abs(s - mean) for s in block)
        out.append((math.sqrt(energy), int(peak)))
    return out


def report(name: str, samples: array, rate: int) -> dict | None:
    """Print the level figures of one channel and return them."""
    if not samples:
        print(f"{name}: no data")
        return None
    peak = max(max(samples), -min(samples))
    clipped = sum(1 for s in samples if s >= CLIP_LEVEL or s <= -CLIP_LEVEL)
    levels = window_levels(samples, rate)
    if not levels:
        print(f"{name}: no live audio (muted or shorter than {WINDOW_MS} ms)")
        return None
    ordered = sorted(levels)
    tenth = max(1, len(ordered) // 10)
    quiet = ordered[:tenth]
    loud = ordered[-tenth:]
    quiet_rms = sum(r for r, _ in quiet) / len(quiet)
    quiet_peak = max(p for _, p in quiet)
    loud_rms = sum(r for r, _ in loud) / len(loud)
    dc = sum(samples) / len(samples)

    print(f"{name}")
    print(f"  peak            {peak:6d}  {dbfs(peak):6.1f} dBFS")
    print(f"  clipped samples {clipped:6d}  {100.0 * clipped / len(samples):.3f} % of the capture")
    print(f"  quietest 10 %   rms {quiet_rms:7.1f} ({dbfs(quiet_rms):6.1f} dBFS), "
          f"peak {quiet_peak} (vendor limit with the microphone unplugged: {VENDOR_NOISE_LIMIT})")
    print(f"  loudest 10 %    rms {loud_rms:7.1f} ({dbfs(loud_rms):6.1f} dBFS)")
    if quiet_rms > 0:
        print(f"  loud over quiet {dbfs(loud_rms) - dbfs(quiet_rms):6.1f} dB")
    print(f"  DC offset       {dc:7.1f}")
    return {"peak": dbfs(peak), "clipped": clipped, "quiet": dbfs(quiet_rms), "loud": dbfs(loud_rms)}


def timeline(channels: list[array], rate: int) -> None:
    """One line per second: peak and rms of each channel ("muted" when constant)."""
    print("second   " + "   ".join(f"ch{i + 1} peak / rms dBFS" for i in range(len(channels))))
    seconds = min(len(c) for c in channels) // rate
    frame = rate // 100
    for sec in range(seconds):
        cells = []
        for chan in channels:
            block = chan[sec * rate:(sec + 1) * rate]
            live = array("h")
            for b in range(0, len(block), frame):
                part = block[b:b + frame]
                if not is_flat(part):
                    live.extend(part)
            if not live:
                cells.append("  muted         ")
                continue
            mean = sum(live) / len(live)
            rms = math.sqrt(sum((s - mean) * (s - mean) for s in live) / len(live))
            peak = max(abs(s - mean) for s in live)
            cells.append(f"{int(peak):6d} / {dbfs(rms):6.1f}")
        print(f"  {sec:4d}   " + "      ".join(cells))


def write_wav(path: Path, channels: list[array], rate: int) -> None:
    with wave.open(str(path), "wb") as wav:
        wav.setnchannels(len(channels))
        wav.setsampwidth(2)
        wav.setframerate(rate)
        interleaved = array("h", bytes(2 * len(channels[0]) * len(channels)))
        for i, chan in enumerate(channels):
            interleaved[i::len(channels)] = chan
        if sys.byteorder != "little":
            interleaved.byteswap()
        wav.writeframes(interleaved.tobytes())


class Tee:
    """Console output that is also kept, to be saved as report.txt."""

    def __init__(self, stream):
        self.stream = stream
        self.parts: list[str] = []

    def write(self, text: str) -> int:
        self.stream.write(text)
        self.parts.append(text)
        return len(text)

    def flush(self) -> None:
        self.stream.flush()


INDEX_HEADER = (f"{'recording':<44} {'seconds':>7} {'source':<6} {'peak_dB':>7} {'clipped':>7} "
                f"{'quiet_dB':>8} {'loud_dB':>7} {'VAD':>4} {'ticks_ms':>8} {'log':>5}\n")


def folder_name(stamp: str, note: str) -> str:
    safe = "".join(c if (c.isalnum() or c in "-_") else "_" for c in note.strip())
    return f"{stamp}_{safe}" if safe else stamp


def analyse(data: bytes, rate: int, nchannels: int, folder: Path, title: str,
            seconds: float | None) -> dict | None:
    """Measure one recording and write its folder. Returns the figures for index and compare."""
    tee = Tee(sys.stdout)
    sys.stdout = tee
    try:
        return _analyse(data, rate, nchannels, folder, title, seconds)
    finally:
        sys.stdout = tee.stream
        (folder / "report.txt").write_text("".join(tee.parts), encoding="utf-8")


def _analyse(data: bytes, rate: int, nchannels: int, folder: Path, title: str,
             seconds: float | None) -> dict | None:
    expected = rate * nchannels * 2
    print()
    print(f"======== {title}")
    if len(data) < expected // 2:
        print(f"only {len(data)} bytes received. Check: the firmware is streaming, chip TX is wired to "
              "adapter RX, the baud rate is right, and the adapter supports that rate.")
        return None
    if seconds is not None:
        # The bytes as they came, so a later version of this script can read them again.
        (folder / "stream.pcm").write_bytes(data)

    # The stream has no framing: a capture may start on the second byte of a
    # sample. The data channel's magic settles it; without one, the alignment
    # with the smaller level wins (misaligned audio is full-scale noise).
    frame = rate // 100
    candidates = [(offset, split_channels(data, offset, nchannels)) for offset in (0, 1)]
    offset, channels, data_ch = None, None, None
    for off, chans in candidates:
        found = find_data_channel(chans, frame) if len(chans) == 2 else None
        if found is not None and (data_ch is None or found[2] > data_ch[2]):
            offset, channels, data_ch = off, chans, found
    if channels is None:
        offset, channels = min(candidates, key=lambda c: level_of(c[1]))
    duration = len(channels[0]) / rate

    lines: list[tuple[float, str]] = []
    problems: list[str] = []
    if data_ch is not None:
        index, phase, _ = data_ch
        clean = channels[1 - index]
        starts, ends, lines, lost_frames, lost_lines, bad = decode_stream(channels[index], phase, frame, rate)
        kind = "log"
        source = "our firmware: audio + log (APP_MIC_STREAM_LOG)"
        marked = draw_marks(clean, starts, ends, rate, frame)
        analysed = [clean]
        if lost_frames:
            problems.append(f"{lost_frames} frames lost on the way: the times after each loss are early by 10 ms each")
        if lost_lines:
            problems.append(f"log lines dropped in {lost_lines} frames: the firmware's log queue was full")
        if bad:
            problems.append(f"{bad} frames without a valid header (damaged in transfer)")
    else:
        marks = [strip_vad_marks(c, rate) for c in channels]
        hit = [i for i, (_, s, e) in enumerate(marks) if s or e]
        if hit:
            index = hit[0]
            starts, ends = marks[index][1], marks[index][2]
            clean = channels[1 - index] if len(channels) == 2 else marks[index][0]
            marked = channels[index]
            analysed = [clean]
            kind = "audio"
            source = "our firmware: audio only (LOG_ENABLE 0), VAD marks in the audio"
        else:
            starts, ends = [], []
            marked = None
            analysed = channels
            kind = "vendor"
            source = "no VAD marks and no log (vendor capture firmware?)"

    if marked is not None:
        write_wav(folder / "audio.wav", [marked], rate)
        write_wav(folder / "audio_clean.wav", [clean], rate)
    else:
        write_wav(folder / "audio.wav", channels, rate)

    muted = muted_spans(analysed[0], rate)
    segments = vad_segments(starts, ends, duration)
    events: list[tuple[float, int, str]] = []
    for t in starts:
        events.append((t, 0, "---- VAD start"))
    for t in ends:
        events.append((t, 0, "---- VAD end"))
    for s, e in muted:
        events.append((s, 1, "---- mic muted (prompt playing)"))
        events.append((e, 1, "---- mic back on"))
    for t, text in lines:
        events.append((t, 2, text))
    # By time only: lines of one frame keep the order the firmware wrote them.
    events.sort(key=lambda ev: (ev[0], ev[1]))

    labels = [(s, e, text) for s, e, text in segments]
    labels += [(s, e, "mic muted (prompt playing)") for s, e in muted]
    labels += [(t, t, text) for t, text in lines]
    labels.sort(key=lambda lb: lb[0])
    with open(folder / "labels.txt", "w", encoding="utf-8") as f:
        for start, end, text in labels:
            f.write(f"{start:.6f}\t{end:.6f}\t{text}\n")
    with open(folder / "log.txt", "w", encoding="utf-8") as f:
        for t, _, text in events:
            f.write(f"{t:8.3f}  {text}\n")

    rate_in = len(data) / seconds if seconds else None
    print(f"{duration:.1f} s, {len(data)} bytes, byte alignment {offset}; {source}")
    if rate_in is not None and abs(rate_in - expected) > expected * 0.05:
        print(f"WARNING: {rate_in:.0f} bytes/s received, {expected} expected: bytes were lost or the "
              f"format is not 16-bit / {rate} Hz / {nchannels} channels.")
    for problem in problems:
        print("WARNING: " + problem)
    if events:
        print()
        print("time (s)  event")
        for t, _, text in events:
            print(f"{t:8.3f}  {text}")
    if segments:
        print()
        print("VAD segments (the recogniser also takes about 0.6 s before each start, the pre-roll):")
        for s, e, text in segments:
            print(f"  {s:6.2f} - {e:6.2f} s  {e - s:5.2f} s  {text}")
    _, period, regular = find_ticks(analysed[0], rate, muted)
    if regular >= 8:
        print(f"regular ticks: {regular} short pulses repeat every {period * 1000:.0f} ms "
              f"({1 / period:.1f} per second). Not speech: something periodic reaches the microphone input.")
    print()
    figures = None
    for index, chan in enumerate(analysed):
        result = report("microphone" if len(analysed) == 1 else f"channel {index + 1}", chan, rate)
        figures = figures or result
    print()
    timeline(analysed, rate)
    print()
    print(f"saved in {folder.resolve()}")
    files = [("audio.wav", "audio" + (", VAD start/end drawn in as +/-30000" if marked is not None else ""))]
    if marked is not None:
        files.append(("audio_clean.wav", "the same audio without the VAD marks, to listen to"))
    files += [("labels.txt", "Audacity: File > Import > Labels (VAD, mic muted, log lines)"),
              ("log.txt", "events and log lines with their time"),
              ("report.txt", "this output")]
    if (folder / "stream.pcm").exists():
        files.append(("stream.pcm", "the bytes as received; --from-file reads them again"))
    for name, what in files:
        print(f"  {name:<16} {what}")
    if figures is None:
        figures = {"peak": float("nan"), "clipped": 0, "quiet": float("nan"), "loud": float("nan")}
    return {"seconds": duration, "kind": kind, "segments": len(segments), "lines": len(lines),
            "ticks": f"{period * 1000:.0f}" if regular >= 8 else "-", "rate_in": rate_in, **figures}


def add_to_index(directory: Path, name: str, summary: dict) -> Path:
    index_path = directory / "index.txt"
    new_index = not index_path.exists()
    with open(index_path, "a", encoding="utf-8") as f:
        if new_index:
            f.write(INDEX_HEADER)
        f.write(f"{name:<44} {summary['seconds']:7.1f} {summary['kind']:<6} {summary['peak']:7.1f} "
                f"{summary['clipped']:7d} {summary['quiet']:8.1f} {summary['loud']:7.1f} "
                f"{summary['segments']:4d} {summary['ticks']:>8} {summary['lines']:5d}\n")
    return index_path


def main() -> int:
    parser = argparse.ArgumentParser(
        description="Record and measure the UART microphone stream of CI13LC chips, one or several at once. "
                    "Each recording gets its own folder inside --dir.")
    parser.add_argument("--port", action="append", default=[],
                        help="serial port to record, e.g. COM7; give it more than once to record several "
                             "boards at the same time. A label and a baud rate may be added: "
                             "mine=COM8  vendor=COM3:921600")
    parser.add_argument("--baud", type=int, default=921600, help="baud rate of ports given without one")
    parser.add_argument("--seconds", type=float, default=20.0)
    parser.add_argument("--rate", type=int, default=16000, help="sample rate of the stream")
    parser.add_argument("--channels", type=int, default=2)
    parser.add_argument("--dir", type=Path, default=Path("recordings"),
                        help="folder that collects the recordings (default: recordings, in the current folder)")
    parser.add_argument("--name", default="",
                        help="short note for the recording's folder name, e.g. gain20_mic_covered")
    parser.add_argument("--from-file", type=Path, default=None,
                        help="measure again a recording made earlier: stream.pcm, another raw .pcm, or a .wav")
    args = parser.parse_args()
    # Log lines hold Vietnamese text: never stop on a console that cannot show it.
    sys.stdout.reconfigure(errors="replace")
    stamp = f"{datetime.now():%Y%m%d_%H%M%S}"

    if args.from_file is not None:
        note = args.name
        if not note:
            # Measured again: keep the old folder's note (or the file name), without its time.
            source_name = (args.from_file.parent.name if args.from_file.name == "stream.pcm"
                           else args.from_file.stem)
            note = "_".join(p for p in (re.sub(r"^\d{8}_\d{6}_?", "", source_name), "again") if p)
        if args.from_file.suffix.lower() == ".wav":
            with wave.open(str(args.from_file), "rb") as src:
                args.channels = src.getnchannels()
                args.rate = src.getframerate()
                data = src.readframes(src.getnframes())
            keep_raw = None
        else:
            data = args.from_file.read_bytes()
            keep_raw = 0.0
        folder = args.dir / folder_name(stamp, note)
        folder.mkdir(parents=True, exist_ok=False)
        summary = analyse(data, args.rate, args.channels, folder, folder.name, keep_raw)
        if summary is None:
            return 1
        summary["rate_in"] = None
        index_path = add_to_index(args.dir, folder.name, summary)
        print(f"index    {index_path.resolve()}  (one line per recording, to compare them)")
        return 0

    if not args.port:
        parser.error("give --port COMx to record (more than once for several boards), "
                     "or --from-file to measure a saved recording")
    specs = [parse_port(p, args.baud) for p in args.port]
    if len({label for label, _, _ in specs}) != len(specs):
        parser.error("two ports have the same label: name them, e.g. --port mine=COM8 --port vendor=COM3")
    received = capture(specs, args.seconds, args.rate, args.channels)

    session = args.dir / folder_name(stamp, args.name)
    session.mkdir(parents=True, exist_ok=False)
    results = []
    for (label, port, baud), data in zip(specs, received):
        folder = session / label if len(specs) > 1 else session
        folder.mkdir(parents=True, exist_ok=True)
        summary = analyse(data, args.rate, args.channels, folder, f"{label} ({port}, {baud} baud)", args.seconds)
        if summary is not None:
            name = f"{session.name}/{label}" if len(specs) > 1 else session.name
            add_to_index(args.dir, name, summary)
        results.append((label, port, summary))

    if len(specs) > 1:
        rows = [f"{'board':<12} {'port':<6} {'bytes/s':>8} {'source':<6} {'peak_dB':>7} {'clipped':>7} "
                f"{'quiet_dB':>8} {'loud_dB':>7} {'loud-quiet':>10} {'VAD':>4} {'ticks_ms':>8} {'log':>5}"]
        for label, port, s in results:
            if s is None:
                rows.append(f"{label:<12} {port:<6} no usable data")
                continue
            rows.append(f"{label:<12} {port:<6} {s['rate_in']:8.0f} {s['kind']:<6} {s['peak']:7.1f} "
                        f"{s['clipped']:7d} {s['quiet']:8.1f} {s['loud']:7.1f} {s['loud'] - s['quiet']:10.1f} "
                        f"{s['segments']:4d} {s['ticks']:>8} {s['lines']:5d}")
        table = "\n".join(rows) + "\n"
        (session / "compare.txt").write_text(
            f"recorded together for {args.seconds:g} s\n" + table, encoding="utf-8")
        print()
        print("======== side by side (also in compare.txt)")
        print(table, end="")
        print(f"session  {session.resolve()}")
    print(f"index    {(args.dir / 'index.txt').resolve()}  (one line per recording, to compare them)")
    return 0 if all(s is not None for _, _, s in results) else 1


if __name__ == "__main__":
    sys.exit(main())
