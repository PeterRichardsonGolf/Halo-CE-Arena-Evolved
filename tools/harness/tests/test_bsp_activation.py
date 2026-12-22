"""A camera cluster expires on a successful BSP change and survives rollback."""
import sys
from pathlib import Path

import pytest

sys.path.insert(0, str(Path(__file__).resolve().parents[2]))
from harness import build, function, read, run


# Upstream's Custom Edition first-bsp refusal (custom_edition_cache_error) is not in scenario_switch_structure_bsp, and
# its loader is not linked: custom_edition_cache_tags_loaded is stubbed FALSE (port/linux/game/ae_ce152_glue.c:170).
CE_FIRST = pytest.param("ce-first", marks=pytest.mark.skip(
    reason="scenario_switch_structure_bsp (source/scenario/scenario.c:1303) has no Custom Edition first-bsp refusal; "
           "upstream's loader is not linked (port/linux/game/ae_ce152_glue.c:170)"))


@pytest.mark.parametrize("case", ["switch", "recover", "object", CE_FIRST, "mcc-first", "ce-recover"])
def test_activation_at_reconnect(case):
    objects = read("source/objects/objects.c")
    code = "\n".join((function(objects, "object_pvs_clear"),
                      function(objects, "objects_clear_activating_cluster"),
                      function(read("source/scenario/scenario.c"), "scenario_switch_structure_bsp")))
    status, output = run(build("bsp_activation", (("under_test.inc", code),)), case)
    assert status == 0, output
