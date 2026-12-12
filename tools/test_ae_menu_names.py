"""The AE menu function names and data input names live in two AE files (ae_menu_function_names.inc,
ae_menu_data_input_names.inc), each included by one line of menu_tags.c's tables at the place the rows stood: every name the
AE menus, the ARENA EVOLVED section and the AE xml use still resolves, and a name's number (its place) is the one it had."""
import re
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
GAME = ROOT / "port" / "linux" / "game"
TAGS = (GAME / "menu_tags.c").read_text(errors="ignore")


def table(name):
    """the strings of a static string table of menu_tags.c, an include line standing for the file's strings"""
    start = TAGS.index("static char const *const %s[] =" % name)
    body = TAGS[start:TAGS.index("\n};", start)]
    out = []
    for line in body.splitlines()[2:]:
        line = line.strip()
        include = re.match(r'#include "([a-z_]+\.inc)"', line)
        if include:
            out.extend(re.findall(r'"([^"]*)"', re.sub(r"/\*.*?\*/", "", (GAME / include.group(1)).read_text(), flags=re.S)))
        elif not line.startswith("/*") and not line.startswith("Xbox") and not line.startswith("#"):
            out.extend(re.findall(r'"([^"]*)"', re.sub(r"/\*.*?\*/", "", line)))
    return out


def test_the_rows_stand_in_their_places():
    functions = table("port_function_names")
    inputs = table("port_game_data_input_names")
    here = functions.index("ae mcc use")
    assert functions[here - 1] == "port profile settings save"
    assert functions[here + 102] == "new campaign decision"
    assert [n for n in functions if n.startswith("ae ")] == functions[here:here + 102]
    there = inputs.index("ae mcc status")
    assert inputs[there - 1] == "port gamepad layout preview"
    assert inputs[there:there + 4] == ["ae mcc status", "ae profile picture", "ae split join update", "ae community update"]
    assert inputs[there + 4] == "port renderer textbox"


def test_no_ae_name_stands_in_his_table():
    for line in TAGS.splitlines():
        assert not re.match(r'\s*"ae [a-z]', line), line


def test_every_name_in_use_resolves():
    names = set(table("port_function_names")) | set(table("port_game_data_input_names"))
    used = set()
    for path in (ROOT / "port" / "assets" / "menus").rglob("*.xml"):
        used.update(re.findall(r'="(ae [a-z][^"]*)"', path.read_text(errors="ignore")))
    exact, prefixes = set(), set()
    for path in GAME.glob("*.c"):
        if path.name == "menu_tags.c":
            continue
        source = path.read_text(errors="ignore")
        exact.update(re.findall(r'strcmp\(\s*name\s*,\s*"(ae [^"]+)"\s*\)', source))
        prefixes.update(re.findall(r'strncmp\(\s*name\s*,\s*"(ae [^"]+ )"\s*,', source))
    assert exact and prefixes and used
    for name in sorted(used | exact):
        assert name in names, name
    for prefix in sorted(prefixes):
        assert any(n.startswith(prefix) for n in names), prefix
