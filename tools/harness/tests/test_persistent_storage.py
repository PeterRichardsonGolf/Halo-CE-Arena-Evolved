"""Looking for a campaign save must leave saves from other builds intact."""

import sys
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parents[2]))
from harness import build, function, read, run  # noqa: E402


def test_persistent_storage():
    source = read("source/saved games/game_state_xbox.c")
    names = ("game_state_open_persistent_storage", "persistent_header_stamp", "game_state_read_header_uncached",
             "game_state_read_header_from_persistent_storage",
             "game_state_read_from_persistent_storage", "game_state_write_to_persistent_storage",
             "game_state_create_persistent_storage")
    # (the header the campaign menus ask for is kept while the file is as it was: its record, and its forget)
    cache = source[source.index("static struct\n{\n\tboolean valid;"):source.index("/* the saved game's path and how it is now")]
    code = "static void persistent_header_cache_forget(void);\n" + cache + "\n".join(function(source, name) for name in names)
    status, output = run(build("persistent_storage", (("storage.inc", code),)), "profile")
    assert status == 0, output
