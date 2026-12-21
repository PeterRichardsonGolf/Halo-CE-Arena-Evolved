"""tools/ae_test/bot_faults.py: each fault on a small made-up game, and a clean game that scores nothing."""
import json
import sys
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parent / "ae_test"))
import bot_faults  # noqa: E402

O = "arena-evolved: ae obj: "
B = "arena-evolved: bot event: "


def state(second, bot, x, y=0.0, job="fight", d_obj=-1.0, seat="none", team=0, objective="none"):
    return O + ("t=%d host=1 mode=ctf ev=ps p=%d b=1 team=%d x=%.1f y=%.1f z=0.0 hp=100 shield=100 job=%s role=x goal=roam "
        "objective=%s d_obj=%.1f state=alive seat=%s ft=-1 order=none" % (second * 30, bot, team, x, y, job, objective,
        d_obj, seat))


def position(second, bot, fighting):
    return B + "t=%d bot=%d skill=normal ev=pos target=-1 dist=-1.0 x=0.0 y=0.0 z=0.0 fighting=%d job=fight" % (
        second * 30, bot, fighting)


def walk(bot, seconds, speed=2.0, y=0.0, team=0, **more):
    """A bot walking in a line, a state row a second."""
    return [state(second, bot, speed * second, y, team=team, **more) for second in seconds]


def judge(lines):
    game = bot_faults.Game(bot_faults.read(lines))
    found = bot_faults.faults(game)
    return game, found, bot_faults.score(game, found)


def kinds(found):
    return sorted(fault["kind"] for fault in found)


def test_fields_keep_a_value_with_spaces():
    row = bot_faults.fields("t=55 bot=3 ev=shot target=5 dist=15.0 weapon=weapons\\plasma pistol\\plasma pistol")
    assert row["weapon"] == "weapons\\plasma pistol\\plasma pistol"
    assert row["target"] == "5" and row["ev"] == "shot"


def test_a_clean_game_scores_nothing():
    _game, found, result = judge(walk(1, range(0, 60)) + walk(2, range(0, 60), y=20.0))
    assert found == []
    assert result["score"] == 0.0
    assert result["bots"]["1"]["minutes"] == 1.0


def test_away_from_objective():
    lines = [state(second, 1, 2.0 * second, job="take", d_obj=20.0 + 2.0 * second, objective="flag0")
        for second in range(0, 12)]
    _game, found, _result = judge(lines)
    assert "away_from_objective" in kinds(found)
    # (toward the objective is no fault)
    lines = [state(second, 1, 2.0 * second, job="take", d_obj=60.0 - 2.0 * second, objective="flag0")
        for second in range(0, 12)]
    assert judge(lines)[1] == []


def test_away_from_objective_not_in_a_fight():
    lines = []
    for second in range(0, 12):
        lines.append(state(second, 1, 2.0 * second, job="take", d_obj=20.0 + 2.0 * second, objective="flag0"))
        lines.append(position(second, 1, 1))
    assert "away_from_objective" not in kinds(judge(lines)[1])


def test_objective_hover_and_a_take_clears_it():
    lines = [state(second, 1, 0.1 * second, job="take", d_obj=1.5, objective="flag0") for second in range(0, 9)]
    assert kinds(judge(lines)[1]) == ["objective_hover"]
    taken = lines + [O + "t=120 host=1 mode=ctf ev=flag_take flag=0 p=1 b=1 team=0 x=0.0 y=0.0 z=0.0 from=stand prev=-1"]
    assert "objective_hover" not in kinds(judge(taken)[1])


def test_carrier_still():
    lines = [O + "t=30 host=1 mode=ctf ev=flag_take flag=0 p=1 b=1 team=0 x=0.0 y=0.0 z=0.0 from=stand prev=-1"]
    lines += [state(second, 1, 5.0, job="carry") for second in range(1, 9)]
    assert "carrier_still" in kinds(judge(lines)[1])
    # (a carrier that runs is none)
    lines = lines[:1] + walk(1, range(1, 9), job="carry")
    assert "carrier_still" not in kinds(judge(lines)[1])


def hit(second, attacker, victim):
    return B + "t=%d bot=%d skill=normal ev=hit target=%d dist=8.0 dmg=0.1" % (int(second * 30), attacker, victim)


def shot(second, bot, target):
    return B + "t=%d bot=%d skill=normal ev=shot target=%d dist=8.0 weapon=weapons\\pistol\\pistol" % (int(second * 30), bot,
        target)


def test_stands_still_shot_and_ignores_shooter():
    lines = [state(second, 1, 5.0, job="defend") for second in range(0, 12)]
    lines += walk(2, range(0, 12), y=30.0, team=1)
    lines += [hit(4.0 + 0.8 * index, 2, 1) for index in range(5)]
    found = judge(lines)[1]
    assert "stands_still_shot" in kinds(found) and "ignores_shooter" in kinds(found)
    # (it shoots back: neither)
    found = judge(lines + [shot(5.0, 1, 2)])[1]
    assert "stands_still_shot" not in kinds(found) and "ignores_shooter" not in kinds(found)


def test_ignores_shooter_not_when_it_falls_back():
    lines = walk(1, range(0, 12)) + walk(2, range(0, 12), y=30.0, team=1)
    lines += [hit(4.0 + 0.8 * index, 2, 1) for index in range(5)]
    assert "ignores_shooter" in kinds(judge(lines)[1])
    back = B + "t=150 bot=1 skill=normal ev=retreat target=2 dist=8.0"
    assert "ignores_shooter" not in kinds(judge(lines + [back])[1])


def test_dry_fire():
    lines = walk(1, range(0, 12)) + walk(2, range(0, 12), y=30.0, team=1)
    lines += [shot(3.0 + 0.3 * index, 1, 2) for index in range(16)]
    assert "dry_fire" in kinds(judge(lines)[1])
    assert "dry_fire" not in kinds(judge(lines + [hit(5.0, 1, 2)])[1])


def test_stuck_only_out_of_a_fight():
    lines = walk(1, range(0, 30))
    row = "t=300 host=1 mode=ctf ev=stuck p=1 b=1 team=0 x=1.0 y=2.0 z=3.0 count=0 job=fight goal_name=item fighting=%d"
    found = judge(lines + [O + row % 0])[1]
    assert kinds(found) == ["stuck"] and (found[0]["x"], found[0]["y"], found[0]["z"]) == (1.0, 2.0, 3.0)
    assert judge(lines + [O + row % 1])[1] == []


def test_idle_but_a_defender_may_stand():
    lines = [state(second, 1, 5.0, job="fight") for second in range(0, 20)]
    assert "idle" in kinds(judge(lines)[1])
    lines = [state(second, 1, 5.0, job="defend") for second in range(0, 20)]
    assert judge(lines)[1] == []


def test_lockstep_counts_a_pair_once():
    lines = walk(1, range(0, 14)) + walk(2, range(0, 14), y=0.5)
    found = judge(lines)[1]
    assert kinds(found) == ["lockstep"] and found[0]["bot"] == 1
    # (enemies side by side are a fight, not lockstep)
    lines = walk(1, range(0, 14)) + walk(2, range(0, 14), y=0.5, team=1)
    assert judge(lines)[1] == []


def test_seat_quit():
    lines = walk(1, range(0, 20))
    lines.append(O + "t=300 host=1 mode=ctf ev=veh_board p=1 b=1 team=0 x=0.0 y=0.0 z=0.0 veh=warthog seat=driver")
    lines.append(O + "t=390 host=1 mode=ctf ev=veh_exit p=1 b=1 team=0 x=0.0 y=0.0 z=0.0 veh=warthog seat=driver")
    assert "seat_quit" in kinds(judge(lines)[1])


def test_spawn_grace_and_one_fault_of_a_kind_in_the_window():
    row = "t=%d host=1 mode=ctf ev=stuck p=1 b=1 team=0 x=1.0 y=2.0 z=3.0 count=0 job=fight goal_name=item fighting=0"
    lines = walk(1, range(0, 40)) + [O + "t=600 host=1 mode=ctf ev=spawn p=1 b=1 team=0 x=0.0 y=0.0 z=0.0 weapon=pistol"]
    # (2 s after the spawn: dropped; then two 3 s apart: one; then one 20 s later: another)
    lines += [O + row % tick for tick in (660, 900, 990, 1590)]
    assert kinds(judge(lines)[1]) == ["stuck", "stuck"]


def test_score_is_severity_for_each_ten_minutes_alive():
    lines = [state(second, 1, 5.0, job="fight") for second in range(0, 60)]
    _game, found, result = judge(lines)
    assert len(found) >= 1
    severity = sum(fault["severity"] for fault in found)
    assert result["bots"]["1"]["score"] == round(severity * 10.0 / 1.0, 2)
    assert result["score"] == result["bots"]["1"]["score"]


def test_report_and_compare(tmp_path):
    log = tmp_path / "debug.txt"
    log.write_text("\n".join(state(second, 1, 5.0, job="fight") for second in range(0, 60)) + "\n")
    result = bot_faults.judge(str(log))
    text = bot_faults.report(result, 5)
    assert "GAME SCORE" in text and "| idle | 1 |" in text
    out = tmp_path / "a.json"
    assert bot_faults.main([str(log), "--json", str(out)]) == 0
    whole = json.loads(out.read_text())
    assert whole["games"] == 1 and whole["score"] == result["score"]
    clean = {"score": 0.0, "kinds": {}}
    assert bot_faults.compare(clean, whole, 0.25)[1] is True
    assert bot_faults.compare(whole, clean, 0.25)[1] is False
    assert bot_faults.compare(whole, whole, 0.25)[1] is False


def flag(second, ev, bot=1, more=""):
    return O + "t=%d host=1 mode=ctf ev=%s flag=0 p=%d b=1 team=0 x=0.0 y=0.0 z=0.0 %s" % (second * 30, ev, bot, more)


def test_flag_runs_and_their_summary():
    lines = walk(1, range(0, 40)) + walk(2, range(0, 40), y=3.0)            # (2: a teammate beside the carrier)
    lines += [state(second, 3, 4.0, 0.0, team=1) for second in range(0, 40)]  # (3: an enemy standing by the stand)
    lines += [flag(2, "flag_take", more="from=stand prev=-1"), flag(10, "flag_drop", more="why=killed held_s=8.0"),
        flag(20, "flag_take", more="from=stand prev=-1"), flag(30, "flag_drop", more="why=capture held_s=10.0"),
        flag(30, "flag_capture", more="carry_s=10.0 dist=20.0")]
    lines.append(O + "t=300 host=1 mode=ctf ev=kill p=3 b=1 team=1 x=4.0 y=0.0 z=0.0 victim=1 vx=0.0 vy=0.0 vz=0.0 "
        "weapon=bullet head=0 dist=7.5")
    game = bot_faults.Game(bot_faults.read(lines))
    found = bot_faults.flag_runs(game)
    assert (found[0]["killer"], found[0]["weapon"], found[0]["kill_dist"]) == (3, "bullet", 7.5)
    assert found[1]["killer"] == -1 and found[1]["weapon"] == ""
    assert [(run["how"], run["held"], run["bot"]) for run in found] == [("killed", 8.0, 1), ("captured", 10.0, 1)]
    assert found[0]["escorts"] == 1.0 and found[0]["moved"] == 16.0
    # (the enemy at x=4 is within reach of the take at x=4, not of the take at x=40)
    assert found[0]["defenders"] == 1 and found[1]["defenders"] == 0
    summary = bot_faults.flag_summary(found)
    assert summary["takes"] == 2 and summary["captures"] == 1 and summary["captured_share"] == 0.5
    assert summary["ends"] == {"killed": 1, "captured": 1}
    assert summary["killed_with"] == {"bullet": 1} and summary["kill_dist_median"] == 7.5
    assert bot_faults.flag_summary([])["takes"] == 0


def test_compare_calls_fewer_flags_home_worse():
    def round_of(takes, captures):
        return {"score": 10.0, "kinds": {}, "flags": {"takes": takes, "captures": captures,
            "captured_share": round(captures / takes, 2)}}
    text, worse = bot_faults.compare(round_of(33, 12), round_of(40, 2), 0.25)
    assert worse and "came home" in text
    assert bot_faults.compare(round_of(33, 12), round_of(40, 12), 0.25)[1] is False
    # (too few takes a side to judge)
    assert bot_faults.compare(round_of(15, 4), round_of(16, 0), 0.25)[1] is False
