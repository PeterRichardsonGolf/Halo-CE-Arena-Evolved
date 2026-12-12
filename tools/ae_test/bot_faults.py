#!/usr/bin/env python3
"""bot_faults: the moments a watching player would call robotic, counted for each bot of a game.

    python3 tools/ae_test/bot_faults.py debug.txt [more ...] [--json out.json] [--worst 15]
    python3 tools/ae_test/bot_faults.py --compare A.json B.json [--threshold 0.25]     # exit 1 when B is worse

One file is one game. It reads the "ae obj:" lines (a player's state once a second, flags, kills, vehicles) and the
"bot event:" lines (debug.bot_events = true, HALO_BOT_EVENTS=1: positions with fighting=, shots, hits, retreats).
Times are game ticks, 30 a second. A fault has a severity of 1 to 3; a bot's score is the sum of its faults'
severities for each ten minutes it was alive, and the game's score is the mean of its bots' scores. 0 is a clean game.

The faults:
  away_from_objective 2   on the take job, its distance to its objective grows AWAY_GROWTH in AWAY_SECONDS or more,
                          on foot and not fighting
  objective_hover     3   on the take job within HOVER_NEAR of its objective for HOVER_SECONDS with no flag taken
  carrier_still       3   carrying a flag, it moves under STILL_MOVED in CARRIER_SECONDS, not fighting
  stands_still_shot   2   hit SHOT_HITS times or more in SHOT_SECONDS or more, it moved under SHOT_MOVED and fired nothing
  ignores_shooter     2   hit IGNORE_HITS times by one attacker over IGNORE_SECONDS, it neither shot at him nor fell back
  dry_fire            2   DRY_SHOTS shots at one target within DRY_SECONDS, none of them a hit
  stuck               1   the game's own stuck event, not fighting
  idle                1   alive, on foot, not fighting, not on a job that stands, under IDLE_MOVED in IDLE_SECONDS
  lockstep            1   two teammates within LOCK_NEAR of each other for LOCK_SECONDS, both walking
  seat_quit           1   out of a vehicle within SEAT_SECONDS of getting in
Nothing counts in the SPAWN_GRACE after a spawn, and a bot has one fault of a kind in DEDUP seconds.

FLAG RUNS (a game with flags): each carry with how long the flag was held, how far it got, how it ended, the carrier's
teammates within RUN_NEAR of it and the other team's players within STAND_NEAR of the stand when it was taken. --compare
also calls a later round worse when the share of taken flags that came home fell by more than the threshold.
"""
import argparse
import json
import math
import re
import sys
from collections import defaultdict

TICKS = 30.0
SPAWN_GRACE = 5.0
DEDUP = 8.0
AWAY_GROWTH, AWAY_SECONDS = 8.0, 6.0
HOVER_NEAR, HOVER_SECONDS = 3.0, 5.0
STILL_MOVED, CARRIER_SECONDS = 1.0, 4.0
SHOT_HITS, SHOT_SECONDS, SHOT_MOVED = 3, 2.0, 0.7
IGNORE_HITS, IGNORE_SECONDS = 4, 3.0
DRY_SHOTS, DRY_SECONDS = 15, 8.0
IDLE_MOVED, IDLE_SECONDS = 1.5, 12.0
LOCK_NEAR, LOCK_SECONDS, LOCK_SPEED = 1.2, 8.0, 1.0
SEAT_SECONDS = 6.0
# (a game has 0 to 2 captures: under about six games a side, some 30 takes, the share captured is luck)
FLAG_TAKES_LEAST = 30
# (jobs that stand on purpose: a defender at its post, a holder of a hill or a vantage spot)
STANDING_JOBS = ("defend", "hold", "guard", "vantage", "camp", "wait")
SEVERITY = {
    "away_from_objective": 2, "objective_hover": 3, "carrier_still": 3, "stands_still_shot": 2, "ignores_shooter": 2,
    "dry_fire": 2, "stuck": 1, "idle": 1, "lockstep": 1, "seat_quit": 1,
}
KEY = re.compile(r"(?:^| )([a-z_][a-z_0-9]*)=")


def fields(text):
    """key=value pairs of one line's tail; a value runs to the next key (a weapon's name has spaces)."""
    out = {}
    marks = list(KEY.finditer(text))
    for index, mark in enumerate(marks):
        end = marks[index + 1].start() if index + 1 < len(marks) else len(text)
        out[mark.group(1)] = text[mark.end():end].strip()
    return out


def number(row, key, default=None):
    try:
        return float(row[key])
    except (KeyError, ValueError):
        return default


def read(lines):
    """The game's rows, in the order logged: ("obj" | "bot", fields) with t in seconds."""
    rows = []
    for line in lines:
        for mark, kind in (("ae obj: ", "obj"), ("bot event: ", "bot")):
            at = line.find(mark)
            if at < 0:
                continue
            row = fields(line[at + len(mark):].rstrip("\n"))
            tick = number(row, "t")
            if tick is None or "ev" not in row:
                break
            row["s"] = tick / TICKS
            rows.append((kind, row))
            break
    return rows


class Game:
    """One game's timeline for each player: what the detectors read."""

    def __init__(self, rows):
        self.states = defaultdict(list)      # player: [state row, a second apart] (ae obj ps)
        self.fighting = defaultdict(dict)    # bot: {tick: 0 | 1} (bot event pos)
        self.spawns = defaultdict(list)
        self.deaths = defaultdict(list)
        self.shots = defaultdict(list)       # bot: [(s, target)]
        self.hits = defaultdict(list)        # victim: [(s, attacker)]
        self.backs = defaultdict(list)       # bot: [s] it fell back (retreat, flee)
        self.stucks = defaultdict(list)      # bot: [(s, x, y, z, fighting)]
        self.takes = []                      # (s, player, flag)
        self.flags = []                      # the flag rows as logged: take, drop, capture, return
        self.kills = []                      # (s, killer, victim, weapon, distance)
        self.drops = []                      # (s, flag) a flag left a hand: dropped, captured, returned
        self.boards = defaultdict(list)
        self.exits = defaultdict(list)
        self.bots = set()
        self.mode = ""
        self.end = 0.0
        for kind, row in rows:
            self.end = max(self.end, row["s"])
            ev = row["ev"]
            if kind == "obj":
                self.mode = self.mode or row.get("mode", "")
                who = int(number(row, "p", -1))
                if row.get("b") == "1" and who >= 0:
                    self.bots.add(who)
                if ev == "ps":
                    self.states[who].append(row)
                elif ev == "spawn":
                    self.spawns[who].append(row["s"])
                elif ev == "death":
                    self.deaths[who].append(row["s"])
                elif ev == "kill":
                    self.kills.append((row["s"], who, int(number(row, "victim", -1)), row.get("weapon", "?"),
                        number(row, "dist", -1.0)))
                elif ev == "stuck":
                    self.stucks[who].append((row["s"], number(row, "x", 0.0), number(row, "y", 0.0), number(row, "z", 0.0),
                        row.get("fighting") == "1"))
                elif ev == "flag_take":
                    self.takes.append((row["s"], who, row.get("flag", "")))
                    self.flags.append(row)
                elif ev in ("flag_drop", "flag_capture", "flag_return"):
                    self.drops.append((row["s"], row.get("flag", "")))
                    self.flags.append(row)
                elif ev == "veh_board":
                    self.boards[who].append(row["s"])
                elif ev == "veh_exit":
                    self.exits[who].append(row["s"])
            else:
                who = int(number(row, "bot", -1))
                target = int(number(row, "target", -1))
                if ev == "pos":
                    self.fighting[who][int(round(row["s"] * TICKS))] = 1 if row.get("fighting") == "1" else 0
                elif ev == "shot":
                    self.shots[who].append((row["s"], target))
                elif ev == "hit":
                    self.hits[target].append((row["s"], who))
                elif ev in ("retreat", "flee"):
                    self.backs[who].append(row["s"])

    def fights(self, bot, row):
        return self.fighting[bot].get(int(round(row["s"] * TICKS)), 0) == 1

    def fresh(self, bot, second):
        """Within the grace after a spawn."""
        return any(0.0 <= second - spawn < SPAWN_GRACE for spawn in self.spawns[bot])

    def alive_seconds(self, bot):
        rows = self.states[bot]
        if len(rows) < 2:
            return float(len(rows))
        step = min(b["s"] - a["s"] for a, b in zip(rows, rows[1:]) if b["s"] > a["s"])
        return step * sum(1 for row in rows if row.get("state", "alive") == "alive")

    def place(self, bot, second):
        """Where the bot was at a time: the state row nearest it."""
        rows = self.states[bot]
        if not rows:
            return None
        row = min(rows, key=lambda r: abs(r["s"] - second))
        return (number(row, "x", 0.0), number(row, "y", 0.0), number(row, "z", 0.0))


def away(a, b):
    return math.sqrt(sum((p - q) * (p - q) for p, q in zip(a, b)))


def spot(row):
    return (number(row, "x", 0.0), number(row, "y", 0.0), number(row, "z", 0.0))


def on_foot(row):
    return row.get("state", "alive") == "alive" and row.get("seat", "none") == "none"


def runs(rows, keep):
    """Stretches of rows next to each other in time that all pass keep()."""
    run = []
    for row in rows:
        if keep(row) and (not run or row["s"] - run[-1]["s"] <= 2.5):
            run.append(row)
            continue
        if run:
            yield run
        run = [row] if keep(row) else []
    if run:
        yield run


def away_from_objective(game, bot):
    def takes(row):
        return on_foot(row) and row.get("job") == "take" and number(row, "d_obj", -1.0) >= 0.0 and not game.fights(bot, row)
    for run in runs(game.states[bot], takes):
        start = 0
        for index in range(1, len(run)):
            # (a stretch of steady growth: a step back toward the objective starts it again)
            if number(run[index], "d_obj") < number(run[index - 1], "d_obj"):
                start = index
                continue
            grown = number(run[index], "d_obj") - number(run[start], "d_obj")
            if grown >= AWAY_GROWTH and run[index]["s"] - run[start]["s"] >= AWAY_SECONDS:
                yield (run[start]["s"], run[index]["s"], spot(run[index]), "%.0f units farther from %s in %.0f s" % (grown,
                    run[index].get("objective", "its objective"), run[index]["s"] - run[start]["s"]))
                start = index


def objective_hover(game, bot):
    def near(row):
        return (on_foot(row) and row.get("job") == "take" and 0.0 <= number(row, "d_obj", -1.0) <= HOVER_NEAR)
    for run in runs(game.states[bot], near):
        if run[-1]["s"] - run[0]["s"] < HOVER_SECONDS:
            continue
        if any(run[0]["s"] <= second <= run[-1]["s"] + 1.0 for second, _who, _flag in game.takes):
            continue
        yield (run[0]["s"], run[-1]["s"], spot(run[-1]), "%.0f s within %.0f units of %s, nothing taken" % (
            run[-1]["s"] - run[0]["s"], HOVER_NEAR, run[-1].get("objective", "its objective")))


def carrier_still(game, bot):
    for taken, who, flag in game.takes:
        if who != bot:
            continue
        ends = [second for second, dropped in game.drops if second > taken and dropped == flag]
        ends += [second for second in game.deaths[bot] if second > taken]
        until = min(ends) if ends else game.end
        rows = [row for row in game.states[bot] if taken <= row["s"] <= until]
        for run in runs(rows, lambda row: on_foot(row) and not game.fights(bot, row)):
            start = 0
            for index in range(1, len(run)):
                if away(spot(run[index]), spot(run[start])) >= STILL_MOVED:
                    start = index
                elif run[index]["s"] - run[start]["s"] >= CARRIER_SECONDS:
                    yield (run[start]["s"], run[index]["s"], spot(run[index]), "the flag's carrier stood %.0f s" % (
                        run[index]["s"] - run[start]["s"]))
                    start = index


def stands_still_shot(game, bot):
    hits = game.hits[bot]
    start = 0
    for index in range(len(hits)):
        while hits[index][0] - hits[start][0] > 6.0:
            start += 1
        count = index - start + 1
        first, last = hits[start][0], hits[index][0]
        if count < SHOT_HITS or last - first < SHOT_SECONDS:
            continue
        before, after = game.place(bot, first), game.place(bot, last)
        if before is None or away(before, after) >= SHOT_MOVED:
            continue
        if any(first <= second <= last for second, _target in game.shots[bot]):
            continue
        yield (first, last, after, "hit %d times in %.0f s, stood and fired nothing" % (count, last - first))


def ignores_shooter(game, bot):
    by = defaultdict(list)
    for second, attacker in game.hits[bot]:
        by[attacker].append(second)
    for attacker, seconds in by.items():
        start = 0
        for index in range(len(seconds)):
            while seconds[index] - seconds[start] > 8.0:
                start += 1
            first, last = seconds[start], seconds[index]
            if index - start + 1 < IGNORE_HITS or last - first < IGNORE_SECONDS:
                continue
            if any(first <= second <= last + 1.0 and target == attacker for second, target in game.shots[bot]):
                continue
            if any(first <= second <= last + 1.0 for second in game.backs[bot]):
                continue
            yield (first, last, game.place(bot, last), "hit %d times by player %d in %.0f s, no answer" % (
                index - start + 1, attacker, last - first))


def dry_fire(game, bot):
    by = defaultdict(list)
    for second, target in game.shots[bot]:
        if target >= 0:
            by[target].append(second)
    for target, seconds in by.items():
        landed = [second for second, attacker in game.hits[target] if attacker == bot]
        start = 0
        for index in range(len(seconds)):
            while seconds[index] - seconds[start] > DRY_SECONDS:
                start += 1
            if index - start + 1 < DRY_SHOTS:
                continue
            first, last = seconds[start], seconds[index]
            if any(first <= second <= last + 1.0 for second in landed):
                continue
            yield (first, last, game.place(bot, last), "%d shots at player %d in %.0f s, none hit" % (index - start + 1,
                target, last - first))


def stuck(game, bot):
    for second, x, y, z, fighting in game.stucks[bot]:
        if not fighting:
            yield (second, second, (x, y, z), "stuck")


def idle(game, bot):
    def loose(row):
        return (on_foot(row) and not game.fights(bot, row) and
            not any(row.get("job", "").startswith(job) for job in STANDING_JOBS))
    for run in runs(game.states[bot], loose):
        start = 0
        for index in range(1, len(run)):
            if away(spot(run[index]), spot(run[start])) >= IDLE_MOVED:
                start = index
            elif run[index]["s"] - run[start]["s"] >= IDLE_SECONDS:
                yield (run[start]["s"], run[index]["s"], spot(run[index]), "stood %.0f s on the %s job" % (
                    run[index]["s"] - run[start]["s"], run[index].get("job", "?")))
                start = index


def lockstep(game, bot):
    mine = {int(round(row["s"])): row for row in game.states[bot] if on_foot(row)}
    team = next((row.get("team") for row in game.states[bot]), None)
    for other in sorted(game.bots):
        # (a pair is counted once, for its lower numbered bot)
        if other <= bot or next((row.get("team") for row in game.states[other]), None) != team:
            continue
        theirs = {int(round(row["s"])): row for row in game.states[other] if on_foot(row)}
        run = []
        for second in sorted(mine):
            together = (second in theirs and away(spot(mine[second]), spot(theirs[second])) <= LOCK_NEAR)
            walking = (second - 1 in mine and away(spot(mine[second]), spot(mine[second - 1])) >= LOCK_SPEED)
            if together and walking and (not run or second - run[-1] <= 2):
                run.append(second)
                continue
            if run and run[-1] - run[0] >= LOCK_SECONDS:
                yield (float(run[0]), float(run[-1]), spot(mine[run[-1]]), "walked %.0f s as one with bot %d" % (
                    run[-1] - run[0], other))
            run = [second] if together and walking else []
        if run and run[-1] - run[0] >= LOCK_SECONDS:
            yield (float(run[0]), float(run[-1]), spot(mine[run[-1]]), "walked %.0f s as one with bot %d" % (
                run[-1] - run[0], other))


def seat_quit(game, bot):
    for boarded in game.boards[bot]:
        left = [second for second in game.exits[bot] if 0.0 <= second - boarded <= SEAT_SECONDS]
        if left:
            yield (boarded, left[0], game.place(bot, left[0]), "out of a vehicle %.0f s after getting in" % (left[0] - boarded))


RUN_NEAR, STAND_NEAR = 10.0, 12.0


def flag_runs(game):
    """Each carry of a flag: who, how long, how it ended, how far it got, the company it had.

    escorts: the carrier's teammates within RUN_NEAR of it, the mean over the run's seconds. defenders: players of
    another team within STAND_NEAR of where the flag was taken, at the take."""
    out = []
    teams = {who: next((row.get("team") for row in rows), None) for who, rows in game.states.items()}
    for index, row in enumerate(game.flags):
        if row["ev"] != "flag_take":
            continue
        who, flag, taken = int(number(row, "p", -1)), row.get("flag", ""), row["s"]
        end = next((later for later in game.flags[index + 1:] if later.get("flag", "") == flag and later["s"] >= taken), None)
        if end is None:
            how, until = "open", game.end
        elif end["ev"] == "flag_capture":
            how, until = "captured", end["s"]
        elif end["ev"] == "flag_drop":
            how, until = end.get("why", "dropped"), end["s"]
        else:
            how, until = "open", end["s"]
        # (a capture is logged with its drop, why=capture, a tick before: the capture is what counts)
        if how == "capture":
            how = "captured"
        mine = [state for state in game.states[who] if taken <= state["s"] <= until]
        start = game.place(who, taken)
        last = spot(mine[-1]) if mine else start
        company = []
        for state in mine:
            second = int(round(state["s"]))
            near = 0
            for other, rows in game.states.items():
                if other == who or teams.get(other) != teams.get(who):
                    continue
                there = next((spot(r) for r in rows if int(round(r["s"])) == second and r.get("state", "alive") == "alive"), None)
                if there is not None and away(there, spot(state)) <= RUN_NEAR:
                    near += 1
            company.append(near)
        guards = 0
        for other, rows in game.states.items():
            if teams.get(other) == teams.get(who) or start is None:
                continue
            there = next((spot(r) for r in rows if abs(r["s"] - taken) <= 1.0 and r.get("state", "alive") == "alive"), None)
            if there is not None and away(there, start) <= STAND_NEAR:
                guards += 1
        # (a carrier killed: who did it, with what and from how far: the kill row at the run's end)
        by = next((kill for kill in game.kills if kill[2] == who and abs(kill[0] - until) <= 1.0), None) if how == "killed" else None
        out.append({"t": round(taken, 1), "bot": who, "team": teams.get(who), "flag": flag, "how": how,
            "killer": by[1] if by else -1, "weapon": by[3] if by else "", "kill_dist": round(by[4], 1) if by else -1.0,
            "held": round(until - taken, 1), "moved": round(away(start, last), 1) if start and last else 0.0,
            "escorts": round(sum(company) / len(company), 2) if company else 0.0, "defenders": guards})
    return out


def flag_summary(found):
    """The runs as numbers: takes, captures, the share captured, the median hold, mean escorts and defenders."""
    if not found:
        return {"takes": 0, "captures": 0, "captured_share": 0.0, "held_median": 0.0, "moved_median": 0.0, "escorts": 0.0,
            "defenders": 0.0, "ends": {}, "killed_with": {}, "kill_dist_median": -1.0}
    held = sorted(run["held"] for run in found)
    moved = sorted(run["moved"] for run in found)
    ends = defaultdict(int)
    for run in found:
        ends[run["how"]] += 1
    captures = ends.get("captured", 0)
    weapons = defaultdict(int)
    for run in found:
        if run.get("weapon"):
            weapons[run["weapon"]] += 1
    reach = sorted(run["kill_dist"] for run in found if run.get("kill_dist", -1.0) >= 0.0)
    return {"takes": len(found), "captures": captures, "captured_share": round(captures / len(found), 2),
        "killed_with": dict(weapons), "kill_dist_median": reach[len(reach) // 2] if reach else -1.0,
        "held_median": held[len(held) // 2], "moved_median": moved[len(moved) // 2],
        "escorts": round(sum(run["escorts"] for run in found) / len(found), 2),
        "defenders": round(sum(run["defenders"] for run in found) / len(found), 2), "ends": dict(ends)}


DETECTORS = (away_from_objective, objective_hover, carrier_still, stands_still_shot, ignores_shooter, dry_fire, stuck, idle,
    lockstep, seat_quit)


def faults(game):
    """Every fault of the game, guards applied: {t0, t1, bot, kind, severity, x, y, z, what}."""
    out = []
    for bot in sorted(game.bots):
        for detector in DETECTORS:
            last = None
            for first, until, where, what in sorted(detector(game, bot), key=lambda found: found[0]):
                if game.fresh(bot, first) or (last is not None and first - last < DEDUP):
                    continue
                last = first
                where = where or (0.0, 0.0, 0.0)
                out.append({"t0": round(first, 1), "t1": round(until, 1), "bot": bot, "kind": detector.__name__,
                    "severity": SEVERITY[detector.__name__], "x": round(where[0], 1), "y": round(where[1], 1),
                    "z": round(where[2], 1), "what": what})
    return sorted(out, key=lambda fault: (fault["t0"], fault["bot"]))


def score(game, found):
    """The game's numbers: for each bot its faults for each kind, its minutes alive and its score."""
    bots = {}
    for bot in sorted(game.bots):
        minutes = game.alive_seconds(bot) / 60.0
        mine = [fault for fault in found if fault["bot"] == bot]
        kinds = defaultdict(int)
        for fault in mine:
            kinds[fault["kind"]] += 1
        total = sum(fault["severity"] for fault in mine)
        bots[str(bot)] = {"team": next((row.get("team") for row in game.states[bot]), "?"), "minutes": round(minutes, 2),
            "faults": len(mine), "severity": total, "score": round(total * 10.0 / minutes, 2) if minutes > 0 else 0.0,
            "kinds": dict(kinds)}
    scores = [bot["score"] for bot in bots.values() if bot["minutes"] > 0]
    kinds = defaultdict(int)
    for fault in found:
        kinds[fault["kind"]] += 1
    return {"mode": game.mode, "seconds": round(game.end, 1), "bots": bots, "kinds": dict(kinds),
        "score": round(sum(scores) / len(scores), 2) if scores else 0.0}


def judge(path):
    with open(path, errors="replace") as handle:
        game = Game(read(handle))
    found = faults(game)
    result = score(game, found)
    result["file"] = path
    result["faults"] = found
    result["runs"] = flag_runs(game)
    result["flags"] = flag_summary(result["runs"])
    return result


def report(result, worst):
    out = ["## %s" % result["file"], "",
        "%s, %.0f s, %d bots. GAME SCORE %.2f (severity for each ten minutes alive, mean of the bots; 0 is clean)." % (
            result["mode"] or "?", result["seconds"], len(result["bots"]), result["score"]), ""]
    kinds = sorted(SEVERITY, key=lambda kind: -result["kinds"].get(kind, 0))
    out += ["| fault | severity | count |", "|---|---|---|"]
    out += ["| %s | %d | %d |" % (kind, SEVERITY[kind], result["kinds"].get(kind, 0)) for kind in kinds]
    out += ["", "| bot | team | minutes alive | faults | score | most |", "|---|---|---|---|---|---|"]
    for bot, row in sorted(result["bots"].items(), key=lambda item: -item[1]["score"]):
        most = max(row["kinds"], key=row["kinds"].get) if row["kinds"] else "-"
        out.append("| %s | %s | %.1f | %d | %.2f | %s |" % (bot, row["team"], row["minutes"], row["faults"], row["score"], most))
    ranked = sorted(result["faults"], key=lambda fault: (-fault["severity"], -(fault["t1"] - fault["t0"])))[:worst]
    if ranked:
        out += ["", "The %d worst moments:" % len(ranked), "", "| at | bot | fault | where | what |", "|---|---|---|---|---|"]
        out += ["| %d:%02d | %d | %s | %.1f %.1f %.1f | %s |" % (int(fault["t0"]) // 60, int(fault["t0"]) % 60, fault["bot"],
            fault["kind"], fault["x"], fault["y"], fault["z"], fault["what"]) for fault in ranked]
    flags = result.get("flags") or {}
    if flags.get("takes"):
        out += ["", "FLAG RUNS: %d takes, %d captured (%.0f%%); a flag held %.1f s and carried %.1f units (medians); "
            "%.2f escorts within %.0f units of the carrier, %.2f defenders within %.0f units of the stand at the take; ended: %s." % (
            flags["takes"], flags["captures"], 100.0 * flags["captured_share"], flags["held_median"], flags["moved_median"],
            flags["escorts"], RUN_NEAR, flags["defenders"], STAND_NEAR,
            ", ".join("%s %d" % item for item in sorted(flags["ends"].items())))]
        if flags.get("killed_with"):
            out += ["", "The carriers were killed with: %s; from %.1f units (median)." % (", ".join("%s %d" % item
                for item in sorted(flags["killed_with"].items(), key=lambda item: -item[1])), flags["kill_dist_median"])]
        out += ["", "| at | bot | team | flag | held s | moved | escorts | defenders | ended |", "|---|---|---|---|---|---|---|---|---|"]
        out += ["| %d:%02d | %d | %s | %s | %.1f | %.1f | %.2f | %d | %s |" % (int(run["t"]) // 60, int(run["t"]) % 60,
            run["bot"], run["team"], run["flag"], run["held"], run["moved"], run["escorts"], run["defenders"],
            run["how"] if not run.get("weapon") else "killed by %d, %s, %.1f units" % (run["killer"], run["weapon"],
                run["kill_dist"])) for run in result["runs"]]
    return "\n".join(out) + "\n"


def compare(before, after, threshold):
    """Lines and whether the later round is worse: its score up by more than the threshold (a share of the earlier)."""
    out = ["| | before | after |", "|---|---|---|", "| GAME SCORE | %.2f | %.2f |" % (before["score"], after["score"])]
    for kind in SEVERITY:
        one, two = before["kinds"].get(kind, 0), after["kinds"].get(kind, 0)
        if one or two:
            out.append("| %s | %d | %d |" % (kind, one, two))
    worse = after["score"] > before["score"] * (1.0 + threshold) and after["score"] - before["score"] >= 1.0
    one, two = before.get("flags") or {}, after.get("flags") or {}
    fewer = False
    if one.get("takes") or two.get("takes"):
        for label, key in (("flag takes", "takes"), ("captures", "captures"), ("captured share", "captured_share"),
                ("held s (median)", "held_median"), ("carried units (median)", "moved_median"), ("escorts", "escorts"),
                ("defenders at the take", "defenders"), ("carrier killed from (median)", "kill_dist_median")):
            out.append("| %s | %s | %s |" % (label, one.get(key, 0), two.get(key, 0)))
        # (fewer flags come home: the share captured fell by more than the threshold, on FLAG_TAKES_LEAST takes a side)
        fewer = (min(one.get("takes", 0), two.get("takes", 0)) >= FLAG_TAKES_LEAST and
            two.get("captured_share", 0.0) < one.get("captured_share", 0.0) - threshold)
    out.append("")
    if worse:
        out.append("WORSE: the score rose from %.2f to %.2f" % (before["score"], after["score"]))
    if fewer:
        out.append("WORSE: %.0f%% of the taken flags came home, %.0f%% before" % (100.0 * two.get("captured_share", 0.0),
            100.0 * one.get("captured_share", 0.0)))
    if not worse and not fewer:
        out.append("not worse")
    return "\n".join(out) + "\n", worse or fewer


def merge(results):
    """Several games as one: the kinds added, the score the mean of the games'."""
    kinds = defaultdict(int)
    for result in results:
        for kind, count in result["kinds"].items():
            kinds[kind] += count
    runs = [run for result in results for run in result.get("runs", [])]
    return {"games": len(results), "kinds": dict(kinds),
        "score": round(sum(result["score"] for result in results) / len(results), 2) if results else 0.0,
        "flags": flag_summary(runs), "files": [result["file"] for result in results]}


def main(argv=None):
    parser = argparse.ArgumentParser(description=__doc__.split("\n")[0])
    parser.add_argument("logs", nargs="*")
    parser.add_argument("--json")
    parser.add_argument("--worst", type=int, default=15)
    parser.add_argument("--compare", nargs=2, metavar=("A.json", "B.json"))
    parser.add_argument("--threshold", type=float, default=0.25)
    args = parser.parse_args(argv)
    if args.compare:
        with open(args.compare[0]) as one, open(args.compare[1]) as two:
            text, worse = compare(json.load(one), json.load(two), args.threshold)
        sys.stdout.write(text)
        return 1 if worse else 0
    if not args.logs:
        parser.error("a log, or --compare A.json B.json")
    results = [judge(path) for path in args.logs]
    for result in results:
        sys.stdout.write(report(result, args.worst) + "\n")
    if args.json:
        whole = merge(results)
        whole["results"] = results
        with open(args.json, "w") as handle:
            json.dump(whole, handle, indent=1)
    return 0


if __name__ == "__main__":
    sys.exit(main())
