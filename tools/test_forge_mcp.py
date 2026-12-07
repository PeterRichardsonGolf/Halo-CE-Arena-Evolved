"""Tests of tools/forge_mcp.py: the line builders, the parsers against console lines as the game writes them, and the console client
against a made-up game. No game needed."""
import socket
import sys
from pathlib import Path

import pytest

sys.path.insert(0, str(Path(__file__).resolve().parent))

import forge_mcp as fm  # noqa: E402


def test_number_and_whole():
    assert fm.number(10) == "10" and fm.number(-20.5) == "-20.5" and fm.number(0.1234567) == "0.123" and fm.number(-0.0001) == "0"
    with pytest.raises(fm.ForgeError):
        fm.number(float("nan"))
    with pytest.raises(fm.ForgeError):
        fm.number("x")
    assert fm.whole(4095) == "4095"
    for bad in (-1, 4096, "a"):
        with pytest.raises(fm.ForgeError):
            fm.whole(bad)


def test_tag_and_names():
    assert fm.tag_path("vehicles/warthog/warthog") == "vehicles\\warthog\\warthog"
    # (a palette tag with spaces goes in double quotes, which the console groups as one word)
    assert fm.tag_path("vehicles\\c gun turret\\c gun turret_mp") == '"vehicles\\c gun turret\\c gun turret_mp"'
    assert fm.line_place("scenery\\rocks\\boulder crouch", 1, 2, 3) == 'forge place "scenery\\rocks\\boulder crouch" 1 2 3'
    for bad in ("a;b", "a\nb", "", "x" * 91, 'a"b', "a  b"):
        with pytest.raises(fm.ForgeError):
            fm.tag_path(bad)
    assert fm.map_name("s3_test2") == "s3_test2"
    for bad in ("", "A", "a-b", "a b", "a" * 49):
        with pytest.raises(fm.ForgeError):
            fm.map_name(bad)
    assert fm.level_name("bloodgulch") == "bloodgulch" and fm.level_name("levels\\test\\x@ce") == "levels\\test\\x@ce"
    with pytest.raises(fm.ForgeError):
        fm.level_name("a b")


def test_line_builders():
    assert fm.line_place("scenery\\x") == "forge place scenery\\x"
    assert fm.line_place("scenery\\x", 1, 2.5, -3, 90) == "forge place scenery\\x 1 2.5 -3 90"
    assert fm.line_place("scenery\\x", 1, 2, 3) == "forge place scenery\\x 1 2 3"
    for args in ((1, 2, None), (None, None, None, 5)):
        with pytest.raises(fm.ForgeError):
            fm.line_place("scenery\\x", *args)
    assert fm.line_move(3, 1, 2, 3) == "forge move 3 1 2 3" and fm.line_delete(4) == "forge delete 4" and fm.line_copy(0) == "forge copy 0"
    assert fm.line_where("last") == "forge where last" and fm.line_where(7) == "forge where 7"
    with pytest.raises(fm.ForgeError):
        fm.line_where("everything")
    assert fm.line_volume("gravity") == "forge volume gravity" and fm.line_volume("gravity", 25) == "forge volume gravity 25"
    assert fm.line_volume("gravity", 0, 1, 2, 3) == "forge volume gravity 0 1 2 3"
    assert fm.line_volume("trigger") == "forge volume trigger" and fm.line_volume("patrol", 20) == "forge volume patrol 20"
    assert fm.line_volume("seal") == "forge volume seal" and fm.line_volume("nospawn") == "forge volume nospawn"
    for args in (("fog",), ("kill", None, 1, 2, 3), ("kill", 5, 1, 2), ("gravity", 1001), ("oneway", 0, 1, 2, 3), ("trigger", 0, 1, 2, 3),
                 ("seal", 0, 1, 2, 3)):
        with pytest.raises(fm.ForgeError):
            fm.line_volume(*args)
    assert fm.line_camera(1, 2, 30) == "forge camera 1 2 30" and fm.line_camera(1, 2, 30, 90, -85) == "forge camera 1 2 30 90 -85"
    for args in ((1, 2, 3, None, -45), (1, 2, 3, 0, -86)):
        with pytest.raises(fm.ForgeError):
            fm.line_camera(*args)
    assert all(len(fm.line_place(t, -1234.5678, 99.99, 100.25, 359.9)) < fm.LINE for t in list(fm.SPAWN_TAGS.values()) + list(fm.OBJECTIVE_TAGS.values()))
    # (a team after the yaw: a hill's number; the yaw 0 when only the team is given; a team needs x y z)
    assert fm.line_place("objective\\koth_hill", 1, 2, 3, 45, 3) == "forge place objective\\koth_hill 1 2 3 45 3"
    assert fm.line_place("objective\\koth_hill", 1, 2, 3, None, 31) == "forge place objective\\koth_hill 1 2 3 0 31"
    for args in ((None, None, None, None, 2), (1, 2, 3, 0, -1), (1, 2, 3, 0, 32768), (1, 2, 3, 0, "a")):
        with pytest.raises(fm.ForgeError):
            fm.line_place("objective\\koth_hill", *args)
    assert len(fm.line_place("objective\\koth_hill", -1234.5678, 99.99, 100.25, 359.9, 32767)) < fm.LINE
    assert fm.line_export("layout_one") == "forge export layout_one" and fm.line_import("layout_one") == "forge import layout_one"
    for bad in ("Layout", "a b", "", "../x"):
        with pytest.raises(fm.ForgeError):
            fm.line_export(bad)
        with pytest.raises(fm.ForgeError):
            fm.line_import(bad)


def test_spawn_and_objective_tags():
    assert fm.spawn_tag("RED") == "spawn\\player_red" and fm.spawn_tag("ffa") == "spawn\\player_ffa"
    assert fm.objective_tag("ctf_blue") == "objective\\ctf_flag_blue" and fm.objective_tag("hill") == "objective\\koth_hill"
    with pytest.raises(fm.ForgeError):
        fm.spawn_tag("green")
    with pytest.raises(fm.ForgeError, match="Search and Destroy"):
        fm.objective_tag("snd")
    with pytest.raises(fm.ForgeError):
        fm.objective_tag("flagpole")


def test_raw_line():
    assert fm.raw_line("snap 45") == "forge snap 45" and fm.raw_line("forge face") == "forge face"
    for bad in ("snap\r\nquit", "forge x\ny", "forge " + "a" * 120):
        with pytest.raises(fm.ForgeError):
            fm.raw_line(bad)


DUMP_LINES = [
    "forge dump: n=7 kind=spawn tag=spawn\\player_red x=10.00 y=-20.50 z=3.00 yaw=90.0 pitch=0.0 roll=0.0 team=0 own=0",
    "forge dump: n=2 kind=vehicle tag=vehicles\\warthog\\warthog x=1.00 y=2.00 z=3.00 yaw=-45.0 pitch=0.0 roll=0.0 team=0 own=0",
    "forge dump: end count=2",
]


def test_parse_dump():
    dump = fm.parse_dump(["noise"] + DUMP_LINES)
    assert dump["count"] == 2 and [i["n"] for i in dump["items"]] == [2, 7]
    spawn = dump["items"][1]
    assert spawn["kind"] == "spawn" and spawn["tag"] == "spawn\\player_red" and spawn["x"] == 10.0 and spawn["y"] == -20.5 and spawn["yaw"] == 90.0
    assert spawn["team"] == 0 and spawn["own"] is False
    assert fm.parse_dump(["forge dump: end count=0"]) == {"count": 0, "items": []}
    with pytest.raises(fm.ForgeError, match="no end"):
        fm.parse_dump(DUMP_LINES[:2])
    with pytest.raises(fm.ForgeError, match="lost"):
        fm.parse_dump(DUMP_LINES[:1] + DUMP_LINES[2:])
    # (the settings after own: gametypes and scale; a line without them reads 0 and 0)
    assert spawn["gametypes"] == 0 and spawn["scale"] == 0.0
    set_line = ("forge dump: n=3 kind=scenery tag=scenery\\rocks\\boulder crouch x=1.00 y=2.00 z=3.00 yaw=0.0 pitch=0.0 roll=0.0 "
                "team=0 own=0 gametypes=10 scale=1.50")
    item = fm.parse_dump([set_line, "forge dump: end count=1"])["items"][0]
    assert item["tag"] == "scenery\\rocks\\boulder crouch" and item["gametypes"] == 10 and item["scale"] == 1.5
    other = dict(item, gametypes=0)
    assert not fm.same_layout({"items": [item]}, {"items": [other]})
    # a duplicate (the console echoed to the log too) counts once
    assert fm.parse_dump(DUMP_LINES[:1] + DUMP_LINES)["count"] == 2


def test_same_layout_ignores_numbers():
    a = fm.parse_dump(DUMP_LINES)
    b = fm.parse_dump([DUMP_LINES[0].replace("n=7", "n=0"), DUMP_LINES[1].replace("n=2", "n=1"), DUMP_LINES[2]])
    assert fm.same_layout(a, b)
    moved = fm.parse_dump([DUMP_LINES[0].replace("x=10.00", "x=10.50"), DUMP_LINES[1], DUMP_LINES[2]])
    assert not fm.same_layout(a, moved)


def test_layout_contained():
    a = fm.parse_dump(DUMP_LINES)
    big = fm.parse_dump(DUMP_LINES[:1].copy() + [DUMP_LINES[1].replace("n=2", "n=9"), "forge dump: n=3 kind=scenery tag=x x=0.00 y=0.00 z=0.00 yaw=0.0 "
                                                 "pitch=0.0 roll=0.0 team=0 own=1", "forge dump: end count=3"])
    assert fm.layout_contained(a, big) and not fm.layout_contained(big, a) and fm.layout_contained(a, a)


def test_parse_status_and_maps():
    status = fm.parse_status("forge: session on, mode Monitor, 3 placed, base map 1234 tags, network version 77; tags ok; editors all")
    assert status["session"] is True and status["mode"] == "Monitor" and status["placed"] == 3 and status["base_tags"] == 1234
    assert fm.parse_status("forge: no session")["text"] == "forge: no session"
    maps = fm.parse_maps(["forge maps: file=s3test base=BLOODGULCH level=s3test objects=12 readable=1 downloaded=0 name=My Test Map",
                          "forge maps: file=old base=- level=- objects=0 readable=0 downloaded=1 name=old", "forge: 2 saved maps"])
    assert maps[0] == {"file": "s3test", "base": "BLOODGULCH", "level": "s3test", "objects": 12, "readable": True, "downloaded": False,
                       "name": "My Test Map"}
    assert maps[1]["base"] is None and maps[1]["readable"] is False and maps[1]["downloaded"] is True


def test_parse_where():
    found = fm.parse_where([
        "forge dev: where #5 vehicles\\warthog\\warthog: at 1.00 2.00 3.00, rests 0.10 above the ground, 5.00 from you, bearing -10 degrees, in view",
        "forge dev: where #6 x: at 4.00 5.00 6.00, hovers 2.50 above the ground, no viewer", "forge dev: where all: 2 placed"])
    assert found[0]["what"].startswith("#5 ") and found[0]["rests"] is True and found[0]["distance"] == 5.0 and found[0]["sight"] == "in view"
    assert found[1]["rests"] is False and found[1]["above_ground"] == 2.5 and "sight" not in found[1]


def test_edit_results():
    ok, text, f = fm.edit_result("place", ["forge dev: placed vehicles\\warthog\\warthog as #7 at 1.00 2.00 3.00"])
    assert ok and f == {"n": 7, "tag": "vehicles\\warthog\\warthog", "x": 1.0, "y": 2.0, "z": 3.0}
    ok, text, f = fm.edit_result("place", ["forge dev: could not place scenery\\x as #-1 at 1.00 2.00 3.00"])
    assert not ok
    ok, text, f = fm.edit_result("place", ["forge dev: place: the palette has no x (10 entries, 0 of the map's own, 1 vehicles)"])
    assert not ok and "palette has no x" in text
    ok, text, f = fm.edit_result("copy", ["forge dev: copied #3 as #9"])
    assert ok and f["n"] == 9
    ok, text, f = fm.edit_result("move", ["forge dev: moved #3 to 1.00 2.00 3.00"])
    assert ok and f == {"n": 3, "x": 1.0, "y": 2.0, "z": 3.0}
    assert not fm.edit_result("move", ["forge dev: #3 is not placed"])[0]
    ok, text, f = fm.edit_result("delete", ["forge dev: deleted #3, 4 placed now"])
    assert ok and f == {"n": 3, "placed_now": 4}
    assert not fm.edit_result("delete", ["forge dev: #3 is not placed"])[0]
    ok, text, f = fm.edit_result("volume", ["forge dev: volume kill as #12 at 1.00 2.00 3.50, 4.00 x 4.00 x 4.00, 0"])
    assert ok and f["n"] == 12 and f["kind"] == "kill"
    assert fm.edit_result("save", ["forge dev: save s3test: saved"]) == (True, "forge dev: save s3test: saved", {"name": "s3test"})
    assert not fm.edit_result("save", ["forge dev: save s3test: not saved"])[0]
    ok, text, f = fm.edit_result("clear", ["forge dev: cleared 6 placed, 0 left"])
    assert ok and f == {"cleared": 6, "left": 0}
    ok, text, f = fm.edit_result("camera", ["forge dev: camera at 0.00 0.00 80.00, yaw 90 pitch -85 degrees"])
    assert ok and f["z"] == 80.0 and f["pitch"] == -85.0
    assert not fm.edit_result("place", [])[0]
    ok, text, f = fm.edit_result("export", ["forge dev: export layout_one: 8 placed things to d:\\forge_layouts\\layout_one.txt"])
    assert ok and f == {"name": "layout_one", "count": 8, "path": "d:\\forge_layouts\\layout_one.txt"}
    assert not fm.edit_result("export", ["forge dev: export layout_one: d:\\forge_layouts\\layout_one.txt could not be written"])[0]
    ok, text, f = fm.edit_result("import", ["forge dev: import layout_one: 7 placed, 0 could not be, 1 not in the palette, 2 left out "
                                            "(volumes, AI, routes, Firefight), 0 the map's own"])
    assert ok and f == {"name": "layout_one", "placed": 7, "failed": 0, "not_in_palette": 1, "left_out": 2, "map_own": 0,
                        "unreadable": 0}
    ok, text, f = fm.edit_result("import", ["forge dev: import layout_one: 7 placed, 0 could not be, 1 not in the palette, 2 left out "
                                            "(volumes, AI, routes, Firefight), 0 the map's own, 3 unreadable"])
    assert ok and f["unreadable"] == 3 and f["placed"] == 7
    assert not fm.edit_result("import", ["forge dev: import x: no layout d:\\forge_layouts\\x.txt (forge export <name> makes one)"])[0]
    assert not fm.edit_result("import", ["forge dev: import x: the layout is of levels\\test\\a\\a, this session is on levels\\test\\b\\b"])[0]


def test_answer_lines():
    assert fm.is_answer_line("error: forge: no session (forge start <map> first)") and fm.is_answer_line("forge: ready")
    assert fm.is_answer_line("forge load: s3test opens as a session on s3test once the menus are up")
    assert not fm.is_answer_line("forge dev: placed x as #1") and not fm.is_answer_line("forge dump: end count=0")
    assert not fm.is_answer_line("forge maps: file=a") and not fm.is_answer_line("forge place x", "forge place x") and not fm.is_answer_line("")


def test_clean_echo():
    sent = ["forge ready", "forge place scenery\\x 1 2 3"]
    assert fm.clean_echo("forge dev: placed x as #3 at 1.00 2.00 3.00forge ready", sent) == "forge dev: placed x as #3 at 1.00 2.00 3.00"
    assert fm.clean_echo("forge: edit 1 asked for (a)forge plac", sent) == "forge: edit 1 asked for (a)"
    assert fm.clean_echo("forge: ready", sent) == "forge: ready" and fm.clean_echo("forge ready", sent) == "forge ready"
    assert fm.clean_echo("forge dump: end count=2", sent) == "forge dump: end count=2"


class FakeGame:
    """a console socket of a made-up game: answers the forge lines the way the game's words go"""

    def __init__(self):
        self.out = b""
        self.placed = {}
        self.queue = []
        self.next = 0
        self.sent = []
        self.layouts = {}

    def settimeout(self, value):
        pass

    def close(self):
        pass

    def say(self, text):
        self.out += (text + "\r\n").encode()

    def sendall(self, data):
        line = data.decode().strip()
        self.sent.append(line)
        words = line.split()
        if line == "forge ready":
            if self.queue:
                for run in self.queue:
                    run()
                self.queue = []
                self.say("forge: being made: 1 edits to carry out")
            else:
                self.say("forge: ready")
        elif words[:2] == ["forge", "place"]:
            n, tag, at = self.next, words[2], words[3:6]
            self.next += 1
            self.placed[n] = (tag, at, int(words[7]) if len(words) > 7 else 0)
            self.say(f"forge: edit 1 asked for (done when the Monitor flies: see the log's forge dev lines)")
            self.queue.append(lambda: self.say(f"forge dev: placed {tag} as #{n} at {' '.join('%.2f' % float(v) for v in at)}"))
        elif words[:2] == ["forge", "dump"]:
            self.say("forge: edit 1 asked for (done when the Monitor flies: see the log's forge dev lines)")

            def run():
                for n, (tag, at, team) in sorted(self.placed.items()):
                    self.say(f"forge dump: n={n} kind=object tag={tag} x={float(at[0]):.2f} y={float(at[1]):.2f} z={float(at[2]):.2f} "
                             f"yaw=0.0 pitch=0.0 roll=0.0 team={team} own=0")
                self.say(f"forge dump: end count={len(self.placed)}")
            self.queue.append(run)
        elif words[:2] == ["forge", "status"]:
            self.say(f"forge: session on, mode Monitor, {len(self.placed)} placed, base map 100 tags, network version 5; ok")
        elif words[:2] == ["forge", "export"]:
            self.say("forge: edit 1 asked for (done when the Monitor flies: see the log's forge dev lines)")

            def run():
                self.layouts[words[2]] = dict(self.placed)
                self.say(f"forge dev: export {words[2]}: {len(self.placed)} placed things to d:\\forge_layouts\\{words[2]}.txt")
            self.queue.append(run)
        elif words[:2] == ["forge", "import"]:
            self.say("forge: edit 1 asked for (done when the Monitor flies: see the log's forge dev lines)")

            def run():
                for item in self.layouts[words[2]].values():
                    self.placed[self.next] = item
                    self.next += 1
                self.say(f"forge dev: import {words[2]}: {len(self.layouts[words[2]])} placed, 0 could not be, 0 not in the palette, "
                         "0 left out (volumes, AI, routes, Firefight), 0 the map's own, 0 unreadable")
            self.queue.append(run)
        elif words[:2] == ["forge", "clear"]:
            self.say("forge: edit 1 asked for (done when the Monitor flies: see the log's forge dev lines)")

            def run():
                count = len(self.placed)
                self.placed = {}
                self.say(f"forge dev: cleared {count} placed, 0 left")
            self.queue.append(run)
        elif words[:2] == ["forge", "save"]:
            self.say("forge: edit 1 asked for (done when the Monitor flies: see the log's forge dev lines)")
            self.queue.append(lambda: self.say(f"forge dev: save {words[2]}: saved"))
        else:
            self.say("error: forge: refused, no such thing (" + words[1] + ")")

    def recv(self, size):
        if not self.out:
            raise socket.timeout()
        data, self.out = self.out, b""
        return data


def made_up_forge():
    game = FakeGame()
    return fm.Forge(fm.Console(connect=lambda address, timeout=0: game)), game


def test_place_dump_save_flow():
    forge, game = made_up_forge()
    one = forge.place("scenery\\x", 1, 2, 3, 90)
    two = forge.place("scenery\\y", 4, 5, 6)
    assert one["n"] == 0 and two["n"] == 1 and one["tag"] == "scenery\\x" and one["x"] == 1.0
    assert game.sent[0] == "forge place scenery\\x 1 2 3 90"
    dump = forge.dump()
    assert dump["count"] == 2 and dump["items"][1]["tag"] == "scenery\\y"
    assert forge.list("scenery")["count"] == 0 and forge.list("object")["count"] == 2
    assert forge.save("t1")["name"] == "t1"
    assert forge.status()["placed"] == 2


def test_hill_numbers_export_clear_import_flow():
    """hills of two numbers placed, exported, cleared and imported: the second dump holds the first's things, numbers aside"""
    forge, game = made_up_forge()
    forge.objective_place("hill", 1, 2, 3, 0, 0)
    forge.objective_place("hill", 4, 5, 6, 0, 1)
    assert [line for line in game.sent if line.startswith("forge place")] == ["forge place objective\\koth_hill 1 2 3 0 0",
                                                                             "forge place objective\\koth_hill 4 5 6 0 1"]
    exported = forge.export("two_hills")
    assert exported["count"] == 2 and [i["team"] for i in exported["items"]] == [0, 1]
    assert forge.clear()["cleared"] == 2 and forge.dump()["count"] == 0
    assert forge.import_layout("two_hills")["placed"] == 2
    again = forge.dump()["items"]
    assert fm.same_layout({"items": exported["items"]}, {"items": again}) and [i["n"] for i in again] == [2, 3]


def test_refusal_is_an_error_with_the_games_words():
    forge, game = made_up_forge()
    with pytest.raises(fm.ForgeError, match="refused, no such thing"):
        forge.delete(3)
    with pytest.raises(fm.ForgeError, match="Search and Destroy"):
        forge.objective_place("snd", 0, 0, 0)


def test_serve_registers_the_tools(monkeypatch):
    """serve() against a stand-in for the mcp package: the tool names, and a refused argument turning into the error the client sees"""
    import types

    tools = {}

    class Stub:
        def __init__(self, name):
            self.name = name

        def tool(self):
            def register(function):
                tools[function.__name__] = function
                return function
            return register

        def run(self):
            pass

    server = types.ModuleType("mcp.server.fastmcp")
    server.FastMCP = Stub
    for name in ("mcp", "mcp.server"):
        monkeypatch.setitem(sys.modules, name, types.ModuleType(name))
    monkeypatch.setitem(sys.modules, "mcp.server.fastmcp", server)
    fm.main(["--port", "1"])
    expected = {"forge_status", "forge_start", "forge_place", "forge_move", "forge_delete", "forge_copy", "forge_list", "forge_where", "forge_volume",
                "forge_objective_place", "forge_objective_move", "forge_objective_list", "forge_objective_delete", "forge_spawn_place",
                "forge_spawn_move", "forge_spawn_list", "forge_spawn_delete", "forge_save", "forge_maps", "forge_load", "forge_clear", "forge_dump", "forge_export", "forge_import",
                "forge_camera", "forge_screenshot", "forge_raw"}
    assert set(tools) == expected
    with pytest.raises(ValueError, match="not a tag path"):
        tools["forge_place"]("a;b")
    with pytest.raises(ValueError, match="Search and Destroy"):
        tools["forge_objective_place"]("snd", 0, 0, 0)
    with pytest.raises(ValueError, match="no console"):
        tools["forge_status"]()


def test_screenshot_name_stays_in_the_fetch_folder():
    """forge_screenshot's name is a plain file name: a folder, a path out of the fetch folder or an absolute path is refused
    before anything is asked of the game"""
    forge = fm.Forge.__new__(fm.Forge)
    for name in ("../../.bashrc_x", "/tmp/x", "a/b", "..", "x" * 65, "a b"):
        with pytest.raises(fm.ForgeError):
            forge.screenshot(name)
