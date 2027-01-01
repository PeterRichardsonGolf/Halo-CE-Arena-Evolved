"""Search and navigate a read-only catalogue without game data or a repository."""

from pathlib import Path
import sys

import pytest

sys.path.insert(0, str(Path(__file__).resolve().parents[2]))
from harness import CHECK_FAILED, build, function, mutated, read, run


def catalogue(fault=None):
    source = read("port/linux/game/community_maps.c")
    if fault:
        source = mutated(source, *fault)
    return build("community_maps", (("community_maps.h", read("port/linux/game/community_maps.h")),
                                    ("community_maps.c", source)), sources=("community_maps.c",))


@pytest.mark.parametrize("case", ["identity", "filter", "pages", "bounds"])
def test_catalogue(case):
    status, output = run(catalogue(), case)
    assert status == 0, output


def test_local_catalogue():
    cache = read("port/linux/game/cev/custom_edition_cache.c")
    code = function(cache, "custom_edition_download_valid")
    status, output = run(build("community_maps_local", (("under_test.inc", code),)), "scan")
    assert status == 0, output


def test_detects_lost_source():
    status, output = run(catalogue(("entry->source != filter->source", "0")), "identity")
    assert status == CHECK_FAILED, output
