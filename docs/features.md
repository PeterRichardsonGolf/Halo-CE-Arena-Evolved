# What Arena Evolved adds

Every option, in detail. The [README](../README.md) has the short version; the gametypes are in
[gametypes.md](gametypes.md), LAN play in [lan.md](lan.md).

**The battle rifle** is a starting weapon: in **GAME OPTIONS**, with LOADOUT on CUSTOM, BATTLE RIFLE is a choice of
PRIMARY WEAPON and SECONDARY WEAPON (three-round bursts, a 3x scope, its own reticle). It comes as a
weapon pack, the `packs` folder beside the game's `maps` (in the Windows, Linux 64-bit and macOS downloads; the Mac game copies it into its data folder, refer to port/macos/README.md); SETTINGS >
SYSTEM > WEAPON PACKS turns packs off on a machine. Where the pack is not (packs off, or a map it cannot be added
to) the slot plays an assault rifle. While a game's gametype gives the rifle, only Arena Evolved 0.2.5 or later with
the pack can join it.

**Gametype options** (**GAME OPTIONS** in CREATE GAME; in the CLASSIC menus, a gametype's **ARENA OPTIONS** screen, in
the gametype editor and in Server Setup)

| Option | What it does |
| --- | --- |
| FALL DAMAGE | OFF: no landing damage from any height (pits and kill zones still kill). CLASSIC: the map's own numbers. HALO 2: landings hurt from 6 world units, hurt fully from 10, and a fall past 14 kills, whatever the map says (players only; vehicles keep the map's own limit). Players on builds without HALO 2 play it as CLASSIC. |
| HEALTH | HALO CE (stock: health packs only), REACH (REACH timers: shields recharge 6 s after the last hit and fill in 3 s; health refills 4 s after the last damage that reached it, shield hits do not count, fast near empty and slower near full, up to the top of the third it is in, about 1.1 s, 1.5 s and 2.6 s a third; a health pack fills the rest and ends the shields' wait), HALO 2 (HALO 2 timers: shields recharge 5 s after the last shield damage and fill in 2 s; health refills in 5 s, starting 10 s after the last damage that reached it, shield hits do not count), HALO 3 (the same as HALO 2: HALO 3 uses HALO 2's numbers and rule). Health packs still spawn. |
| COMBAT FEEDBACK | HALO CE (stock: the game's own shield flare) or ARENA EVOLVED, which shows on a player's body what the fight has come to: a shield about to fail bursts white, a broken shield flickers until it recharges, a recharge sweeps from feet to head, and the shot that finishes a player after breaking the shield throws a blood pop where it struck. Drawing only: no damage value changes, nothing new on the HUD, and stock players in the game are unaffected. Multiplayer only. |
| NO SPREAD | OFF (stock), FIRST SHOT (the pistol's first shot from rest and the sniper rifle's unzoomed shots go exactly where you aim; held pistol fire still spreads) or FULL (every pistol and sniper rifle shot goes where you aim, held fire too: no spread, no bloom). Other weapons are unchanged. |
| PRACTICE MODE | Every weapon and powerup respawns every 30 seconds. |
| PRE-GAME COUNTDOWN | A 3-2-1 on a black screen before the game starts; you can look around but not move or shoot. A weapon switch (Y) pressed during it is kept and taken as it ends, as in Halo 1: NHE; any other button pressed during it does nothing until you let go of it, so nothing fires, zooms, reloads or picks up the moment it ends. The host holds every player to it, including players on builds without it. |
| SILENT MOVEMENT | NORMAL (stock), JUST ME (you hear your own footsteps, jumps, landings and slides; everyone else's make no sound for you) or SILENT (nobody's, yours included). |
| SILENT WEAPONS | The same three for readying and putting away a weapon (the weapon-switch sounds), first and third person. Firing, reloading, melee and pickup sounds (the overshield's too) always play. |
| SOUND PRESET | SPLIT SCREEN sets SILENT MOVEMENT and SILENT WEAPONS both to SILENT, for players sharing one set of speakers (JUST ME can't tell whose ears a sound is for there); CUSTOM leaves the two rows as you set them. |
| BALL MELEE | Oddball gametypes only. STOCK (the ball's melee takes the shield and a little health, and kills from behind) or LETHAL (the ball carrier's melee kills in one hit, shields and overshield included: same reach, no hits through walls, friendly fire as the gametype sets it). |

While SILENT MOVEMENT or SILENT WEAPONS is not NORMAL, only Arena Evolved (0.2.3 or later) can join the game: a
machine without the options would still hear the sounds, so the host turns it away (one already in the lobby when
the gametype is switched on is removed). With both NORMAL, everyone joins as before. Every gametype, the seeded ones
included, starts with both NORMAL. The options are only how a sound plays on each machine; the game itself is the
same.

Plus, in GAME OPTIONS > HUD & AIDS: **TIMERS** and **TRAINING**.
TIMERS shows the power list only: the next spawns of the rockets, sniper
rifle, shotgun, overshield and camo, as a column stacked over the match clock in the
bottom right corner of every view (one view and split screen alike), the
soonest at the foot, NAME and TIME in two aligned columns ("R/B SNIPER 1:50",
R and B in the bases' colours); at most four lines, "+N" for more; hidden
while that view's scoreboard shows. With one view, `display.power_list`
`"top_left"` keeps the earlier single line in the top left corner, and `"off"` lists nothing (the waypoints stay). The match clock is its own setting (below).
TRAINING adds, as Halo 1: NHE's Training mode did: a waypoint over each power
item (rockets, sniper rifle, shotgun, overshield, camo) from 30 seconds before it spawns
to 15 seconds after, and green markers on the floor (or the crate or platform a spawn stands on) at the player spawns this
gametype uses (within 25 units, hidden behind walls). Each waypoint is
labelled with the item and the time to its spawn ("OVERSHIELD 0:08"), then
the item alone once it is on the map; a spawn that can be either powerup
(Blood Gulch's) reads OS/CAMO until it spawns, then the one it spawned. The
label is red for an item at the red base, blue at the blue base, the HUD's
colour in the middle (as near to both: within 15% of the bases' distance
apart). An item a map has at both bases is RED or BLUE in its name, in the
power list too (RED SNIPER, BLUE SNIPER on Blood Gulch); an item a map has twice on one side is numbered (Boarding Action's RED ROCKETS 1 and RED ROCKETS 2). While a label shows the time to the spawn, its arrow has no distance by it. Arrows together at
the screen's edge share one list of labels, and items spawning at the same
time share a line ("0:07 ROCKETS · OS/CAMO · RED SNIPER").

With TRAINING, SPAWN HEAT (SETTINGS > HUD > SPAWN HEAT; MINE by default) colours
each spawn marker by how likely you are to spawn there next, by CE's own
spawn rules worked out on your machine: cold blue-grey is unlikely, hot
orange-red the likeliest (it pulses), dark red with a cross can't be picked
right now (an enemy within 6 m, a vehicle on it). When the spawns that can be
picked are about equally likely they are all green, none pulsing. A marker
fades as you come near it, so the one under your feet stays faint. ENEMY shows where the other
team would spawn instead. A ring flashes where a player really spawns. CE
spawns ignore line of sight: an enemy over 15 m from a spawn makes no
difference, while a teammate within 18 m makes it far likelier.

These are the host's rules. Players on Arena Evolved see and play them all.
Players who join on a build without them still play the host's rules where
the host decides: it holds them to the countdown and respawns items as the
gametype says. What their own game draws and how their own shots spread is
up to their build.

**Split screen**
- **SPLIT SCREEN** in the PC menus' Multiplayer: a game on this PC for up to four players and up to 31 bots. First a
  JOIN screen: the first device to press START (ENTER or SPACE on the keyboard) is PLAYER 1, the next PLAYER 2, so the
  keyboard and mouse can be any player. Each player picks their own profile there with their own LEFT and RIGHT (NEW
  PROFILE makes one), B or ESC leaves the seat, and CONTINUE goes on to the map, the gametype and GAME SETUP (the
  gametype and its options; no network rows), with the bots' rows in the lobby. A controller unplugged keeps its
  player's seat until it is plugged back in; a device that presses START in the lobby joins there.
- **Controller picker:** each JOIN card has a CONTROLLER above its PROFILE (a player's own UP and DOWN choose the
  row, LEFT and RIGHT change it): it lists every device connected, and taking one another player has swaps the two.
  ASSIGN (or Y on your own pad) waits for a press on the controller you want: press any button on it (a key gives
  the keyboard; ESC, the seat's own B or 10 seconds end it). A seat's device pressed flashes its name, so two pads
  of the same kind can be told apart. An empty card's OR PICK ONE seats a free device with the mouse. In the lobby,
  each of this PC's players (two or more) has the same CONTROLLER and ASSIGN on their row, in a split screen game
  and when you host a LAN or internet game (there the keyboard stays player 1's). The mouse can use every arrow,
  value and button.
- **PLAYFIGHT** (BOT SETUP in the lobby): bots that move and aim but never shoot, for practice.
- **BOT NAMES FILE**: put `bot_names.txt` in the save root (or its `private` folder), one name a line (`#` lines and blank lines ignored, 11 characters at most), and the host's bots take those names in order before the built-in Marines; past the last name they repeat with a number. No file, or an empty one: the built-in names.
- Split screen in System Link and online lobbies (ADD PLAYER), and a lobby
  you can start on your own.
- **Bots** (0.3.0; BOTS and BOT SKILL in the lobby, BOTS in the pause menu): up to 31 in a
  game on one PC, and (0.3.7) in any LAN or internet game you host, up to 120
  ("BOT " before their names, the teams filled evenly); RECRUIT (for
  new and young players), EASY, NORMAL, HEROIC, ELITE, LEGENDARY or DEMON (0.3.5: the
  LEGENDARY of before, above a new LEGENDARY halfway from HEROIC; ELITE sits between HEROIC and LEGENDARY). Each level
  fights like a person of that level: how they
  strafe and jump, when to strike, when to throw a grenade, headshots once
  your shields are down, backing off when beaten, teammates told where you
  are at HEROIC and up. SHOOTING SKILL and MOVEMENT SKILL set the aim and
  the movement to levels of their own. They play every mode: Slayer, CTF (taking, carrying, returning and defending the flag),
  Oddball, King of the Hill, Juggernaut and Race. They take a Warthog's gun
  or a gun turret near them and ride with a teammate who drives (you too).
- SETTINGS from the pause menu in the campaign, for each player in split
  screen, changing that player's own profile; in a match one player edits
  a profile at a time, and B closes only your own pause.
- The in-game scoreboard centred in each view.

**Controls and display**
- **PS5 DualSense: adaptive triggers and lightbar.** R2 has a feel for each
  weapon and a kick at each shot, human weapons mechanical (clicks, kicks,
  the heavy left rumble motor), Covenant weapons energy (resistance with
  heat or charge, the light right motor): the pistol a click and a snap,
  the assault rifle a pulse a round, the sniper rifle firm with a heavy
  thump, the shotgun a big kick and its pump, the plasma rifle stiffening
  with heat, the plasma pistol building with its charge and a blast on the
  overcharged shot, the needler a fast light buzz, the battle rifle three
  pulses a burst. The weapon's state comes first: a settle as it is ready,
  slack with a bump as the magazine goes in, a dry click when empty, locked
  with a throb while overheated. In a vehicle the seat that fires the gun
  feels it. The weapon packs have their own: the SMG a fast buzz, the
  silenced SMG a softer, lower one, the carbine a crisp click lighter than
  the pistol's, the battle rifle a firm click and a pulse a round. L2 is the
  grenades (a hair trigger: a tiny tick early in the pull, a rumble as one
  is thrown, a dry click with none), light while zoomed. The lightbar takes your colour (your team's in
  a team game), pulses while an overshield charges, dims with active
  camouflage and flashes when you become the juggernaut; or, with LIGHTBAR
  on SHIELD, it shows your shield as the HUD's meter does. The player lights
  show your split-screen number. SETTINGS > CONTROLS: ADAPTIVE TRIGGERS,
  TRIGGER STRENGTH (LIGHT, NORMAL, STRONG) and LIGHTBAR (OFF, PLAYER COLOR,
  SHIELD), on by default; other controllers are never touched. On Linux
  without Steam, see [DualSense on Linux without
  Steam](#dualsense-on-linux-without-steam).
- **Back buttons and paddles:** a Nintendo Switch 2 Pro Controller's GR and GL (an Xbox Elite's or a DualSense Edge's
  upper paddles) press the Xbox button that `input.back_right` and `input.back_left` name in `config.toml` (`"a"`,
  `"b"`, `"left_stick"`, ...), so they follow your controller layout; `"none"` by default. With Steam running, Steam
  Input takes the controller and the game sees no back buttons.
- **Nintendo controllers:** the Switch Pro Controller and the Switch 2 Pro Controller play (on Linux, tested on
  CachyOS; not tried on Windows).
- 14 controller layouts, including the Anniversary set and MCC's Universal
  Reclaimer, Zoom & Shoot, Bump & Jump and Green Fingers; layouts that put
  actions on the d-pad don't also move you with it.
- A performance overlay in the HUD's style (SETTINGS > HUD >
  PERFORMANCE: FPS, or FPS with frame times and draws; top left or top
  right).
- A match clock, as in the Master Chief Collection (Settings > HUD >
  MULTIPLAYER GAME TIMER: OFF, TIME REMAINING, TIME ELAPSED or BOTH). TIME
  REMAINING shows the time left (counting up when there is no time limit),
  TIME ELAPSED the time played, and BOTH the time left with the time played
  smaller above it (the time played alone with no time limit). It sits in
  the bottom right corner of each view, lined up with the motion sensor.
  On Halo 1: NHE's maps it replaces their own clock.
- A campaign timer, as in the Master Chief Collection (Settings > HUD >
  CAMPAIGN TIMER: OFF or ON, off by default): the time played on the level,
  in the same corner as the match clock. It counts game time, so it stops in
  the pause menu; cutscenes count. Reverting to a checkpoint does not take
  time back, and starting the level again starts it at 0:00.
- Spoken callouts (SETTINGS > AUDIO > CALLOUTS: OFF, ITEMS, ITEMS +
  CLOCK or ITEMS + COUNTDOWN), as Halo 1: NHE's voice timer: the power items' calls (where the
  gametype's TIMERS show the items, or with TRAINING) 10 seconds before they spawn ("rockets in ten"), five to one before
  the rockets and "rockets are up" as they spawn; ITEMS + CLOCK adds NHE's
  talking timer (the minutes, thirty and twenty seconds left, ten to one,
  beeps); ITEMS + COUNTDOWN calls the time left of a time limit instead
  (five minutes, one minute, thirty seconds left, ten to one). The items' calls come first: an item alone is called on its
  second, items spawning together (a wave) start early enough to end by
  the 10-second mark, the clock's "ten" gives way to an item's call due
  then, and "is up" comes before the minute. CALLOUT DETAIL picks how much
  a wave says: MINIMAL (one line, the first item up, no beeps), STANDARD
  or VERBOSE (every item named). CALLOUT VOICE picks a voice pack in `voices/`. The default voice is
  Cori, a beta voice that ships with every build (made with Qwen3-TTS, a clone of
  Cori Samuel's public-domain LibriVox reading; the clips are CC0). NHE's own clips
  are an optional import (`tools/import_nhe_voice.py`; none ships).

**Maps**
- **Map folders:** folders in your maps folder (and in `maps_ce`) are pages of the PC map lists (STOCK, your folders
  A-Z, MULTIPLAYER), so a map pack keeps its own folder. A map is still known by its name, so players may keep it in
  different folders.
- **Map layout files** (`maps/layouts/<map>.txt`) move, add and remove a map's items, vehicles, spawns and flags, so a
  map pack can fix a map without changing it: a map that lacks CTF flags gets them. A game on a map without a mode's
  flags (CTF, King, Oddball, Race) plays Slayer and says so, instead of crashing.
- **Weapon spawners** (AE gametypes with AE WEAPONS on): every weapon spot of a map becomes a spawner with a class
  (precision, automatic, pistol, close, long range, heavy, melee) and a tier. A **rack** (base tier) holds a pool of
  weapons of its class and refills a while after a pickup; a **pad** (power tier: rockets, sniper, the shotgun, a
  sword...) runs on a fixed clock, sits on the TIMERS list, gets a waypoint while its weapon lies on the map and the
  announcer's call. While a weapon is on its way back, an outlined ghost of it lies exactly where and how it will lie and fills from the stock to the muzzle as the timer runs. Two weapons lying together are one spawner. The game's **weapon set** fills
  the spawners: CASUAL (a rack refills 30 s after a pickup, walking over its weapon tops up your ammo), COMP (a rack
  waits for its old weapon to leave play, an empty one counting as gone even in hand, pads start empty and spawn at 60 s
  and skip a beat that comes under 15 s after their weapon was taken, a rack never tops up a held weapon: swap for a
  fresh one) and BTB (timed drops: each power weapon's pads take turns, one drop on each beat of its channel). A map's layout file re-tags, skips, splits or pins spawners
  with its `spawner` lines (the format is in `port/linux/game/ae_spawner_file_rules.h`); the sets are text
  files too (`tools/weapon_cache/weaponsets/`). A joined PC sees the pads' state from the host. GAME OPTIONS > EQUIPMENT has the two rows: AE WEAPONS (OFF / ON) and,
  while it is on, AE WEAPON SET (CASUAL / COMP / BTB); the power list reads TAKEN for a pad whose weapon is out. DEV MODE's `weaponset
  casual|comp|btb|off|auto` switches the set from the next spawn; `debug.spawners` draws a chip over every spawner.
- **Halo Custom Edition's Gearbox maps rebuilt with Invader** (Danger Canyon, Death Island, Gephyrophobia, Ice Fields,
  Infinity, Timberland; your own files) load, and a high-resolution HUD's numbers draw at the right size.
- A mod's main menu too big for the game's menu cache (the Halo 2 Mappack Collection's) is passed over with a line in
  the log, and the game's own menus load.

**Modded discs**
- A modded disc is a whole set of maps made for the Xbox (Halo 1: NHE, CE+ X,
  Patch Edition). SETTINGS > SYSTEM > MODDED DISC picks a folder in
  `discs/`; its `maps` are played over the game's own, and the game restarts
  into it (`game.disc` in config.toml). Discs that earlier releases kept in
  `mods/` are still found and played from there; nothing is moved. `mods/` is
  now OpenCE's client-side mods' folder.
- Halo 1: NHE's maps play as a modded disc (`discs/NHE`), with its timer,
  training and modes working. NHE's files are not included: get Halo 1: NHE 1.0
  and its gametypes pack from the NHE team's site,
  [halo1nhe.com](https://halo1nhe.com/#download), and put its maps in
  `discs/NHE/maps`.
- Xbox community maps (the v5 map pack format) and Halo PC maps, each kind
  in a folder beside `maps`: Custom Edition maps in `maps_ce` (with the
  Custom Edition shared files, `bitmaps.map`, `sounds.map` and `loc.map`,
  from your own Halo PC install or from Halo: The Master Chief Collection on
  Steam, `halo1/maps/custom_edition`, which AE finds and can read in place:
  it asks the first time such a map needs them, and SETTINGS > SYSTEM > MCC FILES
  changes the answer), HaloMD maps in `maps_md` and your
  Halo PC disc's maps in `maps_pc`. The older `maps/ce` and `md_maps`, and
  OpenCE's `custom_maps`, still play from where they are; at its first
  start nothing is moved; `game.move_old_map_folders = "ask"` offers to move
  the first two, `"yes"` moves them.

- Controls: an MCC mouse style (Halo: The Master Chief Collection's
  sensitivity number, with zoomed and vehicle scales) and hold to zoom (ZOOM:
  TOGGLE / HOLD / BOTH; the wheel or the flashlight button steps the level
  while zoom is held), both on Settings.
- Item waypoints with pictures (Settings > HUD > WAYPOINTS: TEXT, ICONS or
  BOTH), their size set by WAYPOINT SIZE (50% to 100%).

**Privacy**
- Internet games you host start INVITE ONLY: only players you send your invite to can join. Turn PUBLIC on in CREATE
  GAME (with NETWORK on HOST ONLINE) to show them in the in-game Server Browser. In the CLASSIC menus they start
  PUBLIC, as upstream's do (LISTING in Server Setup sets it).
  Listing them on the website game list, reporting the games you join to a
  stats site, and Delta Stats (what happens in the games you host: kills
  with positions, accuracy, medals, sent to that site; on by default in
  ChupathingyCE) stay off unless you turn them on (SETTINGS > ONLINE).
- SERVER PINGS (SETTINGS > ONLINE, off by default): the Server Browser
  shows each listed game's ping. Timing a ping makes the same connection a
  join makes, so every host in the list sees your address. Off, no host is
  contacted until you join one.
- Crash reports, which ChupathingyCE's releases send to its site, are off in
  every Arena Evolved build: nothing is written to send and nothing is asked.
- The game does not fetch ChupathingyCE's signed table of network versions
  (Delta) unless you turn `network.legacy_table_fetch` on (it would change
  nothing: Arena Evolved has its own wire ID). In a game, machines that speak
  Delta tell each other their platform and build; your player ID only with
  `network.share_profile` (off). `network.protocol = "opence"` turns Delta
  Peer off.


## Medals

Earned as you play and shown lower left, four to a row, each for a few seconds: multikills, sprees, weapon runs, style kills, objectives and game ends. 119 of them. Some read how you played the kill: PERFECT is a head kill with exactly the hits it takes and no round missed (it takes the Headshot's place, and never comes with the sniper rifle); NO SCOPE, QUICK DRAW, REVERSAL, NADE SHOT, 360, NINJA and OFF THE RACK read your shots, the damage you took and gave, how you turned and moved, and what you picked up. Five kills of a kind in a game give GUNSLINGER, RIFLEMAN, SCATTERGUNNER, BOMBER, GRENADIER, BOXER, DRIVER, PILOT, GUNNER or BODYGUARD, and ten assists WINGMAN. The pictures come from your own MCC install on Steam; nothing of it ships with the game. Without MCC (or where it has none), 66 of the 119 still have a picture: Arena Evolved's own 31, and the 35 that are Content Evolved's medals, drawn with Content Evolved's credited pictures; the other 53 show as their name in a small outlined chip. In the MCC medal style, past four medals the pictures shrink to 56 and keep their places; a long name breaks at a word to two lines. In split screen, a medal is a line in that player's message list. Settings > HUD > MEDALS turns them off for you. The host decides who earns what.

## Item prompt

On HUD STYLE AE, what you can pick up, swap for, enter or flip is named over what to do ("SNIPER RIFLE" over "Hold [button] to swap"). In one view the block stands under the reticle at a fixed height, so a weapon's reticle never moves it; Settings > HUD > WAYPOINT SIZE sizes it with the waypoints. The weapon to switch to when yours is empty and a device you can touch use it too. In two to four views it is one line, the first of the message list. The button is the key bound to the action on the keyboard's player, else the map's picture of the pad's button; SHIFT, ENTER, SPACE and CTRL are written as words where the button would be too small to read. HUD STYLE CLASSIC keeps the game's line.

## Team calls

Tell your team what you see with one button. On RECLAIMER, RECLAIMER (CE) and ZOOM & SHOOT it is LB, on a
CUSTOM LAYOUT the button you give MARK / WHEEL, on the keyboard the mark key:

- **Tap:** the smart mark. It takes what you aim at: an enemy, a weapon, a vehicle, an objective or the ground. A word and
  the button over the target say what a press would do. On a teammate's mark it answers OK or DIBS; on your own it cancels.
- **Double tap:** calls an enemy, where one stands or at the point you aim at.
- **Hold:** the wheel, with the view frozen. The stick or mouse picks ATTACK, DEFEND, WATCH, ENEMY, GOING HERE, HELP, WEAPON
  or RIDE; let go to send. Dead, the wheel has the calls a dead player has, placed where you died.

A marker carries what it knows: a power spawn's time (with TIMERS on), a flag's state, a Warthog's open seat, and the place
the map names (RED BASE, ROCKETS). Calls show as lines in the message list (CALL LINES, in the HUD settings: ALL, PEOPLE ONLY or OFF; the marks show either way), and kills keep their rows. Driving in HUD STYLE
AE, the seat panel shows who rides and which seats are open; with more than three seats, the open ones of a kind are one line (GUNNER OPEN, PASSENGER OPEN x6). With KILL FEED on, the game's pickup lines (ammo, grenades, weapons, powerups) are not shown; off, they are, in every HUD style.

Host and gametype rules: Settings > ONLINE > HOSTING > MARKS turns marks off in games you host. GAME OPTIONS > HUD & AIDS >
ENEMY MARKS THROUGH WALLS says whether a teammate's enemy mark shows through walls, or only while you could see its spot.

## Your own crosshair

**SETTINGS > HUD > RETICLE > EDIT CROSSHAIR...** draws a crosshair of your own in place of every weapon's reticle. Start from
one of 37 shapes (SHAPE... opens a grid of their tiles: lines, chevrons, rings and frames, LT / RT jump a family; the shapes come
from Kenney's Crosshair Pack, CC0), then every
part is a row: COLOR and OPACITY, a CENTER dot or plus, INNER and OUTER LINES (length, thickness, offset, opacity), the shape's
FRAME, an OUTLINE and MOTION. The card at the left shows it at its real size, magnified, in the colours the game keeps (red over
an enemy, green over an ally) and moving, on a plain swatch of seven (X changes it). With FIRING SPREAD the lines open with the
weapon's own spread and kick; with MOVEMENT SPREAD a little with your speed. Zoomed, your crosshair stays, at the zoom's size
(IN SCOPE: SAME CROSSHAIR, the default); at WEAPON'S SCOPE the weapon's own zoom reticle shows instead (its scope's marks and
range lines), and your crosshair comes back when the zoom ends. NEW makes a fresh crosshair and, while STOCK was your main one,
makes it the main one; DUPLICATE copies the one you edit as NAME 2, NAME 3.

You keep up to 8 crosshairs in your profile; a new profile has three to start from, PRECISE, SNAP and OCTA. CUSTOM COLOR takes
any colour as #RRGGBB. CROSSHAIR picks the main one, or STOCK (each weapon's own reticle).
**WEAPONS...** gives a weapon or a vehicle gun a crosshair of its own, or its own reticle. **SHARE CODE...** copies a crosshair as a
short code (`AE1-...`) and reads one back; a code is checked before anything is used and only ever sets how a crosshair looks.
Under STOCK, RETICLE SIZE, RETICLE SCALING (FOLLOWS FOV, or FIXED), FOV BASE (the field of view, across a 4:3 view,
at which a reticle is its stock size: 78 by default, or the game's own 70), RETICLE COLOR and RETICLE MOTION (RIFLES; ALL
WEAPONS: every reticle grows with its weapon's real spread and a shot's kick; OFF) change the reticles the weapons draw.

A host can turn it off: GAME OPTIONS > HUD & AIDS > CUSTOM CROSSHAIRS OFF shows everyone their weapons' own reticles (the size, scaling
and colour rows still apply). Only what your machine draws changes; nothing is sent.

## Your own controller layout

**SETTINGS > CONTROLS > CUSTOM LAYOUT** lists the ten actions with their buttons. A on one waits 8 seconds for a press, and
the action already on that button takes the old one, so no button is lost or doubled. START and BACK can't move.
The D-pad can take actions too; with an action on D-pad Up, the pad no longer opens text chat. START, BACK, Esc or a click cancels. The icons follow the pad: PlayStation and Nintendo pads show
their own.

Each player keeps their own in their `ae.toml` (`controls.controller_layout`); one with none reads `config.toml`'s. The first
change makes that player's BUTTON LAYOUT CUSTOM. In split screen, only that player's pad binds on their page.

## DualSense on Linux without Steam

On Linux the game writes a DualSense's trigger effects and lightbar to the
controller's `/dev/hidraw` device. Steam's udev rules (Steam installed, or
the `steam-devices` package) already let you; without them the Linux
download's `70-ae-dualsense.rules` does. From the game's folder, once:

```
sudo cp 70-ae-dualsense.rules /etc/udev/rules.d/ && sudo udevadm control --reload
```

then unplug the controller (or turn it off) and connect it again. The
buttons and sticks work either way; only the effects need it. `debug.txt`
says how each DualSense is driven, or why it is not.

## Steam Controller

The Steam Controller (2026) works in two ways. When Steam Input drives it (Steam running, the game started from your
Steam library), the game sees an Xbox-style pad: set its trackpads, L4 / R4 / L5 / R5 and gyro in Steam's controller layout.
When the game reads it directly (Steam Input turned off for the game in Steam: the game's Properties > Controller >
Disable Steam Input, or the game started with Steam closed), SETTINGS > CONTROLS adds right trackpad aim and EXTRA BUTTONS
for L4, R4, L5, R5, the right trackpad click, the Steam button and quick access.

On Linux the game needs permission to read the controller: install Steam (its controller rules cover it) or copy
`70-ae-steam-controller.rules` from the game's folder into `/etc/udev/rules.d/`, then plug the controller in again; until
then it acts as a mouse and keys:

```
sudo cp 70-ae-steam-controller.rules /etc/udev/rules.d/ && sudo udevadm control --reload
```

It connects by its Puck, by Bluetooth or by a USB-C cable; pair it in Steam (Settings > Controller). Backpack mode: hold L4, R4,
L5, R5 and the Steam button until it turns off; hold them again until it wakes, or plug it in by USB-C.

Every controller with a battery says so when it runs low (15 % or less), once a drop, under the shield meter in the game and
under the crumb in the menus; SETTINGS > CONTROLS shows each player's controller and its battery at the foot of its rail.

## Switch 2 Pro Controller on Linux without Steam

On Linux a Nintendo Switch 2 Pro Controller plugged in by USB needs a
handshake before it sends input, which the game sends through the system's
libusb to the controller's USB device. Steam's udev rules (Steam installed,
or the `steam-devices` package) already let you; without them the Linux
download's `70-ae-switch2.rules` does. From the game's folder, once:

```
sudo cp 70-ae-switch2.rules /etc/udev/rules.d/ && sudo udevadm control --reload
```

then unplug the controller and plug it in again. Without the rule (or
without libusb) the pad is found but sends no input on USB; `debug.txt`
names it "Nintendo Pro Controller" read through `/dev/input/event*` then,
and "Nintendo Switch Pro Controller" read through a USB port number when
it works. On Bluetooth no rule is needed.

