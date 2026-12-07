"""Every AE hook listed in port/linux/game/ae_hooks.txt is present in its upstream file (a merge that drops one,
or a line of one, fails here, not in play), and every line marked as an AE hook in an upstream file is listed."""
import re
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
LIST = ROOT / "port" / "linux" / "game" / "ae_hooks.txt"
MARK = "/* AE hook */"
# where upstream code lives; AE's own files (ae_*) and tests are not upstream
SCANNED = ("source", "port", "server")
SUFFIXES = (".c", ".h", ".cpp", ".m", ".mm")


def hook_lines(needle):
    """A hook's lines: written joined by a literal \\n, each with its indentation trimmed."""
    return [part.strip() for part in needle.split("\\n")]


def normalised(text):
    return "\n".join(line.strip() for line in text.splitlines())


# upstream's visibility batch copy, which may stand between a hook and the line before it (its guard
# HALO_ANDROID until OpenCE build-174, then the ES renderer's HALO_GLES)
BATCH_COPIES = [f"#ifndef {guard}\nvisibility_copy_batch();\n#endif\n" for guard in ("HALO_ANDROID", "HALO_GLES")]


def present(needle, text):
    """Whether the hook's lines are whole lines of the text, following each other (indentation aside;
    the batch copy of the present function is not counted)."""
    text = normalised(text)
    for copy in BATCH_COPIES:
        text = text.replace(copy, "")
    return "\n" + "\n".join(hook_lines(needle)) + "\n" in "\n" + text + "\n"


def hooks():
    for line in LIST.read_text().splitlines():
        line = line.strip()
        if not line or line.startswith("#"):
            continue
        path, needle = line.split("\t", 1)
        yield path, needle


def upstream_files():
    for top in SCANNED:
        for path in (ROOT / top).rglob("*"):
            if path.suffix not in SUFFIXES or not path.is_file():
                continue
            if path.name.startswith("ae_") or "tests" in path.relative_to(ROOT).parts:
                continue
            yield path


def test_server_is_scanned():
    """the dedicated server's sources are upstream code too (R15): their marked lines must be listed as well"""
    assert "server" in SCANNED
    assert any(path.relative_to(ROOT).parts[0] == "server" for path in upstream_files())


def test_hooks_listed():
    assert list(hooks()), "ae_hooks.txt lists no hooks"


def test_hook_lines_must_follow_each_other():
    hook = "if (ae_ui_process()) /* AE hook */\\nreturn;"
    assert present(hook, "\tif (ae_ui_process()) /* AE hook */\n\t\treturn;\n")
    # a merge that kept the if but lost (or moved) its body
    assert not present(hook, "\tif (ae_ui_process()) /* AE hook */\n#ifdef HALO_GAME_BROWSER\n\t\treturn;\n")
    assert not present(hook, "\tif (ae_ui_process()) /* AE hook */\n")
    present_hook = "render_target_resolve(&t);\\nae_draw_present(); /* AE hook */"
    assert present(present_hook, "\trender_target_resolve(&t);\n#ifndef HALO_ANDROID\n\tvisibility_copy_batch();\n#endif\n\tae_draw_present(); /* AE hook */\n")
    assert present(present_hook, "\trender_target_resolve(&t);\n#ifndef HALO_GLES\n\tvisibility_copy_batch();\n#endif\n\tae_draw_present(); /* AE hook */\n")
    # whole lines only: not the end of a longer first line, nor the start of a longer last one
    assert not present(hook, "\t/* if (ae_ui_process()) /* AE hook */\n\t\treturn;\n")
    assert not present(hook, "\tif (ae_ui_process()) /* AE hook */\n\t\treturn; /* and more */\n")


def test_hooks_present():
    missing = [f"{path}: {needle}" for path, needle in hooks()
               if not present(needle, (ROOT / path).read_text(errors="replace"))]
    assert not missing, "AE hooks missing (re-attach them, see notes/ae-hooks.md):\n" + "\n".join(missing)


def test_marked_hooks_listed():
    listed = {}
    for path, needle in hooks():
        listed.setdefault(path, set()).update(hook_lines(needle))
    unlisted = []
    for path in upstream_files():
        text = path.read_text(errors="replace")
        if MARK not in text:
            continue
        relative = path.relative_to(ROOT).as_posix()
        for number, line in enumerate(text.splitlines(), 1):
            if MARK in line and line.strip() not in listed.get(relative, set()):
                unlisted.append(f"{relative}:{number}: {line.strip()}")
    assert not unlisted, "AE hook lines not listed in ae_hooks.txt:\n" + "\n".join(unlisted)


def enum_values(text, first):
    """name -> value of the C enum whose first name is first (plain names, '= N' honoured)"""
    match = re.search(r"enum\s*\{\s*(" + re.escape(first) + r"\b[^}]*)\}", text)
    assert match, f"no enum starting with {first}"
    values, value = {}, -1
    for item in match.group(1).split(","):
        item = re.sub(r"/\*.*?\*/", "", item, flags=re.S).strip()
        if not item:
            continue
        name, _, given = item.partition("=")
        value = int(given.strip(), 0) if given.strip() else value + 1
        values[name.strip()] = value
    return values


def test_event_types_agree():
    """ae_input.c copies event_manager.c's private event type (P22): the copy must match the original."""
    upstream = enum_values((ROOT / "source" / "interface" / "event_manager.c").read_text(errors="replace"),
                           "_event_type_null")
    ours = (ROOT / "port" / "linux" / "game" / "ae_input.c").read_text(errors="replace")
    copied = re.search(r"AE_EVENT_TYPE_BUTTON\s*=\s*(\d+)", ours)
    assert copied, "ae_input.c has no AE_EVENT_TYPE_BUTTON"
    assert int(copied.group(1)) == upstream["_event_type_button"], \
        "event_manager.c's _event_type_button moved: update AE_EVENT_TYPE_BUTTON in ae_input.c"


def test_party_uses_its_own_key():
    """The online party signs with ae_party_key (party.key), never the player key the OpenCE masters link to a Discord account."""
    client = (ROOT / "port" / "linux" / "src" / "ae_party_client.c").read_text(errors="replace")
    assert "player_link" not in client
    for name in ("player_link.c", "player_link.h"):
        text = (ROOT / "port" / "linux" / "src" / name).read_text(errors="replace")
        assert "player_link_identity" not in text and "player_link_sign_text" not in text
    assert "player_link_identity" not in LIST.read_text(errors="replace")


def test_party_autojoin_is_dev_only():
    """The DEV autojoin (the first invite answered yes at once) is switched on from the DEV command alone."""
    callers = []
    for folder in ("game", "src"):
        for path in (ROOT / "port" / "linux" / folder).glob("*.c"):
            if "ae_party_client_dev_autojoin(" in path.read_text(errors="replace") and path.name != "ae_party_client.c":
                callers.append(path.name)
    assert callers == ["ae_glue_party_online.c"]


def test_chupathingy_list_is_asked_only_with_community_services_on():
    """ask_network_list returns before its fetch unless COMMUNITY SERVICES is on, and the gate says so once"""
    master = (ROOT / "port" / "linux" / "src" / "master_list.c").read_text()
    body = master[master.index("static void ask_network_list(void)"):]
    assert body.index("ae_server_listing_network_list_allowed()") < body.index("fetch(CHUPATHINGY_LIST_URL")
    listing = (ROOT / "port" / "linux" / "game" / "ae_server_listing.c").read_text()
    gate = listing[listing.index("int ae_server_listing_network_list_allowed(void)"):]
    assert "ae_community_services_on()" in gate
    assert "server browser: Chupathingy's game list: off (community services off)" in gate and "said" in gate


def test_ipv6_default_is_off_in_config_and_readme():
    """network.ipv6 is false unless set: the setting's default and both README tables say so"""
    config = (ROOT / "port" / "linux" / "src" / "port_config.c").read_text()
    assert re.search(r'\{ "network\.ipv6", _config_boolean, "false", "HALO_NET_IPV6"', config)
    readme = (ROOT / "port" / "linux" / "README.md").read_text()
    assert readme.count("| `network.ipv6` | `false` |") == 2 and "| `network.ipv6` | `true` |" not in readme


def test_host_reads_ae_join_marks_before_delta_clears_the_name():
    """the host reads Arena Evolved's join marks before Content Evolved's network_delta_host_mark_join, which zeroes the
    machine name past its end: read after it, every Arena Evolved joiner looks like another game"""
    text = (ROOT / "source/networking/network_server_message_handler.c").read_text(errors="replace")
    ae = text.find("ae_silent_join_request_heard(server_client_machine, join_game_request.machine_name")
    delta = text.find("network_delta_host_mark_join(join_game_request.machine_name")
    assert ae != -1 and delta != -1, "a join request's mark readers not found"
    assert ae < delta, "network_delta_host_mark_join clears the name before AE reads its join marks"
