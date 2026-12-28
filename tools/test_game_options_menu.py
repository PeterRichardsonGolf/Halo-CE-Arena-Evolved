"""The gametype editor's GAME OPTIONS (tools/port_settings.py's _game_options,
port/linux/game/menu_functions.c's game_options_*): its helps follow its rows'
values in turn, its types' OpenCE modes are OPENCE OPTIONS' MODE's, and the
code finds each engine's rows by their first."""

import re
import sys
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parent))
import port_settings  # noqa: E402

ROOT = Path(__file__).resolve().parent.parent
MENU_FUNCTIONS = (ROOT / "port/linux/game/menu_functions.c").read_text()
SCREEN = (port_settings.GAME_OPTIONS_EDIT.replace("/", ".") + ".port.xml")


def _menus():
    widgets, strings = port_settings._pc_menus()
    generated = "\n".join(port_settings.multiplayer_files()[SCREEN])
    menu = widgets[f"{port_settings.GAME_OPTIONS_EDIT}/game_options_menu"]
    return widgets, strings, generated, menu


def test_the_file_written_is_the_generators():
    assert (ROOT / "port/assets/menus/ce" / SCREEN).read_text() == "\n".join(
        port_settings.multiplayer_files()[SCREEN])
    assert f"ce/{SCREEN}" in (ROOT / "port/assets/menus/menus.json").read_text()


def test_helps_follow_the_rows_values():
    widgets, strings, _, menu = _menus()
    values = 0
    for child in menu.findall("child"):
        row = widgets.get(child.get("widget"))
        assert row is not None, child.get("widget")
        spinners = [widgets[inner.get("widget")] for inner in row.findall("child")
                    if widgets.get(inner.get("widget")) is not None and
                    widgets[inner.get("widget")].get("type") == "spinner"]
        if spinners:
            values += len(strings[spinners[0].get("string_list")])
        # (BASE GAMEMODE, a row of no spinner: one help, gametype_option_help)
        elif child.get("widget").endswith("/op_go_base"):
            values += 1
    helps = widgets[menu.get("description")].get("string_list")
    assert values == len(strings[helps])


def test_types_are_opence_options_modes():
    table = re.search(r"game_options_types\[NUMBER_OF_GAME_OPTIONS_TYPES\] =\s*\{(.*?)\n\};", MENU_FUNCTIONS, re.S)
    entries = re.findall(r'\{ "([A-Z ]+)", game_engine_(\w+), (\d) \}', table.group(1))
    modes = port_settings.OPENCE_ROWS[0][2]
    assert len(entries) == 11
    for name, _, place in entries:
        assert int(place) == 0 or modes[int(place)] == name


def test_the_code_finds_each_engines_rows_by_their_first():
    widgets, _, _, menu = _menus()
    rows = [child.get("widget").rsplit("/", 1)[1] for child in menu.findall("child")]
    for folder, list_name in port_settings.GAME_OPTIONS_ENGINES:
        engine_list = widgets[f"{port_settings.PLAYLIST_EDIT}/{folder}/{list_name}"]
        first = next(child.get("widget") for child in engine_list.findall("child") if "/op_" in child.get("widget"))
        name = first.rsplit("/", 1)[1]
        assert f'"{name}"' in MENU_FUNCTIONS.split("game_options_row_engine")[1].split("return engine;")[0]
        # (a screen's first row is no other screen's row too)
        assert rows.count(name) == 1
