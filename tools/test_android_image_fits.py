"""The Android guest image's room check (tools/android_image_fits.py): an image whose loaded segments, .bss included,
end past HALO_GUEST_IMAGE_RESERVE fails the build. 1.0.0-rc9's image was about 190 MB against a 64 MB room, and the
app stopped at start-up on every device."""
import struct
import sys
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parent))
import android_image_fits  # noqa: E402

ROOT = Path(__file__).resolve().parent.parent
HEADER = """
#if defined(HALO_SWITCH)
#define HALO_GUEST_IMAGE_BASE 0x3c000000u
#define HALO_GUEST_IMAGE_RESERVE 0x01000000u
#else
#define HALO_GUEST_IMAGE_BASE 0x88000000u
#define HALO_GUEST_IMAGE_RESERVE 0x0c000000u
#endif
"""


def elf_with(segments):
    """A 64-bit little-endian ELF file of program headers only: (type, address, memory size) each."""
    header = bytearray(64)
    header[:6] = b"\x7fELF\x02\x01"
    struct.pack_into("<Q", header, 0x20, 64)
    struct.pack_into("<HH", header, 0x36, 56, len(segments))
    table = bytearray()
    for kind, vaddr, memsz in segments:
        entry = bytearray(56)
        struct.pack_into("<I", entry, 0, kind)
        struct.pack_into("<Q", entry, 0x10, vaddr)
        struct.pack_into("<Q", entry, 0x28, memsz)
        table += entry
    return bytes(header + table)


def test_rc9_image_does_not_fit_the_old_room():
    # (1.0.0-rc9's segments: the last, .bss included, ended at 0x93d5a144)
    elf = elf_with([(1, 0x88000000, 0x30), (1, 0x8a380000, 0x99da144)])
    fits, line = android_image_fits.check(elf, HEADER.replace("0x0c000000u", "0x04000000u"))
    assert not fits and "past the room's end 0x8c000000" in line


def test_rc9_image_fits_192_mb():
    elf = elf_with([(1, 0x88000000, 0x30), (1, 0x8a380000, 0x99da144)])
    fits, line = android_image_fits.check(elf, HEADER)
    assert fits and "of 192 MB" in line


def test_only_loaded_segments_count():
    elf = elf_with([(1, 0x88000000, 0x1000), (6, 0xf0000000, 0x1000)])
    assert android_image_fits.check(elf, HEADER)[0]


def test_switch_values_are_not_android_ones():
    assert android_image_fits.android_room(HEADER) == (0x88000000, 0x0c000000)


def test_the_repo_header_room_ends_below_the_shield_jit_cache():
    # (ART put its JIT cache at 0x9726a000 on an Nvidia Shield TV: a room past it stops the app at start-up)
    base, reserve = android_image_fits.android_room(
        (ROOT / "port/android/include/halo_android_abi.h").read_text())
    assert base == 0x88000000 and base + reserve <= 0x9726a000 and reserve >= 0x0c000000
