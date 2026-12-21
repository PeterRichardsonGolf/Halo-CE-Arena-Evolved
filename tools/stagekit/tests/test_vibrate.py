"""scenarios/vibrate.c: a Custom Edition map's startup script calls Halo PC's player_effect_set_max_vibrate."""

from pathlib import Path

import pytest

PLAY = dict(seconds=3)


# Arena Evolved loads Custom Edition maps with Content Evolved's loader (port/linux/game/cev), which does not carry
# OpenCE's custom_edition_scripts.c and its Halo PC name remap: the call finds hs.c's own
# player_effect_set_max_vibrate, which does nothing ("a script called Halo PC's player_effect_set_max_vibrate, which
# does nothing here"), as tools/harness/tests/test_custom_edition_max_vibrate.py is skipped for; it runs again with it.
@pytest.mark.skipif(not (Path(__file__).resolve().parents[3] / "port/linux/game/custom_edition_scripts.c").is_file(),
                    reason="the Halo PC name remap (custom_edition_scripts.c) is not carried by the Custom Edition "
                    "loader Arena Evolved uses: the call does nothing")
def test_call_given_this_builds_function(play):
    """the relinker gives the call player_effect_set_max_rumble, not a constant that does nothing"""
    session = play("vibrate")
    logs = session.log + session.debug
    assert "player_effect_set_max_vibrate', which this build does not have" not in logs
    assert "custom edition: 1 script calls and 0 engine global references were given this build's index" in logs


def test_scripts_load(play):
    """the game finds the call by its name in the string data as it loads the map (hs_compile.c)"""
    session = play("vibrate")
    logs = session.log + session.debug
    assert "missing function" not in logs
    assert "you need to recompile" not in logs
