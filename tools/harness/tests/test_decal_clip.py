"""Exercise the decal submission code using vertices at and outside the viewport edge."""
import sys
from pathlib import Path

import pytest

sys.path.insert(0, str(Path(__file__).resolve().parents[2]))
from harness import build, function, inline, read, run


@pytest.mark.parametrize("case", ["mixed", "offscreen", "edge", "enclosing", "mirror", "no-projection"])
def test_decal_clip(case):
    renderer = read("source/rasterizer/xbox/rasterizer_xbox_decals.c")
    math = read("source/math/real_math.h")
    functions = [inline(math, name) for name in ("dot_product3d", "plane3d_distance_to_point")]
    # (the batch also has its immediate draw buffer: the mask and the vertices of twelve floats)
    functions.insert(0, "#define DECAL_IMMEDIATE_VERTICES 4096\n#define DECAL_IMMEDIATE_MASK 0\nstatic float decal_immediate_vertices[DECAL_IMMEDIATE_VERTICES][12];")
    functions += [function(renderer, name) for name in
                  ("decal_outside_window", "rasterizer_decals_draw_batch")]
    code = (("under_test.inc", "\n".join(functions)),)
    status, output = run(build("decal_clip", code), case)
    assert status == 0, output
