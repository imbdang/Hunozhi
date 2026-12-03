#!/usr/bin/env python3
"""Generate partition bins and pack a complete CI13162 firmware image.

Wraps vendor/sdk/tools/ci-tool-kit + lame. Does not flash the chip.

    python3 vendor/tools/pack_firmware.py
    python3 vendor/tools/pack_firmware.py --today
    python3 vendor/tools/pack_firmware.py --pack-only
    python3 vendor/tools/pack_firmware.py --gen-only
"""

from __future__ import annotations

import argparse
from collections import deque
import configparser
import math
import os
import re
import shutil
import stat
import struct
import subprocess
import sys
import tempfile
import wave
from array import array
from datetime import date
from pathlib import Path


ASR_HEAD = b"ver-1000"
DNN_HEADS = (b"MOD2", b"MOD3", b"MOD4", b"MOD6")
AC_MODEL_RE = re.compile(rb"<AC-MODEL> V\d{5}")

# Prompt conditioning before lame (see docs/note/voice_mp3_format.md).
VOICE_HPF_HZ = 200.0      # small speaker cannot reproduce below this; it only over-drives the cone
VOICE_TARGET_LUFS = -11.0  # every file (speech and beeps) this loud (ITU-R BS.1770); quiet ones are boosted, loud ones lowered.
                           # -14 until 2026-12-01; -11 is 3 dB louder, the limiter shaves more off the peaks
VOICE_MAX_GAIN_DB = 20.0   # never boost more than this (a near-silent file stays near-silent)
VOICE_PEAK_DBFS = -1.5     # limiter ceiling after the boost: headroom for MP3 decode overshoot
VOICE_LIMIT_MS = (2.0, 60.0)  # limiter look-ahead / release
VOICE_TRIM_THRESHOLD = 0.03   # silence = 10 ms windows below 3 % of the peak (and below ~-40 dBFS)
VOICE_TRIM_KEEP_MS = (20, 80)  # silence kept before / after the speech; the rest is cut to save flash
VOICE_LONG_TAIL_IDS = (70, 71)  # welcome / sleep (id % 100): their fading end keeps VOICE_LONG_TAIL_MS
VOICE_LONG_TAIL_MS = 300
VOICE_NO_TRIM_IDS = ("1000", "1001")  # beeps keep their exact length


def repo_paths() -> tuple[Path, Path, Path]:
    tools_dir = Path(__file__).resolve().parent
    vendor = tools_dir.parent
    return vendor / "firmware", vendor / "sdk", vendor / "sdk" / "tools"


def ensure_exec(path: Path) -> None:
    if not path.is_file():
        raise SystemExit(f"missing tool: {path}")
    mode = path.stat().st_mode
    path.chmod(mode | stat.S_IXUSR | stat.S_IXGRP | stat.S_IXOTH)


def run(cmd: list[str], cwd: Path, env: dict[str, str] | None = None) -> None:
    print("  $", " ".join(cmd))
    subprocess.run(cmd, cwd=str(cwd), env=env, check=True)


def bracket_files(directory: Path) -> list[Path]:
    return sorted(
        p for p in directory.iterdir()
        if p.is_file() and p.name.startswith("[") and "]" in p.name
    )


def ac_model(path: Path) -> str | None:
    data = path.read_bytes()
    match = AC_MODEL_RE.search(data)
    return match.group(0).decode("ascii") if match else None


def check_asr_dnn(fw: Path) -> None:
    asr_files = [p for p in bracket_files(fw / "asr") if p.suffix == ".dat"]
    dnn_files = bracket_files(fw / "dnn")
    if not asr_files or not dnn_files:
        raise SystemExit("asr/dnn source files with [id] names are missing")
    for asr in asr_files:
        head = asr.read_bytes()[:8]
        if head != ASR_HEAD:
            raise SystemExit(f"asr header {head!r} != ver-1000: {asr.name}")
    for dnn in dnn_files:
        head = dnn.read_bytes()[:4]
        if head not in DNN_HEADS:
            raise SystemExit(f"dnn header {head!r} not MOD2/3/4/6: {dnn.name}")
    for asr in asr_files:
        asr_flag = ac_model(asr)
        for dnn in dnn_files:
            dnn_flag = ac_model(dnn)
            print(f"  {asr.name} <--> {dnn.name}")
            if asr_flag and dnn_flag:
                print(f"  {asr_flag} <--> {dnn_flag}")
                if asr_flag != dnn_flag:
                    raise SystemExit(
                        f"asr/dnn AC-MODEL mismatch: {asr.name} vs {dnn.name}"
                    )


def lame_library_env() -> tuple[dict[str, str], tempfile.TemporaryDirectory[str] | None]:
    env = os.environ.copy()
    shim = tempfile.TemporaryDirectory(prefix="lame-shim-")
    linked = False
    try:
        listing = subprocess.check_output(["ldconfig", "-p"], text=True)
    except (OSError, subprocess.CalledProcessError):
        listing = ""
    for name in ("libncurses", "libtinfo"):
        match = re.search(rf"/[^\s]*{name}\.so\.6", listing)
        if match:
            Path(shim.name, f"{name}.so.5").symlink_to(match.group(0))
            linked = True
    if linked:
        env["LD_LIBRARY_PATH"] = shim.name + (
            os.pathsep + env["LD_LIBRARY_PATH"] if env.get("LD_LIBRARY_PATH") else ""
        )
        return env, shim
    shim.cleanup()
    return env, None


def step_asr(tk: Path, fw: Path) -> None:
    print("[1/6] asr.bin")
    run([str(tk), "merge", "asr-file", "-i", "asr"], cwd=fw)


def step_dnn(tk: Path, fw: Path) -> None:
    print("[2/6] dnn.bin")
    run([str(tk), "merge", "nn-file", "-i", "dnn", "-a", "asr"], cwd=fw)


def step_user_code(tk: Path, fw: Path) -> None:
    print("[3/6] user_code.bin")
    code = fw / "user_code" / "[0]code.bin"
    if not code.is_file():
        raise SystemExit(
            "missing user_code/[0]code.bin — build first: "
            "./vendor/project_file/build.sh"
        )
    run([str(tk), "merge", "user-file", "-i", "user_code"], cwd=fw)


def step_user_file(tk: Path, fw: Path) -> None:
    print("[4/6] user_file.bin")
    cmd_info = fw / "user_file" / "cmd_info"
    for stale in cmd_info.glob("*.bin"):
        stale.unlink()
    for stale in (fw / "user_file").glob("[60000]*.xls.bin"):
        stale.unlink()
    for stale in (fw / "user_file").glob("[60000]*.xlsx.bin"):
        stale.unlink()
    tables = [
        p for p in cmd_info.iterdir()
        if p.is_file()
        and "[60000]" in p.name
        and p.suffix.lower() in {".xls", ".xlsx"}
    ]
    if not tables:
        raise SystemExit("no [60000]*.xls(x) in user_file/cmd_info")
    cmd = [str(tk), "cmd-info", "-V2", "-i"]
    cmd.extend(str(p) for p in tables)
    run(cmd, cwd=fw)
    produced = list(cmd_info.glob("*.bin"))
    if not produced:
        raise SystemExit("cmd-info produced no .bin")
    for item in produced:
        shutil.copy2(item, fw / "user_file" / item.name)
    run([str(tk), "merge", "user-file", "-i", "user_file"], cwd=fw)


def highpass_zero_phase(x: list[float], fs: int, fc: float) -> list[float]:
    """2nd-order Butterworth high-pass run forward then backward (no phase shift)."""
    w0 = 2 * math.pi * fc / fs
    cos_w0 = math.cos(w0)
    alpha = math.sin(w0) / math.sqrt(2)
    a0 = 1 + alpha
    b0 = b2 = (1 + cos_w0) / 2 / a0
    b1 = -(1 + cos_w0) / a0
    a1 = -2 * cos_w0 / a0
    a2 = (1 - alpha) / a0

    def one_pass(seq: list[float]) -> list[float]:
        x1 = x2 = y1 = y2 = 0.0
        out = []
        for v in seq:
            y = b0 * v + b1 * x1 + b2 * x2 - a1 * y1 - a2 * y2
            x2, x1, y2, y1 = x1, v, y1, y
            out.append(y)
        return out

    return one_pass(one_pass(x)[::-1])[::-1]


def biquad(x: list[float], b: tuple[float, float, float], a: tuple[float, float]) -> list[float]:
    x1 = x2 = y1 = y2 = 0.0
    out = []
    for v in x:
        y = b[0] * v + b[1] * x1 + b[2] * x2 - a[0] * y1 - a[1] * y2
        x2, x1, y2, y1 = x1, v, y1, y
        out.append(y)
    return out


def loudness_lufs(x: list[float], fs: int) -> float:
    """ITU-R BS.1770: K-weighting, 400 ms blocks every 100 ms, -70 LUFS and -10 LU gates.
    x is in full-scale units (1.0 = 0 dBFS); a clip shorter than one block is one block."""
    k = math.tan(math.pi * 1681.974450955533 / fs)
    q = 0.7071752369554196
    vh = 10 ** (3.999843853973347 / 20)
    vb = vh ** 0.4996667741545416
    a0 = 1 + k / q + k * k
    y = biquad(x, ((vh + vb * k / q + k * k) / a0, 2 * (k * k - vh) / a0, (vh - vb * k / q + k * k) / a0),
               (2 * (k * k - 1) / a0, (1 - k / q + k * k) / a0))
    k = math.tan(math.pi * 38.13547087602444 / fs)
    q = 0.5003270373238773
    a0 = 1 + k / q + k * k
    y = biquad(y, (1.0, -2.0, 1.0), (2 * (k * k - 1) / a0, (1 - k / q + k * k) / a0))

    sums = [0.0]
    for v in y:
        sums.append(sums[-1] + v * v)
    block, step = int(0.4 * fs), int(0.1 * fs)
    if len(y) <= block:
        blocks = [sums[-1] / max(1, len(y))]
    else:
        blocks = [(sums[i + block] - sums[i]) / block for i in range(0, len(y) - block + 1, step)]
    lufs = lambda ms: -0.691 + 10 * math.log10(ms) if ms > 0 else -99.0
    kept = [ms for ms in blocks if lufs(ms) > -70]
    if not kept:
        return -99.0
    gate = lufs(sum(kept) / len(kept)) - 10
    kept = [ms for ms in kept if lufs(ms) > gate]
    return lufs(sum(kept) / len(kept))


def limit_peaks(x: list[float], fs: int, ceiling: float) -> list[float]:
    """Look-ahead peak limiter: the gain is already down when a peak arrives (no
    clipping), ramps over the look-ahead and recovers with the release time."""
    look = max(1, int(fs * VOICE_LIMIT_MS[0] / 1000))
    rel = 1 - math.exp(-1 / (fs * VOICE_LIMIT_MS[1] / 1000))
    need = [min(1.0, ceiling / abs(v)) if v != 0 else 1.0 for v in x]
    # lowest gain needed within +-look samples (sliding minimum)
    low = []
    window = deque()
    n = len(need)
    for i in range(n + look):
        if i < n:
            while window and need[window[-1]] >= need[i]:
                window.pop()
            window.append(i)
        j = i - look
        if j >= 0:
            while window[0] < j - look:
                window.popleft()
            low.append(need[window[0]])
    # average over look samples: a ramp that still stays at or under every peak's need
    sums = [0.0]
    for v in low:
        sums.append(sums[-1] + v)
    half = look // 2
    gain = 1.0
    out = []
    for i, v in enumerate(x):
        lo, hi = max(0, i - half), min(n, i + half + 1)
        target = (sums[hi] - sums[lo]) / (hi - lo)
        gain = target if target < gain else gain + (target - gain) * rel
        y = v * gain
        out.append(max(-ceiling, min(ceiling, y)))
    return out


def trim_silence(pcm: array, rate: int, tail_ms: int = VOICE_TRIM_KEEP_MS[1]) -> array:
    win = max(1, rate // 100)
    levels = [max(abs(v) for v in pcm[i:i + win]) for i in range(0, len(pcm), win)]
    limit = max(300, max(levels, default=0) * VOICE_TRIM_THRESHOLD)
    loud = [i for i, v in enumerate(levels) if v > limit]
    if not loud:
        return pcm
    start = max(0, loud[0] * win - rate * VOICE_TRIM_KEEP_MS[0] // 1000)
    end = min(len(pcm), (loud[-1] + 1) * win + rate * tail_ms // 1000)
    return pcm[start:end]


def condition_wav(src: Path, dst: Path, trim: bool = True, tail_ms: int = VOICE_TRIM_KEEP_MS[1]) -> None:
    with wave.open(str(src), "rb") as w:
        params = w.getparams()
        frames = w.readframes(params.nframes)
    if params.nchannels != 1 or params.sampwidth != 2:
        raise SystemExit(f"wav must be mono PCM 16-bit: {src.name}")
    pcm = array("h")
    pcm.frombytes(frames)
    if sys.byteorder == "big":
        pcm.byteswap()
    if trim:
        pcm = trim_silence(pcm, params.framerate, tail_ms)
    fs = params.framerate
    y = highpass_zero_phase([v / 32768.0 for v in pcm], fs, VOICE_HPF_HZ)
    # Every file, beeps too, at the same loudness, peaks held by the limiter.
    # The limiter takes some loudness off strong peaks: boost again by what is
    # missing, at most 3 rounds, so every file lands near the target.
    level = loudness_lufs(y, fs)
    boost = min(VOICE_MAX_GAIN_DB, VOICE_TARGET_LUFS - level) if level > -99 else 0.0
    dry = y
    for _ in range(3):
        gain = 10 ** (boost / 20)
        y = limit_peaks([v * gain for v in dry], fs, 10 ** (VOICE_PEAK_DBFS / 20))
        short = VOICE_TARGET_LUFS - loudness_lufs(y, fs)
        if short < 0.3 or boost >= VOICE_MAX_GAIN_DB:
            break
        boost = min(VOICE_MAX_GAIN_DB, boost + short)
    out = array("h", (max(-32768, min(32767, round(v * 32768.0))) for v in y))
    if sys.byteorder == "big":
        out.byteswap()
    with wave.open(str(dst), "wb") as w:
        w.setparams(params)
        w.writeframes(out.tobytes())


def step_voice(tk: Path, lame: Path, fw: Path, env: dict[str, str]) -> None:
    print("[5/6] voice.bin")
    voice = fw / "voice"
    mp3_dir = voice / "mp3"
    src_dir = voice / "src"
    mp3_dir.mkdir(exist_ok=True)
    if src_dir.is_dir():
        # Every mp3 is rebuilt from src: a renamed or deleted wav must not leave its old mp3 in voice.bin.
        for old in mp3_dir.iterdir():
            old.unlink()
        with tempfile.TemporaryDirectory(prefix="voice-") as tmp:
            # ASCII temp names: Windows lame.exe cannot open Vietnamese file names.
            tmp_wav = Path(tmp, "in.wav")
            tmp_mp3 = Path(tmp, "out.mp3")
            for wav in sorted(src_dir.glob("*.wav")):
                stem = wav.stem
                inner = stem[1:] if stem.startswith("[") else stem
                voice_id = inner.split("]", 1)[0] if "]" in inner else ""
                if voice_id == "65535":
                    dest = mp3_dir / f"{stem}.txt"
                    shutil.copy2(wav, dest)
                    print(f"  copy TTS param {dest.name}")
                else:
                    dest = mp3_dir / f"{stem}.mp3"
                    trim = voice_id not in VOICE_NO_TRIM_IDS
                    long_tail = voice_id.isdigit() and (int(voice_id) % 100) in VOICE_LONG_TAIL_IDS
                    condition_wav(wav, tmp_wav, trim, VOICE_LONG_TAIL_MS if long_tail else VOICE_TRIM_KEEP_MS[1])
                    print(f"  hpf {VOICE_HPF_HZ:.0f} Hz, "
                          f"{'trim, ' if trim else ''}{VOICE_TARGET_LUFS} LUFS, peak <= {VOICE_PEAK_DBFS} dBFS: {wav.name}")
                    run(
                        [
                            str(lame), "--silent", "--cbr", "-b16", "-t",
                            "-m", "m", "--resample", "16000", str(tmp_wav), str(tmp_mp3),
                        ],
                        cwd=fw,
                        env=env,
                    )
                    shutil.move(str(tmp_mp3), str(dest))
    if not any(mp3_dir.iterdir()):
        raise SystemExit("voice/mp3 is empty — add wav in voice/src or keep existing mp3")
    run([str(tk), "ID3-editor", "--input-dir", str(mp3_dir)], cwd=fw)
    run([str(tk), "merge", "user-file", "-i", str(mp3_dir), "-o", str(mp3_dir)], cwd=fw)
    shutil.move(str(mp3_dir / "mp3.bin"), str(voice / "voice.bin"))


def read_ini(path: Path) -> configparser.ConfigParser:
    parser = configparser.ConfigParser(interpolation=None)
    parser.optionxform = str
    parser.read(path, encoding="utf-8")
    return parser


CODE_BASE = 0x4000
PARTITION_TABLE_ADDR = 0x2000
TABLE_ENTRIES = ("user_code", "user_code2", "asr", "dnn", "voice", "user_file")


def parse_int(value: str) -> int:
    return int(value.split("#", 1)[0].strip(), 0)


def align_4k(size: int) -> int:
    return (size + 4095) // 4096 * 4096


def firmware_name(parser: configparser.ConfigParser) -> str:
    pkg = parser["PACKAGE"]
    return (
        f"{pkg['soft_name']}_V"
        f"{pkg['soft_version_1']}.{pkg['soft_version_2']}.{pkg['soft_version_3']}.bin"
    )


def partition_files(fw: Path) -> dict[str, Path]:
    return {
        "user_code": fw / "user_code" / "user_code.bin",
        "asr": fw / "asr" / "asr.bin",
        "dnn": fw / "dnn" / "dnn.bin",
        "voice": fw / "voice" / "voice.bin",
        "user_file": fw / "user_file" / "user_file.bin",
    }


def plan_layout(fw: Path, ini_path: Path) -> tuple[dict[str, int], dict[str, int]]:
    """Like PACK_UPDATE_TOOL Refresh, read only: 4K-round each bin, place without overlap."""
    parts = partition_files(fw)
    missing = [str(p) for p in parts.values() if not p.is_file()]
    if missing:
        raise SystemExit("missing inputs: " + ", ".join(missing))

    reserved = {name: align_4k(path.stat().st_size) for name, path in parts.items()}
    addrs = {"user_code": CODE_BASE}
    addrs["asr"] = addrs["user_code"] + reserved["user_code"]
    addrs["dnn"] = addrs["asr"] + reserved["asr"]
    addrs["voice"] = addrs["dnn"] + reserved["dnn"]
    addrs["user_file"] = addrs["voice"] + reserved["voice"]

    parser = read_ini(ini_path)
    nv_addr = parse_int(parser["PACKAGE"]["NV_addr"])
    nv_size = parse_int(parser["PACKAGE"]["NV_size"])
    user_end = addrs["user_file"] + reserved["user_file"]
    if user_end > nv_addr:
        raise SystemExit(
            f"flash full: user_file ends 0x{user_end:X} > NV 0x{nv_addr:X}, "
            f"{(user_end - nv_addr) // 1024} KB too much (voice.bin {parts['voice'].stat().st_size} B)"
        )
    if nv_addr + nv_size > parse_int(parser["PACKAGE"]["flash_size"]) * 1024 * 1024:
        raise SystemExit("NV overflows flash_size")

    chain = [
        ("user_code", addrs["user_code"], reserved["user_code"]),
        ("asr", addrs["asr"], reserved["asr"]),
        ("dnn", addrs["dnn"], reserved["dnn"]),
        ("voice", addrs["voice"], reserved["voice"]),
        ("user_file", addrs["user_file"], reserved["user_file"]),
        ("nv", nv_addr, nv_size),
    ]
    print("[refresh] 4K reserved sizes, no overlap:")
    prev_end = 0
    for name, start, size in chain:
        end = start + size
        if start < prev_end:
            raise SystemExit(f"overlap at {name}: 0x{start:X} < previous end 0x{prev_end:X}")
        print(f"  {name:10} 0x{start:06X} + 0x{size:X} -> 0x{end:06X}")
        prev_end = end
    print(f"  free before NV: {(nv_addr - user_end) // 1024} KB")
    return addrs, reserved


def refresh_layout(fw: Path, ini_path: Path) -> tuple[dict[str, int], dict[str, int]]:
    """plan_layout(), then write the addresses into config.ini like the tool's Refresh."""
    addrs, reserved = plan_layout(fw, ini_path)
    updates = {
        "code1_size": reserved["user_code"],
        "command_addr": addrs["asr"],
        "command_size": reserved["asr"],
        "module_addr": addrs["dnn"],
        "module_size": reserved["dnn"],
        "voice_addr": addrs["voice"],
        "voice_size": reserved["voice"],
        "user_file_addr": addrs["user_file"],
        "user_file_size": reserved["user_file"],
    }
    text = ini_path.read_text(encoding="utf-8")
    for key, value in updates.items():
        text, n = re.subn(rf"(?m)^{key}=.*$", f"{key}=0x{value:X}", text, count=1)
        if n != 1:
            raise SystemExit(f"could not refresh {key} in {ini_path}")
    ini_path.write_text(text, encoding="utf-8")
    return addrs, reserved


def parse_fw2_table(data: bytes) -> dict[str, tuple[int, int]]:
    if len(data) < PARTITION_TABLE_ADDR + 278:
        raise SystemExit("packed image has no FW2 table at 0x2000")
    off = PARTITION_TABLE_ADDR + 166
    table: dict[str, tuple[int, int]] = {}
    for name in TABLE_ENTRIES:
        _ver, offset, size, _crc, _st = struct.unpack_from("<IIIIB", data, off)
        table[name] = (offset, size)
        off += 17
    return table


def verify_packed_image(image: Path, sources: dict[str, Path]) -> None:
    """Fail if table address does not contain that partition's exact bytes."""
    data = image.read_bytes()
    table = parse_fw2_table(data)
    errors: list[str] = []
    prev_end = 0
    for name in ("user_code", "asr", "dnn", "voice", "user_file"):
        offset, size = table[name]
        if offset == 0xFFFFFFFF:
            continue
        src = sources[name].read_bytes()
        if offset < prev_end:
            errors.append(f"{name} table 0x{offset:X} overlaps previous end 0x{prev_end:X}")
        if size < len(src):
            errors.append(f"{name} table size 0x{size:X} < file {len(src)}")
        payload = data[offset : offset + len(src)]
        if payload != src:
            found = data.find(src[: min(64, len(src))])
            errors.append(
                f"{name} table@0x{offset:X} does not hold the bin "
                f"(found head at 0x{found:X})"
            )
        else:
            print(f"  verify {name:10} table@0x{offset:06X} == {sources[name].name} OK")
        prev_end = offset + size
    if errors:
        raise SystemExit("PACK VERIFY FAILED — not safe to flash:\n  " + "\n  ".join(errors))


def bump_version(ini_path: Path, version: str) -> str:
    parts = version.split(".")
    if len(parts) != 3 or not all(p.isdigit() for p in parts):
        raise SystemExit(f"version must be A.B.C, got {version!r}")
    text = ini_path.read_text(encoding="utf-8")
    for key, value in (
        ("soft_version_1", parts[0]),
        ("soft_version_2", parts[1]),
        ("soft_version_3", parts[2]),
    ):
        text, n = re.subn(rf"(?m)^{key}=\d+", f"{key}={value}", text, count=1)
        if n != 1:
            raise SystemExit(f"could not update {key} in {ini_path}")
    parser = configparser.ConfigParser(interpolation=None)
    parser.optionxform = str
    parser.read_string(text)
    name = firmware_name(parser)
    text, n = re.subn(r"(?m)^firmware-path=.*$", f"firmware-path=./{name}", text, count=1)
    if n != 1:
        raise SystemExit(f"could not update firmware-path in {ini_path}")
    ini_path.write_text(text, encoding="utf-8")
    print(f"  config.ini version -> {version}  output {name}")
    return name


def crc16_ccitt(data: bytes, crc: int = 0) -> int:
    for byte in data:
        crc ^= byte << 8
        for _ in range(8):
            crc = ((crc << 1) ^ 0x1021) & 0xFFFF if crc & 0x8000 else (crc << 1) & 0xFFFF
    return crc


def step_pack(tk: Path, fw: Path) -> Path:
    """Splices bins into the official PACK_UPDATE_TOOL image.

    Linux `ci-tool-kit mf` writes table addresses that do not match payload
    offsets (off-by-one + 4K shift). That image bricks the chip. The official
    `.tool.bin` sample is the layout source of truth.
    """
    del tk
    print("[6/6] refresh + splice into official tool image + verify")
    parts = partition_files(fw)
    addrs, reserved = refresh_layout(fw, fw / "config.ini")
    ini = read_ini(fw / "config.ini")
    pkg = ini["PACKAGE"]
    name = firmware_name(ini)
    template = fw / f"{pkg['soft_name']}_V{pkg['soft_version_1']}.{pkg['soft_version_2']}.{pkg['soft_version_3']}.tool.bin"
    if not template.is_file():
        template = fw / "GavitCWSL_V26.08.14.tool.bin"
    if not template.is_file():
        raise SystemExit("missing official sample *.tool.bin — restore from git before packing")

    image = bytearray(template.read_bytes())
    table = parse_fw2_table(bytes(image))
    # Official offsets from the sample; refresh only checks reserved windows.
    official = {
        "user_code": table["user_code"][0],
        "asr": table["asr"][0],
        "dnn": table["dnn"][0],
        "voice": table["voice"][0],
        "user_file": table["user_file"][0],
    }
    for name_p, start in official.items():
        if start != addrs[name_p]:
            print(f"  note {name_p}: refresh 0x{addrs[name_p]:X} vs tool 0x{start:X} — using tool offset")

    end = official["user_file"]
    for name_p in ("user_code", "asr", "dnn", "voice", "user_file"):
        src = parts[name_p].read_bytes()
        start = official[name_p]
        window = reserved[name_p]
        if len(src) > window:
            raise SystemExit(f"{name_p} {len(src)} exceeds reserved 0x{window:X}")
        need = start + window
        if len(image) < need:
            image.extend(b"\xff" * (need - len(image)))
        image[start : start + window] = b"\xff" * window
        image[start : start + len(src)] = src
        crc = crc16_ccitt(src)
        idx = {"user_code": 0, "asr": 2, "dnn": 3, "voice": 4, "user_file": 5}[name_p]
        entry = PARTITION_TABLE_ADDR + 166 + idx * 17
        struct.pack_into("<I", image, entry + 4, start)
        struct.pack_into("<I", image, entry + 8, len(src))
        struct.pack_into("<I", image, entry + 12, crc)
        image[entry + 16] = 0xF0 if name_p == "user_code" else 0x00
        print(f"  splice {name_p:10} @0x{start:06X} size={len(src)} crc=0x{crc:04X}")
        end = start + len(src)

    # Keep image end at last user_file byte, like the official packer.
    image = image[:end]
    table_bytes = image[PARTITION_TABLE_ADDR : PARTITION_TABLE_ADDR + 276]
    checksum = sum(table_bytes) & 0xFFFF
    struct.pack_into("<H", image, PARTITION_TABLE_ADDR + 276, checksum)

    out = fw / name
    tool_ref = template.resolve()
    if out.resolve() == tool_ref:
        out = fw / f"{pkg['soft_name']}_V{pkg['soft_version_1']}.{pkg['soft_version_2']}.{pkg['soft_version_3']}.packed.bin"
    out.write_bytes(image)
    verify_packed_image(out, parts)
    print(f"DONE  {out}  ({out.stat().st_size} bytes)  verified vs bins + no overlap")
    return out


def parse_args() -> argparse.Namespace:
    parser = argparse.ArgumentParser(
        description="Gen asr/dnn/user_code/user_file/voice bins and pack firmware."
    )
    parser.add_argument("--firmware-dir", type=Path, default=None)
    parser.add_argument("--skip-check", action="store_true")
    parser.add_argument("--skip-asr", action="store_true")
    parser.add_argument("--skip-dnn", action="store_true")
    parser.add_argument("--skip-user-code", action="store_true")
    parser.add_argument("--skip-user-file", action="store_true")
    parser.add_argument("--skip-voice", action="store_true")
    parser.add_argument("--pack-only", action="store_true",
                        help="only make-firmware from existing partition bins")
    parser.add_argument("--gen-only", action="store_true",
                        help="generate partition bins, do not pack")
    parser.add_argument("--today", action="store_true",
                        help="set soft_version to today's YY.MM.DD")
    parser.add_argument("--set-version", default=None, metavar="YY.MM.DD")
    return parser.parse_args()


def main() -> int:
    args = parse_args()
    fw, _sdk, tools = repo_paths()
    if args.firmware_dir is not None:
        fw = args.firmware_dir.resolve()
    tool_suffix = ".exe" if os.name == "nt" else ""
    tk = tools / f"ci-tool-kit{tool_suffix}"
    lame = tools / f"lame{tool_suffix}"
    ensure_exec(tk)
    ensure_exec(lame)

    if args.today and args.set_version:
        raise SystemExit("use either --today or --set-version")
    if args.today:
        today = date.today()
        bump_version(fw / "config.ini", f"{today:%y}.{today:%m}.{today:%d}")
    elif args.set_version:
        bump_version(fw / "config.ini", args.set_version)

    env, shim = lame_library_env()
    try:
        if not args.pack_only:
            if not args.skip_check:
                print("[0/6] asr/dnn header + AC-MODEL check")
                check_asr_dnn(fw)
            if not args.skip_asr:
                step_asr(tk, fw)
            if not args.skip_dnn:
                step_dnn(tk, fw)
            if not args.skip_user_code:
                step_user_code(tk, fw)
            if not args.skip_user_file:
                step_user_file(tk, fw)
            if not args.skip_voice:
                step_voice(tk, lame, fw, env)
        if not args.gen_only:
            step_pack(tk, fw)
        else:
            plan_layout(fw, fw / "config.ini")
            print("DONE  partition bins only (no make-firmware)")
    except subprocess.CalledProcessError as exc:
        print(f"FAILED  exit {exc.returncode}: {' '.join(exc.cmd)}", file=sys.stderr)
        return exc.returncode or 1
    finally:
        if shim is not None:
            shim.cleanup()
    return 0


if __name__ == "__main__":
    sys.exit(main())
