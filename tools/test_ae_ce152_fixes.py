"""Source checks of the Content Evolved merge's fixes (no game run): each names the lines that carry the behaviour."""
import re
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
GAME = ROOT / "port" / "linux" / "game"
SRC = ROOT / "port" / "linux" / "src"


def function_body(text, signature):
    start = text.index(signature)
    return text[start:text.index("\n}\n", start)]


def test_item_set_replace_is_kept_and_swaps_the_levels_tag():
    """A tag's "replace" is read and written again (a boolean, "true" or ""), counted by the signature only when set,
    and with it on the level's tag of the path is swapped for the set's; off, the bundle is beside the level's."""
    profiles = (SRC / "port_tag_profiles.c").read_text()
    keys = profiles[profiles.index("static const char *const tag_option_keys[]"):]
    keys = keys[:keys.index(";")]
    # (after the settings the signature always counts, so a profile without it keeps its signature)
    assert '"fit", "replace"' in keys
    assert "#define TAG_OPTION_SIGNED_ALWAYS 9" in profiles
    assert "replace.type == TOML_BOOLEAN && replace.u.boolean ? \"true\" : \"\"" in profiles
    assert 'snprintf(text + strlen(text), capacity - strlen(text), "replace = true\\n");' in profiles
    setter = function_body(profiles, "int port_tag_profiles_tag_set_option(")
    assert 'if (!strcmp(key, "replace"))' in setter and '!strcmp(clean, "on")' in setter
    injector = (GAME / "cev" / "tag_injector.c").read_text()
    assert 'bundle->replace = port_tag_profiles_tag_option(source, index, "replace")[0] != 0;' in injector
    # (on: never beside the level's, never aliased, its tags its own)
    assert "|| bundle->replace)\n\t\treturn FALSE;" in function_body(injector, "static boolean bundle_beside(")
    assert "bundle->refused || bundle->replace ||" in function_body(injector, "static char const *bundle_alias(")
    assert "return !bundle->replace && level_tag(group_tag, name) != NONE" in injector
    load = injector[injector.index("the level's tags the replacing bundles take the place of"):]
    load = load[:load.index("tag_injector_level.injected_count = added;")]
    assert "tag_injector_level.grown_instances[DATUM_INDEX_TO_ABSOLUTE_INDEX(datum)].base_address =" in load
    assert "bundle->datums[tag] = bundle->replaced;" in load
    # (the card's row writes "true" for on and "" for off, the keys the profile keeps)
    rules = (GAME / "ae_item_sets_rules.c").read_text()
    assert 'off_on_keys[] = { "", "true" }' in rules


def test_steam_signed_in_reads_the_kept_sign_in_before_the_client_opens():
    """The classic pages' signed_in is the kept sign-in's presence (the session file holds an account and a sealed
    token) before the client is opened, and the client's own session after; neither opens the token, asks the key
    store or makes a connection (port/linux/tests/ae_steam_session_test.c measures the file reading)."""
    steam = (GAME / "ae_ce152_steam.c").read_text()
    answer = function_body(steam, "int steam_downloads_signed_in(void)")
    assert "ae_steam_client_session_kept()" in answer and "ae_steam_client_open" not in answer
    client = (SRC / "ae_steam_client.c").read_text()
    kept = function_body(client, "int ae_steam_client_session_kept(void)")
    assert "ae_steam_session_file_kept(path)" in kept
    for asked in ("ae_steam_secret(", "steam_unseal", "steam_downloads_open", "socket(", "connect("):
        assert asked not in kept
    session = (SRC / "ae_steam_session.c").read_text()
    for asked in ("socket", "connect(", "steam_unseal", "ae_steam_secret", "printf", "platform_log"):
        assert asked not in session
    assert '"ae_steam_session.c"' in (ROOT / "tools" / "steam_client_build.py").read_text()


def test_coop_campaign_levels_copy_the_skulls_tags():
    """The randomizer plays no game with other machines, which also left a co-op campaign level without the skull the enemies
    carry; its hook line now copies the skulls' tags for such a level (the skulls' own rules decide which), and the load says
    every input of the carried decision."""
    randomizer = (GAME / "randomizer.c").read_text()
    assert "if (!ae_randomizer_campaign_game(scenario_name)) { ae_randomizer_network_skulls(scenario_name); return; } /* AE hook */" \
        in randomizer
    hooks = (GAME / "ae_hooks.txt").read_text()
    assert "port/linux/game/randomizer.c\tif (!ae_randomizer_campaign_game(scenario_name)) { " \
        "ae_randomizer_network_skulls(scenario_name); return; } /* AE hook */" in hooks
    assert "port/linux/game/randomizer.c\tstatic void ae_randomizer_network_skulls(char const *scenario_name); /* AE hook */" in hooks
    glue = (GAME / "ae_randomizer_glue.inc").read_text()
    body = function_body(glue, "static void ae_randomizer_network_skulls(char const *scenario_name)")
    assert "ae_randomizer_rules_network_skulls(" in body and "skulls_tag_import(skull, outbreak, scarab);" in body
    # (nothing of the randomizer's own: no pools, no roll, no profile)
    for left_out in ("build_pools", "placement_roll", "tag_injector_tags", "setup_from_config"):
        assert left_out not in body
    skulls = (GAME / "skulls.c").read_text()
    status = (GAME / "ae_skulls_status.c").read_text()
    assert "ae_skulls_carried_inputs_log(scenario_tag_index); /* AE hook */" in skulls
    assert '"skulls: carried inputs"' in status
    assert 'network_game %d, engine %d, remote_drops %d, "' in status and '"tag %d -> wanted %d"' in status
    # (a list measures it by the DEV command: a level's load lines come before a test's window)
    assert '"skulls status"' in status and "void skulls_dev_status(char *text, long size)" in status
    assert "void ae_skulls_state(int *remote, int *carried)" in skulls
    assert "AE_DEV_CMD_SKULLS" in (GAME / "ae_dev_cmd.c").read_text()
    assert '{ "carried", "carried status", 1 },' in (GAME / "ae_dev_cmd_rules.c").read_text()


def test_firefight_rack_has_a_stage_and_says_why():
    """A drop says whether it has a resupply rack and why not (the game's first drop never has one: the rack is rolled from
    the second drop on), the rack's pod says where it stands or why it is not the rack, and `firefight rack` stages a drop
    with one."""
    spawner = (GAME / "firefight_spawner.c").read_text()
    rack = (GAME / "ae_firefight_rack.c").read_text()
    assert "ae_firefight_ordnance_drop_log(" in spawner and "ae_firefight_rack_pod_log(" in spawner
    assert '"firefight: ordnance drop %ld: %d pods, %s (the rack %s %s)"' in rack
    assert '"firefight: no resupply rack in this drop: %s", first_drop ? "the game\'s first drop has none"' in rack
    assert '"firefight: the resupply rack %s stands at (%.2f, %.2f, %.2f) for pod %d"' in rack
    assert '"firefight: no resupply rack for pod %d: %s (the pod is the %s)"' in rack
    roll = spawner[spawner.index("if (ae_firefight_dev_rack_wanted() && rack && !ammo_crate_rolled)"):]
    assert roll.index("ammo_crate_rolled = TRUE;") < roll.index("if (first_drop || g_ordnance_forced_weapon != NONE)")
    rules = (GAME / "ae_dev_cmd_rules.c").read_text()
    assert "clear | rack | win | objective reward [<points>] | skull <name>" in rules and 'same_text(cmd->word[0], "rack")' in rules
    assert "firefight_dev_rack()" in (GAME / "ae_dev_cmd.c").read_text()
    assert "boolean firefight_dev_rack(void)" in (GAME / "firefight.c").read_text()


def test_classic_lobby_gives_no_seats():
    """The lobby's seat picker runs with AE's menus on alone: the classic lobby has no picker widgets, so a pad pressing
    START there gets no seat (port/linux/tests/ae_split_join_rules_test.c measures the rule)."""
    screen = (GAME / "ae_split_screen.c").read_text()
    update = function_body(screen, "void ae_split_screen_lobby_update(")
    assert "boolean arena_menus = ae_menus_active();" in update
    assert "if (ae_split_lobby_seats_wanted(local, arena_menus))\n\t\tbits = lobby_seats_update();" in update
    assert "if (arena_menus)\n\t\tlobby_pick_update(list, bits);" in update
    assert "int ae_split_lobby_seats_wanted(int split_screen_local, int arena_menus_on)" in \
        (GAME / "ae_split_join_rules.c").read_text()
    # (his own split screen join and leave is another path: ae_glue_split_join.c)
    assert "lobby_seats_update" not in (GAME / "ae_glue_split_join.c").read_text()


def test_his_map_archive_asks_the_community_consent():
    """steam_net_available, the only gate of his map archive (map_archive_available), answers the community services
    consent and is no constant."""
    glue = (GAME / "ae_ce152_glue.c").read_text()
    line = [l for l in glue.splitlines() if l.startswith("int steam_net_available(void)")]
    assert len(line) == 1
    assert "community_net_enabled()" in line[0]
    assert "return 1" not in line[0] and "return 0" not in line[0]
    archive = (SRC / "map_archive.c").read_text()
    assert "return steam_net_available();" in function_body(archive, "int map_archive_available(void)")


def test_delta_legacy_table_fetch_asks_the_community_consent():
    """His legacy table thread (delta_table.c) fetches from the list server and GitHub only with the community
    services consent on, as AE's own fetch (delta.c) does."""
    text = (SRC / "delta_table.c").read_text()
    body = function_body(text, "static void *table_thread(void *unused)")
    gate = [l for l in body.splitlines() if 'config_boolean("network.delta")' in l]
    assert len(gate) == 1
    assert "ae_community_services_on()" in gate[0]
    assert body.index("ae_community_services_on()") < body.index("fetch_and_take(url")
    assert '#include "ae_community.h"' in text


def test_presence_invite_never_comes_from_a_password_or_lan_game():
    """social_presence_join keeps the instant-join invite only for a game offered to the internet and without a
    password; a password game says its host key (locked) and no invite, a LAN game says nothing."""
    body = function_body((GAME / "social.c").read_text(), "static void social_presence_join(")
    gate = [l for l in body.splitlines() if 'config_boolean("social.instant_join")' in l]
    assert len(gate) == 1
    assert "!p2p_hosting_password()" in gate[0] and "p2p_hosting_internet()" in gate[0]
    # the branch a gated-out game takes clears the invite of an unlisted game and of a locked one
    assert "else if (!listed)\n\t\t\tinvite[0] = 0;" in body
    assert "if (locked)\n\t\t\tinvite[0] = 0;" in body


def test_debug_report_text_is_redacted_before_either_send():
    """debug.txt and halo.log both come from debug_report_read, which redacts the home folder, the account name and
    peer addresses before the text is returned; the unit is ae_community_rules_test.c's report_redaction."""
    text = (GAME / "debug_report.c").read_text()
    body = function_body(text, "static char *debug_report_read(")
    assert body.index("text[kept] = 0;") < body.index("ae_community_redact_report_environment(text, kept)") < body.index("*size = kept;")
    assert text.count("debug_report_read(") == 3  # its definition and the two files
    assert text.count("community_net_send_text(") == 2
    assert "report_redaction();" in (ROOT / "port" / "linux" / "tests" / "ae_community_rules_test.c").read_text()


def test_tag_files_list_is_bounded_and_its_names_are_checked_before_a_write():
    """files_list_read refuses a 601st file and a file or total past the bounds (ae_community_files_entry_ok, unit
    files_list_bounds); every name is checked by archive_name_valid (no separator, no leading dot, no drive letter) in
    port_tag_profiles_shared_file_write, the only writer of the lanes."""
    rebuild = (GAME / "tag_rebuild.c").read_text()
    body = function_body(rebuild, "static boolean files_list_read(")
    assert "index <= FILES_MAXIMUM" in body and "if (index == FILES_MAXIMUM)" in body
    assert body.index("ae_community_files_entry_ok(size, files_fetch.total + size)") < body.index("files_fetch.total += size;")
    assert "files_list_bounds();" in (ROOT / "port" / "linux" / "tests" / "ae_community_rules_test.c").read_text()
    assert rebuild.count("port_tag_profiles_shared_file_write(") == 3  # the declaration and the two writes
    tags = (SRC / "port_tag_profiles.c").read_text()
    write = function_body(tags, "int port_tag_profiles_shared_file_write(")
    assert write.index("archive_name_valid(name)") < write.index("fopen(path")
    valid = function_body(tags, "static int archive_name_valid(const char *name)")
    assert "name[0] == '.'" in valid and "strchr(name, '/')" in valid and "strchr(name, '\\\\')" in valid


def config_keys_of_a_build(defined):
    """The keys of port_config.c's table a build with these macros defined has, and the ones it lists twice (a small
    preprocessor: #if / #ifdef / #ifndef / #elif / #else / #endif over defined(), !, && and ||)."""
    def holds(expression):
        expression = re.sub(r"defined\s*\(\s*(\w+)\s*\)", lambda m: str(m.group(1) in defined), expression)
        expression = re.sub(r"defined\s+(\w+)", lambda m: str(m.group(1) in defined), expression)
        expression = expression.replace("&&", " and ").replace("||", " or ")
        expression = re.sub(r"!(?!=)", " not ", expression)
        expression = re.sub(r"\b(?!True\b|False\b|and\b|or\b|not\b)[A-Za-z_]\w*", "False", expression)
        return bool(eval(expression))

    stack = []
    seen = set()
    repeated = []
    for line in (SRC / "port_config.c").read_text().splitlines():
        text = line.strip()
        found = re.match(r"#\s*(ifdef|ifndef|if)\s+(.*)", text)
        if found:
            kind, expression = found.groups()
            word = expression.split()[0]
            value = word in defined if kind == "ifdef" else word not in defined if kind == "ifndef" else holds(
                expression.split("/*")[0])
            stack.append([value, value])
            continue
        found = re.match(r"#\s*elif\s+(.*)", text)
        if found and stack:
            value = not stack[-1][1] and holds(found.group(1).split("/*")[0])
            stack[-1][0] = value
            stack[-1][1] = stack[-1][1] or value
            continue
        if re.match(r"#\s*else", text) and stack:
            stack[-1][0] = not stack[-1][1]
            stack[-1][1] = True
            continue
        if re.match(r"#\s*endif", text) and stack:
            stack.pop()
            continue
        found = re.match(r'\{ "([a-z0-9_]+\.[a-z0-9_]+)", _config_', text)
        if found and all(frame[0] for frame in stack):
            if found.group(1) in seen:
                repeated.append(found.group(1))
            seen.add(found.group(1))
    return seen, repeated


def test_no_config_key_is_listed_twice_in_a_build():
    """Each key of port_config.c's table is listed once for every platform build (server.name's two rows are the
    phone and console one and the desktop one: no build has both)."""
    for defined in (set(), {"HALO_ANDROID"}, {"HALO_PS5"}, {"HALO_MACOS"}, {"HALO_SWITCH"}, {"HALO_SWITCH", "HALO_ANDROID"},
                    {"HALO_WEB"}, {"HALO_GAME_BROWSER"}, {"HALO_SERVER"}, {"WIN32"}):
        keys, repeated = config_keys_of_a_build(defined)
        assert not repeated, f"{sorted(defined)}: config keys listed twice: " + ", ".join(repeated)
        assert len(keys) > 900 and "server.name" in keys


def test_tag_share_is_one_setting_default_off_and_gates_host_client_and_receive():
    """network.tag_share (config only, default false) gates his Tag Injector share (message 163) and share v2 (170-172):
    the host builds, tells and serves nothing, a client holds no players and asks for nothing, and both dispatch sites
    drop the messages before they are read."""
    config = (SRC / "port_config.c").read_text()
    row = re.search(r'\{ "network\.tag_share", _config_boolean, "(\w+)", "HALO_NET_TAG_SHARE"', config)
    assert row and row.group(1) == "false"
    assert config.count('"network.tag_share"') == 1
    share2 = (GAME / "tag_share2.c").read_text()
    assert 'config_boolean("network.tag_share")' in function_body(share2, "boolean tag_share2_on(")
    # (host: the manifest of the share, the manifest sent, the requests read, and a client's plan)
    assert "!tag_share2_on()" in function_body(share2, "void tag_share2_hosted(").split("while")[0]
    assert "!tag_share2_on()" in function_body(share2, "void tag_share2_manifest_send(").split("if (!ae_net")[0]
    assert function_body(share2, "void tag_share2_handle_message(").split("csmemcpy")[0].count("!tag_share2_on()") == 1
    assert "!tag_share2_on()" in function_body(share2, "short tag_share2_client_plan(").split("port_tag_profiles_shared_present")[0]
    multi = (GAME / "tag_multiplayer.c").read_text()
    # (message 163 and 170-172 from a peer: dropped first, before tag_share2_handles_message)
    handle = function_body(multi, "void tag_multiplayer_handle_message(")
    assert handle.index("!tag_share2_on()") < handle.index("tag_share2_handles_message(data, size)") < handle.index("csmemcpy(&message, data")
    # (the host's build, its campaign and randomizer shares, the served file, and the client's hold and ask)
    assert "!tag_share2_on() || !game_takes(game)" in function_body(multi, "static boolean host_takes(")
    assert "!tag_share2_on()" in function_body(multi, "boolean tag_multiplayer_client_holds_players(").split("\n\t/*")[0]
    assert "tag_share2_on() && hosting()" in function_body(multi, "boolean tag_multiplayer_campaign_hosted(")
    assert "tag_share2_on() && tag_multiplayer_game_randomizer_profile()" in function_body(multi, "boolean tag_multiplayer_randomizer_shared(")
    assert "!tag_share2_on() || !share->active" in function_body(multi, "boolean tag_multiplayer_share_file(")
    update = function_body(multi, "void tag_multiplayer_update(")
    assert update.index("!tag_share2_on()") < update.index("host_update();") and update.index("!tag_share2_on()") < update.index("client_update();")
    # (both dispatch sites reach a function that drops the messages: share v1 and v2 by tag_multiplayer_handle_message,
    # a client's ask on the host's stream by tag_share2_handle_message)
    assert "tag_multiplayer_handle_message(machine_index, message" in (GAME / "network_distributed.c").read_text()
    assert "tag_share2_handle_message(machine_index, message" in (ROOT / "source" / "networking" / "network_server_message_handler.c").read_text()
    # (config only: no menu row names it)
    assert "network.tag_share" not in (ROOT / "tools" / "port_settings.py").read_text()
