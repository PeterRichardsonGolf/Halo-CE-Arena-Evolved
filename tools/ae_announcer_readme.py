"""port/assets/announcers/README.txt: the pack guide, with its key table generated from port/linux/game/ae_announcer.c's line tables and
ae_announcer_rules.c's spoken medals, so it cannot drift (tools/test_ae_announcer_readme.py checks the committed file against this).
Run `python3 tools/ae_announcer_readme.py --write` to rewrite the file."""
import re
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
GAME = ROOT / "port/linux/game"
README = ROOT / "port/assets/announcers/README.txt"


def table(source, name):
    """the quoted names of a `static char const *const <name>...[] = { ... };` table, in order, once each"""
    start = source.index("static char const *const %s" % name)
    body = source[start:source.index("};", start)]
    body = re.sub(r"/\*.*?\*/", "", body)
    names = []
    for found in re.findall(r'"([a-z0-9_]+)"', body.split("=", 1)[1]):
        if found not in names:
            names.append(found)
    return names


def keys():
    source = (GAME / "ae_announcer.c").read_text(encoding="utf-8")
    rules = (GAME / "ae_announcer_rules.c").read_text(encoding="utf-8")
    spoken = table(rules.replace("spoken_medals[]", "spoken_medals[]"), "spoken_medals")
    events = table(source, "sound_lines")
    for name in table(source, "bomb_lines"):
        if name not in events:
            events.append(name)
    for name in table(source, "extra_lines"):
        if name not in events:
            events.append(name)
    return spoken, events


def render():
    spoken, events = keys()
    out = []
    out.append("""ANNOUNCER PACKS

An announcer pack is a folder of WAV files. It gives Arena Evolved's medals and game events a voice of your own. Nothing is
needed beyond the files: no game change, no list to edit.

LAYOUT
  <data folder>/announcers/<pack>/<key>.wav
  <pack> is a folder name of letters, digits, - and _ (for example my_pack). Put one folder per pack under announcers/ next to the
  game's maps folder. Every build also copies this folder, so a pack placed here is found.

FORMAT
  16-bit WAV, one or two channels. Anything else is skipped and that line keeps the game's own.

MORE THAN ONE TAKE
  <key>.wav is the line. <key>.1.wav, <key>.2.wav ... are takes that share the line evenly with it. <key>.x1.wav, <key>.x2.wav ...
  are further takes of the same line.

HOW TO PICK IT
  SETTINGS > AUDIO > ANNOUNCER lists each folder under announcers/. Pick the pack there (it is saved as "pack:<pack>" in
  game.announcer). The environment variable HALO_ANNOUNCER_PACK names a pack too and wins over the setting.

A MISSING KEY
  A pack need not have every key. A medal or event with no file keeps the map's own line, so a pack can be as small as one file.

KEYS: MEDALS (the medals that are spoken aloud; file names as shown)""")
    out.extend("  " + name + ".wav" for name in spoken)
    out.append("")
    out.append("KEYS: GAME EVENTS (each says the line named; the modes, flag, hill, bomb and clock events)")
    out.extend("  " + name + ".wav" for name in events)
    out.append("")
    return "\n".join(out)


def main():
    text = render()
    if "--write" in sys.argv:
        README.write_text(text, encoding="utf-8")
    else:
        sys.stdout.write(text)


if __name__ == "__main__":
    main()
