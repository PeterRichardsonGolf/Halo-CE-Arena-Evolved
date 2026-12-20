"""The bots' three CTF fixes are in the sources: the logic lives in game-dependent .inc files that no unit
build reaches, so each fix is pinned by the lines that make it (a merge that drops one fails here, not in play).
AE_BOTS_CTF_ROOT points the test at another tree (to show it fails on one without the fixes)."""
import os
import re
from pathlib import Path

ROOT = Path(os.environ.get("AE_BOTS_CTF_ROOT") or Path(__file__).resolve().parent.parent)
GAME = ROOT / "port" / "linux" / "game"


def source(name):
    return (GAME / name).read_text()


def squeezed(text):
    return re.sub(r"\s+", " ", text)


def test_seat_goal_is_the_nearer_of_walking_goal_and_objective():
    text = squeezed(source("ae_bots_vehicle.inc"))
    assert ("if (behaviour != AE_BOTS_FIGHT && ae_bots_objective_bots[bot_index].target_valid)" in text)
    assert ("if (situation.goal_distance < 0.0f || objective < situation.goal_distance) "
            "situation.goal_distance = objective;") in text


def test_stuck_give_up_place_is_kept_over_the_objective_goal():
    travel = squeezed(source("ae_bots_travel.inc"))
    assert "#define AE_BOTS_TRAVEL_DETOUR_TICKS (4 * TICKS_PER_SECOND)" in travel
    assert "travel->detour_until = game_time_get() + AE_BOTS_TRAVEL_DETOUR_TICKS;" in travel
    assert "static boolean ae_bots_travel_detouring(" in travel
    objective = squeezed(source("ae_bots_objective.inc"))
    # the objective's goal asks the detour first, before it sets its own point
    ask = objective.index("if (ae_bots_travel_detouring(bot, position)) return TRUE; point = state->target;")
    assert ask > objective.index("if (!state->target_valid) return FALSE;")


def test_power_errand_with_gone_item_and_far_goal_is_forgotten():
    text = squeezed(source("ae_bots_power.inc"))
    assert "static void ae_bots_power_forget_why(struct bots_bot *bot, char const *why)" in text
    assert "#define AE_BOTS_POWER_GOAL_AT_SPOT 2.0f" in text
    assert ("if (item_index == NONE && (bot->goal_kind == _bots_goal_none || "
            "bots_distance2d(&bot->goal_point, &timer->position) > AE_BOTS_POWER_GOAL_AT_SPOT)) "
            "{ ae_bots_power_forget_why(bot, \"gone\"); return; }") in text
