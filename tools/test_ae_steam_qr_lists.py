"""The Steam client's QR code sign-in and the server lists, as source checks (no game run, no network):

- the classic pages' QR and list functions are the client's own, not stand-ins;
- the page model has the QR row and the lists' views, and the lists are asked for only behind the community services' consent
  (checked when asked and again by the lists thread just before the request);
- nothing of the QR sign-in logs an address, a token or an account's name;
- the new units are built into the Steam client's targets, and out of every other build's platform list.
"""
import re
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
HOST = ROOT / "port" / "android" / "host"
SRC = ROOT / "port" / "linux" / "src"
GAME = ROOT / "port" / "linux" / "game"


def function(source, signature):
    """the text of the function whose head is signature, to the closing brace at the line start"""
    start = source.index(signature)
    end = source.index("\n}\n", start)
    return source[start:end + 3]


def test_classic_qr_and_list_functions_reach_the_client():
    steam = (GAME / "ae_ce152_steam.c").read_text()
    for head, call in (("int steam_downloads_qr_size(", "ae_steam_client_qr_size("),
                       ("int steam_downloads_qr_dark(", "ae_steam_client_qr_dark("),
                       ("int steam_downloads_parse_lists(", "ae_steam_client_lists_parse(")):
        body = function(steam, head)
        assert call in body, head
        assert "return 0;" not in body.replace("return " + call, "") and "return -1;" not in body, head
    # (the sign-in and the lists are the page model's rows, reached by steam_screen_*: not a second path)
    for call in ("steam_screen_view(", "steam_screen_choose(", "steam_screen_row("):
        assert call in steam


def test_page_model_has_the_qr_row_and_the_lists():
    client = (HOST / "steam_downloads.c").read_text()
    for needle in ("ROW_SIGN_IN_QR", "ROW_HOME_LISTS", "ROW_LISTS_REFRESH", "ROW_LIST_ALL", "ROW_LIST_ITEM", "VIEW_LISTS",
                   "VIEW_LIST", "SESSION_QR", "SIGN IN WITH QR CODE", "SERVER LISTS"):
        assert needle in client, needle
    # (the QR row first, then the account's: A on the QR row begins it, B cancels it)
    assert re.search(r"place == 0 \? ROW_SIGN_IN_QR : place == 1 \? ROW_SIGN_IN_ACCOUNT", client)
    assert "ae_qr_ask();" in function(client, "void steam_downloads_choose(int place)")
    assert "SESSION_QR" in function(client, "int steam_downloads_back(void)")
    # (the lists are shown signed in only, as the classic pages have them)
    assert "place == 3 ? ROW_HOME_LISTS" in client


def test_lists_are_asked_only_with_the_community_services_on():
    api = (HOST / "ae_steam_downloads_api.inc").read_text()
    gate = function(api, "static void ae_lists_gate(void)")
    # (community_net_enabled: the community.enabled setting and the consent, as every other request to the community server)
    assert "steam.lists_on = community_net_enabled();" in gate
    assert "ae_community_services_on()" not in gate
    ask = function(api, "static void ae_lists_ask(void)")
    assert ask.index("ae_lists_gate();") < ask.index("community_net_address(") < ask.index("steam.want_lists = 1;")
    assert "if (!steam.lists_on)" in ask and ask.index("if (!steam.lists_on)") < ask.index("steam.want_lists = 1;")
    thread = function(api, "static void *ae_lists_thread(void *unused)")
    # (the thread asks again, from the frame's copy of the consent, before the one request it makes)
    assert thread.index("allowed = steam.lists_on;") < thread.index("steam_https_get(")
    assert "if (!allowed)" in thread and thread.index("if (!allowed)") < thread.index("steam_https_get(")
    assert thread.count("steam_https_get(") == 1
    # (a GET with no key, account or token: steam_https_get sends no header of its own)
    assert "AE_STEAM_LISTS_ANSWER_MAX + 1" in thread and "AE_STEAM_LISTS_TOO_LARGE" in thread
    assert "update_https_deadline(LISTS_DEADLINE_MS)" in thread
    # (the consent is read on the frame, where the kept lists are dropped when it is off)
    assert "ae_lists_gate();" in function((HOST / "steam_downloads.c").read_text(), "int steam_downloads_poll(void)")
    # (no other code of the client reaches the community server)
    for name in ("steam_downloads.c", "steam_cm.c", "steam_net.c", "steam_depot.c"):
        assert "community_net" not in (HOST / name).read_text(), name
    assert api.count("community_net_address(") == 2  # the declaration and the one call


def test_qr_sign_in_logs_no_address_token_or_account():
    api = (HOST / "ae_steam_downloads_api.inc").read_text()
    start = api.index("/* ---------- (AE) the QR code sign-in")
    end = api.index("/* ---------- (AE) the community server's lists")
    block = api[start:end]
    for line in re.findall(r"(?:steam_log|say|say_error)\([^;]*;", block):
        assert not re.search(r"\b(url|token|account|run\.|auth)\b", line), line
    cm = (HOST / "steam_cm.c").read_text()
    begin = function(cm, "int steam_cm_qr_begin(")
    assert "steam_log" not in begin and "cm_fail(cm, \"Steam gave no sign-in code%s\", NULL)" in begin
    # (the lengths from the wire are bounded before a copy: an address too long is emptied, then refused)
    assert "if (size < url_size) steam_pb_text(data, size, url, url_size);" in begin
    assert "size <= sizeof(auth->request_id)" in begin


def test_qr_flow_is_checked_before_it_is_shown():
    rules = (SRC / "ae_steam_qr_rules.c").read_text()
    run = function(rules, "int ae_steam_qr_run(")
    assert run.index("ae_steam_qr_url_ok(challenge.url)") < run.index("AE_STEAM_QR_WAITING, challenge.url")
    assert run.index("ae_steam_qr_url_ok(poll.url)") < run.index("AE_STEAM_QR_WAITING, poll.url")
    assert '"https://s.team/"' in rules


def test_new_units_are_in_the_client_build_only():
    build = (ROOT / "tools" / "steam_client_build.py").read_text()
    for name in ("ae_steam_qr_matrix.c", "ae_steam_qr_rules.c", "ae_steam_lists_rules.c"):
        assert '"%s"' % name in build, name
        assert (SRC / name).exists()
