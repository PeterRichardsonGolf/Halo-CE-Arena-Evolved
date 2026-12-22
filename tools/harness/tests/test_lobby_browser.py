"""The server browser's choice and order of the games found: its source (ALL GAMES, DEDICATED, P2P GAMES), its
Filters (empty, full, game type, missing maps) and its column titles' orders, both ways; a game of another network
version kept, last; by ping, those not timed yet last either way (port/linux/src/p2p_lobby.c's p2p_lobby_filter and p2p_lobby_sort)."""
import re
import sys
from pathlib import Path

import pytest

sys.path.insert(0, str(Path(__file__).resolve().parents[2]))
from harness import CHECK_FAILED, build, constant, enum_with, function, mutated, read, run, structure


def generated(fault=None):
    header = read('port/linux/src/p2p.h')
    version = constant(read('port/linux/include/halo_port_limits.h'), 'HALO_PORT_NETWORK_VERSION')
    ranges = re.findall(r'^#define HALO_PORT_NETWORK_VERSION_\w+(?:.*\\\n)*.*',
                        read('port/linux/include/halo_port_limits.h'), re.M)
    enums = '\n'.join([f'#define HALO_PORT_NETWORK_VERSION {version}'] + ranges + [
                       enum_with(header, 'P2P_MAP_UNKNOWN = 0'),
                       enum_with(header, 'P2P_LISTING_NAME_SIZE = 32'),
                       enum_with(header, 'P2P_LOBBY_SOURCE_ALL'),
                       enum_with(header, 'P2P_LOBBY_MAPS_YES'),
                       enum_with(header, 'P2P_LOBBY_MAP_INSTALLED'),
                       enum_with(header, 'P2P_LOBBY_SORT_DEDICATED'),
                       structure(header, 'p2p_local_game'),
                       structure(header, 'p2p_listing'),
                       structure(header, 'p2p_lobby_choices')]) + '\n'
    source = read('port/linux/src/p2p_lobby.c')
    names = re.search(r'static const char \*const sort_names\[NUMBER_OF_P2P_LOBBY_SORTS\] =.*?\};', source,
                      re.S).group(0)
    code = '\n'.join([names, function(source, 'favourite_find'), function(source, 'p2p_listing_toggle_favourite'),
                      function(source, 'p2p_listing_full'), function(source, 'p2p_lobby_filter'),
                      function(source, 'listing_order'), function(source, 'text_order'),
                      function(source, 'sort_order'), function(source, 'sort_group'),
                      function(source, 'p2p_lobby_sort'),
                      function(source, 'p2p_lobby_sort_parse'), function(source, 'p2p_lobby_sort_text')])
    if fault:
        code = mutated(code, *fault)
    return (('enums.inc', enums), ('under_test.inc', code))


CASES = ['favourites', 'pinned', 'player_ties', 'source', 'empty_full', 'game_type', 'maps', 'local_maps', 'dedicated_first',
         'sort_each_way', 'other_version', 'older_in_range', 'sort_text', 'ping_order', 'population', 'bots_ping']

# Upstream's PC menus' server browser is not linked: its rows' drawing (menu_lobby.c) is left out of the game
# (tools/linux_build.py:92-94), and Arena Evolved's menu_functions.c has none of its functions (browser_stop_join,
# browser_local_game, browser_remember_map, browser_map_format, browser_population, browser_controller_button).
UPSTREAM_MENU_CASES = {
    'targeted_join': 'no browser_stop_join or directed search (port/linux/game/menu_functions.c:20973)',
    'rotation_during_join': 'no browser_remember_map/browser_map_format in port/linux/game/menu_functions.c',
    'mcc_listing_title': 'no browser_remember_map in port/linux/game/menu_functions.c',
    'legacy_glyph': 'no browser_map_format in port/linux/game/menu_functions.c',
    'local_join': 'no browser_local_game in port/linux/game/menu_functions.c',
    'totals': 'no browser_population in port/linux/game/menu_functions.c',
    'controller': 'no browser_controller_button in port/linux/game/menu_functions.c',
    'dividers': 'menu_lobby.c is not linked (tools/linux_build.py:94)',
    'bounds': 'menu_lobby.c is not linked (tools/linux_build.py:94)',
}


@pytest.mark.parametrize('case', UPSTREAM_MENU_CASES)
def test_upstream_menu_case(case):
    pytest.skip('upstream PC menus browser not linked: ' + UPSTREAM_MENU_CASES[case])


@pytest.mark.parametrize('case', CASES)
def test_case(case):
    status, output = run(build('lobby_browser', generated()), case)
    assert status == 0, output


@pytest.mark.parametrize('fault,case', [
    (('return strcmp(first->favourite_id, second->favourite_id);', 'return strcmp(first->name, second->name);'),
     'player_ties'),
    (('!match[length] || match[length] ==', '1 || match[length] =='), 'favourites'),
    (('return second->favourite - first->favourite;', 'return 0;'), 'pinned'),
    (('(choices->source == P2P_LOBBY_SOURCE_PLAYERS && game->dedicated)',
      '(choices->source == P2P_LOBBY_SOURCE_PLAYERS && !game->dedicated)'), 'source'),
    (('occupied >= game->maximum_player_count', 'occupied > game->maximum_player_count'),
     'empty_full'),
    (('state == P2P_LOBBY_MAP_MISSING))', 'state != P2P_LOBBY_MAP_INSTALLED))'), 'maps'),
    (('difference = second->dedicated - first->dedicated;', 'difference = 0;'), 'dedicated_first'),
    (('return reverse ? -difference : difference;', 'return difference;'), 'sort_each_way'),
    (('before_group != group ? before_group < group :', 'before_group != group ? before_group > group :'),
     'other_version'),
    (('return first->ping < 0 ? 1 : -1;', 'return first->ping < 0 ? -1 : 1;'), 'ping_order'),
    (('difference = first->ping - second->ping;', 'difference = second->ping - first->ping;'), 'ping_order'),
    (('*reverse = text && *text == \'-\';', '*reverse = 0;'), 'sort_text'),
    (('\treturn P2P_LOBBY_SORT_SERVERS;', '\treturn P2P_LOBBY_SORT_PING;'), 'sort_text'),
    (('"locked", "dedicated", "bots", "ping"', '"locked", "servers", "bots", "ping"'), 'sort_text'),
    (('return !HALO_PORT_NETWORK_VERSION_PLAYS(game->network_version, 0);',
      'return game->network_version != HALO_PORT_NETWORK_VERSION;'), 'older_in_range'),
])
def test_negative_control(fault, case):
    status, output = run(build('lobby_browser', generated(fault)), case)
    assert status == CHECK_FAILED, output
