"""The exact words of three screens and settings: the IPV6 row (AE menus ONLINE > ADVANCED, the classic section's row, config.toml's
comment, the README), the leave message of a game whose host shares tags with network.tag_share off, and the help lines of the Steam
QR sign-in page."""
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
GAME = ROOT / "port" / "linux" / "game"
SRC = ROOT / "port" / "linux" / "src"
CE = ROOT / "port" / "assets" / "menus" / "ce"


def test_ipv6_row_in_the_ae_menus():
    rows = (GAME / "ae_settings_rows.c").read_text()
    row = ('#ifndef HALO_WEB\n\t{ AE_SETTINGS_ONLINE, "ADVANCED", "IPV6", AE_SETTINGS_TOGGLE, "network.ipv6", ON_OFF, AE_SETTINGS_ALWAYS, '
           '"Also join and host over IPv6: it can connect players whose IPv4 joins fail. Both players need it on. Off by default: '
           'in games you host, a player you ban could come back over IPv6. The game restarts to change it.", AE_SETTINGS_RESTART },\n#endif\n')
    protocol = '"How this PC talks to other machines. AUTO picks the best both have.", 0 },\n'
    assert protocol + row in rows
    assert '\t{ "network.ipv6", "INTERNET PROTOCOL NAT CGNAT" },\n' in rows


def test_ipv6_row_in_the_classic_section():
    text = (CE / "main_menu.settings_select.player_setup.player_profile_edit.ae_settings.online.maps.xml").read_text()
    assert 'setting="network.ipv6"' in text
    assert "Also join and host over IPv6 when IPv4 joins\\nfail. Both players need it on. After a restart." in text
    assert "IPv4 only (the default). In games you host, a\\nbanned player cannot come back over IPv6." in text


def test_ipv6_config_comment_and_readme():
    config = (SRC / "port_config.c").read_text()
    comment = ('"Also connect internet play over IPv6, where this machine has a global\\n"\n'
               '\t\t"IPv6 address: IPv6 has no NAT, so it connects machines whose carrier\\n"\n'
               '\t\t"NATs (CGNAT) stop IPv4 connections. Both machines need it on. Off by\\n"\n'
               '\t\t"default in Arena Evolved: in games you host, a player banned over IPv4\\n"\n'
               '\t\t"could come back over IPv6, and an IPv6 ban covers one /64 only. False\\n"\n'
               '\t\t"uses IPv4 alone. Read at start." },')
    assert comment in config
    readme = (ROOT / "port" / "linux" / "README.md").read_text()
    assert readme.count("both machines need it on (SETTINGS > ONLINE > ADVANCED > IPV6). `false` (Arena Evolved's default): IPv4 only, "
                        "so in games you host a player banned over IPv4 cannot come back over IPv6.") == 2
    assert ("- Arena Evolved has IPv6 off by default (`network.ipv6` = `false`), because a host's bans know an IPv6 player only by "
            "their /64 (below). To use it, turn on SETTINGS > ONLINE > ADVANCED > IPV6 (or set `network.ipv6` to `true`) on both "
            "machines, and restart.") in readme


def test_tag_share_leave_message_log_line_config_and_readme():
    text = (GAME / "tag_multiplayer.c").read_text()
    body = text[text.index("static void client_share_refused("):]
    body = body[:body.index("/* ---------- public code */")]
    assert ('\tplatform_log("tag share: the host plays shared tags and network.tag_share is off here: leaving");\n'
            '\tclient_leave("This host sends its own game content (a Tag Injector profile) to the players who join. Arena Evolved "\n'
            '\t\t"does not take that content yet, so the game was left.\\n\\nJoin another game, or ask the host to play without the "\n'
            '\t\t"profile.");\n') in body
    assert "network.map_download" not in body
    config = (SRC / "port_config.c").read_text()
    comment = ('"Experimental, off by default, no menu row. True: a game this machine\\n"\n'
               '\t\t"hosts offers its Tag Injector profile\'s tags (a multiplayer or co-op\\n"\n'
               '\t\t"profile, Firefight, the randomizer, Forge) to the players who join, and\\n"\n'
               '\t\t"a game joined takes the host\'s. Both machines need it on. False: no\\n"\n'
               '\t\t"tags are offered or taken: games are hosted with the stock tags,\\n"\n'
               '\t\t"and a game whose host shares tags is left, with a message." },')
    assert comment in config
    readme = (ROOT / "port" / "linux" / "README.md").read_text()
    row = [line for line in readme.splitlines() if line.startswith("| `network.tag_share` |")]
    assert len(row) == 1
    assert "| Arena Evolved, experimental: off by default, no menu row. `true`:" in row[0]
    assert row[0].endswith("a game whose host plays shared tags is left with a message. |")


def test_steam_qr_help_lines():
    text = (GAME / "ae_screen_steam.c").read_text()
    body = text[text.index("static char const *help_text(void)"):]
    body = body[:body.index("/* a row of this screen: drawn at y")]
    for line in [
        "Sign in from your phone, with no password typed here: the Steam app scans a code this screen shows. {A} shows the code.",
        "Approved on your phone: this PC is signing in now. {A} stops it before it finishes.",
        "Steam is making the next code; it shows here in a moment. {A} stops the QR sign-in and goes back to the sign-in page.",
        "A new code comes by itself when one runs out, for up to 5 minutes. {A} stops the QR sign-in and goes back to the sign-in page.",
        "Asks Steam for a new code to scan. Nothing from the last try is kept.",
        "Back to signing in with your account name and password.",
    ]:
        assert f'return "{line}";' in body, line
    cancel = body[body.index("case IT_CANCEL:"):body.index("case IT_LOG_OUT:")]
    assert cancel.index("AE_STEAM_QR_APPROVED") < cancel.index("S.qr.size == 0") < cancel.index('return "A new code comes')
    assert 'return "Stops signing in. Nothing is kept.";' in cancel


def test_whats_new_mark_all_screen_and_dev_verb():
    screen = (GAME / "ae_screen_motd.c").read_text()
    assert 'ae_flow_prompt(AE_BUTTON_X, "Mark all read", AE_ACTION_X)' in screen
    footer = screen[screen.index("ae_string(AE_STR_BACK), AE_ACTION_BACK);"):]
    assert footer.index("if (unread() > 0)") < footer.index('"Mark all read"') < footer.index("ae_flow_draw_prompts(flow);")
    handler = screen[screen.index("case AE_ACTION_X:"):screen.index("case AE_ACTION_UP:")]
    assert "screen.kind == KIND_WHATS_NEW && unread() > 0" in handler
    assert handler.count("state_write();") == 1
    assert 'platform_log("ae whats new: marked all read (%d)", marked);' in handler
    assert "ae_sound_request(AE_SOUND_FORWARD, 0);" in handler
    assert 'platform_log("ae whats new: unread %d", unread());' in screen
    assert 'platform_log("ae whats new: staged seen %s", state.whats_new_seen);' in screen
    assert "ae_whats_new_is_unread(r->version, build_identity_version(), state.whats_new_seen, state.whats_new_opened)" in screen
    rules = (GAME / "ae_dev_cmd_rules.c").read_text()
    assert 'same_text(cmd->word[0], "whats_new")' in rules and "menu whats_new [seen <version>]" in rules
    listing = (ROOT / "tools" / "ae_test" / "test_runs" / "merge-ce152-ui.txt").read_text()
    assert int(listing.split("\nrevision ", 1)[1].split("\n", 1)[0]) >= 3 and "test whats-new-mark-all\n" in listing
    assert "setup menu whats_new seen 0.9.0-beta\n" in listing
