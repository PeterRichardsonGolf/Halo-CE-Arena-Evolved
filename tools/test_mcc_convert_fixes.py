"""tools/mcc_convert/fixes: the per-map and common fix scripts, run against a recording stand-in for invader-edit."""
from pathlib import Path
import subprocess

import pytest

FIXES = Path(__file__).resolve().parent / "mcc_convert" / "fixes"
CONVERT = Path(__file__).resolve().parent / "mcc_convert" / "convert.sh"

# a stand-in invader-edit: logs its arguments; -L prints the dump the test names in DUMP
STUB = """#!/bin/bash
printf '%s\\n' "$*" >> "$CALLS"
case " $* " in *" -L "*) cat "$DUMP";; esac
exit 0
"""


def run_fix(tmp_path, name, dump="", tags=()):
    (tmp_path / "bin").mkdir()
    stub = tmp_path / "bin" / "invader-edit"
    stub.write_text(STUB)
    stub.chmod(0o755)
    work = tmp_path / "work"
    for t in tags:
        (work / t).parent.mkdir(parents=True, exist_ok=True)
        (work / t).write_text("x")
    (work / "tags2").mkdir(parents=True, exist_ok=True)
    (work / "tags_src").mkdir(parents=True, exist_ok=True)
    (tmp_path / "dump.txt").write_text(dump)
    calls = tmp_path / "calls.txt"
    calls.write_text("")
    r = subprocess.run(["bash", "-c", f'set -e; . "{FIXES / name}"'], cwd=work, capture_output=True, text=True,
                       env={"PATH": "/usr/bin:/bin", "I": str(tmp_path / "bin"), "CALLS": str(calls),
                            "DUMP": str(tmp_path / "dump.txt")})
    return r, calls.read_text().splitlines(), (work / "fixes.log").read_text() if (work / "fixes.log").exists() else ""


def test_common_fixes_the_lens_flare_in_both_copies(tmp_path):
    lf = "tags2/vehicles/scorpion/headlights scorpion.lens_flare"
    r, calls, log = run_fix(tmp_path, "_common.sh", tags=[lf])
    assert r.returncode == 0, r.stderr
    assert len(calls) == 2
    assert calls[0].startswith("-t tags2 -S reflections[0].bitmap_index 0 ")
    assert calls[1].startswith("-t tags_src -S reflections[0].bitmap_index 0 ")
    assert log.startswith("mirrored:")


def test_common_does_nothing_without_the_scorpion(tmp_path):
    r, calls, log = run_fix(tmp_path, "_common.sh")
    assert r.returncode == 0 and calls == [] and log == ""


# invader-edit -L prints an array's size as name[count]: equipment[0] and weapons[0] are empty arrays, weapon_palette[10] has
# ten entries (the last, [9], is the empty one)
ARRIVAL_DUMP = "equipment[0] a\nweapons[0] b\nweapon_palette[10] c\n"


def test_arrival_erases_the_empty_palette_entries_highest_first(tmp_path):
    r, calls, log = run_fix(tmp_path, "arrival.sh", dump=ARRIVAL_DUMP)
    assert r.returncode == 0, r.stderr
    erased = [c.split("-E ")[1].split(" ")[0] for c in calls if " -E " in c]
    assert erased == ["equipment_palette[6]", "equipment_palette[6]", "equipment_palette[4]", "equipment_palette[4]",
                      "equipment_palette[3]", "equipment_palette[3]", "equipment_palette[2]", "equipment_palette[2]",
                      "weapon_palette[9]", "weapon_palette[9]"]
    assert sum("-t tags_src" in c for c in calls) == 5
    assert log.count("mirrored:") == 2


def test_arrival_refuses_a_map_with_equipment_instances(tmp_path):
    r, calls, log = run_fix(tmp_path, "arrival.sh", dump="weapons[0] a\nweapon_palette[10] b\n")
    assert r.returncode == 67 and "equipment instances exist" in r.stderr
    assert not [c for c in calls if " -E " in c]


def test_arrival_refuses_an_unexpected_weapon_palette(tmp_path):
    r, calls, log = run_fix(tmp_path, "arrival.sh", dump="equipment[0] a\nweapons[0] b\nweapon_palette[11] c\n")
    assert r.returncode == 67 and "weapon palette is not as expected" in r.stderr


def test_beryl_clears_six_dialogue_variants_in_both_copies(tmp_path):
    r, calls, log = run_fix(tmp_path, "beryl.sh")
    assert r.returncode == 0, r.stderr
    assert len(calls) == 12
    assert sum("-t tags_src" in c for c in calls) == 6
    assert all(f'dialogue_variants[{i}].dialogue' in " ".join(calls) for i in range(6))
    assert "mirrored:" in log


def test_no_remorse_clears_the_glass_specular_map(tmp_path):
    r, calls, log = run_fix(tmp_path, "no_remorse.sh")
    assert r.returncode == 0
    assert calls == ["-t tags2 -S specular_map  scenery/pyramid_light/shaders/led_shield.shader_transparent_glass"]


def test_convert_sources_the_common_fixes_after_the_map_fix():
    text = CONVERT.read_text()
    own = text.index('. "$S/fixes/$f.sh"')
    common = text.index('. "$S/fixes/_common.sh"')
    assert own < common < text.index('getsrc.py" "$sc"')
