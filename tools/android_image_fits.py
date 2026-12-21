#!/usr/bin/env python3
"""Whether the Android guest image fits the room the host reserves for it.

    python3 tools/android_image_fits.py build/android/halo_guest.elf port/android/include/halo_android_abi.h

The host reserves HALO_GUEST_IMAGE_RESERVE bytes at HALO_GUEST_IMAGE_BASE (port/android/host/host_memory.c) and refuses
an image whose loaded segments, .bss included, end past that room ("the guest image ... does not fit its range"): the
app then stops at start-up on every device. The build stages the image only when this check passes, so an image that
outgrew its room fails the build instead of the app.

Prints the image's end, the room's end and what is left; exits 1 when the image does not fit."""
import re
import struct
import sys
from pathlib import Path

PT_LOAD = 1


def loaded_range(elf: bytes):
    """The lowest address and the end of the highest loaded segment (its memory size: .bss counts) of a 64-bit
    little-endian ELF file."""
    if elf[:4] != b"\x7fELF" or elf[4] != 2 or elf[5] != 1:
        raise ValueError("not a 64-bit little-endian ELF file")
    phoff, = struct.unpack_from("<Q", elf, 0x20)
    phentsize, phnum = struct.unpack_from("<HH", elf, 0x36)
    low = high = None
    for index in range(phnum):
        offset = phoff + index * phentsize
        kind, = struct.unpack_from("<I", elf, offset)
        if kind != PT_LOAD:
            continue
        vaddr, = struct.unpack_from("<Q", elf, offset + 0x10)
        memsz, = struct.unpack_from("<Q", elf, offset + 0x28)
        low = vaddr if low is None else min(low, vaddr)
        high = vaddr + memsz if high is None else max(high, vaddr + memsz)
    if low is None:
        raise ValueError("no loaded segment")
    return low, high


def android_room(header: str):
    """HALO_GUEST_IMAGE_BASE and HALO_GUEST_IMAGE_RESERVE of the Android branch: the last definition of each (the
    header's Switch values come first, in its #if branch)."""
    def last(name):
        values = re.findall(r"#define\s+" + name + r"\s+(0x[0-9a-fA-F]+)u?", header)
        if not values:
            raise ValueError(f"{name} is not in the header")
        return int(values[-1], 16)
    return last("HALO_GUEST_IMAGE_BASE"), last("HALO_GUEST_IMAGE_RESERVE")


def check(elf: bytes, header: str):
    """(fits, the line to print)"""
    low, high = loaded_range(elf)
    base, reserve = android_room(header)
    if low < base:
        return False, f"android image: starts at {low:#x}, below the room at {base:#x}"
    room_end = base + reserve
    if high > room_end:
        return False, (f"android image: ends at {high:#x}, past the room's end {room_end:#x} by "
                       f"{(high - room_end) / 1048576:.1f} MB: raise HALO_GUEST_IMAGE_RESERVE "
                       f"(port/android/include/halo_android_abi.h)")
    return True, (f"android image: {(high - base) / 1048576:.1f} MB of {reserve / 1048576:.0f} MB, "
                  f"{(room_end - high) / 1048576:.1f} MB left")


def main(argv):
    if len(argv) != 3:
        print(__doc__.strip().splitlines()[2].strip(), file=sys.stderr)
        return 2
    fits, line = check(Path(argv[1]).read_bytes(), Path(argv[2]).read_text())
    print(line, file=sys.stdout if fits else sys.stderr)
    return 0 if fits else 1


if __name__ == "__main__":
    sys.exit(main(sys.argv))
