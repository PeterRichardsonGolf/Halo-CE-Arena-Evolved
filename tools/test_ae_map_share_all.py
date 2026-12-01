"""Map sharing for every map but the game's own (0.2.3; port/linux/game/ae_map_share_all.c), in real games: a host and
a guest on one loopback network, each with its own data root, the guest without the host's maps.

Runs only when asked (two games of about a minute each case), on a machine with the game's maps:

    AE_SHARE_BUILD=$PWD/build/linux64 AE_SHARE_DATA=~/halo-data AE_SHARE_WORK=~/ae-share-work \
        python3 -m pytest -q tools/test_ae_map_share_all.py

AE_SHARE_DATA needs the stock maps (maps/), a community map in the Xbox's format (AE_SHARE_XBOX_MAP, by default
mods/NHE/maps/badcreek.map), and Custom Edition's testbox.map with bitmaps.map, sounds.map and loc.map (maps/ce).
AE_SHARE_WORK must not be under /tmp (the data roots and the downloads go there; it is emptied after each case).
Nothing here is committed with a map: the test copies the maps it finds.
"""
import hashlib
import os
import re
import shutil
import struct
import subprocess
import sys
import textwrap
from pathlib import Path

import pytest

BUILD = os.environ.get("AE_SHARE_BUILD")
DATA = os.environ.get("AE_SHARE_DATA")
WORK = os.environ.get("AE_SHARE_WORK")
HERE = Path(__file__).resolve().parent
HOST, GUEST, GUEST2, BOT = "127.0.0.200", "127.0.0.201", "127.0.0.202", "127.0.0.210"
PIECE = 0x40000
STOCK = ("beavercreek sidewinder damnation ratrace prisoner hangemhigh chillout carousel boardingaction bloodgulch "
         "wizard putput longest a10 ui").split()

pytestmark = pytest.mark.skipif(not (BUILD and DATA and WORK), reason="needs AE_SHARE_BUILD, AE_SHARE_DATA, AE_SHARE_WORK")


def share_hash(data):
    """map sharing's hash of a file (map_share_files.c): BLAKE2b-256 of a label, the size and the pieces' hashes"""
    pieces = b"".join(hashlib.blake2b(data[at:at + PIECE], digest_size=32).digest() for at in range(0, len(data), PIECE))
    return hashlib.blake2b(b"OpenCE map 1" + struct.pack("<I", len(data)) + pieces, digest_size=32).digest()


def xbox_map_named(source, name):
    """a copy of an Xbox map's bytes with its header's name changed (the game lists a map whose header's name is its
    file's)"""
    data = bytearray(Path(source).read_bytes())
    data[0x20:0x40] = name.encode().ljust(32, b"\0")
    return bytes(data)


def small_map(name, size=300000):
    """a small file with an Xbox map's header under a name: one the game lists (its header is a map's, of this
    file's own length) and never loads; a headless game sends a quarter megabyte a second, so the cases that only
    fetch use these. Each name's bytes are its own"""
    header = bytearray(xbox_source().read_bytes()[:2048])
    header[0x20:0x40] = name.encode().ljust(32, b"\0")
    header[8:12] = struct.pack("<I", size)
    header[0x10:0x14] = struct.pack("<I", 2048)
    header[0x14:0x18] = struct.pack("<I", 0x1000)
    body = hashlib.blake2b(name.encode(), digest_size=32).digest()
    return (bytes(header) + body * ((size - 2048) // 32 + 1))[:size]


def seconds_of(text, line):
    """the time of day (seconds) of the first log line that holds `line`"""
    found = next(row for row in text.splitlines() if line in row)
    hours, minutes, seconds = (int(part) for part in found.split()[1].split(":"))
    return hours * 3600 + minutes * 60 + seconds


def xbox_source():
    return Path(os.environ.get("AE_SHARE_XBOX_MAP") or Path(DATA).expanduser() / "mods/NHE/maps/badcreek.map")


def make_root(root, xbox=(), mod=(), ce=(), resources=True, raw=()):
    """a data root: the stock maps linked, and its own maps: xbox / mod {name: bytes} (mod: of the mod "sharemod"),
    ce {file name: bytes} in maps_ce, raw {relative path: bytes}"""
    data = Path(DATA).expanduser()
    (root / "maps").mkdir(parents=True)
    for name in STOCK:
        if (data / "maps" / f"{name}.map").exists():
            (root / "maps" / f"{name}.map").symlink_to(data / "maps" / f"{name}.map")
    for name, content in dict(xbox).items():
        (root / "maps" / f"{name}.map").write_bytes(content)
    for name, content in dict(mod).items():
        (root / "mods/sharemod/maps").mkdir(parents=True, exist_ok=True)
        (root / "mods/sharemod/maps" / f"{name}.map").write_bytes(content)
    if resources:
        (root / "maps/ce").mkdir()
        for name in ("bitmaps", "sounds", "loc"):
            (root / "maps/ce" / f"{name}.map").symlink_to(data / "maps/ce" / f"{name}.map")
    for name, content in dict(ce).items():
        (root / "maps_ce").mkdir(exist_ok=True)
        (root / "maps_ce" / name).write_bytes(content)
    for path, content in dict(raw).items():
        (root / path).parent.mkdir(parents=True, exist_ok=True)
        (root / path).write_bytes(content)
    return root


def game_env(root, address, peer, seconds, extra):
    env = {
        "SDL_AUDIO_DRIVER": "dummy", "HALO_ARENA_MENUS": "0", "SDL_GAMECONTROLLER_IGNORE_DEVICES": "all", "HALO_HIDDEN_WINDOW": "1",
        "HALO_NET_ONLINE": "false", "HALO_NET_ADDRESS": address, "HALO_NET_BROADCAST": peer,
        "HALO_UPDATE_AUTO": "false", "HALO_UPDATE_ANSWER": "no", "HALO_DATA_ROOT": str(root),
        "HALO_SAVE_ROOT": str(root / "save"), "HALO_EXIT_AFTER": str(seconds), "HALO_MCC_USE": "never",
    }
    env.update(extra)
    return env


INNER = textwrap.dedent("""
    import json, os, subprocess, sys, time
    plan = json.load(open(sys.argv[1]))
    subprocess.run(["ip", "link", "set", "lo", "up"], capture_output=True)
    for address in plan["addresses"]:
        subprocess.run(["ip", "addr", "add", address + "/8", "dev", "lo"], capture_output=True)
    running = []
    for game in plan["games"]:
        time.sleep(game["delay"])
        env = dict(os.environ)
        env.update(game["env"])
        log = open(game["log"], "wb")
        running.append(subprocess.Popen(game["command"], cwd=game["cwd"], env=env, stdout=log, stderr=log))
    deadline = time.time() + plan["seconds"] + 40
    for process in running:
        try:
            process.wait(timeout=max(1, deadline - time.time()))
        except subprocess.TimeoutExpired:
            process.kill()
""")


def run_pair(name, host_root, guest_root, host_env=None, guest_env=None, seconds=55, level="bloodgulch", start=600,
             join_delay=8, bot=None, guest=True, second=None):
    """the host (network_test host:<level>, started after `start` seconds) and the guest (network_test join) played
    together; (host debug.txt, guest debug.txt). bot: arguments of tools/system_link_bots.py run beside them"""
    import json
    work = Path(WORK).expanduser()
    assert "/tmp" not in str(work.resolve()).split(os.sep)[1:2], "AE_SHARE_WORK must not be under /tmp"
    binary = str(Path(BUILD).expanduser() / "halo")
    xvfb = ["xvfb-run", "-a", "-s", "-screen 0 1280x720x24"] if shutil.which("xvfb-run") else []
    games = [{"delay": 0, "cwd": str(host_root), "log": str(host_root / "halo.log"), "command": xvfb + [binary],
              "env": game_env(host_root, HOST, f"{GUEST},{GUEST2}" if second is not None else GUEST, seconds, {"HALO_NETWORK_TEST": f"host:{level}",
                                                                 "HALO_NETWORK_TEST_START": str(start),
                                                                 "HALO_NET_MAP_SHARE_UPLOAD": "65536",
                                                                 **(host_env or {})})}]
    if guest:
        games.append({"delay": join_delay, "cwd": str(guest_root), "log": str(guest_root / "halo.log"),
                      "command": xvfb + [binary],
                      "env": game_env(guest_root, GUEST, HOST, seconds - join_delay,
                                      {"HALO_NETWORK_TEST": "join", "HALO_MAP_SHARE_TEST": "all", **(guest_env or {})})})
    if second is not None:
        # (a second guest: (its data root, its environment), on an address of its own)
        games.append({"delay": 2, "cwd": str(second[0]), "log": str(second[0] / "halo.log"), "command": xvfb + [binary],
                      "env": game_env(second[0], GUEST2, HOST, seconds - join_delay - 2,
                                      {"HALO_NETWORK_TEST": "join", **second[1]})})
    if bot is not None:
        games.append({"delay": 0 if guest else join_delay, "cwd": str(work), "log": str(work / f"{name}-bot.log"),
                      "env": {}, "command": [sys.executable, str(HERE / "system_link_bots.py"), "--host", HOST,
                                             "--first-address", BOT, "--machines", "1",
                                             "--seconds", str(seconds - join_delay - 10), *bot]})
    plan = work / f"{name}-plan.json"
    inner = work / "inner.py"
    inner.write_text(INNER)
    plan.write_text(json.dumps({"addresses": [HOST, GUEST, GUEST2, BOT], "games": games, "seconds": seconds}))
    subprocess.run(["unshare", "-rnm", "--pid", "--fork", "--mount-proc", sys.executable, str(inner), str(plan)],
                   check=False, timeout=seconds + 120)
    texts = [(root / "debug.txt").read_text(errors="replace") if (root / "debug.txt").exists() else ""
             for root in (host_root, guest_root)]
    if os.environ.get("AE_SHARE_KEEP"):
        for root, text in zip(("host", "guest"), texts):
            (work / f"{name}-{root}-debug.txt").write_text(text)
    return texts


@pytest.fixture
def roots():
    work = Path(WORK).expanduser()
    work.mkdir(parents=True, exist_ok=True)
    for old in ("host", "guest", "guest2"):
        shutil.rmtree(work / old, ignore_errors=True)
    yield work / "host", work / "guest"
    if not os.environ.get("AE_SHARE_KEEP"):
        for old in ("host", "guest", "guest2"):
            shutil.rmtree(work / old, ignore_errors=True)


def share_lines(text):
    return "\n".join(line for line in text.splitlines() if "map sharing" in line)


def ce_map():
    """testbox as a host has it: by its own name (network version 29: a game names a Custom Edition map by its own
    name, its version the hash's first 32 bits; GET ALL's list still names it <name>_<hash>), and as a guest gets it"""
    data = (Path(DATA).expanduser() / "maps/ce/testbox.map").read_bytes()
    return "testbox.map", data


# (no question any more, the OpenCE way: the setting is the yes, on by default)
YES = {}


def test_played_xbox_map(roots):
    """(i) a guest without the game's community map gets it into maps_shared, and plays"""
    host, guest = roots
    content = xbox_map_named(xbox_source(), "sharecreek")
    make_root(host, xbox={"sharecreek": content})
    make_root(guest)
    host_text, guest_text = run_pair("played-xbox", host, guest, guest_env=YES, level="sharecreek", start=125,
                                     seconds=165)
    assert "runs this game: it gets this host's list" in host_text, share_lines(host_text)
    assert "sharecreek.map is in maps_shared now" in guest_text, share_lines(guest_text)
    assert (guest / "maps_shared/sharecreek.map").read_bytes() == content
    assert not list((guest / "maps_shared").glob("*.part")) and not list((guest / "maps_shared").glob("*_*.map"))
    # (never the stock maps folder)
    assert not (guest / "maps/sharecreek.map").exists()
    assert "map sharing: downloaded levels\\test\\sharecreek\\sharecreek" in guest_text, share_lines(guest_text)
    # (and plays: the game started, the guest's own player in it)
    assert "| local 1 camera" in guest_text.split("is in maps_shared now")[1]


def test_played_mod_map(roots):
    """(iii) a guest without the game's map, a map of the host's active mod, gets it"""
    host, guest = roots
    content = xbox_map_named(xbox_source(), "modcreek")
    make_root(host, mod={"modcreek": content})
    make_root(guest)
    host_text, guest_text = run_pair("played-mod", host, guest, host_env={"HALO_MOD": "sharemod"}, guest_env=YES,
                                     level="modcreek", start=600, seconds=140)
    assert (guest / "maps_shared/modcreek.map").exists(), share_lines(guest_text) + share_lines(host_text)
    assert (guest / "maps_shared/modcreek.map").read_bytes() == content


def test_played_ce_map(roots):
    """(ii) a guest without the game's Custom Edition map gets it into maps_ce, as before, after the same yes"""
    host, guest = roots
    name, content = ce_map()
    make_root(host, ce={name: content})
    make_root(guest)
    host_text, guest_text = run_pair("played-ce", host, guest, guest_env=YES, level=name[:-4] + "@ce", seconds=170)
    assert (guest / "maps_ce" / name).exists(), share_lines(guest_text) + share_lines(host_text)
    assert (guest / "maps_ce" / name).read_bytes() == content


def test_first_guest_waits_for_a_slow_list(roots):
    """a host's first guest after a restart waits for the host's list of maps (its hashing held 25 s here, past the
    lobby's 15 s for a machine without a player): it is kept until the list is ready, in the frame the hashing ends
    too, then asks for the game's map and gets it"""
    host, guest = roots
    name, content = ce_map()
    make_root(host, ce={name: content})
    make_root(guest)
    host_text, guest_text = run_pair("slow-list", host, guest, host_env={"HALO_MAP_SHARE_TEST": "hash-hold:25"},
                                     guest_env=YES, level=name[:-4] + "@ce", seconds=170)
    assert "the hashed list is held 25 s" in host_text, share_lines(host_text)
    assert "is kept without a player for it" in host_text, share_lines(host_text)
    assert "timed out (join-race" not in host_text and "refusing machine #" not in host_text, share_lines(host_text)
    assert (guest / "maps_ce" / name).exists(), share_lines(guest_text) + share_lines(host_text)
    assert (guest / "maps_ce" / name).read_bytes() == content


def test_played_folder_map(roots):
    """a guest without the game's community map, which the host keeps in a page folder of its maps folder (map folders,
    0.3.3: maps/<folder>/), gets it into maps_shared as any other"""
    host, guest = roots
    content = xbox_map_named(xbox_source(), "foldercreek")
    make_root(host, raw={"maps/Pack/foldercreek.map": content})
    make_root(guest)
    host_text, guest_text = run_pair("played-folder", host, guest, guest_env=YES, level="foldercreek", start=125,
                                     seconds=165)
    assert (guest / "maps_shared/foldercreek.map").exists(), share_lines(guest_text) + share_lines(host_text)
    assert (guest / "maps_shared/foldercreek.map").read_bytes() == content


def test_played_ce_folder_map(roots):
    """a guest without the game's Custom Edition map, which the host keeps in a page folder of maps_ce (as a player
    keeps Custom Edition's Gearbox maps in their own folder), gets it into maps_ce"""
    host, guest = roots
    name, content = ce_map()
    make_root(host, raw={f"maps_ce/Gearbox/{name}": content})
    make_root(guest)
    host_text, guest_text = run_pair("played-ce-folder", host, guest, guest_env=YES, level=name[:-4] + "@ce",
                                     seconds=170)
    assert (guest / "maps_ce" / name).exists(), share_lines(guest_text) + share_lines(host_text)
    assert (guest / "maps_ce" / name).read_bytes() == content


def three_maps():
    name, content = ce_map()
    return {"sharecreek": small_map("sharecreek")}, {"modcreek": small_map("modcreek")}, {name: content}


def test_get_all(roots):
    """GET ALL with 3 maps (a community map, a mod's, a Custom Edition map) in a lobby on a stock map; no stock map
    is listed or fetched"""
    host, guest = roots
    xbox, mod, ce = three_maps()
    make_root(host, xbox=xbox, mod=mod, ce=ce)
    make_root(guest)
    host_text, guest_text = run_pair("get-all", host, guest, host_env={"HALO_MOD": "sharemod"},
                                     guest_env={}, seconds=120)
    assert "this host lists 6 maps" in host_text, share_lines(host_text)  # (3 maps and the 3 resource maps)
    assert "the host lists 6 maps; this machine lacks 3 of them" in guest_text, share_lines(guest_text)
    assert (guest / "maps_shared/sharecreek.map").read_bytes() == xbox["sharecreek"], share_lines(guest_text)
    assert (guest / "maps_shared/modcreek.map").read_bytes() == mod["modcreek"]
    assert (guest / "maps_ce" / next(iter(ce))).read_bytes() == next(iter(ce.values()))
    assert "is done: 3 of 3 fetched" in guest_text, share_lines(guest_text)
    # (no question: nothing asked, no key; the host's maps came by themselves)
    assert "the player said yes" not in guest_text and "the player is asked" not in guest_text, share_lines(guest_text)
    for stock in STOCK:
        assert not (guest / "maps_shared" / f"{stock}.map").exists()


def test_downloads_off(roots):
    """DOWNLOAD MAPS off: nothing is asked of the host and nothing is written; the game's own map is not fetched"""
    host, guest = roots
    make_root(host, xbox={"sharecreek": xbox_map_named(xbox_source(), "sharecreek")})
    make_root(guest)
    host_text, guest_text = run_pair("downloads-off", host, guest, guest_env={"HALO_NET_MAP_DOWNLOAD": "false"},
                                     level="sharecreek", seconds=45)
    assert "asks for" not in share_lines(host_text), share_lines(host_text)
    assert not (guest / "maps_shared").exists() or not list((guest / "maps_shared").iterdir())
    assert not (guest / "maps_ce").exists() or not list((guest / "maps_ce").iterdir())
    assert "downloads are off for this host" in guest_text, share_lines(guest_text)


def test_internet_without_opt_in(roots):
    """a host that is not on the local network is not asked for maps (the guest's switch, turned off here)"""
    host, guest = roots
    xbox, mod, ce = three_maps()
    make_root(host, xbox=xbox)
    make_root(guest)
    host_text, guest_text = run_pair("internet-guest", host, guest, guest_env={"HALO_MAP_SHARE_TEST": "internet",
                                                "HALO_NET_MAP_DOWNLOAD_INTERNET": "false"},
                                     seconds=40)
    # (it knows the host runs this game, and keeps no list of it)
    assert "the host runs this game" in guest_text, share_lines(guest_text)
    assert "the host lists" not in guest_text, share_lines(guest_text)
    assert "asks for" not in share_lines(host_text)
    assert not (guest / "maps_shared").exists() or not list((guest / "maps_shared").iterdir())


def test_internet_host_without_opt_in(roots):
    """a host does not share with a guest that is not on the local network (the host's switch, off by default): it
    says so, sends no list, and answers no request; with the switch on it shares"""
    host, guest = roots
    xbox, mod, ce = three_maps()
    make_root(host, xbox=xbox)
    make_root(guest)
    # (network.map_share_internet is on by default since 0.7.8: the test turns it off)
    host_text, guest_text = run_pair("internet-host", host, guest, host_env={"HALO_MAP_SHARE_TEST": "internet",
                                                                           "HALO_NET_MAP_SHARE_INTERNET": "false"},
                                     guest_env={}, seconds=40)
    assert "not shared with (network.map_share, network.map_share_internet)" in host_text, share_lines(host_text)
    assert "was sent the list" not in host_text
    assert "does not share its maps with this machine" in guest_text, share_lines(guest_text)
    assert not (guest / "maps_shared").exists() or not list((guest / "maps_shared").iterdir())
    shutil.rmtree(guest)
    make_root(guest)
    host_text, guest_text = run_pair("internet-host-on", host, guest,
                                     host_env={"HALO_MAP_SHARE_TEST": "internet", "HALO_NET_MAP_SHARE_INTERNET": "true"},
                                     guest_env={}, seconds=50)
    assert (guest / "maps_shared/sharecreek.map").exists(), share_lines(guest_text) + share_lines(host_text)


def test_internet_with_opt_in(roots):
    host, guest = roots
    xbox, mod, ce = three_maps()
    make_root(host, xbox=xbox)
    make_root(guest)
    host_text, guest_text = run_pair("internet-on", host, guest,
                                     guest_env={"HALO_MAP_SHARE_TEST": "internet",
                                                "HALO_NET_MAP_DOWNLOAD_INTERNET": "true"},
                                     seconds=50)
    assert (guest / "maps_shared/sharecreek.map").exists(), share_lines(guest_text)


def test_over_the_total_cap(roots):
    """a map over what the guest takes from one host is refused before a byte is stored"""
    host, guest = roots
    make_root(host, xbox={"sharecreek": xbox_map_named(xbox_source(), "sharecreek")})
    make_root(guest)
    host_text, guest_text = run_pair("cap", host, guest, guest_env={**YES, "HALO_NET_MAP_DOWNLOAD_LIMIT": "5"},
                                     level="sharecreek", seconds=45)
    assert "over the 5 MB you take from one host" in guest_text, share_lines(guest_text)
    assert "asks for" not in share_lines(host_text)
    assert not (guest / "maps_shared").exists() or not list((guest / "maps_shared").iterdir())


def test_host_does_not_share(roots):
    """a host with sharing off says so: the guest asks for nothing and leaves"""
    host, guest = roots
    xbox, mod, ce = three_maps()
    make_root(host, xbox={"sharecreek": xbox_map_named(xbox_source(), "sharecreek")})
    make_root(guest)
    host_text, guest_text = run_pair("share-off", host, guest, host_env={"HALO_NET_MAP_SHARE": "false"},
                                     guest_env=YES, level="sharecreek", seconds=40)
    assert "not shared with" in host_text, share_lines(host_text)
    assert "The host does not share its maps" in guest_text, share_lines(guest_text)
    assert "asks for" not in share_lines(host_text)
    assert not (guest / "maps_shared").exists() or not list((guest / "maps_shared").iterdir())


@pytest.mark.parametrize("lie", ["lie-size", "lie-hash"])
def test_lying_list(roots, lie):
    """a host whose offer is not its list's (another size, another hash): refused before a byte is stored"""
    host, guest = roots
    xbox, mod, ce = three_maps()
    make_root(host, xbox=xbox)
    make_root(guest)
    host_text, guest_text = run_pair(lie, host, guest, host_env={"HALO_MAP_SHARE_TEST": lie},
                                     guest_env={}, seconds=45)
    assert "is not the map of its list (another size or hash)" in guest_text, share_lines(guest_text)
    assert not list((guest / "maps_shared").glob("*")), list((guest / "maps_shared").glob("*"))
    assert "0 of 1 fetched" in guest_text, share_lines(guest_text)


def test_lying_map_is_deleted(roots):
    """a host sends a file that is not the map its list named (the header is another map's): downloaded whole, it
    fails the check and is deleted; nothing is left under the map's name"""
    host, guest = roots
    make_root(host, xbox={"fakecreek": small_map("sharecreek")})
    make_root(guest)
    host_text, guest_text = run_pair("lie-map", host, guest, host_env={"HALO_MAP_SHARE_TEST": "lie-map"},
                                     guest_env={}, seconds=50)
    assert guest_text.count("map sharing: downloading fakecreek, 1 files") == 1, share_lines(guest_text)
    assert guest_text.count("removed d:\\maps_shared\\fakecreek_") == 1, share_lines(guest_text)
    assert "is done: 0 of 1 fetched, some could not be" in guest_text, share_lines(guest_text)
    assert not list((guest / "maps_shared").glob("*")), list((guest / "maps_shared").glob("*"))


def test_long_map_is_deleted(roots):
    """L3: a downloaded file far longer than its header says the map is (megabytes of anything after a small map's
    header) is not kept; an honest host does not list one"""
    host, guest = roots
    long_map = small_map("longcreek") + b"x" * 400000
    make_root(host, xbox={"longcreek": long_map})
    make_root(guest)
    honest, guest_text = run_pair("long-honest", host, guest, guest_env={}, seconds=30)
    assert "this host lists 0 maps" in honest, share_lines(honest)
    shutil.rmtree(guest)
    make_root(guest)
    host_text, guest_text = run_pair("long-map", host, guest, host_env={"HALO_MAP_SHARE_TEST": "lie-map"},
                                     guest_env={}, seconds=50)
    assert guest_text.count("removed d:\\maps_shared\\longcreek_") == 1, share_lines(guest_text)
    assert not list((guest / "maps_shared").glob("*")), list((guest / "maps_shared").glob("*"))


def test_many_maps_do_not_stall_the_played_map(roots):
    """M2: a host with more listed files than map sharing's catalogue of hashed files holds (16). One guest fetches
    them all, one after another, while another guest downloads the game's own map: both end with what they asked
    for. (A regression case: the rule itself, a file in use keeps its place, is proved with negative controls in
    tools/harness/tests/test_ae_map_share_kept.py; with the rule off these games still ended well, as map sharing
    hashes the game's own file again when it has lost its place)"""
    host, guest = roots
    second = guest.parent / "guest2"
    played = xbox_map_named(xbox_source(), "sharecreek")
    many = {f"extra{number:02d}": small_map(f"extra{number:02d}") for number in range(20)}
    make_root(host, xbox={"sharecreek": played, **many})
    make_root(guest)
    make_root(second, xbox={"sharecreek": played})
    host_text, guest_text = run_pair("many", host, guest, guest_env=YES, level="sharecreek", seconds=200,
                                     second=(second, {}))
    second_text = (second / "debug.txt").read_text(errors="replace")
    assert "this host lists 21 maps" in host_text, share_lines(host_text)
    assert "is done: 20 of 20 fetched" in second_text, share_lines(second_text)[-3000:]
    assert len(list((second / "maps_shared").glob("extra*.map"))) == 20
    assert (guest / "maps_shared/sharecreek.map").read_bytes() == played, share_lines(guest_text)[-3000:]
    assert "failed" not in share_lines(guest_text)


def test_never_overwrites(roots):
    """a file of the map's name in maps_shared is kept: the download is not put over it"""
    host, guest = roots
    xbox, mod, ce = three_maps()
    make_root(host, xbox=xbox)
    # (a file the game does not list as a map, so the guest still lacks the map)
    make_root(guest, raw={"maps_shared/sharecreek.map": b"mine"})
    host_text, guest_text = run_pair("overwrite", host, guest, guest_env={}, seconds=50)
    assert (guest / "maps_shared/sharecreek.map").read_bytes() == b"mine", share_lines(guest_text)


def test_stock_like_peer_on_ce_map(roots):
    """a machine without this game's mark (tools/system_link_bots.py) in a game on a Custom Edition map: it is sent no
    list, and the game goes on as before"""
    host, guest = roots
    name, content = ce_map()
    make_root(host, ce={name: content}, xbox={"sharecreek": xbox_map_named(xbox_source(), "sharecreek")})
    make_root(guest)
    host_text, _ = run_pair("stock-peer", host, guest, level=name[:-4] + "@ce", seconds=40, bot=[], guest=False)
    assert "runs this game" not in host_text, share_lines(host_text)
    assert "was sent the list" not in host_text
    marked, _ = run_pair("marked-peer", host, guest, level=name[:-4] + "@ce", seconds=40, bot=["--ae-silent"],
                         guest=False)
    assert "runs this game: it gets this host's list" in marked, share_lines(marked)


def test_game_starts_during_get_all(roots):
    """the game starts while the guest fetches the host's maps: the guest is not held out, it plays, and the map
    being fetched stops"""
    host, guest = roots
    xbox, mod, ce = three_maps()
    # (a slow upload, so that the fetch is still going when the game starts)
    make_root(host, xbox=xbox, mod=mod, ce=ce)
    make_root(guest)
    host_text, guest_text = run_pair("start-mid-way", host, guest,
                                     host_env={"HALO_MOD": "sharemod", "HALO_NET_MAP_SHARE_UPLOAD": "256"},
                                     guest_env={}, start=22, seconds=75)
    assert "getting all of the host's maps" in guest_text, share_lines(guest_text)
    assert "Getting the host's maps was stopped" in guest_text, share_lines(guest_text)
    # (the guest is in the game, its own player playing)
    assert "| local 1 camera" in guest_text.split("getting all of the host's maps")[1]


# ---------- layouts travel with maps (0.3.5; port/linux/game/ae_layout_share_rules.h)
#
# AE_SHARE_LAYOUT_MAP: a map with a layout file beside it (<its folder>/layouts/<map>.txt) whose layout removes placed
# scenery, e.g. the H2 Demakes' h2d_salicreek.map (its fusion coils): copied for the test, never committed.

def layout_map():
    path = os.environ.get("AE_SHARE_LAYOUT_MAP")
    if not path:
        pytest.skip("needs AE_SHARE_LAYOUT_MAP (a map with layouts/<map>.txt beside it)")
    path = Path(path).expanduser()
    return path.stem, path.read_bytes(), (path.parent / "layouts" / f"{path.stem}.txt").read_bytes()


def layout_lines(text):
    return "\n".join(line for line in text.splitlines() if "layout" in line)


def removed_objects(text):
    import re
    found = re.findall(r"layout: (\d+) scenery and other objects? removed", text)
    return int(found[-1]) if found else None


def layout_travels(roots, name_of_run, guest_env, kept):
    host, guest = roots
    name, content, layout = layout_map()
    make_root(host, raw={f"maps/Pack/{name}.map": content, f"maps/Pack/layouts/{name}.txt": layout})
    make_root(guest, raw={f"maps/Pack/{name}.map": content})
    host_text, guest_text = run_pair(name_of_run, host, guest, guest_env=guest_env, level=name, start=40, seconds=80)
    assert f"{name} ({len(layout)} bytes) goes to its guests" in host_text, share_lines(host_text)
    assert "was sent this host's layout for" in host_text, share_lines(host_text)
    assert f"{name} came ({len(layout)} bytes)" in guest_text, share_lines(guest_text)
    assert f"layout: the host's layout for {name} is used ({len(layout)} bytes; this machine's own file is not there)" \
        in guest_text, layout_lines(guest_text)
    assert "layout: the host's layout (" in guest_text, layout_lines(guest_text)
    host_removed = removed_objects(host_text)
    assert host_removed and removed_objects(guest_text) == host_removed, layout_lines(guest_text)
    assert (guest / f"maps/Pack/layouts/{name}.txt").exists() == kept


def test_layout_travels_to_a_guest_with_the_map(roots):
    """a guest that has the map but not its layout plays the host's layout (the scenery it removes is gone there
    too), and with DOWNLOAD MAPS on (the player's yes) keeps it beside the map"""
    layout_travels(roots, "layout-travels", None, True)


def test_layout_is_not_kept_with_downloads_off(roots):
    """the same with DOWNLOAD MAPS off: the layout is played from memory and nothing is written"""
    layout_travels(roots, "layout-travels-off", {"HALO_NET_MAP_DOWNLOAD": "false"}, False)


def test_layout_comes_with_a_downloaded_map(roots):
    """a guest without the map downloads it (yes), and the host's layout is kept beside it in maps_shared/layouts and
    applied"""
    host, guest = roots
    name, content, layout = layout_map()
    make_root(host, raw={f"maps/Pack/{name}.map": content, f"maps/Pack/layouts/{name}.txt": layout})
    make_root(guest)
    host_text, guest_text = run_pair("layout-download", host, guest, guest_env=YES, level=name, start=150, seconds=200)
    assert (guest / f"maps_shared/{name}.map").exists(), share_lines(guest_text)
    assert (guest / f"maps_shared/layouts/{name}.txt").read_bytes() == layout, layout_lines(guest_text)
    assert "the host's layout kept in" in guest_text, layout_lines(guest_text)
    assert removed_objects(guest_text) == removed_objects(host_text) and removed_objects(host_text), \
        layout_lines(guest_text)


def test_layout_of_a_guest_that_differs_is_kept(roots):
    """a guest's own layout that differs from the host's is never overwritten: the host's goes beside it as
    <map>.host.txt, and the host's is the one played"""
    host, guest = roots
    name, content, layout = layout_map()
    mine = layout.split(b"\n")[0] + b"\n# this guest's own\n"
    make_root(host, raw={f"maps/Pack/{name}.map": content, f"maps/Pack/layouts/{name}.txt": layout})
    make_root(guest, raw={f"maps_shared/layouts/{name}.txt": mine})
    host_text, guest_text = run_pair("layout-differs", host, guest, guest_env=YES, level=name, start=150, seconds=200)
    assert (guest / f"maps_shared/{name}.map").exists(), share_lines(guest_text)
    assert (guest / f"maps_shared/layouts/{name}.txt").read_bytes() == mine
    assert (guest / f"maps_shared/layouts/{name}.host.txt").read_bytes() == layout, layout_lines(guest_text)
    assert "this machine's own file differs" in guest_text, layout_lines(guest_text)
    assert removed_objects(guest_text) == removed_objects(host_text), layout_lines(guest_text)


def test_host_without_a_layout(roots):
    """a host without a layout for the map: its guest plays none, though it has a file of its own (left as it is)"""
    host, guest = roots
    name, content, layout = layout_map()
    make_root(host, raw={f"maps/Pack/{name}.map": content})
    make_root(guest, raw={f"maps/Pack/{name}.map": content, f"maps/Pack/layouts/{name}.txt": layout})
    host_text, guest_text = run_pair("layout-none", host, guest, level=name, start=40, seconds=80)
    assert f"this host has no layout for levels\\test\\{name}" in host_text, share_lines(host_text)
    assert "map sharing: the host has no layout for" in guest_text, share_lines(guest_text)
    assert f"layout: the host has no layout for {name}: none applied" in guest_text, layout_lines(guest_text)
    assert removed_objects(guest_text) is None, layout_lines(guest_text)
    assert (guest / f"maps/Pack/layouts/{name}.txt").read_bytes() == layout


def test_layout_of_a_map_named_for_its_hash(roots):
    """(0.9.4) a guest with another version of a Custom Edition map, that has the host's beside it named for its hash
    (<map>_<8 hex digits>.map, as GET MAPS keeps it), plays the host's layout made for that version (layouts/<map>.txt,
    its header the name without the hash): the game's level is the map's own name, its slot the one the guest finds. A
    host's "no layout for <map>_<hash>" is the slot of a GET MAPS request by the hashed name, not the game's"""
    host, guest = roots
    name, content = ce_map()
    stem = name[:-4]
    # (a layout that changes nothing, made for the host's version: its header is what is checked)
    prefix = share_hash(content)[:4].hex()
    layout = f"layout 1 {stem} {prefix}\n# map share suite: a layout for the host's version\n".encode()
    # (the guest's own version: one byte of the header's padding changed, so its hash is another)
    other = bytearray(content)
    other[0x300] ^= 0x01
    make_root(host, ce={name: content}, raw={f"maps_ce/layouts/{stem}.txt": layout})
    make_root(guest, ce={name: bytes(other), f"{stem}_{prefix}.map": content})
    host_text, guest_text = run_pair("layout-hashed-name", host, guest, guest_env={}, level=stem + "@ce", start=40,
                                     seconds=80)
    assert f"({len(layout)} bytes) goes to its guests" in host_text, share_lines(host_text)
    assert "none applied" not in guest_text, layout_lines(guest_text)
    assert f"layout: the host's layout for {stem} is used ({len(layout)} bytes; this machine's own file is not there)" \
        in guest_text, layout_lines(guest_text)
    assert "layout: the host's layout (" in guest_text, layout_lines(guest_text)
    assert (guest / "maps_ce" / name).read_bytes() == bytes(other)


if __name__ == "__main__":
    sys.exit(pytest.main(["-q", "-x", *sys.argv[1:], __file__]))

# ---------- 0.7.5: maps on join (B2, B3, M3; notes/plans/2026-11-02-075-gap-fixes.md)

def link_into(root, relative, source):
    """a file of the data folder linked into a root (a real map, never copied: the box's disk is small)"""
    (root / relative).parent.mkdir(parents=True, exist_ok=True)
    (root / relative).symlink_to(Path(source))


def test_ce_map_in_a_group_folder_is_sent_by_its_hashed_name(roots):
    """B3: a Custom Edition map the host keeps in one of AE's group folders (maps/ce/<group>/) is listed by its
    hashed name (<name>_<8 digits>), and the host finds it by that name when the guest asks for it (GET ALL)"""
    host, guest = roots
    name, _ = ce_map()
    make_root(host)
    link_into(host, f"maps/ce/AE Search and Destroy/{name}", Path(DATA).expanduser() / "maps/ce" / name)
    make_root(guest)
    host_text, guest_text = run_pair("ce-group-folder", host, guest, guest_env={}, seconds=120)
    assert "unavailable" not in host_text, share_lines(host_text)
    assert (guest / "maps_ce" / name).exists(), share_lines(guest_text) + share_lines(host_text)
    assert (guest / "maps_ce" / name).read_bytes() == (Path(DATA).expanduser() / "maps/ce" / name).read_bytes()


def disc_error_lines(text):
    return "\n".join(line for line in text.splitlines() if "damaged" in line.lower() or "problem with the disc" in line)


def test_guest_without_a_stock_pc_map_is_told_and_leaves(roots):
    """M3 + B2: the guest lacks one of Halo PC's own maps (deathisland), which the host plays: it is not asked for
    from the host and not sent (the host never offers a stock map); the guest reads what to do, leaves the game at once
    and never reaches the disc error"""
    host, guest = roots
    make_root(host)
    link_into(host, "maps/ce/deathisland.map", Path(DATA).expanduser() / "maps/ce/deathisland.map")
    make_root(guest)
    host_text, guest_text = run_pair("stock-pc", host, guest, guest_env={}, level="deathisland@ce", start=40,
                                     seconds=75)
    assert "asking the host for deathisland" not in guest_text, share_lines(guest_text)
    assert "asks for deathisland" not in host_text, share_lines(host_text)
    assert not (guest / "maps_ce/deathisland.map").exists() and not list((guest / "maps_ce").glob("deathisland*"))
    assert "map missing: Install this map yourself" in guest_text, guest_text[-3000:]
    assert "problem with the disc" not in guest_text and "damaged media" not in guest_text, disc_error_lines(guest_text)
    # (B2: it left at once: the failed check ended the join, the text above queued for the main menu)
    assert "network_game_client_game_settings_updated() failed" in guest_text
    assert "the game host went down" in guest_text, guest_text[-3000:]
    assert "waiting for game to start" not in guest_text.split("map missing: Install this map yourself")[1]

def pack_map_source():
    """a real pack map to play: the first of the data folder's maps_pe (never committed, linked into a root)"""
    return Path(DATA).expanduser() / "maps_pe" / "badcreek.map"


def test_pack_maps_come_with_get_all(roots):
    """M3: the host lists the maps of its map packs (maps_<pack>/): a guest that lacks one gets it into the same
    pack's folder, beside a loose community map and a Custom Edition map of the host's"""
    host, guest = roots
    xbox, _, ce = three_maps()
    make_root(host, xbox=xbox, ce=ce)
    (host / "maps_tstpack").mkdir()
    (host / "maps_tstpack/packcreek.map").write_bytes(small_map("packcreek"))
    # (a pack's menus, and a stock-named map of a pack: the menus never, the map yes)
    (host / "maps_tstpack/ui.map").write_bytes(small_map("ui"))
    (host / "maps_tstpack/bloodgulch.map").write_bytes(small_map("bloodgulch"))
    make_root(guest)
    host_text, guest_text = run_pair("pack-get-all", host, guest, guest_env={}, seconds=170)
    assert "packcreek@tstpack" in share_lines(host_text) or "lists" in share_lines(host_text)
    assert (guest / "maps_tstpack/packcreek.map").read_bytes() == (host / "maps_tstpack/packcreek.map").read_bytes(), \
        share_lines(guest_text) + share_lines(host_text)
    assert (guest / "maps_tstpack/bloodgulch.map").read_bytes() == (host / "maps_tstpack/bloodgulch.map").read_bytes()
    assert not (guest / "maps_tstpack/ui.map").exists()
    assert (guest / "maps_shared/sharecreek.map").read_bytes() == xbox["sharecreek"]
    assert (guest / "maps_ce" / next(iter(ce))).exists()
    # (no stock map is listed: the pack's menus stay, the Xbox's own bloodgulch is the guest's)
    assert "ui@tstpack" not in guest_text
    assert (guest / "maps/bloodgulch.map").is_symlink()


def test_played_pack_map(roots):
    """M3: the game is on a map of the host's map pack; a guest without the pack gets the map into the pack's folder
    and plays it"""
    host, guest = roots
    source = pack_map_source()
    if not source.exists():
        pytest.skip("needs a pack map (maps_pe/badcreek.map) in the data folder")
    make_root(host)
    link_into(host, "maps_pe/badcreek.map", source)
    # (and the map's layout, which travels with it)
    layout = source.parent / "layouts" / "badcreek.txt"
    if layout.exists():
        link_into(host, "maps_pe/layouts/badcreek.txt", layout)
    make_root(guest)
    host_text, guest_text = run_pair("played-pack", host, guest, guest_env={}, level="badcreek@pe", start=125,
                                     seconds=190)
    assert (guest / "maps_pe/badcreek.map").exists(), share_lines(guest_text) + share_lines(host_text)
    assert (guest / "maps_pe/badcreek.map").read_bytes() == source.read_bytes()
    assert "problem with the disc" not in guest_text
    assert "badcreek@pe is in" in guest_text, share_lines(guest_text)
    assert "| local 1 camera" in guest_text.split("badcreek@pe is in")[1], share_lines(guest_text)
    if layout.exists():
        assert "the host has no layout for badcreek" not in guest_text, share_lines(guest_text)
        assert "layout" in guest_text.split("badcreek@pe is in")[1]


def test_played_pack_map_of_another_version(roots):
    """rc6: the game is on a pack map the guest has in another version (another fingerprint): the guest gets the
    host's copy into maps_shared/<pack>/<version>/ and plays it; its own maps_<pack> file is left byte for byte"""
    host, guest = roots
    source = pack_map_source()
    if not source.exists():
        pytest.skip("needs a pack map (maps_pe/badcreek.map) in the data folder")
    make_root(host)
    link_into(host, "maps_pe/badcreek.map", source)
    # (the guest's own version: the same map, longer, so its fingerprint is another)
    own = source.read_bytes() + bytes(4096)
    make_root(guest, raw={"maps_pe/badcreek.map": own})
    host_text, guest_text = run_pair("pack-version", host, guest, guest_env={}, level="badcreek@pe", start=125,
                                     seconds=190)
    lines = share_lines(guest_text) + share_lines(host_text)
    assert (guest / "maps_pe/badcreek.map").read_bytes() == own, lines
    copies = sorted((guest / "maps_shared").glob("*/*/badcreek.map")) if (guest / "maps_shared").exists() else []
    assert len(copies) == 1 and copies[0].parent.parent.name.lower() == "pe", (copies, lines)
    assert copies[0].read_bytes() == source.read_bytes(), lines
    assert re.fullmatch(r"[0-9a-f]{8}", copies[0].parent.name), copies
    assert "the host's copy is fetched to" in guest_text and "this game plays the host's copy" in guest_text, lines
    assert re.search(r"badcreek@pe is [0-9a-f]{8} here, [0-9a-f]{8} on the host", guest_text), lines
    assert "problem with the disc" not in guest_text
    assert "| local 1 camera" in guest_text.split("this game plays the host's copy")[1], lines


def test_played_ce_map_in_a_group_folder(roots):
    """B3: the game is on a Custom Edition map the host keeps in a group folder (maps/ce/<group>/); the guest gets it"""
    host, guest = roots
    name, content = ce_map()
    make_root(host)
    link_into(host, f"maps/ce/AE Search and Destroy/{name}", Path(DATA).expanduser() / "maps/ce" / name)
    make_root(guest)
    host_text, guest_text = run_pair("played-ce-group", host, guest, guest_env={}, level=name[:-4] + "@ce", seconds=170)
    assert (guest / "maps_ce" / name).read_bytes() == content, share_lines(guest_text) + share_lines(host_text)


@pytest.mark.parametrize("naming", ["lobby-map", "lobby-name"])
def test_get_all_map_that_becomes_the_games(roots, naming):
    """B2: the host moves the lobby to the map GET ALL is fetching (named by its level's path, or by its plain name,
    the guest's download then the very one): the map is the game's now, the guest is held for it (not let into a game
    without it), and plays it once it is here"""
    host, guest = roots
    content = xbox_map_named(xbox_source(), "racecreek")
    make_root(host, xbox={"racecreek": content})
    make_root(guest)
    host_text, guest_text = run_pair("get-all-race-" + naming, host, guest,
                                     # (the lobby moves 6 s after the list is hashed, the host's upload held to 512
                                     # KB/s, the LAN's too (loopback is a LAN): GET ALL is still fetching the 22 MB
                                     # map; with a move 30 s in it was here first, in 14 s at the game connection's pace)
                                     host_env={"HALO_MAP_SHARE_TEST": naming + ":6:racecreek",
                                               "HALO_NET_MAP_SHARE_UPLOAD": "512",
                                               "HALO_NET_MAP_SHARE_LAN_UPLOAD": "512"},
                                     guest_env={}, level="bloodgulch", start=60, seconds=200)
    assert "the lobby is moved to racecreek" in host_text, share_lines(host_text)
    assert "which GET ALL was fetching, is the game's map now" in guest_text, share_lines(guest_text)
    assert (guest / "maps_shared/racecreek.map").read_bytes() == content, share_lines(guest_text)
    assert "problem with the disc" not in guest_text
    # (held until the map was here, then in the game with its own player)
    assert "racecreek.map is in maps_shared now" in guest_text, share_lines(guest_text)
    assert "| local 1 camera" in guest_text.split("racecreek.map is in maps_shared now")[1], share_lines(guest_text)


def test_loose_map_is_asked_for_without_custom_edition_memory(roots):
    """B2: a guest whose Custom Edition maps' memory could not be set up (some Macs: debug.map_share_test
    "no-tag-cache") still asks the host for a loose community map it lacks, and plays it"""
    host, guest = roots
    content = xbox_map_named(xbox_source(), "tagcreek")
    make_root(host, xbox={"tagcreek": content})
    make_root(guest)
    host_text, guest_text = run_pair("no-tag-cache", host, guest, guest_env={"HALO_MAP_SHARE_TEST": "no-tag-cache"},
                                     level="tagcreek", start=125, seconds=165)
    assert "asking the host for tagcreek" in guest_text, share_lines(guest_text)
    assert "tagcreek.map is in maps_shared now" in guest_text, share_lines(guest_text)
    assert (guest / "maps_shared/tagcreek.map").read_bytes() == content
    assert "problem with the disc" not in guest_text
    assert "| local 1 camera" in guest_text.split("tagcreek.map is in maps_shared now")[1], share_lines(guest_text)


def get_maps_env(maps):
    """a guest that never joins: AE's menus on (the lobby glue runs there), GET MAPS from the pair's host for `maps`
    ('+' between them) a few seconds into the main menu (debug.map_share_test "get-maps:<host>:<maps>")"""
    return {"HALO_NETWORK_TEST": "log", "HALO_ARENA_MENUS": "1", "HALO_MAP_SHARE_TEST": f"get-maps:{HOST}:{maps}"}


def test_get_maps_download_peer_mid_game(roots):
    """0.9.3 GET MAPS: a host in a game takes a machine that never joins as a download peer (debug.map_share_test
    "download-host": a dedicated server's own rule, server.map_download_peers): it fetches the one map it wants of the
    host's two, while a person who joins plays; the host's players are the joiner's alone"""
    host, guest = roots
    second = guest.parent / "guest2"
    xbox, mod, ce = three_maps()
    other = small_map("othercreek")
    make_root(host, xbox={**xbox, "othercreek": other})
    make_root(guest)
    make_root(second)
    host_text, guest_text = run_pair("get-maps", host, guest, host_env={"HALO_MAP_SHARE_TEST": "download-host"},
                                     guest_env=get_maps_env("sharecreek"), start=5, seconds=90, second=(second, {}))
    assert "is a download peer (1 of 2)" in host_text, share_lines(host_text)
    assert "takes this machine as a download peer" in guest_text, guest_text[-4000:]
    assert (guest / "maps_shared/sharecreek.map").read_bytes() == xbox["sharecreek"], share_lines(guest_text)
    # (only the map wanted: the host's other one is not fetched)
    assert not (guest / "maps_shared/othercreek.map").exists(), share_lines(guest_text)
    assert "map download: done: Got 1 map. Every playlist map is here." in guest_text, guest_text[-4000:]
    # (the joiner plays; the download peer never joins: one machine joined the game in progress)
    assert host_text.count("joins the game in progress") == 1, host_text[-6000:]
    assert "| local 1 camera" not in guest_text


def test_get_maps_old_server(roots):
    """0.9.3 GET MAPS: a server before 0.9.3 drops the hello (debug.map_share_test "download-silent"): the guest
    says it did not answer, fetches nothing and never joins"""
    host, guest = roots
    xbox, mod, ce = three_maps()
    make_root(host, xbox=xbox)
    make_root(guest)
    host_text, guest_text = run_pair("get-maps-old", host, guest, host_env={"HALO_MAP_SHARE_TEST": "download-silent"},
                                     guest_env=get_maps_env("sharecreek"), start=5, seconds=45)
    assert "map download: done: Test host did not answer. Try again later." in guest_text, guest_text[-4000:]
    assert not (guest / "maps_shared").exists() or not list((guest / "maps_shared").iterdir())
    assert "joins the game in progress" not in host_text

