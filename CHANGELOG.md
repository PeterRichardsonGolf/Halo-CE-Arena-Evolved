# Changelog

What has changed in Halo CE: Arena Evolved, newest first. The format follows
[Keep a Changelog](https://keepachangelog.com/en/1.1.0/). The first
release is 0.1.0-beta, a pre-release; the sections before it are dated.

## 1.0.0-rc16 - 2026-12-31

**Your campaign checkpoints from rc15 and older do not load in this version.** Finish the level you are on first, or start it
again: levels you have reached stay open.

### Added

- Content Evolved build-160 and OpenCE 1.1.1c. From them:
  - Destroyed vehicles show as wrecks for everyone in an online game, not only for the host.
  - A grenade another player threw is no longer missed on your screen.
  - Vehicles you push or boost online stay level and at speed when someone else hosts.
  - Campaign maps' scripts can show 64 navigation points, not 4.
  - Installed Halo Custom Edition maps are found by themselves on Windows and Linux.
  - Custom Edition maps can sit in folders, and maps with punctuation in their names can be hosted and joined.
  - F3 hides and shows the names over your teammates (SETTINGS > CONTROLS > KEY BINDINGS: TEAMMATE NAMES).
- SETTINGS > VIDEO: BLOOM, SURFACE BLOOM and DITHERING, all off by default.
- SETTINGS > HUD: BUTTON STYLE has FLAT, DUKE, SLIM, XBOX 360 and XBOX ONE. DARK GEMS is gone and becomes GEMS.
- SETTINGS > HUD: POWER LIST can be OFF. The waypoints stay.
- GAME OPTIONS: STARTING PLASMAS sets how many plasma grenades each player spawns with, none to four. STARTING GRENADES
  is now STARTING FRAGS.
- Mods can change pictures: textures, sprites and HUD pictures (`.bitmap` files in a mod's folder, see docs/mods.md). On the
  disc's maps only: mods do not play on Custom Edition or MCC maps.
- MAPS & MODS: when a map from BROWSE CE MAPS fails to download, the game can ask the HaloNet backup servers for it. It asks
  you first, and keeps the map only when it matches the archive's signed list.

### Changed

- An action that fails says why, where there was only a sound: copying an invite, changing teams, shuffling, picking a map
  or gametype, deleting a recording, removing a Steam map, joining your own server, and more.
- Help texts name the button of the controller you hold, or the key, where they said A, B, X or Y to everyone.
- Started from a launcher that keeps the game up to date (Recomp Launcher), the game leaves updates to it.

## 1.0.0-rc15.1 - 2026-12-31

### Fixed

- Firefight starts again: START GAME stayed at PREPARING for ever on a PC that had never built one data file, which no
  game needed any more. The lobby now waits only for the data Firefight reads, builds what is missing as it opens (with a
  progress bar), and says so when that fails.
- Security: a map you got from a host stays marked as downloaded after a restart, so its scripts keep their tighter
  limits. Before, that lasted only until you closed the game.

## 1.0.0-rc15 - 2026-12-30

### Added

- CUSTOM LAYOUT takes the D-pad: any action can go on a D-pad direction. With an action on D-pad Up, the controller no
  longer opens text chat. Its new MARK / WHEEL row gives marks and the order wheel a button of their own (LB when no
  action is on it); before, no CUSTOM layout could open the wheel.
- SETTINGS > VIEW: SHIELD LOOK picks the CLASSIC or the ENHANCED shield effect. Online, the host's choice.
- CAMPAIGN: SQUAD HINTS (TESTING), off by default. With the AI squad, a player who gets nowhere for 2 minutes is led
  by a squadmate to where the level wants them next. FOLLOW stands over the squadmate who leads. After a fight on the
  way, the squadmate leads on. In testing: a hint can lead the wrong way, and some places have none. It works best
  with Halo: The Master Chief Collection installed.

### Changed

- CAMPAIGN: AI SQUAD and its rows can be set for Workshop campaigns too. The squad already joined them, but the menu
  said it did not.
- SERVICE XP and CAREER XP after a game: the rank bar and the totals no longer lie on top of each other when the rank
  pictures are missing.
- MCC and Workshop maps with many sounds load faster: the sounds are converted on up to 4 processor cores, not one.
  One big Workshop level's sounds took 3 seconds where they took 11.
- Privacy: with LIST HOSTED GAMES off, SHARE HOSTED STATS sends nothing. It still sent the game's events, with names
  and positions, and the stats site refused them. Both hosted stats rows are greyed until LIST HOSTED GAMES is on.
- RECLAIMER (CE): LB marks and opens the order wheel, as on RECLAIMER, and the flashlight is on D-pad Up.
- D-pad Up in the pause menu and SETTINGS no longer opens text chat in co-op or in a campaign with an AI squad, and an
  open chat box closes when a menu opens.
- CONTINUE takes the AI squad along. Before, a saved game went on without it.
- Picking a LOADING SCREEN time turns the loading screen on. Before, the time did nothing while the loading screen was
  off.
- A join by address whose connection ends at once, with no answer from the host, is tried once more by itself.
- SETTINGS: a row that another setting switches off is greyed and says why. The A button takes you to that setting.
- SETTINGS: the A button's prompt says Open, Change key or Go to HUD where it does not list values.

### Fixed

- A CUSTOM button layout works from the first match after the game starts. Before, the first match used the default
  buttons until the layout was picked again. (#32)
- Steam Deck Game Mode: a first start without game files no longer closes without a word. It copies the maps from an
  Xbox disc image in the game's folder, or shows a page that says what is missing.
- HOST A SERVER no longer says that a PUBLIC server is found in the online browser. Friends join it by invite, by
  address or on the LAN.
- The lobby says so when a KICK or BAN did not work. It only made a sound.
- SETTINGS: corrected help texts, among them what the two stats sharing rows send, STICK LAYOUT's LEGACY and GRAPHICS
  PRESET. WEAPON PACKS says that the game restarts to change it.

## 1.0.0-rc14.1 - 2026-12-29

### Fixed

- Joining by address reaches servers of older versions again: JOIN BY ADDRESS and the other joins that go straight to a
  server's address said network version 46, which hosts of 1.0.0-rc13.1 and older refuse, and the player read "The host
  did not answer". Such a join now says version 44, which they all take.

## 1.0.0-rc14 - 2026-12-27

Content Evolved build-157 and build-158 (Update 0.9.4 and its hotfix, on OpenCE 1.1.0d) merged.

### Added

- Headhunter and Team Headhunter, from Content Evolved and OpenCE: the dead drop skulls, and a skull counts once it is
  brought to a hill. The hills move every minute. Arena Evolved's HUD shows the skulls you carry, what a delivery would
  add and when the hills move; the kill feed shows deliveries; bots play it; ten skulls or more in one delivery give the
  Skullamanjaro medal.
- HUD: CALL LINES chooses whose marks and wheel calls also show as a line of text: ALL, PEOPLE ONLY or OFF. The marks
  themselves always show.
- From Content Evolved and OpenCE: text chat in the lobby and at the carnage report.
- From Content Evolved and OpenCE, for server owners: `network.allow_shield_look` lets players use the enhanced shield
  effect of their own choice (off by default).
- Network version 46. Games still announce version 44, so older builds see and join them.

### Changed

- From Content Evolved and OpenCE: MODERN shadows cost less and fade with active camouflage. On AMD graphics cards the
  MODERN SOFT filter draws as MODERN HARD for now.
- The HDR rows are gone from the settings, as Content Evolved and OpenCE withdrew HDR for now.
- Map vote: at most five maps and SAME AGAIN on a ballot (it was eight). A server's `server.map_vote_choices` of 6 or
  more counts as 5.
- Votes to kick: a vote takes no answers in its first two seconds, so a key already held down does not count.
- The co-op vote to skip a cutscene is one small line at the bottom of the screen, except with HUD STYLE CLASSIC.
- With MEDALS on, the chat no longer repeats a multikill or a spree that a medal already shows.
- When the game does not find the Master Chief Collection, CHOOSE FOLDER opens at Steam's games.

### Fixed

- Dedicated servers: a damaged map file, or a Custom Edition map that fails to load, no longer stops the server. The
  server leaves that map out for a while and plays the next one.
- From Content Evolved and OpenCE: a Custom Edition map that cannot load takes you back to the menu with the reason, and
  more damaged or unusual Custom Edition maps load.
- From Content Evolved and OpenCE: large MCC maps keep all their squads and platoons, and several drawing faults on MCC
  maps are fixed.
- From Content Evolved and OpenCE, co-op: the camera stays on your body for four seconds before it moves to another
  player.
- Steam Controller on Linux: keys the controller types by itself no longer reach the game (Select moved the menus down).
- A controller alone on the join screen can leave it again.
- Hosts: in large games, people are no longer counted as bots in the lobby and the server browser.
- Picking up active camouflage no longer crashes the game when your own legs are shown in first person (#27).
- Content Evolved players who join your game or server get their player at once. They waited up to eight seconds, and got
  none when the match started within them.
- The chat box no longer covers the newest kill feed rows.
- Steam sign-in: a cut-off packet or a server that hangs up early now ends the attempt cleanly.

## 1.0.0-rc13.1 - 2026-12-21

### Security

- Steam sign-in (Workshop and map downloads): someone in control of the network, such as an unsafe Wi-Fi, could slip
  messages of their own into the start of a connection to Steam, and the game took them for Steam's. It could show a
  sign-in code that was not the player's own, or sign the player out. We found no way to read a password through it.
  Messages from before the connection is encrypted are no longer kept.

### Fixed

- Server browser: games on Xbox maps without mods show again in the lists of OpenCE 1.1.0 and of the builds based on it,
  with their bots counted. Hosted by 1.0.0-rc13, they could be missing there.
- Server browser: OpenCE 1.1.0 no longer marks your Custom Edition and MCC games as Xbox maps, and the map filters here
  no longer take its hosts' games for Xbox ones when the host counts bots.

## 1.0.0-rc13 - 2026-12-19

Content Evolved build-156 (Update 0.9.3, on OpenCE 1.0.9) merged.

### Added

- From Content Evolved and OpenCE: MODERN shadows cost less, with a MODERN SOFT filter, flashlight shadows back and the
  shadow resolution up to 2048; SDR bloom and two stronger bloom presets, a glow on plasma bolts and every energy sword's
  blade; the draw distance in Video Setup; shaders for HARD shadows compile faster.
- From Content Evolved and OpenCE: the chat says when a player joins or leaves, Double Kill to Killtacular, Killing Spree
  and Running Riot, and Infection's infected and last man standing. Chinese text chat on Windows.
- From Content Evolved and OpenCE: a host can let players enter the empty seats of an enemy's vehicle. A dedicated
  server's admins can make a player an OP, whom no vote kicks.
- Network version 45 with optional features agreed at the join. Games still announce version 44, so older builds see and
  join them.
- Server browser: listings carry the map's source the way Content Evolved and OpenCE write them, and modded games
  (Firefight, skulls, randomizer, Tag) in their modded format.

### Changed

- Discord: Content Evolved's presence in place of Arena Evolved's own. SETTINGS > ONLINE has one row, DISCORD: SHOW GAME.
  The old `discord.presence`, `discord.show_server_name` and `discord.show_join` lines in config.toml are ignored.
- The pause menu on a single full-screen view scales with the screen (it was half size at 4K); its help sits under the
  rows, and a campaign with the AI squad has its own words.
- PLAYER DOWN's help in plain words.

### Fixed

- Campaign: an Arena Evolved weapon swapped in for a level's weapon starts with its share of its own rounds, and picks up
  the level's ammunition for its kind.
- Restarting a Custom Edition game keeps its gametype and the chosen map version. Ejected shell casings no longer draw
  through first-person legs.
- Two menu texts that streamer mode's word filter hid.
- Campaign co-op with carried skulls on: the Arena Evolved weapons swapped in for the level's were never made; they lie
  where the level's weapons were again.
- A weapon pack's own pistol picture in a "swap for" prompt on the game's HUD is drawn at the stock icons' size, not
  twice it and far above the words.

### Known issues

- The crosshair in a vehicle is far too big on one player's PC with HUD STYLE CLASSIC. debug.txt now has a
  `crosshair size:` line for each reticle piece, to find the cause.

### Playing with older builds

- rc12.1 and older browsers show no Arena Evolved build on rc13 hosts, and hide rc13 hosts' modded games.
- A skulls game is marked with a new flag: an rc12.1 player does not see an rc13 host's skulls, and may see an rc13
  host's game as a skulls game.
- A game that lets players enter enemy vehicles refuses rc12.1 players.
- An rc13 player in an rc12.1 host's game does not see the host's name line in the chat.

## 1.0.0-rc12.1 - 2026-12-13

### Added

- Games hosted on OpenCE 1.0.9 (network version 45) can be joined. Arena Evolved's own games still announce version 44, which
  1.0.9 joins. A 1.0.9 game that lets players enter an enemy's vehicle still refuses Arena Evolved.

### Fixed

- TOURNAMENT: CONTINUE keeps player 2's profile. rc12 kept the controller and the vote, but the profile still came back as a
  guest's. WEAPON PACKS turned off is also put back after a TOURNAMENT game.
- The in-game prompts on a keyboard name the key that is bound; they said "Unbound" for every action since 1.0.0-rc11.
- A game started while "Generating data from your maps" still ran (a first launch) could crash as the map loaded.

### Known issues

- The crosshair in a vehicle is far too big on one player's PC with HUD STYLE CLASSIC. We are looking for the cause.

rc12.1 plays with rc12, rc11.2 and rc11.1 (the same network version, generation and weapon cache).

## 1.0.0-rc12 - 2026-12-12

### Added

- NEWS in the classic main menu (X): two sections, CONTENT EVOLVED (its release notes from GitHub, asked for only with
  COMMUNITY SERVICES on) and ARENA EVOLVED (this changelog and the saved message of the day). LB / RB or a click turns to the
  other one.
  Each section says where its news comes from. The COMMUNITY SERVICES page names GitHub as the fifth service.
- CAMPAIGN HUD (SETTINGS > HUD, under CUSTOM HUD): CLASSIC keeps the campaign's own HUD, AE puts Arena Evolved's HUD on
  the campaign and co-op, without the scoring pieces (the campaign score panel stays Content Evolved's). Firefight keeps
  its own HUD either way.
- Squad orders on the keypad: 5 SMART, 8 ATTACK, 2 DEFEND, 6 ENEMY, 3 FALL IN, 1 MOUNT, 4 MOVE, 7 WATCH, each a row in
  KEY BINDINGS' new SQUAD section that can be bound to another key. The keys also send the wheel's calls in multiplayer.
- Squad: a member who runs dry in a long fight gets a magazine back after 6 seconds, then one every 5 seconds; in a fight
  the squad fetches ammunition up to 12 units away, and fetches grenades too.
- DIALOGUE VOLUME (SETTINGS > AUDIO, after EFFECTS VOLUME): what the characters say (EFFECTS VOLUME turns it down too),
  apart from VOICE VOLUME (voice chat).
- PVE CAREER: Content Evolved's records, rank and nameplate in AE's menus. In CAREER, LB / RB step through the sections
  and RT opens PVE CAREER.
- Post-game XP page: SERVICE XP and CAREER XP, counted up, with a RANK UP beat. Every local player gets their own page
  (a guest sees theirs after CONTINUE), shown as a compact pane in split screen. Multiplayer games pay service XP.
- Server browser: SAVED (20 a profile) and RECENT (the last 5) folders above ALL GAMES. X saves a server or removes a
  saved one (5 seconds to undo); a saved server that is not up keeps a dimmed NOT LISTED row that joins by its address.
- Medals: players without MCC get Content Evolved's credited medal set and Arena Evolved's own 31; the medal strip and
  pane are laid out again.
- FORCE HIGHEST MODEL DETAIL (SETTINGS > VIDEO), VEHICLE CAMERA RECENTER (SETTINGS > VIEW: off keeps the vehicle camera
  where free look left it) and MARK PING SOUND (SETTINGS > AUDIO > CALLOUTS: turns the mark and call tones off).
- Game options: JUGGERNAUT MOTION SENSOR, JUGGERNAUT BETRAYAL POINT LOSS and BOMB TYPE.
- BIG TEAM offers the BTB Map Pack maps (18 community maps from the pack, plus Olympus Mons), each with BTB SLAYER and CTF, KING
  and, where the map has room for them, HEAVY games. The maps are not shipped: GET MAPS brings them from the AE servers that host
  them. The pack's Zanzibar takes the place of the Halo 2 demake's in the playlist. Arrival and Orion ship
  Arena Evolved's spawn and King hill layouts, Ancient Sanctuary its King hills.
- tools/mcc_convert has the fixes the pack's conversion needed: the scorpion headlight lens flare index (every map), Arrival's
  empty palette entries, Beryl's marine dialogue and No Remorse's glass shader, with a test.
- Dedicated servers log a health line (tick rate kept, slow frames, thread CPU, cgroup throttling); low latency mode logs
  a stats line once a minute.

### Changed

- The campaign played alone with the AI squad follows single-player rules: bodies and dropped weapons are cleared as they
  are in single player, and a cutscene skips at once, with no vote.
- Squad: a member in cover keeps it two seconds after the enemy is out of sight. Squad callouts: one speaker for each kind
  of call at a time, and a call when the team's state changes.
- Bots focus fire (an enemy a teammate just hurt is nearer the top of the list), keep out of a map's kill volumes (no
  step, drop, jump or slide into one; Fractured Peak's is deadly from the start), skip a vehicle any teammate got stuck
  in, and a lone driver stops for a gunner. The defence goes to look where a teammate fell.
- Bots in CTF: a seat is picked on the nearer of the walking goal and the flag, a stuck bot's new place is kept for
  4 seconds, and an errand for a power item that is gone is dropped.
- COMMUNITY SERVICES names both operators (ChupathingyCE's and Content Evolved's services) and asks once more anyone who
  answered the older page; one ACCEPT turns both on. community.enabled is now on by default: nothing goes to either
  operator until the player accepts the page.
- Dedicated servers: an AE team game a lone player joins gets a bot to play against (bot minimum 2 in team games;
  docs/dedicated_server.md). A rotation entry can carry a player range, `+players=8-16` (up to 128), and the hopper and
  the vote pick only entries that suit the people on the server. A short match fills up with bots to the entry's minimum.
- Servers place Arena Evolved's pickups on Search and Destroy and every Bomb gametype.
- The classic main menu matches Content Evolved's build 154 (version box, OpenGL line, no corner watermark).
- The horn sounds on human vehicles only.
- Low latency mode no longer waits when the wait would be under half a millisecond.
- The overlay no longer reads GL state back every frame (it slowed the frame on NVIDIA's threaded driver).

### Fixed

- AE SND, AE BOMB and the other built-in modes with no START choice had the stock motion sensor since 1.0.0-rc11; they
  have their 10 m sensor again (seeded gametypes' updates also run again on old rows).
- The console is typed with the system's keyboard layout, as chat is (AZERTY and other layouts typed the wrong keys).
- TOURNAMENT: CONTINUE keeps each local player's controller and profile.
- SETTINGS and GAME OPTIONS: A or X pressed before the screen had shown (on a first launch, while the game prepares
  its content) crashed the game; the press opens the row's list or the naming keyboard now.
- Split screen with HUD STYLE CLASSIC and SPLIT SCREEN HUD at SAME AS ONE PLAYER: the scoreboard was drawn but not seen (its
  rows took the one-player font); it uses the split-screen font now.
- A split-screen multiplayer match added the kill total once for each local player into the career score and score
  challenges.
- An XP card still up when a game started stayed on screen; a multiplayer game with no card held back the next game's.
- Squad MOUNT: a reset no longer pulls a member out of the seat it just took.
- The macOS and Android packages ship the matchmaking, social, credits and changelog files the desktop packages ship.
- The overlay builds on macOS and OpenGL ES.

### Known issues

- A game hosted on network version 45 (OpenCE 1.0.9) cannot be joined yet: the server browser shows it dimmed, with
  UPDATE THIS GAME TO JOIN. The next release follows that version.
- Classic menus: the main menu's chat (its GLOBAL channel) is still not confirmed to work; the Arena Evolved menus' chat
  does. An account with no emblem sees the SOCIAL page first, once: choose DONE there to reach the chat.

rc12 plays with rc11.2 and rc11.1 (the same network version, generation and weapon cache): servers can update one at a
time.

## 1.0.0-rc11.2 - 2026-12-07

### Fixed

- 1.0.0-rc11 and rc11.1 refused every MCC map ("Not enough memory to prepare its scripts"): the Content Evolved merge
  brought OpenCE's console checkpoint state (0.9 MB of the game state), which left too little room for an MCC map's
  script threads. A dedicated server with no Xbox ui.map of its own, which boots from MCC's ui.map, stopped at start
  ("the main menu's level did not load"), and a player could not load an MCC map. The game state has 1 MB more room.

### Changed

- A campaign save made by rc11 or rc11.1 does not load in rc11.2 (the game state's size changed): the mission starts
  from its beginning.

rc11.2 plays with rc11.1 (the same network version, generation and weapon cache): servers can update one at a time.

## 1.0.0-rc11.1 - 2026-12-06

### Fixed

- 1.0.0-rc11 played with stock weapons only: its weapon cache (packs/ae_content.aecache: the battle rifle, the SMGs,
  the DMR, the EVO RIFLE and the other Arena Evolved weapons, vehicle damage and Bomb) was made for the tag layout before
  the Content Evolved merge, so the game refused it, and a server whose gametype uses those weapons refused an rc11
  player. rc11.1 ships the cache made for its own tag layout (the same weapons, unchanged). The release check now
  refuses a cache made for another tag layout.
- A lobby counted down and started its game by itself before START GAME was pressed: FIREFIGHT and HOST GAME offline
  or local as soon as they opened, and a LAN, online or co-op lobby while two or more split-screen players were on the
  host and nobody had joined yet. The lobby waits for START GAME again. Content Evolved's own start of a
  game on one machine is for its classic lobby, which has no START button; it no longer runs while the Arena Evolved
  lobby is up.
- In Firefight, CALLOUTS' talking clock (and its item calls) played over Firefight's own announcer. Callouts are off in
  Firefight.

rc11.1 and rc11 share the network version and the generation, but an rc11 player has none of the Arena Evolved
weapons, so a game whose gametype uses them refuses rc11: update.

## 1.0.0-rc11 - 2026-12-06

This is the Content Evolved merge release. Arena Evolved now carries Content Evolved's campaign, co-op, Firefight, Forge,
Theater, classic HUD and classic menus as Content Evolved ships them, and keeps its own menus, multiplayer HUD and
multiplayer systems on top. Players on 1.0.0-rc10 or earlier need to update: this build and those builds refuse each other
in a game (see Changed).

### Merged

- Content Evolved by Watanoge, build-152, build-153 ("Update 0.9.1") and build-154 ("Hotfix 0.9.1b"): the campaign, co-op and Firefight with Content
  Evolved's own score, medals, skulls, randomizer, XP and rank card, nameplates and emblems; Forge updates (boarded
  vehicles, fine tune, LOCK IN PLACE); tag profiles kept as files; Theater on Content Evolved's replay engine; packed maps
  and embedded assets (zstd, lz4); the Steam client's QR sign-in and server lists; the controller button art of every
  pad; the classic menus, the classic pause menu and the classic HUD; in build-154, a Forge map's placed weapons and
  powerups that stay and respawn, no crash on Windows when a joiner receives a host's MCC map, spawns on a capture
  the flag map without flags, a campaign level after a Forge game no longer taken for Forge, SAVE MAP.. in a Forge
  game's multiplayer pause menu, F5 opening the SAVE MAP.. box before the first save, and fixes to a campaign
  level's SAVE AND QUIT. Arena Evolved's
  hook lines stay in those files and its own files keep their features.
- OpenCE builds 388 to 435, picked fixes: internet play over IPv6, co-op fixes (a script's BSP switch no longer strands
  players in the void or flips back and forth; fewer crashes when a co-op guest joins late, when a client drops or ejects
  an object outside the map and when a script sends AI to a biped), a team game on a dedicated server that goes on with one
  team's players in it, chat settings sent when a player joins, vehicle riders that stay in place and move smoothly,
  stale graphics buffers replaced when a map loads, latched buttons kept through a network input stall, a contrail that
  draws with no state, a screen effect's blur skipped in split screen instead of quitting, more than 32 permutations for
  a mod's sound, larger sound channel pools, and an audio performance hint on Android.

### Added

- CUSTOM HUD, under HUD STYLE in SETTINGS > HUD (`display.custom_hud`): OFF, CUSTOM ONLY and HYBRID. CUSTOM ONLY puts a
  map's own ammo, grenade and health HUD in place of Arena Evolved's matching group in a multiplayer game, and Arena
  Evolved's score strip and timers take the map HUD's colour while it draws. HYBRID is HUD STYLE CLASSIC with Arena
  Evolved's score strip and timers on top, in the HUD's colour. The config value `always` reads as HYBRID. The row
  greys with HUD STYLE CLASSIC.
- HUD STYLE CLASSIC and HYBRID in a multiplayer game show the game's own kill lines and Content Evolved's own medals;
  Arena Evolved's kill feed and medals do not draw there. Content Evolved's multiplayer medals and scoring always show under
  CLASSIC and HYBRID: the MP medals and scoring switches do not turn them off there, and `display.medals` is greyed.
- SETTINGS > SYSTEM > MENUS asks before it switches to the classic menus: they do not have Arena Evolved's own screens
  (MATCHMAKING, FIND A SETTING, the lobby's SHUFFLE TEAMS and BOTS rows). Switching sets HUD STYLE to CLASSIC once and
  keeps the style it replaced; the saved style comes back when Arena Evolved's menus are on again, unless it was changed
  since.
- The classic menus' ARENA EVOLVED section holds MENUS as its first row. Switching back to Arena Evolved's menus asks
  "Restart now?" first: LATER (the default focus), B and Esc keep the choice for the next start, RESTART NOW restarts.
  On Windows the restart starts the game again with the same command line; on macOS, Android and in the browser the
  game quits and has to be started again.
- STEAM ACCOUNT offers SIGN IN WITH A QR CODE on the classic pages and in Arena Evolved's menus. The code shows once its
  address checks out, a new one replaces a code that ran out, and CANCEL SIGN-IN, TRY AGAIN and BACK TO SIGN-IN are on
  the page. No address, token or account name is written to a log.
- WORKSHOP MAPS has SERVER LISTS as a fifth SHOW value: a community server's lists of maps, with OFF, LOADING, FAILED, EMPTY
  and READY states, Y to refresh and DOWNLOAD ALL. Nothing is asked unless the community services are on. A list's name
  is shown as the server sends it (printable text, length-bounded).
- WHAT'S NEW: X (F) marks every release read, and unread releases carry a square beside their version. The release order
  now counts release candidates by their number (rc10 before rc11, 1.0.0 above every candidate); before, every
  1.0.0-rcN read as equal and the badge miscounted.
- Announcer packs have a README with every key a pack can hold (announcers/README.txt). The `game.announcer` setting's
  AUTO takes the Halo: Reach announcer first when the player's MCC install holds enough of its lines, otherwise the folder
  with the most lines, and the log says which it took. Arena Evolved ships no announcer voice pack of its own.
- An IPV6 row in ONLINE > ADVANCED and in the classic ARENA EVOLVED section (`network.ipv6`). Off by default, also on
  `halo --server`: a server with no `network.ipv6` line does not listen on IPv6. Set `network.ipv6` to `true` to turn it
  on: internet play then also connects over IPv6 when the computer has a global IPv6 address.
- Controller presets: Arena Evolved's 16 stay first with their numbers, then Content Evolved's BOXER, GREEN THUMB,
  BUMPER JUMPER (CE) and RECLAIMER (CE). A profile folder written by Content Evolved moves its saved preset numbers once.
- The Windows program has version information in its file properties (Arena Evolved as the company, Halo CE: Arena
  Evolved as the product, the version from the game's own version).
- Forge for agents, for modders and AI agents, not a player feature: DEV MODE's `forge` console commands (dump, clear,
  load, maps, camera, shot, place with a hill's or marker's number, export and import of a layout as a file) and an MCP
  server (`tools/forge_mcp.py`) that wraps them, with events, volume effects, tags with spaces, a layout's gametypes and
  scale. `forge start` opens a Custom Edition map by its file name. It needs the 64-bit Linux build and DEV MODE. See
  docs/forge_agents.md.

### Changed

- A merged build is Arena Evolved generation 2: a machine that answers as Arena Evolved is held to that generation, marked
  or not. A host of this build removes an rc10 or older Arena Evolved client with the notice that a newer Arena Evolved is
  needed, and this build leaves an older Arena Evolved host the same way. Stock OpenCE, ChupathingyCE and Content
  Evolved join as before, and the OpenCE network version (44) is unchanged.
- Campaign, co-op and Firefight use Content Evolved's HUD, score, medals, end-of-level card and report. Arena Evolved's
  HUD STYLE, kill feed, records, post-game screens, medals and social game now act in multiplayer games only. Arena
  Evolved's own campaign score, its saved-game score file, the revert-cost setting and its two rows, the campaign end
  card and the campaign career XP are gone (XP already earned stays). A campaign medal's picture in the menus is MCC's
  own, else Content Evolved's, else none.
- HUD STYLE CLASSIC draws the game's own HUD exactly: the game's match clock, and COMPACT HUD, SPLIT SCREEN HUD, the clock
  block and SHORT MESSAGES act only under HUD STYLE AE and grey with a reason under CLASSIC. HUD message buttons use the
  game's pad art for every pad, PlayStation pads included.
- MEDAL STYLE has two values, CLASSIC (the medals' MCC look, what MCC was) and MODERN (what UNIVERSAL was); a saved
  config keeps working. Under HUD STYLE CLASSIC and HYBRID the multiplayer medals are Content Evolved's. Medal calls are
  spoken in every HUD style, MEDALS on or off.
- Defaults follow Content Evolved: `game.skulls` and `game.campaign_medals` on, the four randomizer switches on, co-op
  scoring individual (`network.coop_score_type` `competitive`), keyboard keycaps on, and Content Evolved's multiplayer
  medals, score panel and social match uploads off under HUD STYLE AE. Arena Evolved's control defaults stay.
- The classic menus are Content Evolved's, with one ARENA EVOLVED section for Arena Evolved's own settings and pages.
  Screens nothing in Arena Evolved's menus opens are gone (ARENA OPTIONS, NHE OPTIONS, the split-screen JOIN screen), and
  so are CHANGE TEAMS and the per-player B close in the classic pause menu. Arena Evolved's menus keep their own pause.
- The co-op scoreboard shows the AI squad's rows as player rows (no "AI SQUAD" text over the Score column), and no mark
  prompt draws over an open scoreboard.
- Tag sharing is off by default (`network.tag_share`): it gates the host, the client and the messages of both versions
  of tag sharing. A client that is told the host plays shared tags leaves with a message instead of playing the stock
  ones. A tag profile of more than 600 files, a file past 1 GB or a total past 4 GB is refused.
- Content Evolved's new requests to the community server (Content Evolved's map archive, the legacy table's fetch, the Steam lists) ask
  the community services consent, and ChupathingyCE's game list is asked only with the community services on. A password
  game or a LAN game never puts its invite in the presence text.
- A problem report redacts the home folder, the account name and the peers' addresses from debug.txt and halo.log before
  it is sent.
- A team game a player hosts ends as soon as only one team is left (`network.one_team_ends_game`, on); a dedicated server and
  a game it hosts keep going to the score or time limit (`server.one_team_ends_game`, off), and a team out of lives
  still ends it.
- SERVER LISTS needs a build that can ask the community server: in the Android build it never loads, and its page still
  says to turn the community services on.
- Theater runs on Content Evolved's replay engine with Arena Evolved's screens over it. The disk budget
  (`network.replays_budget_mb`), the disk reserve and the KEPT mark of recordings work on it as before. A recording
  made by 1.0.0-rc10 or earlier may not play: the screen says it was recorded by an older version.
- The Mac application keeps its settings, saves and logs in its own folder, ~/Library/Application Support/Arena Evolved,
  not in ChupathingyCE's (~/Library/Application Support/ChupathingyCE), which the two applications shared before. A
  Mac that used Arena Evolved in the shared folder gets its config.toml and saves folder copied into the new one at the
  first start (copied, never moved: ChupathingyCE keeps its own). The game still reads ChupathingyCE's folder when it is
  there, and never writes to it: its stock maps stand in while Arena Evolved's folder has none (no second extraction),
  and its custom_maps, maps_ce, maps_md and maps_pc folders are looked in after Arena Evolved's own, so the maps a Mac
  has for ChupathingyCE play here too.

### Fixed

- Classic menus: the main menu's FORGE lines up with the other buttons while the social column is off (it was drawn
  far to the right of the column).
- Content Evolved's XP and rank card works under Arena Evolved's menus: Arena Evolved's screens hide and give it the input,
  and A or START (finish the count, then close), B or BACK and a click close it.
- A mark on a protected map names the item by its tag name when it reads as text, else by the map's own pickup message
  (Picked up a beam rifle: BEAM RIFLE), else WEAPON, VEHICLE, GRENADES or POWER UP, never a scrambled name.
- Match films: trimming the films folder ended the game when the folder held no film (one emptied during a game) or
  memory ran out. Only what was allocated is freed now.
- Squad: a MOUNT order takes a seat that a level marine holds (never a player's, a squad member's or the driver's): the
  member walks to the vehicle and asks for the seat for up to 5 seconds. A member's time at a lip now adds up across
  run-ups, so it stops circling, and a MOVE, DEFEND, ATTACK or WATCH order or a held post no longer warps it to the
  player.
- The Firefight scoreboard's columns (Score, Kills, Assists, Deaths, Ping) have even widths; the Assists heading no longer
  touches Deaths.
- A co-op client drives the vehicles that the host's recordings fly, so a cutscene's dropship rotors, Falcons and wheels
  turn on the client too.
- Map sharing: a download reads on while its connection has more, where it took one 16 KB block a frame; a 208 MB map
  took 41 seconds in a test where it took 3 minutes 33 before.

### Removed

- The revert-cost setting and its two rows, Arena Evolved's campaign score, its saved-game score file, its campaign end
  card and its campaign career XP (see Changed).

### Known issues

- Arena Evolved's seeded gametypes are not brought up to date for a player who last started 0.7.7 or older: those
  gametypes keep their old values (nothing is lost). Players coming from 0.7.8 or later are not affected.
- Classic menus: the main menu's chat does not work yet (its GLOBAL channel); the Arena Evolved menus' chat does.

## 1.0.0-rc10.1 - 2026-12-04

### Fixed

- WINDOWS: opening CAMPAIGN > CO-OP OPTIONS ended the game. The help text of the PER PLAYER row ("50% with 3 players")
  held a percent sign that the game's text printing read as the start of a format, and the Windows C library stops the
  program on that. The sign is now printed as text, and a new test checks the format strings of the printf calls in
  the sources for such a sign. Reported with its cause and the fix by 0P3N50URC3-F0R3V3R (#22,
  https://github.com/PeterRichardsonGolf/Halo-CE-Arena-Evolved/issues/22).
- A game hosted on an @mcc or Workshop map listed the version of the game without MCC's; the listing now names the MCC
  version, as it does for any game on MCC's maps.
- The 32-bit dedicated server linked only because the compiler removed unused code; it now links without relying on
  that.

## 1.0.0-rc10 - 2026-12-01

### Added

- This build plays with the previous network version: a game of version 44 joins a host of 43 when the game is not on
  an MCC map, where 44 is needed. 43 sends exactly what 44
  sends, so a raise that changes nothing the machines send no longer splits the players. The server browser lists a
  game of 43 as any other. `network.advertise_version` (default `0`: this build's) sets the version a host says it is of.

- Text chat works in a public game a player hosts: such a game had the chat forced off on both sides (TEXT CHAT showed
  OFF while LISTING was PUBLIC, and a client that joined it from the server browser took no line and sent none). Every
  game now follows its host's `network.text_chat`: a public game a player hosts, a private or LAN game and a dedicated
  server's alike. ON still refuses lines with links, the host can still `/mute`, and each player can still hide the chat
  with `display.text_chat`. HOST RULES' TEXT CHAT row has no lock any more. Players on a build older than this one have
  no chat in such a game: it shows up once both sides update.

- The first start asks for a profile name after COMMUNITY SERVICES: NEW PROFILE (or NAME YOUR PROFILE when the one
  profile is still called Player). A name is needed to go on; "Player" is refused. The name is the one other players see
  in lobbies, on the scoreboard and in chat.
- MCC FOUND: when MCC turns up at a start after one that had none (a player who began with the disc's files and then
  installed MCC from Steam), one card says what MCC turns on. It shows once.
- A dedicated server with both `server.password` and tunnel agents (`server.tunnel_addresses`) says at start, or at the
  first refused join when the agents are found on their own, that a joiner whose real address is not known needs the
  password, and how to set the agents up (docs/dedicated_server.md).
- The pause menu of a match whose bots each have their own skill (a tournament match) shows the match's range for BOT
  SKILL, SHOOTING SKILL and MOVEMENT SKILL instead of the settings' value.
- A map that is not in the game's list (a Workshop map downloaded while the game runs) makes the list again, once a
  second, so it can be hosted without a restart.

### Fixed

- A player alone in a dedicated server's team game saw "You must form 2 teams" in the classic menus' lobby, though the
  host has no players of its own there. The lobby now says "Waiting for another player" until a second player joins;
  with two or more players the team lines are as before. (The AE menus' lobby already said how many players it waits for.)
- The game's console kept a line with a password (`rcon`, `sv_password`, `sv_rcon_password`, or `sv_set` or `config` of a
  password's, key's or token's setting) for the Up key. Such a line is run and not kept, in any case and with a tab or
  quotes between the words; the server's web console does the same.
- A game with a password could be joined without it by its address: a join by address from the internet (or a rejoin by
  address) carried no password and was taken. The host now refuses it with the password message, and the player is told
  to join from the server browser or the invite link. Joins from the local network and through internet play work as
  before, and so do games without a password.
- A host that says it is of version 43 (`network.advertise_version`) lets a machine of 43 in on a map that is not
  MCC's; it now keeps each machine's version, refuses one below what the current map takes, and when its map becomes
  an MCC map drops a machine of 43 with the message that it needs to update, instead of leaving it in a broken game.
- A game with a password behind a tunnel agent (`server.tunnel_addresses`) judged every joiner by the agent's
  address; it now judges the real address of the joiner, and one whose address is not known needs the password.
- The text chat setting's help in config.toml still said the chat was off in a public game a player hosts.
- A host answered every game search sent from outside the client's port, as often as it came. A search from an internet
  address is now answered at most six times a second (200 a second in all), so a host cannot be turned on an address
  that a search names as its source. The local network's and internet play's searches are answered as before.
- A dedicated server built for the 64-bit server target stopped at the link (four window and folder functions the
  game's files call were missing in the server's stand-ins); it links again.
- STEAM ACCOUNT's MCC FILE STATUS said HERE for an MCC file it has; it says DOWNLOADED.
- The post-game report's WEAPON OF CHOICE showed a weapon pack's internal tag name (such as BATTLE_RIFLE_BULLET_IMP);
  it now shows the weapon's name, the same one the bots' records use.
- A dedicated server listed in the community list counted its bots as players, so a game with bots could read Full in
  the server browser while people could still join. The listing counts people.
- Behind a tunnel agent, one refused GET MAPS request silenced every other player's for 20 seconds (they all share the
  agent's address); refusals are now kept per connection. A GET MAPS request with no answer says the server did not
  answer.
- A join that the host hangs up on before it answers says THE SERVER HUNG UP instead of waiting; a game left early
  writes why in the log.
- Match films named a weapon pack's spawn weapon by its tag (dmr for the Evo); they now use the pack's name (evo_rifle).
- The bot vehicles setting's help said what 1 does: bots take seats on every map, and drive on Blood Gulch only.
- ANDROID: the game image's room is 224 MB (about 34 MB to grow), still below a Shield TV's code cache.
- ANDROID: the game asked the kernel for the time hundreds of thousands of times a second; it now reads the clock
  without entering the kernel. Two-player split screen on a Shield TV went from about 12 to 23 frames a second. Found,
  fixed and tested on a Shield TV by ZeBadger (#21).

## 1.0.0-rc9.1 - 2026-11-29

### Fixed

- The mouse's sensitivity (and the other settings kept per player: FOV, HUD, crosshair) went back to the defaults in a
  later game of the same session, while the menus still showed your own values: a game's end leaves player 1 without a
  profile, and a game started without passing the main menu, the lobby or SETTINGS played with config.toml's values.
  Every game's start now takes player 1's profile, the one used last
  (#16, https://github.com/PeterRichardsonGolf/Halo-CE-Arena-Evolved/issues/16).
- A dedicated server's match films had the bots' position rows in its first game only: a server keeps its bots from game
  to game, and their film lines were not started again. Every game's film now has every bot's rows.
- A dedicated server playing MCC maps held every map's texture pixels in the game's memory, which it never draws; a long
  rotation could fill that memory and fail a map load. A dedicated server now keeps no texture pixels (about 120 MB less)
  and logs the memory left at each map load ("xbox heap: map ...").
- ANDROID: the app stopped at start-up on every device ("cannot load the game image"): the game image had grown past
  the room the app keeps for it. The room is now 192 MB, and the build fails when the image does not fit it.
- ANDROID: an Nvidia Shield TV was not taken for NVIDIA hardware (it names its chip only "tegra") and got the settings
  for an unknown chip; its driver also drew characters and vehicles as streaks across the screen (it dropped a minus
  sign in the skinning programs, which now subtract from zero instead). Found, fixed and tested on a Shield TV by
  ZeBadger (#18, #19, #20).

## 1.0.0-rc9 - 2026-11-26

Most of what is new here is a TESTING feature: Forge, Theater, the AI squad's orders, item sets, joining Content Evolved
hosts. They are marked TESTING in the menus. Play them and tell us what breaks: bugs at
https://github.com/PeterRichardsonGolf/Halo-CE-Arena-Evolved/issues, ideas at
https://github.com/PeterRichardsonGolf/Halo-CE-Arena-Evolved/discussions.

### Added

- FORGE (testing, Linux 64-bit only), Content Evolved's map editor behind an AE door: build on a map from the main menu.
  Fly as the Monitor, place, move, turn, copy and delete objects, set which gametype an object is for, save the map under
  MY MAPS and play it. Kill and damage volumes, gravity, one-way walls, fog and the players' body per map; enemies and
  friends with a route, a patrol area and respawns; Firefight markers and resupply racks. Other builds show COMING SOON.
  Playing Forge with others is not in this release.
- ITEM SETS (testing): a set carries its own weapon, vehicle and enemy settings, and YOUR BODY: play a campaign level alone
  as another body when it fits, with its HANDS and MOVEMENT. HOW SETS PLAY shows what a level will take from a set;
  campaign swaps (weapons, enemies, ranks), a picker in the campaign lobby, and an ITEM SETS tab in MAPS & MODS.
- THEATER (testing): a hint bar that names the keys of the view you are in, and an empty list says how to turn recording
  on (it is off by default).
- CROSSPLAY (testing): AE joins a Content Evolved host's Firefight games.
- A join that lands while a server changes map is tried again by itself, up to 3 times 4 seconds apart, instead of
  stopping at "the game is closed".
- network.leave_on_tag_mismatch (off by default): leave a Content Evolved host's game, with a message that says why, when
  its tags are not the ones on this PC. Off, the game plays on and says so.
- CAMPAIGN > FORMATIONS: the AI squad's automatic formation on or off.

### Changed

- AI SQUAD (testing), ORDERS REWORKED: an order now stands until you give the next one; the squad no longer comes back to
  you on its own. One member takes point and the others move with him in a wedge. On the wheel in a campaign: MOVE, ATTACK,
  DEFEND and WATCH send the squad to the place you point at, MOUNT puts it in a vehicle's seats (the gun first) and gets it
  out again, FALL IN calls it back to follow you. A member sent to a vehicle on its roof turns it over first. In a fight the
  squad goes to the ordered place first, then fights around it, and keeps short-range weapons for close targets.
- AI SQUAD (testing): a squad member on a vehicle's gun now takes enemies all the way round the vehicle, not only those in
  front of where it last aimed. A bot on a vehicle's gun, in multiplayer too, holds its fire for the vehicle's driver only.
  The squad stays a testing feature: it follows, boards and fights, it does not yet clear rooms or move as a tactical team.
- MAPS & MODS: its pages sit behind a tab strip.

### Fixed

- A sound that started outside the level's bounds could read past its data.
- The map and gametype pickers no longer freeze when their saved folded-sections file ends in a lone carriage return.
- Custom Edition maps' wide bitmaps are no longer drawn flat after several maps have been played.
- Changing the player font no longer gives it the wrong digits.
- Blood drops no longer use another map's particle after a map change.
- A crash whose report hangs now ends the game or server within 10 seconds.
- MY PLAYLIST no longer freezes on BACK after a held song was taken out of the list.
- A service record no longer starts over when a custom map's name or a weapon's name holds a line break or "|".
- The first career read no longer freezes on an unfinished game with a control character in its profile name.
- A bot nav file with unended routes can no longer push the route planner past its table.
- MCC maps whose HUDs share huge sprite lists no longer stall the load.
- Servers: network.events_token and community.key are kept out of the log and out of console answers like passwords (a
  console line that set the token wrote it whole to the server's log), and a server hook that sets a secret setting no
  longer logs its value. A script that reads them back now gets "(set)" or "(none)".
- A saved map whose preview picture is damaged is refused instead of being read.
- AI SQUAD: an enemy called out at the end of one level is no longer the squad's target in the next.

### Known issues

- FORGE is Linux 64-bit only and for one player; its network play, and the rest of the editor's pages, come later.
- CROSSPLAY: a Content Evolved host's Firefight games can be joined; its co-op games (with the randomizer or skulls) cannot
  yet. The game says so when it refuses.
- BOTS in CAPTURE THE FLAG reach the enemy flag less often than they did before 1.0.0-rc5, most of all on big maps. We are
  looking for the cause.
- AI SQUAD: no member drives a vehicle yet; a member may stand in a dropship's bay instead of sitting; a member does not
  take a seat a marine already sits in; on some terrain (rocks, ledges you jump up) a member finds no way to follow you
  or to reach an ordered place. With the AI squad on, an item set's YOUR BODY does not play (it plays in a level played
  alone).
- FORGE: a saved map's picture in MY MAPS is a blank grid.
- ITEM SETS: a body or a weapon that a set adds shows no stowed weapon (BACKPACK WEAPONS) until their places are
  measured for such models.
- THEATER plays a recording without sound.

## 1.0.0-rc8.1 - 2026-11-26

### Fixed

- A dedicated server behind a firewall that drops connections to Steam, instead of refusing them, did not show in the
  server list: a request to Steam made at start waited minutes to connect and held up the server's listing. Every
  connection now gives up after 8 seconds when nothing else limits it.

## 1.0.0-rc8 - 2026-11-25

### Added

- REJOIN AFTER A DROP: a guest whose connection to a game is lost, with no kick, ban or restart from the host, goes
  back to the menus and joins the same game again, up to 3 tries in 30 seconds, with a "Reconnecting" dialog whose one
  choice stops it. When no try gets back, the lost-connection error shows as before. network.rejoin_after_drop (on by
  default) turns it off.
- A pack map (a file@pack map) whose version on your machine is not the host's is fetched from the host and played
  beside your own file, which is never touched. At most 3 copies of a map are kept. With DOWNLOAD MAPS off the join says
  why it was refused.
- SETTINGS > HUD > RETICLE: MARK PROMPT LOOK (FULL, SOFT, FAINT) fades the button and word that show over what a mark
  would act on, and MARK PROMPT PLACE (BESIDE, BELOW) can keep them under your crosshair. Both are as before by default.
- CAMPAIGN in the AE menus covers what Content Evolved's own menus offer: SKULLS (all 40, with the first-time questions),
  SCORING, CO-OP OPTIONS, LOAD GAME, the mission list with your best run and par, the end-of-level card, and a CAMPAIGN
  group in SETTINGS.
- RANDOMIZER: AI REPLACEMENT, AI WEAPONS, WEAPON PICKUPS and PLAYER LOADOUT (with AE's weapons and an item set's), eight
  saved setups, and GO CRAZY for a wilder mix.
- FIREFIGHT on the main menu: its lobby, its rules, MAP CONTENT and OBJECTIVES. A host's rules go to every player in the
  game.
  Firefight copies its enemies, ships and weapons once from the Xbox campaign maps: a PC with only MCC's maps shows
  NEEDS THE XBOX MAPS on its card until they are installed.
- DAILY CHALLENGE: one set run a day, kept on this PC, with a local leaderboard. Online boards are off until you turn
  them on in SETTINGS; when the server does not answer, the challenge says so and plays offline.
- THEATER (beta): record your games, then watch them from the main menu: each player's own view, behind the player, a
  free camera and a cinematic camera, pause, speed, skip and a fast seek. Recording is off until you turn it on.
- Split screen: each player's HUD and field of view fit their own part of the screen; on a 21:9 or wider screen two
  players sit side by side.
- CAREER: skill rank and career rank pictures, and challenges that give career XP. MCC owners see MCC's own pictures.
- Steam Controller: rumble.
- AI SQUAD: they no longer throw a grenade while a teammate is near where it lands or in its path, and a vehicle
  gunner no longer holds fire for its own driver. Bots in multiplayer team games follow the same grenade rule.

### Changed

- The AE menus remember the size and spacing of each letter they draw instead of looking them up in the font every
  frame: a screen with a lot of text, such as a first-start page or a notice, costs about a tenth of the time to draw.

### Fixed

- In a recorded game, bots move, aim and animate as they did in play (they stepped and switched animations). Games
  recorded before this keep the old look.
- The post-game and CAREER screens fit a 4:3 screen: their footer and help line no longer run off the right edge.
- AI SQUAD: members follow you over the pipes leaving the cryo bay instead of crouch-walking into them.
- With the AE menus on, the game no longer runs slower on NVIDIA graphics once the menus have been shown: the menus
  read the graphics state back every frame, which made the driver give up its faster threaded mode for the rest of the
  session. A campaign level could take more than twice as long to draw.
- The first join right after a dedicated server restart no longer fails when the server is still hashing its map list:
  the first guest is kept waiting while the list is made.
- SETTINGS > VIDEO: a TARGET FRAMERATE value its list does not have shows as itself, not as a nearby entry.

## 1.0.0-rc7 - 2026-11-24

### Added

- AI SQUAD: SMART tap. On a vehicle with a free seat the nearest squad member says "on it" and mans it, the gunner's
  seat first; tap it again and it gets out. On a weapon on the ground the nearest member picks it up. On your own
  DEFEND, WATCH or GOING point it cancels the order and they follow you.
- AI SQUAD: in a fight while you stand still, squad members step into cover near you, half cover first, and shoot
  from there.
- AI SQUAD: REGROUP brings the squad to its spots and waits for them for at most 10 seconds. A member left far behind
  for 30 seconds says it is catching up.
- Workshop missions start with your AI squad when CAMPAIGN's AI SQUAD is set.

### Changed

- AI SQUAD: indoors your squad follows your own path in single file and jumps and crouches where you did. Outdoors
  each member takes its own spot behind and beside you, apart, never in front of your aim, and moves when you do.
- TARGET FRAMERATE and FRAME RATE LIMIT adjust together with V-SYNC off: a target above the limit raises the limit to
  it (your own limit comes back when the target goes down or OFF), and a limit set below a target brings the target
  down to fit (OFF under 60). FRAME RATE LIMIT in the classic menus has 90 and 100 too.
- A dedicated server's rotation holds up to 256 entries and 16384 characters (it was 128 and 8192).

### Fixed

- AI SQUAD: squad members cut off by a low barrier you jumped (the pipes leaving the cryo bay) follow you over it in
  both directions, and none stops on top of it.
- AI SQUAD: a squad member stuck indoors behind a barrier or out of reach is brought up behind you, after 5 seconds
  out of your sight or 10 in it; never in a fight or in a vehicle.
- Ragdolls: a body lying on flat ground no longer turns slowly on the spot for up to ten seconds. A joint put back
  within its limit moved only its lower part, which pushed the whole body; both parts now move by their share.
- Ragdolls: an AI's body thrown by a grenade or another blast no longer flies out of sight, which made it seem to
  vanish. It now flies at most 6 wu a second, still turning; a player's body and EXAGGERATED keep the whole throw.
- A Workshop campaign's model of more than 43 nodes draws whole: Canyon Plus's brutes were stretched out of shape.
- A dedicated server given a rotation that is longer than config.toml keeps once written back no longer saves it
  cut off mid-entry: it plays the new rotation for that run, leaves config.toml as it was and says so in its log.

## 1.0.0-rc6 - 2026-11-24

### Added

- CALLOUTS: ITEMS + COUNTDOWN (SETTINGS > AUDIO), a talking clock of the time left in a game with a time limit: a beep
  and "five minutes" 5 minutes before the end, "one minute" at 1 minute, "thirty seconds left" at 30 seconds, then
  "ten" to "one" on the last ten seconds, in the callout voice, with the item calls as ITEMS has them. No countdown
  calls in a game without a time limit or in Infection. ITEMS + CLOCK, Halo 1: NHE's count of the minutes played, stays
  as it is. CALLOUT DETAIL MINIMAL says the countdown's words only, without beeps or "ten" to "one".
- CAMPAIGN > AI SQUAD: a squad of allied Spartans, played by the game, joins each Halo CE campaign mission you start
  alone; left / right on the row choose how many. They follow you, fight beside you, take the Warthog's gunner seat
  when you drive, go for a weapon on the ground or their second weapon when theirs runs dry, and come back after a
  death. The fireteam orders (FOLLOW, HOLD, REGROUP) work on them. Split screen, Workshop campaigns and CONTINUE from a
  saved game play without the squad for now, and the screen says so on those rows.
- CAMPAIGN > SQUAD GEAR: what the squad carries. STANDARD is each level's usual weapons, AE is the AE weapons, a
  primary and a sidearm for each member.
- CAMPAIGN > PLAYER DOWN, with AI SQUAD on: CHECKPOINT (the default) is co-op's rule, where a player comes back only
  beside another player and the game goes back to the last checkpoint when no player is standing. RESPAWN brings a
  player back beside anyone standing, the squad included, within 10 seconds.
- CAMPAIGN > AE WEAPONS: swaps a share of each level's weapons, and the enemy's, for AE weapons. Co-op guests need the
  weapon cache.
- CAMPAIGN > SKIP TRAINING: alone on EASY or NORMAL, THE PILLAR OF AUTUMN skips its training (the look test, the HUD
  check, the tutorial prompts and the first-contact scene) and starts with a short wake-up. Set INVERT LOOK in
  PROFILES, as the look test no longer asks.
- A Workshop campaign map whose scripts the game had to switch off says so on the HUD as the mission starts ("N of
  this map's scripts were switched off; the mission may not play correctly"), instead of failing with no word.
- Steam Controller (2026): CONTROLS > CONTROLLER names its buttons as the maker does. EXTRA BUTTONS gives L4, R4, L5,
  R5, the right trackpad click, the Steam button and quick access a button each; a new TRACKPAD section holds TRACKPAD
  AIM and TRACKPAD SENSITIVITY; the controller's connection and battery show on the SETTINGS card, and a notice says
  when its battery is low. While Steam Input drives the controller, the rows Steam's layout owns are greyed with the
  reason. On Linux, when the system has not given the game access to the controller, a note says how to fix it.
- Dedicated servers log a medal that could not be sent to a player's machine ("medal: ... NOT sent to machine N").

### Fixed

- A campaign or Workshop map that turns down the AE weapons no longer crashes the game as it loads.
- A map of many tags (a large Workshop campaign map) no longer turns down the AE weapons as "tag table full"; the
  weapons' tags fit after the map's however many it has.
- A fuel rod or a flamethrower on a player's back (BACKPACK WEAPONS) sits right: the fuel rod lies flat across the back,
  centred, as the rocket launcher does (its side stood out from the back), and the flamethrower lies across the back
  as a rifle does (it hung below the hip).
- Ragdolls: a dead elite's legs lie still. Its leg's second joint below the knee was held by nothing, so the foot
  swung round it and the body kicked, crept or spun on the ground for up to ten seconds; it now bends as a knee does.
- The Steam Controller (2026) connected over Bluetooth gets its trackpad aim, grips and gyro like over its USB receiver.
- CONTINUE on a matchmaking game's results goes back to MATCHMAKING on its playlist (the next game's lobby) again;
  the main menu could open first and keep it from coming back.
- Medal pictures show on Linux with MCC from Steam: they were read only from a `Data/UI` folder, and Steam's
  install there names it `data/ui`, so every medal was shown by its name alone.
- In network games, a mark's clearing sent by the host and every wheel call and answer a guest makes (OK, NEVER MIND,
  DIBS, CANCEL and the call wheel's calls) reach the other players again: the weapon cache's messages no longer take
  them. Both ends need this version.
- A lost connection now says "The connection to the server was lost." (or to the host), not that the LAN game closed
  down.
- Bots allow for an arcing projectile's fall at every level: with the fuel rod gun they aim above you by its drop
  (about 5 units at 25 units off, 14 at 40), so its rods reach you instead of landing short.

### Changed

- Every built-in AE gametype now has FALL STUN off (a hard landing no longer locks movement and jump); Halo 1: NHE's gametypes
  and CLASSIC COMP keep it on. Gametypes you saved or edited keep the FALL STUN setting they were saved with; JUMP stays 120% in the AE gametypes only.
- TARGET 60 FPS is now TARGET FRAMERATE (VIDEO > PERFORMANCE, and SPLIT SCREEN's own): OFF, 60, 90, 120, 144 or
  DISPLAY (your screen's refresh rate). It lowers the 3D picture's resolution while the game runs slower than
  that and never limits your frame rate (FRAME RATE LIMIT does); it aims no higher than V-SYNC or FRAME RATE LIMIT lets frames go. Your earlier
  setting carries over: ON as 60, OFF as OFF.
- Bots against a jumping target: while you are in the air, RECRUIT and EASY bots do not lead you, NORMAL bots lead you
  half as far along the ground and not up or down, HEROIC three quarters; ELITE and up as before. A side jump dodges a
  rocket or rod from the lower levels. HEROIC and up now lead a moving target by the shot's whole flight (a fuel rod
  takes about 1.6 s to 25 units), where the lead stopped at 1 s before; RECRUIT, EASY and NORMAL keep the 1 s.
- Callouts: CALLOUT DETAIL is STANDARD by default (was VERBOSE): an overshield and camo coming up together are said as
  one line, and three items or more by their kinds, instead of every item named. A detail you picked yourself stays.

## 1.0.0-rc5 - 2026-11-22

### Added

- CHANGE MAP lists a map held in several copies once: the Steam Workshop item when it is installed, else the stock or
  community file, else our converted copy, else the CE+ X copy. Each row has a chip saying which copy it is (WORKSHOP,
  STOCK, COMMUNITY, CONVERTED, CE+ X) and, when there are more, "N VERSIONS". LEFT / RIGHT on the row choose the copy to
  play; START lists every version as a row of its own. The hoppers and servers still play the files they name.
- SINGLESHOT BR: AE's battle rifle firing one round a pull, in the look of the CE Digsite Multiplayer maps' battle rifle:
  the battle rifle's damage, spread, aim assist, bullet, 36-round magazine, tracers, HUD, reticle, sound and 3x zoom.
  Three rounds break a full shield and the fourth to the head kills, in 1.60 s (the battle rifle: 1.53 s). On the CE
  Digsite Multiplayer maps the map's own battle rifle is the SINGLESHOT BR, and DIGSITE BIG TEAM starts with it. It has
  its own rows in the loadouts, HUD > RETICLE > WEAPONS, the kill feed, medals and bot records. Weapon cache serial 11.
- On the CE Digsite Multiplayer maps the battle rifle and the EVO RIFLE wear a Digsite look; the PROTOMAG fires with the
  Digsite pistol's own sound on every map.
- PROFILES: EXPORT PROGRESS and IMPORT PROGRESS move a profile's progress (career, service record, bot records) to
  another PC, with a plain question before each step and an undo.
- The post-game lobby: after a game the players stay together, vote on the next one or take REMATCH (SAME AGAIN), and
  see who left. MY PARTY holds your party's bots, recent players and the search line in one panel, in the PARTY
  manager and under the matchmaking panel.
- Each playlist remembers its last maps and skips them in its picks and votes while enough others remain.
- The 4v4 social playlists (TEAM SLAYER, TEAM OBJECTIVE, ACTION SACK) add the Pro Edition and NHE Map Pack Workshop
  maps, and Hiatus.
- A new gametype option, FALL STUN (GAME OPTIONS > SPARTAN): ON is Halo CE's, where a hard landing freezes you for a
  moment, with no moving or jumping. OFF keeps the landing's animation and sound but never freezes you. Fall damage is
  unchanged and stays the FALL DAMAGE row's. The host's choice reaches every player, and a dedicated server reads it
  from the gametype.
- Two new gametype options, GRAVITY and PLAYER SPEED (GAME OPTIONS > SPARTAN), each 50% to 200% of the map's own, 100%
  by default. GRAVITY pulls on players only: less of it floats your jumps higher and lands your falls softer, while
  grenades, vehicles and bodies keep the map's gravity. PLAYER SPEED is how fast players move on foot, and a carrier's
  speed goes on top. The host's choice reaches every player who runs this version or later; players on older versions
  move as the map has it. Bots jump and run by them too: a higher jump lets them across gaps they could not reach,
  a lower one keeps them off jumps they would miss.
- AE weapon spawners (GAME OPTIONS > WEAPONS > AE WEAPONS): the map's weapon spots play from a weapon set, CASUAL, COMP
  or BTB (AE WEAPON SET), with their own timers, and two weapons the map lays side by side are one spot. A new row,
  WEAPON SPAWNS, picks how the spots look: RACKS (the default) shows a hologram of the coming weapon filling as its
  timer runs, with power weapons on pads; CLASSIC puts plain weapons on the ground, each spot with one weapon on a
  fixed timer, as in Halo CE; CLASSIC + HOLOGRAMS plays as CLASSIC and shows the hologram of a spot's weapon filling
  on its spot while it is away. On RACKS, walking over a rack's fresh weapon while holding the same one gives no
  ammo: the fresh one stays for the next player (hold the action button to swap for it); on both CLASSICs, and from
  any weapon a player dropped, the walk-over refills as in Halo CE. The host's choice reaches every player. A hologram lies where its weapon lay, on the
  ground, and stays in view up to the edges of the screen and its range.
- AE weapon spawners: a new round of a rounds game puts every spot's weapon back at once; WEAPON RESPAWN and Practice's times now apply to the spawners too, and a map item's time kept in its
  item collection counts as the map's own; holograms cover every spot on a big map.
- RANDOMIZE (GAME OPTIONS > WEAPONS, with WEAPON SPAWNS on RACKS): EVERY GAME (the default) gives each rack one weapon
  of its class for the whole game, drawn as it starts, with the racks of a class holding different weapons while there
  are enough; EVERY ROUND draws them again each round; EVERY SPAWN draws a new weapon each time one returns.

### Changed

- JUMP is now JUMP HEIGHT (GAME OPTIONS > SPARTAN): its values are how high you jump, 50% to 200% of the map's own
  jump, where they were the jump's speed. A gametype keeps its jump as it was: the old 120% shows as 140%. Bots read the
  map's own jump and gravity, so on a map with a higher jump than Halo CE's they jump to match.
- Bots jump by the gametype's JUMP HEIGHT. In a hosted game they jumped as the map has it while the players jumped by the
  row, and their routes counted on the players' jump.

- SHOOTABLE GRENADES: a grenade lying on the ground takes a real hit. It can be shot once it has lain 1.5 s, and goes off
  at 18 damage: one battle rifle burst, or two EVO RIFLE or DMR rounds. Its damage is forgotten 3 s after the last hit.
  A thrown grenade still goes off at one round, and the shooter gets the kill.

### Fixed

- Stock maps show MCC's own sharp map pictures when MCC is installed, and small map pictures are enlarged smoothly.
  CHANGE MAP's folders show a picture of their first map, and a Workshop card shows its picture in the 16:9 frame.
- MAPS & MODS > INSTALLED: SHOW CUSTOM EDITION lists only Custom Edition maps; a new SHOW COMMUNITY lists the
  community Xbox maps; the source line names the map's real folder.
- AE TOURNAMENT no longer slows down at 4K while a playlist with many Workshop maps has focus.
- A guest waiting for the host's map list while joining is no longer dropped as an empty seat.
- The PROFILES Spartan preview keeps his feet whole while he walks and turns.
- Imminent: bots jump off the rocket bridge to the middle floor and down from the tower instead of standing stuck.
- H2 Foundation and H2 Ascension leave the social playlists for now.
- The battle rifle, DMR, EVO RIFLE, carbine, SMGs, COMBAT AR and needler no longer leave blood and a flesh sound where
  they hit hollow metal (as on Foundation's floors): they spark as on metal.
- A power weapon a map layout places on another item's spot (Foundation's sword and brute shots) shows its own name and
  icon over its waypoint, not the spot's old item's.

## 1.0.0-rc4 - 2026-11-21

### Added

- Joining a server whose game is on a Workshop map you do not have now waits while Steam gives you the map (when STEAM
  ACCOUNT is signed in), then joins the game in progress. Before, the join was refused. The server keeps your place for up
  to 15 minutes. If Steam cannot give the map, the join is left with the reason.
- The new Steam Controller (2026) is supported natively: its right trackpad aims like a mouse (SETTINGS > GYRO:
  TRACKPAD AIM and TRACKPAD SENSITIVITY, on by default for this controller unless you chose otherwise), its four back
  grips (L4, L5, R4, R5) can each be bound in BACK PADDLES, its Steam and quick access (...) buttons can be bound there
  too, and its gyro aims as other pads' gyros do.

### Changed

- Gravity hammer: its blast throws everyone within 1.5 units of it away from the blast (a player at 4.2 units a second,
  vehicles and items by their own weight), the same near and far; the one who swings is never thrown. The blast's damage
  falls from 104 in its core to 33 at its edge (1.92 units from a player's centre), so the blast alone no longer kills;
  a fire swing also lands the hammer's melee blow (175) on the player it hits within 2.8 units, and the melee button waits
  out the swing's cycle. Weapon cache serial 8.
- Gravity hammer: its reticle turns red where a swing kills (about 2.7 units ahead, 14 degrees to a side), as the
  energy sword's does for its lunge.
- Menus: the map lists (CHANGE MAP, MAPS & MODS) are rebuilt only when a map folder or the Workshop changed, so these
  menus open and scroll faster.
- Social playlists: Gemini is out of the hoppers until bots can play it.
- Ragdolls, MIXED: a body killed by a shot either goes limp at once or plays its death animation and goes limp partway
  through it, about half each; a blast, melee, vehicle or fall kill always goes limp at once.
- MCC maps load faster: checking a map's sounds in Custom Edition's sounds.map reads each sound once, not once for each of
  its permutations. `debug.txt` gives each resource step's time (selection, checksum, identity).
- MAPS & MODS > INSTALLED: DELETE on a Workshop map says MAPS & MODS > WORKSHOP gets it again, and a second Workshop DELETE
  waits until the first removal ends, so its notice names the right map.
- MAPS & MODS > WORKSHOP collections: on Windows, GET shows the free space on the maps drive.
- A collection's GET downloads only Halo 1 multiplayer items of MCC's Workshop, as the join fetch does.
- A server's Workshop maps taken from Steam are now counted per server for the whole run: at most 12 maps from one server
  address and port, however often you reconnect (the 1 GB limit already worked this way).

- MAP CONVERTER: converted copies of community maps now keep every tag the map ships, such as its own weapons, projectiles,
  damage, item collections, bipeds, vehicles, physics and globals, instead of swapping in stock ones, so a map's custom
  shotgun or plasma rifle plays as its author made it. A stock tag is used only where the map's own cannot be built, and each
  one is listed. A conversion stops, instead of giving a pistol, when a weapon cannot be recovered from the source map.
- MAP CONVERTER: a new check compares a converted map with its source, tag by tag, and fails on any missing tag, changed
  reference or changed value.

### Fixed

- A crash when a blood drop, a scorch or a bullet hole landed in a gap of a map (outside every part of its structure):
  that mark is not made now.
- The SERVICE RECORD opened from a player's card in the post-game report no longer stays over the next game.
- Map pictures are shown whole, never squashed or cut, in the tournament lobby, the map vote, CHANGE MAP, MAPS & MODS,
  the server lobby and the PC menus: a picture of other proportions than its box (a Workshop map's 16:9) has the rest
  of the box filled with its own middle, darkened.
- A TEST RUN launch hosts the map it names: a map step pressed while the launch waits is dropped.
- On the Workshop pack CE Digsite Multiplayer's maps, the pack's own talking timer (a time callout every minute),
  powerup navpoints and flashlight taunts no longer run. Arena Evolved has its own item timers and waypoints.
- MAPS & MODS > files: a found file's FROM now shows the folder it was read from (such as MCC's own `halo1/maps`), not
  an internal lookup name like `d:\mcc_maps\_shared\`.

## 1.0.0-rc3 - 2026-11-19

### Added

- `debug.txt` says once when a vehicle appears after a game's start that is not a map vehicle's respawn (a script or a mod
  put it there; the respawn does not track it), and docs/gametypes.md has a note for map makers.
- MAPS & MODS: a main menu row after MULTIPLAYER (it shows DOWNLOADING n while a map installs) and SETTINGS > SYSTEM > FILES >
  MAPS & MODS open one screen with five pages under a tab strip (LB / RB, Q / E, a click): INSTALLED (every map this PC has,
  with SEARCH, SHOW and SORT, a card per map, and A for the options: create a game on it, move it to a folder, open its folder,
  delete it after a confirm that starts on CANCEL), REQUIRED FILES (what Custom Edition and MCC maps need, found or missing,
  with a door to each), BROWSE CE MAPS, WORKSHOP and MODS. The screen reopens on the page used last.
- BROWSE CE MAPS: search, filter and install Custom Edition maps from a community map archive. It is off until the player
  says yes on a first-use card that names the two hosts it contacts; a map is kept only when its size and fingerprint match
  the archive's signed list. A download shows its percent in the list and a bar on the card and can be cancelled; an archive
  that does not answer and a drive with no room each say what is wrong and what to do. SETTINGS > ONLINE > MAPS > MAP ARCHIVE
  turns it off again.
- MODS lists the mods in load order with check boxes: A turns one on or off, Y moves it in the order (up and down, A puts it
  down, B puts it back), X finds new mods, and a mod that loads on the wrong side of one it names says ORDER. Mods play as
  soon as the page is left. MODDED DISC is on this page too (it stays in SETTINGS) and says when the game must restart.
- WORKSHOP maps are listed on the WORKSHOP page of the same screen; its TYPE chips are a SHOW row there, and its card fits a
  4:3 window (the picture over label and value lines, no clipped fact column).
- DEV MODE: `menu maps [<page> [<state>]]` opens MAPS & MODS on a page in a state from made-up data (no map folder read, no
  file changed, nothing sent to the network); the TEST RUN list maps-hub-10x covers every page and state.
- Split screen join in progress: a pad of the PC with no player presses START in a multiplayer game and gets a PLAYER n card (A
  joins, B cancels); the pause menu's ADD PLAYER brings the next free pad in and REMOVE PLAYER takes this player out, the others'
  views filling the screen. The host's JOIN IN PROGRESS: SPLIT SCREEN (GAME OPTIONS, MATCH) decides: on in the casual and Big
  Team gametypes, off in AE COMP, the drills and TRAINING; a machine that already has a player in the game is refused by the
  host when it is off, and by an AE TOURNAMENT match. A full local game's last bot gives its place up. Nothing new is sent: the
  request is the one a player added in a lobby makes.
- PLAYER MODEL, a host option (GAME OPTIONS, SPARTAN; off, STANDARD, by default; not offered in AE COMP, CLASSIC COMP or TRAINING
  gametypes): every player, bots too, looks like the biped of a biped pack (packs\\ae_biped_1 to 4.aepack). A biped is
  offered only when it holds the weapons the map's weapons need, has the stock player's seats and is near its size; its shield,
  health and jump stay the game's own. A machine must have the same biped packs as the host to join such a game.
- Security: a host could stop the game of every player who joined it with messages naming more players for one PC than it has; such a player is now refused and logged.

- WORKSHOP > SHOW: COLLECTIONS: the Workshop collections the offline playlists play (Social Map Pack, Pro Edition) and the
  others that hold a map of this PC, each with a tile of its maps' pictures, how many of its maps this PC has and what the
  rest weigh. A opens one: GET THE n MAPS NOT ON THIS PC queues every missing map (they keep coming while you play), REMOVE
  FROM THIS PC takes away the ones the game downloaded (a folder copied in by hand stays), and each map has its own row.
  Sizes and titles need STEAM ACCOUNT's sign-in; signed out the page still counts what this PC has.
- Joining a server that plays Workshop maps this PC lacks: when signed in on STEAM ACCOUNT, the game gets the server's
  Workshop maps from Steam as it joins (the game's own map first, at most 12 a server, 1 GB a server, inside DOWNLOAD
  LIMIT), says so in the chat line, and shows the game's map in the lobby's DOWNLOAD card. It never opens STEAM ACCOUNT or
  asks for a sign-in on its own: signed out, it says what to do. SETTINGS > ONLINE > MAPS > WORKSHOP FROM STEAM (on by
  default) turns it off.
- MAPS & MODS > INSTALLED: DELETE on a Workshop map the game downloaded removes it, as REMOVE FROM THIS PC does; a Workshop
  map copied in by hand says NOT DOWNLOADED BY AE, and with STEAM ACCOUNT not opened yet, OPEN STEAM ACCOUNT FIRST.
- Linux downloads: SDL3 with libusb and a udev rule, so a Switch 2 Pro Controller on USB works without Steam.
- Network extensions: an Arena Evolved machine tells which extras it understands by name; nothing requires them, so other
  builds join as before.
- The gravity hammer on a player's back stands clear of the body: its head low by the right hip, its pommel past the
  shoulder, and a dropped hammer lies flat on its side.

### Changed

- AE COMP playlists (team slayer, free for all, doubles, team objective) play the 24 community competitive maps by their
  plain names plus the stock maps, so every player plays the same files and a host sends a missing one. No Workshop or
  converted copy is in a competitive playlist.
- The social playlists play the Steam Workshop releases of the Social Map Pack maps (`<file>@ws<item>`). The converted copy
  of a map plays in its place only on a PC without that Workshop map. Its bot navigation and its picture are used for the
  Workshop map when the Workshop map has none of its own.
- A map read from MCC's files (Workshop maps) keeps its own lifts: AE's lifts from volumes named TP<letter> are for
  Custom Edition and Xbox maps. Volumes named as kill zones (Hell, lava, kill) kill on every map, as a pit's floor is
  meant to.
- MCC maps load faster: sounds kept in Xbox ADPCM are checked instead of decoded, the lobby's resource check is not read
  twice, and map fingerprints use the CPU's SHA instructions.
- PROFILES: the profile's Spartan, in the game's model and colours, stands in a centred column with its name under it; on
  EDIT the 18 colours sit under him, and the pointer turns him.
- STEAM ACCOUNT > WORKSHOP MAPS: A on an item already installed and current asks before every file is fetched again, the
  prompt names what A does, and Y opens the item's Steam page in the browser. A finished download's maps are listed at
  once, with no restart.
- Prompt rows: a pad's round face-button glyphs sit on their labels' line like the shoulder ones.
- Bots take vehicles on Blood Gulch only. On the other maps their driving still wedges, circles on hills and flips, so
  they stay on foot there until it is tuned (debug.bot_vehicles 2 lets them drive everywhere for testing).

### Fixed

- A dedicated server no longer stops when an object that fired a shot is deleted while the shot is in the air (a map
  script that makes a vehicle again with `object_create_anew`, a vehicle removed after it dies): the damage carries no
  owner object, and the player who fired keeps the credit. Aim assist on a target a script removes no longer reads it.
- A rare crash while drawing bullet marks and other decals, when a surface's list of them still held one already removed.
- A Workshop item downloaded from STEAM ACCOUNT > WORKSHOP MAPS had no row in CHANGE MAP: only the items of Steam's own
  Workshop folder were listed, so its multiplayer maps could not be hosted. They are in the WORKSHOP folder now, by their
  titles, listed as soon as the download ends, and MAPS & MODS > INSTALLED shows each once, as a Workshop map.
- BROWSE CE MAPS: a map replaced while its download was cancelled is never left half written, and the list of installed
  maps keeps no duplicates.
- Workshop maps: removing or replacing a map touches only a folder the game's own downloader made for that item (a folder
  copied in by hand, or one a host sent that names another item, is left alone); a removal that fails part way says so
  and the map shows UPDATE; a map in use by the lobby or the game is never removed; a server's map names are checked and
  cleaned before they are logged or shown.
- MAPS & MODS: every action on the INSTALLED page works (create a game, move, open its folder, delete), each acts on the
  map it was opened for, and a missing downloads folder is shown as none instead of an error.

## 1.0.0-rc2 - 2026-11-18

### Changed

- Every built-in AE casual and Big Team Battle gametype (AE, AE BR and BTB with their EVO, battle rifle and pistol starts,
  and the casual NEW MODES presets) has SHOOTABLE GRENADES on. Their capture the flag ones (AE CTF, 2V2 CTF, BTB CTF, BTB+
  CTF and their starts) also play FLAG RETURN HALO 2, FLAG PICKUP HOLD, FLAG MELEE KILLS, no DRIVE WITH FLAG and OWN FLAG
  WAYPOINT WHEN SPOTTED; the slower carrier stays off, and a NEW MODES preset keeps its own flag rules. AE COMP, its 2V2
  set, the drills, TRAINING, the practice modes and Halo 1: NHE's are unchanged, and a saved or edited copy keeps its own
  rules.
- Item waypoints (TIMERS at HUD + WAYPOINTS or LINE OF SIGHT): a power item's waypoint now shows from the game's start
  while the item lies on its spot, until it is taken, and for the 10 s before each respawn. It used to show only from 10 s
  before a spawn to 20 s after it, never for the items placed at the start. TRAINING keeps its own window.
- SETTINGS > SYSTEM has an MCC section: STEAM ACCOUNT, MCC FILES, WORKSHOP MAPS, MCC CAMPAIGNS, MCC COLLECTIONS and MCC
  TEXTURE MEMORY (the MCC rows were under FILES).
- AE TOURNAMENT: Continue on a tournament post-game opens the next lobby on the same playlist straight away (B goes back to
  AE TOURNAMENT). A playlist can hold 256 entries (was 64). The lobby's vote tiles, roster and card name a Workshop map by
  its title, not its file number, and a playlist of Workshop maps alone says "7 WORKSHOP MAPS" on its card, not "STOCK".
- Bots learn MCC's maps and Workshop maps too: their learnt file (wedges, stuck spots, people's jumps) was never read or
  written there. Each version of a map now keeps its own learnt file (`<file>_<hash>.txt`), so a rotation that mixes the
  Xbox, Custom Edition, MCC or a pack's version of one map no longer throws the learning away at each load; a file of the
  name before is taken up when it belongs to this version.
- A bot at the wheel of a Warthog with an empty gun seat honks for a gunner and waits up to 10 s for one (was 4 s): a
  teammate bot on foot within 30 units comes for the gun, and a person heading for the vehicle counts as coming from 20
  units (was 8).
- Bots take Damnation's rockets: an item on a floor that only a ladder or a drop joins to the rest is taken by way of
  the bots' ladders, jumps and drops (a bot at a ladder's foot climbs it), a goal on a scrap of floor is walked to from
  the floor beside it, and NORMAL and up go for the rockets from 40 units and are there before they spawn. Giving up on
  a few power items no longer makes a bot leave every one for 30 s. An explosive aimed at the feet fires as soon as the
  blast would catch them, and a press that fired nothing is pressed again at once, not after a full refire.

### Added

- STEAM ACCOUNT (SETTINGS > SYSTEM > MCC; Linux 64-bit, macOS and Windows 64-bit): sign in with a Steam account that owns
  MCC to download its shared map files and Workshop maps without installing it. The page has the account name and
  password, Steam Guard (approve 'Arena Evolved' in the Steam app, or type a code), MCC FILE STATUS with progress, a
  Workshop page (search, TYPE, SORT, each item's card) and LOG OUT. The focused Workshop item's card shows its Workshop
  picture (JPEG or PNG only, size-checked before it is decoded). A first start with no MCC found offers it once (MCC
  FROM STEAM). The password field draws stars and cannot be copied; the password is never saved or logged and is wiped
  from memory once it is sent, and the login name shows only its first two letters. A kept sign-in is sealed with a key in
  the system's password store (the login Keychain on macOS, the Secret Service on Linux, a file only your Windows user can
  read), and is not kept where there is none. The game connects to Steam's connection servers over a checked TLS connection,
  with Steam's own encrypted route as the fallback; CANCEL works at any point, a connection that does not come up in 20 s
  says Steam cannot be contacted and to check the connection, and a busy Steam keeps the sign-in and waits (60 s,
  doubling up to 10 minutes). A Workshop item larger than the free disk, or a damaged download list, is refused before
  anything is written. The dedicated server, the web build and the 32-bit builds have no Steam sign-in.
- CAMPAIGN plays custom campaigns: a Halo 1 Workshop campaign installed from WORKSHOP MAPS (an MCC package with a
  CampaignInfo.json in mcc_maps) is listed by its title on CAMPAIGN's new first row, which picks the stock campaign or a
  custom one (A or left / right). A custom campaign shows its missions in the package's order, plays one alone or split
  screen at the difficulty shown, goes on to the next mission when one is won, and marks the finished ones. Each custom
  campaign keeps its own saved game in its own file beside the stock one: its pause's SAVE AND QUIT saves it, and its
  CONTINUE goes on from it, while the stock campaign's saved game and every other campaign's stay as they were. A
  package left out (no or a damaged CampaignInfo.json, a mission whose map is not installed) is named in one quiet line.
- MENU MUSIC (SETTINGS > AUDIO) opens its own screen: MODE (GAME MENUS, ONE SONG, MY PLAYLIST, OFF), SHUFFLE, SONG, MY
  PLAYLIST and MUSIC VOLUME, with NOW PLAYING and UP NEXT beside them, and LOOK AGAIN when no MCC is found. ONE SONG lists
  every MCC song by game, in sections by mood (MENU, CUTSCENES, HEROIC, ACTION, TENSION, POIGNANT, AMBIENT, OTHER), with a
  preview; MY PLAYLIST adds, removes and moves songs. Songs carry their soundtrack titles where the title is certain,
  cutscene music the mission it plays in, and Halo 3's main menu sound is listed whole and by its six pieces. A preview
  pauses the menus' own music and starts it again after. An earlier MENU MUSIC choice is kept as ONE SONG or MY PLAYLIST.
  Settings `audio.menu_music_shuffle`, `audio.menu_music_song` and `audio.menu_music_playlist`.
- AE TOURNAMENT has a map vote before each game: three maps of the playlist (never the map just played while others are
  on offer), each with its picture, game type and start, for 10 s. Every local player votes with their own pad (split
  screen shows a frame each), the mouse votes with a click, and a vote can be changed until the time is up; the bots vote
  too. The most votes wins, a tie is drawn at random, the vote ends 1 s after every seat has voted, and START ends it at
  once. The winner shows for 2 s, then STARTING counts down on its map.
- A game hosted from CREATE GAME with a playlist runs the map and gametype vote between games that a dedicated server runs:
  three games on three maps (not the map just played) and SAME AGAIN, for 20 s. The host votes in the same popover as the
  players, who vote as they do on a server (the network version is unchanged, so other builds vote too). CREATE GAME's MAP
  VOTE row works in a hosted lobby (on by default for a playlist); it no longer reads SERVERS ONLY.
- AE TOURNAMENT: DIGSITE ARENA (4v4 on the 65 small and medium maps, AE TEAM SLY, AE CTF and AE KING, battle rifle or
  EVO starts) and DIGSITE BIG TEAM (8v8 on the 10 big maps that place vehicles, the AE BTB types with the Digsite pack's
  Protomag as the start pistol), both on the maps' own weapons and listed only on a PC that has the CE Digsite
  Multiplayer Steam Workshop pack.
- Service records keep more: damage dealt and taken (a full shield and body is 100 points), melee, power weapon, grenade,
  assassination, splatter and stick kills, kills as the flag carrier and the seconds carried, bomb plants and defuses,
  time played, shots and six top weapons (were three), for players and bots alike. A record from before shows a dash
  until its next game. A host sends the post-game summary both as before and with the new numbers, so earlier builds keep
  their report, and an earlier host's report reads a dash in the new cells.
- SERVICE RECORD and BOT RECORD have three pages, OVERVIEW, COMBAT and MODES & MAPS (LB / RB, Q / E, Y, Tab or a click
  on the chips). The D-pad, arrows or stick move a focus between the boxes that have more to show, and A (or a click)
  opens a box in a detail window with four pages of its own, MODES, COMBAT, WEAPONS & MAPS and MEDALS (LB / RB): MODES
  gives each game kind played its own column (a win bar, its main numbers with their per-game figures, its medals), the
  objective kinds not played yet share one NOT PLAYED YET column, times read as clocks, and a per-game figure shows only
  where every game of that kind was counted. TOP WEAPONS shows each weapon's share of the kills (of all kills once every
  game was counted, else of the top five). MODES' kind chips pick a column: a click on a chip, or Left / Right, rings
  that kind's column and scrolls it into view, SLAYER and OTHER included (kills, K/D, assists; SLAYER's own medals). On
  MEDALS, A or a click on a family opens the medals page on that family. A bot's VS YOU opens its whole record against
  you and LAST GAME that game's numbers; B goes back. LT / RT (Page Up / Page Down) step to the next or previous bot,
  and on SERVICE RECORD to the next or previous player this PC keeps a record of (your own first, then the most recently
  seen), keeping the page.
- CAREER: Y opens RECORDS, the players this PC keeps a record of beside the bots you have met, with a card of the
  focused record. A opens the record; inside it LT / RT step through the same list.
- DETAILS: Y on the post-game CARNAGE report opens the game of the player under the cursor in full: accuracy and damage,
  kill kinds, the teams (a free for all's top three), the game kind's numbers and the assists. LB and RB step to the next
  player, B goes back.
- GAME OPTIONS, CTF: OWN FLAG WAYPOINT has WHEN SPOTTED: away from home your flag shows, and carried by an enemy it shows
  only while a teammate sees the carrier (held 1.5 s after the last sight).
- Bot driving routes: a map can carry a nav file of vehicle routes (lanes, base exits, crossings, Scorpion lines where a
  tank fits) and places drivers keep out of. Built in for MCC's Blood Gulch, Danger Canyon, Death Island, Ice Fields,
  Sidewinder, Timberland, Gephyrophobia and Infinity and the Workshop map Cliffhanger; a file of the same name in the
  config folder's bot_nav folder is read in its place. Bots now drive on every map whose nav file has routes, not only
  on Blood Gulch, Sidewinder, Ice Fields, Infinity and Death Island, so Danger Canyon, Timberland, Gephyrophobia and
  Cliffhanger get drivers (they only took the gun seats there). Drivers measure every rock and tree they pass as the map
  loads (a trunk, not the canopy), keep steering round one up close, learn a hit as a wider rock, and no longer drop a
  route they are closing in on. Setting `bots.nav` (on). This is early work: on some maps drivers still wedge or take
  poor lines.
- Bots defend a point: a fireteam told DEFENDING HERE, and in Big Team Battle a bot squad holding its flag stand, a bomb
  site or the hill, take spaced cover places round the point facing its ways in (the enemy's side first). They fight from
  those places, stepping out to shoot and back, move to a better place when exposed, keep moving where nothing covers
  them and never chase off the point. A squad that breaks falls back together toward its base, regroups and comes back.
  A loose flag, a flag carried off in sight or a planted bomb still comes first.
- In a small game, when the person leading a squad dies, the squad defends its team's own point (its flag stand, or its
  defend point) until the leader gives a new order, instead of playing free.
- DEV MODE: `nav show [off|routes|all]` draws the bots' vehicle routes in the world (with all, the places drivers keep
  out of, every measured rock and tree, the drive spots and each driver's next point); `nav dump|status`.
- DEV MODE: `unseen [me|<player>|off]`: the bots neither see nor target that player; a bot the player shoots reacts to
  the hurt but never turns on them.
- DEV MODE: `dummy run <x> <y> <z> to <x> <y> <z> [loop]` makes a runner of the other team that runs between the two
  points; `flag ours carry` puts your flag on the nearest enemy (a dummy or runner first), who keeps it in hand; `goto`
  and `dummy` answer "no room" for a spot with no room instead of killing the player.
- DEV MODE: `goto bot <x> <y> <z>`, `give <weapon> to <bot|name>`, `item respawn <entry> in <seconds>`, `kill me by
  <bot|name> after|every <seconds>`, and `camera third|first [<1-4>]` (a second death with the dev camera on starts its
  own death camera). `menu music`, `menu steam <state>`, `menu hostvote`, `social start <id> vote`, `botrecord page` and
  `pgcr_demo` stage the new screens; a staged STEAM ACCOUNT page says TEST PAGE: NOTHING IS SENT TO STEAM.
- TEST RUN: a test's setup lines run one at a time in order, each after the game took the one before, once the player is
  alive; a refused line is sent again for 3 s, then the card shows SETUP ERROR with the line and the game's answer
  (LOADING while the lines run). A map test plays its gametype's seeded AE rules. An automatic run keeps a picture of each
  test's scene, and `tools/ae_test/preflight.py` plays lists headless and fails one with a refused setup line or no
  picture.
- A build from a source tree copied without its repository reads its commit from a BUILD_COMMIT file.

### Fixed

- Linux downloads: a Switch 2 Pro Controller plugged in by USB sends input. The SDL3 the downloads bring was built without
  libusb, which SDL needs to start Switch 2 pads on USB, so the pad was found but stayed silent. (libusb is loaded when the
  game starts, if the system has it.) A PC without Steam's udev rules needs the downloads' new `70-ae-switch2.rules`, once:
  `sudo cp 70-ae-switch2.rules /etc/udev/rules.d/ && sudo udevadm control --reload`, then plug the pad in again
  (docs/features.md, "Switch 2 Pro Controller on Linux without Steam").
- STEAM ACCOUNT: while a field is typed in, a click on another field or row goes there and keeps what was typed.
- SPLIT SCREEN with SIDE BARS: a cutscene's title is placed inside the narrowed views, whole, not cut at their edge.
- Network co-op on a campaign map no longer corrupts memory as the map loads (since 0.9.4.1).
- A host or dedicated server reads a join request more safely.
- A server no longer crashes when a shot or a piece of a blast lands after the vehicle it came from is gone (a map
  script that removes and remakes a vehicle while its shots are still flying).
- In co-op or on a map with AI, a script that removes a unit a player has just shot at no longer can crash the game.
- Changing the MCC announcer while one of its lines waits to be spoken no longer can crash the game.
- In a game made OFFLINE, the overshield's rise (OVERSHIELD, and ARM SHIELDS on the arms) and the shield glow followed
  HOSTING > SHIELD EFFECTS, so with STOCK there they never showed: an offline game took the choice meant for players who
  join. An offline game now draws your own settings; LAN and online games still draw the host's.
- HIT FEEDBACK's early shield pop keeps working in long sessions: players who die before their shield recharges no longer
  use up its slots, and a new game starts with none kept.
- MODERN spawns no longer keep players away from where they died in the previous game: a new game forgets every
  player's last death.
- In a Race game after a game of rounds, players spawn again when the previous game ended just as a round reset its
  map.
- A player who joins into a slot someone just left no longer inherits that player's waiting team change: in a game of
  rounds they are not killed and moved to the other team as the next round starts.
- The danger zone's wall is no longer drawn at the previous map's floor heights in the next game.
- With SHOOTABLE GRENADES on, a very long game no longer corrupts the host's count of shots.
- Bots no longer shoot at enemies behind bulletproof glass (Birdcage's): a target must lie in a bullet's line, not only
  in sight.
- Bots on Warren walk the upper level's steep ramp instead of turning back at its top, and leave the camo platform by its
  way off instead of standing stuck on it.
- A new game on another map no longer keeps the last map's floors and cover places for the bots (wrong routes, and
  reads past the new map's floors).
- After a GET MAPS run failed, the next join (LAN, invite, address or first available) no longer sits at CONNECTING until
  B.
- After leaving a server, the next server's map vote shows even when it is at the same round number.
- KEY BINDINGS: a pad's B or X that ends a key capture no longer leaves the keyboard swallowing presses for half a second.
- A career, service record or other private file that is there but cannot be read (locked by another program, or its
  permissions) is no longer written over with an empty one that run.
- Recordings made with 5.1 sound output have clean stereo sound, folded from the six speakers, instead of scrambled
  audio.
- A dedicated server listed on more than one master server no longer asks the first one for its VPN list over and
  over after `sv_vpn_fetch`: each is asked once, then the server waits as before.
- A dedicated server's kick and ban log the player as kicked or banned again, not as having left.
- A dedicated server's log no longer shows the alert webhook's address (and its token) when it is set from the web
  console or the API: every setting that holds a password, the publisher key or a webhook is hidden in the log and
  shown only as set or not set.
- A Windows dedicated server whose console reader cannot start stops waiting for console input that can never come.
- A server list entry or a request to a dedicated server's event feed with a number out of range is read safely (a
  network version out of range reads as 0; an event number past the latest replays from the start).
- Importing from a damaged or crafted disc image stops and says it is damaged, instead of reading it for hours.
- A damaged map in a mod or disc pack is refused, instead of loading forever.
- A replaced movie of a size the game cannot show (very narrow, over 4096 pixels, or a frame larger than its memory) is
  skipped instead of corrupting memory.
- A damaged MCC map is refused, instead of freezing the game while it is checked.
- With streamer mode on, some chat lines and names no longer freeze the game.
- A damaged Custom Edition map is refused, instead of crashing the game as it loads.

## 1.0.0-rc1 - 2026-11-17

### Changed

- OpenCE build-387 (net version unchanged, 44): with display.viewmodel_shield (off by default) the shield's flare on the
  first-person arms stays close to the hands at any field of view, each split-screen player's own, and an overshield
  rising up the body comes up the arms too; an overshield's colours follow its remaining layers (green above double
  shields, reddish-pink below) and its glow matches (chestahh); MCC maps that fail to convert name the original tag and
  field in debug.txt (chestahh); a Steam Workshop map's publisher shows in the lobby, under the map's name (Guven); a
  co-op save held while a cutscene can be skipped waits for the skip, and gives up as an unsafe one would; the AI of a
  unit marked dead is removed, and co-op nav points on dead objects are no longer resent (Guven). The version line says
  build-387. With Arena Evolved's HIT FEEDBACK and its per-player settings kept on the arms and the overshield.
- The downloads carry the licence of every library built into the game: SDL3's beside the Windows SDL3.dll, and the rest,
  among them the LGPL of the FFmpeg libraries that play the movies, in THIRD-PARTY-LICENSES.txt.
- The movies' FFmpeg libraries are FFmpeg 7.1.5 (were 7.1), with that line's security fixes.
- BOT RECORD no longer shows an empty BOT RANK slot.

### Added

- DEV MODE: `kill dummy [head|chest|legs] [bullet|melee|blast] [front|back]` kills the nearest dummy with that kind of blow,
  on that part, from that side, for staged ragdoll checks.

### Fixed

- A game could crash the first time it showed a fallen teammate's marker (a log line read a player number wrongly; the same
  fault shifted a few other log lines' values).
- A player on OpenCE or ChupathingyCE refused from an Arena Evolved gametype on a dedicated server (one with AE's
  weapons, for example) now sees "the game is closed", not a bare join failure. Arena Evolved players keep AE's own
  message.
- A joining machine could hold a host, a dedicated server too, to a single player while it stayed in the game.
- A dedicated server's ban import no longer holds the game for a backup of bans.txt per ban.
- A bot record file that is there but cannot be read (locked, or its permissions) is kept as it is, never written over
  with an empty one.
- Deleting the last playlist no longer brings it back at the next start.
- config.toml is written whole and then put in place, so a crash or a full disk while it is written no longer cuts or
  empties it. One that is there but cannot be read (locked by another program) is kept as it is, never written over
  with the defaults.
- A map of a version this build cannot run (an MCC map put in maps, say) goes back to the menus again instead of
  stopping the game.
- Joining a game from the server list could lock up the menus when the listing named a direct address.
- A host no longer drops a player on one forged packet sent from that player's address.
- The server list gives up on a server that never answers in ten seconds, instead of holding the updater check and the
  menus for minutes.
- The player key is sent in the clear only to this machine (http://localhost or http://127.0.0.1): a server list address
  that only began with "localhost" got it too.
- Controllers that come back after 16 reconnects (a wireless pad that sleeps) are seen again by ASSIGN and START.

## 0.9.4.1-beta - 2026-11-17

### Fixed

- A dedicated server with no Xbox ui.map (one that boots from the Master Chief Collection's files) stopped at start in
  0.9.4 ("the main menu's level did not load"). It starts and hosts again, and plays MCC's maps. Games on players' PCs
  were not affected.

## 0.9.4-beta - 2026-11-16

### Added

- SERVER BROWSER and LAN GAMES show co-op games as CO-OP (with their difficulty when the host's listing says it), with a CO-OP
  chip; they join like any game, by the browser, an invite or an address, and land in the same lobby. A co-op game is listed
  PRIVATE by default, as in OpenCE, and a LAN game is never listed; a client is told when the host leaves.
- CAMPAIGN has split-screen co-op for up to four on this PC, in AE's own menus: each extra pad's START asks for a seat (it picks
  a profile, as in the lobby), its B leaves, and a lone gamepad with the keyboard joins from START too. A SPLIT SCREEN row above
  the levels does the same for the keyboard and the mouse: A adds a player or sends the last one away. A level starts for
  everyone seated at the chosen difficulty; CONTINUE stays solo.
- ONLINE CO-OP from AE's menus: X on a level in CAMPAIGN (or the footer's HOST ONLINE) hosts it as a co-op game for up to 16
  players, at the difficulty shown, in a CO-OP LOBBY of its own (PUBLIC, INVITE, DIFFICULTY, START GAME, the people in it). The
  players seated on this PC play in it too. The game's network messages are unchanged: OpenCE and other builds host and join
  the same co-op games. Online split screen keeps one shared pause.
- CREATE GAME keeps several named playlists, not one. PLAYLIST... opens the PLAYLISTS board: OFF, each playlist with its games
  and order, and NEW PLAYLIST. A makes a playlist the one the lobby plays; X opens Manage (Edit, Rename, Duplicate, Delete, which
  asks first); Y starts a new one, typed in place or on AE's keyboard. Up to 16 playlists of 64 games, in
  `private/playlists.txt`; a playlist from before becomes the first, MY PLAYLIST.
- Each playlist has an ORDER: IN TURN plays its games from the top, round and round; SHUFFLE plays every game once in a new
  random order, never the same map twice in a row; RANDOM draws the next game by its weight, with NO REPEATS as before. The game
  up next carries an UP NEXT tag, the one just played a PLAYED tag, and the lobby's PLAYLIST row reads "4V4 ARENA · SHUFFLE".
  On a keyboard, Shift with Up or Down reorders a playlist's games.
- HOST A SERVER passes the playlist in use, its order, weights, map vote and NO REPEATS settings to the server it starts
  (`rotation_shuffle`, `+weight`, `map_vote`, `vote_no_repeat`). In a hosted lobby the MAP VOTE row reads SERVERS ONLY: the vote
  runs on a dedicated server.
- TAB / START menu: two new pages before QUIT. CREDITS scrolls who made what: Arena Evolved's contributors, OpenCE,
  ChupathingyCE and the other projects it is built on with their licences, the art, fonts and voices, and the libraries. It reads
  `credits.txt` beside the game. NETWORK STATUS shows what the game already knows: your online name, whether internet play is
  on, whether a master server answered, how many servers it listed, your internet play port (open, closed behind a strict NAT,
  or unknown), the network version and the build. It asks the network nothing itself.
- AE TOURNAMENT asks once, "How much Halo have you played?" (NEW / SOME / A LOT), the first time a profile opens it. The answer
  sets where the bots start (EASY / NORMAL / HEROIC) in every playlist; B skips it and asks again next time. The first 5 games of
  each playlist adjust that start either way and now count your kills and deaths too. CAREER's EXPERIENCE (X, or a click)
  changes the answer later and starts every playlist of that profile again. In split screen each signed-in player is asked for
  their own profile and the bots are drawn at the party's average.
- Bot service records: each AE TOURNAMENT bot keeps its record on this PC (games, wins, losses, ties, kills, deaths, best spree,
  favourite weapon and how it fares against each local profile). A bot's pane in the post-game CARNAGE report ends with its
  SERVICE RECORD block (a bot met for the first time has a NEW tag), and A on it opens its BOT RECORD page (LB / RB the next
  bot). CAREER's Y opens BOTS, the bots you have met, sorted by GAMES, LAST MET or RECORD with X.
- TACTICAL SMG: a new weapon in the weapon cache (a start weapon in GAME OPTIONS > WEAPON PACKS): 3-round bursts, suppressed,
  with its own 2x zoom and a blue scope lens, and its own row in HUD > RETICLE > WEAPONS. Its model, animations and sounds
  are CMT's, from The Silent Cartographer: Evolved's source release, used with credit.
- GAME OPTIONS, SPARTAN: MELEE, CLASSIC / MODERN. MODERN: a melee finishes. A blow is worth at least a third more than a player's
  full health, so it kills a player whose shield is down and goes through a low one into health, and a melee from behind (within
  60 degrees of straight behind, not from the side) always kills; every weapon's melee has the same range. COMBAT FEEDBACK's
  shield pop is unchanged. CLASSIC (the default) is Halo CE's melee.
- HUD SAFE AREA (SETTINGS > HUD): pull the whole HUD in from the screen's edges, 0 to 10 percent, for TVs that cut the picture
  and very wide screens. OFF is the look as before. It works with both HUD styles; in split screen only the outer edges move.
- A first start with no Master Chief Collection found in Steam shows a WHERE IS MCC page: the Steam libraries that were looked
  in, CHOOSE FOLDER to pick an MCC folder yourself, and SKIP to carry on with a Halo PC / CE copy or a disc image.
- Map volumes: on community maps that name their trigger volumes for what they do but never wire them, AE now does the deed in
  multiplayer. A player on foot in a volume named hell, lava, kill, killzone, death, deathzone or deadzone is killed by the host;
  a player in a lift volume (TPA, TPB and so on) is carried to the next letter's volume. Bots keep out of kill zones.
- Bots climb ladders (Damnation's bottom middle has two): they face the ladder, climb to its top and walk on; a climb that takes
  too long is given up and that ladder left alone for 30 s. A big floor no link leads to now gets drops into it, so bots find a
  way down to Damnation's bottom-middle rockets.
- Bots make the wheel's calls (SMART, REGROUP, DEFEND, RIDE and the rest) for teams with a person on them, at moments they
  already act on: an enemy seen, a power item, a flank, a defence. Limits per bot and per team stop call spam. Host switch:
  `bots.calls` (on by default).
- Bots on a low step: a bot in a fight chases a target standing a step above it with a crouched jump, and a hurt bot falls
  back to cover it keeps in mind (a covered place on its own level that no enemy sees) and fights from there until its shields
  are back; HEROIC and up fall back as their shields pop. A bot whose magazine runs dry in a fight takes its other loaded
  weapon or reloads.
- AE PICKUPS on the Halo 2 demakes: a brute shot spot held by another weapon on the map (plasma rifles, needler) is the BRUTE
  SHOT in AE games and that weapon in any other game (a layout line may say `item brute_shot like <n>`).
- On Linux with an NVIDIA driver the game turns on the driver's own GL thread (`display.nvidia_threaded`, on by default;
  other drivers and Windows ignore it), which lifts frame rates and cuts the worst frames in busy games.

### Changed

- AE TOURNAMENT: the SWAT & SNIPERS playlist is now ACTION SACK, in the same place with the same rank and EXP (nothing
  resets). Four against four, each game a different weapon set: SWAT, SNIPERS, SHOTGUNS, ROCKETS or SHOTTY SNIPERS (shotgun
  and sniper rifle starts), spread over the playlist's maps.
- One meaning per button across the AE menus: A accepts, B goes back, X acts on the focused row, Y acts on the screen, LB / RB
  move sideways between groups, LT / RT page a list or jump to its next section. On a keyboard X is F, Y is R, LB / RB are Q / E
  and LT / RT are Page Up / Page Down. B says Back, Cancel, Leave or Close everywhere; an invite's Decline, the main menu's Quit
  and the pause menu's Resume keep their own words.
- SERVER BROWSER: Y refreshes (JOIN LAN GAMES: Y searches again), LB / RB pick the gametype, LT / RT page, and one click joins a
  row. EMPTY and FULL have no button: click them, or press Up from the first game onto the chips and A.
- CHANGE GAMETYPE: X reads Manage on your own gametypes (folders, and a new DELETE... that asks first) and Folders on the
  built-in ones; SELECT no longer deletes. GAME OPTIONS: X puts the focused row back, Y saves as new (it was the other way
  round). SETTINGS: LB / RB switch the player (it was X).
- Every AE menu footer, and the post-game results' Continue row, sits on a soft dark band that fades in over the bottom of the
  screen, so the prompts stay readable over the menus' moving background.
- Menus work the same by pad, keys and mouse: START on the keyboard is F2 (Tab on the main menu), prompts name F2 and F1 for
  START and SELECT, and add-a-player texts name the pad's own START word. A small mouse brush no longer takes the focus and the
  prompts from a pad. The wheel steps the focus and scrolls rows that are not drawn (profiles, host, career, matchmaking, join,
  campaign, the server lobby's roster); PgUp / PgDn page the server browser. A right click in a text field being typed into no
  longer backs out and drops the text. With HUD STYLE CLASSIC, Nintendo, Steam Deck and other pads get their own family's
  glyphs or words in prompts, not Xbox pictures.
- Split screen: each player's pause menu opens in that player's own view from their own START, and a press moves only its own
  player's menu. The game stays stopped for everyone until the last menu is closed (local split screen only). Campaign split
  screen works for three and four players as well.
- A first start on an integrated or older GPU (Intel HD / UHD / Iris, AMD's built-in Radeon Graphics, phones' and tablets' GPUs,
  NVIDIA MX, software drawing) starts at VIDEO > GRAPHICS PRESET PERFORMANCE; other PCs keep QUALITY. Only a start with no
  `config.toml` yet.
- The HUD and menus do less work a frame (HUD shapes drawn in one batch, cached lookups): the 1% low frame rate is up about a
  quarter in busy bot games.
- Weapons: the weapons held in hand sit better in first person, and the weapon reverb is shorter (default 35).
- CAREER: no placeholder RANKED rows, and the list no longer runs into the help line.
- Callouts: VERBOSE counts five to one only before the power items, not before every timed weapon.
- Server rotations of 65 to 128 entries are shuffled too (0.9.3 played a bigger rotation in list order).
- The debug frame summary leaves a map's load out, so each 10 s line is play only.
- Dredwerkz and the Elongation demake are out of the social playlists for now (they play badly there); a hosted lobby can
  still pick Dredwerkz.
- The SMG and the suppressed SMG sit where the TACTICAL SMG sits in first person.

### Fixed

- Bots no longer take a drop of a floor's height unless they carry an objective (Prisoner's top floor to the ground): the stun
  on landing is a death sentence on stock CE. A bot shot in a fight keeps its level and backs off on its own floor.
- Bots no longer jump over a deadly drop: a learnt jump gets the automatic jumps' rule, and a jump a bot fell to its death from rests
  for a minute for every bot, and a second death there takes it off until the next game. A drop's landing is probed round about, and a hurt bot judges a smaller drop as lethal.
  The rule no longer refuses the short gaps across Damnation's bottom middle.
- Bots on Fractured Peak: the hill's goal sits on the hill's own level (the top-middle hill is over a gap in its floor), the
  map's kill volume under the whole map is learnt as deadly once it has killed three different players (none counted during a
  round's countdown), a bot alive in one for 3 s clears it, and a person's squad in an
  arena game is no longer walked back to them while a bot is on its objective job.
- KING: a bot holding the hill that fights keeps its moves inside it, and its hold lasts a moment past a step out, so teammates
  stop going in and out of a small hill.
- A bot's SMART call is made once for each spawn of an item, not every 20 s; REGROUP counts only bots walking their route;
  DEFEND points at the flag stand or hill.
- A bot's record holds only earlier games while the current game waits to be counted, and the demo records used for staging no
  longer show in real games' pages.
- A hosted lobby plays a playlist's games in the order it shows: reordering used to change nothing, because the next game was
  always drawn by weight. HOST A SERVER reads the playlist in use each time, and keeps its weights and NO REPEATS.
- A `playlists.txt` that holds no playlist (hand-edited or torn) is kept aside as `playlists.txt.bad`, not written over by the
  next change.
- The MAP VOTE row of a hosted lobby, which did nothing, reads SERVERS ONLY there. The dashed ADD A GAME row lines up with the
  other rows.
- Lifts from a map's named volumes move a player on the host only, so a client no longer rubber-bands.
- QUALITY AUTO reads GPU names as whole words: a strong card such as the RX Vega 64 no longer starts on PERFORMANCE, and a
  laptop's bare "Arc Graphics" no longer passes for an Arc card. AE TOURNAMENT's calibration answer is kept for every one of a
  PC's 64 profiles, not only the first 8.
- The version line and the start-up log say what this version is built on again: OpenCE build-374 (it still said build-317).
- The death camera works on every death, not only the first one of a game: it starts afresh each time you respawn.
- A game started from TEST RUN or AE TOURNAMENT's lobby plays its own map: the playlist in use no longer puts its next game
  in its place, and picks no game after it.
- Ragdolls: a melee kill now throws the body away from the attacker (a melee hit used to carry no direction, so a back smack
  pushed nothing). EXAGGERATED hurls it hard, MIXED clearly, MODERN a little more than before.
- A dedicated server could stop after hours of map changes ("Xbox heap exhausted") with hundreds of MB still free: a small
  allocation now takes room from a free large block, and a server no longer builds menus for the maps it plays.

## 0.9.3-beta - 2026-11-15

### Added

- AE TOURNAMENT: GET MAPS (G, or the right stick, on the playlist card) downloads the maps its playlists name that this PC
  lacks (the Social Map Pack, the demakes, CLASSIC COMP's maps) from the AE servers in the browser, without joining a game: a
  download-only connection the server never counts as a player. A Custom Edition map that needs MCC or Halo PC is skipped,
  and the card says so. Servers from 0.9.3 answer it (`server.map_download_peers`, 2 by default).
- AE PICKUPS: in AE games a map's own weapons become AE's: assault rifle spots alternate COMBAT AR, SUPPRESSED AR and the
  stock rifle, the sniper rifle is the BOLT SNIPER, the pistol the SIDEARM on the demakes and the CE magnum elsewhere,
  the needler AE's NEEDLER and the demakes' brute shot the BRUTE SHOT. Rockets, the shotgun and the covenant weapons stay
  stock. AE TOURNAMENT turns it on in every playlist but CLASSIC COMP; a dedicated server sets it per rotation entry
  (`+ae_pickups=true`). Host-side only: players need nothing new.
- AE TOURNAMENT's casual playlists add 18 demakes (team slayer, free for all, SWAT, doubles, CTF and big team), played
  when this PC has them; Warlock is the Custom Edition one (`h2_warlock@ce`).
- AE TOURNAMENT games mix their start weapons. A casual playlist starts each game with the battle rifle or the evo rifle (picked
  by weight, the same game the same start), a COMP playlist with the evo rifle or the pistol. The lobby and the post-game name the
  start. social.txt says it per playlist with a `# starts: br 1, evo 1` line; a file without one plays its game types as they are.
- AE TOURNAMENT plays AE's weapons whatever WEAPON PACKS says: a game turns it on when it is off and puts it back after the
  game. With no usable weapon cache the game plays stock weapons and the log says why.
- AE TOURNAMENT has AE COMP playlists (team slayer, free for all, doubles and team objective on the competitive game types,
  evo and pistol starts) and CLASSIC COMP, two against
  two on the community's classic maps (a map this PC lacks is skipped; stock maps stand in) with the maps' own weapons.
- DEV MODE: `social start <id> variant br|evo|magnum|none` names the start of the game.
- A map's shaders are made while its loading screen is up, so the game no longer stops for a moment the first time
  something new is drawn: a new area, a weapon, an effect. On by default for OpenGL on Windows and Linux
  (`display.prepare_shaders` in config.toml turns it off). The stock maps' list comes with the game, and every other
  map keeps its own from its first time, so its shaders are ready from its second load. From ChupathingyCE (Milenko),
  with OpenH1's first-frame pass (goatbutt, startupfoundry).
- AE TOURNAMENT (offline), a main menu row of its own, ranks 1 to 50 against bots on your own PC. Six playlists, each with
  your RANK and its bot skill, AUTO (the bots are matched to how you play, with a few a tier either side) or one skill for
  all (Left / Right, kept). A finds a game: a lobby looks for bots, fills nearest your skill first, and loads a map from
  the playlist (converted Social Map Pack maps when this PC has them, stock maps when it does not). A win or a tie is +1
  EXP, a loss 0, leaving a game before its end -1; the post-game shows an EXP row (and RANK UP), Y opens CAREER (every
  playlist, overall rank, games, wins, ties, losses, left early). Only a real crash is forgiven an unfinished game:
  closing the window or ending the process counts as leaving it. Kept on this PC. MATCHMAKING is online only again.
- DEV MODE: `menu tournament`, `menu career`, `social start` and `social postgame` stage the tournament's screens
  (`menu matchmaking social` still works as `menu tournament`).

- SETTINGS: FIND A SETTING. A field heads SETTINGS' top level (Y on a pad, R or `/` on the keyboard, a click, or up from
  CONTROLS). Typing lists every setting with those words in its name, its section, a few words a player would type
  (FOV, VSYNC, SENS, DEADZONE) or its help, under its group and section, the found letters underlined. Left and
  Right change a plain result where it is; a setting that asks KEEP / UNDO, needs a restart or opens a screen of its
  own only jumps. A opens its group on the setting (a FOUND badge until the focus moves), B comes back with the words
  kept. A panel says where the focused result lives; settings that need a gyro pad or the keyboard and mouse you do not
  use are counted under the list, not listed.
- `/` on the keyboard is a find key for screens that have a find field (never while a field is being typed in).
- DEV MODE: `menu settings [player <1-4>] find [<text>]` opens SETTINGS' top level with the text in the find field, for
  staged checks.
- DEV MODE: `dummy walk here` (or `dummy walk <x> <y> <z> [to <x> <y> <z>]`) puts one dummy on the host's team that
  walks to the goal, or roams, and never shoots; its log lines say when it left its start, reached its goal or is
  still stuck, for staged checks of the spots bots got stuck on.
- DEV MODE: `social exp|reset|match|mode|roster|pending|maps ...` stages the offline social career's core (EXP and ranks,
  the hidden match rating, a roster of bots drawn for a playlist, a pending game, hiding the pack's maps) for checks; the
  playlists are in social.txt beside the game. The screens that play it come later.
- DEV MODE: `dummy reach` walks bots from every spawn to every objective and power item and writes a report of the
  walks they could not make (reach/<map>.txt).
- Bots: play styles: each bot of the social career plays bolder, more cautious, jumpier or more patient, and may
  have a favourite weapon (DEV botstyle).
- Social career: 451 bot names, drawn per match with no repeats.
- Bots: each bot can have its own shooting and movement skill (DEV botskill); the offline social career uses it to
  mix bot strengths in a match.
- Bots remember each map between games: where drivers got stuck, where bots on foot got stuck, and jumps you
  landed, which they may take from the next game on (setting bots.learn_map).
- tools/ae_test/owner_game_report.py: a report of a played game from debug.txt (deaths by place and killer, bots
  standing still, bot shots by range, weapon hits, drive wedges and dodges).
- HEAVY REVOLVER: a new weapon in the weapon cache (a start weapon in GAME OPTIONS > WEAPON PACKS, and gametypes
  that name it): two slugs to the body pop a shield and a third to the head kills, about 1.7 shots a second. It has
  its own row in HUD > RETICLE > WEAPONS, its own reticle (a wide pair of heavy chevrons round a dot) and its own
  picture in the kill feed.

- GAME OPTIONS: an option at its game type's own value shows gray; a changed one shows in blue with a dot and the game
  type's value struck beside it. The CHANGED chip is always there: it lists only what you changed, with RESET EVERY
  OPTION at its foot (it asks first and names what goes back), or a card saying nothing is changed yet. A click on a
  struck value puts that option back; ALL VALUES tags the game type's own value, GAME TYPE'S, a second way back.
- DEV MODE: `menu game_options <filter> [change <option>=<value> ...]` opens GAME OPTIONS on the gametype being edited
  with changes made and a chip chosen, for staged checks.

- OpenCE build-374 (net version unchanged, 44): co-op cutscenes play for a dedicated server's clients, and a campaign level's
  scripts may name its next level with map_name (bnunu); a host may send maps at up to 250 MB/s and a download asks for eight
  pieces of each machine at once (UPLOAD LIMIT lists 50, 100 and 250 MB/s); Android signs in with Steam and downloads MCC's shared
  files and Halo 1 Workshop items (thelinkin3000, Halo Content Evolved's Steam client; Android only); MCC map titles show in
  public server listings (chestahh); a machine left out of the start for a map download no longer holds the others' load, and
  MCC resources are found by their position in the map's own file (Guven). With Arena Evolved's own MCC file reading and load
  refusal kept.

### Changed

- MULTIPLAYER: HOST GAME and HOST A SERVER say what they do (a custom game offline, on LAN or online; a dedicated server on
  this PC). CLASSIC COMP's card: Halo CE's classic competitive 2v2, the community's own rules and maps.
- CAMPAIGN: every level plays from the start, reached or not; the side panel says "Not played yet" for a level the
  profile has not played.
- A dedicated server's rotation takes up to 128 entries (8192 characters), up from 64.
- Main menu order: CAMPAIGN, AE TOURNAMENT, MULTIPLAYER, SETTINGS, then the rest. HOST GAME moved into MULTIPLAYER, just
  before HOST A SERVER, and opens the same screen. The row the menu opens on is remembered under a new setting
  (`menus.main_row`; the old `menus.last_main_row` counted the old order), so the first start after the update opens on MULTIPLAYER.
- AE TOURNAMENT's "Get the rest" lines say how to get the maps of the playlist you are looking at: CLASSIC COMP names joining AE #5
  once (its classic maps download to this PC); the other playlists keep the Social Map Pack text and add that joining an AE server
  downloads the maps. The COMP chip's line says the games are offline against bots, and each playlist's text names its starts
  (BR or evo, evo or pistol; CLASSIC COMP the maps' own weapons).
- GAME OPTIONS: Y (R on a keyboard) puts the focused changed option back to its game type's value at once, with no
  question; on an option that is not changed it does nothing. The question and the old all-at-once Y moved to RESET
  EVERY OPTION on the CHANGED chip.
- The weapon cache is a new one (the HEAVY REVOLVER is in it): a game that uses the cache's weapons is joined with
  a build that has the same cache on both ends. A 0.9.1 or 0.9.2 player cannot join such a game until they update;
  games on the game's own weapons are joined as before.

- VIDEO > GRAPHICS PRESET now also sets SHADOW RESOLUTION, PARTICLE LIMIT, DYNAMIC LIGHT LIMIT and HDR. PERFORMANCE
  takes particles down to 1024, dynamic lights to 4 and HDR off; QUALITY puts the rest back to the defaults and leaves
  HDR as you set it. DRAW DISTANCE is not touched. A graphics setup that matched a preset before shows CUSTOM until you pick one again. SPLIT SCREEN's
  graphics are unchanged.

### Fixed

- MCC's stock maps (`<map>@mcc`) and Halo PC's six big maps have their pictures on AE's screens (they had none).
- AE TOURNAMENT's bots always fight back and play their whole game: PLAYFIGHT and the bots' test switches (routes,
  vantage, high ground, drive obstacles, learn map) are at their defaults for its games, and yours come back after.
- The stock maps' pictures show on AE's own screens again: CHANGE MAP, the AE TOURNAMENT lobby and the server lobby had a
  gap for Chill Out, Damnation, Hang 'Em High and the rest, because they read only a picture file beside the map and the
  stock maps' pictures are in the game's menu data. They take that picture now; a map's own picture file still comes first.
- AE TOURNAMENT no longer leaves its game's START choice in your starts file when a game ends in a crash: its games choose
  their start for the run only, so the file keeps the start you picked.
- LOW LATENCY no longer makes a game feel worse on a PC with little time to spare. It waits again only once a frame
  needs under 65% of the refresh (not 80%), so a frame near the line no longer turns it on and off. It turns itself off
  for the game, with a line in the log saying why, when it had to stop 3 times or missed 10 refreshes within a minute,
  or when the refresh it measures is not the display's (frames missing refreshes in split screen learnt 43 Hz on a 60 Hz
  screen). It stays OFF by default. On a PC whose frames take most of the refresh from the start, it turns itself off
  after the game's first second instead of switching on and off for its first seconds.
- `display.frames_in_flight` takes effect as soon as it changes, in a game too, not only at the start.
- A dedicated server no longer stops when a rotation map will not load (MCC maps whose resource files do not match
  the map, a missing or broken map): the entry is left out at once (5 minutes, then 10, 20 ... at most an hour), the next
  one is hosted, and when every entry is out the server waits and says so once a minute. Before, the lobby's return
  to the main menu took the failed load's error for its own and stopped the server ("main_new_map() failed").
- The MCC resource check names the file that fails (bitmaps.map or sounds.map), its size, the first reference it
  lacks and what to install. A saved check result that names Custom Edition's sounds.map for an MCC stock map is read
  by tag when the map loads, as the check read it, so a dedicated server no longer refuses every `@mcc` map after one
  was checked; a path too long for the saved result is no longer copied over its end.
- Bot drivers no longer sit 7-8 s waiting for teammates who are only walking past: one stop for crew is 5 s at
  most, and only a teammate coming to the vehicle holds it.
- The game no longer freezes at start when the MCC folder sits on a network share that is gone: the look for MCC gets
  5 seconds, then the game starts without MCC and says why in debug.txt. HALO_MCC_USE=no (or never, off) for one run
  skips the look for MCC altogether.
- A vehicle a map's script spawns late in a fresh game is classified and logged for its respawn time like the
  others (the first tick's vehicle list was cleared right after it was made).
- A mark or pickup prompt on a cache weapon names it by its registry name (a dropped HEAVY REVOLVER read MAULER, the
  name of the tag it is built on).
- TARGET 60 FPS judges a drop in resolution against the second before it, not the worst half second, so a drop that
  did not help is undone. Where the display gives no refresh rate, a busy game no longer hides its missed frames from
  it.

## 0.9.2-beta - 2026-11-14

### Added

- GAME OPTIONS > WEAPON PACKS has one row, WEAPON PACKS ON / OFF, for every pack, in place of a row per pack (also in
  MORE OPTIONS): ON adds every pack this PC has, OFF none. A game type opened with only some packs named shows ON and
  keeps them until the row is changed. The game type's file and the network are unchanged.
- SETTINGS > AUDIO > ADVANCED: REVERB LEVEL (XBOX, 75%, 50%, 35%, 25%) plays the rooms' reverberation quieter than the
  console's own level, for gunfire that rings too long and loud. Setting `audio.reverb_level` (50 by default: half the console's level).
- SETTINGS rows for options that had none: 3D SOUND (HRTF) and STEREO DOPPLER (AUDIO), VEHICLE RIDING (ONLINE, hosting),
  WORKSHOP MAPS, MCC CAMPAIGNS, MCC COLLECTIONS and MCC TEXTURE MEMORY (SYSTEM, files). The Steam folder
  (`paths.steam`) and `server.team_switch*` (a dedicated server's) stay in `config.toml`.
- DYNAMIC BLOOD (SETTINGS > VIDEO, OFF by default): body hits throw the character's own blood onto the wall or slope
  behind them, and blood on a steep surface runs down it in thin drips that slow, thin out, branch, pool where the
  surface levels out and drop from edges; blood lands on trees and fences too. It uses each map's own blood, on this
  PC only: nothing is sent, and other players see the game's usual blood. Based on OpenCE PR #325 by jcompto95-tech.
- Bots on your team make the communication wheel's calls: an enemy they saw, a power weapon they go for, a flank, a
  place they defend, a ride, regroup. The same markers and sounds as a player's call; a few at most, and only to teams
  with a player. Setting `bots.calls` (on).

- DEV MODE: a speed readout and a speed to try. `debug.speed_readout` ends the performance line with player 1's
  ground speed, how far the move stick is pushed and how far down the crouch is ("SPEED 2.25 WU/S  STICK 100%  CROUCH
  0%"). `debug.player_speed_percent` (50 to 150; 0, the default, changes nothing) sets the players' speed on foot in a
  game with no other machine in it.

### Changed

- A game type file that names a start weapon in its AE WEAPONS block starts with it whether or not its AE WEAPONS
  switch is on (the switch still decides the map's weapon layout). GAME OPTIONS writes such files from 0.9.2.

### Fixed

- TARGET 60 FPS no longer lowers the resolution while V-SYNC already holds 60 frames a second, and it climbs back once the
  frames keep up. The log says why the resolution changed. At full resolution under V-SYNC it costs nothing: the
  graphics card is not timed until frames start to miss.
- Split screen side by side: the weapon is centred on the crosshair, so its barrel points where you aim and shots and tracers
  leave from the drawn muzzle (it sat at the foot of the view, aiming under the crosshair).
- PRIMARY WEAPON and SECONDARY WEAPON (CREATE GAME, GAME OPTIONS) list every weapon of the weapon cache that this PC
  has, by name and in the cache's order, with the weapon packs on (they stopped at the energy sword, left out the
  NEEDLER and cut the list at 24). The same weapon can start in both slots. A start weapon the old game type file
  cannot hold is kept in the file's AE WEAPONS block; the network and the older files are unchanged.
- `debug.txt` no longer grows without end in a long game: the 64 MB limit (the earlier lines move to
  `debug.old.txt`) now counts every line written to it. Most of Arena Evolved's own lines were not counted, and a
  log of 765 MB was seen.
- Bots: a bot moved out of a spot it was trapped in is put on ground near its own floor, in clear sight, not on
  another floor or behind a wall.
- Bots: an ELITE bot's grenade rules read its own level's row (they read past the end of the levels' table).
- Bots fire the HJ MAGNUM faster: a press every 9 ticks (about 3.3 a second, a player's cap is 3.75), was 14.
- Linux: with PipeWire and a PulseAudio socket, SDL starts on its pulseaudio driver, so unplugging a USB pad no longer
  freezes the game.
- A rebuilt map of the same name is copied into the cache again on native builds too, not served from its stale copy.
- Medals: when MCC's picture is not there, the caption takes AE's own colour by medal family.
- `debug.txt` says once why the kill feed has no picture for a weapon.
- Split screen side by side: firing shows the muzzle flash at the barrel again. It was drawn far above the view.
- TARGET 60 FPS no longer lowers the resolution when the processor, not the graphics, is what holds the game under 60
  frames a second: a drop that does not make the frames faster is undone, and none is tried for half a minute. Before,
  such a game went down to half resolution and stayed blurry, no faster.
- Performance: the graphics card is timed only while TARGET 60 FPS or LOW LATENCY uses it (it was timed every frame),
  and a sound's volume no longer looks the effects volume up in the settings each time it changes.
- Workshop: the map names and paths a Workshop item gives are checked more strictly (from ChupathingyCE).
- Dedicated servers: an MCC map whose package check takes more than a second starts; the lobby no longer sets the map
  again every second, which started the check over (from OpenCE build-357, #663).
- An MCC game starts without waiting for a player still downloading its package from the host; that player joins the
  game in progress once the package is in (from OpenCE build-359, #665).
- Servers behind a tunnel: an Arena Evolved player is no longer dropped ("version too old", then a failed join) when
  the rotation reaches a Bomb or SEARCH AND DESTROY game. The handshake that says a machine can play Bomb never got
  through the tunnel, so every player looked like an older build.
- A host no longer takes a remote player's datagrams for its own machine when the players reach it through a tunnel
  at its own address.

- LOADING SCREEN on NO WAIT (SETTINGS > VIDEO > LOADING SCREEN) shows no loading screen at all: the screen stays
  black while the map loads. It showed the loading screen for as long as the load took, without its tones.

### Known issues

- LOW LATENCY (SETTINGS > VIDEO > DISPLAY; OFF by default): leave it OFF on a PC whose frames take most of the time
  between two refreshes (integrated graphics at 60 Hz, for one). There it switches itself on and off through a game,
  and in split screen it can time itself to the wrong refresh rate; both make moving and aiming feel heavy. A fix
  is planned for the next release.

## 0.9.1-beta - 2026-11-13

### Fixed

- Dedicated servers: a rotation game on one of MCC's own maps (`<name>@mcc`, `<name>@ws<id>`) no longer starts over
  every few seconds. 0.9.0 sent the map's version as 0 while it was still being checked, and the server's own client
  refused the game.
- SETTINGS > AUDIO > RESAMPLER offers XBOX, the default since 0.9.0, beside SINC and LINEAR.

## 0.9.0-beta - 2026-11-13

### Added

- Network version 44 (OpenCE build-355): this build announces and joins 44 alone, so it plays with OpenCE build-355 hosts and
  clients on every non-MCC map. The wire records are version 43's (OpenCE c3e124ea2 by chestahh, 9e963eeeb).
- MCC maps play across Arena Evolved and OpenCE (OpenCE build-355's MCC stack: chestahh's #605 #606 #610 #615 #644 and
  #658, a1b09a449, c3e124ea2): a host's MCC package is identified by SHA-256 (same file bytes, any folder name), the host
  holds a joiner until its MCC validation answers (admission), a joiner missing the package or its resources can download
  them from the host (automatic sharing, with the usual asks), the host shows MCC loading progress so a slow conversion
  is waited for, and a dedicated server hosts `mcc_maps\<package>\<level>` rotation entries and shares them. Subscribed
  Workshop packages are found in place (`game.workshop_maps`, `paths.steam`), campaign manifests and collections
  (`game.mcc_campaigns`, `game.mcc_collections`) and texture preparation (`display.mcc_texture_prepare_mb`) come with it.
  `game.mcc_use` stays the master switch for AE's own MCC files (Custom Edition maps from MCC's install, MCC's stock and
  Workshop maps read in place, `<name>@mcc` and `<name>@ws<id>`): those have no package, AE machines identify them by name
  and map version, and an OpenCE client does not play them.
- AE's own MCC join envelope (GulchCE's MCC network version 61) is gone from the join; MCC games use OpenCE's admission.
- A dedicated server's players change teams with `!switch` (OpenCE #654 by Guven): chat `!switch` moves the player to
  the other team (a living player at the death of its unit, nobody's kill), with a cooldown. Settings
  `server.team_switch` and `server.team_switch_cooldown_seconds`.
- Android: a SKIP button on the touchscreen during a cinematic, and a co-op client's tap votes (OpenCE #630 by Guven).
- Vehicle riding (OpenCE #637 by Mootjuh): with `network.vehicle_riding` on (off by default, as in OpenCE), a player
  who stands on a moving vehicle is carried by it, turns with it, lands back on it after a jump and keeps its motion
  when stepping or jumping off. Arena Evolved hosts and clients ride with OpenCE's (network version 43: the unit
  state's deck part and message 107, the host's riding rules). The base setting decides every multiplayer game
  (Arena Evolved's gametypes carry no riding rule); a co-op row in Server Setup and a map's own `vehicle_riding`
  choice work as in OpenCE. Settings `network.vehicle_riding`, `server.vehicle_riding_override_gametype` and the
  `debug.riding_*` values.
- Bots: a new level, ELITE, between HEROIC and LEGENDARY (BOT SKILL, SHOOTING SKILL, MOVEMENT SKILL, `server.bots_skill`,
  the dev console's `bots`). Existing settings keep their meaning: `legendary` and `demon` are the levels they were.
- Bots shoot down items hung in the air (as on some Digsite workshop maps) when no enemy is about, then go for
  them: powerups, a better weapon, a health pack while hurt. A bot tries a few seconds, and leaves items out of its
  weapon's reach alone.

- A client's reported headshot whose point is off the head where the host has it counts as a body hit, so a shot
  the shooter's game placed on a head that was not there no longer takes a headshot's damage. Setting
  `network.head_check` (on).
  A player's head counts anywhere between its crouched and standing height, so a crouch between the shot and its
  report keeps the headshot.
- NETWORK CLOCK SLEW: a client a few ticks behind the host (after a hitch or a slow frame) catches up by running
  its game up to 5 percent fast, instead of staying behind for the whole game; it never runs slower, and over a
  second behind it still jumps to the host's time. Setting `network.clock_slew` (on). Nothing changes on the wire.
- A client of a network game runs at most 8 ticks in one frame after a stall (was 30); the ticks past 8, up to 30,
  run in the next frames, so a hitch is caught up within a few frames.
- VIDEO > GRAPHICS: GRAPHICS PRESET sets ANTI-ALIASING, ANISOTROPIC FILTERING, PER-PIXEL LIGHTING and MODEL
  DETAIL at once: QUALITY (this PC's best look) or PERFORMANCE (holds the frame rate on a laptop). It shows CUSTOM
  when you set one of them by hand. SHADOW RESOLUTION now sits below MODEL DETAIL.
- VIDEO > PERFORMANCE: TARGET 60 FPS (off) lowers the 3D picture's resolution with one player while the game runs
  under 60 frames a second, down to half each way, and raises it again when it can; the HUD and menus stay sharp.
  It needs RESOLUTION SCALING at NATIVE. SPLIT SCREEN's TARGET 60 FPS (on) does the same for every view. The
  performance line's MINIMAL and FULL show the scale (RES 75%), and the line now sits 8 px from the screen's edges.
- VIDEO > DISPLAY: LOW LATENCY (OFF, ON, BOOST; off) makes the game wait before it reads your input so that each
  frame ends just before the screen's next refresh, not a whole refresh before it. It needs V-SYNC and SMOOTH MOTION
  on (the row greys out and says which when one is off) and works in a running game, on Windows and Linux. BOOST also
  keeps one frame in flight, flushes the GPU before showing the frame and spins for the last half millisecond of the
  wait; on a weak GPU it can lower the frame rate. The game measures the screen's real refresh and each frame's cost,
  stops waiting by itself when frames take most of a refresh, and says so in the log; the performance line's FULL
  level shows the frames that missed the refresh (LATE). `display.low_latency`.
- Steam Deck's Game Mode (gamescope): with V-SYNC off, a frame limit at the display's refresh rate (or a whole
  fraction of it, 30 at 60 Hz) is given to the window as a swap interval, so the display paces the frames and they
  stop juddering. Everywhere else a frame limit works as before (From ChupathingyCE #983 by Milenko, who credits
  goatbutt and the OpenH1 team).
- Mirrors and active camouflage are drawn at the 3D view's resolution, not half of it each way as on the Xbox, so
  they are no longer blurry (from OpenCE, by Milenko after FDervish's and MrBruh's work). `display.sharp_reflections`
  false keeps the Xbox's; SPLIT SCREEN's PERFORMANCE graphics (and AUTO) play that with two to four players.
- SETTINGS has a SPLIT SCREEN page after VIDEO, for two to four players on this PC: SPLIT GRAPHICS (AUTO plays at
  PERFORMANCE), TARGET 60 FPS (on), TWO PLAYERS (AUTO is SIDE BY SIDE on a screen 21:9 or wider, else TOP AND
  BOTTOM, and says which) and SIDE BARS, with a preview of the layouts under them.
- A setting that cannot apply now is greyed with the reason in its value's place ("Needs RESOLUTION SCALING:
  NATIVE") instead of hidden; A takes you to the setting it needs.
- SPLIT SCREEN, two players: SIDE BY SIDE gives each player a view the screen's full height and half its width,
  wider across than the game alone would draw it (about 75 degrees at FIELD OF VIEW 85, and it follows that setting),
  with the weapon at the view's foot at its size against the world and the four-player HUD at each view's corners. AUTO, the default, picks it on a screen 21:9 or wider
  and keeps top and bottom on a narrower one. Setting `display.split_two_players` (auto).
- SPLIT SCREEN, two players top and bottom: SIDE BARS narrow each view to 1440:538 with black bars beside it, so there
  are fewer pixels to draw and the view is less stretched. Setting `display.split_side_bars` (off).
- SPLIT GRAPHICS: while two to four players share the screen, the game plays the PERFORMANCE graphics (AUTO, the
  default), QUALITY, or the same as one player's; VIDEO's own settings are kept. It switches as the second view opens
  and as the last extra view closes, with no restart. Setting `display.split_graphics` (auto).
- Online: the host checks a client's grenade, rocket and other explosion hits, and its melee hits, for walls, as it
  already did for shots: a hit through a wall no longer counts. Setting `network.hit_cover` (on).
- Sound: Xbox spatial audio and DSP parity, from OpenCE (#647, chestahh): the measured Xbox HRTF, room reverb with its own
  Xbox kernel and the LFE path, and an `"xbox"` choice for `audio.resampler`. The
  mixer keeps Arena Evolved's 256-frame chunk and lock handoff.
- Loading screen: the Xbox chant through DirectSound buffers, with loop regions and the Xbox's absolute pitch, stopped when
  a load ends or fails and started again by a quick second load, from OpenCE (#607, chestahh). Its widescreen loading
  is not taken: Arena Evolved draws its own loading screen.

### Changed

- Sound: the resampler is the Xbox's by default (`audio.resampler` "xbox", as OpenCE); "sinc", Arena Evolved's default
  until now, stays an option.
- Bots: the levels are spaced evenly. From EASY to DEMON each level up reacts, aims, settles and turns faster by the same
  step, and sees further and fires longer bursts. NORMAL and DEMON play as before; HEROIC plays easier than before
  (ELITE now plays about like the old HEROIC), LEGENDARY a little harder, EASY a little harder. RECRUIT is unchanged.
- Bots: on RECRUIT and EASY, in games without MODERN spawns, a player who has just spawned is not picked as a new
  target for 1.5 s, unless they shoot the bot or stand within arm's reach.
- Bots: with nothing else to do they hold the high ground near them (within 25 units) with any weapon for 10 to 20
  seconds (at most a third of a team), instead of only snipers and rockets holding it; they still move and strafe when a fight starts there.
  New setting `bots.high_ground` (on).
- Bots: while fighting they no longer take a teleporter or a jump as a short cut unless it saves a long walk.
- Bots: every level tells teammates near it where it saw an enemy (NORMAL within 7 units, EASY 5, RECRUIT 4; HEROIC and
  up as before). Until 0.7.8 a NORMAL bot played on a stronger level's settings and shared; the levels' fix took that away.
- Bots: NORMAL bots run in to finish a fight they have won with a blow again, in about half of their fights (HEROIC and
  up in every fight; RECRUIT and EASY never). Until 0.7.8 a NORMAL bot did so on a stronger level's settings.
- Bots at the wheel plan their speed: they slow before a corner (the sharper and nearer the turn, the slower), ease
  off near where they are going, and coast or brake to that speed, instead of full speed until a few units before a sharp
  turn; and their routes keep off the trail spots where drivers got wedged earlier in the game. Setting
  `debug.bots_drive_classic` (off) brings back the old driving, mid-game too, for a comparison. Each vehicle's throttle
  is set by its own top speed (a Scorpion no longer creeps round corners); near a corner that is not sharp they aim past
  it and start the turn early; with the way ahead and both sides blocked they crawl instead of ramming; and wedged a
  second time in a short while they pick a new goal instead of backing into the same trap again.
- Bots: a flank whose way goes over a deadly drop ends there; the bot no longer tries the same flank again and again.
- Bots at the wheel: a crash, like a wedge, makes routes keep off that spot later in the game.
- Bots: a bot trapped on a ledge or in a pocket it cannot walk out of (Danger Canyon's centre held bots for minutes) is
  moved to the nearest open ground after 20 seconds.
- Bots: they use teleporters in a fight on purpose. From NORMAL up a bot backing off from a fight it is losing escapes
  through a pad near it when that leads away from its enemy. From HEROIC up it now and then goes through a pad in an
  even fight to lead its enemy after it, and waits off the exit, facing the pad, for whoever follows.

### Fixed

- Servers: a player whose map download stops partway is no longer added to the game without the map; the join ends
  cleanly instead (a host's report).
- MCC maps: projectiles fire from the camera-relative offsets, as in MCC (OpenCE, #640).
- Materials animated with a negative period no longer crash (OpenCE, #643).
- Sound: no crash when a looping sound fades out of range; a sound being stopped is no longer mixed while the game
  refills it, and a moving listener's Doppler history is kept across co-op camera updates (OpenCE fixes).
- Android: the game waits for the GPU before reusing a frame buffer, and the first frame no longer draws the back
  buffer onto itself (OpenCE fixes).
- Sound: stereo sounds placed in the world (an engine, a rocket in flight) play at their own pitch again, as on the
  Xbox; setting `audio.stereo_doppler` shifts them as 3D sounds are (OpenCE).

## 0.8.2-beta - 2026-11-11

### Fixed

- Menus: the main menu, MY PARTY and the PARTY manager no longer read every profile from disk every frame (hundreds of
  file opens a second on Windows, the menus lagging on a slow laptop); the list is kept for a second and read again at
  once after a profile changes.
- MATCHMAKING: while a search runs, a guest's buttons do nothing (a guest's B asked over it and held the search up);
  the web build links again.
- MCC maps: with NO WAIT their loading screen plays no tones either.
- WHAT'S NEW: release notes with Windows line ends keep their paragraphs apart.
- Servers: a master server that does not answer (or refuses the publisher) no longer holds up the listing on the other
  masters: each round asks the masters that answered first, and a failing one waits longer each time (15 minutes at
  most) before it is asked again; a master that answers with a server error (500, 503) counts as failing too.
- SERVER BROWSER: when the EMPTY or FULL switch hides Arena Evolved servers, the count line says so ("12 OF 47 GAMES
  • 5 AE HIDDEN: EMPTY IS OFF"): AE's servers often sit empty with bots, and a stray press of the left trigger hid
  them all with no word why.
- Menus: less work each frame on a slow computer: MESSAGE OF THE DAY and WHAT'S NEW wrap their text once (not every
  frame, and not the parts scrolled out of sight), each line of text is measured once, and fitting text to a row no
  longer slows down with longer lines. DEV MODE's full performance display adds DRAW (the menus' drawing time) beside
  MENU.
- PARTY: the PARTY manager no longer shows the menu's MY PARTY and LAST GAME through its panel, and its buttons are
  the only ones along the bottom (the menu's prompts drew over them, a jumble of controller icons).
- PARTY: with ADD A PLAYER waiting, a guest choosing a profile no longer loses its first A.
- Split screen: players 2-4 see their own drawn crosshair again (it was drawn at player 1's view instead, so only
  player 1's showed; STOCK was not affected).
- WHAT'S NEW: room for a longer release history; a history too long for it leaves out its oldest release whole, not
  cut off mid-line.

## 0.8.1-beta - 2026-11-11

### Credits

- Added missing credits: chestahh is now credited by name for the MCC map loading, under GulchCE's licence
  (AGPL-3.0-or-later), in the README, each download's CREDITS.md and docs/mcc_maps.md.

### Added

- SERVICE RECORD: the MEDALS pane opens a MEDALS page with every kind of medal in a grid, the ones not earned yet
  dimmed with 0 ("36 OF 118"). Pick a category (ALL, MULTIKILL, SPREE, SKILL, OBJECTIVE), sort by rarest or most
  earned, and read the focused medal's count and points below the grid. Pad, keyboard and mouse.
- DEV MODE: INFINITE AMMO and BOTTOMLESS CLIP in SETTINGS > SYSTEM > DEV. Your weapons' reserve never runs out,
  and they never empty or overheat; bots' weapons play as always. Only in games this PC hosts (every player in them).
- Main menu: CAMPAIGN, MULTIPLAYER, HOST GAME, SETTINGS, MESSAGE OF THE DAY and WHAT'S NEW, then FIREFIGHT, FORGE,
  THEATER and FRIENDS under COMING SOON. The first launch starts on MULTIPLAYER, later ones on the row you used last. Y
  opens the network's settings, START (or Tab) a menu of PLAYER, CONTROLLER, KEYBOARD, SETTINGS and QUIT, and B asks
  before quitting. Small text never goes under 12 pixels (720p at 130 % stays readable).
- MULTIPLAYER: SERVER BROWSER, MATCHMAKING, JOIN BY ADDRESS, JOIN LAN GAMES, JOIN WITH INVITE and HOST A SERVER, each
  with its description in the row. CREATE GAME is the main menu's HOST GAME now.
- MATCHMAKING: one row a playlist (CASUAL, BTB, COMP): A on one joins your party to its AE server, trying the
  playlist's next server when one is full. When the servers turn the join down it says why (their version against
  yours). CASUAL, BTB, COMP, CLASSIC COMP (the modded discs' 2v2) and MODDED & COMMUNITY; the playlists are
  `matchmaking.txt` beside the game.
- PARTY: X (or F, or a click on MY PARTY) opens your party: each player's card, A for a new profile, Y to remove a guest
  (asked first), ADD A PLAYER for a controller to join, and PROFILES. A guest's own B asks STAY or LEAVE, STAY first,
  so a stray press keeps the seat.
- PROFILES: A or a click makes a profile the primary one, Y (R) edits it.
- MESSAGE OF THE DAY: after an update (and once a day for news from the AE servers) it opens before the main menu, never
  waiting more than 4 s; with no news it shows the release's notes. WHAT'S NEW shows every release's notes from the
  game's CHANGELOG.md, newest first, with a badge for the ones you have not read.

### Fixed

- Kill feed: a server's welcome message and the other chat lines in that corner no longer cover the kill feed; a line
  that would reach it is drawn just above it.
- First start: COMMUNITY SERVICES no longer shows the game's old menus through it. On Windows, the first start's
  questions are Windows' own dialogs now, sized for the screen's scaling (their buttons cut their words off before).
- First start: the window that asks where Halo's maps come from is short now, so its buttons stay on a small laptop
  screen (with Windows' display scaling they were below the bottom edge). Its buttons read Xbox disc (.iso), Halo PC / CE,
  MCC folder, Make folders and Quit.
- Loading screens: with NO WAIT (or the loading screen off) a level loads with no loading tones; they played over the
  load, however short.
- Death camera: it stays on your body until you respawn or press A, LB or RB; the old camera's switch to the next player
  no longer cuts in after a few seconds (in a game without teams it cut to an enemy). After your own grenade or fall it
  looks at no one; it used to turn to the last player who killed you.
- Crouch jumping with a pistol (the magnum, the plasma pistol, the needler): the player keeps the weapon at the ready in
  the air and on landing, as with every other weapon. The arms dropped as if empty-handed.
- Bots: they get out of the way of other players' grenades, not only their own. Better levels do so more often and
  sooner (RECRUIT never).
- Bots: in a fight they hold whichever of their two weapons suits the distance (a sniper rifle or a rocket launcher is
  put away up close, a pistol is drawn for a far target), and they do not switch back and forth. From NORMAL up they
  treat the assault rifle and other spray weapons as close-range weapons: past about 7 units they fight with the
  pistol or the rifle instead (they used the assault rifle at any range).
- Bots: a bot hunting the player who keeps killing it no longer stands for long under them a floor below; after 2 s it
  gives the spot up and plays on (it also skipped power-ups meanwhile).
- Kill feed: it no longer lands at the screen's left edge when the motion sensor's place reads wrong (issue #9, 2560x1440);
  it stands where it does while you are dead.
- Map sharing: a joining player downloads a map several times faster (a 208 MB map in 41 s, was 3.5 minutes on the
  same machine). The download read about one block a frame, whatever the host sent.
- Ragdolls (EXAGGERATED, MODERN, MIXED): a body killed by a bullet no longer flings a limb off a second after it
  falls. The body's joints and the walls it lies against no longer push it.
- Ragdolls: a player's body (and a bot's) falls by RAGDOLLS: PLAYERS; it used the AI's choice. MODERN goes limp at
  death, with no stock death animation first.
- Ragdolls (MODERN): a body shot or meleed falls the way the shot came: a hit high
  tips it back, a hit low sweeps its legs, never a spin on the spot. Bullets and melee push it by weapon (a sniper
  harder than a rifle), and a hard blast tumbles it end over end.

### Changed

- A new install starts with the original game's graphics, so an older laptop starts light: anti-aliasing and
  anisotropic filtering off, stock model detail and lighting, the stock field of view, no shield glow, overshield look or
  first-person legs. SETTINGS > VIDEO and VIEW turn them on. A config.toml from 0.7.8 to 0.8.0 keeps what it had.
- Ragdolls are a testing feature for now, off unless you turn them on: RAGDOLLS: PLAYERS (TESTING) and RAGDOLLS: AI
  (TESTING) in SETTINGS > VIEW start at NONE (the original death animations). A choice you made before stays.
- Death and follow cameras: when you die the camera starts at your eyes and eases out over a second to your body,
  looking past it at your killer while they are in sight; move the right stick to orbit your body. It stays until you
  respawn, or until you press A, LB or RB (from 3 s in; with FOLLOW CAMERA at LONG WAITS, the default, on a long respawn
  wait); with no respawn coming (out of lives, or the next round's) it moves on by itself after 5 s. The follow camera sits behind the player it follows and turns with where they aim, smoothly; a
  change of player cuts with a quick fade in, gliding only to a player close by and in view.
- Post-game carnage report: A opens the highlighted player's card (X still does), Start (or Space) is the host's
  Continue, and B asks "Leave the game?" before leaving.

## 0.8.0-beta - 2026-11-09

Beta. Split-screen parties stay together, new CTF and vehicle rules, a melee lunge and grenades you can shoot, cleaner
weapon sounds, the Protomag, and OpenCE build-343.

### Added
- A split-screen party stays on one team: as host of a team game, players on one machine join the same team, move
  together on SWITCH TEAM, and are balanced and shuffled together (AUTO TEAM BALANCE, SHUFFLE TEAMS; the death balance
  moves only a player alone). New gametype row KEEP PARTIES TOGETHER (TEAMS, ON; OFF plays as before) and setting
  `game.keep_parties_together`. In-game CHANGE TEAMS and the host's moves stay per player.
- GAME OPTIONS, CTF: FLAG RETURN, HALO CE / HALO 2 / STAND-BY. HALO 2: a dropped flag goes back after 30 s (or FLAG
  RESET TIME), and the time stops while an enemy is by it. STAND-BY: its team stands by a dropped flag to send it back
  (30 s alone, about 6 s with one defender, faster with two); a touch does nothing and an enemy by it stops the count.
  Off (HALO CE) by default.
- GAME OPTIONS, CTF: FLAG PICKUP, TOUCH / HOLD. HOLD: the enemy flag is taken by holding the action button by it, as a
  weapon is picked up; your own flag stays a touch, and bots take it with a touch as before. TOUCH by default.
- GAME OPTIONS, SPARTAN: SHIELD BLEED, CLASSIC / HALO 2. HALO 2: when a shield pops, the damage left over goes on to
  health without the shield's own multiplier (weapons strong against shields carry less into health, explosions more).
  CLASSIC by default.
- GAME OPTIONS, VEHICLES: MIXED-TEAM VEHICLES, OFF / ON. ON: an enemy riding in a vehicle no longer keeps a player out
  of a free seat of it (enemies can ride in the same vehicle). OFF by default.
- MELEE LUNGE (GAME OPTIONS, CONTROLS, after MELEE UNZOOMS): OFF (Halo CE's melee, the default), AE or STRONG. A melee
  at an enemy just past the melee's own reach carries you a step toward him as you swing, with the weapon's own damage;
  closer than 0.8 it is Halo CE's plain melee. AE reaches 1.1 units, moves 1.5 units a second, pulls the aim 1.5 degrees
  a tick sideways only; STRONG reaches 1.05, moves 4 a second, pulls 4 degrees; once a second either way. Every
  machine works it out from the melee press and the gametype's rule, so your own lunge shows at once in an online game.
  The rule needs an Arena Evolved host; no network version changes.
- SHOOTABLE GRENADES (GAME OPTIONS, WEAPONS, after GRENADES ON MAP): OFF (the default) or ON. A bullet that passes a
  thrown grenade, in the air or lying, or a grenade pickup, sets it off, and the shooter gets the kill; a wall in between
  blocks the shot. The host decides and tells the others, so everyone sees the blast together; a machine that is not an
  Arena Evolved one lets its own copy go off at its fuse. No network version changes.

### Changed
- The EVO RIFLE kills with five rounds to the head, as a competitive rifle should: the fourth round breaks the
  shield and carries nothing past it, the fifth to the head kills (seven to the body). The DMR stays at four.
- The HJ MAGNUM kills with five shots to the head (four take the shield down and carry nothing past it), fires faster
  (about 3.75 a second) and has no spread or kick; its 2x zoom and magazine stay as they were.
- The PERFECT medal takes a paced kill: the kill has to come within twice the weapon's fastest time and a second (it
  was half again and half a second), so a steady five-shot Evo kill of about 3 s counts.
- ANNOUNCER (SETTINGS > AUDIO) has a new default, AUTO: with MCC installed, MCC's announcer announces the game; without
  it, the game's own (CLASSIC). An existing install is asked once, with the other new settings; an announcer you picked
  stays.
- A Steam Workshop mod pack whose folders are named in other capitals (HaLo1/MaPs) has its own shared bitmaps and sounds
  found on Linux too (test cases after GulchCE's, by chestahh).
- A split-screen player who quits no longer keeps a dead view: the others' views grow at once (two players: the other
  goes full screen; four: three views). The quit player stays in the scoreboard as quit.
- CTF's SUDDEN DEATH also holds while an enemy is by a flag (a contest), not only while a flag is carried, and the game
  goes on 5 s after the last of it.
- The starter pistol is now the PROTOMAG: its name in the menus, the pickup lines and HUD > RETICLE > WEAPONS.
  Dedicated servers start players with it by `start=protomag`; 0.7.10's `start=starter_pistol` still works.
- Weapon sounds: the Protomag fires a new shot (the Digsite mod's E3 rifle single shot, mixed for the pistol); the
  battle rifle's, DMR's, Evo's and carbine's shots end in a short echo instead of a long ringing tail, and the room's
  own echo does the rest.
- Dedicated servers: in the map vote, two entries of one map and gametype that start with different weapons read apart
  (the gametype, then the start weapon: "PROTOMAG", "MAGNUM").
- Dedicated servers send maps faster by default: 10240 KB/s (`network.map_share_upload`; a game hosted at home keeps
  4096). A server whose config.toml already names a value keeps it.
- From OpenCE build-343 and its testing line: a player whose machine left while held for a map download is taken out
  of the game; co-op cutscene sound and dialogue no longer repeat on dedicated servers; scope blur edges, zoom labels,
  widescreen chapter titles, lens flares, shadows, camera shake, contrails, flags, lightning and the flashlight move per
  tick or draw cleanly; sound doppler and a short fade where a sound is cut; the server browser's ping dots and two more
  built-in master servers. Arena Evolved keeps its own STICK DEADZONES.
- Dedicated servers log why a joining machine timed out (what it was sent and what was heard from it), to trace
  joins that hang.

### Fixed
- An announcer pack speaks only the medals an announcer says aloud in play (multikills, sprees, killjoy, revenge,
  first strike and a few more), not every medal it has a line for.
- Callouts: the Selene voice is back, with a new take of her "sniper is up" line.
- A server no longer ends with an engine assert on a map (Digsite's Levee) whose surface planes are a little over unit length: the plane is made unit length when the surface's collision prism is made.
- Bots no longer keep choosing a goal that no route reaches from where they stand (Digsite's Boarding Action decks, Chiron's side rooms, Platoe): a bot that stands stuck on a goal on a piece of the level its own piece reaches by no walk, link or drop has that piece banned for 90 seconds, and the goals it chooses there are swapped for a roaming place it does reach (6 units off or more, else 2), held to for 15 seconds; a bot with no such place stays where it is instead of walking at the goal (Boarding Action's decks: 310 to 63 stuck reports in a two minute game with 6 bots). The stuck report lines name the sizes of the bot's piece and its goal's.
- A bot standing on a surface that an object (a scenery rail or crate across its edge) closed to its searches opens the surface again when there is room above its feet and it has stood there for 5 seconds, so that it can start a search: Imminent's spawn platform kept a bot stuck all game, and Boarding Action's decks did the same.
- Bots on Workshop maps no longer stand all game on a platform or ledge no walk or jump leaves (Weld's team spawn on its raised platform): a piece of the level with no way off gets a jump down off its edge onto reached ground, a fall of 0.6 to 6 units, and the bots' links are kept to 256 (96 was filled on some maps before the walks were found).
- Lights on objects (grenade glows, plasma bolt lights, vehicle lamps) move smoothly at high frame rates instead of
  stepping at 30 Hz (from ChupathingyCE, by Milenko).
- Antennas, flags and other things the wind pushes swing the same at any frame rate (from ChupathingyCE, by Milenko).
- The loading picture keeps its 4:3 shape on a wide window, with black around it (from ChupathingyCE, by Milenko).
- Portal windows trim whole subclusters, so a cliff a portal does not wrap is no longer cut where the window ends (from
  ChupathingyCE, by Milenko).
- Drawing models skips an unused collision test when the debug vertex display is off (from ChupathingyCE, by
  startupfoundry).
- Pausing the game stops the room echo at once instead of letting it ring on behind the pause menu.
- COMBAT FEEDBACK's shield pop now shows when one more headshot of the weapon in use finishes (the sidekick and DMR
  popped early or late).

### Known issues
- The weapon content changed: players on 0.7.10 and older cannot join 0.8.0 hosts or servers (update with SETTINGS >
  SYSTEM > UPDATES).
- Android untested; a menu-hosted server is not listed; Search and Destroy has no round card (as in 0.7.10).

## 0.7.10-beta - 2026-11-09

Beta. A new starting weapon: the starter pistol.

### Added
- The starter pistol, a new weapon in the weapon cache: the Digsite mod's 00_E3 pistol, tuned for AE. Three hits break
  a shield and a fourth to the head kills (about 0.9 s), five to the body. Its damage falls off past 15 units (a body
  kill takes six far away), its shots spread wide when the trigger is held and stay on the dot when paced, a small 1.5x
  zoom, a small aiming reticle.
- Dedicated servers: `start=starter_pistol` starts every player with it (rotation entries and gametype files).
- Bots holding the starter pistol aim worse past 8 units, and land fewer far shots.

### Fixed
- A dedicated server kept one rotation entry's weapon cache start into the next entries that set none.

### Known issues
- The weapon cache changed: players on 0.7.9 and older cannot join 0.7.10 hosts or servers (update with SETTINGS >
  SYSTEM > UPDATES).
- Android untested; a menu-hosted server is not listed; Search and Destroy has no round card (as in 0.7.9).

## 0.7.9-beta - 2026-11-08

Beta. Clearer reasons when a server turns you away or removes you, Steam Workshop map packs (Digsite) that host and
join properly, split screen in a game in progress, a round won / lost screen, map pictures for every map, and a round of
fixes.

Known issues: the Android build is untested. A server hosted from the menu is not listed on the master servers. Search
and Destroy rounds show no round won / lost screen yet.

### Added
- A custom map with no picture gets one: the first time you start a game on it, AE saves a clean shot of your first view (no
  HUD, no crosshair, no weapon) as the map's picture in its previews folder, and the map lists show it from then on. A
  picture you add yourself is never replaced.
- Round modes show a ROUND WON / ROUND LOST card for three seconds when a round ends: your verdict (ROUND TIED on a tie),
  why it ended (a team eliminated, time ran out, last one standing), the round score, the round's MVP with their kills,
  and the next round's number, over the darkened game on every split-screen view. The last round of a match goes
  straight to the post-game. Guests on a build before this one see the usual round end. DEV MODE: `roundcard
  won|lost|tied` shows it with sample data.
- A game whose Steam Workshop map you don't have offers OPEN IN STEAM: the map's page opens in Steam, where Subscribe
  is one click, and JOIN AGAIN looks for Steam's download first. Its link is copied too, for a browser. A game that needs
  Halo: MCC on a PC without it offers GET MCC (its Steam store page). Joining such a game from an address or an invite
  shows the same box instead of the plain "Attention" one.
- DEV MODE: `view bots` shows the bots' board on the host: a see-through board under the top of the screen with the
  team's squads side by side (leader, order or role, leash), each bot's number, name, the system that chose its goal
  (SQUAD, VANTAGE, POWER, ROUTE, HUNT and the others), the goal and its distance in metres, and FIGHT, STUCK, NO PATH or
  TETHER; a WHY line at its foot (the focused bot's last reason, else the team's newest in the last 30 s); numbered tags
  by the names of the bots in view, pips at the screen's edge for those out of it, and the focused bot's walk to its
  goal. Aim at a bot to focus it, or `view bots <n>` pins bot n (`view bots aim` unpins); `view bots enemy` shows the
  other team's board without tags; `view bots off` hides it. Each split-screen view shows its own team. Off by default,
  for the session only; nothing is sent over the network.
- Match films: `debug.match_film` (`off`, `people` or `all`) writes one text file per hosted game to the `films` folder
  of the config folder: every player's and bot's position ten times a second and the game's events (spawns, deaths with
  their cause, kills, damage, shots and hits, the objectives), in the objective log's one format. `people` records a game
  once a person is in it; `debug.match_film_budget_mb` keeps the folder in size. `tools/ae_test/match_metrics.py` turns
  films into JSON (paths, grids, stuck spots, fights) and compares two.

- HOST A SERVER: A on PLAYLIST opens the playlist editor (CREATE GAME's, on the same playlist.txt); B comes back with
  the count shown.
- The MCC announcer names a TERRITORIES, JUGGERNAUT or Bomb game at its start, where the map says its engine's name
  (Bomb's says none), and says "round over" when a round of ELIMINATION, EXTERMINATION or ATTRITION ends. An announcer
  without a line keeps the map's own.

### Changed
- Callouts: Aurora is the default voice (was Cori). The Selene voice is held back until a line of hers is fixed, and
  Bastion is left out (Solace is the male AI voice). A player who chose either hears the first voice of voices/ (its
  folder from an earlier download, if still there, still speaks).
- Bots no longer go for a power item or weapon that hangs in the air out of reach (Workshop maps hang theirs to be shot
  down): an item more than 1.5 units above the ground under it, a crouch jump and a grab, is no goal, so they stop standing
  under it jumping.
- MCC: Steam's MCC is used by every install that finds it. An install left on "ask" from before turns it on; one that
  said "no" is asked once more (MCC FOUND: USE MCC FILES / NOT NOW); MCC not found in any Steam library says so once a
  version, with LOOK AGAIN (Windows and Linux). A join the host refused with a known cause shows its own words instead
  of falling back to the tunnel, and a needs-MCC refusal with MCC here but off offers USE MCC FILES.
- PROFILES: Y is "Switch primary profile"; the profile in use is tagged PRIMARY, and the screen's top line says
  "PRIMARY: <name>".
- A Steam Workshop map (`<name>@ws<item>`) keeps its own battle rifle and needler: the battle rifle and needler packs,
  meant for the modded discs and demakes, no longer replace a mod's own weapons.
- EASY and RECRUIT bots with a one-hit weapon (the sniper rifle, the rocket launcher, a hammer) keep only a small chance
  of a head shot (aiming at the belly otherwise), a larger aim error at any distance and a slightly longer wait before the
  first shot. NORMAL and up are unchanged.
- Bots find the jumps between walkable pieces no route joins (a raised hill, a ledge), run up and jump them at the edge,
  keep that way while a King of the Hill goal moves, and give a goal up after three missed jumps: on a map whose hill
  stands on a platform (Wizard) they reach it. Level seams too narrow to matter are not taken for jumps.
- Bots: in a small CTF game, a team of one fireteam plays its own goals instead of all defending.
- Bots: a driver with a person aboard keeps driving and no longer gets out at its goal.

### Fixed
- Split screen joining a game in progress: every signed-in player on the machine now gets in (each one beyond the first asked for nothing before, so a bot-filled server never made room for them), and the pause menu no longer freezes: a pad that no player was bound to dropped every press once its START had opened the pause.
- MCC Workshop maps (the Digsite pack and others) show their own picture on the map lists, the lobby and CHANGE MAP: the
  item's Large picture, else its Thumbnail, which are palette PNGs the picture loader refused before.
- A dedicated server's lobby no longer sends away a machine that is still downloading the map when the game ends: it
  stays while the map keeps coming, and its player joins once the download is done.
- A dedicated server whose next map fails to load (a Workshop map whose textures cannot be converted, say) no longer ends
  the session for everyone: it goes back to its lobby with its players, counts the failure against that rotation
  entry (left out after two in a row), and starts the next entry from the lobby countdown.
- Reloading with the trigger held kept the crosshair bloomed to its widest through the whole reload; it settles during the
  reload as it does at rest (the weapon's cone settles with it: the first shots after such a reload are not at full spread).
- The objective log named the bots of a dedicated server or a LAN host as people (`b=0`); they are bots (`b=1`).
- Split screen: a player with MEDALS off heard no announcer line for their multikills when player 1 had MEDALS
  on; each player's own MEDALS decides now.
- Joining a game in progress whose map you had to download could leave you in the lobby with no player until the
  server dropped you. The join now asks again for its player until the host has it (every 2 seconds, up to 10 times),
  and the server's log says each ask, what the joiner's build told and the last messages of a machine that timed out.
- SERVER BROWSER: a game on one map of a Workshop map pack showed the pack's first map's name (Digsite's Weld showed
  as ALBATROSS); each map shows its own.
- A dedicated server playing a Workshop map pack (Digsite) refused every map after a few, out of memory with most of it
  free: freed room is now joined and reused, and big blocks are split to fit.
- MCC maps: the PC vehicle set (`team_vehicles 1`) places every vehicle the map allows for the mode, not only its default
  few (a Digsite Blood Gulch had one warthog a side). A map's named placements, a mod's hidden switches, are never placed.
- Split screen on a wide screen: a weapon pack's scope showed the world in strips beside its dark surround; the surround
  fills the view now.
- MCC Workshop maps with in-map switches (Digsite): the talking timer, navpoints and taunts no longer turn on for
  players on a dedicated server; each player's game follows the server's switches.
- The menus no longer read a profile's empty saved game (20 MB) each time they load, nor log "checksum failed on
  persistent storage".
- Dedicated server: the "rotation shuffled" log line names the entries left out apart from those that play.
- Being kicked in the middle of a game now tells you why. A kick for being away used to end with a "Disconnected" box
  about the LAN; the reason the server gave is now read before the box comes up.
- A ban sends its own refusal, not a stale one: the first ban on a slot could tell the player to update the game.
- Every removal has its own title and plain words: KICKED FOR BEING AWAY ("You were idle for 5 minutes, so the server
  made room. You can join again."), KICKED BY THE HOST, VOTED OUT, BANNED and REMOVED FOR GAME SPEED.
- The page for a player removed from a server's lobby names the real reason (a kick, a vote or a ban) instead of always
  saying an admin removed you.
- An Elimination game that turns away a copy without it now says so; it showed the grenade-types text because both
  refusals shared one code.
- A join the server turns away now says why: a VPN not allowed, a Discord account needed (or too new, or already
  playing), a server for Arena Evolved players, a PC that sent no machine id, no player joining within 15 seconds, and
  the last places kept for admins (it said the game was full).
- A kick or a vote kick tells you how long you are held out ("You can join again in 1:58"), and a join during the hold
  says how many minutes are left.
- A Workshop mod pack that ships its own bitmaps.map and sounds.map in its item's folder could not be hosted (a
  dedicated server hosted the same map again every few seconds): the item's own files are looked at first. A rotation
  entry whose hosting fails twice in a row is left out (logged), and the next one is hosted.

## 0.7.8-beta - 2026-11-08

Beta. Servers you can find and join, the music and announcers of your own MCC installation, ragdolls, two round
modes, a modern controller look and new defaults.

Known issues: the Android build is untested. A server hosted from the menu is not listed on the master servers. A
server behind a tunnel that carries only the internet-play port cannot be joined by address: tunnel the game port's
UDP and TCP.

### Added
- Ragdolls (from Content Evolved, by thelinkin3000): a body can fall as a ragdoll from the moment it dies instead of
  playing its death animation, pushed the way the killing blow came and moved again by blasts. `game.ragdoll_players`
  (players and bots) and `game.ragdoll_ai` (the campaign's AI) in config.toml: `none` (the death animations
  as before), `spaghetti_western` (light, freely swinging limbs) or `exaggerated` (a heavy torso, limbs that keep out of it, joints
  that drag, thrown far by blasts). Each machine draws its own; nothing sent over the network changes, so players with
  ragdolls on and off play together, and a body can lie a little differently on each screen.
- Ragdolls: two more choices. `modern`, after a later game's ragdolls: a shot or melee kill plays the death animation
  for 0.3 seconds (or until the body lands) and goes limp from that pose, a blast's kill goes limp at once with a turn
  and a pop up; one rigid torso, heavy legs and light arms, knees and elbows that bend only so far (looser for a moment
  as it goes limp), more gravity, dry friction in the joints and on the ground, a small bounce, blasts pushing less
  than `exaggerated`. `mixed`: the original death animation plays for most of its length, then the body goes limp with
  `modern`'s physics: the default for players, bots and AI. Earlier names of these choices still read as them.
- MENU MUSIC (SETTINGS > AUDIO): with MCC installed, the menus can play the music in the player's own MCC installation,
  shuffled (MCC SHUFFLE) or in order (MCC IN ORDER), or none (OFF); CLASSIC keeps the title theme. The music is read where
  MCC keeps it, nothing of it is shipped; a song plays on where it left off when the menus come back.
- ANNOUNCER (SETTINGS > AUDIO): with MCC installed, an MCC game's announcer can announce the game in place of the
  classic one: medals with a line of their own (multikills, sprees and more, with MEDALS on), the modes' names, flag and
  hill events, the clock to win and game over, and EXTERMINATION's name when it starts. Its lines are read from the player's own MCC installation, nothing of it
  is shipped; an event it has no line for keeps the classic line, and the item callouts keep CALLOUT VOICE.
- PROFILES: a profile can be renamed (EDIT's RENAME row; type the name as for NEW PROFILE). The profile's save folder and the
  name inside it move in one step and everything else stays: colour, controls, campaign progress, settings. An empty name,
  a name another profile has, characters a name can't hold and a profile another split-screen player plays with are refused.
- Dedicated servers: a rotation rule `start=<weapon>` (`pat_chillout@pro:ae_comp_ts+start=sidearm`) sets an entry's first
  starting weapon on any gametype, the weapon packs' (battle rifle, EVO rifle, sidearm, scoped magnum...) and the stock
  weapons among them; the rest of the gametype stays. An unknown word is logged and the entry plays unchanged.
- AIM CONTROL (SETTINGS > CONTROLS > CONTROLLER): CLASSIC is the look as it always was; MODERN gives a controller the modern
  gamepad look: a smoother stick curve, a turn that speeds up the longer the stick is held all the way (up to 3 times
  sideways, 2 times up and down; LOOK ACCELERATION OFF or 1 to 10 sets how fast, shown with MODERN), separate vertical look
  sensitivity, and dead zones of 12 % on each axis and then on the stick (DEFAULT for the right stick, 12.5 % for the left;
  a set DEADZONE counts on both steps, or LOOK RADIAL DEAD ZONE sets the look stick's radial step alone).
  The mouse is untouched; stick layouts DEFAULT and SOUTHPAW.
- EXTERMINATION and ATTRITION, two round modes on the ELIMINATION layer (AE EXTERM, AE ATTRIT). EXTERMINATION: the dead
  respawn, a team all dead at once loses the round, 2:00 rounds, first to 5; a time-out with no team wiped is a tied
  round, and after three ties the team with more kills over the match wins it. ATTRITION: each team shares a pool of
  lives, LIVES LOW and NO RESPAWNS calls, downs and revives once the pool is empty. Players need 0.7.8 or later.
- Gametypes (seeds revision 32): AE EXTERM and AE ATTRIT are built in (the round modes), and the free for all preset is shown
  as AE ELIMINATION CLASSIC/CE. A save from 0.7.7 gets them on first start; every gametype you made is kept as it is.

- ENEMY COLOR and ALLY COLOR (HUD > RETICLE): the colours your crosshair and a weapon's own reticle take over an enemy in
  range and over an ally (red and green by default; orange, yellow, cyan, blue, magenta, white).
- BENCHMARK: `debug.benchmark standard` (or `HALO_BENCHMARK=standard`) plays Blood Gulch, Damnation, Sidewinder and Chill Out 15
  seconds each, a local Slayer game with `debug.benchmark_bots` computer players (15), the player unhurt and the view turning
  at the same rate every run, with 3 seconds unmeasured at the start of each map. It writes `benchmark.txt` in the data folder:
  one line a map with the average frames per second, the 1% low, the median, 99th percentile and longest frame and the frames
  over 33 ms, and one for all of them, with the settings that matter (and a log line a map). A list of `map:seconds` names
  other maps (a campaign level a10 to d40 by name too), `debug.benchmark_manual` leaves the view to you and
  `debug.benchmark_quit false` goes back to the main menu instead of quitting. `bots.count` is put back when it is done. From
  Halo Content Evolved (Watanoge/halo-content-evolved), AGPL-3.0-or-later.
- DEV MODE `ttk` and `dummy`, for tuning a weapon: `ttk on` answers every kill with `ttk: <killer> -> <victim> <weapon>
  <seconds>s, <hits> hits (<head> head)`, the time from the killer's first damage to the victim in that life (shield or body) to
  the death, in the console, in the log and in the event stream. `dummy [<n>] [here|<distance>]` adds bots that stand still and
  never shoot, 10 units ahead of you and facing you unless told otherwise (in a team game, on the other team); each heals to
  full 3 seconds after it was last hurt and comes back where it stood 1 second after it dies. `dummy clear` sends them away.
  A local game's bots, as `bots` is.
- DEV MODE `hud`, for placing a weapon pack's HUD pieces: `hud` lists the held weapon's HUD tag's pieces (number, kind,
  picture) and `hud <i> <dx> <dy> [<scale>]`, `hud <i> hide|show` and `hud reset [<i>]` move, scale and hide one live, where the
  game draws it (HUD STYLE CE; the tag is not changed). `hud save` keeps the numbers in `hud_offsets.txt` in the config folder,
  read at the start, to copy into a pack's recipe by hand.
- DEV MODE `viewmodel place <right> <up> <forward> <yaw> <pitch> <roll> <scale>` moves, turns and scales the first-person
  arms and gun as one piece (model units and degrees, in the camera's frame), so a gun keeps its hands; `viewmodel probe`
  writes where the held gun's markers sit, and `tools/viewmodel_fit.py` turns two probes into the `viewmodel place` line that
  puts one weapon where another sits. `view_models.txt` takes the seven extra numbers too.
- DEV MODE `tune`, for setting a weapon's numbers: `tune` lists the held weapon's keys with their numbers, `tune <key>
  <value>` changes one live in the loaded tags (`trigger0.rate 9`, `trigger0.spread 1..3`, `magazine0.size 30`,
  `projectile0.speed 400`, `projectile0.impact.damage 50`, `melee.damage 80`, `weapon.zoom 2`, `weapon.autoaim 4`; a pair
  `a..b` for a bounds key), `tune reset` puts them back and `tune save` writes `tune/<weapon key>.json` in the config folder.
  Only numbers the engine cannot hold are refused; not with other players in the game. Key scheme from Halo Content Evolved
  (Watanoge/halo-content-evolved), AGPL-3.0-or-later.
- Weapon pack recipes can be made from a map: `tools/weapon_pack/apply_tune.py` puts a tune file into the weapon's recipe, and
  `recipe_from_map.py` writes a recipe for one tag of a map or, with `--batch`, for every weapon, equipment and grenade it
  has, with a manifest of what was made and what was refused. Developer tools; nothing ships from them.

### Changed
- Multi Bomb (one bomb each team) is hidden from every gametype list and the server rotation until it has a bomb each team:
  a rotation entry naming it says so and is refused. Crazy King is grouped with ACTION SACK, not TEAM ARENA.
- AIM CONTROL (`input.aim_control`) is MODERN by default (was CLASSIC).
- ENEMY NAME COLOR (`display.enemy_name_color`) is RED by default (was CLASSIC).
- SHIELD EFFECTS (`network.shield_effects`, hosting) is GLOW + OVERSHIELD by default (was STOCK).
- SHIELD GLOW (`display.shield_glow`) is on by default (was off).
- OVERSHIELD (`display.overshield_effect`) is on by default (was off).
- ARM SHIELDS (`display.viewmodel_shield`) is on by default (was off).
- CALLOUTS (`game.callouts`) is ITEMS + CLOCK by default (was OFF).
- POWERUP TIMERS (`display.powerup_timers`) is on by default (was off).
- ANTI-ALIASING (`display.anti_aliasing`) is SMAA by default on computers (was off; Android and browsers keep off).
- ANISOTROPIC FILTERING (`display.anisotropic`) is 16x by default on computers (was off; Android and browsers keep off).
- MODEL DETAIL (`display.model_detail`) is NATIVE by default on computers (was STOCK; Android and browsers keep STOCK).
- PER-PIXEL LIGHTING (`display.per_pixel_lighting`) is on by default on computers (was off; Android and browsers keep off).
- INTERNET SHARING (`network.map_share_internet`, hosting) is on by default (was off).
- MOUSE STYLE (`input.mouse_style`) is MCC for a new install (was CLASSIC); an install that already exists keeps CLASSIC, with
  no switch, and the MCC sensitivity of a new one starts at 5.7, the feel CLASSIC has at its default.
- ZOOM MODE (`input.zoom_mode`) is BOTH by default (was TOGGLE): a tap steps the zoom, a hold zooms while held.
- SERVER PINGS (`network.browser_pings`) is on by default (was off), so the server browser's ping column fills in.
- WHEEL ZOOM (`input.wheel_zoom`) is on for a new install (was off); an install that already exists keeps it off, with no
  switch.
- FIELD OF VIEW (`display.fov`) and VIEWMODEL FOV (`display.viewmodel_fov`) are 85 by default (was the game's own; setting 0 still gives it).
- MULTIPLAYER GAME TIMER (`display.match_clock`) is BOTH by default (was DOWN).
- FIRST PERSON LEGS (`display.first_person_legs`) is on by default (was off).
- ZOOM BLUR (`display.zoom_blur`) is off by default (was on).
- MAP SHARING speed: a host sends maps at up to 4096 KB/s (`network.map_share_upload`, was 1024) and a player seeds them at up to 1024 KB/s (`network.map_seed_upload`, was 256).
- CALLOUT DETAIL (`game.callout_detail`) is VERBOSE by default (was STANDARD).
- ZOOM is on Z and the right mouse button for a new install (`controls.zoom`, was Z and the middle button) and THROW GRENADE on G (`controls.throw_grenade`, was the right button and G); an install that already exists keeps its keys.
- A new profile's controller layout is RECLAIMER (was STANDARD); a profile that exists keeps its layout, and the wheel and key hints follow the layout as before.
- NEW SETTINGS: a player whose config.toml still has the old defaults is asked once, over the main menu, "This version changes
  some default settings", one line a change, USE THE NEW SETTINGS or KEEP MINE (B keeps); the answer is kept, so it is asked
  once. A setting you changed yourself is not asked about, and a new install has the new defaults with no question.
- A game only Arena Evolved can join (its gametype uses Arena Evolved's weapons) is listed for other builds as
  "<name> | haloae.com" (an address that leads to arenaevolved.com), the name cut to fit: their players, who cannot join it, see where to get the game. Arena
  Evolved's own SERVER BROWSER shows the name alone.
- The dedicated server packages on the release page are Arena Evolved's own server (the game run with `--server`) for
  Linux and Windows, with a guide; upstream's separate server program is no longer built or attached.
- The server browser lists full games too by default (its FULL switch starts on, like EMPTY), so every server shows
  up; a game list you set yourself keeps your choice.
- A save can hold 500 saved games (was 200), so the seeded gametypes, the built-in ones, your profiles and your own
  gametypes all fit with room to spare. An older build on such a save lists its first 200.
- CHANGE MAP and CHANGE GAMETYPE start with every section folded (RECENT too) each time the game starts; what you open
  stays open until you quit (`display.arena_menus_fold_on_start`, false keeps them as you left them).
- The footer names the keyboard and mouse keys no button shows (wheel scroll, Tab / Shift+Tab, right-click back) when the last input was a keyboard or mouse; the on-screen keyboard's strip names the keyboard's own keys (Backspace, Space, Left / Right, Shift); the server browser's help line names the right stick's press with the key or button of the device in use.
- HUD > STOCK: the preview shows a stock reticle stand-in at RETICLE SIZE times the FOV factor against a fixed 100 % outline, so each STOCK row's change is visible.
- The map vote: a click on a game selects it and a second click on it casts the vote, so a stray click no longer votes; the vote can still be changed until it closes.
- A click outside a dialog closes it as B / Esc would, unless one of its choices is destructive.
- Enter on a physical keyboard is DONE in the on-screen keyboard.
- NAME SIZE reads in percent, like the other size rows.
- AR VIEWMODEL (BETA): the combat assault rifle now sits where the stock assault rifle does, its arms and gun placed as one
  piece by numbers fitted to the stock rifle's muzzle, ejection port and left hand.
- The first-person weapon no longer sways as you turn and walk: it stays in its place, locked to the crosshair
  (`display.viewmodel_sway`, 0; 100 brings back the stock sway, `display.viewmodel_sway_speed` how fast it catches up).
  The developer console takes Ctrl+V.
- BOTS: bots with the sniper rifle or a rocket launcher now hold the map's best overlooks for
  30 to 60 seconds, found once a map from its walkable surfaces (at most a third of a team's bots at once, half with long weapons; a bot
  leaves at once when an enemy comes close, it is shot from behind or hurt, or it gets an order or an objective), and mini squads'
  LEFT and RIGHT routes follow real side lanes through the map instead of offset points (`bots.vantage` and `bots.routes`; both can be
  turned back to the old play). Indoor maps with no good spot play as before.
- BOTS: a person's fireteam holds 5 bots at most and gives some back so the rest make a squad of 3 or more (one person with 7 bots
  gets 4, and a squad of 3). With no order, the fireteam plays its role free in a big team, and comes to the person only on a regroup
  or FOLLOW ME; in a small game it plays its role but walks back when it is more than 25 wu from the person (not while fighting,
  carrying an objective or seated).
- BOTS: REGROUP in a big team game holds: the squad comes and stays in close formation with you, in a fight too, until your
  next order (FOLLOW ME, ATTACK, DEFEND, a ping) or your death; the HUD says "squad: with you until your next order" once they
  are in. REGROUP again while they are with you lets them play free ("squad: playing free"). Small games keep their
  temporary orders.
- BOTS: a squad following you (FOLLOW ME, REGROUP) keeps closer, within 6 wu (was 9), and moves in a fire team's shapes: a
  wedge in open ground (you at the point, the others echeloned back left and right, about 6 m apart so one grenade does not
  take two) and a single file 1.75 wu apart in tight ground (corridors, ramps, doors, under a roof), changed once the ground
  has held a second.

### Fixed
- Bots: in big team games a bot of another squad no longer trails a player who leads a squad (the older wingman
  role): with no order that player's squad plays free, as the squads' rules say. Arena games keep the wingman.
- BOT TEAMS changed during a team game now moves the bots at once, one every half second: EVEN takes bots
  from the larger team until the teams are within 1, AGAINST YOU puts every bot on the other team from yours. A moved
  bot dies as nobody's kill (nothing counted, no penalty) and respawns on its new team (in Bomb rounds, at its next death
  or round). It used to keep every bot where it was until the next game. Split screen and LAN or online hosting alike.
- An invite the game copied itself (HOST A SERVER, INVITE A FRIEND) is no longer offered back as "Invite on your
  clipboard".
- Single Bomb, Single Bomb Fast and Blast Resort (and their BR and EVO starts) play rounds with a clock: best of 5 is first
  to 3 round wins, rounds of 180 s (120 s for the fast and Blast Resort ones), a round that runs out with no goal is no win. The
  first goal used to end the whole match and the round clock never ran.
- Comp Assault starts with the bomb in the middle, as its description says (anyone may carry it); the flag-spawn setting stays
  the rule for every other bomb game.
- "Invite on your clipboard. Pause to answer." no longer stays on screen for the whole game: it goes after 10 seconds
  (JOIN BY INVITE still takes the invite).
- A dedicated server's lobby card read "4 V 4" for any team gametype it could not size (a classic gametype file):
  it now shows the server's own size (max players a side).
- TEST RUN: with the pause menu open, the test card no longer covers the pause screen's game card (map, gametype, scores, time
  left). It docks 8 px under it, or, where there is no room under it (UI SCALE 130 %), above it without its key hints.
- Joining from SERVER BROWSER, JOIN BY ADDRESS or an invite no longer stops on a profile list: player 1 joins as the
  profile (or GUEST) in use. PROFILES changes it.
- Joining a game whose Custom Edition map you lack, and whose host does not send it (a host of another build, or with map
  sharing off), offers the community map repository's download in the new menus as it did in the classic server browser:
  DOWNLOAD / NO, the progress with CANCEL, the map checked against the host's, then the game is joined again. MAP DOWNLOADS
  (SETTINGS > ONLINE > MAPS) still says ask, always or never.
- SERVER BROWSER: the highlighted game no longer jumps back up while you scroll with a controller (games with the same
  name pulled it to the first of them each time the list was read again).
- 1 FLAG CTF (AE 1 FLAG, BR / EV 1 FLAG and the FAST ones): the flag changed sides every 6 seconds instead of every 3
  minutes, so the announcer called "red team, capture the flag" over and over and the flag never stayed out.
- The in-game scoreboard in a big game scrolls with a controller: the D-pad up and down turn its pages while it is held open (the game gets neither press then; not in DEV MODE), and the "N MORE" / "N ABOVE" lines show the input that scrolls that way (the D-pad glyph, or PgUp / PgDn on the keyboard).
- SERVER BROWSER could show none of Arena Evolved's servers: the public master's games and others filled its 64 rows
  first. It now lists up to 128 games, Arena Evolved's always first.
- A join from the SERVER BROWSER (or JOIN BY ADDRESS, or an invite) into a game in progress no longer leaves that screen
  drawn over the game until B: it closes as the game starts.
- A server behind a tunnel is listed on the Arena Evolved master at an address players can join. `network.join_address`
  (`HALO_NET_JOIN_ADDRESS`, `host[:port]`, the port 5150 when left out) is the game port as the internet reaches it, sent to
  the master apart from `network.public_address` (the tunnel's UDP port): the server's game port answers the master's probe,
  the master probes it over UDP and TCP, and serves it as the server's address, so a server listed is a server a player can
  join. A server that sets nothing is listed as before. Needs the master with `join_address` (the master's own change).
- Bot difficulty levels played the wrong skill numbers since the engine merge.
- Bots answer a ping on a weapon or a place and a REGROUP in a fight too: they go, or keep their place by you, while they
  shoot, instead of finishing the fight first. An order or a ping takes a bot off a vantage spot at once.
- Bots that spawn with a precision rifle (BR, DMR, carbine, EVO) now pick up a sniper rifle, a shotgun or a sword they
  find: the precision rifles count as utility weapons, below the power weapons; between two of the same worth, the one
  that reaches further is taken (a battle rifle over a pistol).
- NEED A RIDE from the seat of a damaged vehicle: a bot now comes to drive it (bots used to refuse a vehicle with its hull
  nearly gone, even when called to it).
- NEED A RIDE from a warthog's gunner seat: the bot called now takes the wheel, even when a squad mate had been going for it,
  and never a passenger seat with no one driving (it stood by the warthog, taking and dropping that seat). A bot under its
  leader's FOLLOW or REGROUP takes no vehicle of its own choosing (only its leader's, a honk or a call), a bot on its way to a
  seat it was called to is not pulled back to its leader, and a leader in a vehicle's seat no longer sends the squad walking
  off across the map. A call to come to a seat ends once the bot sits in that vehicle.
- DEV `reset` ends the fireteams' orders and the bots' calls (a test's REGROUP went on into the next test) and waits until the
  players it puts back have spawned (2 s at most), so a setup line right after it finds the bots up.
- Bots take a tank on their own in Slayer too, when it stands on open ground and they are out of a fight.
- DEV MODE: a bot that drops or refuses what it was asked (a ride, a ping) says why on the HUD; the log has the same lines
  (`bots: why:`).
- SAY TO EVERYONE and the lobby chat sent the line after the first key typed on a physical keyboard.
- A player dead at a round's end could spawn in the next round with no weapon.
- A round's reset no longer plays the survivors' death sound.
- A custom crosshair never turned red over an enemy in range on weapons whose reticle flashes instead of changing frame
  (most of them): it does now, as the weapon's own reticle does.


## 0.7.7-beta - 2026-11-07

Beta. The dedicated server line, the crosshair and the objective log.

ELIMINATION is no longer beta: its rules, zone and revives were played through. The first-person view of the assault rifle
(AR VIEWMODEL) stays BETA.

Known issues: Android does not start yet (fixed in 0.7.8). Joining a game in progress that has to download its map
sometimes never adds the player (about one join in six on a busy server); leave and join again. A server fix and a
client fix follow in the next updates.

### Added

- CROSSHAIR: draw your own crosshair in SETTINGS > HUD > RETICLE. 37 shapes (curated from Kenney's Crosshair Pack, CC0), then every
  part is a row: colour and opacity, a centre dot or plus, inner and outer lines (length, thickness, offset, opacity), the
  shape's frame, an outline, and a spread that follows the weapon's real spread, its shot kick and your movement. Up to 8 are saved
  in your profile, one is your main crosshair, and WEAPONS... gives any weapon or vehicle gun a crosshair of its own (or its own
  reticle). A live card shows it on seven backgrounds, at 1:1, magnified, in the enemy and ally colours and moving. SHARE CODE
  copies a crosshair as a short code and reads one back (a code is checked before anything is used and only sets how a crosshair
  looks). A profile starts with three
  saved crosshairs, PRECISE, SNAP and OCTA (about 22 pixels across); CUSTOM COLOR takes any colour as #RRGGBB. Every weapon's own
  reticle keeps a RETICLE SIZE, SCALING (FOLLOWS FOV or FIXED), FOV BASE (the reticle is its stock size at the game's own 70 degrees of a 4:3 view,
  the default, as before, or at 78), COLOR and RETICLE MOTION (RIFLES, as before; ALL WEAPONS, every reticle
  growing with its weapon's real spread and a shot's kick; OFF). WEAPONS... lists the rocket Warthog's, the Banshee's and the gun
  turret's guns too, and a vehicle gun's choice holds on the multiplayer maps' copies of it. Zoomed, your crosshair
  stays at the zoom's size (IN SCOPE: SAME CROSSHAIR, the default); at WEAPON'S SCOPE a weapon shows its own zoom reticle and
  the crosshair comes back when the zoom ends. The weapons' own reticles are STOCK in every list (they were WEAPON'S OWN).
  NEW, made while STOCK was the main crosshair, makes the new crosshair the main one.
- CROSSHAIR screen: EDIT CROSSHAIR... (and A on the CROSSHAIR row) opens the editor as a screen of its own. Your saved crosshairs
  sit in a strip at the top with NEW (a fresh crosshair in a free slot), RENAME, DUPLICATE (a copy, "<NAME> 2"), SHARE CODE (Y, from
  anywhere on the screen) and DELETE (asks first, CANCEL focused, and says what falls back). The crosshair you edit is on a stage at
  1:1 with a 4x magnifier and the background switch (X), over its NORMAL, ENEMY, ALLY, AT REST, MOVING and FIRING tiles; the parts
  are tabs (LB / RB): SHAPE (the 37 shapes in place: the focused one shows on the stage, A picks it, B keeps yours; LT / RT a family,
  letters jump), COLOR (the palette, CUSTOM COLOR typed or stepped as RED, GREEN and BLUE, OPACITY), LINES (inner and outer side by
  side), FRAME (frame and outline side by side) and MOTION. Rows under a switch that is OFF are dimmed and still change. B with
  changes asks KEEP or UNDO; UNDO puts every crosshair, the main one and the weapons' choices back as they were. At 4:3 the tiles
  go 3 x 2 and a tab is one scrolling column.
- GAME OPTIONS > HUD & AIDS > CUSTOM CROSSHAIRS: the host's rule. OFF, everyone sees each weapon's own reticle (their size, scaling and
  colour rows still apply). Stored in the gametype's BALL MELEE byte's bit 2 (set = off), so every existing gametype reads ON.
- Dedicated server (`halo --server`) starts from the player's own game data: Master Chief Collection maps (`<name>@mcc`),
  Workshop maps (`<name>@ws<id>`) and Custom Edition maps (`<name>@ce`) can be named in a rotation, and AE's built-in
  gametypes can be named by their menu names. A portable Linux package, a start-up summary and a hosting guide go with it.
- Bots on a dedicated server: the server fills empty seats with bots (`server.bots_fill`: off, minimum or empty seats),
  at a chosen skill, replaces a bot at its next death when a person joins, and holds a dropped player's seat for a
  rejoin. A bot-only server can run on its own (`server.bots_alone`).
- Rating groundwork (not visible in menus yet): levels, points, quit protection, matching window, team balance and an
  offline roster, with tests.
- An MCC player joining a game no longer compares the main menu's map version with the game's.
- The objective log (`debug.objective_log`) names more: a bot found stuck (`ev=stuck`, at the events level too), a player
  boarding or leaving a vehicle (`veh_board`, `veh_exit`: the vehicle's tag name and the seat) and picking up a weapon
  (`item_take`), the bomb's arming in the goal (`plant_start`, `plant_cancel`) and its sending home (`bomb_reset`), a Race
  flag and lap (`race_flag`, `race_lap`), and Elimination's rounds, downs, outs, revives and zone phases
  (`elim_round_start`, `elim_round_end`, `elim_down`, `elim_out`, `elim_revive`, `zone_phase`). The older log lines are
  unchanged.
- Dedicated servers: an Arena Evolved player in a server's lobby sees AE's own page: the server's name, region and who
  can join it; the game coming up with its map picture and rules, what happens next (waiting for players, the vote with
  its seconds, the winner, the count, the map download), the next games of the playlist or the vote's choices (one vote
  for each PC), CHANGE TEAM under the server's own rule, THIS SERVER with its message of the day, its chat commands,
  each team's people and its bots on one line. Players the server gave a role run it from RUN THE SERVER; X opens a
  player's card. A server sends this to Arena Evolved machines only (a new lobby message older builds ignore).
- In-game admin: your game signs in to a server's moderation only where you have a role there (a server you started, or one
  whose admins.txt lists your key); a server that does not list your key never receives it. PROFILES has a MODERATOR KEY row
  that copies the key to give to a server owner. UP NEXT (the next game of a rotation) is a moderator's action by default;
  command_access.txt can lock it to admins.
- HOST A SERVER works on Linux and Windows: a hidden server process, stopped from the menu, found again after AE restarts;
  JOIN IT WHEN READY waits for the server's game port and joins at the address the game hosts on.
- Dedicated servers: the map vote keeps out the last games (`server.vote_no_repeat`), draws choices by `+weight=1..5`, takes
  `!nominate <map>`, and `!rtv` ends a game by majority. `!extend` exists (`server.vote_extend_minutes`) and is off by default.
  Entries a player in the lobby cannot play are skipped; a game that needs Arena Evolved refuses other builds with a clear
  reason; the listing tells who can join now, and the server browser shows a WHO CAN JOIN NOW tag (ANYONE, AE, AE+MCC).
- Dedicated servers ask each Arena Evolved player which MCC maps they have; the lobby, the map vote and `!nominate` skip
  entries a player there cannot play and tell the player what is missing. A player without MCC's files who joins a server
  whose lobby plays an MCC map is put on a game they can play, or told "This game needs MCC files".
- Server web page: new screens for API keys, restart and stop with a countdown, backups, and access (admins, whitelist,
  reserved seats); bans export and import as JSON. Empty lists say what they are waiting for, reloading the page no longer
  uses up the sign-in allowance, and settings explain themselves in plain words.
- Server container: the image builds and runs with rootless podman (read-only root, uid 10001, no capabilities); a client
  joins through the one published UDP port; new notes in the server guide.
- DEV: `dev seat [driver|gunner|passenger]` puts the host in the nearest vehicle's first free seat of that kind.
- Dedicated servers apply `network.team_change` to team changes in their lobby too. A player removed from a server's lobby is
  told so, not "Failed to join". Map pictures saved as RGB PNGs show in CHANGE MAP and the server lobby.
- Map downloads from servers behind a tunnel or a forwarded port: a player missing a community or pack map now gets
  it over the game's own connection, through a forwarded game port and through invite or internet-play joins alike.
  So a server reached only at its game port, such as the official servers behind their tunnels, sends its maps.
  Players of 0.7.6 and earlier still need TCP 5153 to download. Players of 0.7.7 joining a 0.7.6 host download as
  before.
- The official Arena Evolved servers (the AE Official, Comp Test and BTB+ games listed on arenaevolved.com) are run with this
  line: a player behind a tunnel joins them from the server browser or by address (a tunnel to the game port; the hosting guide
  says how), takes a bot's seat when the game is full, and gets a missing map over the game's own connection. A hosted
  server lists on the master servers only when it was given a publisher key; HOST A SERVER's server is found on the LAN, by
  invite and by address.
- SAY TO EVERYONE (RUN THE SERVER) and the server lobby's chat type again from a pad, the mouse and the keyboard: the text
  box had no room, so every key beeped.
- The crosshair editor: LT / RT do something on every tab and the footer says what (a family, a page, a column, the next
  block); the state tiles keep a margin around the crosshair at rest and in bloom; RED, GREEN and BLUE are sliders (drag the
  track, or left and right); UNIVERSAL shoulder buttons are flat bumpers and triggers are tapered.
- A kick, a ban, an AFK kick or a server restart now says why ("You were removed from the server: away too long (AFK)",
  "The server restarted.") instead of "LAN game has closed down". Joining a tunnelled server by address no longer shows the
  stock "network cable" dialog while the tunnel try is still going.
- Moderators can no longer kick, ban, mute or move the owner or a key-row admin of equal or higher standing; the whitelist and
  name bans leave bots alone; a revoked key or removed admin row closes its remote console; HOST A SERVER never adopts or stops
  an unrelated process; a stale player card no longer acts on another player.

### Fixed

- FIRETEAMS: the bots of the squad you lead follow you everywhere only in BIG TEAM games (the AE BTB and BTB+ gametypes; any other
  gametype with more than 4 on a team). In 4v4 and smaller games they play their usual role for the mode, as a bot-led squad
  does, and follow you only after your FOLLOW ME; the other calls work as before. In those games your calls are temporary: the squad goes back to its role when the order is done and it has been out of a fight for 5 seconds, when you die, when the objective changes hands (flag, hill, bomb), or after 30 s (REGROUP) or 45 s, leaving one by one. The log says which rules a game uses
  (`ae fireteam: arena rules (...)` or `big team rules (...)`).
- A Bluetooth Nintendo Switch Pro Controller paired after the game had started was never picked up on Linux until the game was
  restarted: the system makes its input device unreadable when it appears and readable a moment later, and the game only looked
  once. The game now notices when the device becomes readable (set `HALO_PAD_UDEV=1` for the old way).
- The Social Map Pack maps converted for Xbox-format play (`sympathy@smp` and the others) showed the hands and no shotgun in first
  person. A weapon whose first-person model is its own world model now uses the model of its first-person animations on every
  map, as it already did on Master Chief Collection maps.
- EDIT CROSSHAIR: a profile's WEAPONS table longer than 159 characters is kept (a player's own settings take 1023 characters, as the
  game does) instead of working until the next start; a setting the profile cannot keep is refused, not half-kept. A split-screen
  player switch on the page builds that player's own CROSSHAIR and WEAPONS lists; NAME and SHAPE count as changes and UNDO puts the
  whole crosshair back, name and shape included; DELETE THIS CROSSHAIR leaves the deleted slot, so the next edit never makes it
  again (none left: back to HUD). INNER OFFSET and OUTER OFFSET are named INNER GAP and OUTER GAP (the codes are the same). The
  state tiles of the live card draw the crosshair at 2x with the label under the swatch, and MOVING and FIRING play the real motion
  in a loop (1.2 s and 0.6 s; a motion switched off shows faded, with OFF). A short card keeps clear of the footer.
- BUTTON PROMPTS: UNIVERSAL face buttons are drawn as a white chip with the button's place knocked out as a large dot (the other
  three small and faint), so A, B, X and Y tell apart in every footer, at any size.
- ELIMINATION: a bot that is hit while walking to a downed player keeps walking (only a hit at the orb, or an enemy within
  5 units, stops it), and with two orbs down it keeps the one it chose; a nearer teammate that cannot reach the same orb no
  longer stops a bot from reviving.

## Held back

Built and not yet released; text unchanged.

### Added

- The smoke grenade (built, not shipped, no row yet): under SEARCH AND DESTROY the plasma grenade throws a smoke cloud
  (the pack `packs/ae_smoke.aepack`, recipe tools/weapon_pack/smoke): a dense grey cloud, fully there for 10 seconds, then
  thinning for 3 more. What blocks the bots' sight is a smoke volume (a sphere, 2.8 units across its radius, made from the
  grenade's detonation and the game's clock: the same on every machine), not the sprites. Stock and Custom Edition gametypes
  keep Halo CE's plasma grenade. A test override: `game.smoke_grenade`.
- Weapon packs: a GRENADE LAUNCHER pack (`packs/ae_grenade_launcher.aepack`, built from the recipe
  tools/weapon_pack/grenade_launcher; slot 22 once the slot table names it): ZTeam's grenade launcher firing bouncing
  grenades, 6 a magazine, 12 to start, 24 at most. Hold the trigger to keep a grenade from bursting, let go to burst
  it; a tap leaves it to burst once it comes to rest, or at once on a player (85 at full: one strips a shield, two close
  ones kill).
- Weapon packs: a SPIKER pack (`packs/ae_spiker.aepack`, built from the recipe tools/weapon_pack/spiker): CMT's
  multiplayer spiker at AE's own numbers, a close-to-mid automatic (10 arcing spikes a second, a magazine of 40, 15
  spikes kill from full in 1.4 s, more on the body than on the shield). It needs its weapon slot (19) before a game can
  name it.
- Weapon packs: a RAVAGER pack (`packs/ae_ravager.aepack`, built from the recipe tools/weapon_pack/ravager): CMT's
  prototype ravager set up as the latest-generation ravager is, tuned for CE: three lobbed bolts a pull, fired one
  after another by the engine (a new pack behaviour, 5: older builds refuse the pack), that burst with a small splash
  (4 bolts strip a full shield, 7 kill: the third pull), hold to charge one big bolt whose burst leaves a burning pool,
  7 pulls to overheat, 1.4x zoom; in its own crimson-and-steel look with a tempered blade and
  cyan glowing seams, made from CMT's spiker textures. It needs its weapon slot (20) before a game can name it.

- Weapon packs: a BURST PDW pack (`packs/ae_pdw.aepack`, built from the recipe tools/weapon_pack/pdw): ZTeam's compact
  submachine gun in its dark texture set, firing 3-round bursts; 3 bursts kill a full shield up close, 4 at mid range.
- Weapon packs: a HEAVY REVOLVER pack (`packs/ae_revolver.aepack`, built from the recipe tools/weapon_pack/revolver;
  slot 17 once the slot table names it): ZTeam's heavy revolver in a dark red and metal finish, firing one slow, heavy
  slug (46.4 a hit on a player: two strip a shield, the third to the head kills, four to the body; a slug and a melee
  blow kill), 1.67 slugs a second, 8 a drum, 24 to start; held lower right in first person, as the HJ magnum is.

- Weapon packs: an AUTO SHOTGUN pack (`packs/ae_auto_shotgun.aepack`, built from the recipe
  tools/weapon_pack/auto_shotgun): ZTeam's modern combat shotgun as a semi-automatic close-range shotgun. No forend
  stroke on a shot; the draw racks it once and the action is worked once at the end of every reload. 2 shots kill up close (never 1), 5 at range;
  1.75 shots a second, 6 shells loaded one at a time (0.43 s a shell).
- Weapon packs: a FOCUS BEAM pack (`packs/ae_focus_beam.aepack`, built from the recipe tools/weapon_pack/focus_beam):
  CMT's prototype focus beam at AE's own numbers, a heat beam that strips shields fast and is weak on bare health, so
  that a pistol, a rifle burst or a melee blow finishes (a full shield in about 0.67 s, about 2 s of beam to overheat,
  which leaves a bare player with about 41 of 75; a battery of 333 rounds; 30 units of reach; one 2x zoom; a narrow beam;
  a soft pad rumble while it fires). It needs its weapon slot (18) before a game can name it.
- Weapon packs: a CONCUSSION RIFLE pack (`packs/ae_concussion_rifle.aepack`, built from the recipe
  tools/weapon_pack/concussion_rifle; slot 23 once the slot table names it): ZTeam's arc launcher, semi-automatic
  explosive bolts that shove players and vehicles (one bolt rears a Warthog up, two flip it): 6 a magazine at 2 a
  second, each a 1.5-unit blast of 30 at the centre falling to 10 at the edge (three direct hits strip a shield, five
  kill), a slow bolt that drops. It has no picture: its name is written as text in the prompts, the kill feed and its
  HUD.

## 0.7.6-beta - 2026-11-05

Network version 41, unchanged: 0.7.5 and OpenCE players can still join. The new 0.7.6 messages are ignored by older
builds, so a 0.7.5 player in your game does not see the new round, record and grenade information.

Beta. ELIMINATION and the first-person view of the assault rifle (AR VIEWMODEL) are BETA: they work and are played,
and they will keep being tuned.

Held for 0.7.7: ten new weapons (tactical SMG, burst PDW, heavy revolver, focus beam, spiker, ravager, auto shotgun,
grenade launcher, concussion rifle, gravity hammer), EMP grenades, the smoke grenade and the new crosshairs. They are
built, and they are not in this release.

Known issues: Android does not start yet (fixed in 0.7.7).

### Added

- ELIMINATION (BETA): round modes with downs and revives. A downed teammate is a glowing orb in their team's colour on
  the spot where they fell, with a marker (an open plus in a six-segment ring, the name and the distance) you see
  through walls. Hold [X] near it to revive: the prompt and the ring round the button show the hold. The downed player
  sees the DOWNED helmet, who is reviving them, or WAITING FOR REVIVE. BLEEDOUT (the gametype's block, off by default)
  ends a downed player's wait after that many seconds. The danger zone is drawn as a violet wall (game.zone_look a|b)
  that closes to nothing: a tint and RETURN TO THE ZONE outside it, a "DANGER ZONE CLOSING IN" line above the score
  strip, ZONE / CLOSING / FINAL ZONE in the strip, and a REVIVED line in the kill feed. Bots revive, and leave a fight
  outside the ring or near its rim while it closes (a small ring leaves its middle to fight in: bots fight in the final
  circle again, and a bot a player revived fights back). Round modes take up to 16 players. Downed players' orbs and
  revives sit on the ground, also after a death in the air. The zone wall's default look is the light curtain (look B).
- FIRETEAMS. Every bot plays in a squad of up to 5. Lead yours with the communication wheel: FOLLOW ME, REGROUP, ATTACK
  and DEFEND are orders now and the bots hold them (DEFEND keeps them within 8 wu of the spot, through fights). SMART
  CALL on a near place is FOLLOW ME, on a far place it sends the squad there. A squad you don't lead takes a role for
  the mode (defend the flag, push, hold a site, guard the ball) and keeps to it, the roles balanced between squads.
- HOST MODERATION. A on a player in the pause menu's PLAYERS page (and, hosting, in the lobby's MY PARTY) opens their
  card: MOVE TO <TEAM> TEAM, KICK FOR 2 MINUTES and BAN FROM MY GAMES. The strong actions ask first, CANCEL focused. A
  kick keeps the player's address and hardware id out of your games for 2 minutes; a ban is the engine's (bans.txt).
  The room's chat says what you did. Players on your PC and bots have no kick or ban.
- SETTINGS > ONLINE > HOSTING > BANNED PLAYERS: every ban that still holds, with the name and when; A on one asks to
  UNBAN it.
- Post-game CARNAGE REPORT: a screen after the game with every player's numbers. A local
  SERVICE RECORD (games, wins, kills, medals, per mode) is kept for each player name, and SET RIVAL on a player's card
  marks a rival, whose rows are highlighted and whose head-to-head record is kept.
- Lobby: INVITE is pinned above START GAME, INVITE FRIEND is in MY PARTY, and the pause menu copies the invite too (a
  joined PC's player may copy it). A PLAYLIST... row opens an in-place playlist editor with weights (1 to 5), drag to
  reorder (mouse drag, or hold A with a pad), and SAME AGAIN as a vote option. Every host-only row of the lobby now
  refuses a guest's pad.
- CHANGE MAP: the sections of big map libraries fold and unfold and the choice is kept; Workshop collections are named
  live from Steam, with the pack, author or OTHER when Steam cannot be asked.
- CHANGE GAMETYPE: AE CASUAL is grouped by size as AE COMP is: TEAM ARENA (4v4), DOUBLES (2v2), BIG TEAM, FREE FOR ALL,
  OBJECTIVE (SEARCH AND DESTROY, BOMB, the ELIMINATION modes) and ACTION SACK. Each group folds with A and its choice is
  kept. TEAM ARENA lists by mode: SLAYER, CTF, KOTH / TERRITORIES, ODDBALL, then the rest.
- Controller: A/B SWAP for Nintendo pads (OFF, IN GAME, EVERYWHERE) and BUTTON PROMPTS; the UNIVERSAL prompts also draw
  on the TEST RUN card.
- HUD: an OVERLAYS group in SETTINGS, with PING able to show the latency bars (the latency meter folded into it, for
  the whole PC).
- Menus: typed number fields, type-ahead in pickers and double-click to join in the browser.
- The DEV command `god [me|<player>|off]`: the named player takes no damage (host, DEV MODE, this game only).
- A pack weapon with no picture of its own shows its name as text in the prompts, the kill feed and its HUD.

### Changed

- THE WEAPON CONTENT CACHE. All of AE's weapons, the vehicle damage and the bomb now live in one file,
  `packs/ae_content.aecache` (about 87 MB), in place of a pack each. It is opened once at the start, checked against
  the build, and joined players are checked to hold the same one: a game with AE weapons is refused with a clear text
  when the file is missing or belongs to another version. Reinstall the zip, or update, to get the right file.
- Bots in vehicles: they drive Scorpions on their own, give up waiting in a parked Warthog after 3 seconds, get out of a
  dying vehicle, will not board a nearly dead one, dodge a vehicle coming at them with more care, and drive the AE
  Ghost at a speed that suits it.
- Bots on foot: dodge priority, fewer stalls (a bot pinned in place counts as stuck by its movement), each path edge
  gets its own small noise so squads do not queue in a line, and FOLLOW keeps the squad within 9 wu in a V.
- AR VIEWMODEL (BETA): the combat assault rifle's first-person view sits down and forward like the stock rifle's. Its
  hands are still placed a little differently; more tuning is coming.
- Weapon packs: the brute shot deals 50 a direct hit (0.7.5: 38), so 3 direct hits kill from full; its blast is
  smaller; its melee (74) stays. No pack draws a weapon HUD panel of its own on the CLASSIC HUD style any more.
- The follow camera sits 3.0 wu back (stock: 3.5).
- Vehicles under VEHICLES DESTRUCTIBLE smoke lightly from 70% health; the heavy smoke and fire come at the same health as
  before.
- A death by the danger zone reads ZONE in the kill feed, not FALL; the gravity hammer's melee names the hammer.

### Fixed

- Black squares under bodies, on decals and in some particle effects (the weapon cache's base layer read its pictures
  from the wrong place; found and fixed before this release).
- TERRITORIES gametypes were missing from CHANGE GAMETYPE (the list was cut off at 256 entries; it holds 512).
- Under VEHICLES DESTRUCTIBLE, small arms and vehicle guns damage the stock vehicles as the class table says (a warthog
  takes about 125 pistol rounds, 12 sniper rounds, 84 battle rifle rounds); in 0.7.5 only explosives did.
- HJ MAGNUM: the 2x scope is a round window with solid black all round it, edge to edge at 4:3, 16:9 and 21:9. Pack
  revision 32.
- A custom crosshair no longer draws over the countdown and the game over.
- HUD STYLE AE: a teammate's green triangle is hidden only when their name was drawn that frame.
- Scoreboard: DEAD for everyone who is out this round (SEARCH AND DESTROY, round modes), DOWN for a player who can be
  revived.
- A start weapon chosen for one game no longer carries to the next game; TEST RUN lists restart cleanly after a quit.
- A projectile whose owner had gone no longer crashes the game when it hits.
- Bots in a vehicle that nobody had touched believed its hull was damaged and left it.

## 0.7.5-beta - 2026-11-04

A testing build: the whole new sandbox ships for community testing (the new weapons beta, the energy sword alpha).

Known issue: under VEHICLES DESTRUCTIBLE, only explosives (grenades, rockets, tank shells, fuel rods) damage the
stock vehicles; small arms and vehicle guns do not yet. Fixed in 0.7.6.
Known issue: the HJ magnum's 2x scope overlay does not fit wide screens (it shows as a narrow oval). Fixed in 0.7.6.

### Added
- Gametypes (seeds revision 31): every AE gametype that names the weapon packs names the NEEDLER too, so the map's own
  needler is the pack's needler, on the map; the starts are unchanged. (The NHE set still names none.)
- Gametypes (seeds revision 30): AE PACKS TEST (TEAM AE PACKS TEST: AE TEAM SLY's rules with the bolt sniper, HJ magnum, brute
  shot and combat AR packs named besides the seven, stock starts) and AE NEEDLER TS (TEAM AE NEEDLER: AE TEAM SLY's rules with the
  NEEDLER pack on the map and in hand at the start), both in the TRAINING folder. The AE TERRITORIES gametypes no longer claim
  the hill moves (territories pin their hills) and say (beta). Every weapon pack is rebuilt as revision 30: new fingerprints, so a
  machine with an older pack is refused at a game that names it.
- Post-game report: with AE's menus the carnage report is a board of every player (rank, colour chip, a strip of medals,
  K, D, A and the score; a team game under a bar for each team, the winner first, a free for all by place) beside a pane
  of the player the cursor is on: weapon of choice (their three deadliest weapons), stats (kills, deaths, assists, K/D,
  best spree, multikills, betrayals, suicides, headshots, accuracy; flag and bomb games add their own numbers, ball and
  hill games their clock), points when suicides or betrayals took some off, rounds won in a round game, medals and who
  they killed most and who killed them most. Up and down move the cursor, LB and RB the other team's row (a big free for
  all: a page), the mouse's hover too. Medals show as MCC's pictures where there are some, else by name in the colour of
  their kind. A host that is not Arena Evolved sends no summaries: the board and the stats the game itself syncs show,
  the rest reads as a dash. Back in the lobby, the last game's report reopens with the right trigger (PageDown) until the
  next game starts.
- Post-game report data: the host counts rounds fired and hits (the synced shots fired and shots hit, a
  trigger pull or a shotgun shell is one shot), headshot kills, each player's medals, the weapons of their kills, who killed
  whom, best spree and multikills, and sends every client a summary of each player when the game ends (message 107; a host
  that is not Arena Evolved sends none and the report reads the synced statistics). The last game's report is kept until
  the next game starts.
- Service record and rivals: X on a player of the post-game report (A in the lobby's reopen, or a click) opens their card:
  SET RIVAL or REMOVE RIVAL, and SERVICE RECORD. Each finished game is added once to a record this PC keeps in its save
  folder (service-record.txt): for every player it saw, by name, their games, wins, kills, deaths, assists, medals by kind
  and the same split by the kind of game. The page shows the totals, the kinds and the medals; the PROFILES list opens a
  profile's own with RB, and on it, the profile's rivals. A rival (up to 8 for each profile) is marked on the post-game
  board and on the scoreboard with a violet edge, and the record counts your kills of them and theirs of you. It is this
  PC's view only. The post-game summary a host sends carries the eight players each one traded the most kills with
  (message 107, version 2; version 1 summaries still read).
- Weapon packs: a NEEDLER pack (slot 8, `packs/ae_needler.aepack`, built from the recipe tools/weapon_pack/needler):
  CMT's multiplayer needler with pink needles and a latest-generation needler's numbers (26 loaded, 78 to start,
  104 at most, 12 needles a second from the first, a needle's damage 3.57 so that 20 empty a shield, aim assist 4.25
  degrees to 10, magnetism 12.7 degrees to 30, needles at 9.5 to a range of 25, homing 60 degrees a second; 7 needles
  in one target still blow up together). A gametype that names the slot (the weapon packs byte's bit 7) replaces the
  map's own needler with it; the AE gametypes do not name it yet, and a machine without it is refused at a game that
  does (capability level 8). The weapon packs byte is a mask of eight slots now.
- Gametypes: the second-generation game's gametype settings in GAME OPTIONS (Halo CE's play unless set). MATCH: NUMBER OF
  ROUNDS (1, 2, 4, 6, best of 3/5/7) and ROUND TIME LIMIT for every mode, ROUNDS RESET MAP, RESOLVE TIES, MAX ACTIVE
  PLAYERS. RESPAWN: RESPAWN TIME MODIFIER (inheritance, cycling). SPARTAN: DAMAGE RESISTANCE, EXTRA DAMAGE, SPAWN WITH
  OVERSHIELD. WEAPONS: WEAPON RESPAWN (none, half, double), CAMO and OVERSHIELDS ON MAP. SLAYER: DEATH and SUICIDE POINT
  LOSS, BONUS POINTS. KING: HILL MOVES EVERY, UNCONTESTED HILL, TEAM TIME MULTIPLIER, camo, damage resistance and extra
  damage in the hill. ODDBALL: BALL WAYPOINT, CARRIER CAMO, BALL TOUGHNESS, CARRIER IN VEHICLES, and the juggernaut's
  movement, camo, damage resistance, extra damage, infinite ammo and overshield. CAPTURE THE FLAG: FLAG RESET TIME, SUDDEN
  DEATH, SLOW FLAG CARRIER, FLAG MELEE KILLS, the carrier's camo and damage resistance, DRIVE WITH FLAG, OWN FLAG WAYPOINT.
  BOMB: STICKY ARMING, BOMB TOUCH RETURN, BOMB SUDDEN DEATH, SLOW BOMB CARRIER, BOMB MELEE KILLS, DRIVE WITH BOMB, the
  carrier's camo and damage resistance, ENEMY BOMB INDICATOR.
- TERRITORIES (King of the Hill, team games): up to 8 territories in play at once; a team takes a neutral one by standing
  in it alone (CONTROL TIME), an enemy makes it neutral again (CONTEST TIME), and each held one scores. Bots spread over
  the territories their team does not hold.
- These settings are kept in a block of their own in the gametype file and sent to every player in the game; a gametype
  without them, and an older build, plays as before.
- Hosting: a host sends the community maps a joiner lacks: the maps of any map pack (maps_<pack>, put into the same pack
  folder on the joiner's PC, with their layouts) and loose community maps, besides the Custom Edition maps it sent
  before. Joining a game on a pack's map from the server list no longer stops at "Needs maps_<pack>/<map>.map to join"
  when downloads are on: the host is asked.
- While a map comes from the host the join texts say "Getting the map <name> from the host".

### Changed
- Sidearm pack (revision 2): the sidearm is 18 percent larger in the third-person hands and on the ground; the first-person view is as it was.
- Shield pop (Arena Evolved hit feedback): the pop plays a sound where a shield breaks, heard by those near: the stock shield depleted sound, read from the map, logged once as "shield pop: no MCC break sound, using the stock one" (a 2nd-gen sound read from a player's own MCC install takes its place once the game can read it). The white flash is raised about 1.5 times and held 0.5 s (the pop lasts 1 s).
- Energy sword (ALPHA): a lunge plays the sword's melee sound where it starts (ZTeam's melee_1 and melee_2 in turn), from the energy sword pack; a game without the pack stays as it was.
- Energy sword pack (ALPHA, revision 2): ZTeam's sword sounds are wired in: the ready sound on draw, the hum while the sword is held, the hit sound of a blow, and the drop sound when it lands (credited in the pack's CREDITS.txt). The dripping sparks off the blade are drawn about half as many and live half as long.
- Energy sword (ALPHA): the lunge is retuned and still being tried. It now starts within 3.5 units and a 25 degree
  cone, where the reticle turns red, so red means it lunges; it moves at 15 units a second and lasts at most 0.4 s. It
  stops when its target dies or gets away and never carries you past the gap it set out to close. A lunge held up
  against the target lands its blow. Numbers may change after more play.
- The scoped magnum pack is the HJ MAGNUM (BETA): the GAME OPTIONS row is HJ MAGNUM PACK ("Suppressed, with a 2x scope."),
  the weapon wheel, the kill feed and the pickup text say HJ magnum, and its unzoomed crosshair is the sidearm's (CMT's
  pistol reticle) in place of ZTeam's oval test one; the 2x scope picture is unchanged. Saved games keep working: the
  slot is still magnum_scoped, and scoped_magnum is still accepted.
- Bolt sniper: the scope crosshair ticks are laid out as the stock sniper rifle's (CE+ X's HUD had them twice as wide), so the crosshair is no longer huge.
- Halo's own maps (the 13 of the Xbox, the 19 of Halo PC, the campaign, the menus and the resource maps, and any map the
  AE catalogue credits to Bungie alone) are never sent by a host and never asked for by a guest, wherever they are kept.
  A guest that lacks one is told what to get and leaves the game at once. Before, a host would send a Halo PC map that
  a guest lacked.

### Fixed
- DEV MODE weapon wheel: the flamethrower is filed under HUMAN weapons, not COVENANT.
- The macOS download carries the weapon packs, the callout voices and the horn (`packs`, `voices`, `sounds` beside
  `ArenaEvolved.app`), and the game copies what its data folder lacks from there at each start, so a Mac player can join
  and host Arena Evolved gametypes; before, the Mac download had none of them, and the game refused its joins. The log
  names where they were found (`extras: ...`).
- The Android zip carries the same three folders, with the `adb push` line in the Android guide; the dedicated server
  zips carry `packs`, and the server guide says when a server needs them.
- The Mac guide (`port/macos/README.md`) says how to open the unsigned application the first time, where the data folder
  and `debug.txt` are, and what to do when the packs were not copied.
- Joining: a join that ends says what happened (the host turned it down, closed its game, or did not answer), not
  always "Lobby full".
- CREATE GAME > PUBLIC also turns on LIST HOSTED GAMES (SETTINGS > ONLINE), without which a public game stayed out of the
  SERVER BROWSER; PUBLIC's help says text chat is off in a public game.
- The weapon pack refusal says what to do (the newest Arena Evolved with its packs, WEAPON PACKS on), not "0.3.6 or later".
- KILL FEED: a melee kill with a pack weapon in hand (the battle rifle, the DMR...) shows as a melee, not as that weapon.
- A host tells the game's chat when an Arena Evolved player joins on another version, with both versions.
- Joining: a map that GET ALL is fetching in the lobby and that the host then makes the game's map is the game's map from
  then on. The guest is held for it until it is whole (the game used to start without it, and the guest met the
  "disc is dirty or damaged" error), and a download that fails leaves the game with its words.
- Joining: a guest whose Custom Edition map memory could not be set up (some Macs) asks the host for a loose community map
  as any other guest does. It was never asked, and the map never came.
- Maps: a Custom Edition map kept in one of AE's group folders under maps/ce (for example AE Search and Destroy) can be
  sent to a player who lacks it again when the game names it with its hash (cyberdyneb2_7ab68ae9). The host said it was
  unavailable.

## 0.7.4-beta - 2026-11-02

### Added
- BTB+: a version of every AE BTB gametype (slayer, capture the flag, king, oddball and heavies, and their battle rifle
  versions) with 2 banshees a team besides the BTB vehicles: TEAM AE BTB+ SLAYER, CTF, KING, ODDBALL and HEAVIES, in the AE
  BTB folder after each BTB gametype, with the same score, time, spawns and starts. A map places a banshee only where it
  has a place for one.
- GAME OPTIONS > FALL DAMAGE: a third choice, HALO 2: a landing hurts from 6 world units and a fall past 14 kills,
  whatever the map says (a bail from a high jet now kills). Vehicles keep the map's own limits.
- AE team gametypes WAIT FOR PLAYERS: when a team is emptied by its players leaving, the game goes on for a minute
  instead of ending at once (a host with bots fills the team as before); chat counts the minute down, and the game
  ends only if nobody joins the empty team. A team knocked out in a round game still ends the round; Halo CE's own
  gametypes keep ending at once.
- Hosting: when a player without the weapon packs the gametype uses tries to join, the players in the game read a chat
  line saying why they were turned away (at most once a minute).

- COMMUNITY SERVICES: a copy that was never asked is now asked on a page of Arena Evolved's own, before the main menu, in
  place of the old game screen: what the server browser and the game stats send and who runs them (ChupathingyCE,
  halo.milenko.org), LIST GAMES I HOST, DECLINE (focused first) and ACCEPT. The answer is the same as before and can be
  changed in SETTINGS > ONLINE > COMMUNITY SERVICES.

- CREATE GAME > GAME NAME: a row after NETWORK (not OFFLINE) that names your game in the SERVER BROWSER and LAN GAMES.
  Typed in place (up to 15 characters, Enter keeps, Esc drops; a pad opens its keyboard); empty means your profile's
  name, as before.

- HOST TEAM OVERRIDE: the host can put any player on the other team. In the lobby, a joiner's row now has the same
  < RED > arrows a bot's has (left and right move them at once); in a game, the pause menu's PLAYERS row (under GAME
  (HOST), after CHANGE MAP) lists everyone by team and asks first: the player dies now, not counted as a death, and
  respawns on the other team (round games: at their next death), their score stays theirs. The last player of a team
  cannot be moved. One chat line tells everyone, and the moved player is told on their own screen. Players changing
  teams themselves keep the host's CHANGE TEAMS rule.
- HUD STYLE AE: the item prompt. In one view the name of the item, vehicle or weapon stands over the action ("Hold [button] to
  swap") under the reticle, sized by WAYPOINT SIZE and fixed in place so a weapon's reticle never moves it; vehicle entry and flip
  are there too, and the weapon to switch to when yours is empty. In two to four views it is one line, "NAME Hold [button] to
  swap", the first line of the message list. SHIFT, ENTER, SPACE and CTRL are written as words when the button is too small to
  read. HUD STYLE CLASSIC keeps the game's line.
- Medals: pictures of Arena Evolved's own for the 31 medals MCC has no picture for (Yard Sale, Sneak King, Gunslinger, Bomber,
  Quick Draw and the rest), drawn in the MCC medal style and in UNIVERSAL whenever your MCC install is read. Credits are in
  `AUTHORS.md` and `port/assets/medals/NOTICE.md`.

### Changed
- Seed revision 28. Every Arena Evolved gametype now plays JUMP 120% (a map layout's own jump still wins), and all but the
  OCTAGON drills, FFA AE TRAINING and the practice modes play FALL DAMAGE HALO 2 (a landing hurts from 6 world units and a
  fall past 14 kills, where they had no fall damage); those keep fall damage off. The Halo 1: NHE set and Halo CE's own
  gametypes stay as they were. Capture the flag in the 4v4 and 2v2 AE CTF and AE COMP CTF gametypes (and their battle rifle
  versions) plays the map's own vehicles, where AE CTF had warthogs only and AE COMP none; the AE COMP ones also get VEHICLES
  DESTRUCTIBLE with them. TEAM AE BTB CTF gives each team 3 warthogs, 4 ghosts, 2 scorpions and 2 rocket warthogs. Your own
  gametypes are not changed.
- HUD STYLE AE: a pad's buttons in the HUD ("Press Y to switch to", the item prompt, the mark prompt and the callout wheel's
  legend) are Kenney's glyphs for the pad each player holds (Xbox, PlayStation, Nintendo, the Steam Deck's mix), white line
  art with a dark outline, on every map; the coloured squares behind them on Custom Edition maps are gone, and the d-pad's
  up and down, the sticks and their clicks have glyphs now. Keys, and the plain keycap for a key with no glyph, are the same white line art (#dde3e8, no fill). HUD STYLE CLASSIC draws its
  buttons as before, BUTTON STYLE's as upstream's; SETTINGS > HUD hides BUTTON STYLE while HUD STYLE is AE. The owner's call:
  white on the HUD (it replaces the pad colours the 0.7.3 notes below describe) and Classic left to upstream.
- Menus: the buttons' glyphs (the footers, the TEST RUN card) are one white set, #dde3e8, whatever the pad; the face buttons'
  colours of 0.7.3 are gone. The owner's call: one white set, easier to keep the same across the three source games.
- DEV MODE weapon wheel: weapons are on pages of at most 8, HUMAN, COVENANT and AE / OTHER (a group of more than 8 on several
  pages), with the page tabs shown; LB / RB, Q / E (the flashlight and action keys) or the mouse wheel flip the page. A dark
  backing disc and round slices, the picked slice a near-white plate with an ice-blue rim, the pointer a dot; the centre
  (CANCEL) takes nothing, and a pick stays until the pointer clearly enters another slice. Names are set on one or two lines
  to fit their slice, and the wheel scales with the view (split screen too). The vehicles' own guns (Warthog, Scorpion, Ghost)
  are no longer listed.
- Pause menu (host): the host's rows are in groups now, GAME (HOST) (GAME OPTIONS, CHANGE MAP), PEOPLE (PLAYERS, BOTS) and
  THIS GAME (RESTART GAME, RESTART ROUND, END GAME), and QUIT stands apart under the list, always in view (down from the
  last row of the list reaches it, up goes back). Every row does what it did; only the order and the headers are new.

### Fixed
- PERFECT medal with the battle rifle: a head kill in four bursts with every round fired before the kill hitting now counts
  (the kill round may be the 1st, 2nd or 3rd of the fourth burst; a popped shield is finished by one burst, so it takes 10 to
  12 rounds, not exactly 12). The rule counts the bursts, not a fixed number of rounds; a missed round or a fifth burst
  still denies it. The single-shot rifles (5 rounds) and other weapons are unchanged.
- KILL FEED on a screen wider than 16:9 (21:9, 32:9): the feed now stands in the middle 16:9 column next to the HUD,
  whatever HUD AREA is, instead of out at the screen's side where it could run off the edge. 16:9 and narrower screens
  are unchanged.
- DUALSENSE: the adaptive triggers, rumble and lights now always reset when the feature is turned off, the controller
  is unbound, unplugged, or the game quits (a busy controller no longer keeps its triggers stiff); the player lights
  are given back too, and only real DualSense and DualSense Edge pads are driven, not other makers' controllers.
- KILL FEED: the EVO rifle and the DMR showed a controller's START button as their picture; a weapon with no picture of
  its own is now written by name.
- SERVER BROWSER: a game was named after the host PC's random nickname ("Butcher") when its player had not joined yet; it
  is now named after player 1's profile.
- SERVER BROWSER: a Workshop map with a long file name showed cut ("delta_ruined flycam mcc"); it now shows the map's
  Workshop title when you have the item.
- Bots: on Temple they circled under the overshield and the camo for minutes; they now jump the short gap to a raised
  item, and give an item up a while when they keep failing to reach it.
- Bots in Slayer drove in some games and not in others: a bot out of a fight now takes a free Warthog or Ghost wheel near
  it; a gunner left with no driver gets out when it is losing its shield instead of sitting still.
- Bots in a vehicle after the enemy carrier of their flag stay in and run it down instead of getting out to chase on foot.
- A custom vehicle set asking for more of a vehicle than the map has spots of (3 Warthogs on Blood Gulch placed 1) fills
  the spots of the vehicles it wants fewer of.
- Vehicle respawn by class: the gauss Warthog came back as a light vehicle (1x); it is a special one (1.5x).
- The developer test map is listed as Test Box.
- MCC Workshop maps of the Social Map Pack: their shotgun showed the hands and no gun in first person (the map's shotgun names
  its world model as its first-person model); it now uses its first-person model. The pause, scoreboard, post-game and lobby
  headers name a Workshop map by its title, not its file name ("FLYCAM MCC" read like a mode).
- MEDAL STYLE MCC: the second line of a long caption keeps its distance from the first in views under 960 lines tall, and
  SCATTERGUNNER and MANSLAUGHTER are fitted to their place instead of running into the next caption.
- Help texts and messages point to AE's own menus: MCC FILES (SETTINGS > SYSTEM > FILES) in the join messages for MCC
  maps, MODDED DISC, COMMUNITY SERVICES, GAME OPTIONS; the WEAPON PACKS and MCC FILES rows say all they do; up to 5
  brokers; the Windows download includes ffmpeg. The source README's legal lines, version and network version are
  current.
- A lobby named after a profile with accented letters lists as it reads in the server browser and LAN list (it showed
  each accented letter as two wrong ones).
- JOIN WITH INVITE: when the connection to the host fails it keeps trying, then says the host did not answer (it said the
  game can't be joined from this version).
- An invite copied to the clipboard while AE's main menus are up says to open JOIN WITH INVITE (it said to pause, which
  does nothing there).

## 0.7.3-beta - 2026-11-01

A testing build: not play-tested as a whole before release (tank bots, NEED A RIDE and vehicle damage
from small arms least of all).

### Added
- DEV MODE: hold SWITCH WEAPON for a WEAPON WHEEL of every weapon the map has loaded (names only); point with the
  look stick or the mouse, let go to take it. A tap still switches weapons.
- GAME OPTIONS > SPARTAN > JUMP: 50% to 200% of Halo CE's jump. A map's own jump height (its layout) still wins;
  players on builds without it jump as in Halo CE.
- Power-item timers for the fuel rod gun and the flamethrower on Halo PC and MCC maps: TOP LEFT rows, TRAINING
  waypoints with the weapon's own picture, and bots go for them. The callouts stay quiet for these two until the voice
  packs have their lines.
- HOLD TO ACT: with VEHICLES DESTRUCTIBLE on (every AE gametype with vehicles), hold the action button to get in a
  vehicle, take its seat, flip it or get out of any seat, as long as a weapon pickup's hold; a tap reloads (a
  passenger's gun too). The prompt says "Hold".
- GAME OPTIONS: PRIMARY and SECONDARY WEAPON offer FUEL ROD and FLAMETHROWER.
- KILL FEED: everyone's kills as rows in your view (killer, weapon picture, a head shot's ring, victim), at the left a little left of
  the motion sensor, in place of the game's own kill messages. Your own kills and deaths have a light tick and a faint backing; every row
  stays five seconds, five rows at most. With more than one player on a screen each gets a line in their messages (`Name WEAPON Name`).
  Settings > HUD > KILL FEED turns it off. The host also marks perfect kills and your assists; a player joining sees the weapon and the
  head shot.
- MEDAL STYLE: UNIVERSAL (the default) shows your medals as a stack by your reticle with your points above it and a Killed line for each of
  your kills; MCC keeps the larger medals on the left, now shrinking when more than four are up. Settings > HUD > MEDAL STYLE. In split
  screen a medal that has no room is a line of your messages in its colour.
- MEDALS: earn them as you play, on screen lower left, each for a few seconds; 118 of them, for kills, sprees, objectives and game ends.
  With a Steam MCC install the pictures come from it, and nothing of it ships with the game; without one a medal shows as its name.
  In split screen a medal is a line in that player's messages. The host decides medals. Settings > HUD > MEDALS turns them off.
  An older build in the game plays on without them.
  - 36 more: Perfect (a head kill with exactly the hits it takes and no round missed; it takes the Headshot's place; never with the
    sniper rifle), No Scope, Quick Draw, Reversal, Nade Shot, 360, Ninja, Off the Rack, Yard Sale, Sneak King, Achilles Spine, Last
    Shot, Hail Mary, Cluster Luck, Autopilot Engaged, Quigley, Driveby, Pineapple Express, Guardian Angel, Fumble, Flag Joust,
    Stopped Short, Goal Line Stand, Straight Balling and Hill Guardian. Exactly five kills of a kind in a game give Gunslinger,
    Rifleman, Scattergunner, Bomber, Grenadier, Boxer, Driver, Pilot, Gunner and Bodyguard; ten assists, Wingman. A medal MCC has no
    picture for shows as its name.
- TEAM CALLS: a button and a wheel to tell your team what you see. On AE's layouts LB marks what you aim at (a tap), calls an
  enemy (a double tap) and opens the wheel (a hold); on the keyboard it is the mark key, and the mouse picks on the wheel. The
  wheel calls ATTACK, DEFEND, WATCH, ENEMY, GOING HERE, HELP, WEAPON and RIDE; dead, those a dead player has.
  - A word and a button over what a press would do (ENEMY, SNIPER, GO HERE, OK, DIBS). Settings > HUD > RETICLE > MARK PROMPT.
  - Markers grow toward the screen's edge and carry what they know, on a lead line: a power spawn's time, a flag's state, a
    Warthog's open seat. A teammate can answer OK or call DIBS.
  - Calls show as lines in the message list, and a repeat merges. A kill line pushes out a call first.
  - A mark names the place when the map has one: RED BASE, ROCKETS; else the distance alone.
  - GAME OPTIONS > HUD & AIDS > ENEMY MARKS THROUGH WALLS (off in gametypes before this): off, a teammate's enemy mark shows
    only while you could see its spot. Settings > ONLINE > HOSTING > MARKS turns marks off in games you host.
  - Bots of your team answer a mark or call: they go to a place, check on an enemy, fetch an item or get in a vehicle, and say so.
  - The driver's seat panel in HUD STYLE AE: who rides, their shields and health, and the open seats.
  - An older build in the game still sees plain marks, without the wheel's calls. On an older host, wheel calls arrive as
    plain marks or not at all.
- NEED A RIDE: the call fetches the nearest bot driver of your team to your seat or to you; sit in a passenger seat and
  press it, and one comes to drive.
- Bots drive the Scorpion and fire both its cannon and chain gun, keeping range.
- Vehicles take damage from small arms in AE gametypes, by weapon class and vehicle armour; the WEAPONS help text
  explains it.

### Changed
- With KILL FEED on, pickup text (ammo, grenades, weapons, powerups) is hidden; your HUD's counts already show it. Off,
  the old messages are back.
- MCC medal style: past 4 medals the pictures shrink and the names no longer run into each other; long names break onto
  two lines.
- The seat panel rolls open seats of one kind into a line (PASSENGER OPEN x6) past 3 seats.
- HUD STYLE AE: a pad's buttons in the HUD's messages ("Press Y to switch to") use the menus' glyphs and colours
  for your pad (Xbox, PlayStation, Nintendo) on every map.
- Halo PC, Custom Edition and MCC maps keep their flamethrower (it was a rocket launcher on every map); original Xbox
  maps still turn their unfinished flamethrower into a rocket launcher.
- PROFILES: the card and the edit screen say "Player 1's settings".

### Fixed
- Wingman shows its MCC picture.
- Menus: CHANGE GAMETYPE no longer pauses a second or more as it opens or takes a pick (it re-read every gametype
  file several times).
- Bot drivers in a fight drive at their target instead of parking and taking hits.
- Linux: a rare crash mid-game with PipeWire audio (the game's random() was visible to the audio library).
- With all seven weapon packs on, PRIMARY and SECONDARY WEAPON offer the DMR and the EVO RIFLE again.
- With all seven packs on, PRIMARY DMR and SECONDARY EVO RIFLE (or the other way) can be set together: scrolling
  past the weapon the other slot holds no longer puts that slot back to its stock weapon.
- Plasma hits no longer draw tall lightning columns above 30 frames a second (upstream fix).
- Timers on big maps: a map with more than 64 item spawns (Ice Fields) timed only the first 64, so the red base's
  shotgun and flamethrower had no timer, no waypoint and no bot interest; up to 256 now.
- MCC maps: "Hold ... for score" shows your input's own button, as on every other map (it read `Hold "Tab / [TAB] "
  for score`), and the weapon picture of "Hold X to swap for" sits in the line at text size, not far to the right.
- Windows: a Steam library, Windows user name or game folder with letters outside the system's language (for example
  `D:\Spiele\Gören` or a Cyrillic user name) no longer hides MCC and Workshop maps; Windows 10 1903 or later.
- Server guide: the log is debug.txt in the data folder, and saves go to the halo-linux folder.

## 0.7.2-beta - 2026-11-01

A testing build: not play-tested as a whole before release. MARKS are alpha.

### Changed
- AE's gametypes are built in. They are no longer files in your save: each mode is one row, always this build's values, and
  a new release can change them without touching your files. 118 built-in gametypes: AE's 77 modes, with Halo CE's and
  OpenCE's. OPTIONS on a built-in one saves your own copy.
- The START switch is per mode on each PC, PISTOL, BR or EVO, on 38 modes, the OCTAGON drills among them (OCTAGON,
  OCTAGON SNIPERS, and both as team games). The host's choice is what plays. AE BTB and AE COMP start on EVO.
- Your save moves once on first start. A gametype file as it was written is backed up and removed, as the built-in one
  has it; one you edited stays yours as "<its name> (MINE)" in MY GAMETYPES; one you deleted comes back as a built-in; your own
  gametypes are not touched. Backups go in `saved/playlists_backup/revision_28`.
- The NHE set is CLASSIC COMP in folders, filters, topics and badges; the credit stays in its descriptions. Old stored names
  still work for older clients, favourites and recent games.
### Added
- SETTINGS > CONTROLS > CUSTOM LAYOUT: press the button you want for each action. The action already on that button
  takes the old one, so no button is lost or doubled; START and BACK stay where they are. Each player keeps their own, in
  their ae.toml; a player with none of their own reads config.toml's, as the classic Controls screen sets it. The first
  change makes that player's BUTTON LAYOUT CUSTOM. RESET or Y goes back to DEFAULT, and leaving offers KEEP or UNDO.
- MARKS (alpha, still being built): press to mark what you aim at for your team: an enemy (where they were), an item (with its name; it ends
  when the item is taken) or a place. Tap the flashlight button on a controller, or the MARK key (B). Teammates see
  it for 5 seconds and hear a tone. A press on your own mark clears it; 15 marks in 20 seconds pause marking for 30.
- THE AE GHOST: in every AE gametype with vehicles the ghost is quicker (top speed and acceleration x1.2) and its
  cannon sharper (8 shots a second from the first shot, half the spread); damage a bolt is Halo CE's. Halo CE's own
  gametypes keep the stock ghost. A destroyed ghost leaves its burning hull (vehicle damage pack revision 2).
- VEHICLE RESPAWN by class: the gametype's time for a light vehicle (ghost, warthog, turrets), 1.5x for the gauss,
  rocket and chaingun warthogs, 2x for the banshee, 3x for the scorpion and the wraith. In AE gametypes (VEHICLES
  DESTRUCTIBLE ON); Halo CE's own keep one time for all. AE gametypes with vehicles bring them back after
  60 seconds (they never did unless destroyed).
- First start with MCC: when a piece of MCC's Halo CE content is missing ("Halo: Combat Evolved Anniversary" or
  "MCC - H1: Multiplayer"), or Steam is still installing it, a question names it and how to fix it in Steam, with
  buttons for the help page, another MCC folder, a disc image and quit. The disc question can choose an MCC folder
  too.
- Hosting: a chat line names a player who joins without Arena Evolved and the build they play on.
- CREATE GAME: HOST ONLINE's help says players can't reach a game hosted with a VPN up.
- Every download carries CREDITS.md.

### Fixed
- MCC maps: button prompts ("Press X to enter driver seat of Warthog", item pickups) show Arena Evolved's own buttons,
  PlayStation symbols included, as on every other map, in both HUD styles.
- A bot driving a vehicle no longer hurts its teammates (FRIENDLY SPLATTER counts only players at the wheel).
- Marks: the host ignores a mark placed outside the map, and a clear for a mark that is not there.
- A mark's tone and the horn keep their own copy of the sound while they play.
- Moving a gametype file out stops if the old file cannot be deleted, so no copy is left behind twice.
- After an older build put its gametype files back into your save, the next start moves them out again (they could fill
  the save).
- CREATE GAME's CHANGE MAP opens on ALL maps, not on the gametype's filter.
- AE BTB HEAVIES places its rocket warthogs and scorpions on Halo PC and MCC maps (it placed one vehicle a side).
- A mark's tone, the horn and the lobby beeps no longer cut the announcer off.
- Bots step out of a vehicle's way on every pass, not only the first.
- Split screen: on a screen where a controller has a part of its own (SELECT PROFILE's quarters, a player's pause
  menu), that controller keeps to it (ChupathingyCE).
- VEHICLE RESPAWN TIME's help: NEVER under VEHICLES DESTRUCTIBLE brings a destroyed vehicle back after 30 seconds.
- Marks on a dedicated server reset each game and clear taken items.

## 0.7.1-beta - 2026-10-31

### Fixed
- MCC: a new install on a PC with Steam's Halo: The Master Chief Collection asked only for an Xbox disc image and
  quit. It now finds MCC and starts on its maps, with no question. (Players on 0.7.0 who saw the question: choose
  "Make the folders", then start Arena Evolved again.)
- MCC Workshop: a map with a long name couldn't be joined from the server browser ("Needs maps_ws..."): the game list
  now keeps the Workshop item's number whole and tells a player without the map which item to subscribe to.

### Changed
- The first start's map question (shown when no MCC is found) says that MCC from Steam, with its "Halo: Combat
  Evolved Anniversary" and "MCC - H1: Multiplayer" content, is the other way to play. README too.

## 0.7.0-beta - 2026-10-31

### Changed
- Seed revision 27. SPAWNS MODERN in every AE gametype; the NHE set and Halo CE's own gametypes stay CLASSIC. The AE BTB
  and AE COMP gametypes (AE COMP 2V2 included) start with the EVO RIFLE and an assault rifle; their BR versions keep the
  battle rifle and every other AE gametype keeps its start. Your own gametypes and any AE gametype you edited are not
  changed; the unedited ones update in place, backed up first.
- MCC: game.mcc_use defaults to yes (MCC's maps listed when AE finds MCC).
- CREATE GAME: a new lobby starts OFFLINE (this PC only); NETWORK picks LAN or HOST ONLINE, and the lobby keeps the
  last choice until the game closes.

### Added
- Two new rifles as weapon packs (slots 6 and 7), each with its own profile, reticle and scope:
  - EVO RIFLE: a single-shot rifle (one round a pull, 15-round magazine, 60 at spawn, 75 in reserve; four shots pop
    a shield, the fifth to the head kills), a 2x scope that draws its zoom and the rounds loaded live, a holo sight.
  - DMR: a steady marksman rifle (15 rounds, a shot every third of a second, 3x scope, no bloom).
  - One reload fills the magazine. The EVO RIFLE's and the DMR's shield pop on the shot that breaks it.
  - Every weapon pack can be a start weapon (all seven at once included); CHANGE GAMETYPE's START switch picks
    PISTOL, BR or EVO.
- The battle rifle's numbers: four bursts kill (1.53 s), a steady view with a rumble on each round, its scope with
  no zoom label. Each AE rifle's reticle grows a little with each shot and comes back (the battle rifle's once a
  burst).
- SPAWNS (GAME OPTIONS > RESPAWN): CLASSIC or MODERN. MODERN scores the map's spawn points against the living
  players and recent deaths, skips points an enemy can see and keeps you away from the fight; the side a team
  spawns on follows its flag.
- GAME OPTIONS regrouped into topics, with filter chips (ALL, CHANGED, CLASSIC, COMMUNITY, AE, NHE: LB / RB) and a
  badge on each row saying where the rule comes from; LT / RT move between groups.
- Pause menu: RESTART GAME and RESTART ROUND for the host (a round game restarts the round, its number and the score
  kept).
- CUSTOM in SETTINGS > CONTROLS > BUTTON LAYOUT and the profile editor: the custom button layout, its buttons set in
  the classic menus' Controls screen.
- Bots: far shots, squads that split and regroup, flag crews and escorts for the carrier, driving on open maps, a
  warthog loaded up fast when you honk (passengers leave with the driver), out of a shotgun's range they take the
  other weapon, the DMR rated and its ammo picked up.
- Windows: ffmpeg.exe (FFmpeg 9.0.2, GPL) comes in the download, so recording works out of the box; its licence and
  source note beside it.
- CHANGE MAP and CHANGE GAMETYPE: LT / RT move to the next folder without opening it. Stock MCC maps show their
  facts. LOADING SCREEN rows moved to SETTINGS > VIDEO.

- JOIN BY ADDRESS: join a host by its IP address, a computer's name or a private network's name (with :port after it
  when the host uses another port). Y on JOIN LAN GAMES and on SERVER BROWSER opens it (JOIN WITH INVITE moves to LB
  on SERVER BROWSER); RECENT keeps the newest 10 hosts joined this way with the host's name and when, A joins one
  again, Y forgets it. A host that does not answer in 10 seconds shows what to check. On a pad's keyboard the ' key
  types a colon in an address.
- FRAME RATE LIMIT can be typed: 30 to 1000. Enter (or a click on the value) opens the field in place; left and right
  step to the list's neighbours from a typed value; on a pad, ALL VALUES shows the typed value in its place and ends
  with TYPE A NUMBER...

### Fixed
- With AE's menus on, a new copy is asked the COMMUNITY SERVICES question again (the classic screen, before AE's main
  menu): it was never asked, so the server browser and invites stayed off. AE's own screen comes in a later release.
- The classic menus' MENUS screen has its ARENA EVOLVED row again: picking it starts the game again in AE's menus.
- BUTTON LAYOUT's CUSTOM plays your own layout (it played DEFAULT); the pause menu's RESTART GAME and RESTART ROUND ask
  and act (they only beeped).
- The classic main menu no longer flashes before AE's at start.
- The HUD's top line ends with the version (it overlapped the match clock); the performance line in the HUD's
  colours.
- A pause card for a gametype with no stored name shows its mode's.
- TEST RUN's note box: Right and Delete work, Backspace no longer moves the cursor.

### Known limits
- Bots: a driver and passenger may leave their vehicle to chase an enemy flag carrier on foot.
- AE gametypes you edited keep your version: the revision 27 update (MODERN spawns, the EVO RIFLE start) skips them.

## 0.6.0-beta - 2026-10-30

MCC support: Halo: The Master Chief Collection's own Halo CE maps, stock and Steam Workshop, played straight from
its install, with no Xbox data and no conversion.

### Added
- MCC's maps read in place: AE finds the Steam install of Halo: The Master Chief Collection and plays its stock
  multiplayer maps (`<name>@mcc`) and the Halo CE maps of every Workshop item you subscribe to
  (`<name>@ws<item id>`), with their textures and sounds from MCC's own files. A first start without Xbox data
  boots from MCC's menus file. When AE finds MCC its maps are listed by default; Settings > MAP FILES turns MCC's
  files off, or picks its folder.
- CHANGE MAP: a STOCK MCC folder beside STOCK OG and STOCK GEARBOX, and one WORKSHOP folder that opens into the
  known collections (PRO EDITION, SOCIAL MAP PACK, NHE MAP PACK, 2V2 MAPS, CE+ BEYOND) and OTHER. A Workshop map
  shows its Workshop picture and a WORKSHOP badge; a map Steam is still updating is dimmed and says so.
- The weapon packs (battle rifle, SMG and the others) on MCC's maps, as on a Custom Edition map.
- The map list holds 2048 maps (was 256), so a large Workshop library fits.

### Network
- An MCC map in a network game is matched by its level name and map version. A player without the map is told
  what it needs: MCC installed (or its folder chosen in Settings > MAP FILES) for a stock MCC map, or the Workshop
  item's number to subscribe to. Every machine in a game on an MCC map needs MCC.
- Workshop maps are played on a host's own game (listen host); dedicated servers do not serve them yet.

### Known limits
- The Workshop maps are found once, as the game starts: subscribe to a new item, or turn MCC's files on in
  Settings, then restart the game to see its maps.
- Windows: a Steam library in a folder whose name has characters outside the system's code page may show no
  Workshop maps.
- No download of a missing Workshop map yet (planned: subscribe and download from the game, 0.6.1).
- Players without MCC cannot join a game on MCC's stock maps; they play the Custom Edition / Xbox stock maps as
  before (a bridge between the two is planned).

### Credits
- MCC map loading builds on chestahh's GulchCE MCC work (AGPL-3.0-or-later).

## 0.5.3-beta - 2026-10-29

The second half of the fix for Macs.

### Fixed
- macOS: the game starts. With 0.5.2's window it stopped at once: the lens flares' and lights' visibility counts were
  copied through a query buffer (OpenGL 4.4 and 4.5, which a Mac lacks); they are read on the CPU there now.

## 0.5.2-beta - 2026-10-29

A fix for Macs.

### Fixed
- macOS: the game draws again. A Mac's OpenGL (4.1) has no glCreateQueries, which the renderer required, so the
  window stayed black (a beach ball) while the game ran unseen; the older glGenQueries is used there now.

## 0.5.1-beta - 2026-10-29

OpenCE's newest fixes, ChupathingyCE's Custom Edition and netcode fixes, and a clearer LAN search.

### Added
- From OpenCE (main, 70c5e600e): display.resolution_scaling takes "75%", "50%" and "25%" (draw part of the
  resolution each way and scale it up); objects' animated functions are drawn from the inputs their tick used.
- RECENT in CHANGE MAP and CHANGE GAMETYPE folds like the other folders: open at first, A folds it, and each picker
  keeps its choice (recent-folds.txt).
- PING on the performance line (SETTINGS > VIDEO > PERFORMANCE > PING, on by default): in a network game the line ends
  with "PING 45 MS" (the host: MAX PING, its slowest player's; "PING --" while the host is not heard). The line's
  MENU timing (FULL) is on the same line now.
- The LAN list names this computer's firewall (ufw, firewalld) when nothing is found, and the ports to let in: a
  guest's firewall hides every LAN game.

### Fixed
- From OpenCE: the level no longer flashes to the fog colour for a frame (a portal corner on a clip line); split
  screen's fog follows each window's own camera; an update with more files than the game can install is refused.
- From ChupathingyCE, Custom Edition maps: maps Halo PC loads with odd model data load; HUD bitmaps are scaled by
  their high-res flags everywhere; a shader with no maps is skipped (said once); effects read Halo PC's deterministic
  flag; players spawn with the map's multiplayer grenades; projectiles keep the velocity of what fires them; a tag
  block with elements and no address stops the load and names its tag, instead of looping.
- From ChupathingyCE, netcode: a machine joining a game in progress is told of the players who quit it; a client
  keeps the rider ejection a map's scripts set; objects that scripts move while at rest are sent as moving.
- From ChupathingyCE, HUD: meters and overlays are filtered when the HUD is scaled and honor the "use Xbox shading"
  flag; prompts space their button icons evenly with the high-res text.
- Halo CE+'s own map and gametype pickers find their lists.
- OpenCE's latency meter (display.latency_meter) is no longer drawn in the menus ("Ping -- ms" on JOIN LAN GAMES).

## 0.5.0-beta - 2026-10-29

OpenCE's latest (dedicated servers, network version 39), map packs in their own folders, and bot fixes.

### Changed
- **Network version 39** (OpenCE's since build-282). Plays online with OpenCE build-282 and later; not with Arena
  Evolved 0.4.3 and older or OpenCE build-281 and older (network 38). ChupathingyCE crossplay is not tested in this
  release.
- **Button layouts numbered as OpenCE numbers them.** FISHSTICKS is new; OpenCE's RECON is the Master Chief
  Collection's HERO, and AE's RECON stays the MCC's. A profile's layout is moved to the new numbers once, the first
  time 0.5.0 shows the profiles.
- The shader cache is OpenCE's (display.shader_cache): linked GPU programs are kept and loaded instead of linked again.

### Added
- From OpenCE (main, build-317): the dedicated server (`halo --server`) with its web admin page, RCON and master
  server listings, and the server browser's DEDICATED tab; the browser opens on ALL GAMES. A dedicated server can keep
  words out of its chat and players' names (server.chat_filter, off by default). Desktop frames are paced to the GPU
  (display.frames_in_flight). Other players' vehicles move smoothly between the host's updates, and weapon lights,
  markers and scope ticks move with the picture. A host checks where a client's shots leave from.
- **Map packs in CHANGE MAP**: a pack's maps (`maps_<pack>`, e.g. `maps_cex` for Halo CE+) get their own folder named
  by the pack, with their own names and pictures (`maps_<pack>/previews/<file>.png`), and picking one plays it.
- **Halo 1: Patch Edition** (`maps_pe`): its maps are known by name, and its build (01.10.12.1337, made from the NTSC
  maps) is accepted.
- Map layout files: `jump <percent>` sets a map's jump speed (50 to 200), for maps whose ledges were built for a
  higher jump; host and guests agree, as the layout travels with the game.
- **SNOWBALL FIGHT** (FFA, in AE ACTION SACK with Frag Nation): fists and 4 plasma grenades, none on the map; a
  plasma kill gives a plasma back.
- FRAME RATE LIMIT has every common monitor and handheld rate: 30, 40, 45, 50, 60, 72, 75, 90, 100, 120, 144, 165,
  180, 200, 240, 280, 300 and 360, besides AUTO and NONE.

### Fixed
- A pack's map shows its own name on the scoreboard, the pause card, the post-game report and the lobby (CE+'s
  Abyss showed as BLOOD GULCH, the stock map its file is named for).
- A pack's map finds its layout file (`maps_<pack>/layouts/<file>.txt`); none was ever applied before.
- An OpenCE dedicated server is no longer taken for a Delta host (both use the listing's flag 0x04): Arena Evolved
  tells a Delta host by its wire bytes.
- Joining a game from AE's menus no longer leaves you with no player (a black screen once the game starts) when the
  host's settings reached your machine a moment after it joined: the player is asked for as soon as they arrive.
- Capture the flag gametypes that earlier versions seeded are updated again: OpenCE's Kills Score had made them look
  changed, so their updates were skipped (and the log said "self-check: ERROR").
- With AE's menus on, the COMMUNITY SERVICES question no longer flashes past on the first start: turn the services on
  in SETTINGS > ONLINE > COMMUNITY SERVICES.
- **Bots: no walking off a ledge to a goal.** A bot with no route to its goal heads straight at it, jumping; that now
  stops at a drop (a railing, a pit) with the goal not down there, instead of the bot stepping off.
- Bots: a bot stuck on the same goal again and again gives it up and picks another; a bot steps down a short drop
  toward a lower goal.
- Bots: NORMAL bots keep a little more aim error up close (2 to 10 units), so their battle rifle is less deadly there.

## 0.4.3-beta - 2026-10-28

Search and Destroy's bomb, and Arena Evolved updates itself.

### Added
- **Search and Destroy: the bomb.** AE SND's bomb is a charge with a timer, carried on the back: the carrier keeps
  their weapons. An attacker picks it up by holding the action button over it; defenders can't touch it. A carrier's
  death drops it straight down where they fell, and grenades and blasts never move it. The game option BOMB DROP (off
  by default) lets a carrier drop it at their feet by holding the action button. A bomb that falls into a pit or deep
  water goes back to the attackers' spawn.
- The bomb's own look and sounds: its timer's four bars go red one by one as the fuse runs and its beacon flashes with
  each beep; it blows up where it was planted with a bigger fireball. Players near the blast are hurt less the further
  away they are, and the kills count for the planter.
- Only the attackers are told about the bomb: "You picked up the bomb", "<name> has the bomb" (with a keypad chirp)
  and "Bomb dropped by <name>"; only they see its marker. The carrier's HUD has a bomb tile that flashes in on a pickup
  and shrinks away on a drop.
- **Arena Evolved can update itself** (the Linux and Windows downloads from 0.4.3). When the game starts, it looks for
  a newer release on GitHub and asks before it installs anything. Updates are signed; your maps, settings and saves
  are never touched. SETTINGS > SYSTEM > UPDATES > AUTO UPDATE turns the check off.
- CREATE GAME: START GAME counts down 5 seconds before the game starts; only the START GAME row starts a game, and a
  pad joins only in MY PARTY.
- Bots in Search and Destroy: attackers and defenders play their sides, a carrier drops the bomb to fight.

### Fixed
- Crashes: when the player under the crosshair leaves the game, when leaving a network game, and on maps whose devices
  name a missing device group; a stack overflow in long chains of explosions; memory corruption from frames with many
  dynamic lights (ChupathingyCE's fixes).
- Custom Edition Ogg sounds made at another rate play at their own pitch (ChupathingyCE's fix).
- The dedicated server's control panel is hardened (ChupathingyCE's fix).
- Pickers: RECENT is each picker's own and shows a battle rifle pair as one row; search opens on ALL. CHANGE MAP: a map
  in a folder of its own shows in its tags' groups too.
- Bots: a full learnt list no longer fails every search; no melee through a teammate.
- The Pit (cyberdyneb2): from the alley by the K1 room the room drew empty grey, and from the room so did the alley.
  The map's own data has the doorway between them wrong (its portal joins the alley to itself); AE puts it right in
  the loaded map, on every machine, for this version of the map only (the file is unchanged).

## 0.4.2-beta - 2026-10-28

A menus patch: the lobby, the map and gametype pickers and split screen in AE's menus.

### Fixed
- Team change in AE's menus: 0.4.1's lobby gave no way to change team. Each player now picks a team when joining, the
  roster cards have team arrows (< RED >, d-pad left and right, or a click) and Y (keyboard R) changes team; the host
  has SHUFFLE TEAMS and can pin each bot's team.
- The loading screen is no longer covered by the frozen screen that started the game: the Xbox loading screen shows
  through the whole load (its picture comes from your own disc when you import one).
- Split screen: menus opened from a pause belong to the player who paused.

### Added
- MY PARTY: a panel on the main menu and in CREATE GAME with the people (this PC's pads first) and the bots apart. X
  (keyboard F), a click or RB opens the party view: team arrows, ADD PLAYER, SHUFFLE TEAMS, the BOTS rows and BOT
  SETUP...; a click on its head or its "N more" line opens the whole lobby.
- CREATE GAME: the lobby's own rows (NETWORK, PUBLIC, MAX PLAYERS, INVITE) sit on the left under the quick options;
  A on a value row opens a list titled with the row's name.
- CREATE GAME: MORE OPTIONS... holds the start weapons (LOADOUT, PRIMARY, SECONDARY: picking a weapon sets LOADOUT
  CUSTOM), the installed weapon packs (ON/OFF) and less used rules; a summary too long for its row scrolls sideways.
- CHANGE MAP and CHANGE GAMETYPE: Y (keyboard R) searches as you type; X (keyboard F) puts a map or gametype in
  FAVOURITES or your own folders (NEW FOLDER..., RENAME, DELETE); RECENT lists the last map + gametype pairs you
  hosted, and picking one sets both. Folders and RECENT are saved on this PC.
- CHANGE MAP: maps grouped by where they come from: STOCK OG, STOCK GEARBOX, NHE, COMMUNITY COMPETITIVE (all 40 maps
  of the community set named, with players, size and credits), then WARM UP, BTB, H2 DEMAKES, AE SEARCH AND DESTROY,
  MOD MAPS, CUSTOM EDITION, HALOMD.
- CHANGE GAMETYPE: an AE OBJECTIVE folder with AE SND and AE BOMB.
- GAME OPTIONS: SAVE AS NEW and SAVE AS COPY ask for the name first (a free name filled in); "Save changes?" has
  DISCARD.
- Split screen: a pad's profile pick is an inline card (several pads at once, in the lobby too), with NEW PROFILE;
  START on another pad on the main menu asks its player for a profile.

### Changed
- CREATE GAME: START no longer starts the game from anywhere: it brings the focus to START GAME, and START again, A or
  a click there starts it. Only player 1 starts the game.
- CREATE GAME: with the keyboard as player 1, the one pad's START joins it as player 2 (it started the game).
- CREATE GAME: a refused bot row says why; BOTS shows the bots that fit the open seats.
- A Nintendo pad reads its buttons by their labels in AE's menus and the TEST RUN card: A (east) selects, B (south)
  goes back, X and Y as printed; in the game its buttons stay as before.
- Keyboard: F is X and R is Y in AE's menus, as the prompts show.

## 0.4.1-beta - 2026-10-26

### Added
- SEARCH AND DESTROY bots: a WINGMAN stays with the bomb carrier (a bot or a player) to the plant and guards the
  planter; defenders HOLD their site, spread over its cover (at most one goes forward, HEROIC and up, with three or more
  alive); movers, the carrier too, take different lanes, and each round's lane and holding spot change; a bot that drops
  the bomb (or the ball, in Oddball) to fight goes back for it. The bots' game summary counts plants and detonations
  apart, wingman time, recoveries and defenders holding.

### Changed
- SEARCH AND DESTROY: the planted bomb beeps the whole fuse from where it lies, faster near the end (every 1.2 s, 0.6 s
  in the last 10 s, 0.3 s in the last 3), with the strip's fuse clock as before.
- SEARCH AND DESTROY: the bomb carrier is marked to his own team only, no longer to the enemy.
- HEROIC bots aim a little worse ("they are aimbots"): their first aim error 4 -> 5 degrees, settling a little slower,
  firing a little less tight and leading a moving target a little less; their reactions and movement are unchanged.
- Frames are paced to the GPU (OpenCE #496, by bnunu): at most three frames queued (display.frames_in_flight), so frames
  come evenly when the GPU is the slower part (a laptop went to 120 fps).

### Fixed
- SEARCH AND DESTROY: a defusing bot stands still (no strafing or jumping) from the edge of the defuse radius, so its
  defuse no longer restarts over and over (the HUD's DEFUSING came and went).
- Bots shot through teammates (a betrayal on Sali Creek): a bot holds fire, or sidesteps, while a teammate stands in its
  line of fire nearer than its target, and throws no grenade where a teammate is near the landing spot, in every team mode.

## 0.4.0-beta - 2026-10-26

### Added
- ChupathingyCE 0.8.0e to 0.8.0h merged (its main at d7fafc81f): its performance batch (enemy names' line of sight
  tested once a tick, the sound mixer letting the game in between voices, the LRU cache's check walk left out of
  release builds, the host's stream read 32 KB at a time, more dynamic vertex buffer storages) and four config.toml
  rows: `display.particle_limit` (4096), `display.particle_ticks` (off), `display.dynamic_light_limit` and
  `display.specular_light_limit` (0: every light, as before). Network play is unchanged: Arena Evolved stays on OpenCE's
  network 38 and keeps playing ChupathingyCE 0.8.0f to 0.8.0h both ways.
- TEST RUN (DEV MODE, SETTINGS > SYSTEM > DEV > TEST RUN): the owner's in-game test runner. One running game plays a list of
  tests (test-runs/<list>.txt): it sets each scenario up, shows a card with what to check, and takes PASS, FAIL, NOTE or SKIP
  (F7, F8, F4, F5; a controller holds BACK and A, B, X, Y). FAIL and NOTE save a screenshot, and a clip for a video test.
  After a NOTE it asks PASS, FAIL or CONTINUE. The card's hints follow the device last used (keys, Xbox, PlayStation, Nintendo).
- The results go to test-runs/<list>.results.jsonl next to config.toml, each record synced as it is given. A run plays the
  tests with no PASS for the list's revision; RESTART ALL plays every one; a crashed run resumes where it stopped.
- debug.test_run (HALO_TEST_RUN) starts a list at boot; debug.test_run_auto is for the automated tests. Both are test-only.
- Dev camera: at distances past 100 the player stays clear of the reticle.
- CREATE GAME / LOBBY: the host types the BOTS count (Enter on the row with a keyboard, or a click on its value; A Keep,
  B Cancel; up to 127), as SETTINGS' typed mouse values.
- BOTS past 31: the row steps OFF, 1-31, then 47, 63, 95 and 127 (or type any count up to 127; OFFLINE takes 120),
  and its help line turns the warning blue: big bot games run smoothly, but the bots get lost and stuck on big maps,
  drive poorly and swamp the fights, so 31 or fewer play best.
- display.performance full: a second line MENU x.x ms, AE's menus' process + draw time of the last frame.
- AE SEARCH AND DESTROY is a gametype (seed revision 26): TEAM AE SEARCH AND DESTROY (AE SND) in AE ACTION SACK, next
  to AE BOMB, plays 0.3.9's SEARCH AND DESTROY rounds (one life a round, plant 5 s, defuse 5 s, fuse 45 s, rounds of
  2:30, sides swap every 3 rounds, first to 4) with no game time limit; the host picks it in CHANGE GAMETYPE. The
  config row game.bomb_snd stays as a test override (SEARCH AND DESTROY in any Bomb game). Saves from before get AE
  SND seeded; edited gametypes are untouched.
- SEARCH AND DESTROY bots: attackers push together, escort the carrier and guard a planted bomb; defenders split
  between holding their site and meeting the push; one defender defuses while the others cover. Bomb and Oddball
  carriers drop it to fight when an enemy close by is engaging them and they have a loaded gun (never near the plant,
  as the last one alive, or in cover with escorts), and take it back once the fight is over; RECRUIT bots never drop.
- Map layouts: a line written "snd <line>" is read only in a SEARCH AND DESTROY game, so one layout file holds a map's
  SnD version (no teleporters, no turrets, other spawns and bomb sites). The layout log lists the map's own spawns and
  flags with their teams.
- The Pit: AE names the Custom Edition map cyberdyneb2 (Zteam's remake of The Pit) in the map list; the
  file keeps its name.
- AE PAUSE MENU (AE's menus on): START in a game opens AE's own pause menu in place of the classic one. One player: the
  list on the left and a game card on the right (map, gametype, mode and goal, the team scores or the FFA leader and
  you, the round or the time left); split screen: each player's panel in their own view, and each player pauses alone
  (a network game plays on; the others' START opens theirs). Rows: RESUME, SETTINGS (yours: AE's SETTINGS; in split
  screen drawn in your own view while the others keep their pauses), CHANGE TEAMS (team games; asks: it kills you),
  SCOREBOARD (the in-game scoreboard for now), and for the host under GAME (HOST): GAME OPTIONS and
  CHANGE MAP (the next game's: the lobby takes them as it comes back; CHANGE MAP ends this game after asking), BOTS
  (count, skill and LOBBY SETUP's bot rows, at once), END GAME (asks); then QUIT (asks). The campaign's has REVERT TO
  SAVED and SAVE AND QUIT, co-op's FRIENDLY FIRE and QUIT, and stops the game as before. Each row does what the classic
  pause's button did. With AE's menus off, the classic pause is unchanged.
- AE POST-GAME (AE's menus on): the end of a multiplayer game shows AE's own post-game in place of the game's carnage
  report. GAME RESULT first: the result in the winning team's colour (RED TEAM WINS; FFA your place spelled out,
  FIRST PLACE, in your own armour colour), the gametype on the map, then your rows coming in one by one with their numbers counting up: RESULT
  (WIN, LOSS, TIE or your place, with the score), KILLS (deaths under it), ASSISTS and BEST SPREE (kills in one life,
  new), and the FINAL SCORE card on the right (team scores or the FFA leaders, TIME PLAYED). A skips the counting,
  then goes on. Split screen: each player's own result in their own view. Then CARNAGE: the AE scoreboard of everyone
  under the result banner (RED TEAM WINS 50 - 38), with a BEST SPREE column; every player of this PC lit. Player 1's A
  takes everyone back to the lobby (the host's, as before; a guest waits for its host), B asks to leave the game. With
  AE's menus off, the game's carnage report is unchanged.
- AE SCOREBOARD (HUD STYLE AE): the scoreboard held on BACK / Tab is drawn in the AE menus' look: the gametype, the
  map and the goal over a rule; a team game's teams stacked under their score bars, FFA one list with places and each
  player's armour colour; columns K D A PING (SCORE first in every mode but Slayer); your row in the menus' focus
  style; DEAD or QUIT after a name. More than 16 players: compact rows; 25 to 40 in teams: the teams side by side;
  more than fits: the lists scroll with the wheel and Page Up/Down, FFA keeps its top three, and your row stays pinned
  at the foot while it is scrolled away. The HUD steps aside while it is up, the end of a game too. Split screen: each
  view draws its own compact board with that player's row lit. A grey ring keeps black or white armour chips in sight.
  The mouse's player picking (vote kick, mute, kick, ban) and co-op keep the classic scoreboard for now.
- KEY BINDINGS: a pad's B while a row waits for a key cancels the capture and keeps the old key (checked by a
  new suite case; OpenCE fixed the classic screen the same way).
- BOT SQUADS (ideas from F.E.A.R.'s published AI talk): bots of a team on foot fighting the same enemy form a squad
  (NORMAL and up): the nearest with the enemy in sight holds its ground and keeps firing where the enemy ducked out of
  sight, one or two others go round to a side (outdoors unless the enemy is indoors), the rest push. A player near the
  squad leads it: the bots flank round the enemy from where the player stands. `HALO_BOTS_FEAR=0` turns it off.
- BOTS AND VEHICLES (ideas from UT2004's bot scripts): bots dodge slow shots (rockets, plasma, fuel rod; HEROIC and up
  jump a rocket at their feet), step out of a moving vehicle's way, walk round a vehicle standing in theirs. Drivers
  take the wheel first, wait for a teammate coming to a seat (or one who puts a round into the vehicle), keep off walls
  and teammates, stay out of buildings (wide halls only), stop outside when the objective is indoors, ease off on ice;
  Ghosts run enemies over, Warthogs lap the enemy for their gunner, whose chain gun keeps firing. A bot thrown from a
  flipped vehicle rights it and gets back in once the fight is over (or at once when someone else rights it), and gives
  up its seat to a teammate holding the action button at it. On protected maps (stripped tag names) vehicles are told by
  their type. `HALO_BOTS_UT=0` turns these off.
- WHEELMAN: a kill by your vehicle's gunner or passenger is an assist for you as its driver, with a "Wheelman assist:
  <name>" line where your kill messages show.
- FRIENDLY SPLATTER (GAME OPTIONS, TEAMS): HALO CE, a vehicle that touches a teammate can kill them; FAST ONLY, a
  teammate is hurt only from a real speed up (none below 0.10 world units a tick, all of it from 0.20: a hard ram).
  Enemies are splattered as always. The host's rule; older builds ignore it. AE gametypes play FAST ONLY.
- DELETE in CHANGE GAMETYPE: View / Back (or the prompt, clicked) deletes one of MY GAMETYPES after a confirm, its
  gametype file too. Seeded AE and NHE gametypes, the built-ins and the one the game is set to can't be deleted.
- Vehicle horn (test): a driver's MELEE honks (CMT TSC:E's warthog horn); bot drivers honk at a teammate in their way,
  and a honk calls nearby teammate bots in, the gun first. Local games only for now: not heard over the network.
- OFFLINE (CREATE GAME's NETWORK, with LAN and HOST ONLINE): a game on this PC only, nothing listed, nobody joins, bots
  as everywhere (issue #1, a Steam Deck player: "an offline mode ... where pause pauses everything").
- The pause stops an OFFLINE game (bots and all); it runs on again as the last pause closes. LAN and HOST ONLINE games
  keep running, as in Halo CE. `HALO_PAUSE_STOPS=0` keeps OFFLINE running too.
- Bots jump with purpose in a fight: when hurt just now, or (HEROIC and up) when their enemy aims right at them;
  the random rhythm jumps come half as often.
### Changed
- AE gametypes (seed revision 25): FRIENDLY SPLATTER FAST ONLY, and all five shipped weapon packs named in every one
  (battle rifle, SMG, suppressed SMG, carbine, suppressed AR), so any of them can be a start weapon; start weapons
  unchanged. A game on an AE gametype now needs the packs on every machine (every AE build ships them). An AE
  gametype you edited keeps your edits.
- The lobby's player chips have each player's own armour colour (a team game's: the team's), as the main menu's.
- Bot gunners stay with a driver who stops: they get out after a 45 s stop with no fight, or 12 s with no driver (was
  15 s and 8 s), and at an objective with the rest.
- SUPPRESSED SMG and SUPPRESSED AR: the silenced weapon packs' names in GAME OPTIONS, WEAPON PACKS and their pickup
  messages (the packs' ids, files and layout names stay ae_smg_silenced / ae_ar_silenced, silenced_smg / silenced_ar).

### Fixed
- Bomb: a defuse's progress was the team's: a teammate who stepped in as the defuser stepped off carried it on. It is
  the defuser's own now; while that player is alive at the bomb the others wait (never faster with more players).
- SEARCH AND DESTROY: a dropped bomb went back to the attackers' flag after the gametype's untouched time; it now lies
  where it fell for the attackers to pick up, and resets only when it lies in a pit.
- Power item timers, waypoints and callouts left out items the gametype keeps off the map (SEARCH AND DESTROY's
  nothing on the map, MAP GRENADES OFF); they announced and timed them before.
- TEST RUN: cancelling a FAIL's note box took the FAIL as given; it now takes it back and the test is up again.
- HUD STYLE AE on Custom Edition and Gearbox maps: the ammo counter drew only its number ("100 x"), no round icon or
  magazine rows, as those maps lack the stock HUD sheets the panel read; it now draws them from the high-res copies of
  those sheets that ship with the game (Halo PC Restored's art), so they look as on the Xbox maps; with HIGH-RES HUD
  off it draws plain stand-ins of the same shapes.
- Custom Edition maps: the sniper rifle's two range bars drew at every zoom, unzoomed too, as blue bars with the ticks
  cut out. Halo PC's sniper HUD subtracts its ticks from their mask where the Xbox's multiplies them; drawn as the
  Xbox's multiply, the ticks fade in with the zoom as on the Xbox maps.
- HUD STYLE AE: a vehicle gun's HEAT row only when its HUD has a heat element, as Halo CE's HUD: the Warthog's chain
  gun and the Ghost's guns never heat, and their rows stayed empty. The Scorpion's CANNON row is gone too (Halo CE's
  HUD has none); the Banshee's rows are unchanged.
- Nintendo pads: the south button's prompt shows the B glyph and the east button's the A glyph in every AE prompt row
  (the A and B glyphs were swapped against X and Y, which went by position).
- Split-screen guests (players 2-4) can no longer change the lobby's BOTS and BOT SKILL rows or LOBBY SETUP; they see
  the values, and the host's player 1 changes them.
- Custom Edition maps: a bitmap wider or higher than the device's 4096 pixels is drawn instead of a flat colour.
  Remastered map packs (Halo Flawless Cowboy Edition's refined teleporter shields, field generators, needler glows,
  up to 15360 wide) are drawn from their first mipmap level that fits; one without mipmaps has its rows averaged.
- CREATE GAME: when hosting fails ("Could not host the game", e.g. the game's port is already held) the error dialog
  opens instead of crashing the game (the dialog read layout metrics the screen had not set before its first draw).
- Oddball, Juggernaut and Reverse Tag: bot carriers hide in cover (found from the map itself) and hold there until an
  enemy comes near, sees them or hurts them; escorts guard the open side.
- Bots climb between floors by stairs and ramps that the map's path data leaves out (Madhouse). A bot strafing in an
  objective fight no longer counts as stuck and drops its objective.
- Scoreboard (HUD STYLE AE) in Oddball and King: the team scores were the time held in ticks (1564 for 0:52); they
  are the game's time now, and a player's time under a minute reads 0:36, not :36.
- AE PAUSE MENU: one player's list cut BOT SKILL's AS BOT SKILL and GAME OPTIONS' gametype name, and grew too big at
  a bigger UI SCALE: its panel is 690 wide at 1080p and its text scales with the screen's height, so the values fit and
  the game card keeps the gametype's name.
- AE MAIN MENU: the PLAYERS card named player 1 "PLAYER 1" at every start until a game, CAMPAIGN or SETTINGS
  picked a profile; it now shows the profile they would pick (the one used last), with its colour.
- Bots on a rocket Warthog's gun hardly fired: their line of sight started inside their own Warthog, and up to half of
  it ended there, so they lost their enemy again and again and each new sighting began their reaction time again. The
  line now starts outside the bot's own vehicle: rocket gunners fire 35% (NORMAL) to 4 times (LEGENDARY) as often a
  seated minute; the chain gun's gunners fire as before.
- Danger Canyon (BTB CTF): half the bots stood pressed against the wall between the two flags all game. The flags are
  14 units apart straight but 150 to 230 apart on foot, round the canyon, and the path search gives up on a way that
  much longer than the straight line, so it stopped at the wall. When a search ends no nearer the goal on foot, bots
  now follow their own walk to the goal a stretch at a time. In a 15-bot test game, stuck events fell from 1122 to
  about 200 and kills rose from 2 to about 30. Bots still take no flags there: the way round is long, and the two
  teams' attackers meet on it.

## 0.3.9.1-beta - 2026-10-25

- AE menus: the game's own error messages (a join that failed, a map you don't have, a host that left or closed
  the game, a lost connection) show as AE's error dialog with the game's text and one OK; A, B, START, Enter, Esc or
  a click on OK closes it. The game's blue ATTENTION box drew over AE's screens and never closed: its START never
  reached it, and A and B went to the screen under it. In a game with no AE screen up the game's box shows as before.
- AE LOBBY: a joiner whose game is gone before it starts (the host closed it, or a map is missing) goes back to
  where it joined from, LAN GAMES or the server browser, instead of staying in a lobby of 0 players.

## 0.3.9-beta - 2026-10-24

- DEV MODE (system.dev_mode, off; this PC only, never in another machine's network game), for testing AE. Its first
  tool is the dev camera: F2 a third-person camera over the shoulder (the body drawn, the reticle on the
  shot's point, pulled in at walls), F3 the other shoulder, F6 a free camera that moves and looks as you do (jump and
  crouch raise and lower it). The keys are bindable (KEY BINDINGS > ACTIONS, shown while DEV MODE is on); a
  controller holds BACK with the d-pad's down (the camera) or right (the shoulder). The shoulder camera is on foot
  only: a vehicle, a zoom, a death or a cinematic gives the game's own camera back until it ends.
  system.dev_camera_distance sets the distance (25 to 400%). Its hit markers: white corner brackets round the reticle
  (fitted to each weapon's) when your damage lands on anything that can be damaged, by any weapon, stock or a pack's,
  grenade or melee; red and larger on a kill (0.2 s a hit, 0.43 s a kill). No menu row yet.
- BACKPACK WEAPONS (SETTINGS > VIEW > PLAYERS, ON by default): the weapon a player carries but does not hold shows on
  their body: a rifle, shotgun or launcher slung across the back, a sniper rifle upright on the
  back, a pistol, needler or plasma rifle on the right thigh. Never the flag or the ball, nor in a vehicle; camouflage
  hides it with the body. Only drawing changes: nothing goes over the network, so you see it on every player in any
  game. The idea is aLTis94's Chimera script (no code taken).

- WHEEL ZOOM (Settings > CONTROLS > MOUSE, each player's own, OFF): with the keyboard and mouse, the wheel zooms by
  itself while the weapon in hand zooms: up a level in, down a level out, in any ZOOM mode. It then doesn't switch
  weapons (the switch weapon key still does); with a weapon that can't zoom it switches weapons as before. The idea is
  aLTis94's Chimera scroll_zoom script (no code of it is used).

- PISTOL COLOR and PISTOL TRIM (Settings > VIEW > WEAPON COSMETICS, each player's own, DEFAULT): your pistol in first
  person in a multiplayer armor colour of your choice, its silver body and its dark parts. Cosmetic and only on your
  screen: others, third person and the pistol on the ground are unchanged, and nothing is sent. The stock pistol only
  (a map's own pistol keeps its look). The idea is aLTis94's Chimera pistol_color script (no code of it is used).

- DEAD ALLY MARKERS (Settings > HUD > NAMES, each player's own, ON): in a team game, a cross over a fallen
  teammate's body, seen through walls, until they respawn. It takes their name's colour (white
  with ENEMY NAME COLOR RED, so it never reads as an enemy), the rows your WAYPOINTS setting gives the item waypoints
  (the distance, the name, the cross) at WAYPOINT SIZE, and your HUD STYLE's look (AE's dark outline, or CLASSIC's
  plain text). Only drawing on your screen: it works in any game, a stock OpenCE host's too. The idea is aLTis94's
  Chimera hud_features script (no code of it is used).

- ALLY RETICLE (SETTINGS > HUD > RETICLE, ON by default): your reticle turns green when you aim at an ally, as it turns
  red over an enemy: a teammate in a team game, another player or a marine in co-op and the campaign. Never yourself,
  nor in a free for all game. Only drawing changes: nothing goes over the network, so it works in any game. The idea is
  from aLTis94's Chimera script, no code taken.
- New gametypes in AE ACTION SACK, after Chalwk's SPCLib (its rules and numbers, MIT; no script taken): ONE IN THE
  CHAMBER (a pistol with one round, a bullet kills, each kill gives a round, 3 lives, the last player standing wins),
  FRAG NATION (fists and 2 frags + 2 plasmas; a grenade kill gives grenades back: a frag a frag, a plasma a plasma, a
  stick two), MELEE ONLY (fists, nothing on the map) and NEEDLES (needlers with bottomless clips). Fists are
  ChupathingyCE's melee-only Bomb fists. Every rule is the host's, so players on stock OpenCE play them too (their
  menus call them Slayer). CHANGE GAMETYPE shows them by their full names with their own descriptions and weapons
  (they showed OpenCE's Hardcore text, and NEEDLES sat in STOCK). Bots play Frag Nation well; they don't adapt to One
  in the Chamber yet.
- A Nintendo pad (Switch Pro, Switch 2 Pro, Joy-Cons) shows Nintendo's buttons in the game's button icons (HUD and campaign help lines), where it showed the Xbox's: the Nintendo letters by their label, so the south button reads B and the east one A, as in AE's menus. Kenney's Input Prompts glyphs (CC0), in the same dark discs as the PlayStation icons.
- Bots take REVENGE: a bot killed three times in a row by the same player, with no kill back, hunts that player for a
  minute or until it kills them. RECRUIT to NORMAL chase recklessly and push the fight; HEROIC chases straight but keeps
  its head; LEGENDARY and DEMON hunt smart, holding a spot near them, higher ground first. A hunter goes where it last
  saw or heard its nemesis (or a teammate saw them), never where they are now: found no one there, it roams as usual
  until it learns more. Any player can be a nemesis, bots too, never a teammate.
- AE BOMB plays like Assault: the bomb spawns at one team's flag and that team attacks (the other can't pick it up);
  the teams swap each round, red first (game.bomb_flag_spawns). A defender stands on a planted bomb 3 seconds to save
  it (a touch did), and it goes off 5 seconds after the plant (game.bomb_defuse_time, game.bomb_fuse_time). No "play
  ball" in it. Grifball keeps its own rules.
- SEARCH AND DESTROY on it (game.bomb_snd, OFF for now, a test): classic competitive rounds: one life a round;
  the attackers win a round when the bomb goes off or every defender is dead, the defenders when they defuse it,
  every attacker is dead before the plant, or the round's 2:30 pass with none planted. Plant 5 s, defuse 5 s, fuse
  45 s, sides swap every 3 rounds, first to 4 rounds; a 6 s countdown before each round. Nothing on the map but the
  bomb (the weapons of the dead stay). Each is a config row (game.bomb_snd_*). The dead read "You are out of lives"
  until the next round.
- AE BOMB's HUD with HUD STYLE AE: AE's round strip (a cell per player lit while alive, rounds won as pips, the round
  clock, the planted bomb's fuse) and a PLANTING / DEFUSING bar replace ChupathingyCE's Bomb HUD; a client draws them
  from Bomb's own state message. Attackers see BOMB DEFUSING while a defender is on their bomb. The PRE-GAME
  COUNTDOWN runs again at the start of every round, its beep on each digit drawn. Under AE's rules a planted bomb goes
  off when its fuse ends (no extra 3 s countdown: the clock and the blast reach 0 together), the grab tone and the
  round-start "play ball" are gone. Classic HUD style keeps ChupathingyCE's Bomb HUD.
- Bots play BOMB (AE BOMB, AE GRIFBALL): they were kept out of Bomb games (a lobby set to 6 bots started with none).
  Now a bot fetches the loose bomb, carries it to the enemy goal and stands in it until it arms; its teammates escort
  it, and go on ahead to clear the goal when it is close; the other team hunts the carrier, keeps one or two guards at
  its goal and steps onto a bomb planted there to save it. In melee-only Grifball they brawl: at their target, the blow
  within reach, no trigger. All they know is on everyone's HUD (the bomb's, the carrier's and the goals' markers).
  Other modes play as before.
- INFECTION bots: a bot zombie hunts with the skull. It went for weapons it may not take, kept its distance as with a
  gun, backed away and hardly struck, so a bot first zombie could not infect anyone (Hang 'Em High, NORMAL, 300 s: 1
  player infected, 1 blow). Now it goes where it last saw or heard a human, runs at the one it sees and strikes within
  reach at every level (all 7 infected in 68 s). Bot humans keep their guns and back off from a zombie close by. Only in
  Infection: Oddball, Juggernaut and the rest play as before.
- CREATE GAME is one screen with its lobby: MULTIPLAYER > CREATE GAME opens a live lobby at once (invite only), START
  GAME is the button framed in blue with the START button's mark, and X or the LOBBY row opens LOBBY SETUP (NETWORK,
  PUBLIC, MAX PLAYERS). Players who join see the same screen as LOBBY, read only. RB (E) jumps to the lobby panel and LB
  (Q) back to the left column ("LB RB Column"), so the lobby rows need no scroll down past START GAME.
- START GAME is no longer a filled blue bar that looked like the highlighted row: only the highlight is white. It stays
  under the rows when they scroll at a bigger menu size, so it is always on screen. A player who joined no longer sees
  WAITING FOR THE HOST TO START highlighted as if it could be chosen.
- GAME OPTIONS > WEAPON PACKS: a sub-screen for the packs and the start weapons. Every pack that is on can be a start
  weapon, not only the first two.
- AE GRIFBALL and AE BOMB (seed revision 24, in AE ACTION SACK): Bomb, the game type Bungie cut, on AE's rules.
  Grifball is melee only, one hit kills, rounds of 3 minutes, first to 3; AE BOMB plays on any map with two CTF bases
  (pistol and assault rifle, arm in 3 seconds, first to 3 rounds). CHANGE GAMETYPE has a BOMB filter and GAME OPTIONS
  edits Bomb's rules. Bomb is played between Arena Evolved and ChupathingyCE machines only (stock OpenCE players are
  refused), and bots don't play it.
- VEHICLES DESTRUCTIBLE, a new gametype rule (seed revision 23: ON in every AE gametype with vehicles): vehicles are
  destroyed by explosives only (a warthog takes two rockets, a ghost or banshee one), can't be destroyed
  while someone rides them, and their wrecks clear after 10 seconds. A destroyed vehicle explodes, and its blast is
  the destroyer's (point blank, it can kill you). A first version: the damage numbers are still to be
  tuned, and bullets don't damage vehicles yet.
- TEST: the VEHICLE DAMAGE PACK (packs/ae_vehicle_damage.aepack; CMT's TSC:E damage and wrecks, credits CMT and the
  Evolved team). With VEHICLES DESTRUCTIBLE on, damaged warthogs, ghosts and banshees smoke and burn, explode as in
  TSC:E and leave burning wrecks. Each machine shows the look it has; nothing of it goes over the network. A test
  feature: tell us if a shot doesn't count in a game with it.
- Weapon packs on Custom Edition maps: every pack (and the vehicle damage pack) plays on the Gearbox maps and the custom
  maps built on the stock tags. A map without the stock assault rifle's tags plays its own weapons and the log says why.
- Weapon packs: with the battle rifle pack on, a map that ships its own battle rifle (the H2 demakes', CE+ X's)
  plays Arena Evolved's instead everywhere: its spots, placements and starting weapons give the pack's battle rifle,
  so it is the same battle rifle on every map. The log names each replaced kind of reference.
- EXPERIMENTAL: gyro aiming on PC (SETTINGS > CONTROLS > GYRO, OFF by default) for the DualSense, DualShock 4, Pro
  Controller and Joy-Con: always, or only zoomed in, with its own turn and tilt sensitivity.
- HUD STYLE AE in the campaign: help text keeps its line breaks (the tutorial's stick and button pictures drew over its
  words), and CAMPAIGN TIMER shows the corner clock in AE's digits.
- SETTINGS > ACCESSIBILITY > LOADING SCREEN: the least time the campaign's and multiplayer's loading screens stay up.
- SETTINGS has the settings only the classic menus had: AUDIO > SOUND; ONLINE > MAPS > INTERNET SHARING (your maps to
  internet joiners); SYSTEM > FILES > WEAPON PACKS, MODDED DISC (restarts) and MCC FILES; and SYSTEM > CAMPAIGN with
  FALL DAMAGE and HEALTH (HALO CE, REACH, HALO 2, HALO 3). CALLOUT VOICE lists the voices when AUDIO opens.
- The menus' mouse cursor is half OpenCE's size with Arena Evolved's menus (36 pixels at 1080p, 48 at 1440p), to sit
  with their rows; the classic menus keep OpenCE's.
- SETTINGS > CONTROLS > KEY BINDINGS: change every keyboard and mouse action's two keys in Arena Evolved's menus (it
  opened nothing before). Press a key, mouse button or the wheel; a key another action had moves over and the screen
  says so; RESTORE DEFAULTS per section or all. AUDIO's PUSH TO TALK opens it. BACK PADDLES picks the button each back
  paddle presses (each player's own).
- SETTINGS > CONTROLS > MOUSE: the sensitivities and the zoomed and vehicle scales go to 0.01: Shift with the arrows,
  or Ctrl with the wheel, steps 0.01, and Enter or a click on the value types one (held to the row's range). A pad's A
  still lists every value.
- CREATE GAME: with bots on, LOBBY SETUP (X) has the classic menus' SHOOTING SKILL, MOVEMENT SKILL, PLAYFIGHT and BOT
  TEAMS. CAMPAIGN: PLAYERS reads as information, and a line under CO-OP says where co-op is for now.
- Menus: left and right go round past a row's ends, as in MCC. CALLOUTS, CALLOUT DETAIL and CALLOUT VOICE moved from
  HUD to AUDIO. SETTINGS > CONTROLS changes the profile's rows before any game.
- Gametype files: read at each start (a seeded AE or NHE gametype is never read from or written to a file), and
  SETTINGS > SYSTEM > OPEN GAMETYPES FOLDER opens the folder.
- Callouts: the words of a call join to the frame through the game's resampler; on 5.1 they play from the front pair.
- Voices: Cori is a new voice (a Qwen3-TTS clone of Cori Samuel's LibriVox reading, public domain), and six new callout
  packs come in every download: Helljumper, Corporal, Aurora, Bastion, Selene and Solace.
- Bots: in a network game in progress, bots fill up to BOTS (new bot machines join too);
  the classic Game Options BOTS row goes up to 31.
- Per-player settings (VIEW, HUD, the mouse and the rest of SETTINGS' own rows) are saved to the profile again: since
  0.3.7 every change was lost at the next start. Player 1 also takes their profile before such a change at the menus or
  in a pause's SETTINGS.
- Games started from CREATE GAME, JOIN WITH INVITE or SERVER BROWSER play with player 1's profile (the one used last):
  the name showed as "Player" and the profile's colour and settings were not used, unless CAMPAIGN or SETTINGS had
  been opened first.
- Bots that join a LAN or online game in progress (BOTS raised mid-game) no longer show up as split-screen views on
  the host (the host drew a view for each of the first three, and its frame rate fell).
- Lowering BOTS to OFF during a network game no longer ends it: the host plays on alone, as in a game started alone.
- Team games with each team's own vehicles (CUSTOM counts, or a set per team) give each base its own vehicles:
  on Sidewinder every vehicle counted as red's (its race spawns line blue's base), so red's counts were spread over the
  whole map and blue got none (one scorpion, nothing else); Blood Gulch's blue ghosts were half red's. A map only
  places the kinds it has: Sidewinder and Blood Gulch have no rocket warthogs, banshees or turrets.
- Split screen in Arena Evolved's lobby: START on another controller adds its player (its profile, or a guest's), B on
  it takes them out; with one controller and the keyboard, the lobby panel's ADD PLAYER first. Players who joined
  another's game have ADD PLAYER too. At the main menu, START on another controller signs its player in (a card
  under player 1's; B signs them out) and the next lobby, hosted or joined, takes them in with player 1. With the
  keyboard as player 1 and one controller, START on the controller signs it in as player 2. A guest player (no
  profile of their own) plays with player 1's profile and settings, under the name Guest 2, 3 or 4.
- CAMPAIGN: with CONTINUE focused, DIFFICULTY shows the saved game's difficulty, which CONTINUE plays (it showed the
  next new game's).
- CALLOUT DETAIL VERBOSE counts five to one before every power item, not only rockets, so the list before it is read
  at an easy pace: the item's call may start up to 13 seconds before it is due.
- The log lists the vehicles a gametype asked for on each side and each vehicle placed: its side, and whether it
  stands upright.
- GUN GAME (OpenCE's): the plasma rifle and plasma pistol fire. Gun Game took them for empty (their magazine holds no
  rounds: they run on a battery) and gave a new one on every update, so their levels never fired and bots stood
  sliding with them. The bug is OpenCE's own.
- LAN games are seen with a VPN on: a VPN (ProtonVPN, WireGuard, OpenVPN) took the game's broadcasts into its tunnel,
  so no one on the local network saw a hosted game or a search, and a game found was joined at the tunnel's address.
  Broadcasts now also go to each local network's own broadcast address, and a hosted game is joined at this machine's
  local network address when the default route is a VPN's (network.broadcast and network.address, when set, still
  decide alone).
- Split screen no longer crashes when a player other than player 1 is the first to see a map's fog screen (the fog
  layers some maps have in their pits and deep water, as Waterworks' pit): that window's first fog frame wrote past
  the fog's per-player cameras over a renderer pointer (a fault in the next model draw). Three and four player split
  screen wrote past them every frame in a fog screen. The bug came with the Linux port's source (OpenCE), in every
  Arena Evolved release so far.
- CREATE GAME no longer crashes on a maps folder without beavercreek.map: with no map used last it starts on the first
  map that has its file (it chose Battle Creek, listed with or without one); MAP's arrows and CHANGE MAP pass over a
  map whose file is missing.
- Help lines in Arena Evolved's menus name the buttons of the device used last, as the footer does (Ctrl+F on the
  keyboard, Square on a PlayStation pad...); they named the Xbox pad's always.
- HUD STYLE AE draws its panels' shapes and its outlined texts in batches: far fewer draws a frame while alive (the
  frame rate dropped while alive, not while dead).
- HUD STYLE AE, split screen: the scoreboard (BACK held) is drawn at the one-player board's size, centred in each view:
  at 2, 3 and 4 players its last rows end above the score strip (they were drawn over it), and in quarter views it
  clears the motion sensor. The one-player board and HUD STYLE CLASSIC are unchanged.
- ChupathingyCE main merged (past 0.8.0d): Xbox map packs in maps_<pack> folders (<file>@<pack>), the movies through
  FFmpeg on every platform, Grifball and Bomb, game type files.
- NETWORK VERSION 38 (OpenCE build-266 and build-268 merged): plays with OpenCE build-268 both ways, and with
  ChupathingyCE 0.8.0f, 0.8.0g and 0.8.0h both ways (by Delta: Bomb and Grifball too). Arena Evolved 0.3.8 and older, OpenCE
  build-256 and older and ChupathingyCE 0.8.0e and older can no longer join it (they are told to update). SERVER
  BROWSER names OpenCE's game kinds (SWAT, HC CTF...) on LAN and internet games.
- HUD STYLE AE no longer shows a powerup's seconds twice: with POWERUP TIMERS on, its line in the middle of the
  screen stays off, as the AE HUD shows them under the shield bar. Bomb spawns on the ground between the goals on
  Longest and Beaver Creek (on top of the middle structure before: bots could not reach it).
- Test launches (debug.network_test) with the AE menus on open AE's CREATE GAME on their map and start it with the
  gametype and options the classic launch gives (its variant or saved gametype, time limit, score, flags, weapon packs,
  loadout, split screen players); they drew the game's own lobby under AE's menus, which could not start it.
- OpenCE build-271 and build-273 merged (network still 38): a client waits for its inventory before it shows the
  weapons it spawned with (#466), OBS game capture reads the finished picture (#445), and a host refuses a hit a client
  reports through a wall (#474: a modded client could kill a whole team through walls).
- OpenCE's gametypes: SWAT, INFECTION, GUN GAME and HARDCORE (Slayer, CTF, Oddball, King), in an OPENCE folder of
  CHANGE GAMETYPE, with OPENCE MODE and HARDCORE rows in GAME OPTIONS. Bots play SWAT and Gun Game; in Infection
  they hardly fight yet.
- The host's shield effects in network games (SETTINGS > ONLINE > HOSTING > SHIELD EFFECTS, PLAYERS' OWN too); co-op ALLY FRIENDLY FIRE
  (classic menus); breakable scenery shields and tripmines over the network.
- Saved gametypes keep OpenCE's longer options; gametypes from 0.3.8 upgrade unchanged (their display names move
  within the file). 0.3.8 reads a gametype saved by 0.3.9 with default options and without its display name.
- Internet play: ChupathingyCE's own broker, mqtt.chupathingy.org, joins the list (brokers.txt), so Arena Evolved
  meets both OpenCE and ChupathingyCE players on a broker of their own; the game now uses up to 5 brokers.

## 0.3.8-beta - 2026-10-22

- SETTINGS is finished: VIDEO, AUDIO, ONLINE, ACCESSIBILITY and CHAT AND STREAMING work in Arena Evolved's menus (they
  showed COMING SOON) and write the same settings as the classic menus. A display change (DISPLAY MODE, RESOLUTION,
  WINDOW SIZE, RESOLUTION SCALING) asks to keep it and goes back by itself after 10 seconds; SPEAKERS, LANGUAGE and HDR
  DISPLAY ask to restart; MENU SIZE applies at once; PLAYER NAME SIZE and WAYPOINT SIZE take you to their HUD rows.
- Back from a game, the game's own old main menu (and its video) no longer draws under Arena Evolved's main menu.
- Starting a campaign level no longer shows the main menu again for a moment before the level loads.
- Windows: the blue menu cursor shows (it was never loaded there; the system arrow showed).
- The LAN entry and its screen read JOIN LAN GAMES.
- LAN bots: leaving a game lets go of every bot seat, not only the active bots'.
- Logs: a player's controls that cannot be read are logged once ("Profile not found" filled the log every frame), the
  restart question of SETTINGS > SYSTEM > MENUS is logged, and the button prompt family is logged once per pad.

## 0.3.7-beta - 2026-10-22

- ARENA EVOLVED'S OWN MENUS are now the front end (`display.arena_menus`, on by default): MAIN MENU and MULTIPLAYER;
  CREATE GAME (NETWORK: LAN or HOST ONLINE, PRIVACY, BOTS up to 31, MAX PLAYERS 128 by default, OPEN LOBBY);
  CHANGE MAP (map folders, LB/RB filter, LT/RT folder); CHANGE GAMETYPE (the playlist folders, full names, PISTOL
  or BR START); GAME OPTIONS (every gametype rule; leaving with changes asks SAVE, SAVE AS COPY, THIS GAME ONLY or
  KEEP EDITING, and AE's, NHE's and the built-in gametypes are never saved over); the lobby; SERVER BROWSER and LAN
  GAMES; JOIN WITH INVITE; CAMPAIGN; SETTINGS (CONTROLS, VIEW and HUD, each player's own); PROFILES. Controllers,
  mouse, keyboard and touch; UI SCALE 90 to 130 % with long lists scrolling. The classic menus are one row away:
  SETTINGS > SYSTEM > MENUS (online co-op is there for now; the game restarts to switch, and the classic menus' MENUS
  row comes back).
- Games hosted from the new CREATE GAME ran on the default PC rules (the motion sensor showed teammates, no time
  limit, the map's vehicles in place of the gametype's): the gametype's own rules play now.
- Back in the lobby after a game: the menus' background scene runs again (it was black), and START GAME starts the
  next game (it went back to the main menu). The host's START keeps the lobby up until the game runs.
- Item waypoints (TIMERS with waypoints): only the nearest copy of each power item on each side gets one (Death
  Island showed about 16 at once); the power list keeps them all. TRAINING still shows every spawn.
- DualSense: a pad that moves to another port in a game (the pad before it unplugged) no longer gets both ports'
  effects in turn (the lightbar blinked and the triggers clicked at rest until the pad was disconnected).
- The scoreboard header read "FFA AE OCTAGON BR - OCTAGON" for the Octagon drills: now "FFA BR - OCTAGON".
- OpenCE build-251 to build-256 merged: the high-res HUD setting is read once per settings change (a frame-rate fix),
  and co-op on The Pillar of Autumn no longer softlocks.
- GAME OPTIONS (the new game setup screens) gets the rows it lacked: one for each WEAPON PACK (battle rifle, SMG,
  silenced SMG, carbine, silenced assault rifle; a pack that is not installed shows NOT INSTALLED), PACK WEAPONS ON
  MAP, STARTING GRENADES (the game's own, none, 1 to 4), BOTTOMLESS CLIP, a pack's weapons among PRIMARY and
  SECONDARY WEAPON (the pack turns on with its weapon; turning a pack off puts back the stock weapon), and NAME,
  which SAVE AS NEW keeps as typed. Gametypes from before read the stock value in every row.
- AE BTB, big team games for 8 against 8 (seed revision 22, added on the first start; nothing else changes): TEAM
  AE BTB SLAYER (100 kills), TEAM AE BTB CTF (3 captures), TEAM AE BTB KING and TEAM AE BTB ODDBALL (5 minutes held),
  each with a 20-minute time limit and the map's own vehicles, on AE's casual team rules; and TEAM AE BTB HEAVIES, big
  team slayer with rocket warthogs and scorpions for both teams where the map has them (the Xbox maps have no rocket
  warthog: there, their scorpions only). Each has its battle rifle version (TEAM AE BR BTB SLAYER, ...).
- AE COMP 2V2 (seed revision 22): TEAM AE COMP 2V2 SLAYER (25 kills), CTF, KING and ODDBALL, the AE COMP rules (5
  second respawns, 2 frags, no motion sensor, no vehicles, objectives only in line of sight) for two against two, each
  with its battle rifle version.
- MELEE UNZOOMS, a new gametype rule (GAME OPTIONS, seed revision 22: ON in every AE gametype; Halo 1: NHE's and the
  stock gametypes OFF): a melee while zoomed, any weapon at any zoom, takes the zoom off and strikes.
  OFF is Halo CE's own: no melee while zoomed. The host's gametype decides for every player in the game. AE
  gametypes you edited keep their own rules.
- MOUSE AIM ASSIST, a new gametype rule (GAME OPTIONS, seed revision 22: OFF in every AE gametype; Halo 1: NHE's and
  the stock gametypes ALLOWED): OFF turns the mouse's aim assist off for every player of the game, the host's
  BLOCK M+KB setting as before still blocks it too, and controllers keep their aim assist. It rides on OpenCE's own
  aim assist message, so OpenCE and ChupathingyCE players in an AE host's game follow it as well. In a game on one
  machine (split screen, bots) the gametype's rule applies too.
- The gametype lists are sorted into playlist folders: AE FFA, AE 2V2, AE 4V4, AE BTB, AE ACTION SACK (the party and
  weapon modes) and AE PRACTICE, then Halo 1: NHE's (they were AE CASUAL, AE COMP, AE PARTY, AE WEAPONS and AE
  PRACTICE).
- The AE BR gametypes' descriptions said the pistol is second; it is an assault rifle (since the two-frag
  update in 0.3.3), and they now say so.
- A save can hold 200 saved games (was 160), so the 112 seeded gametypes, the built-in ones, your profiles and your own
  gametypes all fit; the new menus list every gametype (they stopped at 128).
- DualSense: TRIGGER STRENGTH re-spaced so each setting feels clearly apart: LIGHT is a true hair trigger on both
  triggers (a tiny tick early in the pull, nothing after it, small kicks), STRONG is two steps firmer than NORMAL but
  never so stiff that a full pull tires. L2's grenade is a hair trigger on every setting (it was strong on all of
  them). The weapon packs have their own feel: the SMG a fast buzz, the silenced SMG a softer, lower buzz, the carbine a crisp click lighter than the
  pistol's, the battle rifle a firm click and a small pulse for each round of its burst.
- New weapon pack: the SILENCED AR (`ae_ar_silenced`, slot 5), the silenced assault rifle of the Halo 2 Mappack
  Collection v2's Gemini (by Dominater01, S3anyboy and GoodFellaPro with Team NHE): the stock assault rifle's numbers,
  silent to the AI, a 2x zoom, and its brass now leaves the ejection port as the stock rifle's does (it came out of
  the silencer's tip). Layouts place it as `ar_silenced`; machines tell the new pack level 5 when joining.
  `make_pack.py` builds packs from a map's tags too (`--source-map`), and reads a map whose stream ends short past its
  tags.
- Weapon packs: the battle rifle, SMG, silenced SMG and carbine melee as every stock weapon does (the stock
  assault rifle's blow, 40 to 60 and 1.4 against a Spartan), two blows (now and then three) from full, like the
  assault rifle; CMT's melee they had took 30 a blow, about five to kill. The packs are rebuilt.
- Silenced SMG retuned: 11 a round up close falling off to 4.4 by about 9.5 units, tight at first
  (0.25 degrees) and wide after 2 s of fire (5.5), a 2x zoom, a magazine of 48 (144 at start and in reserve),
  and the stock assault rifle's smaller impacts on Spartans.
- OpenCE build-250 merged. The visibility readback (which lights and lens flares are visible) is OpenCE's final
  version of PR #433, by hkmodd: nothing is asked of the graphics driver before the frame is shown, and the counts are
  read after it once the GPU says they are done, so NVIDIA's driver and the game no longer take turns. If a driver
  fails to pass the counts back that way, the game reads them the old way from then on, as 0.3.5.1 did (now
  OpenCE's own rule; Arena Evolved's extra line for it is gone).
- The menus show a blue arrow mouse cursor in place of the system's, sized to the window as Halo PC's was, and hidden
  while a controller is used (OpenCE build-250; the art is by pugzysixtyfour).
- Online co-op: the gravity lift on Truth and Reconciliation (and other scripted moves of the players) takes every
  player beyond the first two along too, instead of leaving them in the part of the level that was unloaded (OpenCE
  build-246, by eltanschauung).
- Plays with 0.3.6-beta, OpenCE build-244 to build-250 and ChupathingyCE 0.8 (network version 32).
- DualSense on Windows: the adaptive triggers, rumble, lightbar and player lights go straight to the pad's HID device
  in one whole report, as on Linux, not through SDL's queue, which merged and dropped the triggers' kicks (they felt
  hardly there). Where the HID device cannot be opened, SDL's way as before (`debug.txt` says which and why).
- Modded discs: a machine joins only a host playing the same disc. A machine on the stock maps could join a host on
  Halo 1: NHE or CE+ X and load its own Blood Gulch where the host had the disc's, and the two games went apart; it is
  now refused and told to choose the host's disc in MODDED DISCS. Without a disc nothing changes (stock OpenCE and
  ChupathingyCE machines join as before), nor with a disc that only adds maps of its own.
  With a disc that replaces stock maps, only Arena Evolved 0.3.7 and later machines on the same disc join each other:
  older Arena Evolved, OpenCE and ChupathingyCE machines on that disc are refused.
- Bots in network games: a LAN or internet game you host takes your bots (BOTS in Settings > Game Options, up to 15:
  a big team game's 16 players with you; `bots.count` in config.toml goes up to 127), not only 3 on a LAN. Past your three free controllers they sit on
  machines of the host's own, four to a machine, which every machine sees as a machine of four players, stock
  OpenCE and ChupathingyCE ones too: nothing that the machines send each other changes. Their names start "BOT ",
  so everyone can tell them from people. The lobby keeps a player slot free for someone joining; at the start of a
  team game with an odd number of players one more bot takes it, so the teams are even. In a game under way a
  person who joins a full game takes a bot's place (the bot leaves from the larger team, so the teams stay even),
  and a bot comes back when a person leaves. `debug.network_bots` is on by default; set it to false to turn it off.

## 0.3.6-beta - 2026-10-21

- Bots see an enemy above or below a ledge by the head, and aim at it: they no longer ignore someone shooting down
  at them.
- A gametype a map cannot play (King on a map with no hills) falls back to Slayer with a Slayer score (50 kills, 25
  in 1v1 and 2v2), not the mode's own small score.
- Discord's activity is off by default until Arena Evolved has its own Discord application (it showed ChupathingyCE's).
- The pause menu's box is whole with five buttons (a hosted team game's: CHANGE TEAMS, SETTINGS, END GAME): its
  bottom edge was cut off, the B and A prompts below it.
- Weapon packs: a gametype can name several packs at once (the battle rifle's, and next the SMG's, silenced
  SMG's and carbine's, each its own file in `packs`), all added to the map. Battle rifle gametypes play exactly as
  before. A host refuses a machine that lacks a pack its gametype names, with its own message (older builds just
  cannot join). A test switch (`debug.network_test_pack_map_spawns`, no gametype has it yet) spawns the battle rifle
  on the map's pistol spots and the SMG on its assault rifle spots, each spot keeping its own respawn time.
- Three new weapon packs from CMT's The Silent Cartographer: Evolved (credited in each pack): the SMG, the silenced
  SMG and the covenant carbine, with tuned numbers where they fit one weapon in one hand. The SMG fires 15 rounds
  a second from a 60-round magazine and is lethal up close (about 0.8 s inside 5 units), its damage falling to about
  a third by mid range, where the assault rifle wins (the assault rifle is the better all-round weapon; the SMG suits dual wielding; here it
  stands alone), with smaller blood on a hit. The silenced SMG is quieter, shows no tracer and is silent to bots' hearing. The carbine fires
  single rounds, 5 a second, from an 18-round magazine with a 2x zoom and no bloom: 5 rounds pop a shield and the
  sixth to the head kills, a second at best, the fastest precision kill if every round lands (the battle rifle stays
  the more forgiving rifle). Each has its own ammunition counter, reticle and pickup
  picture, and bots know how to use them. No gametype uses them yet: they are for the H2 demake maps.
- Bots of NORMAL and up zoom the battle rifle and the carbine at range, past half the reach of the rifle's aim assist
  (zoomed, it reaches as many times further as the zoom, as for a player who scopes it). After a hit knocks the zoom
  out they keep firing unzoomed until they zoom again; RECRUIT and EASY never zoom. On the octagon, a NORMAL bot's
  battle rifle hit 12% of its rounds on a player standing still and now hits 36%.
- Map layout files can place a pack weapon by name (`item smg at ...`, also `battle_rifle`, `smg_silenced`,
  `carbine`). Where the gametype has no such pack, the spot spawns the map's own pistol (battle rifle, carbine) or
  assault rifle (the SMGs).
- CONTROLLER CROUCH, a new gametype rule (ARENA OPTIONS): STAYS DOWN keeps a controller player crouched with the
  stick pushed all the way, as the keyboard's crouch key does; HALO CE stands you up at full stick, as Halo did. Every
  Arena Evolved gametype plays STAYS DOWN (a gametype you edited keeps its own rules); the Halo 1: NHE set, stock and
  older custom gametypes and the campaign play HALO CE. The host's gametype decides for everyone in the game, split
  screen players too; older builds play HALO CE. The keyboard's crouch is unchanged.
- Built on ChupathingyCE 0.8.0b (and OpenCE build-244): plays online with ChupathingyCE 0.8 both ways, on its Delta
  wire `chupa-32a` (Arena Evolved's range is that wire alone; 0.3.5's `ae-32a` games still join). Also from it:
  CHANGE TEAMS in a team game's pause menu, the follow camera on long respawn waits, opt-in powerup timers
  (`display.powerup_timers`) and the classic loading screen (`display.loading_screen_min_seconds`), the loading
  screen's sound, the far clip distance (`display.far_clip_distance`), your own font for the high-res text
  (`display.high_res_font`), the first start's choices (an Xbox disc image, a Halo PC CD image or the Custom Edition
  installer, and the disc's movies copied too), Online Games in the Xbox menus' look with pings before joining
  (`network.ping_games`, an opt-in) and co-op games kept off the server browsers, HOSTED GAME STATS
  (`network.report_hosted_games`, Settings > Network Setup), JOIN FROM CLIPBOARD's ASK, config.toml's volumes
  applied while the game runs, big Custom Edition maps (up to 1 GB), and the dedicated server's chat and moderation.
- HUD STYLE CE's high-res HUD is Aerocatia's and Jessie's art from Halo PC Restored (r220), as ChupathingyCE 0.8.0b
  has it; credited in the README.
- Not taken from ChupathingyCE 0.8: its Chupathingy menus (Arena Evolved's PC menus stay), its text chat (Arena
  Evolved's is OpenCE's; `chat.enabled` turns ChupathingyCE's on), its new-install defaults (2x multisampling, 256
  shadows), its own save and logs folders, and its Discord application.
- Sound and music keep playing when the game's window loses focus (OpenCE PR #431, by Wouter Beets: NVIDIA's vsync
  held the sound up for about a second at a time); out of focus the game paces its frames at the display's refresh.
- Mouse clicks in the menus (from ChupathingyCE): a click on the empty part of a button bar no longer presses the
  button that had the focus, list headings no longer take clicks, Online Games sorts by the column head clicked, and
  a click that closes Online Games or the invite question no longer also clicks the menu behind it.
- A copied invite link is no longer offered when the game comes to the front: JOIN FROM CLIPBOARD
  (`network.join_from_clipboard`) is NEVER by default, as in ChupathingyCE; ASK and ALWAYS still work.
- The gametype lists (Create Game's and Edit Gametypes') read the chosen gametype's rules once when it changes,
  not every frame (by thelinkin3000).
- AE SWAT no longer has grenade pickups on the map: it starts with no grenades, and the map's frag and plasma
  grenades stay away too (a gametype rule, MAP GRENADES, on in every other gametype; the weapons and powerups are
  unchanged). A SWAT you edited yourself keeps its own rules.
- The OCTAGON drills (FFA and TEAM) have no grenade pickups on the map either, as they start with none (seed
  revision 20). A drill you edited yourself keeps its own rules.
- Item waypoints line up: the distance, the name, the picture and the timer share one centre, and the stack sits over
  the arrow's own art (the double chevron for an item behind a wall sits left of its sprite's middle).
- A 10 m motion sensor in every Arena Evolved gametype that has the motion sensor on (it was the map's own, 15 m on
  the stock maps): contacts close by are easier to track. Every Arena Evolved 0.3.6 player in the game sees the host's range (older builds and ChupathingyCE draw the map's own);
  enemies' names over their heads keep the map's reach. The NHE gametypes keep the map's range, and a gametype
  you edited yourself keeps its own rules.
- Level flashing fixed: for a frame now and then, a big piece of the level (a cliff, part of a base) was not drawn
  and the fog color showed in its place, most often while looking around near portals between parts of the map. A
  rounding case in the visibility walk lost the parts of the level past one doorway (OpenCE's structure culling,
  since build-242, made the hole bigger).

## 0.3.5.2-beta - 2026-10-20

- A game with bots no longer crashes when a player's body is gone while his shots still fly (the bots' hearing looked
  the shooter up; seen on Windows with 15 bots).
- Windows builds keep their symbols on CI again, so a crash report's addresses can be named.

## 0.3.5.1-beta - 2026-10-20

- Smoother on NVIDIA graphics: the game no longer waits for the graphics driver at every frame to read back which lights
  and lens flares are visible (OpenCE PR #433, by hkmodd: since OpenCE build-242 that wait made NVIDIA's driver and the
  game take turns, about 60 fps on a fast card). Plays with 0.3.5-beta and OpenCE build-244 (network version 32).
- If a graphics driver never passes those results back that way, the game reads them the old way from then on (the
  log says so once), so lens flares and coronas keep working instead of freezing.

## 0.3.5-beta - 2026-10-20

- AE's own text (menus, the community services screen, HUD STYLE AE) no longer shows thin lines and cut letter edges on
  some graphics drivers (Mesa's Intel driver): the glyph atlas is cleared and each glyph keeps an empty border.
- The gametype lists sort by category: AE CASUAL, AE COMP, AE PARTY, AE WEAPONS, AE PRACTICE (with the OCTAGON drills),
  then NHE; each battle rifle version sits right after the gametype it copies (FFA AE SLAYER, then FFA AE BR SLAYER).
- BOTS changed during a split screen game (the pause menu's SETTINGS) takes effect at once: bots join the game in
  progress or leave it, on the teams BOT TEAMS asks for (in a team game the larger team's bot leaves first). LAN
  games keep their bots until the next lobby, as before.
- ENEMY NAME COLOR moved to Network Setup > MULTIPLAYER HUD, under PLAYER NAME SIZE, so the pause menu's SETTINGS
  has it in a game too (it was left on Network Setup's own page, which a game does not show).
- HUD STYLE AE with ENEMY NAME COLOR RED: teammates' names over heads in white, not their team's color (a red
  team's teammates no longer look like enemies).
- TEAM OCTAGON drills (seed revision 17, added on the first start; nothing else changes): TEAM AE OCTAGON BR, TEAM
  AE OCTAGON BR SNIPE, TEAM AE OCTAGON MAG and TEAM AE OCTAGON MAG SNIPE, the OCTAGON drills as team slayer on TEAM AE
  SLAYER's values (50 kills), to warm up with a team: instant respawns, no grenades, infinite ammo and bottomless
  clips.
- OCTAGON, a new group of four 1v1 practice drills for Octagon (seed revision 16, added on the first start; nothing
  else changes): FFA AE OCTAGON BR, FFA AE OCTAGON BR SNIPE, FFA AE OCTAGON MAG and FFA AE OCTAGON MAG SNIPE. Battle
  rifle or magnum in hand, with or without the sniper rifle second; free for all slayer on AE's casual rules with
  instant respawns, no grenades, infinite ammo and bottomless clips (no reloads). Infinite ammo and bottomless clip
  are gametype rules now, the host's for everyone in the game.
- FFA AE SNIPERS (seed revision 15, applied on the first start, the old file backed up): no respawn time growth.
  Stock Snipers adds 5 seconds to your respawn for each death, up to 25 seconds, earned back by kills; no other AE
  gametype has it, TEAM AE SNIPERS included. If you edited the gametype yourself, it keeps your settings.
- AE gametypes (seed revision 14, applied on the first start, the old files backed up): no death bonus and no kill
  penalty in every AE slayer gametype, so nobody speeds up after dying or slows down after a kill; everyone always
  moves at normal speed, as in Halo 1: NHE's slayers. Gametypes you edited or made yourself keep their settings.
- COMMUNITY SERVICES: the first time Arena Evolved opens its PC menus (and once after an upgrade from 0.3.4) a screen
  asks whether to use the game list and match stats the ChupathingyCE team runs at halo.milenko.org. It says what each
  one sends and who runs them, that Arena Evolved cannot vouch for them, and thanks the team. Nothing goes to that
  server until you pick USE COMMUNITY SERVICES; NOT NOW (also B or Esc) keeps everything off. Listing the games you
  host is a separate choice on the same screen, off unless you turn it on. Change it any time in Settings > Network
  Setup > COMMUNITY SERVICES.
- HUD STYLE AE: with MULTIPLAYER GAME TIMER on BOTH and a time limit, the score strip shows the time played too, as a
  small grey line over the time left (as the corner clock has it); nothing changes with the other settings or without
  a time limit.
- Bots play as a team: in a team game one bot sticks with each player as a wingman (near you, fighting beside you,
  not off on its own); NORMAL and up regroup when their team is two or more down, and back off when more enemies are
  close than teammates instead of taking a 1v2; HEROIC and up back out of a crossfire (two or more enemies with a
  line to them) to fight one angle at a time; NORMAL and up hear gunfire near them (NORMAL 15 units .. DEMON 30) and
  go to look where it came from.
- Bots go for power weapons and powerups (rockets, sniper, shotgun, overshield, camouflage) as a player who knows the
  timers does: NORMAL and below only for one lying near, HEROIC and up from farther and timed to its spawn (DEMON from
  anywhere, 15 s early), one bot of a team for each.
- Bots: below DEMON they miss more the farther you are (past about 30 m); they see a camouflaged player only close
  up, react to one later and aim worse at it; and they hold a shotgun's fire until they are close enough for it.
- Bots: a new top level, DEMON (BOT SKILL, SHOOTING SKILL and MOVEMENT SKILL): the LEGENDARY bots of before. LEGENDARY
  now sits halfway between HEROIC and DEMON (it reacts in 0.24 s, sees 48 units over 150 degrees, and tells teammates
  within 20 units what it sees). RECRUIT, EASY, NORMAL and HEROIC are unchanged.
- Bots play more like good players: they pace the pistol's shots at range instead of holding the trigger as its aim
  blooms, zoom the sniper rifle and drop out of zoom when shot, take high ground when they roam, throw a grenade where
  they last saw you, and back off as their shields pop (each from its level up).
- Bots: EASY is a little harder and NORMAL a little easier, so the two are closer together; NORMAL and up step in for
  a blow when you are close and weak, so they melee more; and they no longer see you far above or below where they
  look (they used to turn to a player straight above them at once).
- Bots: they no longer stand still under a power weapon they cannot reach (Beaver Creek's arches, Prisoner), and they
  climb onto a powerup's stand instead of giving it up.
- HUD STYLE AE draws the score strip's numbers with its own digits on every map, also a map with a counter sheet of
  its own (h2_coagulation@ce's numbers were the map's).
- The scoreboard shows the time left whenever the game has a time limit; it showed it only with MATCH CLOCK off.
- Fallout's and Weld's green spawn rings and arrows, always drawn by the maps' own scenery, are no longer drawn
  (TRAINING still shows Arena Evolved's spawn markers).
- Map downloads work the OpenCE way: no question. Join a game on a map you lack and it comes from the host on its own,
  and in the lobby the host's other maps follow, one after another (up to 4096 MB from one host). A card at the top
  of the lobby shows which map is coming, how much of it is here, and when it is ready or did not come. F6 and
  holding BACK no longer do anything for maps. DOWNLOAD MAPS (Settings > Network Setup > Map Sharing) turns it off,
  and INTERNET DOWNLOADS is now on by default.
- A map that did not download says which map, why and what to do, in a dialog whose text stays inside its frame.
- Playing on mouse and keyboard, the HUD's prompts show your key instead of a controller button: "Hold [E] to swap
  for", "Press [E] to enter driver seat", and a map's own button prompts, with the first key bound to that action in
  Controls Setup (a mouse button as a mouse with that button lit, any other key by its name, "Num 7"); the first
  seconds' "Hold BACK for score" shows your scoreboard key too ("Hold [Tab] for score"). In split screen
  only the keyboard's player sees keys. The prompt line also sits a little lower under the ammo bar, so its button or
  weapon picture no longer touches the bar.
- Map layout files: an item's `facing` now turns it on an Xbox map too (an H2 demake), as on a Custom Edition map, and
  `drop` makes an item a little above the floor so it falls and lies on its side, as a dropped weapon does; `float`
  keeps an item at the height given (a powerup over water) instead of putting it on the floor.
- The H2 Demakes Sali Creek's overshield pickup looks like Halo's overshield, not the camouflage sphere: the map gave
  it the camouflage's model (Halo's own tags have the two models' names swapped), and Arena Evolved now gives it the
  stock overshield's model, which the map carries, when the map loads.
- Licence: Arena Evolved is now free software under the GNU Affero General Public License 3.0 or later, as OpenCE is
  from its build-237 (the file LICENSE; README, "Licence"). 0.3.4-beta and earlier stay CC0. The logo keeps its own
  terms, and third-party code, fonts and art their own licences. If you change the game and let others play your
  version over a network, the AGPL asks you to offer them its source.
- Network version 32 (OpenCE build-244): this version plays with OpenCE build-244 and later, and no longer with
  Arena Evolved 0.3.0-beta to 0.3.4-beta, OpenCE build-237 and earlier, or ChupathingyCE; everyone in a game needs
  the same version (the game says which side needs to update).
- From OpenCE build-235 to build-244 (OpenCE's work, merged):
  - Settings > Video > EXTRA EFFECTS, a new screen: the SHIELD GLOW and GLOW INTENSITY rows (moved from GRAPHICS),
    OVERSHIELD (the overshield rises up the body as it charges and stays lit in its own colour; off by default, and
    a gametype with HIT FEEDBACK: ARENA EVOLVED keeps its own effects), HDR and HDR DISPLAY (light past white rolled
    off instead of clipped; on an HDR display, shown brighter than white).
  - Settings > Video > GRAPHICS: MODEL DETAIL (models' most detailed levels by your display, or always the highest).
    FOV AND VIEWMODELS: PASSENGER THIRD PERSON (a third-person view for Warthog and Scorpion passengers in the
    campaign and co-op).
  - 5.1 surround sound (`audio.channels`), a latency meter for network games (`display.latency_meter`), and the
    scoreboard's pings in its colours.
  - Hosts: Player Options' AIM ASSIST (ALLOWED, or BLOCK M+KB to turn off mouse aim assist for everyone in the
    game); Server Setup's co-op options EXTRA PICKUPS and EXTRA VEHICLES; FRIENDLY FIRE in network co-op's pause
    menu, under SETTINGS.
  - A lobby whose players are all on the host's computer (split screen in a LAN or internet lobby) can start.
  - The server browser says when this network's strict NAT stopped a join (turn on UPnP), and how many games it
    hides for being on a newer version.
  - Halo's loading screen is drawn, and the main menu's scene runs behind every menu. Structures cull the triangles
    the camera cannot see; more particles and lights are drawn a frame on desktop.
  - Fixes: no "Running Riot" for a killer with no kills in a row; weapons of one magazine no longer flash a second
    magazine's warnings; Team Oddball's built-in variant starts cleared; no shield damage sound while an overshield
    drains; a client deletes the host's flag or ball without stopping; network co-op respawns after everyone died,
    clients see the AI's grenades, elevators carry their riders alike on every machine; Change Name in a game no
    longer crashes; a unicode string ending in '|' is no longer read past its end; the updater bounds its downloads;
    settings words in any case, and an unreadable config.toml line is skipped (the log says why).
  - OpenCE's PC menus in the language of a Custom Edition's loc.map are not in Arena Evolved yet (it reads Custom
    Edition maps with ChupathingyCE's loader): the menus stay in English.
- Map layouts travel with maps: a host sends its layout for the game's map to every guest that runs Arena Evolved
  (and the layout of any other map a guest downloads from it), so both play the same level: a guest without the file
  no longer keeps the scenery the host's layout removes (Sali Creek's fusion coils, with their collision), and its bots
  get the layout's bot lines. For the match a guest uses the host's layout when it was made for the very map file it
  has, and none when the host has none; its own file is used only with an older host. After you said yes to
  downloading from the host, its layout is kept beside the map (`layouts/<map>.txt`); a file of your own that differs
  is never overwritten: the host's goes beside it as `<map>.host.txt`. OpenCE machines in the game are sent nothing
  and play as before.
- Map layout files can add vehicle spawns: `vehicle <warthog|rocket_warthog|ghost|scorpion|banshee|turret|<palette n>>
  at <x y z> [facing <degrees>] [team red|blue|neutral] [games ...]` places a vehicle the map already carries (its
  vehicle palette's, else its multiplayer warthog, ghost or scorpion) as one of the map's own vehicle spawns: the
  gametype's vehicle set, NHE MODE and the vehicle respawn treat it as the map's. A vehicle the map does not carry
  skips that line (logged).

## 0.3.4-beta - 2026-10-18

- A map layout file can now drop placed scenery and other objects: `remove scenery "protected 54"` or
  `remove object machine <name or number> near <x y z> <radius>` (a H2 remake's fusion coils, trees). Each machine
  that has the layout drops them from its own copy of the level; the game log lists every placed object of a map with
  a layout file, to write the lines from.
- A multiplayer game's pause menu SETTINGS no longer lists CHANGE COLOR: its Spartans are the main menu's pictures, which
  a game map has not got, so the screen showed an empty box. Change your color from the main menu's Settings.
- The pause box's "B =CANCEL" is no longer cut at 1080p.
- The JOIN screen's OPTIONS (a PlayStation controller's) is a pill, as on the controller, no longer the same round chip
  as START; BOTS' SHOOTING and MOVEMENT SKILL say BOT SKILL (they were cut at 1080p); the lobby's controller picker
  help fits at 1080p.
- The teleporters of the H2 Demakes Coagulation, Headlong and Warlock no longer draw their glow inside a black card:
  the maps' own shader blended a picture with no transparency, which Arena Evolved now adds instead when those maps
  load. A map's "incompatible bitmap type" errors are logged once each, not at every frame.
- Modded discs (Halo 1: NHE, CE+ X, Patch Edition and other whole sets of Xbox maps) have a folder of their own:
  `discs/<name>/maps`, chosen on Settings > Game Options > MODDED DISCS (`game.disc`; the old `game.mod` is read into
  it once). Discs already in `mods/` keep working from there and nothing is moved; move them to `discs/` when you
  like. `mods/` is now the folder of OpenCE's client-side mods.
- From OpenCE build-208 to build-213 (OpenCE's work, merged): the high-resolution Xbox HUD is complete, with a
  BUTTON STYLE row on Settings > Video > GRAPHICS (CLASSIC, GEMS or DARK GEMS button faces in the game's prompts);
  turning the high-res HUD or text on or off applies at once, without reloading the map; the campaign pause menu's
  artwork and a scripted timer's digits (which could shrink) are fixed; a voice chat packet that is not one 20 ms
  frame is dropped before it is decoded. With a PlayStation controller the prompts keep Arena Evolved's PlayStation
  icons.
- From ChupathingyCE 0.7.5d: a game listed on the game list that is then made private or given a password gets a
  new invite, so the one shown on the list no longer lets anyone in.
- From OpenCE build-217 to build-232 (OpenCE's work, merged):
  - Text chat in network games: T to everyone, Y to your team (Tab changes who hears it); a controller's D-pad Up
    opens an on-screen keyboard, unless your button layout uses D-pad Up for a control (then use a keyboard). The
    host can turn the chat off or to links only (always off while the game is listed in the server browser) and
    mute players; the scoreboard mutes a player's voice and chat for you. Settings > Network Setup > MULTIPLAYER
    HUD has the chat's settings.
  - Streamer mode (Settings > Network Setup > STREAMER MODE): slurs, swearing and insults in other players' names
    and text, and in maps' and mods' names, shown as stars, at levels you choose.
  - Client-side mods: folders of Halo PC tag files in `mods/` that play over the maps on your machine only, in any
    game: sound packs, translations and models (the main menu's MODS turns them on and off and orders them). Mods'
    bitmaps (texture packs) are not played yet in Arena Evolved, nor models of 44 nodes or more; the log says so.
  - Sound Processing in Settings > Audio Setup: the reverb and the RESAMPLER (sinc, or linear: brighter). The
    earlier `audio.resampling` setting is read into it once.
  - Vehicles nobody drives move on the other machines as they do on the host; the screen fog stays on a vehicle's
    canopy at a wide field of view; map sharing sends at most 20 MB/s from a host (Arena Evolved's LAN rate, 16 MB/s,
    stays under it) and 10 MB/s from another player.
- Arena Evolved is now on OpenCE build-232 and ChupathingyCE 0.7.5d (still network version 29: it plays with the
  same builds as before; OpenCE build-230 and later players use the same chat messages, not yet tried
  between the two builds).

- Controller picker: each split screen JOIN card has a CONTROLLER above its PROFILE: LEFT and RIGHT on that row (a
  player's own UP and DOWN choose it) give the player the next connected controller, swapping with whoever had it;
  ASSIGN (or Y) waits for a button press on the controller to use. A seat's controller flashes its name when pressed,
  and an empty card can seat a free controller with the mouse. The lobby has the same CONTROLLER and ASSIGN on each of
  this PC's players' rows, in split screen and when hosting a LAN or internet game, so four controllers on one PC are
  quick to sort out. The mouse can use all of it. Buttons on the JOIN screen are round chips (no Xbox 360 pad for an
  unknown controller any more), and nothing there is amber.
- HEALTH's REACH is now exact: health has its own wait, 4 s after the last damage that reached it
  (shield hits do not count), then refills fast to the top of the third it is in (about 1.1 s, 1.5 s and 2.6 s a
  third); shields recharge 6 s after a hit and fill in 3 s; a health pack also ends the shields' wait. Before, health
  came back only after full shields, a third every 4 s, on CE's shield timers.
- HEALTH's HALO 3 is now exact: it uses the HALO 2 numbers and rule (shields recharge 5 s
  after the last shield damage and fill in 2 s; health refills in 5 s, starting 10 s after the last damage that reached
  it, shields or none), so HALO 3 plays the same as HALO 2. Before, it was our own rule (health only after full
  shields, slower) and CE's shield timers.
- HUD STYLE AE's hints, objectives and button prompts are bigger: about 0.6 of the classic HUD's campaign text
  instead of 0.36 (24 px at 1080p in a single view, never under 16 px in any view), with button pictures 1.9 times
  the capitals' height (a thumbstick 2.4, so its RIGHT / LEFT label can be read; a weapon 2.6). With no weapon yet
  (the start of a campaign level) the lines wrap at a readable width instead of running across the screen. This
  changes multiplayer's prompts and pickup lines too. Hints and prompts are solid white now, not half see-through.
- The campaign tutorial's blinking health and shield (and a script's blinking motion sensor) blink under HUD STYLE
  AE too, in their own blue; with REDUCE MOTION they dim briefly every 2 s instead.
- A flashing help line flashes again under HUD STYLE AE: it pulses from white to the menus' ice blue.
- HUD STYLE AE no longer shows a second rounds count beside the shield bar on H2CE maps (Coagulation and others):
  their weapon HUD's total rounds number is now held back with the rest of Halo CE's weapon panel.
- Network co-op's SPECTATING line and the hint under it are bigger (24 and 20 px at 1080p, never under 16).
- Split screen's JOIN screen: Multiplayer > SPLIT SCREEN starts with four player cards. The first device to press
  START (ENTER or SPACE on the keyboard) is PLAYER 1, the next PLAYER 2, so keyboard and mouse can be any player, and
  each device stays that player's until it leaves: no more pad taking player 1 because it was plugged in first. Each
  card shows the device, the player's profile (their own LEFT and RIGHT change it; NEW PROFILE makes one), the
  armour, the controls and the device's own leave button. B or ESC leaves a seat; from a device with no seat it goes
  back. CONTINUE goes on to the map and gametype as before. A device that presses START in the lobby joins there.
- Controllers' back buttons: `input.back_right` and `input.back_left` in config.toml make a Switch 2 Pro
  Controller's GR and GL (an Xbox Elite's or DualSense Edge's upper paddles) press the Xbox button they name, so
  they follow your controller layout. Off by default; with Steam running, Steam Input takes the pad instead.
- Map sharing from a controller: in the lobby, holding BACK for a second on any controller does what F6 does
  (yes to the download question, get all of the host's maps, stop), so a guest with no keyboard can say yes.
- Controllers keep their port: a controller plugged in (or found late, as a Switch Pro controller can be on Linux)
  takes the first free port instead of moving every other controller to the next one, which gave a joined player
  another's controller and made the new controller's START fail ("port lobby join failed").
- The battle rifle's rounds rumble on every controller, not only on a DualSense (a short pulse a round).
- Map sharing on a LAN is faster: a host whose players are all on the local network sends maps at up to 16 MB/s
  (`network.map_share_lan_upload`); with a player on the internet it keeps `network.map_share_upload` (1 MB/s).
- A split screen game's setup screen is titled GAME SETUP (LAN and internet games keep SERVER SETUP).
- START GAME on Server Setup after the lobby was left (the game it hosted closed) hosts the game again, with player 1
  on the active profile, instead of doing nothing; if that cannot be done it says so ("The game closed. Press B and
  host the game again.").
- A mod's main menu map (`ui.map`) too big for the game's menu memory (such as the H2 Mappack Collection's) is left
  out with a line in the log, and the stock menus are used, instead of crashing.
- Bots: small fixes from the bots review (a bot no longer counts itself in a search, a weapon pack counts as taken only
  once picked up, a tick's travel state is cleared at its end, the trace level read once a change).
- Bots switch to their plasma pistol when their other weapon runs dry: they took it for always empty, so a bot with an
  empty sniper rifle or pistol kept it, never fired again and backed away from you. A drained plasma weapon now
  counts as empty, so they switch off it too.
- The README is a short front page; the detail is in `docs/` (features, gametypes, LAN, building, upstream).
- The web build runs again: it compiles, links and starts in the browser test (its memory window is set up as
  OpenCE's is; a merge had dropped that).

## 0.3.3-beta - 2026-10-17

- Xbox maps that carry Halo PC's pause menus (Halo OG's Digsite maps) get the Custom Edition maps' pause repair:
  no dead CHANGE SETTINGS row, and the split screen pause menus fit each player's view instead of running off it.
- Custom Edition maps rebuilt with Invader (such as Halo Custom Edition's Gearbox maps rebuilt with a high-resolution
  HUD: Danger Canyon, Death Island, Gephyrophobia, Ice Fields, Infinity, Timberland) load: their empty tag slots no
  longer refuse the whole map.
- HUD digits made for a high-resolution HUD (those maps' own) are drawn at the stock size: the flag waypoint's
  distance, the classic HUD's ammo and grenade counts and the scripted timer were twice their size.
- With HUD STYLE AE, the sniper rifle's zoomed readouts (range and elevation numbers, angle ticks, caption) show
  again.
- A gametype a map cannot play no longer crashes the game or leaves everyone dead: CTF on a map with no CTF flags
  (or King, Oddball, Race without their flags) is played as Slayer and every player is told so as the game starts;
  a mode with no spawns of its own uses all of the map's spawns.
- Map layout files can now place player spawns and netgame flags (`clear spawns`, `remove spawn <n>`, `spawn at ...`,
  `clear flags`, `remove flag <n>`, `flag ctf|hill|ball|race|teleport_from|teleport_to ... at ...`), so a map pack can
  give a map CTF flags it never had.
- Map folders: the maps folder's folders hold maps (one level: `maps/<folder>/`, and `maps_ce/<folder>/` or
  `maps/ce/<folder>/` for Custom Edition maps), and the PC menus' map lists show them as pages of the first row's
  chooser: SINGLEPLAYER, STOCK (the stock maps wherever they are), the folders A-Z by name, MULTIPLAYER (the loose
  maps). A map is still known by its name, so players may keep it in different folders. Map packs can ship their
  folders (after GulchCE's package folders).
- SPLIT SCREEN in the PC menus' Multiplayer (after Create Game's LAN): a game on this PC only, up to four players
  and up to 15 bots. The map, the gametype, Server Setup with only the gametype's options (no name, listing or
  password), then the lobby; another controller's START joins there. The lobby's last rows are BOTS, BOT SKILL, PLAYFIGHT and BOT TEAMS (team games), the same settings as Game
  Options > BOTS, changed live. After a game: the map list, the gametype, the lobby again.
- PLAYFIGHT (Game Options > BOTS, `bots.playfight`), as a training mode: the bots move, strafe and aim
  at you but never shoot, throw a grenade or strike. Aim practice for new players; split screen and LAN bots.
- Map layout files: `games all` puts an item in every gametype (a map that spawns it in CTF only).
- Bots fight like people of their level, after per-level bot tuning (its ratios, our numbers):
  RECRUIT strikes only at point blank after a moment and only now and then, never throws a grenade and is never
  quicker to react than before; EASY throws mostly when it is about
  to die; NORMAL and up go for the head once your shields are down (pistol, sniper rifle, battle rifle), jump in a
  fight now and then, and back off along a path when they are nearly beaten until their shields are back; HEROIC
  and up strike when your back is turned or your shields are low, run in to finish a fight they have won, lead your
  path with a grenade, and tell teammates where they saw you (HEROIC those near, LEGENDARY all; team games).
  LEGENDARY strafes in short quick steps, NORMAL in long ones with a pause now and then. A bot's reaction differs a little from one sighting
  to the next. Same health and damage at every level; PLAYFIGHT bots still never shoot.
- SHOOTING SKILL and MOVEMENT SKILL (Game Options > BOTS; `bots.shooting_skill`, `bots.movement_skill`): the bots'
  aim, reactions, grenades and blows, and their strafing, jumping, crouching and retreating, each at a level of its
  own, or BOT SKILL to follow BOT SKILL (the default). On the BOTS screen only: the split screen lobby keeps its rows for players.
- AE gametypes (seed revision 13, applied on the first start, the old files backed up): every AE gametype but AE
  SWAT starts with two frag grenades (Halo CE's own rule gave one in games of 9 players or more, as with bots);
  the AE BR gametypes have an assault rifle second instead of the pistol.
- HUD STYLE AE no longer shows Halo CE's name of the player under your reticle (the names over heads stay).
- Bots play every mode, not only Slayer: CTF, Oddball (its reverse tag and juggernaut too, AE JUGGER's rules
  included), King of the Hill and Race, in split screen games and in LAN games you host (up to 3). As
  bots do, each one weighs the fight against its mode's goal every moment, and keeps its choice a while: in CTF they
  take the enemy flag, bring it home (the carrier keeps running, hurt or not, and strikes what blocks it), return or
  hunt down their own, defend it (a team of three or more keeps a defender) and escort a carrier; in Oddball they go
  for the ball, keep it away from enemies and go after its holder; in King they go to the hill and hold it; in
  Juggernaut they hunt the juggernaut, who breaks away when badly hurt; in Race they run to the next flag. halo.log
  says when a bot takes, captures, drops or returns a flag, holds the ball or enters the hill, with a line a minute.
- Bots use vehicles as a player does (the action button at a seat): a bot takes a free Warthog gun or gun turret near
  its way (or when it is losing a fight near one), the gunner or passenger seat of a Warthog a teammate drives (you
  too: stop and it gets in), and fights from the gun with its own aim. A CTF carrier rides home as a passenger, never
  as a gunner (a trigger pull drops the flag). It gets out when the vehicle is wrecked or flipped, has had no driver a
  while, has stood still a while, or when its goal is near or the vehicle takes it away from it. No Banshee or
  Scorpion. Bots driving a Warthog or Ghost is a test only, off by default (`debug.bot_vehicles` 2). halo.log says
  when a bot takes or leaves a seat and why, with a line a minute.
- Bots get around better: they take teleporters on their way when that is shorter than walking (Blood Gulch's,
  Chill Out's, Sidewinder's, Wizard's, Derelict's, Rat Race's ...; not straight back through the pad they came out
  at), and a hurt bot that is not fighting goes by a health pack in reach when the gametype's HEALTH does not bring
  all of it back (HALO CE, REACH), never to one that was taken.
- Map layout files gain two lines for the bots: `bot jump at <x y z> to <x y z>` (a jump the bots' walkable
  surfaces miss: a gap, a ledge) and `bot avoid <x y z> radius <r>` (a place they keep out of). `debug.bot_hints`
  logs player 1's jumps and crouches as ready lines; halo.log's `bots: travel` line lists where bots stood stuck.

## 0.3.2-beta - 2026-10-16

A testing pre-release on top of 0.3.1-beta: the "Halo 2 for CE" maps' bullets hurt again, CALLOUTS no longer tell spawn
times a gametype hides, a wider DualSense TRIGGER STRENGTH (LIGHT a hair trigger), HUD AREA moves the AE panels too, the
map layout engine (no layout ships yet), and fixes from two reviews. Same network version as 0.3.0-beta and 0.3.1-beta
(29): they play together online. Linux 64-bit is the build played and tested; Windows is built by the same checks but
was not test-played.

- Network: with `network.legacy_table_fetch` off (the default), no signed legacy table is taken from another machine
  or read from the cache either, so Arena Evolved keeps its own network numbers as the README says.
- The lobby's map, when it is a Custom Edition map whose file is gone, falls back to another map instead of stopping
  on the damaged-disc screen.
- Bots: a LAN bot is taken out of the lobby only while its slot is still its own; aim delay history and crouch timers
  start fresh each game.
- Delta Stats with bots: the host that has the bots never records the game; a player who joins a LAN game with bots
  and has turned on joined-game reports still reports it (a joining PC cannot tell the bots from people).
- HUD: overshield and shield-trail state per player for up to 128 players; CE's messages lay out round the AE panels
  only while they are drawn; a map picture added while the game runs shows within a few seconds.
- Going back to 0.2.5-beta or older: a gametype with OTHER PLAYERS ON RADAR at ENEMIES shows no players on the
  motion sensor there (older builds do not know the value); online it plays as the host's.

- SHUFFLE puts an odd one out on red or blue at random (it was always red).
- PC lobby with LAN bots: the host's last person pressing B (to change the map or gametype) left an empty lobby that
  could not be backed out of, because the bots counted as that PC's players. Now that B leaves as the last player's
  does: the bots go too and you are back on Server Setup.
- HUD AREA (16:9 or 4:3 on a wider screen) now moves HUD STYLE AE's ammo, grenade, shield and health panels in with
  the rest of the HUD; they stayed in the screen's outer corners.
- Item waypoint labels no longer fade under a motion sensor that is not drawn (a gametype without one, after split
  screen goes to one view), or over an empty shield corner; they do fade under the score strip's top lines
  ("YOU ARE THE JUGGERNAUT", the lead).
- A guest in a CTF game sees the right return countdown for a flag dropped while all its players were dead.
- DualSense TRIGGER STRENGTH spread wider: LIGHT is now a hair trigger (every hold or click a short light break at
  the top of the pull, nothing deeper in it; kicks, buzzes and the motors at three quarters), STRONG is clearly stronger (every effect x1.75 and at least a step up, so the
  needler and plasma rifle change too; the motors x1.4). NORMAL is as before.
- Custom Edition maps whose bullets are faster than 32-bit floats can carry ("Halo 2 for CE"'s H2 Blood Gulch: the
  battle rifle, the SMG) now hurt: their projectiles' speeds are scaled into range as the map loads (the bullets had
  turned to NaN on their first tick; OpenCE and ChupathingyCE have the same bug).
- Map layout files (map pack): a map's netgame items and vehicles changed as it loads, without touching the map file
  (the engine part; no layout ships yet).
- CALLOUTS' item calls follow the gametype's TIMERS: none when TIMERS is OFF or LINE OF SIGHT (unless TRAINING is on),
  so a personal setting no longer tells you spawn times the host's gametype hides. The match clock's calls stay.
- HUD STYLE AE draws with fewer lookups a frame (the HUD's sheets once a map, settings once a change).

## 0.3.1-beta - 2026-10-16

A testing pre-release on top of 0.3.0-beta: cleaner high-res text (laid out by its own font, same-width digits), a
straight carnage report, NHE SOUND FILTER, SHUFFLE in the PC lobby, bots that crouch in fights, map pictures in the Xbox
menus too, and fixes. Same network version as 0.3.0-beta (29): they play together online. Linux 64-bit is the build
played and tested; Windows is built by the same checks but was not test-played.

- Bots at NORMAL and above crouch now and then while they fight, briefly and not again for a while (RECRUIT and EASY never do).
- NHE SOUND FILTER (on NHE OPTIONS, your own setting): mutes the plasma pistol's charging hum and the needler's shots, as Halo 1:
  NHE's maps did, on any map, for you only.
- The carnage report's numbers are right-aligned under their headers (Score, Kills, Assists, Deaths), so ones sit under
  ones and tens under tens.
- High-res text is laid out by its own font's letter widths, with same-width digits: a narrow letter no longer sits in the
  middle of a wider space, so columns of names and places start in a straight line and numbers line up digit for digit.
- SHUFFLE in the PC lobby (the host, team games): one press deals the people onto the two teams at random, evenly; bots
  then even the teams up as they always do. With bots set to play AGAINST the people it does nothing.
- The map list has a WARM-UP group: Octagon and Octagon B (when installed) come first after the stock maps, marked
  [WARM-UP] and described as warm-up maps for Slayer.
- SHOW COORDINATES (Video Setup > GRAPHICS), for map makers: your X Y Z and facing on the performance line.
- LEFT and RIGHT STICK DEADZONE (Settings > Gamepads): 5% to 40% for every controller; DEFAULT keeps the game's 27%.
- ANISOTROPIC FILTERING (Video Setup > GRAPHICS): 2x to 16x sharpens floors and walls seen at a grazing angle; off
  (the default) keeps the Xbox's look.
- ZOOM BLUR (Video Setup > FOV AND VIEWMODELS): off takes away the blur a zoomed scope puts at the screen's edges.
- The carnage report marks a player who left before the end: their Place reads Quit (the in-game scoreboard's word)
  in place of a last place, so a quitter ranked last is not mistaken for a player with someone else's numbers.
- The map pack's pictures show in the Xbox menus too (map select and lobby), as they do in the PC menus.

## 0.3.0-beta - 2026-10-16

A big testing pre-release: the score strip and the AE HUD, PS5 DualSense triggers and lightbar, bots in split screen and LAN games,
AE JUGGERNAUT with its own rules, the AE BR gametypes, the PC menus' own pictures and map pictures, built on
ChupathingyCE 0.7.5b and OpenCE build-206 (network version 29: it does not play online with 0.2.5-beta and older).
Linux 64-bit is the build played and tested; Windows is built by the same checks but was not test-played.

- From ChupathingyCE 0.7.5c/d: Delta Stats send players' names, never a hardware ID (an OpenCE player only their name,
  team, score, place, kills and deaths); a game listed under every network version shows once in Online Games; a
  refused Custom Edition map says why on screen, not the damaged disc text, and the tag cache refusal names the room
  needed and free; a private game's invite is never on the game list, as a password game's was not.
- **PS5 DualSense: adaptive triggers, lightbar and player lights.** R2 has a profile for each weapon, from the
  weapon's own numbers, in two families: human weapons are mechanical (clicks and kicks, a pulse on the heavy left
  rumble motor at each shot), Covenant weapons are energy (resistance building with heat or charge, a pulse on the
  light right motor). The pistol clicks and snaps, the assault rifle pulses with each round, the sniper rifle is
  firm with a heavy thump, the shotgun and rockets kick hard (the shotgun's pump clicks at its own animation's
  moment), the battle rifle buzzes through each burst, the plasma rifle stiffens with heat, the plasma pistol
  hums in R2 as it charges (faster once fully charged), pulses at each shot and kicks hard as an overcharged shot
  goes (with a green flash of the lightbar), the needler buzzes. Every weapon's state comes first: free while it is drawn, then a small settle as it
  is ready; free while reloading, with a bump as the magazine (or each shell) goes in; a dry click at the bottom of
  the pull when empty; locked with a venting throb while overheated, until the game lets it fire. Vehicles: the
  seat that fires the vehicle's gun (the ghost's driver, the warthog's gunner) feels that gun; other seats nothing.
  L2 is the grenades: a light hold, firmer as one winds up, a jolt as it leaves the hand (frag left motor, plasma
  right), a dry click with none; light while zoomed. It buzzes while an overshield charges or as you become the
  juggernaut. The rumble pulses follow the profile's VIBRATION setting and go into the game's own rumble. The
  lightbar takes your colour (your team's in a team game; with black armour it shows your shield, as LIGHTBAR SHIELD),
  pulses while an overshield charges, breathes while you have one, dims with active camouflage and flashes white as
  you become the juggernaut; LIGHTBAR SHIELD shows your shield instead (a full shield deep navy, then the HUD meter's own colours,
  dimmer as it drains, blinking when low, the empty colour when down, a white flash on the pop with COMBAT FEEDBACK
  ARENA EVOLVED, the overshield's layer colours, dark while dead). The player lights show your split-screen number.
  Settings > Gamepads: ADAPTIVE TRIGGERS, TRIGGER STRENGTH (LIGHT, NORMAL, STRONG) and LIGHTBAR (OFF, PLAYER COLOR,
  SHIELD), on by default; no other controller is touched, and the triggers and lightbar are given back when you
  quit. Windows and macOS through SDL; on Linux the effects are written to the pad's hidraw device, which Steam's
  udev rules open, or the new `70-ae-dualsense.rules` in the Linux downloads (README: "DualSense on Linux without
  Steam"). Bluetooth works; the DualSense Edge is handled but not yet tried on hardware. Over Bluetooth the pad gets
  one report every 50 ms at most (changes in between are merged), and on Linux the rumble travels in the same
  reports as the effects instead of a second stream from the kernel, so a busy Bluetooth radio (earbuds connected
  too) no longer drops the pad mid-fight; a pad that drops anyway gets its effects back when it reconnects.
- **Bots** in split screen Slayer games (from OpenCE pull request #367 by
  BirchWoodGod, the offline bots of the Halo CE for PS Vita port, an OpenCE
  derivative, contributed under CC0): Settings > Game Options > BOTS sets
  how many (up to 15), how well they play (EASY to LEGENDARY) and their
  teams (EVEN, or AGAINST YOU). They join the lobby of a split screen game
  (MENUS > XBOX, then Multiplayer > Split Screen) and, **up to 3, a LAN game
  you host** (Create Game > LAN: they take your PC's free controller slots,
  one always kept free, and give a slot up to a person who presses START;
  players joining from other PCs, OpenCE's and ChupathingyCE's too, play
  against them), Slayer and Team Slayer only (Arena Evolved's Slayer
  gametypes too), never in an internet game. They fight, pick up better
  weapons and keep the battle rifle. Off by default; Delta Stats records no
  game with bots. A skill set in the middle of a game applies at once.
  **RECRUIT**, below EASY, is for new and young players: it reacts late, its
  aim never quite settles, it barely strafes, rarely melees, throws no
  grenades and roams more than it hunts you. RECRUIT and EASY also aim where
  their target was a moment ago, so strafing makes them miss, and EASY
  melees less often.
- Built on ChupathingyCE 0.7.5b and OpenCE build-206: network version 29.
  Arena Evolved now plays with OpenCE build-206 and ChupathingyCE 0.7.5b
  (both ways), no longer with 0.2.5-beta and older or OpenCE build-205 and
  older (network 28).
- Custom Edition maps keep their own names: a game names its map as it is
  (`hugeass`), its version the map's hash. Maps that 0.2.3-beta to
  0.2.5-beta renamed for their hash (`hugeass_1a2b3c4d.map`) get their own
  names back.
- Map sharing (from the host and GET ALL) follows the new names.
- New from ChupathingyCE: MAP DOWNLOADS (Settings > Network): a Custom
  Edition map a game needs can come from the community map repository,
  asked first. A version mark on the main menu.
- Map loading hardening from OpenCE: a tag's name inside another tag's data
  is dropped; a structure's lightmap vertices after a cut are none.
- The lobby: B from a pad with no player in the game (one whose player just
  left, a spare pad, or the keyboard once player 1 left) takes this PC out
  of the lobby. It did nothing, and the lobby looked stuck.

- **AE JUGGERNAUT has its own rules**: to 15; the juggernaut has a full overshield (it climbs back after a hit
  and does not wear off), deals extra damage and moves at normal speed (stock CE:
  slow). Only the juggernaut's kills score, one point each; killing the juggernaut makes you the juggernaut but scores
  nothing. When the juggernaut kills himself or dies to the map, or there is none (the start, he quit), a random
  player who is alive becomes the juggernaut. The host decides; the rule is part of the gametype (no row in the
  editor). An AE JUGGERNAUT you never changed updates on the first start (backed up first); one you edited is kept
  as it is.
- **AE BR gametypes**: 25 new gametypes with the **battle rifle in hand** and the pistol second, each a twin of an
  Arena Evolved one (the casual set, the free for all variants, PRACTICE and AE COMP; not the single-weapon modes,
  RACE, RALLY or TRAINING), in their own block between Arena Evolved and AE COMP: FFA AE BR SLAYER, TEAM AE BR
  SLAYER, TEAM AE BR COMP CTF, ... They are added on the first start (seed revision 11); nothing you have is changed,
  and a gametype of yours with one of their names is kept. They need the battle rifle's pack, as the rifle does.
- **Motion sensor, enemies only**: OTHER PLAYERS ON RADAR gains ENEMIES (never your teammates), now on the Arena
  Evolved and AE BR team gametypes with the motion sensor (seed revision 12; ones you edited are kept as they are).
- **More saved games**: the game now lists 160 saved games (profiles, gametypes and the 26 built-in gametypes
  together; it was 100, and Arena Evolved's 86 gametypes would not have fit). **Going back to an older build**
  (0.2.5-beta and before) on the same save folder: it still lists your profiles and gametypes, but past its 100 it
  leaves out some of the built-in gametypes (12 or more, one more for each saved game of yours) and the default
  profiles, and it cannot save a new profile or gametype; with 99 or more saved games in the folder (Arena
  Evolved's 86 among them: 13 profiles and gametypes of yours) it says "too many saved games" at start. Your files are not changed; this build lists them all again.
- **HUD STYLE** (Settings > HUD, its first row): AE (the default) or CLASSIC, the HUD exactly as before. With AE, a
  **score strip** under the view in multiplayer: both sides' scores (my team or me on the left) with the clock between
  them, how close each side is to winning, and each gametype's own state (the flags in CTF, the ball's holder, the
  hill, the race's place and lap, ...). The clock is in the strip, no longer in the corner; the TIMERS list is in
  the strip's style, its foot on the motion sensor's line.
- With HUD STYLE AE, a **header over the scoreboard** (Tab, and after the game): the mode, the map and the set
  ("TEAM CTF · BLOOD GULCH - NHE"), and the goal and time ("3 CAPTURES · 15:00"), in place of the gametype's row.
- With HUD STYLE AE, the **PRE-GAME COUNTDOWN** is a large upright number (white, or your team's colour) with
  the mode, map and goal under it; the performance line, the capture notice, the names over players, the voice
  speakers' list and co-op's texts take the strip's look.
- With HUD STYLE AE, the **AE panels** take the place of CE's ammo, grenade, shield and health panels and the
  motion sensor, in their places and at their sizes: the reserve over CE's own rounds (the battery and heat bar for
  plasma weapons, a tank bar for the flamethrower, a vehicle seat's heat bars), both grenade types with the armed
  one white, the shield bar with the overshield's two levels, eight health cells, OVERSHIELD and CAMO rows with the
  time left, and a flat motion sensor with the half-range ring, bearing lines and a wedge that shows your field of
  view (narrower when zoomed). CE's contacts, warnings and sounds are its own; CLASSIC is CE's HUD as before.
  On Custom Edition maps with their own HUD, the AE panels replace that map's HUD as well: to see a map's own HUD,
  play with HUD STYLE CLASSIC.
  The panels are drawn in the score strip's style (its soft dark under-stroke, dark tracks under bars and boxes,
  glowing digits) with smooth edges; the ammo group is CE's own width; the top corners sit the same distance from
  the screen's left and right edges, and CE's messages line up under the ammo group. A low or down shield blinks
  between red and dim red; the shield bar fills from its right end and drains toward it, as CE's does, a hit's lost part held in white for half a second then fading (CE's trail), its overshield layers in the classic HUD's colours (pink, then green over it). In a vehicle seat the
  Scorpion shows its cannon only. The motion sensor draws CE's own contacts (its glowing dots, their trail and its
  sweep) on the AE disc.
- With HUD STYLE AE, **CE's messages and hints** (pick-ups, "hold X to ...", vehicle prompts) take the strip's text
  style: white, at the strip's size, small button icons, lined up under the ammo group and wrapped at twice its width.
- **Steady waypoints**: the item waypoints and their labels no longer shake with the camera (a tank's recoil, a
  nearby explosion).
- **The carnage report's B asks first**: "LEAVE THE GAME?" over the report (A leaves, B stays); only player 1's
  buttons count there. Custom Edition maps get the button icons there that they were missing.
- **PC menus' own pictures**: the Multiplayer screen's and the Edit Gametype screen's PLACE HOLDER pictures are
  replaced with Arena Evolved's own, each centred and sized alike; the map pictures in the PC menus come from a
  `previews` folder beside the maps (the map packs bring them). The menus' text icons (the carnage report's "=quit"
  and "=pick game") are sized to the text and centred on it.
- **COMBAT FEEDBACK ARENA EVOLVED: a stronger shield pop**: it lasts 0.8 s, the body stays white longer and its
  light reaches further, so the pop reads at a distance.
- **Gametype lists**: all free for all gametypes first (Arena Evolved, AE BR, AE COMP), then all team ones, then
  NHE's, TRAINING and your own.
- **Fixed:** with active camouflage, the first-person weapon went into a nearby wall (it was depth-tested against the
  world; OpenCE's and ChupathingyCE's code too).
- **Fixed:** with HUD STYLE AE the ammo group could vanish after an active camouflage pickup (it followed a piece of
  CE's weapon HUD drawn far above the view); it keeps its place.
- **Fixed:** leaving the host's screen after a game (B) could leave only Halo's background, needing a restart; it opens
  the main menu (from OpenCE pull request #374 by chestahh).
- **Fixed:** a game set up without a map picked opens on the first map you have when Derelict's file is not there (it
  stopped with "couldn't find map 'carousel'" and the dirty disc screen).
- **Fixed:** a Custom Edition map's weapon that gives off a little heat a round (the "Halo 2 for CE" maps' battle
  rifle) showed an empty heat bar under its rounds; the bar shows only while the weapon has heat.

## 0.2.5-beta - 2026-10-13

A testing release: the battle rifle. Built on ChupathingyCE 0.7.3e and OpenCE build-201 as 0.2.4-beta: **network
version 28**. The Linux 64-bit build is the one played (as the host, one machine); the Windows build, and the rifle
between two machines, were not test-played before release.

- **BATTLE RIFLE**, a new starting weapon: in a gametype's ITEM OPTIONS, with STARTING WEAPONS on CUSTOM, it is the
  last choice of PRIMARY and SECONDARY. What it is: three-round bursts, a 3x scope with black markings, one reticle zoomed and unzoomed,
  an ammunition counter of its own. Its rules are Arena Evolved's code; its model, textures, animations and sounds
  are CMT's (The Silent Cartographer: Evolved, used with credit), and its reticle follows a crosshair of Kenney's
  (CC0).
  - It comes as a **weapon pack**: the `packs` folder in the Windows and Linux 64-bit downloads. Keep that folder
    beside the game's `maps`. Without it the slot plays an assault rifle.
  - **Settings > Game Options > WEAPON PACKS** (ON / OFF) turns packs off on a machine, from the next start.
  - **Joining:** while a game's gametype has the rifle on, only Arena Evolved 0.2.5 or later with the pack can
    join; anyone else is told why. Games without it are joined as before, by 0.2.3, 0.2.4 and OpenCE alike.
  - With COMBAT FEEDBACK: ARENA EVOLVED, a shield pop means one more headshot kills, and that holds for the rifle:
    one burst to the head finishes a player whose pop has shown, whatever popped the shield.
  - On Custom Edition maps the rifle is not added (the assault rifle is played).
  - No seeded gametype gives it: set it in a gametype of your own (Edit Gametypes > ITEM OPTIONS).

## 0.2.4-beta - 2026-10-13

A testing release. Built on ChupathingyCE 0.7.3e and OpenCE build-201 as
0.2.3-beta: **network version 28**, so it plays online with 0.2.3-beta and
OpenCE build-201 and later. The Linux 64-bit build is the one played (the
host's view and split screen); the Windows build and a joined machine's view
were not test-played before release.

- **COMBAT FEEDBACK: ARENA EVOLVED** (a gametype option, ARENA OPTIONS; HALO CE
  is the default and is the game as it was). What a fight has come to is shown
  on the player's body, for every player and in every split-screen view:
  - **The shield pop.** A shield that one more headshot would finish bursts
    white over the whole body, then drains away.
  - **Shield down.** A broken shield flickers in thin bands until it recharges.
  - **The recharge.** The shield comes back as a band that climbs the body,
    as far up as the shield is full; your own arms show it in first person.
  - **The blood pop.** The shot that goes through the last of a shield and
    finishes the player throws blood where it struck, in the world, so a kill
    is seen from across the map.
  It is drawing only: no damage value changes, nothing is added to the HUD
  and no hit markers. Multiplayer only. Players on OpenCE or ChupathingyCE
  can still join; they see the game's own effects. Played so far on the
  host's machine and in split screen; a joined machine draws the same from
  what the host sends (not yet played between two machines), but for the
  small burst the map adds to the shield pop.
- **All of Arena Evolved's seeded gametypes play COMBAT FEEDBACK: ARENA
  EVOLVED** from this release (casual, free for all, AE COMP and AE TRAINING).
  A gametype you changed yourself is left as it is; Halo 1: NHE's set stays
  on HALO CE.
- **NHE OPTIONS**, a new screen in the gametype editor: NHE MODE and NHE
  EXTRAS moved there from ARENA OPTIONS, which is back to twelve roomier rows.
- **TEAM AE VANILLA and TEAM AE POWERUPS are now TEAM NHE VANILLA and TEAM NHE
  POWERUPS**, listed with Halo 1: NHE's set. Their rules do not change; a copy
  you edited keeps its name.
- **NO SPREAD: NHE is now NO SPREAD: FIRST SHOT.** The same rule under a name
  that says what it does (the pistol's first shot from rest and the sniper
  rifle's unzoomed shots go exactly where you aim); your gametypes keep it.
- **HEALTH: CLASSIC is now HEALTH: HALO CE** (gametypes and CAMPAIGN HEALTH),
  beside REACH, HALO 2 and HALO 3. The same rule; nothing changes in play.
  DROP SECONDARY's CE value reads HALO CE too.

## 0.2.3-beta - 2026-10-13

Built on ChupathingyCE 0.7.3e and OpenCE build-201: **network version 28**.
It plays online with OpenCE build-201 and later, not with 0.2.2-beta or
earlier (details in the merge entry below). The Linux 64-bit build is the one
played; this Windows build was not test-played before release.

- **Map sharing for every map that is not the game's own.** A host now sends
  community maps in the Xbox's format (those in its `maps` folder and those of
  its active mod) as well as Custom Edition maps. Join a game on a map you
  lack and it is downloaded from the host; in the lobby, **F6** gets every map
  the host has that you lack, one after
  another, and the same again stops it. The line at the top of the screen
  shows what the host has and how far the download is. Community maps land in
  a new `maps_shared` folder, Custom Edition maps in `maps_ce` as before.
- **You are asked first, once per host.** The question says how many maps
  you lack and how big they are; nothing is downloaded before you answer yes
  (F6, in the lobby, once the question has been on the screen for a second).
  The yes is for the amount shown: if the host later has more for you, you
  are asked again. The stock maps (the game's own multiplayer
  and campaign maps and its menus) are never sent or replaced, a download
  never replaces a file you have, and one host can give you 4 GB at most
  (`network.map_download_limit`).
- **Internet games share maps only when both sides allow it.** Settings >
  Network Setup > Map Sharing has two new rows, both OFF at first: INTERNET
  DOWNLOADS (you, joining) and INTERNET SHARING (you, hosting). Games on your
  local network share as DOWNLOAD MAPS and Server Setup's SHARE MAPS say. This
  goes for Custom Edition maps too, which until now were also shared over the
  internet by default.
- A mod's map that only loads with its mod active (it leans on the mod's own
  data) is downloaded but then refused when it loads: play such maps with the
  mod installed.
- Maps you downloaded this way show in your own map lists from the next start
  of the game. Players on other builds (OpenCE, ChupathingyCE) get Custom
  Edition maps from an Arena Evolved host as before, and nothing else.
- **SILENT MOVEMENT and SILENT WEAPONS** (gametype options, ARENA OPTIONS).
  SILENT MOVEMENT covers footsteps, jumps, landings and slides; SILENT
  WEAPONS covers readying and putting away a weapon (the weapon-switch
  sounds), in first and third person. Each is NORMAL (as Halo CE), JUST ME
  (you hear your own, nobody else's) or SILENT (nobody's, not even your
  own). Firing, reloading, melee and pickup sounds (the overshield's too)
  always play. The host's choice counts for everyone in the game; every
  gametype, including the seeded ones, starts with both NORMAL.
- **SOUND PRESET: SPLIT SCREEN**, on the same screen: one pick sets both
  options to SILENT, for players sharing speakers on one screen (with JUST ME
  the others' sounds would still come out of the same speakers). Change
  either row and it shows CUSTOM again.
- **Only Arena Evolved joins while those options are on.** A player on
  another build (stock OpenCE or ChupathingyCE, or Arena Evolved before
  0.2.3) would still hear every footstep, so a host with SILENT MOVEMENT or
  SILENT WEAPONS on turns them away, and removes one that was already in the
  lobby when the gametype changed. Their own game can only say it could not
  join (a host has no way to show other builds a message of its own). With
  both options NORMAL, everyone joins as before.
- **Fixed:** a fully charged weapon trigger with no magazine (none of the
  stock weapons has one; a custom map's weapon can) read the memory just
  before the weapon's magazines to decide whether to fire at once. It now
  reads no magazine, as an uncharged trigger already did.
- **MENUS on the main menu: switch between the PC and Xbox menus without
  leaving the game.** It sits above QUIT in the PC menus (the other rows move
  up a little to make room) and under SETTINGS in the Xbox menus. Pick it and
  the main menu's rows turn into PC and XBOX, drawn like the rows around them,
  with the style you are using focused and marked with a dot. Pick the other
  one and the menus switch at once with a short fade (a cut with REDUCE
  MOTION), the main menu music keeps playing, and you land on MENUS again, so
  switching back is two presses. B, Esc, BACK or the BACK row returns to the
  main menu. The choice is saved (`display.menus` in `config.toml`). MENUS is
  only on the main menu, never in a lobby or a game. If you use your own
  `menus/main_menu.xml`, it has no MENUS unless you add the row
  (`port/assets/menus/README.md`).
- **Linux: PlayStation controllers without Steam** (from DamnationCE 0.3.41).
  A DualSense or DualShock 4 now goes through the kernel's own driver
  (Linux 5.12 and later), so it should work without Steam's udev rules
  (before, it was not found at all without them; not yet confirmed on real
  hardware). `debug.txt` names each controller's
  kind and device when it connects.
- **PlayStation button icons** (from DamnationCE 0.3.41). While a
  PlayStation controller (DualShock 4, DualSense) is the one you last used,
  the game's button pictures show its buttons: cross, circle, square and
  triangle for A, B, X and Y, in the Xbox-style menus' footers (SELECT, BACK),
  the icons inside menu text and the in-game prompts ("Hold X to pick up").
  Touching the keyboard, mouse or an Xbox pad brings the Xbox letters back.
- **Server browser pings** (from DamnationCE 0.3.41), an opt-in: Settings >
  Network > SERVER PINGS, **off by default**. Timing a ping makes the same
  connection a join makes, so every host in the list sees your address; off,
  no host is contacted until you join one. On, the PC menus' Server Browser
  shows each internet game's ping in milliseconds, coloured green (under 80),
  yellow (under 160) or red. It is timed the way a join reaches the host (the
  tunnel made with the game's invite, the best of three pings, then closed),
  a few hosts at a time, again every two minutes and on REFRESH (not a host
  timed in the last 30 seconds); a game with a password shows none, a full or
  starting game still shows CLOSED. Joining a host whose ping is being timed
  uses that connection. Direct Link shows the open tunnel's ping.
- **Map sharing, safer** (from DamnationCE 0.3.41). A LAN game's other players
  are only downloaded from at local network addresses, so a host can't send
  your game to connect anywhere on the internet (on a VPN "LAN" with
  public-range addresses, such as Hamachi or Radmin VPN, the map comes from
  the host alone). A downloaded map that fails
  its check (another version, a broken file) is deleted instead of staying in
  `maps_ce` under the map's name. A player still downloading the map when a
  game starts doesn't spawn until the map is in (OpenCE's), and comes back to
  the lobby with everyone else if the game ends first. A missing `custom_maps`
  folder is made at startup (OpenCE's).
- **Custom Edition maps get the pause menu's SETTINGS and the high-res HUD.**
  Their pause menu has SETTINGS (and END GAME for the host) as the Xbox maps'
  does, in place of Halo PC's CHANGE SETTINGS, which did nothing here. In split
  screen their pause box now fits each player's view. The high-res HUD draws on
  them where the map uses the stock HUD art (ammo, grenades, reticles, scopes,
  motion sensor); the few pieces Halo PC laid out differently (the shield and
  health meters, the ammo meters) keep the map's own.
- **Custom Edition maps: GAME OPTIONS in the pause menu works.** RESTART GAME
  restarts the same map and gametype, CHOOSE TEAM changes the pausing
  player's team, and in split screen the screens it opens are fitted and
  centred in the pausing player's own view. The NEW GAME row, which dropped
  the host out of the game, is gone.
- **Fixed: a controller layout could be applied to the wrong controller in
  the PC menus.** When player 1's profile was loaded before their controller
  was assigned, a layout with the d-pad bound (Universal Reclaimer) kept the
  stock d-pad movement, and a stock layout could lose it. The layout now
  follows the player whichever comes first.
- **Fixed: leaving a LAN lobby with two players on one gamepad and the
  keyboard could lock the game.** When the keyboard's player 1 left first, the
  gamepad went back to player 1's place, and "Please reconnect #2 controller."
  stayed over the lobby for good: nothing could leave it. The gamepad now stays
  player 2's while player 2 is in the game, so their B leaves too.
- **Linux: a hint when Join Game > LAN finds nothing.** After 10 seconds with no
  game found, if a firewall is on (ufw, or firewalld), the list says that a
  firewall can hide LAN games and which ports README's "Playing over LAN" opens.
- **WAYPOINT SIZE** (Settings > HUD): the item waypoints' size, 50% to 100% in
  steps of 5, default 70%. In split screen it shrinks with the view; far items
  shrink gently (to 75% at 60 m). The distance is white in a dark outline and
  the timer outlined, neither smaller than 9 screen pixels at any size.
  Waypoint names are short (SHOTGUN, in the base's colour; a number only where
  the map has two of the item within 10 m; the power list keeps full names),
  and a waypoint steps aside, or fades, where a player's name is over a head.
- **13 free for all gametypes.** FFA AE ELIMINATION, PHANTOMS, ENDURANCE,
  ROCKETS, SNIPERS, JUGGERNAUT, REVERSE TAG, ACCUMULATION, STALKER, KING, CRAZY
  KING, RACE and RALLY: Halo's stock free for all modes on Arena Evolved's casual
  rules. They are added to your gametype list on the next start; gametypes you
  made or changed are left alone. Arena Evolved's gametypes are listed free
  for all first, then team. The gametype lists (PC and Xbox menus) now
have room for 128 entries instead of 100. The game's own limit is unchanged:
it keeps 100 saved files in all (gametypes, profiles) together with the 26
built-in gametypes in one list, so with the 61 seeded ones about 10 gametypes
of your own fit before the built-in ones at the end of the list are cut.
- **Merged ChupathingyCE 0.7.3e, OpenCE build-190 and OpenCE build-201:
  network version 28.** Plays online with OpenCE builds on network 28 (build-201 onward), both
  ways; ChupathingyCE 0.7.3e players join Arena Evolved's games (Arena Evolved
  does not join theirs). Hosts of an older version (OpenCE build-200 and
  earlier, DamnationCE 0.3.41 and 0.3.40, Arena Evolved 0.2.2-beta) are
  refused, and are told to update; their players are told the host is newer.
  - **From build-201:** a player still downloading a Custom Edition map is held
    out of the game (not spawned, not counted) until the download is done,
    then joins with the same checks as any late joiner; a machine that goes
    silent while downloading times out. Map sharing is hardened (OpenCE's
    hardening, taken ahead of its release): LAN players are reached only at
    addresses of the host's kind, the host takes map connections only from
    its game's machines, Windows device names are refused as map names, a
    download's part file grows piece by piece (an empty one is deleted), a
    player that only says it is downloading is not held for long, and a
    Custom Edition map whose models or structure take more than 128 MB of
    vertices is refused. A multiplayer map's first scripted BSP switch is
    kept (the host's game type picks the sky, no level reload). The flashlight and dynamic
    lights stay on in big matches (the Xbox turned them off past 4 / 13
    players or a few vehicles). A second weapon picked up while firing is
    readied. Bodies the host moves are no longer drawn floating or in walls.
    An overshield's drain no longer flashes as a hit. A `config.toml` with a
    section twice (which made the whole file unread) is joined and read again.
    Co-op: a large fight respawns you beside the group after 10 s. Higher
    limits for see-through surfaces, faster draws; Custom Edition text fits
    its letters.
  - **Custom Edition map sharing.** Join a game on a Custom Edition map you
    don't have and it downloads from the game's players (the host and the
    others, torrent-style), with the resource maps it needs, into `maps_ce`.
    The host shares by default (Server Setup > MAP SHARING: SHARE MAPS on,
    UPLOAD LIMIT 1 MB/s); every player helps by default (Settings > Network
    Setup > MAP SHARING: DOWNLOAD MAPS on, HELP SEND MAPS on, UPLOAD LIMIT
    256 KB/s). Shared maps in `maps_ce` and `custom_maps` are renamed for
    their hash (`hugeass.map` becomes `hugeass_0e2b3ee4.map`); the menus show
    the name without it. TCP port 5153 must be open on a LAN (README).
  - **Shields.** Settings > Video > GRAPHICS: SHIELD GLOW (shields light their
    surroundings as they flare) and GLOW INTENSITY; FOV AND VIEWMODELS: ARM
    SHIELDS (the flare on your first-person arms), LEGS (your legs in first
    person) and SHIELD COLOR (your flare in an armor color, only you see it).
    All off / default, as upstream has them.
  - The lobby countdown no longer starts over when a player joins or leaves.
  - Campaign pause: the rows 30 px apart, the box grown for SETTINGS.
  - Internet play with OpenCE's browser players (WebRTC); upstream's web
    build is in the tree, not an Arena Evolved download.
  - Fewer draws and GL calls; fixes (co-op stale players, vehicle homes,
    custom HUD digits, co-op elevators).

## 0.2.2-beta - 2026-10-11

Built on ChupathingyCE 0.7.1e and OpenCE build-177 (network version 25), as
0.2.1-beta: the two play online together. Nothing new goes over the network.

- **Linux download for Ubuntu and friends.** The Linux download now runs on
  Ubuntu-based distros (Ubuntu 22.04 and later, Zorin, Mint, Pop!_OS): it is
  built on an older base and includes SDL3. The build made on Arch Linux stays,
  as `-linux64-arch`, for Arch and other rolling distributions.
- **Mouse: MCC style.** Settings > Mouse Setup > MOUSE STYLE: CLASSIC (the
  default, as before) or MCC, which uses Halo: The Master Chief Collection's
  sensitivity number (0.1 to 10; the view turns number / 45 degrees per mouse
  count; 1.0 is about 1% above CS:GO at 1), with a ZOOMED and a VEHICLE
  SENSITIVITY SCALE. The first switch to MCC keeps your feel.
- **Hold to zoom.** Settings > Game Options > ZOOM: TOGGLE (the default, as
  before), HOLD (zoomed while held) or BOTH (a tap steps the level, a hold
  zooms until you let go). While zoom is held the mouse wheel steps the level
  (it does not switch weapons) and the controller's flashlight button steps it
  (it does not toggle the light); in HOLD a tap then a hold starts at the
  second level. ZOOM RESET: FIRST LEVEL (default) or LAST USED on that weapon.
- **Custom Edition maps with MCC's files.** Custom Edition maps need Halo PC's
  `bitmaps.map`, `sounds.map` and `loc.map`. AE finds your Steam install of
  Halo: The Master Chief Collection (Linux and Windows) and can read them from
  `halo1/maps/custom_edition`, where they are: it never copies or changes your
  MCC files. It asks the first time a map needs them (USE MCC FILES / NOT NOW /
  NEVER ASK AGAIN). Settings > MAP FILES: ASK / ON / OFF, the folder in use and
  BROWSE. Files in your own `maps_ce` folder always win. The folder stays on
  your PC (config and `debug.txt` only). On Windows, a Steam folder whose path
  has characters outside the system's code page is not found.
- **HUD settings and waypoint pictures.** Settings has a new HUD entry: HUD
  AREA, COMPACT HUD, SCOREBOARD FADE, the timers and SHORT MESSAGES moved there
  (your values are kept), plus WAYPOINTS: TEXT (as before), ICONS or BOTH (the
  default). The label is a centred stack, in a layout with Arena
  Evolved's colours: the distance in metres, the name, the picture, and while
  the item respawns its timer, all in the item's own colour (red or blue for a
  base's, else the HUD's), the distance and picture dimmer while it respawns.
  A weapon's picture is its own pickup picture, read from your map (nothing
  shipped; a map with none gets our burst in a badge); the overshield and the
  active camouflage have Arena Evolved's own glyphs in a filled hexagon. ICONS
  leaves out the name. Each Settings entry now shows its own picture, or none
  (no more "PLACE HOLDER" box).

## 0.2.1-beta - 2026-10-10

Built on ChupathingyCE 0.7.1e and OpenCE build-177 (network version 25). It
does not play online with 0.2.0-beta (network version 24): everyone updates.
Windows and Linux are offered as 64-bit builds only.

- Merged upstream: OpenCE build-167, ChupathingyCE 0.7.1e, OpenCE
  build-170 (network version 25), OpenCE build-174 and OpenCE build-177.
  - OpenCE build-167 (network version 24; the build-170 merge raises it to
    25). From upstream: voice chat (hold V to talk; Settings > Audio has
    VOICE CHAT, VOICE VOLUME and the output and input devices; the
    microphone stays closed until you first talk), votes to kick a player
    (right-click a player on the scoreboard; the host also gets Kick and Ban
    there), co-op's Server Setup options in screens of their own, Steam's
    on-screen keyboard for the menus' text fields, audio mixer and
    looping-sound fixes, glass and overshield drawing fixes and optional
    enhanced animations (`game.enhanced_animations`). The Screenshot key can
    now be rebound (Controls Setup > Actions) and its default is F10;
    recording moves to F9. Screenshots are still Arena Evolved's (PNG in
    `screenshots/`, every split-screen view).
  - ChupathingyCE 0.7.1e: Custom Edition maps made with MCC's tools whose
    bitmaps use its high-quality compression (BC7) now load and draw instead
    of being refused.
  - OpenCE build-170: **network version 25**. Plays with OpenCE build-169
    and later; no longer with ChupathingyCE 0.7.1e or Arena Evolved
    0.2.0-beta (version 24: a host of 24 is refused with "the host needs to
    update", and their players are told our host is newer). From upstream: a
    joining player sees others' flashlights as the host has them, Android
    touch controls with aim assist, a fix for starting on Windows 7, Custom
    Edition map fixes (pause menu centred, fewer than three vehicles, HUD
    sounds, linear bitmaps), memory leak fixes, and a latent-bug pass.
  - The game lists keep a host this build does not join (network version
    24, or one newer than this build) listed, dimmed, after the others:
    Online Games, and the PC menus' Server Browser, LAN and Direct Link
    lists. Its line says why (HOST NEEDS TO UPDATE (VERSION 24), or UPDATE
    THIS GAME TO JOIN for a newer host), and A or Enter on it shows the
    reason instead of trying to join. Online Games no longer hides hosts
    newer than this build.
  - The PC menus' merged setting rows and widened values now apply to touch
    only (upstream's #50): with a mouse, a click on a setting's label no
    longer changes its value (the mouse clicks the labels and values where
    CE's menus have them); a tap of a finger on the label still reaches the
    value.
  - OpenCE build-174 (network version still 25). From upstream: field of
    view and viewmodel settings (Settings > Video Setup > FOV AND
    VIEWMODELS: `display.fov`, `display.viewmodel_fov`,
    `display.viewmodel_visible`; the defaults keep the stock view), Video
    Setup's graphics rows on a GRAPHICS screen of their own (PERFORMANCE
    and POSITION are there too), high-res controller button icons in
    the menus, any controller drives the menus while one person plays, a
    saved profile, controls and all, is copied at once into every local
    player using it (split-screen players sharing a profile get each
    other's changes immediately), up to 32768 structure triangles a frame, co-op respawns beside the largest
    group of teammates, a profiling build (`configure.py --profile`). The
    campaign's pause SETTINGS is now upstream's code, with Arena Evolved's
    split-screen and co-op lists on top: SETTINGS sits before REVERT TO
    SAVED, its settings show only Controls, Gamepads, Mouse, Audio and Video
    Setup, and Gamepads' OK saves the profile at once.
  - OpenCE build-177 (network version still 25). From upstream: the
    high-res HUD draws the weapons' reticles from the PC HUD sheet's
    drawings that match the Xbox's exactly, and now also the rocket
    launcher's and the sniper rifle's (its 2x and 10x included); Android:
    the game starts on more devices whose Java runtime covers the memory
    it needs, and `memory_map.txt` says why when it cannot.
  - Zooming in no longer leaves colour noise along the top and left edges
    of the screen (and of a split-screen view). The scope's screen effect
    never drew the first row and column of pixels above 640x480; an old bug,
    in 0.2.0-beta and upstream too.
  - The campaign pause menu's SETTINGS screens no longer show the HUD (the
    ammo and shields) beside their titles: while they are up, that player's
    view draws no HUD (split screen: only their own view). The pause menu
    itself and a multiplayer game's pause keep the HUD.
- New logo, ORBIT (a band ring seen at an angle, amber and burnt orange),
  Arena Evolved's own drawing: it replaces the helmet as `halo.exe`'s icon,
  the window's icon, the macOS and Android app icons (Android's an adaptive
  icon with a themed, one-colour layer), and heads the README. On Windows
  the window now shows `halo.exe`'s own icon, with its small sizes drawn
  for them. The Linux download carries the icon as `arena-evolved.png`.
  Sources and exports: `port/assets/branding`, `tools/ae_logo.py`. The
  logo is not CC0 like the code: see `port/assets/branding/LICENSE.md`.

## 0.2.0-beta - 2026-10-09

Built on ChupathingyCE 0.7.1d and OpenCE build-157 (network version 24). It
does not play online with 0.1.0-beta (network version 20): everyone updates.
Windows and Linux are offered as 64-bit builds only.

### Added
- AE MENUS (`display.arena_menus`, off by default; `HALO_ARENA_MENUS`): a modern-style front end of our own, kept apart
  from the PC menus in `port/linux/game/ae_*.c` and `port/linux/src/ae_*.c`. With the
  flag off nothing changes. This first part holds the widgets (panels,
  rows, dialogs, pager, keyboard), their layout for one to four local
  players at 720p to 4K, button prompts that drop words before they run past
  the panel, the profile screens, a gallery of test screens, and the lobby
  (roster, MAP and GAME TYPE picks that carry into the match). Not yet a
  full replacement for the PC menus; try it with the flag on.
- Gametype tiers: the Arena Evolved casual set (with 2V2, PRACTICE,
  VANILLA and POWERUPS), special modes (SNIPERS, SHOTTY SNIPERS, SWAT,
  ROCKETS, SHOTGUNS, HEAVIES), AE COMP, FFA AE TRAINING and Halo 1: NHE's
  own 23 gametypes, seeded the first time you play. The lists, lobby and
  scoreboard show display names (TEAM AE SLAYER over the stored AE TEAM
  SLY), and your own gametypes may have a longer one. Seeded gametypes from
  earlier builds are updated in place (seed revision 7); ones you edited are
  kept as you made them, and each change is backed up first
  (`saved/playlists_backup`).
- Gametype options: item TIMERS levels (HUD, HUD + WAYPOINTS, LINE OF
  SIGHT; an item's waypoint goes off once it is picked up), the objective
  only in line of sight, DROP SECONDARY (CE / ALWAYS / ALWAYS EXCEPT POWER),
  NHE MODE (the mode a Halo 1: NHE map plays), NHE EXTRAS (everyone joins
  red, no team swap, the dead camera on you, the clock counting up), SPAWN
  HEAT allowed per gametype, and BALL MELEE (oddball: LETHAL, the carrier's
  melee kills in one hit). They travel in the gametype's flag bits and spare
  bytes: no network change; stock joiners play the host's rules (the indicators, such as
  timer waypoints, line-of-sight marks and the NHE EXTRAS camera and clock, need Arena Evolved on the
  joining machine).
- HALO 2 health uses HALO 2 timers: shields recharge 5 s after the last
  shield damage and fill in 2 s (never under fire); health refills in 5 s,
  starting 10 s after the last damage that reached it.
- Game start text (the gametype's name over the mode line), short spree
  messages, and the map's name on the post-game report.
- MATCH CLOCK LABELS (`display.match_clock_labels`, `HALO_MATCH_CLOCK_LABELS`;
  off by default, config only for now): a small heading over each line of
  the corner clock, TIME LEFT or ELAPSED (with BOTH, each line its own),
  under the power column.
- ENEMY NAME COLOR (Settings > Network Setup, under PLAYER NAME SIZE;
  `display.enemy_name_color`, `HALO_ENEMY_NAME_COLOR`): `"red"` shows
  enemies' names, the one under your reticle and those over heads, in red,
  as the Master Chief Collection's; `"classic"` (the default) shows them in
  the HUD's blue (the over-head enemy names were red before).
- The shotgun is a power item (a one-shot kill up close in CE): TIMERS'
  power column has its row (SHOTGUN, R/B SHOTGUN at both bases), TRAINING
  puts a labelled waypoint over its spawns, and the callouts say "shotgun in
  ten" and "shotgun is up" (Cori has the clips; a pack without them says
  "power weapons in ten" / "power weapons are up"). SHOTGUN AS POWER
  (`display.shotgun_power`, `HALO_SHOTGUN_POWER`, on by default, config
  only) set false makes it a weapon as any other again, from the next game.
- Screenshots and recordings: F9 saves the game's picture as a PNG in
  `screenshots/` beside `config.toml` ("SCREENSHOT SAVED" at the top right);
  F10 starts and stops a recording with the game's sound, an MP4 in
  `recordings/`, made by ffmpeg, which the game does not ship (next to the
  game, on the PATH, or `capture.ffmpeg_path`; without it F10 says
  "RECORDING NEEDS FFMPEG"). Recordings keep to real time at a fixed rate
  (`capture.record_fps`, 60 or 30) whatever the game's frame rate,
  `capture.record_quality` low / medium / high, and a red dot shows while
  recording (`capture.record_indicator`), never in the video; the game never
  waits for ffmpeg, and a recording whose ffmpeg fails stops at once (on
  Windows ffmpeg runs without a window). For tests: `HALO_RECORD_SECONDS`
  records that many seconds from the first frame of play, `HALO_RECORD_DIR`
  sets the folder, and `HALO_SCREENSHOT_FORMAT=png` writes the
  `HALO_SCREENSHOT_EVERY` frames as PNG (BMP stays the default). No settings
  screen yet.
- SPAWN HEAT (Settings > Game Options, under VOICE; `display.spawn_heat`,
  `HALO_SPAWN_HEAT`): with the gametype's TRAINING, the spawn markers are
  coloured by how likely each spawn is to be picked next, by CE's own spawn
  rules worked out on each machine (nothing is sent, the game's random
  numbers are untouched): MINE (the default) for your player, ENEMY for the
  other team (team games), OFF the plain green markers. Cold blue-grey to
  hot orange-red, the likeliest pulsing (all green, none pulsing, when the
  spawns that can be picked are about equally likely: the least likely at
  least 80% of the likeliest); dark red with a cross for a spawn that can't
  be picked now; the other team's CTF spawns faint. Markers and flashes fade
  as the camera comes within 4 units, to a fifth at 1.5 units, so the one
  underfoot doesn't cover the view. A ring
  flashes where a player really spawns, and debug.txt logs each spawn with
  the chance it had. Each split-screen view has its own.
- CALLOUT DETAIL (Settings > Game Options, under CALLOUTS;
  `game.callout_detail`, `HALO_CALLOUT_DETAIL`): MINIMAL says one line a
  wave of items spawning together and the first item's "is up", with no
  beeps and only the minutes and "thirty seconds left" of the clock;
  STANDARD is the calls as before; VERBOSE names every item of a wave
  ("rockets, sniper and overshield in ten") and says each one up in turn.
  Cori has the new lines: "power weapons", "power items" and "weapons and
  power items" in ten / are up, "and", "in ten" and "powerup is up".

### Changed
- Taken from open OpenCE pull requests #209 (a client's grenade shock waves
  are no longer refused: about half its grenade damage), #211 (a client no
  longer throws grenades it does not have right after spawning) and #210 (a
  player who used a teleporter no longer appears stuck on the pad they
  left); the next upstream merge already has them. AE tightened #209: the
  host takes a grenade's shock-wave report only after a real explosion of
  that same grenade type (an explosion paid as a rocket's or another
  weapon's licenses none).
- Merged ChupathingyCE 0.7.1d and OpenCE build-157.
  - Network version 24 (announced; hosts of 24 are joined): Arena
    Evolved plays with ChupathingyCE 0.7.1 and OpenCE build-149 and later
    both ways. Builds of an older version, Arena Evolved 0.1.0-beta among
    them, no longer join its games (their players are told the host is
    newer). It does not join their games either: a host below network
    version 24 is refused with "the host needs to update the game". Its wire ID is `ae-24a`.
  - Halo PC maps have folders of their own beside `maps`: `maps_ce` (Custom
    Edition), `maps_md` (HaloMD) and `maps_pc` (your Halo PC disc's, new).
    `maps/ce`, `md_maps` and OpenCE's `custom_maps` still play; the game
    moves nothing by default (`game.move_old_map_folders` is `"no"`; `"ask"`
    offers once to move the first two). A game
    on a Custom Edition map is named as OpenCE names it, so OpenCE players
    with the map join it.
  - Security (ChupathingyCE 0.7.1d): a downloaded map's scripts may call and
    set less, map strings are bounded and never a format string, a host's
    map name may not be a Windows device, a map's widgets may not run the
    menus' profile and settings functions, the Ogg Vorbis decoder hardened.
  - Delta Stats (the games you host sent to halo.milenko.org: kills with
    positions, accuracy, medals), on by default in ChupathingyCE, is OFF by
    default here: Settings > Network, SHARE HOSTED STATS
    (`network.report_events`). Crash reports, which ChupathingyCE's releases
    send, are off in every Arena Evolved build.
  - One player alone starts a system link, internet or split screen game as
    upstream has it; Arena Evolved's own rule is kept for the host's
    machine alone with several local players.
  - From OpenCE build-146 to build-157: the PC vehicle set (every vehicle
    the map places), oddball on maps with no ball spawn, every placed
    vehicle coming back, Server Setup starting at the most players, co-op's
    bringto bringing every player, stereo world sounds panned and
    reverberated, a 16 MB sound cache, sound tags from files
    (`audio.loose_sounds`, for those who make sounds), the weapon HUD's
    secondary magazine, exact health thresholds, hosting on machines up for
    more than 24.8 days, finer mouse sensitivity steps, recent errors on
    the halt screen.
  - OpenCE's own Custom Edition loader is no longer in the tree (as in
    ChupathingyCE 0.7.1): Custom Edition, HaloMD and Halo PC maps are
    ChupathingyCE's loader's, as before.
- TRAINING's waypoints: an item a map has twice on one side (or twice in
  the middle) is numbered, RED ROCKETS 1 and RED ROCKETS 2 on Boarding
  Action, in its label and in the power column when it spawns alone; and
  while a label shows the time to the spawn, the game's distance digits by
  its arrow are not drawn.
- Halo 1: NHE's maps: their own on-screen clock (their scripts' titles) is
  never drawn now. Arena Evolved's MATCH CLOCK takes its place, laid out as
  on any map with the power column over it, and MATCH CLOCK OFF shows no
  clock (it used to leave NHE's, which sat where the power column goes in
  split screen). Their Cortana talking timer, its beeps and their 3-2-1
  countdown stay.
- Split screen: every view has its own safe area, 7.5% of its own height in
  from its top and foot and 7.5% of its own width in from its sides (the
  share the title-safe frame takes of one view), and the camera aims through
  its middle. The reticle and aim now sit at the centre of each half and
  quarter (they were 16 lines low or high in halves and 29.5 units off to the
  side in quarters, about 36 and 66 pixels at 1080p), and the HUD is laid out
  the same in every half and every quarter, upper and lower, left and right.
  The view shows the world at half of one view's scale (2% closer than
  before). One view is unchanged.
- The power list (TIMERS, TRAINING) is a column stacked over the match clock
  in the bottom right corner of every view: two aligned columns, NAME and
  TIME, the times flush right on the clock's right edge, the soonest at the
  foot; an item at both bases on one line ("R/B SNIPER", R and B in the
  bases' colours); at most four lines (the three soonest and "+N"); a line
  ten seconds from its spawn or nearer drawn brighter; hidden while that
  view's scoreboard shows (the clock stays), so a 16-player board never meets
  it. `display.power_list` (`HALO_POWER_LIST`) `"top_left"` keeps the single
  line in the top left corner with one view.
- The match clock's digits are tabular (each in a cell as wide as the widest
  digit), so it no longer shifts sideways as the seconds tick; the power
  column's times use the same cells, their colons in one line.
- Gametype names: AE SLAYER is now AE FFA SLAY and AE ODDBALL is AE FFA
  BALL, so the free for all gametypes say so (the other Arena Evolved ones
  are team games). On a save that has them, the old ones are renamed in
  place while they are as they were seeded; one you changed is kept and the
  new one added beside it, and one you deleted stays deleted.
- The gametype lists (the PC menus' and split screen's) show the custom
  gametypes in order: the Arena Evolved set, then the NHE set, then your
  own, each alphabetical; the built-in gametypes keep their order.
- Callout timing: the items' calls are planned before the clock's, so an
  item alone is called on its 10-second mark and is up on its spawn's tick
  (they were up to 6.7 seconds early and 2 to 4.5 seconds late, moved
  around the clock's "ten" and minute calls); a wave starts early enough
  to end by its 10-second mark; the clock's "ten" gives way to an item's
  call due then, and the minute comes after the spawn's "is up". An OS/CAMO
  spot's item is said up as soon as it is seen, else "powerup is up" half
  a second on (it was left out). Items spawning more often than every 10
  seconds are no longer said up.
- In a match, one player at a time edits a profile from the pause menu's
  SETTINGS: another player's SETTINGS shows "PLAYER n IS EDITING" with
  GAMEPADS and CHANGE COLOR dimmed until that player is done, and players 2
  to 4 without a profile get "NO PROFILE" (they no longer edit player 1's).
  CHANGE COLOR says the colour is used from the next time you join a game.
- Multiplayer pause screens (PC menus): B or Back closes only the pressing
  player's pause, not every player's.
- The network test's quick launch gives each local player the last-used
  profile, so their controller layouts apply.
- Merged OpenCE build-145 and the commit after it: the desktop builds'
  memory window is 512 MB with a 256 MB texture cache (was 128 MB), for the
  biggest community maps' textures; map loading hardened against hostile
  maps (resampling overflow, script constants' types, a map's script
  source never compiled again: a map whose scripts do not load plays
  without them, every map's model index buffers and lightmaps checked);
  a client joining a game on a map it lacks is told which and where to copy
  it (the error text wraps to its dialog). OpenCE's own Halo Custom Edition
  maps' loader and lists (custom_maps\<name>, CUSTOM SINGLEPLAYER and
  CUSTOM MULTIPLAYER) are not built into Arena Evolved: its Custom Edition
  and HaloMD maps stay ChupathingyCE's, as <file>@ce and <file>@md from
  maps/ce and md_maps, with the multiplayer maps as [CE] and [MD]; the Map
  screen's chooser offers SINGLEPLAYER and MULTIPLAYER. `map_validate` also
  checks Custom Edition maps the way OpenCE's loader reads them (a tool
  only: the game does not use that loader). Network: OpenCE build-145's
  version 22 changes no message, only the name its hosts give their Custom
  Edition maps; Arena Evolved still announces 20 and now joins hosts of 11
  to 22, OpenCE build-145's on the game's own maps (on one of its Custom
  Edition maps the player is told what it is and the game is left).
- Merged OpenCE build-140..144: network co-op's campaign has the
  scoreboard (names and pings), a respawn starts behind its teammate, a
  gate one player passes (a script waiting on a trigger volume) brings the
  rest of the team, and only the host's crossing of a loading zone switches
  the BSP (the team comes to the host; a client on a loading zone is told
  it waits for the host); killing blows reach every client (sent again
  reliably) and a body come to rest is sent three times, so none hangs in
  the air; a player joining a game in progress starts at zero; the host's
  garbage collection no longer runs every tick in network co-op; a third
  hardening round (what another machine sends, checkpoints and cores
  checked against the game state as made before they are taken, a map
  whose header names another map refused, `loading.tga` read only as the
  loading screen's picture, a broken lights array survived and reported,
  `debug.network_corrupt` to test it); and fewer GL calls (a sampler object
  for each sampler state, a vertex array object for each vertex layout,
  the changed texture units bound in one call, the water's mip texture
  rebuilt only when a level changed, visibility tests read on the CPU no
  longer stalling). Network: OpenCE build-141 raised its version to 21,
  which is additive between 20 and 21 (NETCODE.md), so Arena Evolved still
  announces 20, which ChupathingyCE 0.7.0b joins, and now joins hosts of
  11 to 21, OpenCE build-141 to build-144's included; their clients, which
  join only their own version, don't join Arena Evolved's. A client's new
  check of the map's name takes a Custom Edition or HaloMD map's
  (`<file>@ce`, `<file>@md`), so their games still join. macOS keeps
  pointing each attribute and binding each texture unit on its own, as
  OpenGL 4.1 has neither vertex attribute binding nor multi-bind.
- Merged ChupathingyCE 0.7.0b. Network: Arena Evolved now announces
  version 20, as ChupathingyCE 0.7.0b and OpenCE build-133..139 do, and
  joins hosts of 11 to 20, so those builds and Arena Evolved join each
  other's games both ways; ChupathingyCE 0.6.8b and OpenCE build-129..131
  (18) no longer join Arena Evolved's hosts. Every public listing,
  a game with a password's and its tombstone too, is version 20 (this
  replaces the version 18 and the listings labelled by their layout of the
  entries below). A game with a password's invite still never goes to the
  game list's site. Delta, ChupathingyCE's network family, comes with it:
  Delta Peer, messages beside the game's between the machines of a game
  (UDP, the game's port + 10: 5160): each machine's platform and its
  player limits, its build ("Arena Evolved 0.1.0-beta"), and its player ID
  only with `network.share_profile`; it never decides game state, and
  `network.protocol = "opence"` turns Delta Peer off. Arena Evolved's host
  never lets a HELLO replace a machine's Delta session while it stays in
  the game (another device behind the same address could otherwise take it
  over: NETCODE.md, "Known Delta Peer limitations"). A game with a
  password's invite is read with its password at once, so one set
  meanwhile can't let its new invite reach the game list. ChupathingyCE's
  signed table of the network versions to announce and join does not
  apply to Arena Evolved: it has its own wire ID (`ae-20a`, which those
  tables have no row for), so its numbers stay 20 and 11 to 20 and no such
  table turns any of its Delta capabilities off; and it is not fetched
  unless `network.legacy_table_fetch` is turned on (off by default;
  `network.legacy_table` still sets a table by hand). The log's lines
  start `arena-evolved: `, and the game's requests say ArenaEvolved (user
  agents). Also: a dedicated server's
  game says so in the Server Browser's Rules line; the log starts with the
  build's identity (Arena Evolved's name, version, commit, platform and
  upstream base) and the network numbers; `audio.resampling` ("sinc", or
  "linear" as before OpenCE's build 130); muffling off with the reverb;
  Halo PC maps in the maps folder explained at start instead of a blue
  screen; keyboard crouch-walking, and Controls Setup's keys by the
  keyboard's own labels; a deleted profile's name can be used again; the
  PC menus' Settings on a new install makes a profile; a network game's
  pause menu no longer moves its player with the controller that works
  it; a Custom Edition map's script data checked as Halo PC wrote it; a
  banned machine's join refused as banned; the Windows build starts on
  Windows 7.
- Merged OpenCE build-139: a map's tags are checked against a schema of
  their groups before the game uses them, and each structure bsp as it
  loads; a map whose blocks lie outside its tags is refused, smaller
  problems are corrected and written to debug.txt
  (`build/linux/map_validate [--strict] map.map...` runs the same checks
  without the game). A map's scripts may call only the script functions a
  map needs: one that calls a refused one (files, saved state, the
  console, debugging, cheats, map switching, the network, player settings)
  does not run. A third hardening round (AI, caches, cutscenes, recorded
  animations). The maps that played before still play, with their scripts:
  Custom Edition maps are checked as before, not by the Xbox schema; Halo
  1: NHE's maps load, corrected (mostly their tags' parent groups); CE+ X's
  ui.map, which holds bytes that are the same once for several tags, is
  accepted (a mod's maps only: every other map is refused for such bytes,
  as upstream's check does) where those bytes are the same structure, or no runtime value of
  either and unchanged by the check; Halo PC's script functions and globals
  that Custom Edition maps call stay allowed, a Custom Edition map's
  scripts may also set rasterizer_wireframe (H2_Zanzibar's does; no other
  global a map may not set, and the number of players a map starts with is
  never more than four), and the main menu's scripts (ui.map's) may
  switch maps and flush the caches (CE+ X's menu does). NHE's Prisoner Bots
  (a10, which crashed when hosted before) calls map_reset, which is
  refused. Network version and messages unchanged by it.
- Merged OpenCE build-133..138: password-protected public lobbies (Server
  Setup's PASSWORD for a PUBLIC internet game; the Server Browser shows a
  lock and asks for the password, which opens the listed invite; an invite
  link still joins without it), the server browser's lock icon, the profile
  settings' picture of the profile's gamepad layout on GAMEPADS (the Xbox's
  five button settings; Arena Evolved's own layouts show the controller as
  before, and ABOUT keeps its picture), the port's
  own zlib for the maps', menus' and HUD's data, dynamic-light storage
  fixed, and a second hardening round (models, animations, effects, sounds,
  scripts and network messages checked; a host spends at most 10 ms a frame
  on each machine's messages). Server Setup's rows are 23 apart (was 25) for
  its twelve places. Windows crash reports (OpenCE's Sentry) are off in
  every Arena Evolved build, HALO_CRASH_REPORTS_ANY_BUILD included: no
  minidump, no question, nothing sent (the crash's lines still go to
  debug.txt).
  Network: Arena Evolved still announces version 18 (so ChupathingyCE 0.6.8b
  and OpenCE build-129..131 join its hosts) and now joins hosts of 11 to 20,
  OpenCE build-132..138's included (19 and 20 are additive). A public
  listing's version states its layout: a game with a password is listed as
  20, which browsers of 18 skip, every other game as 18. OpenCE
  build-132..138 join only their own version, so they do not join Arena
  Evolved's hosts; OpenCE build-138's Server Browser shows Arena Evolved's
  games with a password, but its players cannot join them. A game with a
  password's invite is never sent to the game list's site
  (`network.browser_url`): not listed, not claimed after the game, not in a
  joined game's report.
- Merged OpenCE build-129..132: maps' and the network's input checked
  before it is trusted (a damaged map or message is refused, not followed);
  anti-aliasing (Settings > Video ANTI-ALIASING: FXAA, SMAA, SSAA 2X, MSAA
  2X/4X/8X, `display.anti_aliasing`), PER-PIXEL LIGHTING
  (`display.per_pixel_lighting`) and SHADOW RESOLUTION
  (`display.shadow_resolution`); the audio's I3DL2 reverb and muffled sounds
  behind walls (Settings > Audio REVERB, `audio.reverb`), a resampler with a
  windowed sinc, a limiter, sound distances and Xbox ADPCM decoding fixed;
  New Game's multiplayer maps played alone; co-op's PLAYER COLLISIONS in
  Server Setup (`network.coop_player_collisions`). Settings > Video's rows
  are closer together (20, not 25) for its fourteen places. The callouts'
  voice is mixed dry (not reverberated) and goes through the new limiter.
  Network version stays 18, ChupathingyCE's: OpenCE build-132 announces 19
  and joins only 19, so it does not play with this version until
  ChupathingyCE follows it (build-129 to build-131 do).
- Merged ChupathingyCE's main (its 0.6.8b): network version 18, as OpenCE's
  build-129. Network version 18 is announced; hosts of versions 11 through
  18 can be joined (ChupathingyCE 0.6.8b and OpenCE build-129 to build-131
  host 18).

### Fixed
- Point-blank shots register with NO SPREAD on (NHE or FULL): a shot from
  touching range (a sniper rifle's unzoomed headshot, say) started inside or
  past the target and often missed it; it now starts at the player's eye
  when a unit is in the way. NO SPREAD OFF keeps CE's behaviour.
- Linux: Alt+F4 quits, as closing the window does (a fullscreen game's
  keyboard grab kept the desktop's shortcut from reaching it).
- No red "event handler function failed" line after saving SETTINGS.
- Halo 1: NHE's maps and Custom Edition maps load again past the merged
  map checks (NHE's ui, a10 and atlas maps end a little short of their
  header's size; NHE Blood Gulch's scripts sit 2 bytes off alignment; CE
  maps' scripts are checked against the CE tag cache).

## 0.1.0-beta - 2026-10-06

Arena Evolved's first pre-release, built on ChupathingyCE 0.7.0b and OpenCE
build-139: tagged v0.1.0-beta and published as a pre-release on 2026-10-06.
The Unreleased entries above came after it; the entries below were first
made on ChupathingyCE 0.6.7b and OpenCE build-128.

### Changed
- Arena Evolved has its own name and version: the window's title, the
  dialogs and the start-up log say "Halo CE: Arena Evolved 0.1.0-beta" (the
  log also names the upstream base), and the downloads are
  `arena-evolved-<platform>-<configuration>`. Save folders, `config.toml`
  and network play are unchanged, and it still plays with OpenCE and
  ChupathingyCE of the same network version.
- The self-updater is off: no build of Arena Evolved looks for, offers or
  installs a new version (and never a ChupathingyCE one). New versions are
  on the Releases page.

### Added
- MULTIPLAYER GAME TIMER (Settings > Game Options, `display.match_clock`)
  has a fourth value, BOTH (`both`): the corner clock shows the time
  remaining where it always is, with the time elapsed smaller (0.7 of it)
  directly above it, right-aligned to the same edge; with no time limit, the
  time elapsed alone. Help: "Display the time remaining, with the time
  elapsed above it."

- ARENA OPTIONS has a TIME LIMIT row, first: NONE or 10, 15, 20, 25, 30 or
  45 MINUTES, the Halo PC gametype screens' own choices, for the same
  setting. Its description in the gametype editor and Server Setup says so.
- TRAINING waypoints are smaller: the arrows (and their distances) at 60% of the game's own nav points, which are unchanged, and the labels'
  text at 0.65 scale. An arrow whose label found no clear place now keeps one by the arrow, instead of going unlabelled.
- CAMPAIGN TIMER (Settings > Game Options, `display.campaign_timer`, off by
  default): an MCC-style clock of the time played on a campaign level, drawn
  where the match clock is (bottom right, lined up with the motion sensor).
  Game time: stopped in the pause menu, the cutscenes counted (hidden while
  they play); a revert does not take time back; a new or restarted level
  starts at 0:00, a resumed saved game at its time. Game Options' rows are
  closer together (26, not 30) to fit it above the help line.
- The Cori beta voice pack ships with every build (`port/assets/voices/cori`,
  76 clips, made with Piper and the public-domain en_GB-cori-high voice,
  released CC0; credits in its folder). Every build copies it beside the game
  as `voices/` (linux, linux64, windows, windows64, macOS next to the bundle
  and in the release folders; not yet Android's APK). Its builder, picked
  takes and beeps are in `tools/voices/` (optional).

### Changed
- One text size per view for all of Arena Evolved's HUD text: the power
  list, TRAINING's waypoint labels (and their distances and arrows), BOTH's
  time played and the performance overlay (in the first view) are drawn at
  the view's text scale, 0.7 of the HUD's smaller font in one view and
  smaller in a smaller view (about 0.6 in half the screen, 0.53 in a
  quarter); the clock is a step larger by the same rule (0.9 in one view).
  The overlay was 0.8 and the waypoint labels 0.65 in every view. The
  overlay keeps its colours (yellow under 60 FPS, red under 30); at the top
  left the power list stacks under it, at the top right it is alone.
- The power list's line at the foot of a split-screen view sits on the
  clock's baseline (the motion sensor's foot) in every view, upper and
  lower (the lower views had it at the screen's bottom edge, under their
  clock), and stops two of the clock's digits short of the clock's left
  edge (the wider of BOTH's lines), made smaller to fit rather than crowd it.
- With two views, the power list is drawn as with three or four: the grouped
  line at the foot of each view, centred between the motion sensor and the
  clock, the same in the upper and the lower view (it was over the ammo in
  the upper view and under it in the lower). One view keeps it in the top
  left corner.
- The scoreboard no longer shows the PLAYED / LEFT times: it is back to the
  stock layout (title, headings, rows) in every view, one column or two. The
  match clock is the corner clock alone.
- `debug.test_input`'s scripted menu presses (`menu:`) are held 250 ms of
  their second, not 150, so that a slow frame (a test run at a low priority)
  does not miss one.
- ARENA OPTIONS' TIME LIMIT has finer steps and an hour: NONE, 1 to 10
  minutes by one, then 12, 15, 20, 25, 30, 45 and 60 (the Halo PC gametype
  screens' own TIME LIMIT rows keep their choices). A gametype's time limit
  that is none of them is still kept unless the row is moved.
- Settings > Game Options' MATCH CLOCK row is MULTIPLAYER GAME TIMER, as in
  the Master Chief Collection: OFF, TIME REMAINING or TIME ELAPSED (the same
  `display.match_clock` values: off, down, up), with the Collection's help
  for each value ("Display the time remaining until the game ends."). The
  screen's spinners are wider to fit. A settings screen's row can now have a
  help line for each of its values.
- The power list (TIMERS and TRAINING, "SNIPER 0:22   CAMO 0:52") moves:
  with one or two players it is small, in the top left corner of each view
  (under the performance overlay when that is at the top left, clear of the
  ammo and grenade display: under it in a lower split-screen view, which
  moves the HUD's messages down under the list); with three or four players
  every view has the short grouped line ("0:21 R/B SNIPER OS   0:51 ROCKETS")
  at its foot, between the motion sensor and the clock. A line too long for
  its room is grouped, then made smaller; entries are no longer left off
  (only at the smallest size, as a last resort).
- TRAINING's waypoints (arrows and labels) are hidden in a view while its
  scoreboard shows, so they no longer draw over the scoreboard's text; the
  other views keep theirs.
- The scoreboard's times ("2:25 PLAYED · 7:35 LEFT", "PLAYED" alone without
  a time limit) keep a line of their own directly under the title in every
  view, centred over the table, in the title's font and grey (they were
  right-aligned, in the HUD's blue). A view too narrow for the whole line shortens it
  ("2:25 · 7:35 LEFT", then "7:35 LEFT"), chosen by its length so that it
  does not change while the scoreboard is open.
- Merged OpenCE build-126..128 and ChupathingyCE 0.6.7b: co-op's triggers,
  cutscenes and failed missions work for every player, a client waits on
  its floor for the host's BSP, extra enemies spread onto free ground,
  glass and destructible scenery break the same on every machine, a client
  never reverts its game on its own. Network version 17 is announced; hosts
  of versions 11 through 17 can be joined (OpenCE build-128 and
  ChupathingyCE 0.6.7b host 17 and join only 17).
- Merged ChupathingyCE's main (its 0.6.6b): Halo PC / Custom Edition maps'
  compatibility sweep, protected maps among them; the dedicated server's
  commands, console, control API and web admin page; brokers.txt built in;
  `debug.solo_game`; its Delta docs and network version table. Network
  version 16 is announced; hosts of versions 11 through 16 can be joined
  (OpenCE build-76 and later, ChupathingyCE).
- Merged OpenCE build-113..125 and the commit after it: online co-op, the
  campaign played together over LAN and the internet (host a game, choose
  SINGLEPLAYER on the Map screen, then a level and its difficulty), with
  co-op's later fixes (every
  machine on the host's BSP, doors and elevators, Flood, dropships,
  allegiances, vehicles destroyed by the host), Server Setup's co-op
  FRIENDLY FIRE and EXTRA ENEMIES, a kick command, New Game's and the Map
  screen's SINGLEPLAYER / MULTIPLAYER chooser, room for more than 256
  actors, and (the commit after build-125) much faster frames with many
  enemies. Network version 16. Co-op's Server Setup hides ARENA OPTIONS with
  the other gametype rows.
- The gametype editor's OK keeps a setting whose value is not one of its
  spinner's choices (a 60-minute time limit from another gametype file, say)
  unless that spinner was moved, instead of rounding it to the nearest choice.
- MATCH CLOCK and CAMPAIGN TIMER: the clock's right edge lines up with the
  right end of the shield and health meters' bar in the top right corner (the
  part of the meter's bitmap that shows, so split screen's smaller meters and
  HUD AREA / COMPACT HUD too), its foot still level with the motion sensor's
  "15m". It is drawn at the Master Chief Collection's size (digits about 20
  pixels tall at 1080p) instead of four fifths of the HUD font. With no meters
  drawn it still lines up with the motion sensor.
- The full-screen scoreboard shows its times ("1:33 PLAYED · 8:27 LEFT") at
  the end of the title's row, right-aligned to the panel, when it has two
  columns, instead of on a row of their own. A one-column scoreboard keeps them
  on their own row (always, so they do not move as the score changes), which
  now comes from the margin under the column: a 16-player free-for-all no
  longer pushes its last player into a second column. Split-screen views keep
  the times on their own row.
- TRAINING's spawn markers find their floor on scenery and machines too
  (crates, platforms, bridges), not only the map's structure, so a spawn on
  one has its ring on top, not inside it (on the stock maps: a spawn on a
  flag base on Hang 'Em High and on Prisoner). Bipeds, vehicles, items and
  projectiles are still ignored; the ray stays 0.5 over to 1 under the spawn.
- PRE-GAME COUNTDOWN: a button pressed during it, other than SWITCH WEAPON
  (Y, still kept and taken as it ends, as Halo 1: NHE's), does nothing until
  it is let go of, even after the countdown: a zoom, a pickup or reload, a
  grenade switch or a trigger held through the end no longer act at its
  last tick. The keyboard's reload key is held back with X.
- `game.callout_voice` defaults to `cori` (CALLOUTS stays off by default). NHE's
  imported voice remains an option.
- CALLOUTS: items spawning together are called together when the voice pack
  has the line, before the separate calls: an overshield and a camo,
  `overshield_camo_in_ten` and `overshield_camo_up`; three items or more,
  `powerups_in_ten`, then each one's "is up". Items called with their side
  (`red_sniper`) keep their own calls. Blood Gulch's mixed spawn is
  `overshield_or_camo_in_ten`, and at the spawn the item it really spawned
  is up (waited for up to a second, else not called). Calls that do not
  fit back to back go around the clock's; if they still do not fit, the
  items at both bases lose their sides. A pack without these lines (NHE's)
  makes the calls it has, as before.
- Only TRAINING and CALLOUTS look for the item Blood Gulch's mixed spawn
  made; other games no longer walk the map's objects for it.
- TRAINING's waypoints are labelled: the item and the time to its spawn
  ("OVERSHIELD 0:08"), the item alone once it is on the map. Labels keep
  clear of the arrows, their distances, the power list, the clock and each
  other, moving at most two lines; arrows together at the view's edge share
  one list beside them, and labels with the same time share it ("0:07
  ROCKETS · OS/CAMO · RED SNIPER"). Blood Gulch's mixed spawn reads OS/CAMO
  until it spawns, then OVERSHIELD or CAMO (on a joined machine too). Labels
  are red or blue for an item at a team's base (nearer both teams' CTF
  flags, else their player spawns; bases too close together give no sides),
  the HUD's colour in the middle. An item at both bases is named with its
  side, RED SNIPER / BLUE SNIPER, in the power list too; a power list too
  long for its line gives each shared time once ("0:10 OS/CAMO ROCKETS R/B
  SNIPER OS"). Its 10-second callout is `red_<item>` / `blue_<item>` when
  the voice pack has both (Boarding Action's red and blue rockets).
- CALLOUTS: item calls in any gametype (no longer only with TIMERS or
  TRAINING). A voice pack may have a beep per moment (`beep_minute`,
  `beep_tick` at :20/:30/:40, `beep_item` before item calls; each falls back
  to `beep`), "<item> in ten" clips for the 10-second calls and "<item> is
  up" clips said at each spawn. Calls are planned ahead from the clips'
  lengths: an item's call that would meet the clock's "ten" (or another
  call) moves earlier, items spawning together are called back to back,
  and none is dropped at :50. A VOICE that is no folder falls back to the
  first in `voices/`; packs only in the mod's `voices/` are listed; the clip
  playing stops when the game ends or pauses or CALLOUTS turns off, which
  also frees the clips; a rejected WAV's log says why.

### Added
- CALLOUTS (Settings > Game Options, `game.callouts`): spoken callouts in
  multiplayer, as Halo 1: NHE's voice timer says them. ITEMS: each power
  item's name (rockets, sniper, overshield, camo) 10 seconds before it
  spawns, from its real spawn time on any map, and "five" to "one" before
  the rockets. ITEMS + CLOCK adds
  NHE's talking timer: "N minutes" each minute, "thirty seconds left",
  "twenty seconds", "ten" to "one" before each minute, and its beeps. One
  call at a time, the items' first. Silent on Halo 1: NHE's maps, during
  the PRE-GAME COUNTDOWN and after the game. VOICE (`game.callout_voice`)
  picks a folder of `voices/`; for now the only voice is the player's own
  import of NHE's clips (`tools/import_nhe_voice.py`), not shipped.
- HUD AREA (Settings > Game Options, `display.hud_area`): FULL, 16:9 or 4:3.
  On a wider screen, 16:9 or 4:3 keeps the whole HUD (meters, motion sensor,
  ammo, messages, scoreboard, postgame screens, match clock, power list,
  off-screen waypoint arrows) in a part of the screen of that shape at its
  middle; split screen views' outer sides move in. The view stays wide.
- COMPACT HUD (Settings > Game Options, `display.compact_hud`): with one
  player, the game's smaller split-screen HUD (meters, motion sensor,
  messages). The reticle stays full size.
- SCOREBOARD FADE (Settings > Game Options, `display.scoreboard_fade`): the
  scoreboard fades in and out INSTANT, FAST (0.25 s), NORMAL (0.5 s, as
  before) or SLOW (1 s).
- TRAINING (indicator options) shows a waypoint over each power item (rockets,
  sniper rifle, overshield, camo) from 10 seconds before it spawns to 20
  seconds after, as Halo 1: NHE's Training did, and green markers on the floor
  at the player spawns the gametype uses (within 25 units, hidden behind
  walls). Off on Halo 1: NHE's own maps, which draw their own.
- NO SPREAD has three levels: OFF, NHE (as before) and FULL, where every
  pistol and sniper rifle shot goes exactly where you aim, held fire too (no
  bloom). Every Arena Evolved gametype has FULL; the Halo 1: NHE-style ones
  keep NHE.
- Arena Evolved PRO gametypes: AE PRO FFA, AE PRO TS, AE PRO CTF, AE PRO KING
  and AE PRO BALL (5-second respawn and suicide penalty, no motion sensor but
  in FFA, no TIMERS; slayers without a time limit, the others 15 minutes).
- Arena Evolved 2V2 gametypes: AE 2V2 SLY (25 kills), AE 2V2 CTF, AE 2V2 KING
  and AE 2V2 BALL (team oddball), with the casual rules; seeded into existing
  saves too. (A gametype cannot hold a player limit: set 4 on the host.)
- The log names each gametype seeded and its settings.
- The scoreboard shows the time played and the time left ("1:33 PLAYED ·
  8:27 LEFT", or just the time played with no time limit) on a row under its
  title.
- The "game rules" line in `debug.txt` gives the gametype's time limit.

### Changed
- The Arena Evolved casual gametypes have a 15-minute time limit, the TIMERS
  and the motion sensor; AE SLAYER plays to 25 kills, AE KING and AE ODDBALL
  to 5 minutes held.
- NHE 1V1, NHE 2V2 TS, NHE CTF and NHE POWERUP play Beach LAN 15's rules:
  5-second respawn and suicide penalty, no motion sensor, no time limit; NHE
  1V1 plays to 25 kills, and NHE 1V1, NHE 2V2 TS and NHE CTF are NHE & Timer
  (the warthog vehicle set) instead of Timer Only.
- These apply to gametypes seeded from now on: a save root that already has
  them keeps its own (delete them and the record file to seed them again).
- The host enforces the PRE-GAME COUNTDOWN for every player: a player on a
  build without it (OpenCE, ChupathingyCE) can no longer move off their spawn
  or land hits before it ends.
- The match clock lines up with the motion sensor: as far from the right edge
  as the sensor is from the left, level with its "15m".
- With one view, the TIMERS power list sits in the top corner opposite the
  performance overlay again, and moves below the overlay only when the two
  would overlap.
- NO SPREAD's help says exactly what it does: the pistol's first shot from
  rest and the sniper rifle's unzoomed shots go where you aim.
- The time left in the scoreboard's title reads M:SS, as the clock does.

### Removed
- Split Screen from the PC menus' Multiplayer (it opened the Xbox's split
  screen screens): a lobby's ADD PLAYER (or another controller's START) adds
  split-screen players to System Link and online games, as upstream's menus do.

### Fixed
- Split screen: a player's pause > SETTINGS (the PC menus' profile and
  settings screens) ran off the bottom of their view, drawn at full-screen
  size in it. With two players the screens are now drawn at half size in the
  player's half, centred (shape kept; the dim covers the whole half); with
  three or four players they are drawn over the whole screen, after the
  views, one player's at a time (the lowest player's; another player's is
  drawn smaller in their own view, under it). One player's menus and the Xbox pause screens are unchanged.
  (Automated tests: `debug.test_input` menu presses can name another
  controller, `2:start`.)
- Pause > SETTINGS > profile > RENAME in a match crashed the game: the Xbox
  virtual keyboard's tags live in ui.map, which a match has not loaded. The
  keyboard now refuses to open (and does nothing) when its tags are not
  loaded, and RENAME is hidden in the in-game pause SETTINGS (it stays in the
  main menu's).
- The TIMERS power list no longer stays on screen over the end of game.
- The dedicated server builds again (it lacked the Video settings' resolution
  lists' platform calls).
- No crash when a gametype list is the first screen to open after start-up
  (two threads made the first-time gametypes at once).
- The built-in Team Oddball no longer picks up random gametype options: its
  settings were built on uninitialised memory.
- Halo 1: NHE's start countdown ("3...", "2...", "1...") is centred on wide
  screens again, not pushed to the right.
- The match clock no longer shows over Halo 1: NHE's own countdown.
- A title that starts with blank lines is no longer cut off with one view;
  the cut that removes the second copy of a split-screen title applies only on
  Halo 1: NHE's maps.
- The "game rules" log line names Halo 1: NHE's maps correctly.

## 2026-10-05

### Added
- ARENA OPTIONS, a gametype screen of its own (in the gametype editor and in
  Server Setup) with FALL DAMAGE, HEALTH, NO SPREAD, PRE-GAME COUNTDOWN and
  PRACTICE MODE. Player Options is back to the stock screen.
- NO SPREAD: the pistol's first shot and the sniper rifle's unzoomed shots go
  exactly where you aim, as in Halo 1: NHE.
- PRACTICE MODE: every weapon and powerup respawns every 30 seconds, and the
  item timers follow it.
- PRE-GAME COUNTDOWN: a 3, 2, 1 on a black screen starts the game; you can
  look around but not move, fire or throw, and a weapon switch is kept for
  when it ends.
- MATCH CLOCK (Settings > Game Options: OFF, COUNT DOWN, COUNT UP): an
  MCC-style clock in the bottom right corner of each view and on the
  scoreboard. On Halo 1: NHE's maps it replaces their own clock.

### Changed
- The Arena Evolved and Halo 1: NHE-style gametypes have NO SPREAD and the
  PRE-GAME COUNTDOWN on (NHE VANILLA has neither; PRACTICE has NO SPREAD and
  PRACTICE MODE, without the countdown).
- The TIMERS power list shows the item spawns only (the clock is its own
  setting), and in split screen sits in the margin above or below each view's
  HUD.
- The split-screen scoreboard is centred in its view.
- The README describes Halo CE: Arena Evolved.

### Fixed
- A Halo 1: NHE clock title is drawn once with one view, not twice.

## 2026-10-04

### Added
- Split screen in network games, and a network game you can start alone.
- The Anniversary and Master Chief Collection button layouts, including
  Universal Reclaimer, Zoom & Shoot, Bump & Jump and Green Fingers.
- Split Screen in the PC menus' Multiplayer.
- A performance overlay (Settings > Video > PERFORMANCE: off, FPS, minimal,
  full; top left or top right), in the HUD's style.
- Mods (Settings > Game Options > MOD): play a folder of `mods/` over the
  stock maps.
- SETTINGS in the campaign's pause menu, for each split-screen player's own
  profile.
- FALL DAMAGE and HEALTH (CLASSIC, REACH, HALO 2, HALO 3) gametype options,
  and campaign versions in Settings > Game Options.
- TIMERS and TRAINING (indicator options): the power items' next spawns and
  training aids.
- The Arena Evolved and Halo 1: NHE-style gametypes, ready in the gametype
  list.
- Xbox community maps (the v5 map pack format) and Halo 1: NHE's maps, played
  as a mod.

### Changed
- Hosted games are not listed publicly and joined games are not reported to
  stats sites unless you turn them on (Settings > Network).
- The multiplayer map cache holds larger modded maps.
- Cutscene titles on wide screens move with the side of the screen they are
  on, and clear when the postgame carnage report shows.
- Merged OpenCE build-96..101: online split screen (ADD PLAYER), internet
  signalling brokers, a menu crash fix, co-op level choice by either player.
- Merged OpenCE build-102/103: a new game each time Create is chosen, and a
  fix for vertices near the camera.
- Merged OpenCE build-104..111: resolution, scaling and window size
  settings, friendly fire stops teammates' instant kills, death and co-op
  respawn timing, the split-screen divider on wide screens, gamescope
  fullscreen, Windows builds without a console.

### Fixed
- Layouts that put actions on the d-pad no longer also move you with it.
- Choosing a mod at the main menu restarts the game into it.
