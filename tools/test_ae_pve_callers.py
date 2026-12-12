"""Content Evolved's campaign score, campaign medals, service rank and Firefight stats (campaign_score_*, campaign_medals_*,
service_rank_*, firefight_stats_*) are called only by the files listed here. None of them is an engine file: they write
records, medals and scores, and each must stay out of multiplayer games (ae_pve_rules.h). A new call site, a damage, player,
network or HUD hook for instance, fails here, and needs a multiplayer-isolation review before it is added to the list."""
import re
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
SCANNED = ("source", "port", "server")
SUFFIXES = (".c", ".h", ".inc", ".cpp", ".m", ".mm")
NAME = re.compile(r"\b(?:campaign_score_|campaign_medals_|firefight_stats_|service_rank_)[a-z_0-9]*")

ALLOWED = {
    # the systems themselves
    "port/linux/game/campaign_medals.c", "port/linux/game/campaign_medals.h",
    "port/linux/game/campaign_score.c", "port/linux/game/campaign_score.h",
    "port/linux/game/campaign_score_values.c", "port/linux/game/campaign_score_values.h",
    # the daily challenge's (a challenge's score is told to the rank; the call is made only for a campaign level won)
    "port/linux/game/community.c",
    "port/linux/game/firefight_stats.c", "port/linux/game/service_rank.c", "port/linux/game/service_rank.h",
    # Firefight (DEV MODE; behind firefight_active) and the skulls (a campaign or Firefight game)
    "port/linux/game/firefight.c", "port/linux/game/firefight_generators.c", "port/linux/game/firefight_hud.c",
    "port/linux/game/firefight_objectives.c", "port/linux/game/skulls.c",
    "port/linux/include/halo_firefight.h",
    # Forge (port/forge): at the main menu it asks whether the stats' loopback socket (open only with the community services'
    # opt-in, ae_pve_rules_stats_socket) was asked for a link code, and says it; it writes no record, medal, score or rank
    "port/forge/src/forge_hooks.c",
    # the settings table's names
    "port/linux/src/port_config.c",
    # DEV MODE's score verbs and the pause menu's revert: the verbs award points through the game's own score, only while a
    # campaign level or a Firefight game has it on; the revert calls the game's penalty
    "port/linux/game/ae_campaign_glue.c", "port/linux/game/ae_glue_pause.c",
    # the gates themselves (ae_pve_glue.c's declarations): whether records, medals, the medal popup and the stats may be written
    # or sent; the header names his popup (campaign_medals_awarded) in a comment only, and calls nothing
    "port/linux/game/ae_pve_glue.h",
    # the PVE menus: they read a level's record and the score's values to draw them, and name the
    # score's settings as strings; none writes a record, medal, score or rank
    "port/linux/game/ae_glue_pve_menus.c", "port/linux/game/ae_pve_menus_rules.c", "port/linux/game/ae_pve_glue.h",
    # his post-Firefight XP card under AE's menus: reads whether his card is up and presses its close; writes no record, medal,
    # score or rank
    "port/linux/game/ae_pve_xp_card.c",
    # the post-game XP page and PVE CAREER (rc12): they read his summary, rank, records, achievements, challenges, emblem and nameplate
    # to draw them (ae_glue_xp_page.c, ae_glue_pve_career.c) and write no record, medal, score or rank; ae_pve_xp_card.c stages his card
    "port/linux/game/ae_glue_xp_page.c", "port/linux/game/ae_glue_pve_career.c",
    "port/linux/game/ae_pve_score_menus.h", "port/linux/game/ae_pve_score_menus.inc",
    "port/linux/game/ae_screen_scoring.c",
    "port/linux/game/ae_screen_scoring.h", "port/linux/game/ae_settings_rows.c",
    # the merge's callers (isolation reviewed; every write below stops at ae_pve_records_allowed or campaign_score_level, which
    # is false in a multiplayer game: firefight_active, or no game engine running and a solo level)
    # menus: read a level's record and the leaderboard to draw them; campaign_score_level_record writes nothing
    "port/linux/game/menu_functions.c",
    # co-op events (a network co-op game is a campaign or Firefight game): campaign_score_network_kill / _won return at
    # ae_pve_records_allowed or outside a campaign level
    "port/linux/game/network_coop.c",
    # the account's service card and profile sync (menus; read the career and emblem; set_career_xp / set_emblem write the
    # profile, not a game record, and a telemetry upload stops at ae_stats_upload_allowed)
    "port/linux/game/social.c", "port/linux/game/social_extensions.c", "port/linux/game/social_extensions.h",
    "port/linux/game/social_menu.c",
    # engine call sites: map initialize / dispose (record_multiplayer_match_end and add_xp stop at ae_pve_records_allowed),
    # the tick (campaign_score_tick stops at it), scoreboard reads of the rank and emblem and the session medals (zero
    # in a multiplayer game, none is recorded), the card draws (campaign_score_level), the medal message (needs
    # game.multiplayer_medals, default off, and its award stops at ae_pve_records_allowed)
    "source/game/game.c", "source/game/game_engine.c", "source/interface/hud.c", "source/interface/interface.c",
    "source/interface/ui_widget_event_handler_functions.c", "source/main/main.c",
    # a flag only (achievements are off for a session after a terminal command)
    "source/main/console.c",
    # damage hooks: the blow records need game.multiplayer_medals (default off) and campaign_score_unit_damaged is a campaign
    # level's (campaign_score_level)
    "source/objects/damage.c",
}


def test_only_listed_files_name_the_pve_systems():
    found = set()
    for top in SCANNED:
        for path in (ROOT / top).rglob("*"):
            if path.suffix not in SUFFIXES or not path.is_file() or "/tests/" in path.as_posix():
                continue
            if NAME.search(path.read_text(errors="ignore")):
                found.add(path.relative_to(ROOT).as_posix())
    extra = sorted(found - ALLOWED)
    assert not extra, (
        "these files call the campaign score, medals, service rank or Firefight stats; each needs a multiplayer-isolation "
        "review (ae_pve_rules.h), then a line in ALLOWED: " + ", ".join(extra))
