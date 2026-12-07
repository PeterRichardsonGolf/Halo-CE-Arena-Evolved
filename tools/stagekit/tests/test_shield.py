"""scenarios/shield.c: the player's biped with a body and a shield of 75 each, recharging in 2 seconds. A second in,
the console drops the shield to nothing (unit_set_current_vitality), and at 4 seconds to half; the game logs no
shield, so these check only that the console finds what it sets and the player lives on (the scorecard's
shield_recharge measures the shield, debug.trace's player lines)."""

CUES = [(1, "unit_set_current_vitality (unit (list_get (players) 0)) 75 0"),
        (4, "unit_set_current_vitality (unit (list_get (players) 0)) 75 37.5")]
PLAY = dict(seconds=6, input="look:1", cues=CUES)


def test_the_console_sets_the_vitality(play):
    session = play("shield")
    # (the build's banner lines, which can say "commit unknown", are not the console's)
    said = "\n".join(line for line in session.debug.splitlines() if not line.startswith("arena-evolved:")).lower()
    for complaint in ("not a valid", "no such", "unknown", "expected"):
        assert complaint not in said, session.debug


def test_the_player_lives(play):
    assert play("shield").deaths() == 0
