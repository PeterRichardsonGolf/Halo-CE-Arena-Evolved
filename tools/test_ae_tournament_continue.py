"""TOURNAMENT with two local players, in a real headless game: player 2 signs in with a profile of its own, a game is played and ended,
CONTINUE is pressed, and the rematch must start with player 2 on that profile again, not as a guest.

    AE_MENUS_BUILD=$PWD/build/linux64 python3 -m pytest -q tools/test_ae_tournament_continue.py
"""
import importlib.util
import re
import sys
from pathlib import Path

import pytest

HERE = Path(__file__).resolve().parent
_spec = importlib.util.spec_from_file_location("ae_continue_menus", HERE / "test_ae_menus.py")
menus = importlib.util.module_from_spec(_spec)
_spec.loader.exec_module(menus)

PORT = 2397


# the console's side, run beside the game in its own network: the tournament started once player 2 is signed in, its game ended once
# it plays
HELPER = """
import sys, time
sys.path.insert(0, {folder!r})
import live
console = live.Console({port})
start = time.time()
for at, line in ((40, "social start team-slayer now"), (75, "end game")):
    time.sleep(max(0, at - (time.time() - start)))
    while console.send(line) == "down" and time.time() - start < 160:
        time.sleep(1)
    print(line, console.read("ok"), flush=True)
"""


@pytest.fixture(scope="module")
def text():
    cfg = menus.config()
    if not cfg:
        pytest.skip("needs the ae_test harness config (data_dir with maps) and a built game ($AE_MENUS_BUILD)")
    presses = ("2:start", "wait", "2:up", "2:up", "wait", "2:a") + ("wait",) * 72 + ("start", "wait") * 8 + ("key:Space", "wait", "start", "wait") * 4 + ("wait",) * 40
    _, log, _ = menus.play(cfg, menus.out_dir(cfg, "tournament-continue"), "continue", views=0, shots=0, exit_after=180,
                           env={"HALO_PROFILE_RENAME_TEST": "mk:One;mk:Two", "HALO_DEV_MODE": "1", "HALO_TELNET_CONSOLE": "1",
                                "HALO_TELNET_CONSOLE_PORT": str(PORT)},
                           test_input=menus.menu_input(*presses),
                           helper=[sys.executable, "-c", HELPER.format(folder=str(HERE / "ae_test"), port=PORT)])
    return log


def test_player_2_keeps_its_profile(text):
    used = re.search(r"ae profiles: player 2 uses ([0-9A-F]{8})", text)
    assert used, "player 2 never signed in with a profile"
    parts = text.split("ae postgame: continue asked", 1)
    assert len(parts) == 2, "CONTINUE was never pressed"
    after = parts[1]
    assert "ae social: start team-slayer" in after, "the rematch never started"
    assert "ae social: player 2's profile put back after the game" in after
    assert f"ae profiles: player 2 uses {used.group(1)}" in after
    assert "ae profiles: player 2 guest" not in after
