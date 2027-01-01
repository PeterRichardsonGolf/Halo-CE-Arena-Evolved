"""A downloaded map's script restrictions outlive its being moved between folders or renamed."""

import sys
from pathlib import Path

import pytest

sys.path.insert(0, str(Path(__file__).resolve().parents[2]))
from harness import CHECK_FAILED, build, function, mutated, read, run  # noqa: E402

# AE hook: Arena Evolved keeps its own list of downloaded maps (ae_downloaded_maps_rules.c, ae_downloaded_maps_rules_test.c)
pytestmark = pytest.mark.skipif("downloaded_maps_list_path(" not in read("port/linux/game/map_share.c"),
                                reason="map_share.c is Arena Evolved's: its list of downloaded maps has its own unit test")

FUNCTIONS = ("downloaded_maps_list_path", "downloaded_maps_file_name", "downloaded_maps_list_contains",
             "downloaded_maps_in_folder", "downloaded_maps_listed", "downloaded_maps_append", "downloaded_maps_mark",
             "map_share_preserve_download")


def outcome(tmp_path, fault=None):
    (tmp_path / "maps/Zulu").mkdir(parents=True)
    source = read("port/linux/game/map_share.c")
    code = "\n".join(function(source, name) for name in FUNCTIONS)
    if fault:
        code = mutated(code, *fault)
    return run(build("downloaded_maps", (("under_test.inc", code),)), "", cwd=tmp_path)


@pytest.mark.skipif(sys.platform == "win32", reason="the test's file calls are POSIX's")
def test_restrictions_follow_the_map(tmp_path):
    status, output = outcome(tmp_path)
    assert status == 0, output


@pytest.mark.skipif(sys.platform == "win32", reason="the test's file calls are POSIX's")
@pytest.mark.parametrize("fault", [
    ("!downloaded_maps_listed(from) || downloaded_maps_mark(to)", "TRUE"),
    ("(size_t)(downloaded_maps_file_name(map_path) - map_path) > prefix", "FALSE"),
])
def test_negative_control(tmp_path, fault):
    status, output = outcome(tmp_path, fault)
    assert status == CHECK_FAILED, output
