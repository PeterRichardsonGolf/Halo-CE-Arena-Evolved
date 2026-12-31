<h1 align="center">
  <picture>
    <source media="(prefers-color-scheme: light)" srcset="port/assets/branding/readme-banner-light-1280x320.png">
    <img src="port/assets/branding/readme-banner-1280x320.png" alt="Halo CE: Arena Evolved" width="100%">
  </picture>
</h1>

<p align="center"><b>Halo: Combat Evolved with modern quality of life, on any PC. Every addition optional, CE's balance kept.</b></p>

Arena Evolved (AE) is Halo: Combat Evolved's Xbox engine running natively on modern computers. It is a fork of
[OpenCE](https://github.com/OpenCommunityEdition/OpenCE), the port of the Halo: Combat Evolved decompilation, and
grew from [ChupathingyCE](https://github.com/ChupathingyCE/chupathingyce). Its campaign, co-op, Firefight, Forge and
Theater come from [Halo Content Evolved](https://github.com/Watanoge/halo-content-evolved), Watanoge's fork of OpenCE:
see [Campaign, co-op, Firefight and Forge](#campaign-co-op-firefight-and-forge-from-content-evolved). Its focus:

- **Modern quality of life:** what later Halo games made standard (item timers, a match clock, bots, split screen with
  each player's own profile and settings, map downloads from the host, menus that work with any controller or a mouse
  and keyboard), and fixes for the annoyances the game has always had.
- **New gameplay:** new gametypes, weapons and vehicle features in the spirit of the later games, tuned to fit Halo CE's
  sandbox rather than replace it. The magnum stays the magnum; a new weapon earns its place against Halo CE's own.

It is inspired by the grassroots Halo CE community's competitive rules, with ideas of its own.
[Halo 1: NHE](https://halo1nhe.com/)'s own maps and gametypes stay supported as an option.

> **Status: in active development.** The current release is **1.0.0-rc15.1**, a release candidate on the way to 1.0:
> release candidates keep coming until 1.0, and there is no date for it. **Windows and Linux (64-bit) are tested with
> every release.** The macOS (Apple silicon) and Android (unsigned) builds come from the same code and ship
> untested: they may not work.

## Optional by design

Nothing Arena Evolved adds is forced on you. If you want Halo CE as it was:

- **Play it on another client.** [OpenCE](https://github.com/OpenCommunityEdition/OpenCE),
  [ChupathingyCE](https://github.com/ChupathingyCE/chupathingyce) or the original Xbox give you the classic game, and
  online Arena Evolved plays with OpenCE builds on its network version, so classic and AE players can still meet in
  one game ([upstream.md](docs/upstream.md)).
- **Or turn the additions off in Arena Evolved.** Halo CE's own gametypes play by Halo CE's rules: the AE rules (no
  fall damage, health styles, weapon packs, controller crouch and more) are on only in the AE gametypes, and each is a
  row in a gametype's GAME OPTIONS you can switch off. As the host, your gametype decides for everyone in the game.
  HUD STYLE CE draws Halo CE's own HUD, Settings > System > MENUS brings back the PC version's menus, and callouts,
  timers, waypoints and the other aids each have their own setting.

## What's in it

- **Competitive rules on any map:** no fall damage, HALO 2 or HALO 3 health, no spread, a pre-game countdown,
  practice mode, silent movement for split screen, a lethal oddball, all on a gametype's ARENA OPTIONS.
- **Ready-made gametypes, in playlist folders:** AE FFA, AE 2V2, AE 4V4, AE BTB (big team), AE ACTION SACK and AE
  PRACTICE (with OCTAGON warm-up drills: infinite ammo, instant respawns), each with its battle rifle version, new
  modes (Bomb, Grifball, Gun Game, Infection), and Halo 1: NHE's own
  ([gametypes.md](docs/gametypes.md)).
- **Item timers and training:** the power items' next spawns by the match clock, waypoints over them, spawn markers
  coloured by how likely you are to spawn there, spoken callouts, and a talking clock for the last five minutes of a
  timed game.
- **Weapon spawners:** a gametype's weapon spots can play from a CASUAL, COMP or BTB weapon set, as RACKS (a hologram
  of the coming weapon fills as its timer runs), CLASSIC (plain weapons on a fixed timer, as in Halo CE) or CLASSIC + HOLOGRAMS, with
  an optional RANDOMIZE of what each rack holds.
- **New weapons, tuned to Halo CE's sandbox:** the battle rifle (three-round bursts, a 3x scope), the EVO RIFLE, a DMR,
  an SMG and a TACTICAL SMG, a carbine, suppressed SMG and assault rifle and a SINGLESHOT BR, as
  weapon packs (in the Windows and Linux downloads) that a gametype puts on any map or turns off. A test pack adds
  vehicle damage and wrecks.
- **Gametype rules of their own:** JUMP HEIGHT, GRAVITY and PLAYER SPEED, FALL STUN, SHOOTABLE GRENADES, a MODERN
  melee, FLAG RETURN HALO 2 and SHIELD BLEED HALO 2, each a row in GAME OPTIONS.
- **Split screen on PC:** up to four players on one PC, locally, on a LAN and online, each with their own profile,
  controller layout and settings.
- **Bots** that play every mode like a person of their level, in seven levels from RECRUIT to DEMON: up to 31 in a
  game on one PC (change how many from the pause menu, mid-game), and in any LAN or internet game you host, up to
  a big team game's worth and more (120), "BOT " before their names, filling the teams evenly and stepping aside
  when a player joins a full game. They play as a team:
  a wingman sticks with each player, they know the power items' timers, regroup when outnumbered, hear gunfire, pace
  their pistol shots, scope back in after a hit and take the high ground. They drive and ride vehicles, climb
  ladders, answer your team's calls and learn each map between games.
- **LAN nights:** players who lack a map get it from the host as they join, with its progress on the lobby's
  header (Settings > Network > INTERNET DOWNLOADS turns it off); map packs keep their own folders and pages in the
  map lists, and community, Custom Edition and HaloMD maps all play.
- **Master Chief Collection maps and Workshop:** with MCC on Steam, the game plays MCC's Halo CE multiplayer maps and
  your Workshop maps from MCC's own files. MAPS & MODS lists every map this PC has, finds Custom Edition maps from a
  community archive (off until you say yes), manages mods and Workshop collections, and a server's Workshop maps you
  lack come from Steam as you join. STEAM ACCOUNT (SETTINGS > SYSTEM > MCC) lets an owner of MCC sign in to get its
  map files and Workshop maps without installing it.
- **AE TOURNAMENT:** matchmaking without the internet. Pick a playlist, play against bots at your level, earn EXP and
  climb from rank 1 to 50. A CAREER page and a SERVICE RECORD (and a BOT RECORD for each bot you meet) keep your
  numbers, with an export to move them to another PC. After a game the players stay together in a post-game lobby to
  vote on the next one or take a rematch.
- **Campaign, co-op, Firefight and Forge:** Content Evolved's, with AE menus in front of them: see
  [below](#campaign-co-op-firefight-and-forge-from-content-evolved).
- **Controllers:** a PS5 DualSense's adaptive triggers and lightbar, 14 layouts including MCC's, back buttons and
  paddles, Nintendo Switch Pro controllers (a Switch 2 Pro Controller works on Linux without Steam), the new Steam
  Controller with its trackpad aim, and a CROSSHAIR editor for every player.
- **Menus of its own:** CREATE GAME and its lobby with named playlists, CHANGE MAP and CHANGE GAMETYPE with folders
  and filters, a gametype editor, KEY BINDINGS, a search field for SETTINGS, and every setting with a line of help.
- **Display:** a combat HUD of its own (or Halo CE's), a match clock and campaign timer like the Master Chief
  Collection's, waypoint pictures, keyboard keys shown in the game's prompts when you play with a keyboard, a
  performance overlay, and TARGET FRAMERATE and LOW LATENCY for smoother play.
- **Privacy first:** public game lists and stats stay off unless you turn them on, no crash reports are sent, and
  updates are signed (AUTO UPDATE turns them off).

Every option in detail: [features.md](docs/features.md). What changed in each release: [CHANGELOG.md](CHANGELOG.md).

## Campaign, co-op, Firefight and Forge, from Content Evolved

Arena Evolved's player-versus-enemy side is [Halo Content Evolved](https://github.com/Watanoge/halo-content-evolved), by
**Watanoge and the Content Evolved team**, merged whole from its releases (1.0.0-rc14 carries its build-158, "Hotfix
0.9.4b"). Huge thanks to them: the campaign upgrades, Firefight, Forge, the Tag Injector and Theater below are their work.
Arena Evolved puts its own menus in front of it and keeps Content Evolved's classic menus and HUD as they ship.

- **Campaign upgrades:** an enemy and weapon randomizer with saved presets, 40 skulls, Halo 3-style scoring and
  medals, an XP and rank card at the end of each level, nameplates and emblems.
- **Daily challenge:** one level a day at a set difficulty, with the randomizer's setup, skulls and seed the same for
  every player, a list of the past days, and a RANDOM RUN. With ONLINE and COMMUNITY SERVICES on, the day's board and the levels'
  boards are Content Evolved's online leaderboards, shared with its players; off (the default), the challenge is made on
  your PC and its board is your PC's profiles'.
- **Co-op:** a campaign alone, in split screen for up to four, or online for up to 16, and the Workshop's custom
  campaigns. A squad of allied Spartans, played by the game, can join a mission you start alone and take your orders
  (CAMPAIGN > AI SQUAD, a test feature of Arena Evolved's).
- **Firefight:** wave survival and generator defense on multiplayer maps, with its base variants and your own, and its
  objectives on the AE FIREFIGHT screen.
- **Tag Injector and item sets:** weapons, enemies and equipment from Custom Edition maps, kept in tag profiles, brought
  into the campaign, co-op and multiplayer. ITEM SETS (MAPS & MODS, the campaign lobby) picks a profile to play.
- **Forge (testing, Linux 64-bit only, one player):** fly as the Monitor and build on a map: weapons, vehicles, scenery
  and campaign AI from tag profiles, kill volumes, gravity, fog, Firefight markers and resupply racks; placed weapons and
  powerups stay and respawn. Save it under MY MAPS and play it.
- **Theater (testing):** match films on Content Evolved's replay engine.

## Download

Releases are on the [Releases](https://github.com/PeterRichardsonGolf/Halo-CE-Arena-Evolved/releases) page. Take
the zip for your system:

| Download | For |
| --- | --- |
| `arena-evolved-<version>-windows64.zip` | Windows 10 or 11, 64-bit, with OpenGL 4.5. Nothing to install. |
| `arena-evolved-<version>-linux64.zip` | Linux x86-64, most distributions (Ubuntu 22.04 and later, Mint, Zorin, Pop!_OS, Debian 12), SDL3 included. On a Steam Deck, add your game files in Desktop Mode; Game Mode copies the maps from a disc image (`.iso`) that is in the game's folder. |
| `arena-evolved-<version>-linux64-arch.zip` | Arch and other rolling distributions (uses the system's `sdl3`). |
| `arena-evolved-<version>-macos.tar` | macOS 13 or later on Apple silicon. Built, untested by us. |
| `-android-unsigned.zip` | Android 9 or later on 64-bit ARM, untested by us. |
| `-server-linux-x64.zip`, `-server-windows-x64.zip` | The dedicated server ([hosting.md](docs/hosting.md)). |

Full requirements and versions: [dependencies.md](docs/dependencies.md). The game says its version in its window's
title and its log.

## You need your own copy of Halo

Arena Evolved includes none of the game's maps, sounds or art. It plays from either of these, or both:

- **Halo: The Master Chief Collection on Steam.** Install MCC with both of its Halo CE pieces of content (Steam's DLC
  list): **Halo: Combat Evolved Anniversary** and **MCC - H1: Multiplayer**. Arena Evolved finds the install by itself
  and plays MCC's Halo CE multiplayer maps and the Workshop maps you subscribe to, from MCC's own files: no disc image
  needed, and the first start asks nothing.
- **An Xbox disc image** (`.iso` or `.xiso`) of Halo: Combat Evolved, any region. The first time it starts, the game
  asks for the image and copies its maps out of it (about 2 GB).

Without MCC installed, an owner of MCC can sign in with STEAM ACCOUNT (SETTINGS > SYSTEM > MCC) to get MCC's shared
map files and Workshop maps from Steam. Custom Edition maps also need `bitmaps.map`, `sounds.map` and `loc.map` from Halo PC or Custom Edition; with MCC
installed, the game finds them there and asks before using them.

## Getting started

1. Start the game: with MCC installed it opens the menus; otherwise point it at your Halo disc image.
2. The menus are Arena Evolved's own (Settings > System > MENUS switches to the PC version's). The game's settings are
   under SETTINGS; a gametype's rules are in its GAME OPTIONS.
3. MULTIPLAYER > CREATE GAME, pick LAN or HOST ONLINE, a map and an AE gametype, and set the lobby's BOTS. Extra
   players on this PC press START on their controllers in the lobby.

Every setting the port adds is in `config.toml` beside the game, written the first time it starts with each one
explained ([port/linux/README.md](port/linux/README.md)).

## Playing online

Arena Evolved lists the online servers in MULTIPLAYER > SERVER BROWSER: pick one and join. A map you lack downloads
as you join, and a Workshop map comes from Steam when STEAM ACCOUNT is signed in. Our own test servers, on the US West
Coast, run the current Arena Evolved release and keep a game going with bots until players join:

- **AE #1 Casual** `play.arenaevolved.com:10660`: 4v4 Arena Evolved modes with a map vote, and community demakes of classic maps
- **AE #2 BTB** `btb.arenaevolved.com:10672`: 16v16 Big Team Battle with vehicles
- **AE #3 Comp** `comp.arenaevolved.com:10683`: competitive 4v4 on the community's competitive maps
- **AE #4 MCC maps** `mcc.haloae.com:18191`: Halo CE's multiplayer maps from your own MCC, 4v4 modes with a map vote
- **AE #5 Classic Comp** `nhe.arenaevolved.com:26671`: the community's classic competitive 2v2 on its maps

JOIN BY ADDRESS takes those addresses too. Who is on and what is playing: [arenaevolved.com](https://arenaevolved.com).
To run a server of your own: [hosting.md](docs/hosting.md).

## Playing over LAN

Every computer needs to be on the same network (not a guest Wi-Fi) with UDP ports **5150**, **5151** and **5160**
and TCP port **5153** open. Windows asks the first time the game starts: allow it. On Linux a firewall blocks LAN
games silently: open the ports once (`sudo ufw allow 5150:5151/udp`, `sudo ufw allow 5160/udp`,
`sudo ufw allow 5153/tcp`). Players who lack the host's maps get them from the host. Details, firewalld and map
sharing: [lan.md](docs/lan.md).

## Where it's going

More of the same focus: quality of life and the old annoyances ironed out, new gameplay that respects Halo CE's
balance, and bots good enough to fill any game. The release candidates (1.0.0-rc1 and on)
keep adding tested features until 1.0, with the newest OpenCE builds merged in as they are released.

## For developers

- **Building:** Python 3, ninja, clang with lld (or gcc on Linux) and SDL3: `python3 configure.py --release` then
  `ninja linux64`. Every platform and package list: [building.md](docs/building.md).
- **Upstream:** [OpenCE](https://github.com/OpenCommunityEdition/OpenCE) is where the port is made, and Arena
  Evolved merges its releases and offers fixes and features back to it, credited to Arena Evolved. Online, Arena
  Evolved is network version 44 and plays with OpenCE builds on it (build-355 to build-387, the build it is on):
  [upstream.md](docs/upstream.md).
- **Contributing:** [CONTRIBUTING.md](CONTRIBUTING.md). Arena Evolved's own code is in `port/linux/game/ae_*`; it
  changes the upstream files only by single marked lines (`/* AE hook */`, listed in `port/linux/game/ae_hooks.txt`).

## Credits

- **[Halo Content Evolved](https://github.com/Watanoge/halo-content-evolved): Watanoge and the Content Evolved team**,
  for the campaign upgrades, daily challenge and online leaderboards, co-op, Firefight, Forge, the Tag Injector, Theater,
  and the classic menus and HUD, AGPL-3.0-or-later. Content Evolved credits [MotaLev](https://github.com/SutlabSol), whose
  Forge and Firefight code ([Content Extended Additions](https://github.com/SutlabSol/Content-Extended-Additions)) it
  uses and changes, and [TheLinkin3000's Switch-focused fork](https://github.com/thelinkin3000/halo-ce-universal), which it began from.
- The decompilation: [punpckhdq/halo](https://github.com/punpckhdq/halo) and
  [bnunu/halo-1](https://github.com/bnunu/halo-1), of the Xbox build 2342.
- The port: [OpenCE](https://github.com/OpenCommunityEdition/OpenCE) and its
  contributors (its main contributors are Jonas Volman, @bnunu, and MrBruh,
  @cybersecurity). The menus' blue arrow mouse cursor (`port/assets/cursor`,
  from OpenCE build-250) is pugzysixtyfour's art.
- [ChupathingyCE](https://github.com/ChupathingyCE/chupathingyce): Milenko and
  contributors, and the contributors credited there and in each commit. From
  ChupathingyCE 0.8.0: ugoboom (Zebouski), HD HUDs on Custom Edition maps
  (MCC's "0.5 HUD scale" and Chimera's "force HUD use high resolution scale"
  flags) and the loading screen's sound on the SDL ports. The scoreboard's
  platform logos are one-colour marks from [Simple Icons](https://simpleicons.org)
  (CC0) and Wikimedia Commons (public domain), plus ChupathingyCE's own Xbox 360
  ring and Wii U GamePad; the names and logos are their owners' trademarks, used
  only to identify platforms. HaloMD map names come from
  [MacGamingMods](https://macgamingmods.com)' public HaloMD mod list.
- The Weld map (Search and Destroy): JukkisP and Fuse.
- A map's shaders made while its loading screen is up (`display.prepare_shaders`): ChupathingyCE #1012 by Milenko, with
  the first-frame pass of [OpenH1](https://github.com/OpenH1/goath1) (goatbutt and the OpenH1 team; startupfoundry's
  `render_enumerate`), which was CC0 1.0 at commit 57834197 (2026-10-16) and is AGPL-3.0 since.
- High-res HUD art on the Xbox maps (HUD STYLE CE): Aerocatia's and Jessie's HUD
  art from [Halo PC Restored](https://github.com/Aerocatia/halopc-restored)
  (release r220), brought in by ChupathingyCE and used with Aerocatia's
  permission on the condition that both are credited;
  `port/assets/hud/NOTICE.md` lists which files are theirs.
- Controller button icons by snapchipper, CC0 (`port/assets/prompts`).
- The medal pictures for the medals MCC has no picture for (`port/assets/medals`) are Arena Evolved's own shapes, CC0, with
  [game-icons.net](https://game-icons.net) icons by Delapouite, Lorc, Sbed, Lucasms and Faithtoken (CC BY 3.0, recoloured and
  shaded), the dollar sign, 1x, STOP and 360's digits set in Overpass (SIL OFL), and the weapons' and skull's art from Aerocatia's
  and Jessie's HUD art credited above, traced to vector; [AUTHORS.md](AUTHORS.md) lists each picture's parts.
- [Halo 1: Neutral Host Edition (NHE)](https://halo1nhe.com/), the Xbox
  competitive mod whose rules inspired Arena Evolved: the NHE team. Arena
  Evolved's versions are its own code; it is not made or endorsed by the NHE
  team. Download NHE itself from [halo1nhe.com](https://halo1nhe.com/#download).
- Fonts: [Overpass](https://fonts.google.com/specimen/Overpass) (SIL OFL; the
  game's text and the logo's wordmark), Cyborg Interface Gothic by fizzy (SIL
  OFL; made to match Halo's interface font from Overpass and glyphs of their
  own, ChupathingyCE's high-res text font),
  [Noto Sans](https://fonts.google.com/noto) (SIL OFL) and
  [Kenney's Input Prompts](https://kenney.nl/assets/input-prompts) (CC0).
- The battle rifle's model, textures, animations and sounds are CMT's, from the source release of The Silent
  Cartographer: Evolved (1.4.1c), used with credit; its scope and gun-screen art are redrawn here, and its aiming
  reticle follows crosshair 033 of [Kenney's Crosshair Pack](https://kenney.nl/assets/crosshair-pack) (CC0). The
  pack's own credits file is `packs/ae_battle_rifle.CREDITS.txt`.
- The SINGLESHOT BR (the CE Digsite Multiplayer maps' battle rifle, one round a pull) wears CE+ X's battle rifle models,
  the work of the CE+ X team, as the CE Digsite Multiplayer team's maps carry them, used with credit; its sounds,
  effects and HUD are the battle rifle's (CMT's). Its credits file is `packs/ae_singleshot_br.CREDITS.txt`.
- The DMR's and the EVO RIFLE's models, textures, animations and sounds are CMT's, from the same TSC:E source release,
  used with credit; the EVO RIFLE's holographic sight is built from CuiGames' accessory kit (games use allowed; the
  kit's files themselves are not in this repository). Their packs' credits files are `packs/ae_dmr.CREDITS.txt` and
  `packs/ae_evo_rifle.CREDITS.txt`. The EVO RIFLE's Digsite look (on the CE Digsite Multiplayer maps) is our own
  recolour of CMT's pictures.
- The TACTICAL SMG's model, textures, first-person arms, animations, effects and sounds are CMT's, from the same TSC:E
  source release (sound design: Beaucephal and Xalener), used with credit; its aiming reticle is drawn here. The pack's
  credits file is `packs/ae_smg_tactical.CREDITS.txt`.
- The benchmark run (`port/linux/game/benchmark.c`) is from Halo Content Evolved (Watanoge/halo-content-evolved),
  AGPL-3.0-or-later, changed for Arena Evolved.
- The ragdolls (`port/linux/game/biped_ragdoll.c`, `game.ragdoll_players`, `game.ragdoll_ai`) are thelinkin3000's, from
  Halo Content Evolved (Watanoge/halo-content-evolved), AGPL-3.0-or-later, with its player and AI settings by Sergio
  Villanueva; hooked into Arena Evolved's sources.
- The skulls (`skulls*.c`), Firefight (`firefight*.c`, by SutlabSol) and the tag injector with its Custom Edition cache,
  bundle and campaign profile units (`port/linux/game/cev/`, `tag_campaign.c`) are from Halo Content Evolved
  (Watanoge/halo-content-evolved), AGPL-3.0-or-later, changed for Arena Evolved.
- The MCC map loading (`port/linux/game/mcc_*.c`, `docs/mcc_maps.md`) is chestahh's, from
  [GulchCE](https://github.com/chestahh/GulchCE) (AGPL-3.0-or-later), taken in one piece and changed for Arena Evolved.
- The bots' side lanes and vantage spots (`port/linux/game/ae_bots_lanes*.c`, `ae_bots_vantage*.c`) are adapted from
  halo-ce-vita's bots (BirchWoodGod, GPL-3.0) through Halo Content Evolved
  (Watanoge/halo-content-evolved, AGPL-3.0-or-later), used with credit.
- ChupathingyCE's Bomb engine and Grifball are the base of AE's Search and Destroy, Bomb and Grifball.
- The callout voices were made for Arena Evolved with Qwen3-TTS (the Qwen team, Apache-2.0) and are CC0: Cori is a
  clone of Cori Samuel's public-domain LibriVox reading, the others were designed from a text description
  (`voices/*/CREDITS.md`).
- The vehicle damage pack's effects and wrecks (`packs/ae_vehicle_damage.aepack`) are CMT's, from the same TSC:E
  1.4.1c source release (the Evolved team), used with credit; its credits file is
  `packs/ae_vehicle_damage.CREDITS.txt`.
- The vehicle horn (`sounds/horn.wav`) is CMT's Warthog horn from the same TSC:E 1.4.1c source release (the Evolved
  team), used with credit (`port/assets/sounds/CREDITS.md`).
- The logo (ORBIT) is Arena Evolved's own drawing (`port/assets/branding`,
  made by `tools/ae_logo.py`); it uses no third-party art. It is not under
  the code's licence (see "Licence" below).
- Streamer mode's word list (OpenCE's, `port/assets/text_filter`) is made from Surge AI's "The Obscenity List"
  (MIT License, Copyright (c) Surge AI: the notice is in [AUTHORS.md](AUTHORS.md)) and the public-domain
  [english-words](https://github.com/dwyl/english-words) list.
- Libraries: SDL3, stb (stb_image, stb_vorbis), Mbed TLS, miniupnpc, KCP,
  tomlc17, musl's maths, Expat, Monocypher, zlib, SMAA, GT7 tone mapping,
  Opus, jsmn, bcdec, fsbex, Project Nayuki's QR Code generator, and on
  Android Zstandard and the LZMA SDK's decoder. The Windows downloads also
  carry an unmodified FFmpeg program for recording clips. Their licenses are
  beside them in `port/third_party`, and each download carries them (the
  `*-LICENSE.txt` files and `THIRD-PARTY-LICENSES.txt`).
- AL2009man's [Gamepad Asset Pack](https://github.com/AL2009man/Gamepad-Asset-Pack) (MIT), through Halo Content Evolved: the
  controllers of the button-layout overlay (`port/assets/menus/controllers`).

Halo is a trademark of its owner. Halo CE: Arena Evolved is a non-commercial
fan project, not made or endorsed by the game's owners or developers, and
includes none of the game's content: you need your own copy of the game. It
must never be sold.

## Testing

The tests are listed in [AGENTS.md](AGENTS.md) ("Testing"). Most run
without the game data, in GitHub Actions too.

One check needs the retail maps, so it runs on your own computer (or on a
self-hosted runner), not in GitHub Actions: `tools/net_compare.py` plays
two builds together in a network game on one computer and checks that they
stay in step. Run it when a change can alter how a build calculates the
game, as a change to the simulation, the compiler or the maths does,
before it is merged. For example, to check a build with such a change
against a build without it:

```sh
python tools/net_compare.py --a build/linux/halo --b <other checkout>/build/linux/halo \
    --data <folder with maps/> --maps bloodgulch,beavercreek,hangemhigh --swap
```

Each game prints PASS or FAIL. A FAIL names the first player, tick and
value that differ. Refer to "Comparing two builds" in
[port/linux/NETCODE.md](port/linux/NETCODE.md).

## Licence

Arena Evolved is free software: you can give it to others and change it under
the terms of the GNU Affero General Public License as published by the Free
Software Foundation, version 3 of the License or (at your option) any later
version (`AGPL-3.0-or-later`), as OpenCE is. It comes with no warranty. The
full text is in [LICENSE](LICENSE).

- **From the change.** Arena Evolved follows OpenCE, which moved to the AGPL
  at its build-237. The AGPL applies from the merge commit that brought
  OpenCE build-237 into Arena Evolved, and to each release built from that
  commit or a later one (0.3.5 and after). Earlier releases (0.3.4-beta and
  before), and the source at every earlier commit, were released under
  [CC0 1.0](LICENSES/CC0-1.0.txt) and stay that way.
- **What Arena Evolved builds on.** [OpenCE](https://github.com/OpenCommunityEdition/OpenCE)
  is under the AGPL 3.0 from its build-237 and under CC0 1.0 before it. The
  decompilation of [punpckhdq/halo](https://github.com/punpckhdq/halo) is
  under the AGPL 3.0 from 17 October 2026, and under CC0 1.0 before that
  date. [bnunu/halo-1](https://github.com/bnunu/halo-1) is under CC0 1.0.
  ChupathingyCE's code up to its 0.7.5d is under CC0 1.0; its code from
  0.8.0 (16 October 2026 on) is under the GNU General Public License 3.0 or
  later (`GPL-3.0-or-later`, the text in [LICENSES/GPL-3.0.txt](LICENSES/GPL-3.0.txt)).
  Arena Evolved includes ChupathingyCE 0.8.0b; the GPL 3.0 (section 13) lets
  that code be combined with the AGPL 3.0 work it is in, and those parts keep
  their GPL terms.
- **Contributions** are under `AGPL-3.0-or-later`.
- **Hosts and servers.** If you change the game and let other persons play
  with your version over a network (for example, as the host of an internet
  game, or on a web site), the AGPL asks you to offer them the source of
  your version (section 13). The game as released has its source here, and
  each release's source is its tag.
- **Third-party code, fonts and art** keep their own licences, which are
  next to them (`port/third_party`, `port/assets/fonts`, `port/linux/ui/fonts`,
  `port/assets/icons`, `port/assets/prompts`, `port/assets/hud`,
  `port/assets/text_filter`) and listed under Credits
  above. The release downloads carry their notices.
- **The logo** is the exception: the ORBIT mark, the ARENA EVOLVED wordmark
  and the app icons made from them are all rights reserved by the project.
  You may use them unmodified to refer or link to Arena Evolved (in articles,
  videos, server lists), but not as another project's branding. The files
  and terms: [port/assets/branding/LICENSE.md](port/assets/branding/LICENSE.md).
- **Halo is not covered.** The licence covers the work of Arena Evolved's and
  OpenCE's authors. It gives no rights in Halo, its maps or anything else
  that its owner holds.

If you use Arena Evolved's code, a credit is appreciated: "Halo CE: Arena
Evolved by PeterRichardsonGolf", with a link to this repository.
