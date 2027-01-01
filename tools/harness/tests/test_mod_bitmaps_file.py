"""A mod's .bitmap file: what of it is taken, what is refused, and that the map's bitmap comes back."""
import re
import sys
from pathlib import Path

import pytest

sys.path.insert(0, str(Path(__file__).resolve().parents[2]))
from harness import CHECK_FAILED, build, enum_with, function, mutated, read, run, structure  # noqa: E402


def generated(fault=None):
    mods = read("port/linux/game/mod_bitmaps.c").replace(" /* AE hook */", "")  # (function() wants a bare signature)
    shared = read("port/linux/game/mods.c")
    header = read("source/bitmaps/bitmap_group.h")
    defines = "\n".join(re.findall(r"^#define (?:\w+_SIZE|BITMAP_TAG_VERSION|TAG_FILE_EXTENSION|MAXIMUM_\w+) .*$",
                                   mods, re.M))
    defines += "\n" + "\n".join(re.findall(r"^#define MOD_TAG_FILE_\w+ .*$", read("port/linux/game/mods.h"), re.M))
    types = "\n".join(structure(header, name) for name in
                      ("bitmap_data", "bitmap_group_sprite", "bitmap_group_sequence", "bitmap_group"))
    types += "\n" + "\n".join(enum_with(mods, member) for member in
                              ("_bitmap_type_2d,", "_bitmap_format_dxt1", "_bitmap_cached_bit", "_bitmap_group_type_sprites"))
    types += "\n" + "\n".join(structure(mods, name) for name in ("mod_bitmap", "mod_bitmap_override"))
    code = "\n".join(function(shared, name) for name in
                     ("mods_read_be16", "mods_read_be32", "mods_read_short", "mods_read_real", "mods_in_file",
                      "mods_finite_real", "mods_tag_file_header_valid"))
    code += "\n" + "\n".join(function(mods, name) for name in
                             ("mod_bitmap_free", "power_of_two", "floor_log2_of", "format_known", "bitmap_data_read",
                              "difference", "hud_scale_find", "mod_bitmap_new", "bitmap_has_flag_team_layout",
                              "override_get", "bitmap_unplug", "bitmap_plug", "bitmap_kept", "mod_bitmaps_update",
                              "mod_bitmaps_replace"))
    if fault:
        code = mutated(code, *fault)
    return (("defines.inc", defines), ("types.inc", types), ("under_test.inc", code))


CASES = ["accept", "header", "truncated", "trailing", "counts", "sprites", "pixels", "bitmap", "layout", "flags",
         "restore", "kept"]


@pytest.mark.parametrize("case", CASES)
def test_mod_bitmap_file(case):
    status, output = run(build("mod_bitmaps_file", generated(), ("-Wno-unused-but-set-variable",)), case)
    assert status == 0, output


@pytest.mark.parametrize("case, fault", [
    ("trailing", ("if (tail_cursor != tail_size)", "if (0)")),
    ("sprites", ("if (count > MAXIMUM_SPRITES_PER_SEQUENCE)", "if (0)")),
    ("flags", ("group->flags = (group->flags & ~(", "group->flags = (group->flags | (")),
    ("restore", ("memcpy(bitmap_group_get(tag_index), &override->map_group, sizeof(override->map_group));", ";")),
])
def test_negative_control(case, fault):
    status, output = run(build("mod_bitmaps_file", generated(fault), ("-Wno-unused-but-set-variable",)), case)
    assert status != 0, output
