"""The game setup spike's GAME OPTIONS screen (debug.ae_test_screen 30) in real games, headless, through the ae_test
harness (tools/ae_test), in tools/test_ae_gallery.py's pattern (tools/test_ae_menus.py's helpers).

- AE TEAM SLY at 1080p 100 % and 130 %, AE CTF and AE FFA BALL (their mode groups), 4:3;
- a value stepped (SHIELD TYPE): the changed row, the rail's dot, the crumb's count;
- the picker open (SENSOR RANGE) and the DEFAULTS dialog;
- the table agrees with the model (no "the model has" line) and the log's focus / group / set lines.

Runs only when asked ($AE_MENUS_BUILD and the harness's config); each game is about 30 s:

    AE_MENUS_BUILD=$PWD/build/linux64 python3 -m pytest -q tools/test_ae_game_options.py
    AE_MENUS_BUILD=$PWD/build/linux64 python3 tools/test_ae_game_options.py      (the frames and a sheet alone)
"""
import importlib.util
import shutil
import sys
from pathlib import Path

import pytest

HERE = Path(__file__).resolve().parent
_spec = importlib.util.spec_from_file_location("ae_options_menus", HERE / "test_ae_menus.py")
menus = importlib.util.module_from_spec(_spec)
_spec.loader.exec_module(menus)

EXIT_AFTER = 55  # (the rc12 rows are 24 presses in: one a second)
SCREEN = 30
# WEAPONS (RT, the next group, four times), down to WEAPON PACKS (after WEAPON SET, MAP WEAPONS, GRENADES ON MAP, SHOOTABLE
# GRENADES), A
PACKS_OPEN = ("pad:rt",) * 4 + ("pad:down",) * 4 + ("pad:a",)
# name, gametype, window, UI SCALE, the presses (after the lead-in: one a second)
CASES = (
    ("slay-match", "AE TEAM SLY", "1920x1080", 100, ()),
    ("slay-match-130", "AE TEAM SLY", "1920x1080", 130, ()),
    # (SPARTAN, its first row SHIELD TYPE, one step right: NONE, changed)
    ("slay-changed", "AE TEAM SLY", "1920x1080", 100, ("pad:rt", "pad:rt", "pad:right", "pad:down")),
    # (SPARTAN, down to SENSOR RANGE, its last row (MELEE one of them), A: its picker)
    ("slay-picker", "AE TEAM SLY", "1920x1080", 100, ("pad:rt", "pad:rt") + ("pad:down",) * 8 + ("pad:a",)),
    # (down to KILLS TO WIN, a change, RB: CHANGED, down to its foot row, A: the RESET EVERY OPTION question; MATCH's
    # first row NAME takes no step)
    ("slay-defaults", "AE TEAM SLY", "1920x1080", 100, ("pad:down", "pad:right", "pad:rb", "pad:down", "pad:a")),
    # (X on a changed row puts it back, no dialog (0.9.4 button canon: X the focused row, Y the screen); RB with nothing
    # changed: CHANGED's card)
    ("slay-x-reset", "AE TEAM SLY", "1920x1080", 100, ("pad:down", "pad:right", "pad:x")),
    ("changed-empty", "AE TEAM SLY", "1920x1080", 100, ("pad:rb",)),
    # (a change, then B: the leave dialog; an AE gametype: no SAVE over it, only SAVE AS COPY)
    ("slay-leave", "AE TEAM SLY", "1920x1080", 100, ("pad:down", "pad:right", "pad:b")),
    # (the same, then up from KEEP EDITING to DISCARD, A: the rules as they were, the screen closes)
    ("slay-discard", "AE TEAM SLY", "1920x1080", 100, ("pad:down", "pad:right", "pad:b", "wait", "pad:up", "pad:a")),
    # (the mode's group, the seventh on: its rows)
    ("ctf-mode", "AE CTF", "1920x1080", 100, ("pad:rt",) * 7),
    ("ball-mode", "AE FFA BALL", "1920x1080", 100, ("pad:rt",) * 7),
    # (rc12: the JUGGERNAUT rows with MOTION SENSOR and BETRAYAL POINT LOSS, the foot of the mode's group; BOMB TYPE, the top of
    # SEARCH AND DESTROY's)
    ("jug-sensor", "AE JUGGER", "1920x1080", 100, ("pad:rt",) * 7 + ("pad:down",) * 17),
    ("jug-sensor-130", "AE JUGGER", "1920x1080", 130, ("pad:rt",) * 7 + ("pad:down",) * 17),
    ("jug-betrayal", "AE TEAM OB", "1920x1080", 100, ("pad:rt",) * 7 + ("pad:down",) * 18),
    ("snd-mode", "AE SND", "1920x1080", 100, ("pad:rt",) * 7 + ("pad:down",) * 8),
    ("slay-4x3", "AE TEAM SLY", "1440x1080", 100, ("pad:rt",)),
    # (VEHICLES, down to VEHICLES DESTRUCTIBLE, the row after VEHICLE RESPAWN TIME: its help)
    ("vehicles", "AE TEAM SLY", "1920x1080", 100, ("pad:rt",) * 6 + ("pad:down",)),
    ("vehicles-130", "AE TEAM SLY", "1920x1080", 130, ("pad:rt",) * 6 + ("pad:down",)),
    # (WEAPONS of a team game, four groups on: the top of the group, then its foot)
    ("equip-top", "AE TEAM SLY", "1920x1080", 100, ("pad:rt",) * 4),
    ("equip-foot", "AE TEAM SLY", "1920x1080", 100, ("pad:rt",) * 4 + ("pad:down",) * 8),
    ("equip-top-130", "AE TEAM SLY", "1920x1080", 130, ("pad:rt",) * 4),
    ("equip-foot-130", "AE TEAM SLY", "1920x1080", 130, ("pad:rt",) * 4 + ("pad:down",) * 8),
    # (MATCH's first row is NAME: A, AE's keyboard on a pad)
    ("name-keyboard", "AE TEAM SLY", "1920x1080", 100, ("pad:a",)),
    # (0.7.6: KILLS TO WIN's list (A), two page-ups to its top, Up goes round to its last entry, TYPE A NUMBER...: A, AE's keyboard)
    ("number-keyboard", "AE TEAM SLY", "1920x1080", 100, ("pad:down", "pad:a", "pad:lt", "pad:lt", "pad:up", "pad:a")),
    # (the filter chips, LB / RB: CHANGED with no rows is a chip too (0.9.3), then CLASSIC, COMMUNITY, AE, NHE)
    ("filter-classic", "AE TEAM SLY", "1920x1080", 100, ("pad:rb",) * 2),
    ("filter-community", "AE TEAM SLY", "1920x1080", 100, ("pad:rb",) * 3),
    ("filter-ae", "AE TEAM SLY", "1920x1080", 100, ("pad:rb",) * 4),
    ("filter-ae-130", "AE TEAM SLY", "1920x1080", 130, ("pad:rb",) * 4),
    ("filter-nhe", "AE TEAM SLY", "1920x1080", 100, ("pad:rb",) * 5),
    # (KILLS TO WIN one step: changed; RB: CHANGED lists it; LB back to ALL keeps the row focused)
    ("filter-changed", "AE TEAM SLY", "1920x1080", 100, ("pad:down", "pad:right", "pad:rb", "pad:lb")),
    ("filter-changed-on", "AE TEAM SLY", "1920x1080", 100, ("pad:down", "pad:right", "pad:rb")),
    # (up from the first row: the focus on the chips, the ring on the chip that is on; left / right moves it)
    ("chips-focus", "AE TEAM SLY", "1920x1080", 100, ("pad:up",)),
    ("chips-focus-right", "AE TEAM SLY", "1920x1080", 100, ("pad:up", "pad:right", "pad:right")),
    ("chips-focus-130", "AE TEAM SLY", "1920x1080", 130, ("pad:up", "pad:right")),
    # (RESPAWN: down to SPAWNS, the sixth row since RESPAWN TIME MODIFIER sits before it; one step right: CLASSIC)
    ("spawns", "AE TEAM SLY", "1920x1080", 100, ("pad:rt",) + ("pad:down",) * 5),
    ("spawns-modern", "AE TEAM SLY", "1920x1080", 100, ("pad:rt",) + ("pad:down",) * 5 + ("pad:right",)),
    ("spawns-4x3", "AE TEAM SLY", "1440x1080", 100, ("pad:rt",) + ("pad:down",) * 5),
    # (SPARTAN, down to FALL DAMAGE, the seventh row, after SHIELD TYPE, MAXIMUM HEALTH, HEALTH, SHIELD BLEED, MELEE and
    # HARDCORE: HALO 2 in AE TEAM SLY since revision 28,
    # OFF in the practice modes; the values go round OFF, CLASSIC, HALO 2: one step right from HALO 2 is OFF, two CLASSIC, three HALO 2)
    ("fall-damage", "AE TEAM SLY", "1920x1080", 100, ("pad:rt", "pad:rt") + ("pad:down",) * 6),
    ("fall-halo2", "AE TEAM SLY", "1920x1080", 100, ("pad:rt", "pad:rt") + ("pad:down",) * 6 + ("pad:right",) * 3),
    # (SPARTAN, down to MELEE, the fifth row, after SHIELD TYPE, MAXIMUM HEALTH, HEALTH and SHIELD BLEED)
    ("melee", "AE TEAM SLY", "1920x1080", 100, ("pad:rt", "pad:rt") + ("pad:down",) * 4),
    ("melee-130", "AE TEAM SLY", "1920x1080", 130, ("pad:rt", "pad:rt") + ("pad:down",) * 4),
    # (one step right: AE, changed, its longer help)
    ("melee-ae", "AE TEAM SLY", "1920x1080", 100, ("pad:rt", "pad:rt") + ("pad:down",) * 4 + ("pad:right",)),
    ("melee-ae-130", "AE TEAM SLY", "1920x1080", 130, ("pad:rt", "pad:rt") + ("pad:down",) * 4 + ("pad:right",)),
    # (WEAPONS > WEAPON PACKS: the row is the fifth of WEAPONS; A opens the sub-screen)
    ("packs-open", "AE TEAM SLY", "1920x1080", 100, PACKS_OPEN),
    ("packs-open-130", "AE TEAM SLY", "1920x1080", 130, PACKS_OPEN),
    # (the screen's one WEAPON PACKS switch is its first row (on: the packs are on in AE TEAM SLY): A turns every pack off)
    ("packs-third", "AE TEAM SLY", "1920x1080", 100, PACKS_OPEN + ("pad:a",)),
    ("packs-third-130", "AE TEAM SLY", "1920x1080", 130, PACKS_OPEN + ("pad:a",)),
    # (down to PACK WEAPONS ON MAP, A flips it)
    ("packs-not-installed", "AE TEAM SLY", "1920x1080", 100, PACKS_OPEN + ("pad:down", "pad:a")),
    # (the loadout CUSTOM; down two rows to PRIMARY WEAPON, A: its values, the stock twelve and every active weapon the
    # cache carries, the eight packs first; then B, B: back to WEAPONS, the sub-screen closed with the eight packs on)
    ("packs-primary", "AE TEAM SLY", "1920x1080", 100, PACKS_OPEN + ("pad:down",) * 2 + ("pad:a",)),
    ("packs-back", "AE TEAM SLY", "1920x1080", 100, PACKS_OPEN + ("pad:down",) * 2 +
     ("pad:a", "pad:b", "pad:b")),
    # (A: every pack off, then Y: DEFAULTS of this screen only, confirmed)
    ("packs-defaults", "AE TEAM SLY", "1920x1080", 100, PACKS_OPEN + ("pad:a", "pad:y", "pad:down", "pad:a")),
    # (Y SAVE AS NEW from a pad: "Name the game type", the free name selected, AE's keyboard beside it)
    ("name-new", "AE TEAM SLY", "1920x1080", 100, ("pad:y", "wait")),
    ("name-new-130", "AE TEAM SLY", "1920x1080", 130, ("pad:y", "wait")),
    # (a name typed on the keyboard over the selected one, twelve letters (the stored name keeps eleven, the display
    # name the whole), START saves)
    ("name-typed", "AE TEAM SLY", "1920x1080", 100, ("pad:y", "wait") + tuple(f"type:{c}" for c in "ABCDEFGHIJKL") +
     ("pad:start", "wait")),
    # (the keyboard's X takes the selected name away, its START: refused, nothing saved)
    ("name-empty", "AE TEAM SLY", "1920x1080", 100, ("pad:y", "wait", "pad:x", "pad:start", "wait")),
    # (a change, B, up to SAVE AS COPY, A: named first; the keyboard's B: back to the leave dialog, nothing saved)
    ("name-copy-back", "AE TEAM SLY", "1920x1080", 100, ("pad:down", "pad:right", "pad:b", "wait", "pad:up", "pad:up", "pad:up",
                                                         "pad:a", "wait", "pad:b", "wait")),
)
# (the cases that run longer than EXIT_AFTER: their seconds)
CASE_EXIT = {"name-typed": 36, "packs-back": 40, "packs-primary": 36}
# (the environment a case adds: the loadout CUSTOM for the start weapons' list)
CASE_ENV = {"packs-third": {"HALO_AE_TEST_SET": "SMG PACK=1;CARBINE PACK=1"},
            "packs-third-130": {"HALO_AE_TEST_SET": "SMG PACK=1;CARBINE PACK=1"},
            "packs-primary": {"HALO_AE_TEST_SET": "LOADOUT=1;SMG PACK=1"},
            "packs-back": {"HALO_AE_TEST_SET": "LOADOUT=1;SMG PACK=1"}}

# the rows set by value index, the copy renamed, saved as new and read back from the file (the tests' hooks in
# ae_screen_game_options.c; the harness types no text): name, SET, NAME, what the file must hold
SAVES = (
    # (AE TEAM SLY has seven packs on since seed revision 29, the NEEDLER the eighth since revision 31)
    ("save-packs", "BATTLE RIFLE PACK=1;SMG PACK=1;PACK WEAPONS ON MAP=1;STARTING FRAGS=3;STARTING PLASMAS=2;BOTTOMLESS CLIP=1;"
     "LOADOUT=1;PRIMARY WEAPON=12;SECONDARY WEAPON=13", "GORS TEST",
     {"BATTLE RIFLE PACK": 1, "SMG PACK": 1, "SUPPRESSED SMG PACK": 1, "CARBINE PACK": 1, "SUPPRESSED AR PACK": 1,
      "DMR PACK": 1, "EVO RIFLE PACK": 1,
      "PACK WEAPONS ON MAP": 1, "STARTING FRAGS": 3, "STARTING PLASMAS": 2, "BOTTOMLESS CLIP": 1, "PRIMARY WEAPON": 12,
      "SECONDARY WEAPON": 13, "LOADOUT": 1}),
    # (the BR joins a game whose loadout names the SMG and the carbine: both keep their weapon, the carbine now the
    # third pack on, which starts as well since any pack on can start: rank 3 in universal_variant.flags' later bits)
    ("save-remap", "SMG PACK=1;CARBINE PACK=1;LOADOUT=1;PRIMARY WEAPON=13;SECONDARY WEAPON=15;BATTLE RIFLE PACK=1",
     "GORS REMAP", {"PRIMARY WEAPON": 13, "SECONDARY WEAPON": 15, "CARBINE PACK": 1, "BATTLE RIFLE PACK": 1}),
    # (a pack turned off: the slot that took its weapon plays the stock one)
    ("save-pack-off", "SMG PACK=1;LOADOUT=1;PRIMARY WEAPON=13;SMG PACK=0", "GORS OFF",
     {"SMG PACK": 0, "PRIMARY WEAPON": 2}),
    # (NAME untouched: the old name and " 2", as before)
    ("save-default-name", "", None, {}),
    # (SPAWNS MODERN and BALL MELEE LETHAL share one byte of the file: each read back, the other kept)
    ("save-spawns", "SPAWNS=1", "GORS SPAWN", {"SPAWNS": 1, "BALL MELEE": 0}),
    ("save-spawns-melee", "BALL MELEE=1;SPAWNS=1", "GORS BOTH", {"SPAWNS": 1, "BALL MELEE": 1}),
    ("save-melee-only", "BALL MELEE=1", "GORS MELEE", {"SPAWNS": 1, "BALL MELEE": 1}),
    # (FALL DAMAGE HALO 2 shares the byte with BALL MELEE and SPAWNS: each read back, the others kept)
    ("save-fall", "FALL DAMAGE=2", "GORS FALL", {"FALL DAMAGE": 2, "BALL MELEE": 0, "SPAWNS": 1}),
    ("save-fall-all", "BALL MELEE=1;FALL DAMAGE=2;SPAWNS=0", "GORS ALL3", {"FALL DAMAGE": 2, "BALL MELEE": 1, "SPAWNS": 0}),
    ("save-fall-off", "FALL DAMAGE=0", "GORS FOFF", {"FALL DAMAGE": 0, "BALL MELEE": 0}),
    ("save-classic-again", "FALL DAMAGE=2;FALL DAMAGE=1", "GORS CLASS", {"FALL DAMAGE": 1, "BALL MELEE": 0}),
    # (the old name typed in as NAME is no rename: the same number)
    ("save-stock-values", "", "AE TEAM SLY", {}),
)


def play(cfg, out, name, gametype, presses, window, scale):
    env = dict({"HALO_ARENA_MENUS_SCALE": str(scale), "HALO_AE_TEST_GAMETYPE": gametype}, **CASE_ENV.get(name, {}))
    return menus.play(cfg, out, name, views=SCREEN, window=window, env=env, shots=8,
                      exit_after=CASE_EXIT.get(name, EXIT_AFTER),
                      test_input=menus.menu_input(*presses) if presses else menus.menu_input("wait"))


def lines(text, start):
    return [line.split(start, 1)[1] for line in text.splitlines() if start in line]


def play_save(cfg, out, name, sets, rename):
    result = _play_save(cfg, out, name, sets, rename)
    shutil.rmtree(out / name / "shots", ignore_errors=True)
    return result


def _play_save(cfg, out, name, sets, rename):
    env = {"HALO_AE_TEST_GAMETYPE": "AE TEAM SLY", "HALO_AE_TEST_SAVE": "1"}
    if sets:
        env["HALO_AE_TEST_SET"] = sets
    if rename:
        env["HALO_AE_TEST_NAME"] = rename
    return menus.play(cfg, out, name, views=SCREEN, window="1920x1080", env=env, shots=1, exit_after=EXIT_AFTER,
                      test_input=menus.menu_input("wait"))


def values(text):
    """the logged value lines as {label: index}: a label's first (Firefight's PRIMARY WEAPON and SECONDARY WEAPON,
    listed after the loadout's, share their labels)"""
    found = {}
    for line in lines(text, "ae game options: value "):
        label, _, index = line.rpartition("=")
        found.setdefault(label, int(index))
    return found


def run_cases(cfg, out, only=()):
    """the cases (only those named, when names are given)"""
    runs = {}
    for name, gametype, window, scale, presses in CASES:
        if only and name not in only:
            continue
        result, text, pngs = play(cfg, out, name, gametype, presses, window, scale)
        frame = None
        if pngs:
            frame = out / f"{name}.png"
            frame.write_bytes(pngs[-1].read_bytes())
        # (the box's disk is shared: the frames' copies of a run go once the last one is kept)
        shutil.rmtree(out / name / "shots", ignore_errors=True)
        runs[name] = (result, text, frame)
    return runs


@pytest.fixture(scope="module")
def cfg():
    c = menus.config()
    if not c:
        pytest.skip("needs the ae_test harness config (data_dir with maps) and a built game ($AE_MENUS_BUILD)")
    return c


@pytest.fixture(scope="module")
def runs(cfg):
    return run_cases(cfg, menus.out_dir(cfg, "game-options"))


@pytest.fixture(scope="module")
def saves(cfg):
    out = menus.out_dir(cfg, "game-options-saves")
    return {name: (play_save(cfg, out, name, sets, rename)[1], rename, expected)
            for name, sets, rename, expected in SAVES}


def test_opens_on_the_gametype(runs):
    for name, gametype, *_ in CASES:
        _, text, frame = runs[name]
        opened = lines(text, "ae game options: open ")
        assert opened and opened[0].startswith(f"'{gametype}'"), (name, opened)
        assert not lines(text, "the model has"), name
        assert frame, name


def test_a_step_changes_the_copy(runs):
    _, text, _ = runs["slay-changed"]
    assert "SPARTAN" in lines(text, "ae game options: group ")
    assert "SHIELD TYPE NONE" in lines(text, "ae game options: set ")
    assert lines(text, "ae game options: closed ")[-1:] != ["(0 changed)"]


def test_leaving_with_changes_asks(runs):
    # (B with a change asks first; an AE gametype is never saved over: SAVE is not offered)
    _, text, _ = runs["slay-leave"]
    assert lines(text, "ae game options: leave: asked ") == ["(save over: no)"], lines(text, "ae game options: leave")
    assert not lines(text, "ae game options: closed ")


def test_leaving_can_discard(runs):
    # (DISCARD, above KEEP EDITING: the changes go, nothing is saved)
    _, text, _ = runs["slay-discard"]
    said = lines(text, "ae game options: ")
    assert "leave: discarded" in said, said
    assert not any(line.startswith("saved") for line in said), said


def test_vehicles_destructible_row(runs):
    # (VEHICLES' second row, after VEHICLE RESPAWN TIME, at 100 % and 130 %)
    for name in ("vehicles", "vehicles-130"):
        _, text, _ = runs[name]
        assert "VEHICLES" in lines(text, "ae game options: group "), name
        assert "VEHICLES DESTRUCTIBLE" in lines(text, "ae game options: focus "), (name, lines(text, "ae game options: focus "))


def test_the_filter_chips(runs):
    # (RB twice: CHANGED (0.9.3: always selectable, a card when empty), then the next filter that has rows)
    for name, wanted in (("filter-classic", "CLASSIC"), ("filter-community", "COMMUNITY"), ("filter-ae", "AE"),
                         ("filter-ae-130", "AE"), ("filter-nhe", "CLASSIC COMP")):
        said = lines(runs[name][1], "ae game options: filter ")
        assert said and said[-1].startswith(wanted + " ("), (name, said)
    # (the counts: NHE's two rows even off an NHE map)
    assert lines(runs["filter-nhe"][1], "ae game options: filter ")[-1] == "CLASSIC COMP (2 rows)"
    counts = {line.split(" (")[0]: int(line.split(" (")[1].split(" ")[0])
              for name in ("filter-classic", "filter-community", "filter-ae")
              for line in lines(runs[name][1], "ae game options: filter ")}
    # (the AE rows outnumber the classic ones since the second-generation settings, 0.7.5)
    assert counts["COMMUNITY"] >= 3 and counts["AE"] >= 10 and counts["CLASSIC"] >= 10, counts


def test_changed_empty_and_y_reset(runs):
    # (0.9.3 RB with nothing changed: CHANGED stays, 0 rows; X on a changed row: one option back, no dialog)
    assert lines(runs["changed-empty"][1], "ae game options: filter ")[-1:] == ["CHANGED (0 rows)"]
    text = runs["slay-x-reset"][1]
    assert lines(text, "ae game options: reset ")[-1:] and "KILLS TO WIN" in lines(text, "ae game options: reset ")[-1]
    assert "ae game options: defaults" not in text


def test_the_changed_filter_lists_what_changed(runs):
    said = lines(runs["filter-changed-on"][1], "ae game options: filter ")
    assert said[-1:] == ["CHANGED (1 rows)"], said
    # (LB again: ALL, the changed row still focused)
    back = lines(runs["filter-changed"][1], "ae game options: filter ")
    assert back[-2:] == ["CHANGED (1 rows)", "ALL (%s rows)" % back[-1].split("(")[1].split(" ")[0]], back
    assert "KILLS TO WIN" in lines(runs["filter-changed"][1], "ae game options: focus ")[-1:]


def test_spawns_row(runs):
    # (RESPAWN's sixth row, after RESPAWN TIME MODIFIER, an AE row: MODERN since seed revision 27, one step right: CLASSIC)
    assert "SPAWNS" in lines(runs["spawns"][1], "ae game options: focus ")[-1:]
    assert "SPAWNS CLASSIC" in lines(runs["spawns-modern"][1], "ae game options: set ")


def test_melee_row(runs):
    # (SPARTAN's MELEE row, the fifth, after SHIELD BLEED; at both UI scales)
    assert "MELEE" in lines(runs["melee"][1], "ae game options: focus ")[-1:]
    assert "MELEE" in lines(runs["melee-130"][1], "ae game options: focus ")[-1:]
    assert "MELEE MODERN" in lines(runs["melee-ae"][1], "ae game options: set ")[-1:]


def test_fall_damage_rows(runs):
    # (SPARTAN's FALL DAMAGE has three values)
    assert "FALL DAMAGE" in lines(runs["fall-damage"][1], "ae game options: focus ")[-1:]
    assert lines(runs["fall-halo2"][1], "ae game options: set ") == ["FALL DAMAGE OFF", "FALL DAMAGE CLASSIC",
                                                                      "FALL DAMAGE HALO 2"]


def test_a_number_row_ends_its_list_in_type_a_number(runs):
    _, text, _ = runs["number-keyboard"]
    assert "KILLS TO WIN" in lines(text, "ae game options: focus ")[-1:]
    assert lines(text, "ae game options: number ") == ["keyboard"], lines(text, "ae game options: number ")
    # (nothing was set: the keyboard is open on an empty or the current number)
    assert not lines(text, "ae game options: set "), lines(text, "ae game options: set ")


def test_the_mode_groups(runs):
    assert "CAPTURE THE FLAG" in lines(runs["ctf-mode"][1], "ae game options: group ")
    assert "ODDBALL" in lines(runs["ball-mode"][1], "ae game options: group ")


@pytest.mark.parametrize("name", [save[0] for save in SAVES])
def test_new_rows_survive_save_as_new(saves, name):
    text, rename, expected = saves[name]
    assert not lines(text, "the model has"), name
    assert not lines(text, "test: save failed"), name
    saved = lines(text, "ae game options: saved as new ")
    assert saved, name
    # a typed name is kept as typed when free, else (and with none typed) the old name, cut to 11 characters with the number
    if rename and rename != "AE TEAM SLY":
        assert saved[0].startswith(f"'{rename}'"), saved
    else:
        assert saved[0].startswith("'AE TEAM S 2'"), saved
    assert any(line.startswith("'") for line in lines(text, "ae game options: test: reopened ")), name
    got = values(text)
    for label, index in expected.items():
        assert got.get(label) == index, (name, label, got.get(label), index)


def test_weapon_packs_opens(runs):
    # (WEAPONS' WEAPON PACKS row opens the sub-screen on its one WEAPON PACKS switch, PACK WEAPONS ON MAP, PRIMARY and
    # SECONDARY under their two headers = 6 rows; all eight packs on in AE TEAM SLY: seed revision 31 names the NEEDLER)
    for name in ("packs-open", "packs-open-130"):
        _, text, _ = runs[name]
        assert "WEAPON PACKS" in lines(text, "ae game options: focus "), name
        assert lines(text, "ae game options: weapon packs open ") == ["(6 rows, on: 8 ON)"], name
        assert lines(text, "ae game options: packs focus ")[:1] == ["WEAPON PACKS"], name


def test_weapon_packs_third_pack(runs):
    for name in ("packs-third", "packs-third-130"):
        _, text, _ = runs[name]
        sets = lines(text, "ae game options: set ")
        # (the hook's two are on already; A on the one switch, on in AE TEAM SLY, turns every pack off)
        assert sets == ["SMG PACK ON", "CARBINE PACK ON", "WEAPON PACKS OFF"], (name, sets)
        assert lines(text, "ae game options: packs focus ")[-1] == "WEAPON PACKS", name


def test_weapon_packs_a_flips_the_focused_switch(runs):
    # (the second row is PACK WEAPONS ON MAP: A flips it, and no pack row is listed)
    _, text, _ = runs["packs-not-installed"]
    assert lines(text, "ae game options: packs focus ")[-1] == "PACK WEAPONS ON MAP"
    sets = lines(text, "ae game options: set ")
    assert len(sets) == 1 and sets[0].startswith("PACK WEAPONS ON MAP "), sets


def test_weapon_packs_primary_lists_the_cache_weapons(runs):
    _, text, _ = runs["packs-primary"]
    offered = lines(text, "ae game options: offered PRIMARY WEAPON ")
    assert offered, lines(text, "ae game options: ")[-8:]
    names = offered[-1].split(",")
    assert names[:12] == ["NONE", "RANDOM", "ASSAULT RIFLE", "PISTOL", "SHOTGUN", "SNIPER RIFLE", "ROCKET LAUNCHER",
                          "PLASMA PISTOL", "PLASMA RIFLE", "NEEDLER", "FUEL ROD", "FLAMETHROWER"], names
    # (all eight packs on in AE TEAM SLY: they start the registry's list, in registry id order; the weapons after them are
    # the other active weapons the cache carries, by the registry's display names, the 8th pack's NEEDLER included)
    assert names[12:19] == ["BATTLE RIFLE", "SMG", "SUPPRESSED SMG", "CARBINE", "SUPPRESSED AR", "DMR", "EVO RIFLE"], names
    assert len(names) == len(set(names)), names


def test_weapon_packs_back_to_equipment(runs):
    # (B closes the picker, B the sub-screen: back on EQUIPMENT, GAME OPTIONS still open)
    _, text, _ = runs["packs-back"]
    assert lines(text, "ae game options: weapon packs closed ") == ["(on: 8 ON)"]
    assert not lines(text, "ae game options: closed ")


def test_weapon_packs_defaults_this_screen_only(runs):
    _, text, _ = runs["packs-defaults"]
    assert "WEAPON PACKS OFF" in lines(text, "ae game options: set ")
    assert lines(text, "ae game options: defaults ") == ["(weapon packs)"]
    assert not [line for line in text.splitlines() if line.rstrip().endswith("ae game options: defaults")]


def test_save_as_new_asks_for_a_name(runs):
    # (X opens the naming step on the free name, from a pad with AE's keyboard; nothing saved yet)
    for name in ("name-new", "name-new-130"):
        said = lines(runs[name][1], "ae game options: ")
        assert "naming 'AE TEAM S 2' (save as new)" in said, (name, said)
        assert not any(line.startswith("saved as new") for line in said), (name, said)


def test_save_as_new_under_the_typed_name(runs):
    # (twelve letters typed over the free name: saved under its first eleven, the whole kept as the display name)
    said = lines(runs["name-typed"][1], "ae game options: ")
    saved = [line for line in said if line.startswith("saved as new ")]
    assert saved and saved[0].startswith("saved as new 'ABCDEFGHIJK'"), said
    assert "display name 'ABCDEFGHIJKL': set" in said, said


def test_save_as_new_refuses_an_empty_name(runs):
    said = lines(runs["name-empty"][1], "ae game options: ")
    assert "naming: refused (empty) ''" in said, said
    assert not any(line.startswith("saved as new") for line in said), said


def test_save_as_copy_names_first_and_b_goes_back(runs):
    said = lines(runs["name-copy-back"][1], "ae game options: ")
    assert "naming 'AE TEAM S 2' (save as copy)" in said, said
    assert "naming: cancelled" in said, said
    assert len([line for line in said if line.startswith("leave: asked ")]) == 2, said
    assert not any(line.startswith("saved as new") for line in said), said


def test_the_pack_rows_and_name_are_in_the_table(runs):
    # (every new row has a glue encoding of the model's value count)
    for name, *_ in CASES:
        assert not lines(runs[name][1], "the model has"), name


if __name__ == "__main__":
    c = menus.config()
    if not c:
        sys.exit("needs the ae_test harness config and a built game ($AE_MENUS_BUILD)")
    folder = menus.out_dir(c, "game-options")
    done = run_cases(c, folder, tuple(sys.argv[1:]))
    frames = [done[n][2] for n, *_ in CASES if n in done and done[n][2]]
    if frames:
        print(menus.tile(frames, folder / "sheet.png", width=960, columns=2))
    for n, (result, text, frame) in done.items():
        print(n, frame, lines(text, "ae game options: ")[-3:])
