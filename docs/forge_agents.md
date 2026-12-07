# Forge for agents

An AI agent can build, read back, save, reload and picture a Forge layout with no hands on the game. The game's DEV MODE `forge`
console commands do the work; `tools/forge_mcp.py` is an MCP server (stdio) that wraps them as tools. The server is a client of the
console only: it opens no listener.

This covers the commands, the tools, and layouts as files (export and import). A layout generator is not part of it.

## What the game needs

- The 64-bit Linux build (Forge is in it alone).
- DEV MODE on (`HALO_DEV_MODE=1`) and the telnet console on (`HALO_TELNET_CONSOLE=1`, port `HALO_TELNET_CONSOLE_PORT`, default 2323). The
  console listens on 127.0.0.1 only and takes one client: the MCP server holds it, so no other telnet may be open.
- For a picture: `HALO_SCREENSHOT_DIR=<folder>` (the folder `forge shot` writes to).
- The first `forge start` builds Forge's tags from the game's maps (minutes, about 1 GB under `<data root>/tag_pack`); the tool asks again
  until they are ready.

## Start a headless Forge session

On the machine that runs the game, from a run folder that holds `bin/` (the game and its `config.toml`) and
`data/` (maps linked, `tag_pack` and `tag_injector` from an earlier Forge run to save the build):

```sh
R=$HOME/forge-run
cd $R && SDL_VIDEODRIVER=offscreen SDL_AUDIODRIVER=dummy HALO_DATA_ROOT=$R/data HALO_SAVE_ROOT=$R/save \
  HALO_HIDDEN_WINDOW=1 HALO_FULLSCREEN=0 HALO_NO_VSYNC=1 HALO_NO_AUDIO=1 HALO_UPDATE_AUTO=false HALO_NET_ONLINE=false \
  HALO_MCC_USE=never HALO_ARENA_MENUS=1 HALO_MENUS=pc HALO_DEV_MODE=1 HALO_TELNET_CONSOLE=1 HALO_TELNET_CONSOLE_PORT=2323 \
  HALO_DISPLAY_MODE=windowed HALO_WINDOW_SIZE=1280x720 HALO_SCREENSHOT_DIR=$R/shots HALO_EXIT_AFTER=3600 \
  setsid nohup ./bin/halo > game.log 2>&1 < /dev/null &
```

`HALO_SAVE_ROOT` is never `/tmp`. `HALO_EXIT_AFTER` is the run's seconds. Saved maps land in `<data root>/custom_maps/<name>.map`.

## Connect to the console from another machine

The console is on the game machine's 127.0.0.1. Tunnel it:

```sh
ssh -N -L 2323:127.0.0.1:2323 <game machine>
```

A game running on the machine the MCP server runs on needs no tunnel.

## Register the MCP server

The server needs the `mcp` package (`tools/halo_mcp/requirements.txt`); the line builders and parsers in it need only the standard library.

```sh
# (your MCP client's add command; this one is Claude Code's)
claude mcp add forge -- python3 /path/to/tree/tools/forge_mcp.py --port 2323 \
  --ssh <game machine> --shots-dir <the run folder>/shots --fetch-dir ~/forge-shots
```

`--ssh` and `--shots-dir` say where the game saves frames (read through ssh); `--fetch-dir` makes a local copy of each picture. With the game on
the same machine, drop `--ssh`.

## Tools

| tool | does |
| --- | --- |
| `forge_status` | session on or off, mode, how many things are placed |
| `forge_start(map)` | a Forge session on a level, the Monitor flying (the game must be at its main menus); `map` is a leaf name (`bloodgulch`, `b30`), a tag path, `<file>@<family>`, or a Custom Edition map's file name (opens as `<file>@ce`) |
| `forge_place(tag, x, y, z, yaw)` | place a palette tag; returns its number `n` |
| `forge_move(n, x, y, z)`, `forge_delete(n)`, `forge_copy(n)` | edit a placed thing |
| `forge_list(kind, include_map_own)` | what is placed, as JSON (from `forge dump`: no cap) |
| `forge_where(which)` | where a thing stands as the game sees it (n, `last`, `all`, `ai`) |
| `forge_volume(kind, value, x, y, z)` | gravity, kill, damage, hurt, one-way, AI patrol, trigger, seal and no-Firefight-spawn volumes |
| `forge_objective_place(kind, x, y, z, yaw, number)`, `forge_objective_move/list/delete` | flag bases, oddball spawns, hills, race markers; `number` is a hill's number (0-31: the markers of one number make one hill) or a race marker's |
| `forge_spawn_place/move/list/delete` | player spawns of a team |
| `forge_save(name)`, `forge_maps`, `forge_load(name)`, `forge_clear` | save, list, reload and empty the layout |
| `forge_dump(include_map_own)` | the whole layout as JSON |
| `forge_export(name)` | what is placed, written to the game's `<data root>/forge_layouts/<name>.txt` (dump lines); returns the path and the items |
| `forge_import(name)` | an exported layout placed again in the session on (its own level only); returns what was placed and left out |
| `forge_camera(x, y, z, yaw, pitch)`, `forge_screenshot(name)` | fly the Monitor, take a picture |
| `forge_raw(line)` | any other `forge ...` console line (ai, route, ff, settings, snap, gametype, mode, face) |

Each tool returns the game's own result line and its parsed fields. A refused command is an error result with the game's words.

## What the palette can place

- Spawns: `spawn\player_red`, `spawn\player_blue`, `spawn\player_ffa` (`forge_spawn_place`).
- Objectives: `objective\ctf_flag_red`, `objective\ctf_flag_blue`, `objective\oddball_spawn`, `objective\koth_hill`, `objective\race_track`.
- Search and Destroy bomb sites and an assault objective are not in Forge's palette: `forge_objective_place("snd", ...)` answers with an error.
  A Search and Destroy layout built in Forge can place only what the palette has (flag bases, spawns, and the scenery and weapons around them).
- Teleporter nodes `teleporter\origin`, `teleporter\destination`, Firefight markers, AI spawns and routes, and volumes are placed with
  `forge_place`, `forge_raw` (`ff`, `ai`, `route`) and `forge_volume`. Events (`event\timer`, `event\score`, `event\interact`,
  `event\group`, `event\volume`) can be placed with `forge_place`, but their settings are Forge's Object Settings only: no tool sets them.
- Tag paths with spaces (`vehicles\c gun turret\c gun turret_mp`) are sent in double quotes, which the console takes as one word.

## Coordinates, units, yaw

- Positions are world units, as the level's own frame: x and y across the ground, z up. One world unit is 10 feet; a Spartan is about 0.7
  tall. A thing placed with x y z stands with its origin at that point: set z to the floor's height (a weapon or a block rests when its
  origin is about 0.08 above the floor). With no position, `forge_place` stands the thing 5 units ahead of the Monitor on the ground.
- Angles are degrees. Yaw 0 faces +x; positive yaw turns left (counter-clockwise seen from above). `forge_dump` reports yaw, pitch and roll
  in degrees.
- Team in a dump: 0 red, 1 blue, 2 free for all for spawns; for flag bases 0 red, 1 blue; for other markers the marker's own number.
- `forge_camera` pitch is -85 to 85 degrees; negative looks down. Pitch -85 at a height of 60 to 100 over the area gives a top-down picture.
- Numbers (`n`) are slots of the session: a deleted slot is not reused, and a reload numbers the things again. Compare layouts by content
  (kind, tag, position, angles, team), not by number.

## Layouts as files: export and import

`forge_export(name)` writes everything placed this session to `<data root>/forge_layouts/<name>.txt` on the game's machine: a first line
`# forge layout level=<the level's scenario path> count=<n>`, then one line per thing in the dump's own format
(`n=<n> kind=<kind> tag=<tag> x= y= z= yaw= pitch= roll= team= own=0 gametypes= scale=`). `forge_import(name)` reads that file and
places each thing again, where it stood, turned as it was, with its team (a hill keeps its number), its gametypes (`forge gametype`'s:
0 all, bit 0 CTF, 1 Slayer, 2 Oddball, 3 King, 4 Race) and its SCALE (0: as made). A line without the last two reads as all gametypes,
as made. The file is plain text: an agent or a person can write or edit
one, and any line `forge_dump` prints can go in it.

- A layout of another level is refused whole (`the layout is of <level>, this session is on <level>`).
- Volumes, AI spawns, AI routes, Firefight markers and events are left out: a volume's kind and strength, an AI's goal or an event's
  settings are not in the line. Place them again with `forge_volume` and `forge_raw`. Also not carried: a thing's RESPAWN time, ALWAYS
  SPAWN, LOCK IN PLACE, COLLISION, DEAL DAMAGE, a door's OPENS and its event (the saved map keeps them: use `forge_save` for those).
- A tag the level's palette does not have is counted as `not in the palette`; a line marked `own=1` (the base map's) is skipped.

Export and import do not replace `forge_save` / `forge_load`: a saved map is a playable map file; a layout is the list of placed things,
for a generator to write, a review to diff, or a session to start from.

## Use it from your own MCP client

`tools/forge_mcp.py` is a stdio MCP server (FastMCP, `mcp` package). Any MCP client that starts a stdio server can load it: give it the
command line under "Register the MCP server" (`python3 <tree>/tools/forge_mcp.py --port <console port> [--ssh <host> --shots-dir <dir>
--fetch-dir <dir>]`). Without an MCP client, the same tools are the methods of `forge_mcp.Forge` over `forge_mcp.Console` (plain
Python, standard library only), or the console lines themselves over telnet (below).

Tools, arguments and what they return (each returns JSON text: `ok`, the console line sent, the game's result line, the parsed fields;
a refusal is an error result with the game's words):

| tool | arguments | returns |
| --- | --- | --- |
| `forge_status` | none | `session`, `mode`, `placed`, `base_tags`, `network_version` |
| `forge_start` | `map` | the status once the Monitor flies |
| `forge_place` | `tag`, `x`, `y`, `z`, `yaw` (all but `tag` optional) | `n`, `tag`, `x`, `y`, `z` |
| `forge_move` / `forge_delete` / `forge_copy` | `n` (+ `x`, `y`, `z` for move) | `n` (+ the place) |
| `forge_list` | `kind` (any, spawn, objective, vehicle, weapon, scenery, ...), `include_map_own` | `count`, `items` |
| `forge_where` | `which` (n, last, all, ai) | `found`: place, height over the ground, distance, bearing, in sight |
| `forge_volume` | `kind` (gravity, kill, damage, hurt, oneway, patrol, trigger, seal, nospawn), `value`, `x`, `y`, `z` | `n`, `kind`, the place |
| `forge_objective_place` | `kind` (ctf_red, ctf_blue, oddball, hill, race), `x`, `y`, `z`, `yaw`, `number` | `n`, `tag`, the place |
| `forge_spawn_place` | `team` (red, blue, ffa), `x`, `y`, `z`, `yaw` | `n`, `tag`, the place |
| `forge_objective_move/list/delete`, `forge_spawn_move/list/delete` | as move / list / delete, for that kind only | as above |
| `forge_save` / `forge_load` / `forge_maps` | `name` / `name` / none | `name` / the status / `maps` |
| `forge_clear` | none | `cleared`, `left` |
| `forge_dump` | `include_map_own` | `count`, `items` (`n`, `kind`, `tag`, `x`, `y`, `z`, `yaw`, `pitch`, `roll`, `team`, `own`, `gametypes`, `scale`) |
| `forge_export` | `name` | `name`, `count`, `path`, `items` |
| `forge_import` | `name` | `placed`, `failed`, `not_in_palette`, `left_out`, `map_own` |
| `forge_camera` / `forge_screenshot` | `x`, `y`, `z`, `yaw`, `pitch` / `name` | the camera / the picture's path |
| `forge_raw` | `line` (a `forge ...` console line) | the game's answer and result lines |

An example session (run headless on a build machine, through the tool class; numbers from that run): two King hills of three markers each,
exported, cleared and imported again.

```text
forge_start("bloodgulch")                          -> session on, mode Monitor
forge_place("vehicles\\warthog\\mp_warthog", 40, -60, 1.2, 90)
forge_place("vehicles\\ghost\\ghost_mp", 44, -60, 1.2, 180)
forge_spawn_place("red", 45, -56, 1.2, 0); forge_spawn_place("blue", 55, -56, 1.2, 180)
forge_objective_place("ctf_red", 50, -50, 1.0, 0)
forge_objective_place("hill", 30, -70, 1.0, 0, 0)  ... three markers of hill 0, three of hill 1 (number=1)
forge_dump()                                       -> count 12, the hills' team values 0, 0, 0, 1, 1, 1
forge_export("proof_layout")                       -> "export proof_layout: 12 placed things to d:\forge_layouts\proof_layout.txt"
forge_clear()                                      -> "cleared 12 placed, 0 left"; forge_dump() -> count 0
forge_import("proof_layout")                       -> "import proof_layout: 12 placed, 0 could not be, 0 not in the palette, 0 left out ..."
forge_dump()                                       -> count 12, the same things as the first dump (forge_mcp.same_layout: True)
```

The file it wrote begins:

```text
# forge layout level=levels\test\bloodgulch\bloodgulch count=12
n=353 kind=vehicle tag=vehicles\warthog\warthog x=40.00 y=-60.00 z=1.20 yaw=90.0 pitch=0.0 roll=0.0 team=0 own=0
n=354 kind=vehicle tag=vehicles\ghost\ghost_mp x=44.00 y=-60.00 z=1.20 yaw=180.0 pitch=0.0 roll=0.0 team=0 own=0
```

## Worked example: six blocks, two spawns, dump, save, picture

With the game up and the tunnel open, an agent calls:

1. `forge_start("bloodgulch")` : status with `mode` Monitor.
2. `forge_camera(45, -60, 30, 90, -85)` : the Monitor above the pattern, looking down.
3. Six blocks in a row at z 1.2: `forge_place("scenery\\rocks\\boulder_crouch\\boulder_crouch", x, -60, 1.2, 0)` with x from 40 to 50 in steps of
   2 (the palette holds the level's own tags: a tag it does not have is refused with `the palette has no <tag>`).
4. `forge_spawn_place("red", 45, -56, 1.2, 0)` and `forge_spawn_place("blue", 55, -56, 1.2, 180)`.
5. `forge_dump()` : eight entries, each with number, kind, tag, x y z, yaw pitch roll, team.
6. `forge_save("layout_one")`, then `forge_maps()` lists it.
7. `forge_screenshot("layout_one")` : the frame's path (and a local copy with `--fetch-dir`).

To reload: `forge_clear()`, `forge_dump()` (empty), `forge_load("layout_one")`, `forge_dump(include_map_own=True)`. The reloaded
map holds the same eight things: the six blocks come back as placed things, and the two spawns come back as the map's own spawns
(`own` true). To check a reload, look for each thing of the first dump in the second (`forge_mcp.layout_contained`), ignoring `n` and `own`:
the base map's own loose weapons and grenades settle differently each load, so the two full dumps are not equal.

## The console commands

Each is a DEV MODE `forge` line (usage list: `port/linux/game/ae_dev_cmd_rules.c`). Edits are queued by the game and carried out in turn once
the Monitor flies; the tools wait for them with `forge ready`. Result lines start with `forge dev:` and are written to the console and
`debug.txt` (so also to the event stream in `dev/events-*.jsonl`).

- `forge save <name>` saves the session as a map (a-z, 0-9, `_`, up to 48). `forge load <name>` opens a saved map in a session (leaving the
  one that is up). `forge maps` lists saved maps (`forge maps:` lines).
- `forge dump [all]` writes `forge dump: n=<n> kind=<kind> tag=<tag> x= y= z= yaw= pitch= roll= team= own=<0|1> gametypes= scale=` for each placed thing and
  `forge dump: end count=<N>`. `all` adds the base map's own objects (`own=1`).
- `forge clear` deletes everything placed this session. The base map's own objects stay.
- `forge export <name>` writes what is placed to `d:\forge_layouts\<name>.txt` (the data folder's `forge_layouts`); `forge import <name>`
  places such a file's things again (`forge dev: export` / `forge dev: import` lines).
- `forge camera <x> <y> <z> [yaw [pitch]]` flies the Monitor; `forge shot` saves the next frame to `HALO_SCREENSHOT_DIR`.
- `forge place <tag> [x y z [yaw [team]]]`: `team` (0-32767) is a hill's or race marker's number or a teleporter's channel; a spawn's and a
  flag base's team come from their tags. `forge move <n> <x> <y> <z>`, `forge copy <n>`, `forge delete <n>`, `forge list`, `forge where ...`.
- `forge start <map>`: a leaf name is a campaign level's, else `levels\test\<map>\<map>` when `maps\<map>.map` is there, else
  `<map>@ce` when a Custom Edition folder has `<map>.map`. The game reads a map by its file's name and takes the scenario from the file,
  so a map whose scenario lies elsewhere opens too (the Custom Edition map `ascetic`, scenario `altis\levels\kmap\ascetic`, opens as
  `ascetic@ce`).

## Limits

- One console client at a time. A level's load keeps the console silent for a while: the client opens a new connection, and waits for the
  game to let the old one's slot go.
- `forge start` is refused while a game or session is on (`from the menus only`); `forge load` goes back to the menus itself.
- Forge runs in the 64-bit Linux build alone. Network Forge is not driven by these tools.
