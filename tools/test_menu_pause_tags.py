"""menu_tags.c reserves PAUSE_PATCH_TAGS tag slots for the pause patches before it knows how many it makes: the
reserve has to cover the most any game makes, or the last tags are written past the grown tag table.

Counted from the source: a multiplayer game patches one list (shared by its pause screens) with SETTINGS,
CHOOSE TEAM and END GAME (Content Evolved's pause), and SAVE MAP.. first in a Forge session; network co-op on a campaign map patches the campaign's pause screen with SETTINGS and FRIENDLY
FIRE, and a level played as a multiplayer map adds SAVE MAP.. and LEAVE GAME to it. Each button is 2 tags: the widget
and its text."""
import re
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
SOURCE = ROOT / "port/linux/game/menu_tags.c"
TAGS_PER_BUTTON = 2  # pause_list_patch's tags[] next_tag + pause_button's text_tag next_tag


def reserve_covers(source):
    reserved = int(re.search(r"^#define PAUSE_PATCH_TAGS (\d+)", source, re.M).group(1))
    patch = source[source.index("static long pause_list_patch("):]
    patch = patch[:patch.index("\n}\n")]
    # (the buttons one list adds: SAVE MAP.. in a Forge session, SETTINGS, CHOOSE TEAM, and END GAME or FRIENDLY
    # FIRE: five next_tag() sites, four of them in one list)
    assert patch.count("next_tag()") == 5
    assert "pause_button(" in patch and "long text_tag = next_tag()" in source
    # (a campaign level played as a multiplayer map: the pause screen's list gets SETTINGS and FRIENDLY FIRE, and
    # pause_campaign_stripped_rows its SAVE MAP.. and LEAVE GAME, each a widget and its text)
    stripped = source[source.index("static long pause_campaign_stripped_rows("):]
    stripped = stripped[:stripped.index("\n}\n")]
    assert stripped.count("next_tag()") == 2
    multiplayer = 4 * TAGS_PER_BUTTON
    coop_campaign = (2 + stripped.count("next_tag()")) * TAGS_PER_BUTTON
    return reserved >= max(multiplayer, coop_campaign), reserved, multiplayer, coop_campaign


def test_reserve_covers_every_pause_patch():
    covers, reserved, multiplayer, coop_campaign = reserve_covers(SOURCE.read_text())
    assert covers, f"PAUSE_PATCH_TAGS {reserved}: multiplayer makes {multiplayer}, network co-op {coop_campaign}"


def test_negative_control_six_is_short_for_coop():
    source = re.sub(r"^#define PAUSE_PATCH_TAGS \d+", "#define PAUSE_PATCH_TAGS 6", SOURCE.read_text(), flags=re.M)
    assert not reserve_covers(source)[0]


def test_classic_pause_has_no_change_teams_and_the_ae_pause_keeps_it():
    source = SOURCE.read_text()
    functions = (ROOT / "port/linux/game/menu_functions.c").read_text()
    assert "change_teams" not in source and "pause_back_patch" not in source
    assert "port pause change teams" not in source and "port pause change teams" not in functions
    assert re.search(r"^#define PAUSE_MAXIMUM_ADDED 4$", source, re.M)
    # (the AE menus' own pause: its CHANGE TEAMS row asks through team_change.c)
    glue = (ROOT / "port/linux/game/ae_glue_pause.c").read_text()
    rows = (ROOT / "port/linux/game/ae_pause_rows.c").read_text()
    assert "team_change_ask(local_player)" in glue and "ae_glue_pause_change_teams" in glue
    assert 'case AE_PAUSE_TEAMS: return "CHANGE TEAMS";' in rows


def test_forge_save_row_by_the_session_test_and_once_on_a_stripped_level():
    """the multiplayer pause list's SAVE MAP.. row asks forge_level_is_session (a Forge variant's first load starts the
    session after the tags are made, and AE's 64-bit build has no later patch to add the row), and a campaign level played
    as a multiplayer map leaves it to pause_campaign_stripped_rows (else two SAVE MAP.. rows)"""
    source = SOURCE.read_text()
    patch = source[source.index("static long pause_list_patch("):]
    patch = patch[:patch.index("\n}\n")]
    assert "if (forge_level_is_session() && !build.campaign && !build.stripped_campaign)" in patch
    assert "g_forge_session_enabled &&" not in patch


def test_host_sends_its_privacy_when_it_changes():
    """main.c's frame calls network_privacy_update (Content Evolved's): a host whose internet game turns private
    mid-game tells its clients, whose friends then stop seeing it as joinable"""
    main = (ROOT / "source/main/main.c").read_text()
    assert '#include "network_privacy.h"' in main
    assert "\t\t\tnetwork_privacy_update();\n" in main


def test_ae_lobby_is_not_started_by_the_engines_auto_countdown():
    """Content Evolved's pregame tasks count down a game on this machine alone once its players are in (his classic lobby
    has no START); AE's lobby starts its own game with START GAME, so that auto-countdown skips a session AE's lobby owns"""
    server = (ROOT / "source/networking/network_server_manager.c").read_text()
    assert "if (!server->countdown_state.paused && server_ok_to_countdown(server) && !ae_lobby_owns_session()) /* AE hook */" in server
