"""Classic menus, the merge's gaps: the MASTER SERVERS rows are in the ARENA EVOLVED section's ONLINE pages (read-only,
shown by menu_functions.c's master_servers_show and discord_account_show), the battle rifle is the last name of Item
Options' loadout weapons, and the orphaned AE screens and frames are gone from the tree and the manifest."""
import json
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
sys.path.insert(0, str(ROOT / "tools"))
import port_settings  # noqa: E402

MENUS = ROOT / "port" / "assets" / "menus"
CE = MENUS / "ce"
ONLINE = "main_menu.settings_select.player_setup.player_profile_edit.ae_settings.online."
PE = "main_menu/settings_select/player_setup/player_profile_edit"


def _rows(page):
    return {row[5] if len(row) > 5 else row[1]: row for row in port_settings.SCREENS[f"ae_settings/online/{page}"]["rows"]}


def test_master_servers_row_is_in_the_section():
    row = _rows("maps")["master_servers"]
    assert row[0] == "MASTER SERVERS:" and row[1] == "network.masters_file" and row[2] is None
    text = (CE / f"{ONLINE}maps.xml").read_text()
    assert f'name="{PE}/ae_settings/online/maps/master_servers_value"' in text


def test_master_rows_are_in_the_discord_page():
    rows = _rows("discord")
    spec = port_settings.SCREENS["ae_settings/online/discord"]
    assert "discord_account" in rows
    text = (CE / f"{ONLINE}discord.xml").read_text()
    for number in range(1, 5):
        row = rows[f"link_master_{number}"]
        assert row[0] == f"MASTER {number}:" and row[2] is None and f"link_master_{number}" in spec["wide_values"]
        assert f'name="{PE}/ae_settings/online/discord/link_master_{number}_value"' in text
    assert f'name="{PE}/ae_settings/online/discord/discord_account_value"' in text
    # (the rows and their help fit above the help text box: 73 + rows * 30 <= 350)
    assert 73 + len(spec["rows"]) * spec["spacing"] <= 350


def test_battle_rifle_is_the_last_loadout_weapon_name():
    text = (CE / "main_menu.settings_select.multiplayer_setup.item_options_edit.port.xml").read_text()
    block = text.split('<strings name="main_menu/settings_select/multiplayer_setup/item_options_edit/var_loadout_weapon">')[1].split("</strings>")[0]
    names = [line.split('"')[1] for line in block.splitlines() if "<string " in line]
    assert names[-1] == "BATTLE RIFLE" and names[:-1] == port_settings.LOADOUT_WEAPONS


def test_orphans_are_gone():
    listed = set(json.loads((MENUS / "menus.json").read_text())["files"])
    prefix = "main_menu.settings_select.player_setup.player_profile_edit."
    for name in ("hud_setup", "mods_setup", "mods_setup.bots", "map_files"):
        assert not (CE / f"{prefix}{name}.xml").exists() and f"ce/{prefix}{name}.xml" not in listed, name
    for piece in ("left", "center", "right"):
        assert not (CE / "port" / "pause" / f"pausebox_{piece}__4.png").exists()
        assert not (MENUS / "port_svg" / "pause" / f"pausebox_{piece}__4.svg").exists()
    assert not list((CE / "port" / "main_menu" / "multiplayer_type_select").glob("mp_options__*.png"))
    assert not list((CE / "port" / "main_menu" / "settings_select").rglob("gametype_options__*.png"))
    assert all((MENUS / name).exists() for name in listed), "menus.json lists a missing file"
