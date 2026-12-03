"""Check that the firmware still fits in the 2 MB flash before packing.

The PACK tool lays the partitions out back to back from the start of code1,
each one rounded up to 4 KB, then the NV area (config.ini NV_addr) must stay
free. config.ini holds the layout of the last pack, so this recomputes it from
the files the next pack will take:

    code1 <- user_code/user_code.bin    command <- asr/asr.bin
    module <- dnn/dnn.bin               voice <- voice/voice.bin
    user_file <- user_file/user_file.bin

Usage: python check_flash.py <firmware dir>     (called by the makefile)
Exit 1 when the layout runs into NV, 0 otherwise.
"""

import configparser
import os
import sys

STEP = 0x1000

# partition name, config.ini path key, address key, size key
PARTS = [
    ("code1", "code1_path", None, "code1_size"),
    ("command", "asr_path", "command_addr", "command_size"),
    ("module", "dnn_path", "module_addr", "module_size"),
    ("voice", "voice_path", "voice_addr", "voice_size"),
    ("user_file", "user_file_path", "user_file_addr", "user_file_size"),
]


def round_up(n):
    return (n + STEP - 1) // STEP * STEP


def main():
    fw = sys.argv[1] if len(sys.argv) > 1 else "."
    ini = configparser.ConfigParser(inline_comment_prefixes=("#", ";"))
    try:
        with open(os.path.join(fw, "config.ini"), encoding="utf-8", errors="replace") as f:
            ini.read_file(f)
        pkg = ini["PACKAGE"]
        for _, path_key, _, _ in PARTS:
            os.path.getsize(os.path.join(fw, pkg[path_key]))
    except (OSError, KeyError, configparser.Error) as exc:
        # Missing input is not a full flash: say so and let the build go on.
        print("check_flash: skipped, %s" % exc)
        return 0

    def num(key):
        return int(pkg[key], 0)

    nv = num("NV_addr")
    flash = int(pkg.get("flash_size", "2"), 0) * 1024 * 1024
    start = num("command_addr") - num("code1_size")
    at = start
    print("check_flash: partition   file B    needs     was   (free in it)")
    for name, path_key, addr_key, size_key in PARTS:
        path = os.path.join(fw, pkg[path_key])
        size = os.path.getsize(path)
        need = round_up(size)
        was = num(size_key)
        moved = "" if (addr_key is None or num(addr_key) == at) else "  moves to 0x%X" % at
        print("check_flash: %-10s %8d  0x%06X  0x%06X  (%d)%s" % (name, size, need, was, need - size, moved))
        at += need
    free = nv - at
    print("check_flash: end 0x%06X, NV at 0x%06X, flash 0x%06X: %d B free before NV" % (at, nv, flash, free))
    code = os.path.getsize(os.path.join(fw, pkg["code1_path"]))
    print("check_flash: code grows to the next 4 KB step after %d more bytes" % (round_up(code + 1) - code - 1))
    if at > nv:
        print("check_flash: ERROR firmware does not fit: %d B over the NV area" % (at - nv))
        return 1
    return 0


if __name__ == "__main__":
    sys.exit(main())
