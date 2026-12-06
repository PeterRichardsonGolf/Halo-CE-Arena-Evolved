"""Runs the C tests of the host's map packer (port/android/host/host_packed_maps.c)
with the build machine's C compiler, beside the packed maps' format
(packed_map.c), the hosts' Zstandard (host_zstd.c) and zlib, the port's
inflate with the build machine's deflate for the test's own Xbox maps."""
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


def test_packed_maps(tmp_path):
    """Builds the packer with its tests and runs them on folders of its own."""
    cc = compiler()
    if not cc:
        pytest.skip("no C compiler")
    zstd = tmp_path / "host_zstd.o"
    subprocess.run([cc, "-std=c11", "-O2", "-w", "-c", str(HOST / "host_zstd.c"), "-o", str(zstd)], check=True)
    binary = tmp_path / "packed_maps_test"
    # (the build machine's zlib, unprefixed: the test deflates; zlib_prefixed.h's
    # names become its own)
    build = subprocess.run(
        [cc, "-std=gnu11", "-D_GNU_SOURCE", "-O1", "-Wall", "-Wextra", "-Werror", "-Wno-unused-function",
         f"-I{HOST}", f"-I{ROOT / 'port' / 'android' / 'include'}", f"-I{ROOT / 'port' / 'linux' / 'src'}",
         f"-I{ROOT / 'tools' / 'tests' / 'packed_maps_zlib'}",
         str(ROOT / "port" / "android" / "tests" / "packed_maps_test.c"), str(HOST / "packed_map.c"), str(zstd),
         # (map sharing's BLAKE2b, for an Xbox map's versions)
         str(ROOT / "port" / "third_party" / "monocypher" / "monocypher.c"),
         "-o", str(binary), "-lz", "-lpthread"],
        capture_output=True, text=True)
    assert build.returncode == 0, build.stdout + build.stderr
    result = subprocess.run([str(binary), str(tmp_path)], capture_output=True, text=True, timeout=600)
    assert result.returncode == 0, result.stdout + result.stderr
