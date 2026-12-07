#!/usr/bin/env python3
"""Forge for agents: a running game's Forge session as an MCP server (stdio).

    python3 tools/forge_mcp.py [--host 127.0.0.1] [--port 2323] [--shots-dir <folder>] [--ssh <host>] [--fetch-dir <folder>]

The server is a client of the game's DEV MODE console (telnet, debug.telnet_console, 127.0.0.1 only: a game on another machine is
used over an ssh tunnel, see docs/forge_agents.md). Each tool sends `forge ...` console lines and returns the game's own result
line with its fields parsed. A refused command is an error result carrying the game's words. The game's console takes one client:
close any other telnet to it first.

Edits (place, move, delete, copy, volume, camera, save, clear, dump) are queued by the game and carried out one at a time once the
Monitor flies; each tool sends the edit and then asks `forge ready` until the queue is empty, so its result is the edit's own.

The mcp package is needed to serve (tools/halo_mcp/requirements.txt); the line builders and parsers need only the standard library.

Units: positions are the game's world units (1 world unit = 10 feet; x east, y north, z up, in the level's own frame), angles in degrees
(yaw 0 along +x, positive turning to the left, counter-clockwise from above)."""
import argparse
import glob
import json
import math
import os
import re
import shlex
import socket
import subprocess
import sys
import time

# the game's telnet console keeps 127 characters of a line and drops a longer one whole
LINE = 120
READY_WAIT = 60.0
START_WAIT = 600.0

SPAWN_TAGS = {"red": "spawn\\player_red", "blue": "spawn\\player_blue", "ffa": "spawn\\player_ffa"}
OBJECTIVE_TAGS = {
    "ctf_red": "objective\\ctf_flag_red",
    "ctf_blue": "objective\\ctf_flag_blue",
    "oddball": "objective\\oddball_spawn",
    "hill": "objective\\koth_hill",
    "race": "objective\\race_track",
}
VOLUME_KINDS = ("gravity", "kill", "damage", "hurt", "oneway", "patrol", "trigger", "seal", "nospawn")
# (the kinds with no value: the game makes them at the Monitor's feet only)
VOLUME_NO_VALUE = ("kill", "oneway", "trigger", "seal", "nospawn")
LIST_KINDS = ("any", "spawn", "objective", "teleporter", "firefight", "ai", "route", "volume", "event", "vehicle", "weapon", "equipment",
              "scenery", "biped", "object")


class ForgeError(Exception):
    """a refused command or a session that is not up: the text is the game's words or the reason"""


# ---------- line builders (pure)

def number(value, name="value"):
    """a number as the console reads it: finite, at most three decimals"""
    try:
        value = float(value)
    except (TypeError, ValueError):
        raise ForgeError(f"{name} is not a number: {value!r}")
    if not math.isfinite(value):
        raise ForgeError(f"{name} is not finite")
    text = f"{value:.3f}".rstrip("0").rstrip(".")
    return "0" if text in ("", "-0") else text


def whole(value, name="n", low=0, high=4095):
    try:
        value = int(value)
    except (TypeError, ValueError):
        raise ForgeError(f"{name} is not a whole number: {value!r}")
    if not low <= value <= high:
        raise ForgeError(f"{name} must be {low} to {high}")
    return str(value)


def tag_path(tag):
    """a palette tag path: letters, digits, _ . - spaces and \\ (a / is taken as \\); one with spaces (the palette has them:
    vehicles\\c gun turret\\c gun turret_mp) goes to the console in double quotes, which group its words"""
    tag = str(tag).strip().replace("/", "\\")
    if not re.fullmatch(r"[A-Za-z0-9_.\-\\ ]+", tag) or "  " in tag or len(tag) > 90:
        raise ForgeError(f"not a tag path: {tag!r}")
    return f'"{tag}"' if " " in tag else tag


def map_name(name):
    """a saved map's name as Forge's save box makes one: a-z, 0-9 and _, 1 to 48"""
    if not re.fullmatch(r"[a-z0-9_]{1,48}", str(name)):
        raise ForgeError(f"a map name is a-z 0-9 _ , 1 to 48 characters: {name!r}")
    return str(name)


def level_name(name):
    """a level for forge start: a leaf name or a path, letters digits _ - \\ @ ."""
    if not re.fullmatch(r"[A-Za-z0-9_.\-\\@]{1,90}", str(name)):
        raise ForgeError(f"not a level name: {name!r}")
    return str(name)


def line_place(tag, x=None, y=None, z=None, yaw=None, team=None):
    """forge place: the tag at x y z, turned by yaw; team (0-32767) is a hill's or a race marker's number or a teleporter's channel,
    and needs x y z (the yaw 0 when none is given)"""
    line = "forge place " + tag_path(tag)
    if x is None and y is None and z is None:
        if yaw is not None or team is not None:
            raise ForgeError("a yaw or a team needs x y z")
        return line
    if x is None or y is None or z is None:
        raise ForgeError("x, y and z come together")
    line += f" {number(x, 'x')} {number(y, 'y')} {number(z, 'z')}"
    if yaw is not None or team is not None:
        line += " " + number(yaw if yaw is not None else 0, "yaw")
    if team is not None:
        line += " " + str(whole(team, "team", 0, 32767))
    return line


def line_export(name):
    return "forge export " + map_name(name)


def line_import(name):
    return "forge import " + map_name(name)


def line_move(n, x, y, z):
    return f"forge move {whole(n)} {number(x, 'x')} {number(y, 'y')} {number(z, 'z')}"


def line_delete(n):
    return f"forge delete {whole(n)}"


def line_copy(n):
    return f"forge copy {whole(n)}"


def line_where(which):
    which = str(which)
    if which not in ("last", "all", "ai"):
        whole(which)
    return f"forge where {which}"


def line_volume(kind, value=None, x=None, y=None, z=None):
    if kind not in VOLUME_KINDS:
        raise ForgeError("volume kind is one of " + ", ".join(VOLUME_KINDS))
    line = f"forge volume {kind}"
    if x is None and y is None and z is None:
        return line + (f" {whole(value, 'value', 0, 1000)}" if value is not None else "")
    if kind in VOLUME_NO_VALUE:
        raise ForgeError(f"a {kind} volume has no value, and the game places one at the Monitor's feet only: fly the Monitor there with forge_camera")
    if x is None or y is None or z is None or value is None:
        raise ForgeError("a volume at a point needs value, x, y and z")
    return line + f" {whole(value, 'value', 0, 1000)} {number(x, 'x')} {number(y, 'y')} {number(z, 'z')}"


def line_camera(x, y, z, yaw=None, pitch=None):
    line = f"forge camera {number(x, 'x')} {number(y, 'y')} {number(z, 'z')}"
    if yaw is None and pitch is not None:
        raise ForgeError("a pitch needs a yaw")
    if yaw is not None:
        line += " " + number(yaw, "yaw")
    if pitch is not None:
        pitch = float(pitch)
        if not -85.0 <= pitch <= 85.0:
            raise ForgeError("pitch is -85 to 85 degrees (negative looks down)")
        line += " " + number(pitch, "pitch")
    return line


def spawn_tag(team):
    team = str(team).lower()
    if team not in SPAWN_TAGS:
        raise ForgeError("a spawn's team is red, blue or ffa")
    return SPAWN_TAGS[team]


def objective_tag(kind):
    kind = str(kind).lower()
    if kind in ("snd", "bomb", "assault", "snd_site", "plant"):
        raise ForgeError("Forge's palette has no Search and Destroy bomb site or assault objective: its objectives are "
                         + ", ".join(OBJECTIVE_TAGS))
    if kind not in OBJECTIVE_TAGS:
        raise ForgeError("an objective is one of " + ", ".join(OBJECTIVE_TAGS))
    return OBJECTIVE_TAGS[kind]


def raw_line(line):
    """a console line for forge_raw: one line, `forge ...` (the word forge may be left off), at most LINE characters"""
    line = str(line).strip()
    if re.search(r"[\r\n\x00-\x08\x0b-\x1f]", line):
        raise ForgeError("one line only")
    if not line.lower().startswith("forge "):
        line = "forge " + line
    if len(line) > LINE:
        raise ForgeError(f"a console line is {LINE} characters at most")
    return line


# ---------- parsers (pure)

DUMP = re.compile(r"^forge dump: n=(\d+) kind=(\S+) tag=(.*) x=(\S+) y=(\S+) z=(\S+) yaw=(\S+) pitch=(\S+) roll=(\S+) team=(-?\d+) own=([01])"
                  r"(?: gametypes=(\d+) scale=(\S+))?$")
DUMP_END = re.compile(r"^forge dump: end count=(\d+)$")


def parse_dump(lines):
    """the dump's lines as {"count": N, "items": [...]}; ForgeError when the end line is missing or the count differs (a line lost)"""
    items, count = {}, None
    for line in lines:
        line = line.strip()
        match = DUMP.match(line)
        if match:
            g = match.groups()
            items[int(g[0])] = {"n": int(g[0]), "kind": g[1], "tag": g[2], "x": float(g[3]), "y": float(g[4]), "z": float(g[5]),
                                "yaw": float(g[6]), "pitch": float(g[7]), "roll": float(g[8]), "team": int(g[9]), "own": g[10] == "1",
                                "gametypes": int(g[11] or 0), "scale": float(g[12] or 0)}
            continue
        match = DUMP_END.match(line)
        if match:
            count = int(match.group(1))
    if count is None:
        raise ForgeError("the dump has no end line")
    if count != len(items):
        raise ForgeError(f"the dump lost lines: {len(items)} of {count} came")
    return {"count": count, "items": [items[key] for key in sorted(items)]}


def layout_key(item):
    """what makes a thing the same thing in two dumps (its number is not: a reload numbers again)"""
    return (item["kind"], item["tag"].lower(), round(item["x"], 2), round(item["y"], 2), round(item["z"], 2), round(item["yaw"], 1),
            round(item["pitch"], 1), round(item["roll"], 1), item["team"], item.get("gametypes", 0), round(item.get("scale", 0), 2))


def same_layout(a, b):
    """True when two dumps hold the same things (numbers aside)"""
    return sorted(map(layout_key, a["items"])) == sorted(map(layout_key, b["items"]))


def layout_contained(small, big):
    """True when every thing of one dump is in the other (numbers and the own flag aside): a saved map's markers come back as the map's own
    objects, so a layout placed before a save is found whole in the full dump after the load"""
    from collections import Counter
    return not (Counter(map(layout_key, small["items"])) - Counter(map(layout_key, big["items"])))


STATUS = re.compile(r"^forge: session (on|off), mode (\w+), (\d+) placed, base map (\d+) tags, network version (-?\d+)")


def parse_status(line):
    match = STATUS.match(line.strip())
    if not match:
        return {"text": line}
    return {"session": match.group(1) == "on", "mode": match.group(2), "placed": int(match.group(3)), "base_tags": int(match.group(4)),
            "network_version": int(match.group(5)), "text": line}


MAPS = re.compile(r"^forge maps: file=(\S+) base=(\S+) level=(\S+) objects=(-?\d+) readable=(\d) downloaded=(\d) name=(.*)$")


def parse_maps(lines):
    maps = []
    for line in lines:
        match = MAPS.match(line.strip())
        if match:
            g = match.groups()
            maps.append({"file": g[0], "base": None if g[1] == "-" else g[1], "level": None if g[2] == "-" else g[2], "objects": int(g[3]),
                         "readable": g[4] == "1", "downloaded": g[5] == "1", "name": g[6]})
    return maps


WHERE_LOOSE = re.compile(r"^forge dev: where (.*?): at (\S+) (\S+) (\S+), (rests|hovers) (\S+) above the ground")


def parse_where(lines):
    found = []
    for line in lines:
        match = WHERE_LOOSE.match(line.strip())
        if not match:
            continue
        g = match.groups()
        entry = {"what": g[0], "x": float(g[1]), "y": float(g[2]), "z": float(g[3]), "rests": g[4] == "rests", "above_ground": float(g[5])}
        tail = re.search(r", (\S+) from you, bearing (\S+) degrees, (in view|out of view|walled off)$", line.strip())
        if tail:
            entry.update(distance=float(tail.group(1)), bearing=float(tail.group(2)), sight=tail.group(3))
        found.append(entry)
    return found


def edit_result(kind, lines):
    """what an edit's "forge dev:" lines say: (ok, text, fields). kind: place, copy, move, delete, volume, save, clear, camera, any"""
    said = [line.strip() for line in lines if line.strip().startswith("forge dev:")]
    if not said:
        return False, "the game said nothing about it", {}
    text = said[-1]
    body = text[len("forge dev: "):]
    fields = {}
    if kind in ("place", "copy"):
        match = re.match(r"^(placed|copied) (.*?)(?: #(\d+))? as #(-?\d+)(?: at (\S+) (\S+) (\S+))?$", body)
        if match and int(match.group(4)) >= 0:
            fields = {"n": int(match.group(4)), "tag": match.group(2) if match.group(1) == "placed" else None}
            if match.group(5):
                fields.update(x=float(match.group(5)), y=float(match.group(6)), z=float(match.group(7)))
            return True, text, fields
        return False, text, {}
    if kind == "move":
        match = re.match(r"^moved #(\d+) to (\S+) (\S+) (\S+)$", body)
        if match:
            return True, text, {"n": int(match.group(1)), "x": float(match.group(2)), "y": float(match.group(3)), "z": float(match.group(4))}
        return False, text, {}
    if kind == "delete":
        match = re.match(r"^deleted #(\d+), (\d+) placed now$", body)
        if match:
            return True, text, {"n": int(match.group(1)), "placed_now": int(match.group(2))}
        return False, text, {}
    if kind == "volume":
        match = re.match(r"^volume (\S+) as #(\d+) at (\S+) (\S+) (\S+),", body)
        if match:
            return True, text, {"kind": match.group(1), "n": int(match.group(2)), "x": float(match.group(3)), "y": float(match.group(4)),
                                "z": float(match.group(5))}
        return False, text, {}
    if kind == "save":
        match = re.match(r"^save (\S+): saved$", body)
        return bool(match), text, {"name": match.group(1)} if match else {}
    if kind == "clear":
        match = re.match(r"^cleared (\d+) placed, (\d+) left$", body)
        if match:
            return True, text, {"cleared": int(match.group(1)), "left": int(match.group(2))}
        return False, text, {}
    if kind == "export":
        match = re.match(r"^export (\S+): (\d+) placed things to (.+)$", body)
        if match:
            return True, text, {"name": match.group(1), "count": int(match.group(2)), "path": match.group(3)}
        return False, text, {}
    if kind == "import":
        # (a game before rc11 says no "unreadable": 0)
        match = re.match(r"^import (\S+): (\d+) placed, (\d+) could not be, (\d+) not in the palette, (\d+) left out .*, (\d+) the map's own"
                         r"(?:, (\d+) unreadable)?$", body)
        if match:
            g = match.groups()
            return True, text, {"name": g[0], "placed": int(g[1]), "failed": int(g[2]), "not_in_palette": int(g[3]),
                                "left_out": int(g[4]), "map_own": int(g[5]), "unreadable": int(g[6] or 0)}
        return False, text, {}
    if kind == "camera":
        match = re.match(r"^camera at (\S+) (\S+) (\S+), yaw (\S+) pitch (\S+) degrees$", body)
        if match:
            g = match.groups()
            return True, text, {"x": float(g[0]), "y": float(g[1]), "z": float(g[2]), "yaw": float(g[3]), "pitch": float(g[4])}
        return False, text, {}
    return True, text, {}


def is_result_line(line):
    return line.startswith(("forge dev:", "forge dump:", "forge maps:", "forge load:"))


def is_answer_line(line, sent=""):
    """the console's answer to a line: `error: ...` for a refusal, else a line of its own that begins `forge` and is not a result line"""
    line = line.strip()
    if not line or line == sent.strip():
        return False
    if line.startswith("error:"):
        return True
    return line.startswith("forge") and not line.startswith(("forge dev:", "forge dump:", "forge maps:"))


def clean_echo(line, typed):
    """the console writes the half-typed input after a line it prints (the end of a line may carry the start of a line just sent): cut off
    a tail that is the start of one of the lines sent (at least 6 characters of it)"""
    for sent in typed:
        for size in range(min(len(sent), len(line)), 5, -1):
            if line.endswith(sent[:size]) and len(line) > size:
                return line[:-size].rstrip()
    return line


# ---------- the console

class Console:
    """the game's telnet console, one line out and its lines back"""

    def __init__(self, host="127.0.0.1", port=2323, connect=socket.create_connection):
        self.host, self.port, self.connect = host, port, connect
        self.sock = None
        self.pending = ""
        self.carry = []
        self.typed = []

    def open(self):
        if self.sock:
            return
        try:
            self.sock = self.connect((self.host, self.port), timeout=5)
        except OSError as error:
            raise ForgeError(f"no console at {self.host}:{self.port} ({error}): is the game up with HALO_TELNET_CONSOLE=1 and DEV MODE?")
        self.sock.settimeout(0.1)
        self.pending = ""

    def close(self):
        if self.sock:
            try:
                self.sock.close()
            except OSError:
                pass
        self.sock = None

    def _read(self, wait):
        """the complete lines that came within wait seconds (a line is ended by a newline; a partial one stays)"""
        lines, end = [], time.time() + wait
        while True:
            try:
                data = self.sock.recv(65536)
            except (socket.timeout, BlockingIOError):
                data = None
            except OSError:
                self.close()
                raise ForgeError("the console closed")
            if data == b"":
                self.close()
                raise ForgeError("the console closed (another client took it, or the game ended)")
            if data:
                self.pending += "".join(chr(b) if 32 <= b < 127 or b in (10, 13) else "" for b in data)
                if "maximum number of clients" in self.pending:
                    self.close()
                    raise ForgeError("the console's one client slot is taken by another telnet")
                parts = self.pending.replace("\r", "\n").split("\n")
                self.pending = parts.pop()
                lines += [clean_echo(p.strip(), self.typed) for p in parts if p.strip()]
                continue
            if time.time() >= end:
                return lines

    def send(self, line):
        """sends a line; the lines that were waiting before it (results of earlier edits), which the caller keeps"""
        self.open()
        if len(line) > LINE:
            raise ForgeError(f"a console line is {LINE} characters at most")
        stale, self.carry = self.carry + self._read(0.02), []
        self.typed = (self.typed + [line])[-4:]
        try:
            self.sock.sendall(line.encode("ascii") + b"\r\n")
        except OSError:
            self.close()
            raise ForgeError("the console closed")
        return stale

    def command(self, line, timeout=10.0):
        """sends the line, waits for the game's answer: (answer text, ok, every line that came with it). ok is False for `error: ...`"""
        collected, end = self.send(line), time.time() + timeout
        while time.time() < end:
            batch = self._read(0.2)
            for at, got in enumerate(batch):
                collected.append(got)
                if is_answer_line(got, line):
                    self.carry = batch[at + 1:]
                    text = got[len("error:"):].strip() if got.startswith("error:") else got
                    return text, not got.startswith("error:"), collected
        raise ForgeError(f"no answer to {line!r} in {timeout:.0f} s (the game may be loading)")

    def take(self, wait):
        """the lines that came since the last command (and are not yet taken), waiting wait seconds for more"""
        lines, self.carry = self.carry + self._read(wait), []
        return lines

    def ready(self, wait=READY_WAIT):
        """polls `forge ready` until the game says ready; the result lines that came meanwhile. ForgeError when it does not"""
        results, end, last = [], time.time() + wait, ""
        while time.time() < end:
            # (a level loading holds the console, and a connection that stops answering is opened again: a poll that gets no answer in
            # 15 s is sent on a new connection)
            # (the game lets the old connection's slot go only once it reads again: a new connection refused for the slot waits and
            # tries again)
            try:
                text, ok, lines = self.command("forge ready", timeout=15.0)
            except ForgeError as error:
                if "no answer" not in str(error) and "slot is taken" not in str(error):
                    raise
                self.close()
                last = str(error)
                if "slot is taken" in str(error):
                    time.sleep(2.0)
                continue
            results += [l for l in lines if is_result_line(l)]
            if ok and text.startswith("forge: ready"):
                return results
            if not ok and "no session" in text:
                raise ForgeError(text)
            last = text
            time.sleep(0.2)
        raise ForgeError(f"forge did not get ready in {wait:.0f} s (last: {last})")

    def edit(self, line, wait=READY_WAIT):
        """an edit: sent, then waited for until the game's queue is empty; (ack text, the edit's result lines)"""
        text, ok, lines = self.command(line)
        if not ok:
            raise ForgeError(text)
        results = [l for l in lines if is_result_line(l)]
        results += self.ready(wait)
        results += [l for l in self.take(0.3) if is_result_line(l)]
        return text, results


# ---------- the tools (each returns a dict)

class Forge:
    def __init__(self, console, shots_dir="", ssh_host="", fetch_dir=""):
        self.console, self.shots_dir, self.ssh_host, self.fetch_dir = console, shots_dir, ssh_host, fetch_dir

    def _edit(self, line, kind):
        ack, results = self.console.edit(line)
        ok, text, fields = edit_result(kind, results)
        if not ok:
            raise ForgeError(text)
        return {"ok": True, "line": line, "result": text, **fields}

    def status(self):
        text, ok, _ = self.console.command("forge status")
        if not ok:
            raise ForgeError(text)
        return {"ok": True, **parse_status(text)}

    def start(self, level, wait=START_WAIT):
        """a session on a level, the Monitor flying: the first start builds Forge's tags (minutes), asked again here until up"""
        end = time.time() + wait
        line = "forge start " + level_name(level)
        while True:
            text, ok, _ = self.console.command(line, timeout=30)
            if ok:
                break
            if "being built" in text or "ask again" in text:
                if time.time() > end:
                    raise ForgeError("Forge's tags were still being built: " + text)
                time.sleep(2)
                continue
            raise ForgeError(text)
        self.console.ready(max(30.0, end - time.time()))
        self.console.command("forge mode monitor")
        self.console.ready(max(30.0, end - time.time()))
        return {**self.status(), "started": text}

    def place(self, tag, x=None, y=None, z=None, yaw=None):
        return self._edit(line_place(tag, x, y, z, yaw), "place")

    def move(self, n, x, y, z):
        return self._edit(line_move(n, x, y, z), "move")

    def delete(self, n):
        return self._edit(line_delete(n), "delete")

    def copy(self, n):
        return self._edit(line_copy(n), "copy")

    def dump(self, include_map_own=False):
        line = "forge dump all" if include_map_own else "forge dump"
        for _ in range(3):
            ack, results = self.console.edit(line)
            try:
                return {"ok": True, **parse_dump(results)}
            except ForgeError as error:
                last = error
        raise last

    def list(self, kind="any", include_map_own=False):
        if kind not in LIST_KINDS:
            raise ForgeError("kind is one of " + ", ".join(LIST_KINDS))
        dump = self.dump(include_map_own)
        items = [i for i in dump["items"] if kind == "any" or i["kind"] == kind]
        return {"ok": True, "count": len(items), "items": items}

    def where(self, which):
        ack, results = self.console.edit(line_where(which))
        found = parse_where(results)
        if not found:
            raise ForgeError(results[-1] if results else "the game said nothing about it")
        return {"ok": True, "found": found}

    def volume(self, kind, value=None, x=None, y=None, z=None):
        return self._edit(line_volume(kind, value, x, y, z), "volume")

    def _kind_check(self, n, kind):
        for item in self.dump(True)["items"]:
            if item["n"] == int(n):
                if item["kind"] != kind:
                    raise ForgeError(f"#{n} is a {item['kind']}, not a {kind}")
                return
        raise ForgeError(f"#{n} is not placed")

    def spawn_place(self, team, x, y, z, yaw=0.0):
        return self._edit(line_place(spawn_tag(team), x, y, z, yaw), "place")

    def spawn_move(self, n, x, y, z):
        self._kind_check(n, "spawn")
        return self._edit(line_move(n, x, y, z), "move")

    def spawn_delete(self, n):
        self._kind_check(n, "spawn")
        return self._edit(line_delete(n), "delete")

    def objective_place(self, kind, x, y, z, yaw=0.0, number=None):
        """an objective marker; number is a hill's (King: markers of one number make one hill, their hull) or a race marker's
        number, 0 when none is given"""
        return self._edit(line_place(objective_tag(kind), x, y, z, yaw, number), "place")

    def objective_move(self, n, x, y, z):
        self._kind_check(n, "objective")
        return self._edit(line_move(n, x, y, z), "move")

    def objective_delete(self, n):
        self._kind_check(n, "objective")
        return self._edit(line_delete(n), "delete")

    def save(self, name):
        return self._edit("forge save " + map_name(name), "save")

    def load(self, name, wait=START_WAIT):
        text, ok, _ = self.console.command("forge load " + map_name(name))
        if not ok:
            raise ForgeError(text)
        time.sleep(1.0)
        self.console.ready(wait)
        self.console.command("forge mode monitor")
        self.console.ready(wait)
        return {**self.status(), "load": text}

    def maps(self):
        text, ok, lines = self.console.command("forge maps")
        if not ok:
            raise ForgeError(text)
        lines += self.console.take(0.3)
        return {"ok": True, "maps": parse_maps(lines), "text": text}

    def clear(self):
        return self._edit("forge clear", "clear")

    def export(self, name):
        """what is placed written as dump lines to the game's d:\\forge_layouts\\<name>.txt (its data folder's forge_layouts);
        returns the file's path on the game's machine and the layout's items as forge_dump gives them"""
        result = self._edit(line_export(name), "export")
        return {**result, "items": self.dump()["items"]}

    def import_layout(self, name):
        """an exported layout's things placed again in the session on (its level's only): counts of what was placed and left out"""
        return self._edit(line_import(name), "import")

    def camera(self, x, y, z, yaw=None, pitch=None):
        return self._edit(line_camera(x, y, z, yaw, pitch), "camera")

    def screenshot(self, name=""):
        """a frame of what the game shows now, saved on the game's machine to its screenshot folder (--shots-dir, the game's
        HALO_SCREENSHOT_DIR); with --ssh the file is read from that host, with --fetch-dir a copy is made here. Returns the path"""
        # (a name is a plain file name in the fetch folder: no folder, no path out of it)
        if name and (not re.fullmatch(r"[A-Za-z0-9_.-]{1,64}", name) or name in (".", "..")):
            raise ForgeError("a screenshot name is letters, digits, '_', '-' and '.' (at most 64), no folder: " + repr(name))
        if not self.shots_dir:
            raise ForgeError("no screenshot folder: start the server with --shots-dir <the game's HALO_SCREENSHOT_DIR>")
        before = self._shots()
        text, ok, _ = self.console.command("forge shot")
        if not ok:
            raise ForgeError(text)
        end, new = time.time() + 20, None
        while time.time() < end and not new:
            time.sleep(0.5)
            now = self._shots()
            fresh = [path for path in now if path not in before or now[path] != before.get(path)]
            new = max(fresh, key=lambda path: now[path]) if fresh else None
        if not new:
            raise ForgeError("no frame appeared in " + self.shots_dir)
        time.sleep(0.5)
        result = {"ok": True, "path": new, "on": self.ssh_host or "this machine"}
        if self.fetch_dir:
            os.makedirs(self.fetch_dir, exist_ok=True)
            local = os.path.join(self.fetch_dir, (name + os.path.splitext(new)[1]) if name else os.path.basename(new))
            # (a link in the fetch folder is not followed out of it)
            if os.path.islink(local):
                raise ForgeError("the fetch folder's " + os.path.basename(local) + " is a link: not written through")
            if self.ssh_host:
                with open(local, "wb") as handle:
                    subprocess.run(["ssh", self.ssh_host, "cat " + shlex.quote(new)], stdout=handle, check=True, timeout=60)
            else:
                subprocess.run(["cp", new, local], check=True)
            result["local"] = local
        return result

    def _shots(self):
        """{path: mtime} of the frames in the screenshot folder"""
        if self.ssh_host:
            command = "cd " + shlex.quote(self.shots_dir) + " 2>/dev/null && stat -c '%n %Y' frame* 2>/dev/null"
            out = subprocess.run(["ssh", self.ssh_host, command], capture_output=True, text=True, timeout=30)
            shots = {}
            for row in out.stdout.splitlines():
                name, _, mtime = row.rpartition(" ")
                if name and mtime.isdigit():
                    shots[self.shots_dir.rstrip("/") + "/" + name] = int(mtime)
            return shots
        return {path: os.path.getmtime(path) for path in glob.glob(os.path.join(self.shots_dir, "frame*"))}

    def raw(self, line):
        line = raw_line(line)
        text, ok, lines = self.console.command(line)
        extra = [l for l in lines if is_result_line(l)]
        extra += [l for l in self.console.take(0.5) if is_result_line(l)]
        if not ok:
            raise ForgeError(text)
        return {"ok": True, "line": line, "answer": text, "lines": extra}


# ---------- the server

def serve(args):
    from mcp.server.fastmcp import FastMCP

    forge = Forge(Console(args.host, args.port), args.shots_dir, args.ssh, args.fetch_dir)
    mcp = FastMCP("forge-for-agents")

    def run(function, *arguments):
        try:
            return json.dumps(function(*arguments), indent=1)
        except ForgeError as error:
            raise ValueError(str(error))

    @mcp.tool()
    def forge_status() -> str:
        """The Forge session's state: session on or off, mode (Monitor or Spartan), how many things are placed, the base map's tag count."""
        return run(forge.status)

    @mcp.tool()
    def forge_start(map: str) -> str:
        """Starts a Forge session on a level (a leaf name such as bloodgulch, or b30) and flies the Monitor. Needs the game at its main
        menus. The first start builds Forge's tags from the game's maps (minutes). Returns the status."""
        return run(forge.start, map)

    @mcp.tool()
    def forge_place(tag: str, x: float | None = None, y: float | None = None, z: float | None = None, yaw: float | None = None) -> str:
        """Places a palette tag (a tag path such as vehicles\\warthog\\warthog, or spawn\\player_red) at x y z (world units, z up; the thing
        stands at that height: use the level's floor height) and yaw (degrees, 0 along +x, positive turns left). With no position it is
        placed 5 units ahead of the Monitor. Returns its number (n) for move, copy and delete."""
        return run(forge.place, tag, x, y, z, yaw)

    @mcp.tool()
    def forge_move(n: int, x: float, y: float, z: float) -> str:
        """Moves placed thing number n (from forge_place or forge_list) to x y z. Its angles stay."""
        return run(forge.move, n, x, y, z)

    @mcp.tool()
    def forge_delete(n: int) -> str:
        """Deletes placed thing number n."""
        return run(forge.delete, n)

    @mcp.tool()
    def forge_copy(n: int) -> str:
        """Copies placed thing number n: the copy stands 3 units east and 0.3 up; returns its number."""
        return run(forge.copy, n)

    @mcp.tool()
    def forge_list(kind: str = "any", include_map_own: bool = False) -> str:
        """What is placed, as JSON (number, kind, tag, x y z, yaw pitch roll in degrees, team). kind filters: any, spawn, objective,
        teleporter, firefight, ai, route, volume, vehicle, weapon, equipment, scenery, biped, object. include_map_own adds the base map's
        own objects."""
        return run(forge.list, kind, include_map_own)

    @mcp.tool()
    def forge_where(which: str) -> str:
        """Where something stands as the game sees it: which is a number, last (the one placed last), all, or ai. Gives its position,
        whether it rests on the ground or hovers, its distance and bearing from the Monitor and whether it is in view."""
        return run(forge.where, which)

    @mcp.tool()
    def forge_volume(kind: str, value: int | None = None, x: float | None = None, y: float | None = None, z: float | None = None) -> str:
        """Places a volume: kind gravity (value = hundredths of the world's gravity), damage or hurt (value = damage percent), patrol
        (an AI PATROL room, value = its pursuit range), at x y z (the feet) or at the Monitor's feet; kill, oneway, trigger (a TRIGGER
        volume, numbered for a TRIGGER VOLUME event), seal (a wall to players) and nospawn (NO FIREFIGHT SPAWNS) have no value and are
        made at the Monitor's feet only (fly it there with forge_camera)."""
        return run(forge.volume, kind, value, x, y, z)

    @mcp.tool()
    def forge_objective_place(kind: str, x: float, y: float, z: float, yaw: float = 0.0, number: int | None = None) -> str:
        """Places an objective marker: ctf_red or ctf_blue (a flag base), oddball (ball spawn), hill (a king of the hill marker), race (a
        race checkpoint). number is the hill's number (0-31: the markers of one number make one hill, the area they enclose) or the race
        marker's number; 0 when none is given. Search and Destroy bomb sites are not in Forge's palette: asking for one is an error."""
        return run(forge.objective_place, kind, x, y, z, yaw, number)

    @mcp.tool()
    def forge_objective_move(n: int, x: float, y: float, z: float) -> str:
        """Moves objective number n (an error when n is not an objective)."""
        return run(forge.objective_move, n, x, y, z)

    @mcp.tool()
    def forge_objective_list() -> str:
        """The placed objectives (flags, hills, ball spawns, race markers) as JSON."""
        return run(forge.list, "objective", False)

    @mcp.tool()
    def forge_objective_delete(n: int) -> str:
        """Deletes objective number n (an error when n is not an objective)."""
        return run(forge.objective_delete, n)

    @mcp.tool()
    def forge_spawn_place(team: str, x: float, y: float, z: float, yaw: float = 0.0) -> str:
        """Places a player spawn point for a team (red, blue or ffa) at x y z facing yaw degrees (0 along +x, positive turns left)."""
        return run(forge.spawn_place, team, x, y, z, yaw)

    @mcp.tool()
    def forge_spawn_move(n: int, x: float, y: float, z: float) -> str:
        """Moves spawn number n (an error when n is not a spawn)."""
        return run(forge.spawn_move, n, x, y, z)

    @mcp.tool()
    def forge_spawn_list() -> str:
        """The placed player spawns as JSON, with team (0 red, 1 blue, 2 ffa) and yaw."""
        return run(forge.list, "spawn", False)

    @mcp.tool()
    def forge_spawn_delete(n: int) -> str:
        """Deletes spawn number n (an error when n is not a spawn)."""
        return run(forge.spawn_delete, n)

    @mcp.tool()
    def forge_save(name: str) -> str:
        """Saves the layout as a map named name (a-z 0-9 _, up to 48), as Forge's SAVE MAP does. It then shows in MY MAPS and forge_maps."""
        return run(forge.save, name)

    @mcp.tool()
    def forge_maps() -> str:
        """The saved Forge maps: file, base map, level, object count, whether readable."""
        return run(forge.maps)

    @mcp.tool()
    def forge_load(name: str) -> str:
        """Opens a saved map in a Forge session (leaving the session or game that is up first). Returns the status once the Monitor flies."""
        return run(forge.load, name)

    @mcp.tool()
    def forge_clear() -> str:
        """Deletes everything placed this session (the base map's own objects stay)."""
        return run(forge.clear)

    @mcp.tool()
    def forge_export(name: str) -> str:
        """Writes everything placed this session to a layout file in the game's data folder (forge_layouts/<name>.txt, name a-z 0-9 _):
        a "# forge layout level=<level> count=<n>" line, then one forge_dump line per thing. Returns the file's path on the game's
        machine and the layout's items (as forge_dump gives them)."""
        return run(forge.export, name)

    @mcp.tool()
    def forge_import(name: str) -> str:
        """Places the things of an exported layout (forge_export) again in the session on, at their places and angles, with their teams
        (a hill's number). A layout of another level is refused; volumes, AI spawns, AI routes and Firefight markers are not carried
        (their settings are not in the file). Returns how many were placed and left out."""
        return run(forge.import_layout, name)

    @mcp.tool()
    def forge_dump(include_map_own: bool = False) -> str:
        """The whole layout read back as JSON: one entry per placed thing with number, kind, tag, x y z, yaw pitch roll (degrees), team and
        own (1 = the base map's own object). Numbers are not kept across a save and load: compare layouts by content."""
        return run(forge.dump, include_map_own)

    @mcp.tool()
    def forge_camera(x: float, y: float, z: float, yaw: float | None = None, pitch: float | None = None) -> str:
        """Flies the Monitor (the view forge_screenshot takes) to x y z and turns it to yaw and pitch degrees; pitch -85 looks nearly
        straight down, for a top-down picture."""
        return run(forge.camera, x, y, z, yaw, pitch)

    @mcp.tool()
    def forge_screenshot(name: str = "") -> str:
        """Saves a frame of the Monitor's view and returns its path (on the game's machine; a copy here when the server has --fetch-dir).
        Needs --shots-dir, the folder the game saves frames to."""
        return run(forge.screenshot, name)

    @mcp.tool()
    def forge_raw(line: str) -> str:
        """Sends one `forge ...` console line (the word forge may be left off) and returns the game's answer and result lines. For commands
        without a tool: ai, route, ff, settings, testspawn, snap, gametype, mode, face, kill."""
        return run(forge.raw, line)

    mcp.run()


def main(argv=None):
    parser = argparse.ArgumentParser(description=__doc__.split("\n\n")[0])
    parser.add_argument("--host", default="127.0.0.1", help="the console's host (an ssh tunnel's local end for a game elsewhere)")
    parser.add_argument("--port", type=int, default=2323)
    parser.add_argument("--shots-dir", default="", help="the folder the game saves frames to (its HALO_SCREENSHOT_DIR), on the game's machine")
    parser.add_argument("--ssh", default="", help="the host the game and its frames are on (read through ssh)")
    parser.add_argument("--fetch-dir", default="", help="a folder here that forge_screenshot copies each frame into")
    serve(parser.parse_args(argv))


if __name__ == "__main__":
    main()
