"""Content Evolved's PVE (campaign, co-op, Firefight: his score, medals, HUD, records, end card) and Arena Evolved's
multiplayer systems (AE HUD, medals, career XP, service record, post-game) stay apart: the game's side
(port/linux/game/ae_game_side.h) decides which draws and which writes. Source checks of every place that crosses."""
import re
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
GAME = ROOT / "port" / "linux" / "game"
CODE = (".c", ".h", ".inc", ".cpp", ".m", ".mm")


def text(path):
    return Path(path).read_text(errors="ignore")


def code_files(*tops):
    for top in tops:
        for path in (ROOT / top).rglob("*"):
            if path.suffix in CODE and path.is_file() and "/tests/" not in path.as_posix():
                yield path


def function_body(source, signature):
    """the text of the function whose signature line starts with `signature`, to its closing brace in column 0"""
    start = source.index(signature)
    return source[start:source.index("\n}\n", start)]


def config_row(key):
    source = text(ROOT / "port/linux/src/port_config.c")
    start = source.index('{ "%s",' % key)
    return source[start:source.index("\n\t{ \"", start)]


def test_no_ae_campaign_score_calls_in_engine_files():
    """C1: the game's score is the only score: no AE score call is left, and the two kept engine hooks are renamed"""
    for path in code_files("source", "port", "server"):
        assert "ae_campaign_score_" not in text(path), path
    assert "ae_campaign_tick();" in text(ROOT / "source/game/game.c")
    assert "ae_saved_game_taken_note();" in text(ROOT / "source/saved games/game_state.c")
    for name in ("ae_campaign_score.c", "ae_campaign_score_rules.c", "ae_campaign_medals_rules.c", "ae_screen_end_card.c"):
        assert not (GAME / name).exists(), name


def test_no_score_file_written():
    """C2: no .score file beside a saved game"""
    for path in code_files("source", "port"):
        source = text(path)
        assert "AE_CAMPAIGN_SCORE_FILE" not in source, path
        assert '".score"' not in source, path


def test_ae_pause_revert_calls_his_penalty():
    """C3: the AE pause's revert takes the game's penalty; the cost switch is gone"""
    body = function_body(text(GAME / "ae_glue_pause.c"), "void ae_glue_pause_revert(void)")
    assert "campaign_score_checkpoint_reverted();" in body and "ae_campaign_score" not in body
    for path in code_files("port", "source"):
        assert "campaign_score_revert_cost" not in text(path), path


def test_firefight_reads_his_score():
    """C4: Firefight's files include his score and medals; no header redefines the score's names"""
    for name in ("firefight.c", "firefight_hud.c", "firefight_objectives.c"):
        assert '#include "campaign_score.h"' in text(GAME / name), name
    for path in GAME.glob("ae_*.h"):
        assert not re.search(r"#define\s+campaign_score_", text(path)), path


def test_no_campaign_career_xp():
    """C5: a campaign level or a Firefight game pays no AE career XP and no campaign challenge"""
    for path in code_files("port"):
        source = text(path)
        assert "ae_career_xp_campaign" not in source, path
        assert "ae_xp_campaign_award" not in source, path
    assert "career xp: not paid: not a multiplayer game" in text(GAME / "ae_glue_service_record.c")


def test_record_writers_are_multiplayer_only():
    """C6 / C8: each writer of an AE record, the post-game and the medals asks the game's side"""
    wanted = {
        "ae_glue_postgame.c": ["int ae_glue_postgame_due(void)", "void ae_glue_postgame_facts("],
        "ae_glue_service_record.c": ["int ae_record_store_game("],
        "ae_glue_bot_records.c": ["void ae_bot_records_tick(void)"],
        "ae_glue_social_game.c": ["static int game_running(void)"],
        "ae_medals.c": ["static boolean detecting(void)", "void ae_medals_handle_down("],
    }
    for name, signatures in wanted.items():
        source = text(GAME / name)
        assert "ae_game_side" in source, name
        for signature in signatures:
            body = source[source.index(signature):][:1800]
            assert "ae_game_is_mp()" in body or "ae_game_side()" in body, (name, signature)
    pgcr = text(GAME / "ae_glue_pgcr.c")
    assert "!ae_game_is_mp()" in pgcr
    postgame = text(GAME / "ae_glue_postgame.c")
    assert "!ae_game_is_mp()" in postgame and "ae postgame: not drawn: a Firefight game" in postgame


def test_hud_style_follows_the_game_side():
    """C10: the AE HUD answers FALSE in a PVE game, with its log line once"""
    source = text(GAME / "ae_hud_style.c")
    body = function_body(source, "boolean ae_hud_style_strip(void)")
    assert "ae_game_side()" in body and "AE_SIDE_PVE" in body
    assert "ae_hud_style_strip()" in function_body(source, "boolean ae_hud_style_mp_look(void)")
    assert "ae_hud_style_mp_look()" in function_body(source, "boolean ae_hud_style_is_ae(void)")
    assert "hud style: ae chosen, a PVE game: the game's HUD" in body


def test_killfeed_is_multiplayer_only():
    """C11: the AE kill feed is wanted only in a multiplayer game"""
    body = function_body(text(GAME / "ae_killfeed.c"), "static boolean wanted(short local_player_index)")
    assert "ae_game_is_mp()" in body


def test_pve_records_gate_follows_the_side():
    """C15: his records are written by a PVE game, not by a multiplayer gametype on a campaign map"""
    source = text(GAME / "ae_pve_glue.c")
    assert "ae_game_side_loading() == AE_SIDE_PVE" in source
    assert "scenario_type_solo" not in function_body(source, "int ae_pve_records_allowed(void)")


def test_end_card_is_his():
    """C9: the game's end-of-level card is not hidden by AE's"""
    assert "ae_end_card_wanted" not in text(GAME / "campaign_score.c")
    for path in code_files("port", "source"):
        assert "ae_end_card" not in text(path), path
        assert "ae_screen_end_card" not in text(path), path


def test_defaults_are_his_where_the_owner_said():
    """O5 / O6 / O8: his skulls and campaign medals defaults, keycaps on, his multiplayer extras off"""
    skulls = config_row("game.skulls")
    assert skulls.startswith('{ "game.skulls", _config_boolean, "true"')
    medals = config_row("game.campaign_medals")
    assert medals.startswith('{ "game.campaign_medals", _config_boolean, "true"') and "AE hook" not in medals
    assert config_row("display.keyboard_glyphs").startswith('{ "display.keyboard_glyphs", _config_boolean, "true"')
    for key in ("game.multiplayer_medals", "game.multiplayer_score_hud", "social.record_matches"):
        assert config_row(key).startswith('{ "%s", _config_boolean, "false"' % key), key


def test_pve_defaults_are_his_whole():
    """the randomizer's four switches on and co-op scoring individual, with his rows' words and no AE mark; AE's
    own control defaults stay"""
    his = text(ROOT / "port/linux/src/port_config.c")
    for key in ("game.randomizer", "game.randomizer_enemies", "game.randomizer_pickups", "game.randomizer_enemy_weapons"):
        row = config_row(key)
        assert row.startswith('{ "%s", _config_boolean, "true"' % key) and "AE hook" not in row, key
    assert "The randomizer screen. true: a squad's actors are taken from the" in his
    score = config_row("network.coop_score_type")
    assert score.startswith('{ "network.coop_score_type", _config_string, "\\"competitive\\""') and "AE hook" not in score
    assert config_row("controls.zoom").startswith('{ "controls.zoom", _config_string, "\\"Z, Mouse Right\\""')


def test_dev_verbs_the_staged_tests_need():
    """C18: the score verb is the game's own; Firefight can be won and rewarded from DEV MODE"""
    rules = text(GAME / "ae_dev_cmd_rules.c")
    assert "firefight start [<map>] [<variant>] | wave <1-5> | clear | rack | win | objective reward" in rules
    glue = text(GAME / "ae_campaign_glue.c")
    assert "score: dev added" in glue and "campaign score: award" in glue
    assert "campaign_score_award_points(player, points)" in glue


def test_custom_hud_is_read_in_ae_files_only():
    """CUSTOM HUD (multiplayer, AE menus only): the setting is read by Arena Evolved's own files; his HUD files only ask
    the glue, in the three existing hook lines, and the classic section has no row for it"""
    for path in code_files("source", "port", "server"):
        if path.name.startswith("ae_") or path.name == "port_config.c":
            continue
        assert "display.custom_hud" not in text(path), path
    assert 'config_string("display.custom_hud")' in text(GAME / "ae_custom_hud.c")
    weapon = text(ROOT / "source/interface/hud_weapon.c")
    assert weapon.count("ae_custom_hud_group_shows(") == 2
    assert "ae_custom_hud_group_shows(AE_CUSTOM_HUD_UNIT," in text(ROOT / "source/interface/hud_unit.c")
    assert "display.custom_hud" not in text(ROOT / "tools/port_settings_ae.py")
    assert "ae_hud_style_is_ae() ? 1 : 0" in text(GAME / "ae_custom_hud.c")


def test_pause_counts_his_saved_game_offline_not_in_coop():
    """an offline campaign scenario with a Content Evolved saved game valid saves on QUIT; co-op QUIT only leaves"""
    body = function_body(text(GAME / "ae_glue_pause.c"), "static int campaign_saved(void)")
    assert "game_state_port_saved_game_valid()" in body and "!network_coop_active()" in body
    quit_body = function_body(text(GAME / "ae_glue_pause.c"), "void ae_glue_pause_quit(short local_player, int game)")
    assert "case AE_PAUSE_COOP:" in quit_body and "game_state_save_to_persistent_storage" not in quit_body.split("case AE_PAUSE_COOP:")[1]


def test_squad_rows_are_player_rows_and_no_prompt_over_the_board():
    """a co-op board's squad rows keep only the ping blanking (score + place as for players, no AI SQUAD text) and AE's mark
    prompt is not drawn while the board is up"""
    engine = text(ROOT / "source/game/game_engine.c")
    line = "if (campaign && ae_companion_squad_row(entry->player_index)) { ping = NONE; ping_string[0] = 0; } /* AE hook */"
    assert line in engine and "AI SQUAD" not in engine
    assert line in text(GAME / "ae_hooks.txt")
    prompt = text(GAME / "ae_mark_prompt.c")
    body = function_body(prompt, "void ae_mark_prompt_draw(short local_player_index)")
    assert "if (board_up(local_player_index))" in body
    assert "_gamepad_binary_button_back" in function_body(prompt, "static boolean board_up(short local_player_index)")


def test_his_medals_paths_pass_the_medals_gate_records_stay_pve():
    """Content Evolved's medal paths (award, tick, new map, killed, popup) pass ae_medals_allowed (PVE or HUD STYLE CLASSIC / HYBRID in a
    multiplayer game); the records and the stats keep ae_pve_records_allowed; the shown medal is logged once"""
    medals = text(GAME / "campaign_medals.c")
    assert medals.count("if (!ae_medals_allowed()) return; /* AE hook */") == 2
    assert "if (!ae_medals_popup_allowed(player_index, medal)) return; /* AE hook */" in medals
    assert "ae_pve_records_allowed" not in medals
    score = text(GAME / "campaign_score.c")
    assert score.count("if (!ae_medals_allowed()) return; /* AE hook */") == 3
    assert score.count("if (!ae_pve_records_allowed()) return; /* AE hook */") == 2
    assert "ae_pve_records_allowed" in text(GAME / "firefight_stats.c")
    # (rc12) a multiplayer game pays his service XP: the match end and the XP add ask ae_service_xp_allowed
    assert text(GAME / "firefight_stats.c").count("if (!ae_service_xp_allowed()) return; /* AE hook */") == 2
    assert "ae_pve_rules_service_xp(side == AE_SIDE_PVE, side == AE_SIDE_MP)" in text(GAME / "ae_pve_glue.c")
    glue = text(GAME / "ae_pve_glue.c")
    assert "return ae_pve_records_allowed() || ae_hud_classic_medals();" in glue
    assert "hud style: content evolved medal shown: %s" in glue


def test_xp_card_click_is_taken_with_no_screen_up():
    """the XP card's pointer grab runs before the no-screen return and before ae_ui_up's"""
    ui = text(GAME / "ae_ui.c")
    body = function_body(ui, "void ae_ui_dispatch_pointer(struct ae_pointer const *pointer)")
    assert body.index("grab_pointer(pointer)") < body.index("if (!screen || !pointer)")
    hooks = text(GAME / "ae_hooks.c")
    pointer = function_body(hooks, "boolean ae_ui_pointer(")
    assert pointer.index("ae_pve_xp_card_pointer(pointer)") < pointer.index("if (!ae_ui_up()")
