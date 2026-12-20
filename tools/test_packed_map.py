"""Runs the C tests of maps packed with zstd (port/android/host/packed_map.c)
with the build machine's C compiler, beside the hosts' Zstandard
(port/android/host/host_zstd.c)."""
import shutil
import subprocess
from pathlib import Path

import pytest

ROOT = Path(__file__).resolve().parent.parent
HOST = ROOT / "port" / "android" / "host"


def compiler():
    """Finds a C compiler on the build machine: clang, cc or gcc, or None."""
    for name in ("clang", "cc", "gcc"):
        path = shutil.which(name)
        if path:
            return path
    return None


def test_packed_map(tmp_path):
    """Builds the unit with its tests, warnings as errors (Zstandard's own
    unit without), and runs them."""
    cc = compiler()
    if not cc:
        pytest.skip("no C compiler")
    objects = []
    for source, warnings in ((HOST / "host_zstd.c", ["-w"]),
                             (HOST / "packed_map.c", ["-Wall", "-Wextra", "-Werror"]),
                             (ROOT / "port" / "android" / "tests" / "packed_map_test.c",
                              ["-Wall", "-Wextra", "-Werror"])):
        obj = tmp_path / (source.stem + ".o")
        build = subprocess.run([cc, "-std=c11", "-O2", *warnings, "-c", str(source), "-o", str(obj)],
                               capture_output=True, text=True)
        assert build.returncode == 0, build.stdout + build.stderr
        objects.append(str(obj))
    binary = tmp_path / "packed_map_test"
    link = subprocess.run([cc, *objects, "-o", str(binary)], capture_output=True, text=True)
    assert link.returncode == 0, link.stdout + link.stderr
    result = subprocess.run([str(binary)], capture_output=True, text=True, timeout=300)
    assert result.returncode == 0, result.stdout + result.stderr
