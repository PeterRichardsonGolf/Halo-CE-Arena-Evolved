"""The classic menus are Content Evolved's own, with the ARENA EVOLVED section added (source checks, no game run):

- the main menu's social column is drawn with the community services' consent off, in its offline state;
- the section's first row is MENUS, and Content Evolved's main_menu.xml is as he ships it;
- his Steam pages' functions are answered from the Steam client STEAM ACCOUNT uses, not by stand-ins;
- his menu pictures (the Spartan, the preview pictures) and text scale are drawn by ui_widget.c.
"""
import re
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
GAME = ROOT / "port" / "linux" / "game"
CE = ROOT / "port" / "assets" / "menus" / "ce"
SECTION = CE / "main_menu.settings_select.player_setup.player_profile_edit.ae_settings.xml"


def test_social_column_is_drawn_with_consent_off():
    source = (GAME / "menu_functions.c").read_text()
    assert "social_home.friends_on = (social_enabled() || !ae_community_services_on()) && config_boolean(\"social.friends\");" in source
    menu = (GAME / "social_menu.c").read_text()
    assert "SOCIAL IS OFF" in menu and "ARENA EVOLVED > ONLINE" in menu
    # (the offline text points at the section's page, which exists)
    assert "COMMUNITY AND PRIVACY" in menu
    assert (CE / "main_menu.settings_select.player_setup.player_profile_edit.ae_settings.online.privacy.xml").exists()
    # (nothing is asked of the server: the column's fetch needs social_enabled)
    assert "if (social_enabled() && !social_menu.open &&" in menu


def test_menus_row_is_the_sections_first_row():
    xml = SECTION.read_text()
    first = re.search(r'<child widget="[^"]*/ae_settings/(op_[a-z]+)" x="54" y="73"/>', xml).group(1)
    assert first == "op_menus"
    assert 'run="ae menus open"' in xml and 'open="main_menu/menus_select/menus_screen"' in xml
    assert "main_menu_item_menus" not in (CE / "main_menu.xml").read_text()


def test_steam_functions_are_not_stand_ins():
    glue = (GAME / "ae_ce152_glue.c").read_text()
    assert "steam_downloads_" not in glue
    steam = (GAME / "ae_ce152_steam.c").read_text()
    for call in ("steam_screen_open", "steam_screen_poll", "steam_screen_choose", "steam_screen_text_typed",
                 "ae_steam_client_open", "ae_steam_client_session_kept", "ae_steam_client_take_rescan"):
        assert call + "(" in steam, call
    header = (ROOT / "port" / "linux" / "src" / "steam_downloads.h").read_text()
    names = re.findall(r"^#define (steam_downloads_[a-z_]+) (ae_ce_steam_[a-z_]+)$", header, re.M)
    assert len(names) == 32
    for old, new in names:
        assert re.search(r"^[a-z].*\b%s\(" % re.escape(old), steam, re.M), old


def test_menu_pictures_and_text_scale_are_drawn():
    widget = (ROOT / "source" / "interface" / "ui_widget.c").read_text()
    for needle in ("menu_chief_draw(chief_left", "steam_menu_picture()", "archive_menu_picture()",
                   "menu_functions_picture_frame_offset(widget)", "mcc_menu_text_draw(",
                   "rasterizer_text_set_scale(text_scale, origin_x, origin_y)", "menu_port_pointer_taken(&pointer)",
                   "menu_button_glyph_inline(", "keyboard_hud_inline(", "pc_menus_shell_loaded()"):
        assert needle in widget, needle
