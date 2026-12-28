"""Source checks of the Content Evolved merge's fixes (no game run): each names the lines that carry the behaviour."""
import re
import shutil
import subprocess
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
    assert text.count("debug_report_read(") == 4  # its definition, debug.txt, and the last and this session's halo.log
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
    the host builds, tells and serves nothing, a client asks for nothing, reads message 163 no further than its header (told the host plays a share, it leaves) and
    drops share v2's messages unread."""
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
    # (share v2 (170-172) from a peer: dropped unread with the setting off; message 163 read to its header)
    handle = function_body(multi, "void tag_multiplayer_handle_message(")
    assert handle.index("tag_share2_handles_message(data, size)") < handle.index("if (tag_share2_on()) /* AE hook */") < \
        handle.index("tag_share2_handle_message(machine_index, data, size, from_stream)") < handle.index("csmemcpy(&message, data")
    # (the host's build, its campaign and randomizer shares, the served file, and the client's hold and ask)
    assert "!tag_share2_on() || !game_takes(game)" in function_body(multi, "static boolean host_takes(")
    assert "!tag_share2_on()" in function_body(multi, "boolean tag_multiplayer_client_holds_players(").split("\n\t/*")[0]
    assert "tag_share2_on() && hosting()" in function_body(multi, "boolean tag_multiplayer_campaign_hosted(")
    assert "tag_share2_on() && tag_multiplayer_game_randomizer_profile()" in function_body(multi, "boolean tag_multiplayer_randomizer_shared(")
    assert "!tag_share2_on() || !share->active" in function_body(multi, "boolean tag_multiplayer_share_file(")
    update = function_body(multi, "void tag_multiplayer_update(")
    assert update.index("!tag_share2_on()") < update.index("host_update();") and update.index("!tag_share2_on()") < update.index("client_update();")
    # (off: a client that is told the host plays a share leaves; the host side offers nothing)
    assert update.index("client_share_refused(game);") < update.index("host_update();")
    # (off: the host tells the machines that are not Arena Evolved that no share is played, or a Content Evolved client
    # holds its players eight seconds)
    assert update.index("host_tell_no_share();") < update.index("host_update();")
    tell = function_body(multi, "static void host_tell_no_share(")
    assert "ae_net_extensions_machine_is_ae(index)" in tell and "message.share.active" not in tell
    # (both dispatch sites reach a function that drops the messages: share v1 and v2 by tag_multiplayer_handle_message,
    # a client's ask on the host's stream by tag_share2_handle_message)
    assert "tag_multiplayer_handle_message(machine_index, message" in (GAME / "network_distributed.c").read_text()
    assert "tag_share2_handle_message(machine_index, message" in (ROOT / "source" / "networking" / "network_server_message_handler.c").read_text()
    # (config only: no menu row names it)
    assert "network.tag_share" not in (ROOT / "tools" / "port_settings.py").read_text()


HEADER_HARNESS = r"""
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
typedef unsigned char byte;
typedef int boolean;
typedef void *HANDLE;
#define TRUE 1
#define FALSE 0
#define NULL_HANDLE ((HANDLE)0)
#define INVALID_HANDLE_VALUE ((HANDLE)-1)
#define INVALID_SET_FILE_POINTER 0xffffffffu
#define FILE_BEGIN 0
#define MIN(a, b) ((a) < (b) ? (a) : (b))
#define match_vassert(a, b, c, d) ((void)0)
#define csprintf(a, ...) ""
#define error(a, b) ((void)0)
#define _error_silent 0
static long opens, closes, readable_calls, mallocs, frees, deletes, readable_answer, open_fails;
static const char *open_directory;
static unsigned long stored_checksum_answer = 0;
static void *counted_malloc(size_t size) { mallocs++; return malloc(size); }
static void counted_free(void *pointer) { frees++; free(pointer); }
#define malloc counted_malloc
#define free counted_free
static int ae_saved_game_file_readable(void) { readable_calls++; return (int)readable_answer; }
static HANDLE game_state_open_persistent_storage(const char *directory, boolean write)
{
	(void)write;
	opens++;
	open_directory = directory;
	return open_fails ? INVALID_HANDLE_VALUE : (HANDLE)1;
}
static int CloseHandle(HANDLE file) { (void)file; closes++; return 1; }
static unsigned long SetFilePointer(HANDLE f, long d, void *h, int m) { (void)f; (void)d; (void)h; (void)m; return 0; }
static int ReadFile(HANDLE f, void *buffer, unsigned long size, unsigned long *got, void *o)
{
	(void)f; (void)o;
	memset(buffer, 0, size);
	if (size >= sizeof(unsigned long)) memcpy(buffer, &stored_checksum_answer, sizeof(unsigned long));
	*got = size;
	return 1;
}
static unsigned long GetLastError(void) { return 0; }
static void delete_persistent_storage(void) { deletes++; }
static void game_state_header_terminate(void *h, long s) { (void)h; (void)s; }
static void crc_new(unsigned long *c) { *c = 0; }
static void crc_checksum_buffer(unsigned long *c, void *b, long s) { (void)b; (void)s; *c = 7; }
static void sound_idle(void) { }
static char temporary[8];
#include "function.inc"
static void reset(long readable, const char *dir, unsigned long stored, int fail)
{
	opens = closes = readable_calls = mallocs = frees = deletes = 0;
	readable_answer = readable;
	stored_checksum_answer = stored;
	open_fails = fail;
	open_directory = (const char *)1;
	(void)dir;
}
static int check(const char *name, long want_opens, long want_closes, long want_readable_calls, int want_balanced)
{
	int bad = opens != want_opens || closes != want_closes || readable_calls != want_readable_calls ||
		(want_balanced && mallocs != frees);
	printf("%s opens=%ld closes=%ld readable_calls=%ld mallocs=%ld frees=%ld %s\n", name, opens, closes,
		readable_calls, mallocs, frees, bad ? "FAIL" : "ok");
	return bad;
}
int main(void)
{
	unsigned long header[4];
	boolean corrupted;
	int bad = 0;
	boolean result;

	/* no directory, nothing readable (no save yet / a file of the wrong size): the file is never opened */
	reset(0, NULL, 0, 0);
	result = game_state_read_header_uncached(header, &header[0], sizeof(header), 1024, &corrupted, NULL);
	bad += check("not-readable", 0, 0, 1, 1) + (result != FALSE);
	/* no directory, readable, nothing written: one open, one close */
	reset(1, NULL, 0, 0);
	result = game_state_read_header_uncached(header, &header[0], sizeof(header), 1024, &corrupted, NULL);
	bad += check("readable-empty", 1, 1, 1, 1) + (result != FALSE) + (open_directory != NULL);
	/* no directory, readable, a good save (the checksum the stand-in computes): one open, one close */
	reset(1, NULL, 7, 0);
	result = game_state_read_header_uncached(header, &header[0], sizeof(header), (long)sizeof(header), &corrupted, NULL);
	bad += check("readable-good", 1, 1, 1, 1) + (result != TRUE);
	/* the check ahead's directory, never written: one open of the directory, the buffer freed, the gate not asked */
	reset(0, "d", 0, 0);
	result = game_state_read_header_uncached(header, &header[0], sizeof(header), 1024, &corrupted, "d");
	bad += check("directory-empty", 1, 1, 0, 1) + (mallocs != 1) + (result != FALSE) + (open_directory == NULL);
	/* the directory, a good save and a bad one: buffer freed both ways */
	reset(0, "d", 7, 0);
	result = game_state_read_header_uncached(header, &header[0], sizeof(header), 4096, &corrupted, "d");
	bad += check("directory-good", 1, 1, 0, 1) + (result != TRUE);
	reset(0, "d", 9, 0);
	result = game_state_read_header_uncached(header, &header[0], sizeof(header), 4096, &corrupted, "d");
	bad += check("directory-bad", 1, 1, 0, 1) + (result != FALSE) + (corrupted != TRUE);
	/* the directory's open fails: nothing to close, the buffer freed */
	reset(0, "d", 0, 1);
	result = game_state_read_header_uncached(header, &header[0], sizeof(header), 4096, &corrupted, "d");
	bad += check("directory-no-file", 1, 0, 0, 1) + (result != FALSE);
	return bad;
}
"""


def test_saved_game_header_read_opens_once_behind_the_readable_gate(tmp_path):
    """game_state_read_header_uncached (the real function, extracted from the source and run against stand-in file
    calls): with no directory and an unreadable saved game it opens nothing; with a readable one, or a directory, it
    opens exactly once and closes that handle; the directory's buffer is freed on every path, the early return of a
    never-written storage included; and no function assigns `file` from the open twice."""
    source = (ROOT / "source" / "saved games" / "game_state_xbox.c").read_text(encoding="latin-1")
    match = re.search(r"\nstatic boolean game_state_read_header_uncached\([^;]*?\)\n\{.*?\n\}\n", source, re.S)
    assert match
    body = match.group(0)
    assert len(re.findall(r"file = .*game_state_open_persistent_storage\(", body)) == 1
    assert "file = (directory || ae_saved_game_file_readable()) ? game_state_open_persistent_storage(directory, FALSE) : " \
        "INVALID_HANDLE_VALUE; /* AE hook */" in body
    # (the other readers of the file hold one open each)
    assert len(re.findall(r"\bfile = [^;]*game_state_open_persistent_storage\(", source)) == 3
    compiler = shutil.which("cc") or shutil.which("gcc") or shutil.which("clang")
    if not compiler:
        import pytest
        pytest.skip("no C compiler")
    (tmp_path / "function.inc").write_text(body)
    (tmp_path / "harness.c").write_text(HEADER_HARNESS)
    subprocess.run([compiler, "-O0", "-g", "-fsanitize=address,undefined", "-fno-sanitize-recover=all", "-w",
                    "-o", str(tmp_path / "harness"), str(tmp_path / "harness.c"), f"-I{tmp_path}"], check=True)
    run = subprocess.run([str(tmp_path / "harness")], capture_output=True, text=True, timeout=60)
    assert run.returncode == 0, run.stdout + run.stderr


def test_standins_answer_as_the_real_function_does_with_the_feature_absent():
    """The calls his files make that a build without Forge / the Custom Edition loader reaches in a normal game
    (port/linux/game/ae_ce152_glue.c): the network version is the game's own (the classic browser lists games of that
    version, and lists none at 0), the first structure bsp is the level's first (0), his Firefight difficulty
    words and a key's label are the real ones'."""
    glue = (GAME / "ae_ce152_glue.c").read_text()
    limits = (ROOT / "port" / "linux" / "include" / "halo_port_limits.h").read_text()
    assert '#include "../include/halo_port_limits.h"' in glue
    assert re.search(r"#define HALO_PORT_NETWORK_VERSION \d+\n", limits)
    network = glue[glue.index("long forge_get_network_version(void)"):]
    network = network[:network.index("int forge_level_loading_multiplayer(void)")]
    assert network.rstrip().endswith("return HALO_PORT_NETWORK_VERSION;\n}")
    assert 'platform_log("classic game list: it asks for network version %d, Forge games only: no", HALO_PORT_NETWORK_VERSION);' in network
    # (his browser: FORGE_ONLY is the version differing from the game's own)
    menus = (GAME / "menu_functions.c").read_text()
    assert "#define BROWSER_FORGE_ONLY (forge_get_network_version() != HALO_PORT_NETWORK_VERSION)" in menus
    # (the real function's own answer outside a session, in the Forge source)
    runtime = (ROOT / "port" / "forge" / "src" / "forge_runtime_tags.c").read_text()
    assert "return g_forge_session_enabled ? FORGE_NETWORK_VERSION : HALO_PORT_NETWORK_VERSION;" in runtime
    assert "short forge_sections_first_structure_bsp(void) { return 0; }" in glue
    assert "char const *bots_skill_name(short skill) { (void)skill; return \"default\"; }" in glue
    penalty = function_body(glue, "float bots_difficulty_multiplier_penalty(short difficulty)")
    assert "return 0.5f;" in penalty and "return 1.5f;" in penalty and "return 2.0f;" in penalty
    assert "return 0.0f;" not in penalty
    assert "halo_input_shown_name(name, shown, size);" in function_body(glue, "void halo_binding_shown_name(const char *setting, char *shown, size_t size)\n{")


SHARE_HARNESS = r"""
#include <stdio.h>
#include <string.h>
#include <stddef.h>
typedef unsigned char byte;
typedef int boolean;
typedef unsigned short message_header;
#define TRUE 1
#define FALSE 0
#define NONE (-1)
#define NUMBEROF(a) ((int)(sizeof(a) / sizeof((a)[0])))
#define GET_MESSAGE_TYPE(m) (((m) >> 2) & 3)
#define csmemcpy memcpy
#define csmemset memset
#define csmemcmp memcmp
#define error(a, ...) ((void)0)
#define _error_silent 0
enum { TAG_MULTIPLAYER_HASH_BYTES = 32, TAG_MULTIPLAYER_ID_DIGITS = 16 };
struct distributed_message_header { message_header header; byte type; byte count; long game_time; unsigned long checkpoint_epoch; };
#include "shapes.inc"
static struct { struct share remote; boolean remote_heard; unsigned long remote_at; char asked_id[TAG_MULTIPLAYER_ID_DIGITS + 1]; } tag_multiplayer;
static long leaves, v2_calls, aborts, shown;
static char leave_text[256];
static boolean setting_on, v2_message, takes = TRUE, replaying, playing_now;
static boolean hosting(void) { return FALSE; }
static boolean game_takes(struct network_game const *game) { (void)game; return takes; }
static boolean network_replay_playing(void) { return replaying; }
static boolean playing(void) { return playing_now; }
static boolean tag_share2_on(void) { return setting_on; }
static boolean tag_share2_handles_message(unsigned short const *data, unsigned short size) { (void)data; (void)size; return v2_message; }
static void tag_share2_handle_message(long m, unsigned short const *d, unsigned short s, boolean f) { (void)m; (void)d; (void)s; (void)f; v2_calls++; }
static void display_error_text_when_main_menu_loaded(wchar_t const *text) { (void)text; shown++; leaves++; }
static void platform_log(char const *format, ...) { (void)format; }
static void network_game_abort(void) { aborts++; }
static void share_id(unsigned char const *hash, char *id) { snprintf(id, 17, "id%02x", hash[0]); }
static unsigned long system_milliseconds(void) { return 123; }
static int port_tag_profiles_shared_present(char const *id) { (void)id; return 0; }
#include "functions.inc"
static struct { struct distributed_message_header header; struct distributed_tag_share share; } message;
static void send(int active, int kind)
{
	memset(&message, 0, sizeof(message));
	message.header.header = 2 << 2;
	message.header.count = 1;
	memset(message.share.hash, 0xab, sizeof(message.share.hash));
	message.share.size = 777;
	message.share.active = (byte)active;
	message.share.kind = (byte)kind;
	tag_multiplayer_handle_message(NONE, (unsigned short const *)&message, (unsigned short)sizeof(message), TRUE);
}
static void reset(int on)
{
	memset(&tag_multiplayer, 0, sizeof(tag_multiplayer));
	leaves = v2_calls = aborts = shown = 0;
	setting_on = on; v2_message = FALSE; takes = TRUE; replaying = FALSE; playing_now = FALSE;
}
static int fail(char const *what) { printf("FAIL %s\n", what); return 1; }
int main(void)
{
	struct network_game *game = (struct network_game *)1;
	int bad = 0;
	byte zero[TAG_MULTIPLAYER_HASH_BYTES] = { 0 };

	/* off, the host's share active: told as far as its header, nothing parsed past it, the game left once */
	reset(0);
	send(1, 0);
	if (!tag_multiplayer.remote.active || !tag_multiplayer.remote_heard) bad += fail("off+active: not heard");
	if (tag_multiplayer.remote.size || memcmp(tag_multiplayer.remote.hash, zero, sizeof(zero)) || tag_multiplayer.remote.id[0])
		bad += fail("off+active: parsed past the header");
	client_share_refused(game);
	client_share_refused(game);
	if (leaves != 1 || aborts != 1 || shown != 1) bad += fail("off+active: not left exactly once");
	if (!strstr(leave_text, "Tag Injector profile")) bad += fail("off+active: no existing text");
	/* off, the host's share inactive (its game plays stock tags): joins */
	reset(0);
	send(0, 0);
	client_share_refused(game);
	if (!tag_multiplayer.remote_heard || tag_multiplayer.remote.active || leaves) bad += fail("off+inactive: left or not heard");
	/* off, share v2's message: dropped unread */
	reset(0);
	v2_message = TRUE;
	send(1, 0);
	if (v2_calls || tag_multiplayer.remote.active || tag_multiplayer.remote_heard) bad += fail("off+v2: read");
	/* off, active, but this machine already plays or the game takes no tags: no leave */
	reset(0);
	send(1, 0);
	playing_now = TRUE;
	client_share_refused(game);
	playing_now = FALSE; takes = FALSE;
	client_share_refused(game);
	takes = TRUE; replaying = TRUE;
	client_share_refused(game);
	if (leaves) bad += fail("off+active: left a game it should not");
	/* off, a kind past the last: refused as before */
	reset(0);
	send(1, 9);
	if (tag_multiplayer.remote.active || tag_multiplayer.remote_heard) bad += fail("off+bad kind: taken");
	/* on: as before (hash, size and id kept, v2 handled) */
	reset(1);
	send(1, 0);
	if (!tag_multiplayer.remote.active || tag_multiplayer.remote.size != 777 || tag_multiplayer.remote.hash[0] != 0xab ||
		!tag_multiplayer.remote.id[0]) bad += fail("on: share not kept");
	v2_message = TRUE;
	send(1, 0);
	if (v2_calls != 1) bad += fail("on: v2 not handled");
	printf("%s\n", bad ? "FAILED" : "ok");
	return bad;
}
"""


def test_tag_share_off_client_still_reads_the_header_and_leaves_a_sharing_hosts_game(tmp_path):
    """With network.tag_share off a client reads message 163 as far as its header (no hash or size kept, share v2's
    messages dropped unread) and, told the host plays a share, leaves the game once with the text of the tag_share-off
    leave (the host sends its own game content); an inactive share is joined; a client already playing, a replay and a game taking no tags are left alone;
    with the setting on the share is kept whole as before."""
    source = (GAME / "tag_multiplayer.c").read_text()
    shapes = re.search(r"enum\n\{\n\t_share_profile,.*?NUMBER_OF_SHARE_KINDS\n\};", source, re.S).group(0)
    shapes += "\n" + re.search(r"struct distributed_tag_share\n\{.*?\n\};", source, re.S).group(0)
    shapes += "\n" + re.search(r"struct share\n\{.*?\n\};", source, re.S).group(0)
    shapes += "\nstruct network_game { int unused; };\n"
    functions = ""
    for signature in ("static void client_leave(", "static void client_share_refused(", "void tag_multiplayer_handle_message("):
        start = source.index("\n" + signature) + 1
        functions += source[start:source.index("\n}\n", start) + 3] + "\n"
    # (the text kept, for the check)
    functions = functions.replace("display_error_text_when_main_menu_loaded(text);",
                                  "display_error_text_when_main_menu_loaded(text); snprintf(leave_text, sizeof(leave_text), \"%s\", reason);")
    assert "client_share_refused(game);" in function_body(source, "void tag_multiplayer_update(")
    compiler = shutil.which("cc") or shutil.which("gcc") or shutil.which("clang")
    if not compiler:
        import pytest
        pytest.skip("no C compiler")
    (tmp_path / "shapes.inc").write_text(shapes)
    (tmp_path / "functions.inc").write_text(functions)
    (tmp_path / "harness.c").write_text(SHARE_HARNESS.replace("#include <stddef.h>", "#include <stddef.h>\n#include <wchar.h>"))
    subprocess.run([compiler, "-O0", "-g", "-fsanitize=address,undefined", "-fno-sanitize-recover=all", "-w",
                    "-o", str(tmp_path / "harness"), str(tmp_path / "harness.c"), f"-I{tmp_path}"], check=True)
    run = subprocess.run([str(tmp_path / "harness")], capture_output=True, text=True, timeout=60)
    assert run.returncode == 0 and run.stdout.strip().endswith("ok"), run.stdout + run.stderr


def test_size_parameters_of_the_menus_prototypes_match_their_definitions():
    """The classic menus declare config_profile_text, halo_input_name and halo_input_shown_name; a size of another
    width than the definition's is read as 64 bits where the caller passed 32 (every 64-bit build). Every
    declaration and definition of each, in the whole tree, takes the same size type."""
    wanted = {"config_profile_text": "size_t", "halo_input_name": "size_t", "halo_input_shown_name": "size_t"}
    seen = {name: [] for name in wanted}
    for top in ("source", "port", "server"):
        for path in (ROOT / top).rglob("*"):
            if path.suffix not in (".c", ".h", ".inc", ".inl") or not path.is_file():
                continue
            text = path.read_text(encoding="latin-1")
            for name in wanted:
                if name not in text:
                    continue
                for match in re.finditer(r"(?m)^[a-z][\w ]*[ *]" + name + r"\(([^;{)]*)\)\s*[;{]", text):
                    last = match.group(1).split(",")[-1].strip()
                    seen[name].append((path.relative_to(ROOT).as_posix(), last))
    for name, kind in wanted.items():
        assert len(seen[name]) >= 2, name
        for path, last in seen[name]:
            assert last.startswith(kind + " "), (name, path, last)


def test_each_step_both_sides_did_is_done_once():
    """Where AE's line and Content Evolved's line did the same step, his stays and AE's is gone: the MCC grenade
    answers and bottomless grenades (units.c), the MCC grenade HUD, an MCC script parameter's set, the restarted MCC
    game's settings, the replay playback's start, the community update, the replay host's tick, the skulls tags
    message, the replay's damage note and the firing range's ignored damage."""
    def text(*parts):
        return (ROOT.joinpath(*parts)).read_text(encoding="latin-1")

    units = text("source", "units", "units.c")
    assert function_body(units, "short unit_get_current_grenade_type(").count("mcc_grenades_active()") == 1
    assert units.count("if (!mcc_grenades_get(unit_index, mcc_type)) mcc_grenades_set(unit_index, mcc_type, 1);") == 1
    assert function_body(units, "static void unit_throw_grenade_move_to_hand(\n").count("mcc_grenades_move_to_hand(unit_index)") == 1
    assert function_body(text("source", "interface", "hud_weapon.c"),
                         "static void render_grenade_hud(\n\tshort local_player_index,\n\tlong unit_index)\n{").count("mcc_grenades_hud(") == 1
    assert text("source", "hs", "hs_runtime.c").count("mcc_hs_parameter_set(thread_index, variable, initialize)") == 1
    assert text("source", "networking", "network_server_manager.c").count("mcc_ui_network_restart_settings(server)") == 1
    client = function_body(text("source", "networking", "network_client_manager.c"),
                           "static boolean network_game_client_idle_pregame(\n\tstruct network_game_client *client)\n{")
    assert client.count("network_replay_playback_starting()") == 1
    assert text("source", "main", "main.c").count("community_update(main_globals.main_menu_scenario_loaded)") == 1
    distributed = text("port", "linux", "game", "network_distributed.c")
    assert function_body(distributed, "void network_distributed_tick(").count("network_replay_host_tick()") == 1
    assert "if (connection == _game_connection_network_server) distributed_machines.valid = FALSE; /* AE hook */" in distributed
    assert distributed.count("skulls_tags_handles_message(message, size)") == 1
    assert text("port", "linux", "game", "network_damage.c").count("network_replay_playback_damage(event->object_index") == 1
    assert text("source", "objects", "damage.c").count("firing_range_damage_ignored(damage->owner_object_index, object_index)") == 1


LEGACY_RECORD_HARNESS = r"""
#include <assert.h>
#include <stddef.h>
#include <stdio.h>
#include <string.h>
typedef unsigned char byte;
typedef unsigned short word;
typedef int boolean;
#define TRUE 1
#define FALSE 0
#define MIN(a,b) ((a)<(b)?(a):(b))
#define csmemset memset
#define csmemcpy memcpy
#define match_assert(file,line,value) assert(value)
#define network_event(...) ((void)0)
#define system_milliseconds() 1
struct network_game { struct { char name[64]; } map; byte mcc_content_sha256[32], mcc_metadata_sha256[32]; byte local_data[4]; };
struct network_game_client { int unused; };
struct transport_address { int unused; };
#define HALO_PORT_STOCK_NETWORK_GAME_SIZE 1
#define HALO_PORT_STOCK_NETWORK_GAME_LOCAL_DATA_OFFSET 0
#define HALO_PORT_NETWORK_GAME_SIZE ((long)sizeof(struct network_game))
#define AE_CE_HOST_PIECE_NOT_CE 0
#define AE_CE_HOST_PIECE_MORE 1
#define AE_CE_HOST_PIECE_DONE 2
#define AE_CE_HOST_PIECE_REFUSED 3
enum { _rejection_code_game_is_closed };
static long legacy_size, converts, arrivals, applied;
static unsigned long converted_size;
static int ae_ce_host_piece(unsigned long t, unsigned long o, unsigned long l, void const *d, void *r, unsigned long s)
{ (void)t; (void)o; (void)l; (void)d; (void)r; (void)s; return AE_CE_HOST_PIECE_NOT_CE; }
static void ae_ce_host_record_result(boolean a) { (void)a; }
static long network_legacy_settings_size(void) { return legacy_size; }
static boolean network_legacy_settings_to_native(void const *record, long size, void *game, long game_size)
{ (void)record; converts++; converted_size = (unsigned long)size; assert(game_size == (long)sizeof(struct network_game)); memcpy(game, record, (size_t)size); return 1; }
static unsigned long network_legacy_host_version(void) { return 32; }
static boolean network_replay_game_size_taken(unsigned long size) { (void)size; return 0; }
static boolean ae_chupa_link_record_size_taken(unsigned long size) { return size == sizeof(struct network_game); }
static void ae_chupa_link_record_arrived(byte *record, unsigned long size) { (void)record; (void)size; arrivals++; }
static void network_game_client_rejected_by_game(struct network_game_client *c, struct transport_address *a, int code) { (void)c; (void)a; (void)code; }
struct message_server_game_settings_update { word total_size, offset, length, pad; byte data[48]; };
static struct network_game network_game_client_settings_staging;
static long network_game_client_settings_staging_size, network_game_client_settings_staging_total;
static int network_game_client_game_settings_updated(struct network_game_client *c, struct network_game const *g)
{ (void)c; (void)g; applied++; return 1; }
#include "receive.inc"
static void deliver_record(long legacy)
{
	struct message_server_game_settings_update piece;
	unsigned long offset;

	legacy_size = legacy;
	converts = arrivals = applied = 0;
	for (offset = 0; offset < sizeof(struct network_game); offset += 48)
	{
		memset(&piece, 0, sizeof(piece));
		piece.total_size = (word)sizeof(struct network_game);
		piece.offset = (word)offset;
		piece.length = (word)(sizeof(struct network_game) - offset < 48 ? sizeof(struct network_game) - offset : 48);
		assert(network_game_client_receive_game_settings_piece(NULL, &piece, NULL));
	}
}
int main(void)
{
	/* a record of a host of network 32's layout (the legacy size): converted once, not widened again */
	deliver_record((long)sizeof(struct network_game));
	if (converts != 1 || arrivals != 0 || applied != 1) { printf("FAIL legacy: converts=%ld arrivals=%ld applied=%ld\n", converts, arrivals, applied); return 1; }
	/* a record of a host with no legacy layout (an unknown host's older record): the widening, as before */
	deliver_record(0);
	if (converts != 0 || arrivals != 1 || applied != 1) { printf("FAIL native: converts=%ld arrivals=%ld applied=%ld\n", converts, arrivals, applied); return 1; }
	printf("ok\n");
	return 0;
}
"""


def test_legacy_settings_record_converts_once(tmp_path):
    """The real receive of the settings pieces (extracted, with stand-in conversion calls): a record of the legacy
    host's layout (network 11 to 34's 13,120 bytes) is converted to this build's by the legacy converter and not
    widened again by AE's; a record of an unknown host's older layout is widened as before; a stock or newer host's
    record never takes the AE call that converted it."""
    source = (ROOT / "source" / "networking" / "network_client_message_handler.c").read_text(encoding="latin-1")
    receive = function_body(source, "static boolean network_game_client_receive_game_settings_piece(\n") + "\n}\n"
    assert receive.count("ae_chupa_link_record_arrived(") == 1
    assert "if (!(is_legacy_size && !is_stock_size)) ae_chupa_link_record_arrived(" in receive
    assert receive.count("network_legacy_settings_to_native(") == 1
    compiler = shutil.which("cc") or shutil.which("gcc") or shutil.which("clang")
    if not compiler:
        import pytest
        pytest.skip("no C compiler")
    (tmp_path / "receive.inc").write_text(receive)
    (tmp_path / "harness.c").write_text(LEGACY_RECORD_HARNESS)
    subprocess.run([compiler, "-O0", "-g", "-fsanitize=address,undefined", "-fno-sanitize-recover=all", "-w",
                    "-o", str(tmp_path / "harness"), str(tmp_path / "harness.c"), f"-I{tmp_path}"], check=True)
    run = subprocess.run([str(tmp_path / "harness")], capture_output=True, text=True, timeout=60)
    assert run.returncode == 0 and run.stdout.strip().endswith("ok"), run.stdout + run.stderr


def test_files_list_read_forms_no_element_past_the_array_and_its_refusals_are_freed_by_the_caller():
    """The files list is read into FILES_MAXIMUM entries: the entry's address is taken after the check that a
    601st entry refuses the list; and every refusal of files_list_read reaches files_fetch_fail, whose release frees
    (and clears) the entries' array, so a refused list holds nothing."""
    rebuild = (GAME / "tag_rebuild.c").read_text(encoding="latin-1")
    read = function_body(rebuild, "static boolean files_list_read(\n")
    assert read.index("if (index == FILES_MAXIMUM)") < read.index("file = &files_fetch.files[files_fetch.file_count];")
    assert "struct files_fetch_file *file = &files_fetch.files[" not in read
    assert rebuild.count("files_list_read(job)") == 1
    assert "!files_list_read(job))\n\t\t{\n\t\t\tfiles_fetch_fail(" in rebuild
    fail = function_body(rebuild, "static void files_fetch_fail(\n")
    release = function_body(rebuild, "static void files_fetch_release(\n")
    assert "files_fetch_release(TRUE);" in fail
    assert "free(files_fetch.files);\n\tfiles_fetch.files = NULL;" in release
