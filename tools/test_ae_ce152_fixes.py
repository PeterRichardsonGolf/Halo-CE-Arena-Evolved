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
    assert '"skulls: carried inputs: skulls %d, unlock_mode %d, all_unlocked %d, distributed_client %d, "' in skulls
    assert '"network_game %d, engine %d, remote_drops %d, tag %d -> wanted %d"' in skulls
    # (a list measures it by the DEV command: a level's load lines come before a test's window)
    assert '"skulls status: skulls %d, unlock_mode %d' in skulls and "void skulls_dev_status(char *text, long size)" in skulls
    assert "AE_DEV_CMD_SKULLS" in (GAME / "ae_dev_cmd.c").read_text()
    assert '{ "carried", "carried status", 1 },' in (GAME / "ae_dev_cmd_rules.c").read_text()


def test_firefight_rack_has_a_stage_and_says_why():
    """A drop says whether it has a resupply rack and why not (the game's first drop never has one: the rack is rolled from
    the second drop on), the rack's pod says where it stands or why it is not the rack, and `firefight rack` stages a drop
    with one."""
    spawner = (GAME / "firefight_spawner.c").read_text()
    assert '"firefight: ordnance drop %ld: %d pods, %s (the rack %s %s)"' in spawner
    assert '"firefight: no resupply rack in this drop: %s", first_drop ? "the game\'s first drop has none"' in spawner
    assert '"firefight: the resupply rack %s stands at (%.2f, %.2f, %.2f) for pod %d"' in spawner
    assert '"firefight: no resupply rack for pod %d: %s (the pod is the %s)"' in spawner
    roll = spawner[spawner.index("if (g_ordnance_dev_rack && rack && !ammo_crate_rolled)"):]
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
