"""tools/ae_merge_damage.py catches what it is for, on scratch sources (negative controls): a lost `break;`, a call
nothing declares; and its baseline is readable (no Windows-style paths)."""
import shutil
import sys
from pathlib import Path

import pytest

sys.path.insert(0, str(Path(__file__).resolve().parent))
import ae_merge_damage  # noqa: E402

CLANG = shutil.which("clang")

SWITCH_OK = "int f(int x)\n{\n\tint r = 0;\n\tswitch (x)\n\t{\n\tcase 1:\n\t\tr = 1;\n\t\tbreak;\n\tcase 2:\n\t\tr = 2;\n\t\tbreak;\n\t}\n\treturn r;\n}\n"


def kinds(tmp_path, source, std="gnu11"):
    unit = tmp_path / "unit.c"
    unit.write_text(source)
    entry = {"directory": str(tmp_path), "command": f"{CLANG} -std={std} -Wno-everything -c unit.c -o unit.o"}
    found, code = ae_merge_damage.check_unit(entry)
    assert code == 0
    return {kind for _, kind, _ in found}


@pytest.mark.skipif(CLANG is None, reason="no clang")
def test_clean_switch_passes(tmp_path):
    assert kinds(tmp_path, SWITCH_OK) == set()


@pytest.mark.skipif(CLANG is None, reason="no clang")
def test_lost_break_is_caught(tmp_path):
    damaged = SWITCH_OK.replace("\t\tr = 1;\n\t\tbreak;\n", "\t\tr = 1;\n", 1)
    assert damaged != SWITCH_OK
    assert "-Wimplicit-fallthrough" in kinds(tmp_path, damaged)


@pytest.mark.skipif(CLANG is None, reason="no clang")
def test_call_nothing_declares_is_caught(tmp_path):
    source = "int g(double d)\n{\n\treturn isfinite_missing(d);\n}\n"
    assert "-Wimplicit-function-declaration" in kinds(tmp_path, source, std="gnu89")


def test_baselines_have_no_backslash_paths():
    for baseline in (ae_merge_damage.BASELINE,):
        if baseline.exists():
            bad = [l for l in baseline.read_text().splitlines() if not l.startswith("#") and "\\" in l.split(" | ")[0]]
            assert not bad, f"{baseline.name}: windows-style paths: {bad}"
