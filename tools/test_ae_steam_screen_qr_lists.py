"""Source pins of the Steam screen's QR sign-in page and SERVER LISTS view (no Steam, no game): the client is told when the
page is left, nothing secret reaches a log line, the lists are read through the client's calls only, and the ask goes
through the client's gate."""
import re
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
GAME = ROOT / "port" / "linux" / "game"
SCREEN = (GAME / "ae_screen_steam.c").read_text()
LISTS_VIEW = (GAME / "ae_screen_steam_collections.inc").read_text()
DATA = (GAME / "ae_collections_data.c").read_text()
CLIENT = (ROOT / "port" / "linux" / "src" / "ae_steam_client.c").read_text()


def function_body(source, signature):
    start = source.index(signature)
    return source[start:source.index("\n}\n", start)]


def log_lines(source):
    return re.findall(r"platform_log\((.*?)\);", source, re.S)


def test_the_client_is_told_when_the_qr_page_is_left():
    assert "ae_steam_client_qr_cancel();" in function_body(SCREEN, "static void steam_leave(")
    assert "ae_steam_client_qr_cancel();" in function_body(SCREEN, "static void qr_leave(")
    # (a page change away from the QR page, by any road)
    assert "S.page != AE_STEAM_PAGE_QR" in function_body(SCREEN, "static void log_changes(")
    assert "ae_steam_client_qr_cancel" in function_body(SCREEN, "static void log_changes(")


def test_no_log_line_names_a_code_an_address_or_a_token():
    for source in (SCREEN, LISTS_VIEW, DATA, CLIENT):
        for line in log_lines(source):
            assert "qr_dark" not in line and "s.team" not in line and "token" not in line.lower(), line
            assert "S.qr.reason" not in line and "S.qr.modules" not in line, line
    # the QR log lines say what happened and nothing else
    for line in re.findall(r'platform_log\("ae steam: qr [^"]*"', SCREEN):
        assert "%s" not in line or "qr scene" in line, line


def test_the_lists_are_read_through_the_clients_calls_only():
    assert "ae_steam_client_lists_read(" in DATA and "ae_steam_client_lists_ask(" in DATA
    for source in (SCREEN, LISTS_VIEW, DATA):
        assert "steam_downloads_ae_lists" not in source
    # (the screen asks nothing with the community services off)
    assert "community_net_enabled()" in function_body(LISTS_VIEW, "static void coll_lists_refresh(")
    assert "consent" in function_body(DATA, "void ae_coll_data_read_server_lists(")
    assert "if (ask && consent)" in DATA


def test_the_clients_ask_goes_through_its_gate():
    bridge = ROOT / "port" / "android" / "host" / "ae_steam_downloads_api.inc"
    text = bridge.read_text()
    if "steam_downloads_ae_lists_ask" not in text:
        return  # (the bridge is the host's: applied with its own change)
    body = function_body(text, "void steam_downloads_ae_lists_ask(")
    assert "ae_lists_ask();" in body
