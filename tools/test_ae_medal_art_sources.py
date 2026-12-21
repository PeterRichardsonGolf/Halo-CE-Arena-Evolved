"""The medal pictures a player without MCC sees (port/linux/game/ae_medal_pack.c): AE's own 31 (port/assets/medals, 80 by 80) and
Content Evolved's credited set (port/assets/ce_medals, 96 by 96), the second reached through the table in ae_medal_pack_rules.c.

Checks the sources against each other, with no game or MCC needed: every table entry names a medal of the game and a picture that is
shipped, no medal has both an own picture and a Content Evolved one, the credits stay with the files, and a broken table is caught
(each check is also run on a table made wrong, to show it fails)."""
import re
import struct
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
GAME = ROOT / "port" / "linux" / "game"
ASSETS = ROOT / "port" / "assets"


def game_keys():
    """the 118 medals' keys without 'medal_', from ae_medal_ids.h"""
    text = (GAME / "ae_medal_ids.h").read_text()
    return re.findall(r'^AE_MEDAL\(\w+, "medal_([^"]+)", \d+\)', text, re.M)


def table(text=None):
    """the (multiplayer key tail, campaign key) pairs of ae_medal_pack_rules.c's Content Evolved table"""
    text = text if text is not None else (GAME / "ae_medal_pack_rules.c").read_text()
    body = text[text.index("ce_art_pairs[][2] = {"):]
    body = body[:body.index("};")]
    return re.findall(r'\{ "([a-z0-9_]+)", "([a-z0-9_]+)" \}', body)


def size_of(path):
    return struct.unpack(">II", path.read_bytes()[16:24])


def own_names():
    """AE's own pictures: the 80 by 80 ones of port/assets/medals (the folder also holds copies of Content Evolved's)"""
    return sorted(p.stem for p in (ASSETS / "medals").glob("*.png") if size_of(p) == (80, 80))


def ce_names():
    return sorted(p.stem for p in (ASSETS / "ce_medals").glob("*.png") if size_of(p) == (96, 96))


def problems(pairs, keys, own, ce):
    """what is wrong with a table: [] when it is sound"""
    found = []
    for tail, campaign in pairs:
        if tail not in keys:
            found.append(f"{tail}: not a medal of the game")
        if campaign not in ce:
            found.append(f"{campaign}: no picture shipped in port/assets/ce_medals")
        if tail in own or ("three_sixty" if tail == "360" else tail) in own:
            found.append(f"{tail}: has an own picture and a Content Evolved one")
    tails = [tail for tail, _ in pairs]
    if len(set(tails)) != len(tails):
        found.append("a medal is in the table twice")
    return found


def test_counts():
    keys, own, ce, pairs = game_keys(), own_names(), ce_names(), table()
    assert len(keys) == 118
    assert len(own) == 31
    assert len(ce) == 38
    assert len(pairs) == 35
    # the pictures a player without MCC sees: 35 of Content Evolved's + 31 of AE's own = 66 of 118 (52 stay names)
    assert len(pairs) + len(own) == 66 and len(keys) - 66 == 52


def test_table_is_sound():
    assert problems(table(), game_keys(), own_names(), ce_names()) == []


def test_own_pictures_are_medals_of_the_game():
    keys = ["three_sixty" if key == "360" else key for key in game_keys()]
    assert [name for name in own_names() if name not in keys] == []


def test_a_broken_table_is_caught():
    keys, own, ce, pairs = game_keys(), own_names(), ce_names(), table()
    assert problems(pairs + [("not_a_medal", "double_kill")], keys, own, ce)
    assert problems(pairs + [("flag_captured", "no_such_picture")], keys, own, ce)
    assert problems(pairs + [("perfect", "perfection")], keys, own, ce)
    assert problems(pairs + [pairs[0]], keys, own, ce)
    mutated = table((GAME / "ae_medal_pack_rules.c").read_text().replace('{ "headshot", "headshot" },', '{ "headshot", "headshoot" },'))
    assert problems(mutated, keys, own, ce)


def test_credits_stay_with_the_files():
    credits = (ASSETS / "credits.txt").read_text()
    assert "halo.bungie.org/misc/halo3_hiresmedals" in credits
    notice = (ASSETS / "medals" / "NOTICE.md").read_text()
    assert "halo.bungie.org/misc/halo3_hiresmedals" in notice and "Watanoge" in notice
    assert (ASSETS / "ce_medals" / "NOTICE.md").is_file()
