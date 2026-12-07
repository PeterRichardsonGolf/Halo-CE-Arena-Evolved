<h1 align="center">
  <picture>
    <source media="(prefers-color-scheme: light)" srcset="port/assets/branding/readme-banner-light-1280x320.png">
    <img src="port/assets/branding/readme-banner-1280x320.png" alt="Halo CE: Arena Evolved" width="100%">
  </picture>
</h1>

<p align="center"><b>Halo: Combat Evolved with modern quality of life, on any PC. Every addition optional, CE's balance kept.</b></p>

<p align="center">
  <a href="https://arenaevolved.com/"><b>Website</b></a> ·
  <a href="https://github.com/PeterRichardsonGolf/Halo-CE-Arena-Evolved/releases/latest"><b>Download</b></a> ·
  <a href="https://quiverlauncher.com/apps/halo-combat-evolved-halo-ce-arena-evolved"><b>Get it with Quiver</b></a> ·
  <a href="docs/how-to-play.md"><b>How to play</b></a> ·
  <a href="docs/faq.md"><b>FAQ</b></a> ·
  <a href="docs/known-issues.md"><b>Known issues</b></a> ·
  <a href="docs/host-a-server.md"><b>Host a game or server</b></a>
</p>

Arena Evolved (AE) is a non-commercial fan project that runs Halo: Combat Evolved's Xbox engine natively on
modern computers. It is a fork of [OpenCE](https://github.com/OpenCommunityEdition/OpenCE), the port of the Halo:
Combat Evolved decompilation, and grew from [ChupathingyCE](https://github.com/ChupathingyCE/chupathingyce). Its focus:

- **Modern quality of life:** what later games made standard (item timers, a match clock, bots, split screen with
  each player's own profile and settings, map downloads from the host, menus that work with any controller or a mouse
  and keyboard), and fixes for the annoyances the game has always had.
- **New gameplay:** new gametypes, weapons and vehicle features, tuned to fit Halo CE's sandbox rather than replace it.
  The magnum stays the magnum; a new weapon earns its place against Halo CE's own.

**Why Arena Evolved?** OpenCE is the port itself, and Arena Evolved builds on it. Our aim is one place where every
Halo player can sit down and play CE together: people who played it on LAN in 2002 and people who grew up on the newer
games. So it keeps CE's classic competitive game and adds what players expect today. If you own Halo: The Master
Chief Collection on Steam, that's all you need: Arena Evolved finds it and plays CE straight from MCC's own files,
Workshop maps included. No disc image, nothing to convert. Many of its ideas come from other
community projects, credited below. Halo CE is still played because its community kept it going; this is our part.
[Halo 1: NHE](https://halo1nhe.com/)'s own maps and gametypes stay supported as an option.

## Play on the official servers

Five Arena Evolved test servers run on the US West Coast, with bots keeping the games going until
players join. Arena Evolved lists them in **MULTIPLAYER > SERVER BROWSER**: pick one and join, and a map you lack
downloads as you join. **JOIN BY ADDRESS** takes these addresses too:

| Server | Address | What it plays |
|---|---|---|
| AE #1 Casual | `play.arenaevolved.com:10660` | 4v4 Arena Evolved modes with a map vote, and community demakes of classic maps |
| AE #2 BTB | `btb.arenaevolved.com:10672` | 16v16 Big Team Battle with vehicles |
| AE #3 Comp | `comp.arenaevolved.com:10683` | Competitive 4v4: AE COMP modes with EVO, battle rifle and pistol starts on the community's competitive maps |
| AE #4 MCC maps | `mcc.haloae.com:18191` | Halo CE's multiplayer maps from your own MCC, 4v4 modes with a map vote |
| AE #5 Classic Comp | `nhe.arenaevolved.com:26671` | The community's classic competitive 2v2 on its maps |

The live list (who's on, map, mode) is on [arenaevolved.com](https://arenaevolved.com/). MCC and Workshop maps also need
your own MCC files. Want to run your own? See [Host a game or server](docs/host-a-server.md); the server packages for
Linux and Windows are on the [release page](https://github.com/PeterRichardsonGolf/Halo-CE-Arena-Evolved/releases/latest).

> **Status: in active development.** The current release is **1.0.0-rc11.1**, a release candidate on the way to 1.0: release
> candidates keep coming until 1.0, and there is no date for it. **Windows and Linux (64-bit) are tested with every
> release.** The macOS (Apple silicon) and Android (unsigned) builds come from the same code and ship untested: they may
> not work. 1.0.0-rc11.1 and 1.0.0-rc10 or older refuse each other in a game, and 1.0.0-rc11 lacks the Arena Evolved
> weapons: update to 1.0.0-rc11.1 to play with its players and servers.

<p align="center">
  <img src="docs/screenshots/danger-canyon-evo-rifle.jpg" alt="Danger Canyon played from MCC's files: the EVO RIFLE with its holo sight, a Warthog ahead" width="100%">
</p>

<table>
  <tr>
    <td width="50%"><img src="docs/screenshots/timberland-battle-rifle.jpg" alt="Timberland from MCC's files with the battle rifle"><br><sub>Timberland, from MCC's files, with the battle rifle</sub></td>
    <td width="50%"><img src="docs/screenshots/evo-rifle-scope.jpg" alt="The EVO RIFLE's scope, showing its zoom and the rounds loaded"><br><sub>The EVO RIFLE's scope shows its zoom and the rounds loaded</sub></td>
  </tr>
  <tr>
    <td><img src="docs/screenshots/game-options.jpg" alt="GAME OPTIONS: every gametype rule in groups"><br><sub>GAME OPTIONS: every rule of a gametype, in groups</sub></td>
    <td><img src="docs/screenshots/pause-bots.jpg" alt="Pause menu: bots changed mid-game"><br><sub>Bots added or changed mid-game, from the pause menu</sub></td>
  </tr>
</table>

This repository holds the releases and the issue tracker. Development happens elsewhere; each release's complete source
is attached to it.

## What's in it

- **MCC maps and Workshop mods, online:** play Halo: The Master Chief Collection's Halo CE maps and the Workshop maps
  you subscribe to with other players. MCC has no server browser for modded custom games; Arena Evolved does: host from your
  own install, find games in the server browser or on your LAN, or join by address. Players joining a Workshop map
  need the same Workshop item, and the game tells them which one; with STEAM ACCOUNT signed in it gets the item from Steam
  as it joins. Workshop maps are hosted from a player's own game, and dedicated servers can play MCC and Workshop maps too.
- **MAPS & MODS and STEAM ACCOUNT:** one screen lists every map on your PC, finds Custom Edition maps from a community
  archive (off until you say yes), manages Workshop collections and puts mods in load order. An owner of MCC who has not
  installed it can sign in with STEAM ACCOUNT (SETTINGS > SYSTEM > MCC) to get MCC's map files and Workshop maps.
- **Online and LAN:** server browser, LAN search, invite links, JOIN BY ADDRESS (an IP or a
  computer's name, with a recent list), dedicated servers for Linux and Windows, text and voice chat. Custom Edition and community maps you lack come
  from the host as you join, with its layout. OFFLINE games on one PC pause for real. Plays with OpenCE builds 355 to 387 (see "Play with other builds"
  below).
- **Bots** in seven levels from RECRUIT to DEMON, up to 31 on one PC and up to 120 in a game you host, in every mode: a wingman
  per player, squads that flank, flag crews that escort, bombers that carry, plant and defend. They drive and ride
  vehicles, climb ladders, answer your team's calls, know the power items' timers, dodge rockets, take revenge, and stay
  out of your line of fire. They learn each map between games. A bot steps aside when a player joins. PLAYFIGHT bots aim
  but never shoot, for practice.
- **Split screen on PC:** up to four players on one PC, locally, on a LAN and online, each with their own profile,
  controller layout, settings and pause menu; a controller picker sorts four pads fast.
- **Search and Destroy and Bomb, AE's round modes:** one life a round, a real bomb carried on the back, held to pick
  up, a fuse timer on its face, a blast that hurts by distance; only the attackers hear about it. Built on the
  ChupathingyCE team's Bomb engine. Grifball, their original mode too, is in ACTION SACK and still a work in progress.
- **Weapons tuned to Halo CE's sandbox:** the battle rifle (bursts, 3x), the SINGLESHOT BR (one round a pull), the EVO RIFLE
  (single shot, tuned for competitive play, a 2x scope with its zoom and rounds live), the DMR (steady marksman rifle), SMG,
  TACTICAL SMG, carbine, and suppressed SMG and AR, as weapon packs that work on stock, Custom Edition and MCC maps. Each
  pack turns on or off in a gametype's GAME OPTIONS, and a gametype picks what you start with. In testing: the NEEDLER,
  BOLT SNIPER, COMBAT RIFLE, SIDEKICK, HJ MAGNUM (suppressed, 2x scope), BRUTE SHOT and HEAVY REVOLVER as betas, and the
  ENERGY SWORD as an alpha.
- **Weapon spawners:** a gametype's weapon spots can play from a CASUAL, COMP or BTB weapon set, as RACKS (a hologram of the
  coming weapon fills as its timer runs), CLASSIC (plain weapons on a fixed timer, as in Halo CE) or CLASSIC + HOLOGRAMS, with an optional
  RANDOMIZE of what each rack holds.
- **AE TOURNAMENT:** matchmaking without the internet. Pick a playlist, play against bots at your level, earn EXP and climb
  from rank 1 to 50. A CAREER page, a SERVICE RECORD (and a BOT RECORD for each bot you meet) keep your numbers, with an
  export to move them to another PC. After a game the players stay together in a post-game lobby to vote on the next one
  or take a rematch.
- **Campaign, co-op, Firefight and Forge:** from Content Evolved, with Arena Evolved's menus in front of them: see
  [below](#campaign-co-op-firefight-and-forge-from-content-evolved).
- **Second-generation game settings:** GAME OPTIONS gains rounds and round time, respawn time modifiers, damage resistance
  and extra damage, weapon respawn, flag and bomb carrier rules and hill rules (Halo CE plays as before unless you set
  them), the TERRITORIES mode (beta), more than 250 built-in gametypes in a nested CHANGE GAMETYPE picker, a shield-break pop
  with sound and flash, a round counter on the score strip, and RESTART ROUND in any rounds game.
- **In the game:** medals as you play (MCC's pictures when MCC is installed), a kill feed with weapon pictures, and team
  calls: tap LB (the mark key on a keyboard) to mark what you aim at, double tap to call an enemy, hold for the
  COMMUNICATION WHEEL (ATTACK, DEFEND, WATCH, GOING HERE, HELP, RIDE and more); bots answer. Hold the action button to
  get in, flip or leave a vehicle (HOLD TO ACT), and small arms hurt vehicles. In HUD STYLE AE an item prompt names what
  you stand over. Assists are counted.
- **Ready-made gametypes in playlist folders:** AE FFA, 2V2, 4V4 (casual and COMP), BTB (big team, with heavy-vehicle
  versions, and BTB+ versions with banshees), OBJECTIVE (Search and Destroy, Bomb), ACTION SACK (Phantoms, Juggernaut, Stalker, Crazy King, Elimination,
  Race, Rally, Grifball, SWAT, Snipers, Rockets, Shotguns and more), PRACTICE with OCTAGON warm-up drills; Halo 1: NHE's
  gametypes as an option.
- **Rules you can set on any map,** each a row in GAME OPTIONS: fall damage (OFF, CLASSIC or HALO 2), JUMP HEIGHT, GRAVITY, PLAYER SPEED, FALL STUN, SHOOTABLE GRENADES, a MODERN melee, health styles, COMBAT FEEDBACK (shield pop, recharge, blood pop), no spread, a pre-game countdown, MELEE
  UNZOOMS, controller crouch, mouse aim assist, silent movement and weapons for split screen, destructible vehicles,
  friendly splatter, lethal oddball, practice mode, and SPAWNS CLASSIC or MODERN.
- **Training aids:** item timers and waypoints with pictures, spawn markers and spawn heat, spoken callouts in seven
  voices (three detail levels), a match clock, dead ally markers, a green ally reticle, an enemies-only motion sensor.
- **Host tools:** RESTART GAME and RESTART ROUND, bots and skill changed mid-game, CHANGE MAP and GAME OPTIONS from the
  pause menu, SHUFFLE TEAMS, teams pinned for bots, a gametype changed between games without leaving the lobby, a
  GAME NAME for the server browser, and HOST TEAM OVERRIDE (move any player to the other team, in the lobby or from the
  pause menu). In AE's team gametypes a team that empties waits a minute for players instead of ending the game.
- **Controllers:** many button layouts including MCC's, DualSense adaptive triggers (a profile per weapon) and lightbar, back
  paddles, the new Steam Controller with its trackpad aim, Nintendo and PlayStation prompts, gyro aiming, stick deadzones. Mouse and keyboard: KEY BINDINGS, wheel
  zoom, hold-to-zoom and MCC-style sensitivity.
- **Menus built from scratch for today's PCs:** fast and controller-first, just as good with a mouse and keyboard, and
  sized for anything from a handheld to an ultrawide. A live CREATE GAME lobby with MY PARTY, where friends and bots
  join as you set up. CHANGE MAP and CHANGE GAMETYPE browse folders (STOCK, MCC, WORKSHOP, map packs) with map pictures,
  search, favourites and RECENT. Its own pause menu, scoreboard and post-game, and every setting explained in a line of
  help.
- **HUD and display:** a modern, competitive combat HUD of its own (or Halo CE's) with a score strip, a frame-rate limit you type (30 to
  1000), TARGET FRAMERATE and LOW LATENCY, a performance line with ping, HUD area and compact HUD, backpack weapons on bodies, pistol colour.
- **Capture:** screenshots (every split view) and video recording with sound (Windows includes FFmpeg).
- **Map packs and layouts:** community, Custom Edition and modded-disc maps keep their own folders and pictures;
  layout files let a pack move, add and remove items, vehicles, spawns and flags, and set a map's jump.
- **Updates and privacy:** the game checks this page for a signed release and asks first (AUTO UPDATE turns it off).
  Public game lists and stats stay off until you accept COMMUNITY SERVICES; crash reports are never sent.
- **For map makers and testers:** layout logs, SHOW COORDINATES, a dev camera, a TEST RUN list runner.

## Campaign, co-op, Firefight and Forge, from Content Evolved

Arena Evolved's player-versus-enemy side is [Halo Content Evolved](https://github.com/Watanoge/halo-content-evolved), by
**Watanoge and the Content Evolved team**, merged whole from its releases (1.0.0-rc11 carries its build-154, "Hotfix
0.9.1b"). Huge thanks to them: the campaign upgrades, Firefight, Forge, the Tag Injector and Theater below are their
work. Arena Evolved puts its own menus in front of it and keeps Content Evolved's classic menus and HUD as they ship.

- **Campaign upgrades:** an enemy and weapon randomizer with saved presets, 40 skulls, Halo 3-style scoring and medals,
  an XP and rank card at the end of each level, nameplates and emblems.
- **Daily challenge:** one level a day at a set difficulty, with the randomizer's setup, skulls and seed the same for
  every player, a list of the past days, and a RANDOM RUN. With ONLINE and COMMUNITY SERVICES on, the day's board and
  the levels' boards are Content Evolved's online leaderboards, shared with its players; off (the default), the
  challenge is made on your PC and its board is your PC's profiles'.
- **Co-op:** a campaign alone, in split screen for up to four, or online for up to 16, and the Workshop's custom
  campaigns. A squad of allied Spartans, played by the game, can join a mission you start alone and take your orders
  (CAMPAIGN > AI SQUAD, a test feature of Arena Evolved's).
- **Firefight:** wave survival and generator defense on multiplayer maps, with its base variants and your own, and its
  objectives on the AE FIREFIGHT screen.
- **Tag Injector and item sets:** weapons, enemies and equipment from Custom Edition maps, kept in tag profiles, brought
  into the campaign, co-op and multiplayer. ITEM SETS (MAPS & MODS, the campaign lobby) picks a profile to play.
- **Forge (testing, Linux 64-bit only, one player):** fly as the Monitor and build on a map: weapons, vehicles, scenery
  and campaign AI from tag profiles, kill volumes, gravity, fog, Firefight markers and resupply racks; placed weapons
  and powerups stay and respawn. Save it under MY MAPS and play it.
- **Theater (testing):** match films on Content Evolved's replay engine.

## Play it stock if you want

Nothing Arena Evolved adds is forced on you:

- **Halo CE's own gametypes play by Halo CE's rules.** The AE rules (weapon packs, health styles, HALO 2 fall damage,
  a higher jump, MODERN spawns and the rest) are on only in the AE gametypes, and each is a row you can switch off.
  (The drills, training and practice modes keep fall damage off.) As the host, your
  gametype decides for everyone in the game.
- **Halo CE's look:** HUD STYLE CE draws the game's own HUD, Settings > System > MENUS brings back the PC version's
  menus, and callouts, timers, waypoints and the other aids each have their own setting.
- **Classic menus hide AE's screens.** Most of Arena Evolved's screens exist only in its own menus: the pause menu and
  post-game, AE TOURNAMENT, MAPS & MODS, CREATE GAME's live lobby and MY PARTY, CHANGE MAP's MCC, WORKSHOP and pack folders, search and favourites, JOIN BY
  ADDRESS, KEY BINDINGS, RESTART GAME and RESTART ROUND, and the gametype editor's full GAME OPTIONS. With the classic
  menus on, those are gone (the gametypes' rules still play). Switch MENUS back to use them.
- **Stock maps stay stock:** the STOCK folders hold the game's own maps as they shipped, from your disc image or MCC.
- **Play with other builds:** Arena Evolved 1.0.0-rc11.1 (network version 44) plays online with OpenCE builds on network
  version 44 (build-435, the build it is on). Arena Evolved 1.0.0-rc10 and older cannot join it. To meet a player on another build, host one of Halo CE's own
  gametypes: AE's extras (weapon packs and the rest) are for AE players.

## Download

Take the zip for your system from the [Releases](../../releases) page:

| Download | For |
| --- | --- |
| `arena-evolved-<version>-windows64.zip` | Windows 10 or 11, 64-bit, with OpenGL 4.5. Nothing to install (about 110 MB). |
| `arena-evolved-<version>-linux64.zip` | Linux x86-64, most distributions (Ubuntu 22.04 and later, Mint, Zorin, Pop!_OS, Debian 12), SDL3 included. |
| `arena-evolved-<version>-linux64-arch.zip` | Arch and other rolling distributions (uses the system's `sdl3`). |
| `arena-evolved-<version>-macos.tar` | macOS 13 or later on Apple silicon. MCC does not run on a Mac, so it needs a disc image or STEAM ACCOUNT. Built, untested by us. |
| `-android-unsigned.zip` | Android 9 or later on 64-bit ARM, untested. |
| `-server-linux-x64.zip`, `-server-windows-x64.zip` | The dedicated server. |

Only the latest release is kept here.

**Windows may warn you.** `halo.exe` and `ffmpeg.exe` (for recording) are not code-signed, so the browser or Windows can
say the program is from an unknown publisher ("Windows protected your PC"). Choose **More info**, then **Run anyway**.
Before you unpack the zip, right-click it, choose **Properties** and tick **Unblock**. An antivirus program may also
flag an unsigned program by mistake. The complete source is attached to every release.

Or get it with Quiver: [Arena Evolved on Quiver](https://quiverlauncher.com/apps/halo-combat-evolved-halo-ce-arena-evolved).

## You need your own copy of the game

Arena Evolved includes none of the game's maps, sounds or art. It plays from any of these:

- **Halo: The Master Chief Collection on Steam.** Install MCC with both of its Halo CE pieces of content (Steam's DLC
  list): **Halo: Combat Evolved Anniversary** and **MCC - H1: Multiplayer**. Arena Evolved finds the install by itself
  and plays its Halo CE multiplayer maps and the Halo CE maps of every Steam Workshop item you subscribe to, straight
  from MCC's own files. No disc image needed and nothing is converted.
- **A STEAM ACCOUNT sign-in** (SETTINGS > SYSTEM > MCC), if you own MCC but have not installed it: the game downloads MCC's
  shared map files and your Workshop maps from Steam. Your password is never saved.
- **A disc image you made from your own Xbox disc** of Halo: Combat Evolved (`.iso` or `.xiso`). Not needed for MCC's
  maps. It lets you join games on the original Xbox maps, such as those hosted by OpenCE or ChupathingyCE players, and
  adds the community's Xbox-era maps and mods. The first time it starts, the game asks for the image and copies its maps
  out of it (about 2 GB). On a Mac this is the way in: MCC does not run on a Mac.

Use only a copy of the game you own. Arena Evolved never provides, links to or helps find game files, and issues asking
for them are closed.

With both, you get the disc's maps and MCC's in one list. A player with MCC alone has MCC's stock maps, not the original
Xbox ones, so cannot join a game on an original Xbox map; add a disc image to join those. SETTINGS > SYSTEM > FILES >
MCC FILES turns MCC's files off. To pick another MCC folder, use the first-start window's Choose MCC folder button, or
set `game.mcc_path` in `config.toml`.

## Getting started

1. Start the game. With MCC installed on Steam (both pieces of Halo CE content), it finds MCC and opens the menus.
   Without it, it asks for your Xbox disc image the first time. A new copy then asks about COMMUNITY SERVICES: a page
   with a LIST GAMES I HOST switch and the buttons DECLINE and ACCEPT. Without ACCEPT the SERVER BROWSER stays empty.
   On a Steam Deck, if the first-start window does not open in Game Mode, start the game once from Desktop Mode.
2. The menus are Arena Evolved's own (Settings > System > MENUS switches to the PC version's). The game's settings are
   under SETTINGS, each with a line of help; a gametype's rules are in its GAME OPTIONS.
3. MULTIPLAYER > CREATE GAME. A new lobby starts OFFLINE (this PC only); NETWORK picks LAN or HOST ONLINE. Pick a map
   and an AE gametype, and set the lobby's BOTS. Extra players on this PC press START on their controllers in the
   lobby.

## Playing over LAN

Every computer needs to be on the same network (not a guest Wi-Fi) with UDP ports **5150**, **5151** and **5160**
and TCP port **5153** open. Windows asks the first time the game starts: allow it. On Linux a firewall blocks LAN
games silently: open the ports once (`sudo ufw allow 5150:5151/udp`, `sudo ufw allow 5160/udp`,
`sudo ufw allow 5153/tcp`). A VPN can hide your game from the network: turn it off to host. Players who lack the
host's Custom Edition or community maps get them from the host as they join.

## Where it's going

More of the same focus: quality of life and the old annoyances ironed out, new gameplay that respects Halo CE's
balance, and bots good enough to fill any game. The release candidates (1.0.0-rc1 and on) keep adding tested features
until 1.0, with the newest OpenCE builds merged in as they are released. What is not finished yet is in
[Known issues](docs/known-issues.md).

## Source and licence

Arena Evolved is free software under the GNU Affero General Public License, version 3 or (at your option) any later
version (`AGPL-3.0-or-later`). It comes with no warranty. Parts from ChupathingyCE 0.8.0 and later keep their GPL-3.0
terms.

**Source:** every release has a source tarball asset, the complete source of that release. Third-party code, fonts and
art keep their own licences, which are beside them in the tarball and in the downloads.

The ORBIT logo and the ARENA EVOLVED wordmark are all rights reserved by the project. You may use them unmodified to
refer or link to Arena Evolved, but not as another project's branding.

## FFmpeg

The Windows download includes an unmodified FFmpeg static build (`ffmpeg.exe`, GPL v3) for recording, with its licence
and `FFMPEG-SOURCE.txt`, which says where its source is. Deleting `ffmpeg.exe` turns recording off; screenshots still
work. On other systems, recording uses your own FFmpeg.

## Issues welcome

Bug reports and ideas are welcome in [Issues](../../issues). Check the [FAQ](docs/faq.md) and
[Known issues](docs/known-issues.md) first. For a bug, please include:

- your system and the AE version (it is in the window's title);
- whether the game uses MCC, a disc image or both;
- what you did and what you saw;
- `debug.txt`, if you can. It is in the folder that holds `halo.exe` (Windows) or `halo` (Linux), or in the game's folder
  inside Quiver's Apps folder. It holds your graphics driver name and file paths, and on Windows your user name, so look
  through it first.

## Credits

**Bungie**, who made Halo: Combat Evolved in 2001: the game all of this exists to keep playing. Thank you.

**The map makers and modders** of the last twenty-plus years: your maps, mods and Workshop items are why there is still
so much to play. Arena Evolved shows them with their own names, pictures and credits.

**Watanoge and the Content Evolved team**, for [Halo Content Evolved](https://github.com/Watanoge/halo-content-evolved):
the campaign upgrades, the daily challenge and its online leaderboards, co-op, Firefight, Forge, the Tag Injector,
Theater, and the classic menus and HUD. Arena Evolved's campaign side is theirs. Content Evolved credits
[MotaLev](https://github.com/SutlabSol), whose Forge and Firefight code
([Content Extended Additions](https://github.com/SutlabSol/Content-Extended-Additions)) it uses and changes, and
[TheLinkin3000's Switch-focused fork](https://github.com/thelinkin3000/halo-ce-universal), which it began from.

**Upstream.** Arena Evolved is built on their work, and everything below came with it:

- [punpckhdq/halo](https://github.com/punpckhdq/halo) and [bnunu/halo-1](https://github.com/bnunu/halo-1), the code
  of the Xbox build 2342 that the port grew from.
- [OpenCE](https://github.com/OpenCommunityEdition/OpenCE) and its contributors (its main contributors are Jonas
  Volman, bnunu and MrBruh), including the libraries SDL3, stb, Mbed TLS, miniupnpc, KCP, tomlc17, musl's maths, Expat,
  Monocypher, zlib, SMAA, opus, jsmn and bcdec, the Overpass font (SIL OFL), lucide icons, pugzysixtyfour's mouse
  cursor, and streamer mode's word list (Surge AI's "The Obscenity List", MIT, and the public-domain english-words).
- [ChupathingyCE](https://github.com/ChupathingyCE/chupathingyce): Milenko and contributors. Their work includes the
  Bomb engine and Grifball; the high-res HUD from Aerocatia's and Jessie's
  [Halo PC Restored](https://github.com/Aerocatia/halopc-restored) art, used with Aerocatia's permission; Kenney's input
  prompts (CC0), snapchipper's controller icons (CC0), fizzy's Cyborg Interface Gothic, Noto Sans (SIL OFL), Project
  Nayuki's QR Code generator, the scoreboard's platform marks (Simple Icons, CC0, and Wikimedia Commons), the HaloMD
  map names from MacGamingMods' list, and ugoboom's (Zebouski) HD HUDs on Custom Edition maps.

**Arena Evolved's own additions use:**

- [GulchCE](https://github.com/chestahh/GulchCE): the MCC map loading builds on its work (CC0).
- CMT: the rifles' and the vehicle damage pack's models, sounds and effects, and the vehicle horn, from the source
  release of The Silent Cartographer: Evolved, used with credit.
- CuiGames: the EVO RIFLE's sight. [Kenney](https://kenney.nl): the DMR's reticle base (CC0).
- The callout voices: made for Arena Evolved with Qwen3-TTS (Apache-2.0) and released under CC0. Cori is a clone of
  Cori Samuel's public-domain LibriVox reading; the other six are voices designed from a text description.
- [Halo 1: Neutral Host Edition](https://halo1nhe.com/): the NHE team, whose competitive rules inspired AE. AE's versions
  are its own code, and AE is not made or endorsed by the NHE team.

The full list and every notice are in each release's download and source tarball.

## Legal

Halo is a trademark of its owner. Halo CE: Arena Evolved is a non-commercial fan project, not made or endorsed by the
game's owners or developers, and includes none of the game's content. It must never be sold.
