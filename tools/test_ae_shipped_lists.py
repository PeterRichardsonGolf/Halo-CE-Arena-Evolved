"""The desktop package's files beside the game are also in the macOS and Android packages' lists (the game reads
them at run time: matchmaking.txt, social.txt, credits.txt, CHANGELOG.md, the network lists, the data files)."""

import re
from pathlib import Path

from tools.ae_shipped_lists import MOBILE_SHIPPED_FILES

ROOT = Path(__file__).resolve().parent.parent


def desktop_files():
    """The files tools/ci_build.py copies beside the game for a desktop package, by name."""
    text = (ROOT / "tools/ci_build.py").read_text(encoding="utf-8")
    block = text[text.index('if args.platform != "android" and args.platform != "macos":'):
                 text.index('if args.platform == "linux64":')]
    names = set(re.findall(r'ROOT / "([^"]+\.(?:txt|md|bin))"', block))
    names.update(re.findall(r'dist / "([^"]+\.(?:txt|md|bin))"', block))
    names = {Path(each).name for each in names}
    # (GAME_DATA_FILES, copied by name in a loop)
    from tools.linux_build import GAME_DATA_FILES
    return names | {each.name for each in GAME_DATA_FILES}


def test_desktop_list_parsed():
    names = desktop_files()
    assert {"matchmaking.txt", "social.txt", "credits.txt", "CHANGELOG.md", "masters.txt", "brokers.txt"} <= names


def test_mobile_list_has_every_desktop_file():
    shipped = {each.name for each in MOBILE_SHIPPED_FILES}
    assert not desktop_files() - shipped, sorted(desktop_files() - shipped)
    for each in MOBILE_SHIPPED_FILES:
        assert (ROOT / each).is_file(), each


def test_macos_and_android_builds_use_the_list():
    for build in ("tools/macos_build.py", "tools/android_build.py"):
        assert "MOBILE_SHIPPED_FILES" in (ROOT / build).read_text(encoding="utf-8"), build


def test_android_host_writes_every_shipped_file():
    text = (ROOT / "port/android/host/host_main.c").read_text(encoding="utf-8")
    block = text[text.index("static char const *const shipped[]"):]
    block = block[:block.index("};")]
    written = set(re.findall(r'"([^"]+)"', block))
    assert {each.name for each in MOBILE_SHIPPED_FILES} <= written
