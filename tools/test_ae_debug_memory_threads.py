"""The game's allocator (source/cseries/debug_memory.c) keeps one list of its blocks: every change of the list is made under its lock, as
threads beside the game's own allocate while a map loads (the tag packs' writer)."""
import re
from pathlib import Path

SOURCE = (Path(__file__).resolve().parent.parent / "source" / "cseries" / "debug_memory.c").read_text(errors="ignore")


def body(name):
    # (the last: a release build's own, one line each, come first, source/cseries/debug_memory.c's #ifdef HALO_RELEASE)
    start = list(re.finditer(r"^(?:void|void \*)\s*\*?%s\(" % name, SOURCE, re.M))[-1].start()
    return SOURCE[start:SOURCE.index("\n}\n", start)]


def test_the_list_changes_under_the_lock():
    for name in ("debug_malloc", "debug_free", "debug_realloc"):
        held = False
        for line in body(name).splitlines():
            if "debug_memory_unlock();" in line:
                assert held, (name, line)
                held = False
            elif "debug_memory_lock();" in line:
                assert not held, (name, line)
                held = True
            elif re.search(r"debug_memory_(add|remove)_pointer\(|current_heap_size|next_allocation_id", line):
                assert held, (name, line)
            elif re.search(r"system_(malloc|free|realloc)\(", line):
                assert not held, (name, line)
        assert not held, name
