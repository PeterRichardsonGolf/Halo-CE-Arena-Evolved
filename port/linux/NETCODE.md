# Distributed netcode

The Xbox game plays system link in lockstep: clients send their input to
the host, the host sends every machine every player's input for each 30 Hz
tick, and every machine simulates the whole game from them, waiting for
each tick's update. A client therefore sees its own movement and shots a
full round trip late, and any machine whose simulation differs in the last
bit goes out of sync.

The native builds replace that (they no longer have the lockstep netcode)
with the model of later Halo engines (the "distributed" simulation of the
MonkeyNuts/Ares source)
with ideas from VALORANT's netcode articles, keeping the 30 Hz tick:

- **Every machine ticks on its own clock.** Nobody waits for anybody: a
  client no longer runs only the ticks the host has sent. A client's clock
  starts with the host's first game update and takes the host's time from
  it (at a game's start as at a late join), so every machine reads the
  game's timers alike.
- **Own player predicted.** A client drives its own player (and the
  vehicle it drives) from its local input at once. Remote players are
  driven by the inputs the host relays every tick, the latest one held
  until a newer arrives.
- **Actors driven.** Only the host runs the AI. Each tick it sends its
  clients the control its actors gave their units (how they move, where
  they face, aim and look, their trigger and buttons, their animation
  impulses) with the units' state, those near a client's players every
  tick and others less often; a client drives each unit with the latest
  it has, as it drives a remote player's, until it hears nothing of it for
  two seconds (`port/linux/game/network_actors.c`). A recording's control
  goes the same way, a vehicle's too (a cutscene's dropships, and the
  Falcons that fly their recordings): possessed and kept active as on the
  host, it keeps that control rather than take its driver's, and updates
  where a cutscene's camera watches it, far from the players. The host's
  path still places a vehicle no player drives, but its speed, its wheels'
  turn and its seat's power, which its rotors, wheels and engine animate
  by, are what the control makes of them.
- **Co-op.** A network game on a campaign level with no game engine
  (Create Game's Map screen, its SINGLEPLAYER maps, over LAN and the
  internet) is co-op. Only the host runs the
  level's scripts and spawns players. `network_coop.c` sends the clients
  everything the scripts do that they would otherwise miss:
  - every tick: the cinematic, camera, screen fade, the HUD settings the
    scripts control (what is shown, the mission timer), the skip vote, and
    which teams are allies and friends (the scripts' allegiances, so the
    marines are the players' allies on every machine);
  - once each, numbered so nothing is applied twice: script sounds,
    chapter titles, help and objective text, "Checkpoint" messages, screen
    shake, nav points, custom animations on units and scenery, and units
    opening and closing (dropships' doors);
  - device groups (doors, elevators, switches; a client sets none itself,
    and its player's use of one is relayed to the host), and each device's
    position and power as it changes: a client puts its device where the
    host's is once that stops, or if they drift apart while it moves;
  - which named objects exist, so scripted creates and deletes match.

  The host resends script nav points when a machine joins and every two
  seconds, up to eight markers a tick. A team shares a list until a script
  addresses an individual unit. Each player on that team then gets up to
  64 markers for their unit. The last script call for a flag or object
  wins, whether it addressed the team or the unit. A new unit starts with
  its team's markers. A resend already in progress finishes before the
  next begins. The event format and network version are unchanged.

  The camera sent is the host's first local player's. A dedicated server
  has no local player, so while the scripts have the camera
  (`camera_control`) its first observer films their camera as a player's
  would (`director_unattended_scripted_camera`, director.c); before, it
  never ran, and every client watched a cutscene from the world's origin.
  Only the camera's values changed: no network version. A dedicated server
  of an earlier build still sends that camera, which stays as a map's start
  leaves an observer (at the world's origin, looking down x), where no shot
  is. A client that gets it keeps the cutscene's view but watches the
  cutscene's actors instead (`client_watch_cutscene`, network_coop.c): the
  unit the host's scripts last started a custom animation on, which every
  build sends, else its own player, framed as spectating frames a teammate
  the scripts hold.

  The scripts' looping sounds (music, ambience, a cutscene's music and
  dialogue) are resent every two seconds, so a machine that joins hears
  them. The resends of one that plays once (a fake impulse looping sound)
  say how many milliseconds ago the host started it (the event's `target`),
  and a machine that starts it from a resend starts it there
  (`coop_sound_sync.c`): a start sound that has played out is skipped, the
  part playing starts at the permutation and block that time falls in, and a
  sound that has played out does not start. Each machine still picks its own
  pitches and permutations. A start with no time (`NONE`: the scripts' own
  start, and every start from a host built before this) plays from the
  beginning, and a client built before this ignores the time, so neither
  needs a new network version.

  A client that misses a looping sound's stop can hear it over the next
  one. The host can retry up to 32 stops at once, three times each, half a
  second apart. Fresh event numbers let clients that heard later events
  still apply the stop. Starting the same sound again cancels its retries.
  A full retry list still allows an immediate stop. If the event queue is
  full too, the host keeps the sound on its list until it can send or
  queue the stop. Older clients already understand these events. Older
  hosts send no extra retries.

  Script actions naming player0 also reach the players beyond player1.
  They use the same reverse datum order as the script's `(players)` list,
  skipping players without units, so a scripted BSP transition does not
  leave the extra players in the unloaded part of the level.

  Every machine follows the host's structure BSP: a switch is sent at once
  and reliably, and each client's input says which BSP it has loaded.
  Until a client has the host's, the host takes none of its players'
  movement and none of its loading zones, and after any switch no loading
  zone switches again until every machine has the new BSP (ten seconds at
  most). Only the host's crossing of a loading zone switches the BSP, and
  it brings every player to the host, however far behind, so no one
  running ahead or doubling back drags the team through the level (while
  none of the host's players are alive, anyone's crossing does); a client
  standing on a loading zone is told it waits for the host. A player
  outside the loaded BSP and falling for two seconds is brought back beside
  the host, else a teammate. A level's scripts switch the BSP too
  (`switch_bsp`), for whoever stands in one of their volumes, and move no
  one else (Operation Purgepoint's x05): in the two seconds after any
  switch, a player it left outside the new BSP, falling or standing in the
  void, is brought at once beside a teammate in it. And with players in two
  volumes whose scripts switch to different BSPs, a continuous script's
  switch back waits while anyone still stands in the volume a script
  switched it for. The switch must run in the true arm of the player-volume
  test or the expression following its sleep_until, in the same tick. A later
  loading-zone transition clears the hold. A dead
  player watches their body for four seconds, as the campaign's dead camera
  does, then a living teammate (`coop_spectate.c`), and comes back beside
  one once it is safe: the host respawns no one sooner than about three
  seconds after a death, so a safe respawn comes straight from the body.
  With everyone dead, TEAM WIPE in Co-op Options
  (`network.coop_team_wipe`) defaults to AUTO: private games revert
  the checkpoint; public games respawn at checkpoint positions without
  reverting the world. REVERT CHECKPOINT and RESPAWN ONLY override the
  visibility choice, including public games with passwords. Reverting
  requires a saved checkpoint with the same players and machine
  assignments; otherwise the host logs the fallback and respawns them.
  A mission the scripts fail
  with players still alive reverts to the last checkpoint on the host, as a
  skipped cutscene does (below); a client never reverts on its own. A level
  won ends the round as in multiplayer, and the next round is the
  campaign's next level.

  Cutscenes are skipped by vote: more than half the machines must press
  skip. The host then reverts as single player does, but keeps its clock
  moving forward (the netcode depends on that) and moves the script
  threads' wake times along with it. The object, device and name syncs
  bring the clients up to date.

  The host's EXTRA ENEMIES (`coop_enemies.c`, `network.coop_enemies_mode`)
  give each squad of enemies a level places more of itself: PER PLAYER, a
  percentage of itself for each player past the first, to 8 times its size
  at most (more filled the clients' objects); STATIC MULTIPLIER,
  that many times itself for any number of players. They stand around its
  starting locations on free ground (the same floor, clear of crates and
  other actors, with room to stand), or where none is left on rings about
  them as before, and never take the actors a level needs for its own (the
  actor pool, `halo_port_capacity.h`, holds 1024). Riders a dropship has no
  seats for are kept, and placed beside its riders once they get out. Only
  the host runs the AI, so the clients see them as the host's other actors.

  Each player chooses whether to play with friendly fire between players
  (`network.coop_own_friendly_fire`, FRIENDLY FIRE in the pause menu): two
  players hurt each other only if both do. A client's input tells the host
  its choice. A player with no input for over 70 seconds (no button pressed
  or let go, no stick or trigger held) is hurt by every player, whatever
  either chose, until their next input.
- **Host authoritative.** The host alone decides damage, deaths, spawns,
  pickups, scores and the game's objects; clients do not decide them but
  apply what the host sends.
- **Corrections.** The host sends each client the authoritative state of
  the players' units and the game's moving objects; a client moves its
  copies toward it, a small error half of the way each tick, a larger one
  at once, drawn gliding from where they were (a player's moved at once
  is on the teleporter it lands on, as a teleporter leaves one it sends,
  so the client's does not send it back). A client's own unit and
  vehicle are only corrected past a tolerance, so prediction does not
  rubber-band: the host tells the client which of the client's ticks it
  has its player at (its prediction come back), and the client compares
  that with where it had the player at that tick, not now, and moves the
  player by the difference, keeping what they did since. The host takes a
  client's player where the client says within a tolerance of its own,
  and no further from an anchor (one it took, a newer once a second) than
  a player moves in the client's ticks since, those no more than its own
  since and a little jitter (so the tolerance and the jitter are not gained
  again each tick); a player on foot moves across and up (and the host
  takes their velocity) no faster than twice as fast as they run and jump,
  or as fast as the host's own ticks sent its copy of them in the last few
  seconds or the flight they began then (an explosion's throw, which the
  client learns of a round trip late), whichever is more; down no faster
  than that and a fall from the highest the host has had them since they
  were on the ground; no more than 2 world units a tick, with a twentieth
  of a world unit a tick more for where they are; and no higher above
  where the host last had them on the ground than a jump takes them (as
  fast up as a jump or a run, the legs drawn up, and a world unit more)
  and a throw its ticks gave them, and in the air no higher than a thing
  thrown up at that speed falls to since (the ticks since the host's copy
  left the ground, less the client's round trip, half a second at most,
  and jitter): past it, the
  host's copy falls as its own ticks have it, so no one hovers, walks on
  air or comes down slowly. What the host's ticks sent its copy is
  its speed less as much as the velocity it took of the client was faster
  than the player goes of their own (and up, what its tick added but a
  jump's), so a client that says it goes faster (a copy said to hover and
  fall, gaining the host's gravity each tick) gains nothing by it. A
  teleporter, which moves the host's own copy too, starts afresh. Riding an
  elevator (moving, or at rest with the player on its floor) the host takes
  only where a client's player is across,
  not how high: the client's elevator follows the host's (co-op's device
  sync), so its player's height reaches the host a round trip behind the
  host's elevator, under its floor going up, where the host's copy would
  fall through it. Each machine's elevator carries its own copy up and
  down, and they meet where it stops. Floor contact keeps that protection
  through a stop or reversal; the remembered attachment alone after leaving
  a stopped platform does not. A client echoing a prediction while still on
  the same elevator keeps its local floor height, rather than applying the
  difference between the platforms' phases to its current height, when that
  difference is within 4 world units (the platform's travel over a round
  trip); a greater one, jumps, leaving the platform and authoritative
  teleports correct normally. Rider carry uses the platform's current
  collision displacement, including phase corrections, rather than its
  previous tick's displacement (network version 30).
- **Shooter's hits.** A client reports what its own players hit; the host
  checks the report (the player's, a weapon they carry, fired from within
  its reach, the target where the host had it when the shooter saw it, no
  faster than weapons fire) and deals the damage. What the shooter saw
  hit, hits.

A host's game advertisement says that it plays this netcode. A client does
not join a host that does not (one of network version 4 built before the
lockstep netcode was removed, set to play it): it tells the player why.

## GulchCE crossplay boundary

OpenCE network version 46 covers Xbox, Custom Edition and MCC sessions.
Advertisements and ordinary join requests carry a version; one this build
does not play with is rejected before admission ("Versions": version 43
plays with 44, but not on an MCC map). There is no separate MCC capability
envelope or optional shoulder-camera protocol. Retired fork message IDs 101 and
102 remain unused. The historical version-41 record is retained as a test fixture,
not a crossplay promise.

The f2597b70 merge retains upstream's protocol 39: Force Team Spawns uses
one reserved options byte without moving the settings prefix. CTF kill
scoring and Multi-Hill use existing variant storage; the host decides scores
and spawns. Multi-Hill appends extra hill IDs to its engine-state payload
only when several hills are active. Both peers need this implementation for
the new multi-hill presentation; an unchanged version number alone does not
establish support for that optional mode. MCC admission and its separate
protocol remain unchanged. The pinned fixture is upstream's complete
manifest; the combined manifest retains the MCC entries.

The 22947203 integration was checked on Windows against official OpenCE
build 309. Xbox Blood Gulch passed both host/client directions. Custom Edition
Death Island passed with GulchCE hosting and with OpenCE hosting a movement
run. An earlier CE pickup probe diverged during its forced startup teleports;
that evidence is retained separately. MCC Mercury Falling admitted two peers
with different package folder names and reached gameplay. Its comparator had
only one matching gameplay second, so this is a co-op smoke check rather than
full synchronization coverage. Public internet transport was not validated on
this Windows host; the native/browser harness requires Unix path handling.

The OpenCE 36 integration was checked on Windows against the official build
of the pinned commit. Xbox Blood Gulch passed in both host/client directions
(Slayer and Gun Game, with shooting and pickups). Custom Edition Death Island
passed with the OpenCE host. The log comparator found no divergent seconds.
MCC Mercury Falling admitted two GulchCE peers with different package folder
names and synchronized its opening sequence; the short run did not provide
enough on-foot samples for the comparator's full drift verdict. These checks
do not establish full campaign or public internet transport compatibility.

MCC sessions use separate MCC protocol version 61. Version 61 requires the
MCC-only equipment reset that removes the held weapon before assigning a
scripted starting profile, fixing Meincrap's dummy-weapon selector. The host
still owns equipment changes and replicates them through existing messages;
packet layouts and Xbox/Custom Edition protocol 39 are unchanged.
Version 60 moves MCC
gameplay messages to 94-97 and the join envelope to 98, reserving message 93
for OpenCE 39's optional client fire origins. The upstream protocol remains
39 for Xbox and Custom Edition crossplay; older MCC peers are rejected.
Version 59 moved the MCC
capability to flag `0x08`, gameplay messages to 93-96 and the join envelope to
97, leaving OpenCE 39's dedicated flag `0x04` and client-build message 92 intact.
Version 58 remains reserved for the older third-person branch. Version 56 adds music gain
to campaign snapshots; version 57 requires the MCC-only 4 KiB script-stack
capacity. These revisions leave the OpenCE 38 contract unchanged. Version 55
incorporated OpenCE 38, which adds the
players-own shield effects policy and uses advertisement byte 3 for the game
kind; MCC capability moves from bytes 3-4 to bytes 4-5. Version 54 was used
by the experimental third-person branch and is not reused here. Older MCC
peers cannot negotiate this revision. Version 53 incorporates OpenCE 36's extended gametype settings, shield
effects policy and simulation fixes. MCC messages move to IDs 92-95 to reserve
91 for upstream shield effects; the settings prefix grows by 16 bytes before
the MCC-only digest. The admission envelope kind moves to 92. Xbox and Custom
Edition still send only the exact upstream prefix. GulchCE restores upstream shield glow and accepts every host-selected
shield-effects choice.

Version 52 incorporates OpenCE 32's elevator carry, datagram tick window
and host aim-assist policy. MCC data messages move to IDs 91-94 to reserve
90 for upstream aim assist; older MCC peers are rejected before admission. Version 50 requires peers to agree on bounded conditional execution for
MCC equipment scripts. It releases completed same-type conditional frames
before entering their selected branch while retaining lexical call scopes and
the checkpointed thread stack. Version 49 requires weapon-authored movement
penalties on every MCC peer and campaign snapshot version 4, which carries the
map's screen-flash setting.
It also corrects named sleep_forever resets and online cooperative script queries.
It retains signed/vector damage impulses from version 48 and initialized
three-point boat controls from version 47. Packet sizes are unchanged.
At version 52, Xbox/Custom Edition retained OpenCE protocol 32; the current
protocol baseline is described above.
Discovery advertises the selected map family's protocol and, separately,
the host's MCC capability version. A GulchCE client sends a bounded reliable join
envelope only to a host advertising the same MCC capability. The envelope wraps
an unchanged OpenCE join packet. The normal host admission still checks the join
token, bans, slots and session state; capability does not grant any authority.
An unmodified OpenCE host receives only the original join packet.
Capability is an untrusted compatibility claim, not proof of client identity or
honest execution. A modified client can claim support, but still passes all
ordinary admission, ownership, message-direction and host-authority checks.

An MCC host refuses ordinary joins before acceptance or settings transfer. When
a lobby switches to MCC, it disconnects peers without the negotiated capability
before broadcasting MCC settings. OpenCE's existing UI reports the incompatible
network version when joining an MCC advertisement; GulchCE gives an MCC-specific
explanation. Capability belongs to a connection and is cleared on removal or
server disposal, including reused slots.

Legacy settings transmit exactly OpenCE's prefix through `local_data`. Only MCC
settings carry the additional SHA-256 digest. Receivers check the complete record's
map family and negotiated capability, pin fragment lengths, clear the staging
record on a new connection, and preserve host-source validation. MCC map matching
and precache admission still use the SHA-256 identity and the local package binding.
MCC gameplay messages do not execute on Xbox or Custom Edition maps.
The shared hooks are necessary at discovery, join admission, settings framing
and connection teardown: MCC modules cannot select these wire boundaries after
the generic engine has already sent or accepted a message. Admission, sharing and load
progress are OpenCE's (`mcc_admission.c`, `mcc_share.c`, `mcc_load_network.c`); existing gameplay authority and
transport checks are not bypassed.

The public internet listing uses the common OpenCE version 29 discovery format.
This lets GulchCE discover both families without modifying the relay, signalling,
WebRTC or signed listing formats. OpenCE can therefore see an MCC listing, but
its subsequent game advertisement rejects the join. Direct invitations pass the
same game discovery and host admission checks. The listing is not permission to
join or load a map. Every MCC simulation or message change increments
`HALO_PORT_NETWORK_VERSION`; the wire manifest follows that version.

## Versions

The native builds' network code has a version, an unsigned 16-bit number
(`HALO_PORT_NETWORK_VERSION` in `port/linux/include/halo_port_limits.h`),
raised for incompatible message changes or new rules both peers must
understand. Optional messages and flags can keep the version if older
peers ignore them safely or never receive them and newer peers can play
without them. Check both host and client combinations before recording a
format change. A host puts a
version in its game's advertisement (reserved bytes that hosts built before
there was a version send as zeros, so they are version 0). A client does not
join a host of a version it does not play with: it shows a message box that
says which of the two is newer, with both versions ("update the game" or "ask
the host to update"), and stays in the list of games.

Arena Evolved is of version 46 and plays with 43 to 46 (`HALO_PORT_NETWORK_VERSION_OLDEST` to
`HALO_PORT_NETWORK_VERSION_MAXIMUM`); its hosts advertise 44 (`HALO_PORT_NETWORK_VERSION_ADVERTISED`) with the
capabilities and preview flags, as OpenCE 1.1.0's do, so clients of 44 (Arena Evolved rc11 and later, OpenCE 1.0.8)
still join them, and a client of 46 asks for 46's lobby features by the join request's bits. Arena Evolved's own
distributed message kinds are 200 to 220; a machine that joined at a version before 46 (Arena Evolved before
1.0.0-rc14) numbers them 108 to 128, and is spoken to in its numbers (`port/linux/game/ae_net_kinds.c`).

Version 46 hosts advertise 44 by default in system link and signed
internet listings. This lets a 44 client find the game and join with a
plain 44. After opening an internet tunnel the client reads the same
game advertisement as on system link. Two bits of its flags distinguish
hosts that can list the same version. They are separate from the signed
listing's flags.

Version 46 hosts report the map format in a previously reserved byte of
the signed listing's stamp, regardless of the advertised version. Older
clients skip that byte. It has no effect on joining or loading the map.

| Host advertisement | Version 46 client's join word |
| --- | --- |
| Bit 3 clear | Advertised version with no feature bits |
| Bit 3 (capabilities) alone, listing 43 to 45 | 45 with bit 14 for UTF-8 chat and bit 15 for enemy vehicle entry |
| Bit 3 and either bit 4 (preview) or an explicit 46 | 46 with the same features and bit 13 for lobby status |

A 45 client ignores bit 4 and still joins with its 45 features. The host
checks the version before recording each connection's features. A plain
join offers none. The pre-join preview is separate. A 46 client asks for
the roster of an in-progress game only when the host advertises both
bits. Otherwise the client uses the older preview.

Enemy vehicle entry requires bit 15. While enabled, the host advertises
at least 45 and refuses machines without the bit. Each round starts by applying
the dedicated server override and removing incompatible machines before
sending settings. Late joiners are checked against those same settings.
Disabling the rule restores the configured advertisement for the next game.

A version raised for a change compatible with the previous version
(the messages exchanged with it stay the same and neither side changes
anything the other's game needs to know) keeps
`HALO_PORT_NETWORK_VERSION_OLDEST`; a change it cannot play with raises
`HALO_PORT_NETWORK_VERSION_OLDEST` to the new version. A host advertises
`HALO_PORT_NETWORK_VERSION_ADVERTISED`, or `network.advertise_version` when
this build plays with it, in its advertisement and its server browser
listing: builds from before the range join only a host of their own version,
so a host can set 43 to let the players of Build 344 in, at the cost of
turning away the released builds of 44. A version raised for a change the one
before it still plays with keeps `HALO_PORT_NETWORK_VERSION_OLDEST`; one it
cannot play with raises it, and its row in `delta.h` is breaking. A host
keeps the version word of each joining machine's request (0, a machine that
tells none, is taken): it refuses a machine below the oldest version a game on
the current map takes, and when its map becomes an MCC map it drops a machine
below `HALO_PORT_NETWORK_VERSION_OLDEST_MCC` with the rejection code that says
to update. Version 1 was the first of this
netcode; version 2 lets a machine join a game in progress; version 3 puts
each player in its slot of the host's player list on every machine;
version 4 plays the European (PAL) maps as the North American ones
(`port/linux/game/pal_tags.c`); version 5 corrects a client's own player
against where it had them at the tick the host has them at, and checks
what the machines send each other more closely; version 6 sends a unit's
state and a player's input without the parts that are their defaults, fills
each datagram, sends damage and pickups only to the machines they concern,
stamps a hit with the host's tick the client had heard of, and checks hits
and a client's own player's moves more closely; version 7 sends with a
killing blow its killer's score after it, and with a body's state that it
is dead; version 8 is the first whose clients play by the host's rules
(below), so a build without them joins no host of it; version 9 tells
every machine of a player the host dropped for cheating, each client
tells the host its Discord user, and a machine's join request carries its
hardware id; version 10 sends every player's ping for the scoreboard;
version 11 sends with the game's settings its gametype's PC options;
version 12 plays the campaign together (co-op, above), drives the host's
actors on its clients and sends the flinches and deaths the host picked;
version 13 drives up to 1056 of the host's AI units on its clients (co-op's
extra enemies), where 12 drove 288; version 14 sends co-op's device positions
and its units opening and closing; version 15 sends co-op's allegiances with
its presentation, a message of another size; version 16 has a client's input
say which structure BSP it has loaded (co-op); version 17 breaks the host's
glass and destructible scenery on every machine (and takes a client's hits on
scenery), sends the cluster a co-op cutscene keeps active, and leaves a
failed co-op mission's revert to the host; version 18 sends with an object
the bitmap of its shaders it draws with when its actor variant set one (co-op:
the Elite major's and commander's armor); version 19 sends with the game's
settings whether co-op's players collide with each other (Server Setup's PLAYER
COLLISIONS: each machine's players then pass through the others'); version 20
lists a public game with a password with its invite's token sealed with the
password's key (`p2p_lobby.c`), a listing of another layout; version 21
sends each killing blow again reliably and an object come to rest three
times (a client waits for a player's blow before its body dies without one),
and switches co-op's BSP on the host's crossing alone; version 22 names a
Halo Custom Edition map `custom_maps\<name>` in the game's settings, and a
client without the map it names is told which map it misses and where to
put it; version 24 sends the gametype's PC vehicle set, with which every
machine places all of the map's vehicles; version 25 (OpenCE build-169)
carries each unit's integrated light (flashlight) in the host's object
states, with a bit saying it was sent, so a client that missed a press, or
joined after it, shows the light as the host has it; version 26 has each
machine say its WebRTC in internet play's signalling (a native build's
certificate, a browser's ICE credentials too), so that browsers play
(port/linux/README.md, "Browsers"); version 27 shares Custom Edition maps
(below, "Map sharing"): a client asks the host for a map it lacks, and the
game's players reach each other to send it; version 28 (OpenCE build-201)
holds the players of a machine still downloading the map out of the game
until it has the map, keeps a multiplayer map's first scripted BSP, leaves
dynamic lights and the flashlight on past the Xbox game's player and vehicle
limits, and readies a second weapon picked up while firing; version 29
(OpenCE build-206, ChupathingyCE 0.7.5b) names a Custom Edition map by its own name (`custom_maps\hugeass`, which every
screen shows) and says which version it is by the map version of the game
record, its hash's first 32 bits (the header checksum before), which a
client finds its file by (below, "Map sharing"); version 30 carries an
elevator's riders by its movement of the same tick, which the Xbox game did
a tick late, so that every machine moves them alike; version 31 puts the
Xbox game's begin game, graceful exit and pregame keep-alive field lists
under their own messages (its table had each on its neighbour's) and makes
the keep-alive a long, as it was sent: not a byte on the wire moves but the
keep-alive's last two, the sender's stack before and zero now, and the
table's record changed with it; and with it, every machine drops a datagram
of the netcode stamped more than 15 seconds from its sender's latest, the
host takes a client's hits, Discord user and readiness only over its
connection, and the host answers each machine's datagrams where they come
from, so that a second copy of the game on one computer, on a port of its
own, plays too; version 32 sends the host's mouse aim assist policy
(distributed message 90, `network_host_policy.c`), which a client must not
ignore, and has a client's input say whether its player plays co-op with
friendly fire; version 33 sends with the game's settings whether co-op's
players hurt their AI allies (Server Setup's ALLY FRIENDLY FIRE: the host
then deals the players' hits of them no damage); version 34 takes clients'
hits on, and sends the host's damage to, the map's scenery and devices
whose shield is all damage can break (Rat Race's energy shields, a Custom
Edition map's tripmines), which version 17 left out as having no body to
destroy, and has every machine run those shields' stun and recharge itself;
and the host deals what such an object deals itself (its shield or body
breaking: a tripmine a client's player threw going off under the host's
vehicle), which a client no longer reports and the host took from no one.
One made in the game, a tripmine, is at an index of its own on each machine:
the host takes a client's hit on its copy as one on the host's nearest where
the client had it, and a client the host's damage to one as damage to its own
copy nearest the damage. Then version 35 sends with the game's settings the
options of OpenCE's gametypes (SWAT, Infection, Gun Game and Hardcore:
`port/linux/game/game_modes.c`), which make the gametype's PC options 0x2C
bytes where they were 0x1C, and the game settings record 16 bytes longer; and
in an Infection game the host sends its round in the game type's state
(`struct distributed_infection_state`: each player's role and score, the
round's phase and winner) in place of Slayer's, which each client checks whole
before taking it. Then version 36 sends the host's shield effects (distributed
message 91, `network_host_policy.c`: the shield glow, its Light Show reach
and the overshield effect, Server Setup's SHIELD EFFECTS), which every client
draws in place of its player's own, so that a build that would draw its own
cannot join. Then version 37 sends with a game's LAN advertisement (the fourth
of its reserved bytes) and internet listing (the first byte of its stamp) the
game's kind: an OpenCE gametype's mode and Hardcore
(`port/linux/game/game_modes.h`'s `game_modes_kind`), which the server
browser names in its gametype column ("SWAT", "HC CTF"); a browser takes a
mode for a Slayer game only, and one it does not know as none. Then version 38
lets the host's shield effects be `players` (SHIELD EFFECTS' PLAYERS' OWN), a
value of distributed message 91 that tells each client to draw its own
settings', not synced. Then version 39 marks a dedicated server's game (a
host with no player of its own, `halo --server`: "Dedicated servers"
below) with a flag of its LAN advertisement (`HALO_PORT_ADVERTISED_DEDICATED_FLAG`,
0x04 of the third reserved byte) and of its internet listing (32), which
the server browser shows. With no new version, each client then tells the
host its build (distributed message 92, `_distributed_message_client_build`,
reliably once a game after its ready, over its connection alone): its
number, configuration, the label it shows ("OpenCE Linux | build 282
(release)"), the GitHub repository it is made from (owner/name, which the
build scripts take from CI's `GITHUB_REPOSITORY` or the checkout's origin
remote) and the mods it plays, a line each ("folder version", in the load
order); the host keeps it printable and logs it once, and a dedicated
server shows it in `/api/players` (`client`). A host without the message
drops it as a kind it does not know.
Arena Evolved's own additions, none of which raised the version: older builds
drop an unknown distributed message kind and zero and ignore a reserved
options byte. Distributed messages 98 and 99 (`_distributed_message_mark_up`
and `_down`, Arena Evolved 0.7.2-beta) carry a teammate's mark to the host
and the host's relay of it; 100 and 101 (`_distributed_message_call_up` and
`_down`) the communication wheel's calls, and 102 (`_distributed_message_medal`)
the medal the host worked out for a player's machine (0.7.3-beta). The
gametype's PC options take the byte after FORCE TEAM SPAWNS, the first of
OpenCE's reserved bytes, for JUMP (`jump_percent`, 0.7.3-beta: 0 is Halo CE's
jump, else 50 to 200 percent), and the next three (0.7.5) for WEAPON PACKS' second mask byte (`weapon_pack_high`,
slots 9-16) and each loadout slot's START pack (`pack_start`); the struct stays 0x2C bytes, and a future
OpenCE field in that byte collides with it, to settle at the next OpenCE merge.
Distributed message 105 (`_distributed_message_ae_variant`, 0.7.5: `ae_variant_ext.c`) carries the host's extra gametype
settings (the `AEXV` block of a gametype file, `ae_variant_ext_rules.h`: rounds, traits, objective and King rules) to
every client, reliably when it is ready and when they change; a build without it drops the kind and plays a zero block,
which is Halo CE's rules. A TERRITORIES game (King engine, teams, mode TERRITORIES) also appends a tail to the King
engine's state (`ae_h2_king.c`): after the state and Multi-Hill's `king_extra_hills_network_state`, a record of the
magic `AETR`, the count of hills in play (at most 8; Multi-Hill alone stays at 5) and, per hill, its id and its owner
team (-1 none). Other King games send the old two sizes, byte for byte. A reader that does not know the tail (OpenCE,
Chupa) takes the whole King state as a bad one, so a TERRITORIES host refuses a machine that is not Arena Evolved at the
join (rejection code 67, a chat line to the game, once a minute) and drops one that is in the lobby when the gametype
changes to it.
Distributed message 107 (`_distributed_message_ae_pgcr`, 0.7.6: `ae_pgcr_stats.c`, `ae_pgcr_rules.c`) carries the post-game
report's summary of one player, from the host to every client, reliably, once for each player when the game ends: a length
byte and up to 165 bytes (`ae_pgcr_encode`, little-endian: version 3 (rc2; 1 and 2 are still read), the player's slot, best
spree, multikills and headshot kills as 16 bits, the player killed most and the player killed by most most (a slot, 255 for
none) with their counts, up to six weapons as the killing damage's tag (32 bits) and kills (16 bits), up to 32 medals as id and
count, the eight players traded most kills with (version 2), then version 3's 26 bytes: the damage dealt and taken (32 bits
each, a full shield and body being 100 points), the melee, power weapon, grenade, assassination, splatter and stick kills,
kills as the flag carrier and the seconds carrying it (16 bits each), bomb plants and defuses (8 bits each)). A medal numbered
`AE_PGCR_WIRE_FIRST_MEDALS` (118) or higher is not in the medals' list, as the builds that do not know it refuse a summary with
one: it goes after those 26 bytes (a count, then id and count each), which they do not read. The block is of
one size (175 bytes with the header). The host sends each player's summary twice: first as a version 2 form in the block of the
builds before version 3 (121 bytes of data, three weapons, none of the rc2 counts), then as version 3. A build that knows version
3 keeps the second in place of the first (a version 2 block never replaces a version 3 one); an older build takes the first by its
size and drops the second, as it drops any block of a size it does not know. A version 2 summary from an older host is read with
the version 3 numbers empty (`extended` 0: a dash on the screens, never a zero); a client takes it from the host's stream alone and keeps it
(`ae_pgcr_data.h`) until the next game starts. A build that does not know the kind drops it (`header.type >=
NUMBER_OF_DISTRIBUTED_MESSAGES` is refused before any reader), and a host that is not Arena Evolved sends none: the report then
reads the synced statistics only. The host also writes `player->statistics.shots_fired` and `shots_hit` (synced since Halo CE's
own `distributed_player_statistics`, never written before): a round is a trigger pull, a shell is one, a hit is a shot of
that player that landed on another player (one a tick).
Distributed message 106 (`_distributed_message_ae_round`, 0.7.6: `ae_round_net.c`, `ae_round_wire.h`) carries a
round mode's state (an ELIMINATION gametype: the AEXV block's mode, the Slayer engine) to every client, reliably when it
changes and every two seconds: the round, its phase and start ticks, the wins, the danger zone's centre, start radius,
phase times and start, and per player their state (alive, down, out, waiting, revived), revives, a revive's progress in
sixteenths, its reviver, the down spot (sixteenths of a world unit) and, with BLEEDOUT on, the seconds a downed player's marker has left (one byte, 0 none). At most 38 + 16 x 13 bytes; a reader takes only
a body of exactly the size its count gives, every field in range. A client freezes the round's countdown and counts lives
within the round from it; the rules are the host's. A round mode's host refuses a machine that is not Arena Evolved at
the join (rejection code 68, a chat line to the game, once a minute) and drops one in the lobby when the gametype
changes to one.
AE grenade types (0.7.6, `ae_grenades.c`, `ae_grenade_catalogue.h`): a gametype's grenade mask (bit n: catalogue id n,
0 the EMP) is the options' byte 0x2B under the AE weapon cache (`ae_weapon_selection.h`'s `grenades`), which travels
with the variant; a build without the cache stores no mask (0x2B is `weapon_pack_top` there) and plays grenade types
only as its own test override, refusing remote machines while it is on. A gametype without them is byte for byte as
before. Distributed message 108 (`_distributed_message_ae_grenades`, `ae_grenades_network.c`, the entry
`ae_grenade_wire_rules.h`, 20 bytes) carries, from the host to every client and reliably, each player unit's grenades of slots 2-9 and its scramble,
and each vehicle's stall, on a change and every 2 seconds while there is any; nothing is sent in a game whose mask is 0.
The extra slots live beside the unit (the MCC side table, `mcc_grenades.c`), never in `distributed_inventory`, whose
frag and plasma stay the wire's. A machine tells its grenade layer's version in its join request's machine name: a
feature mark three characters before the end (`AE_SILENT_JOIN_FEATURE_MARK`, beside the pack level's character, the
name cut one character earlier still): bit 0 the layer, bits 1-3 its version, bits 4-7 the top of its grenade pack's
sha256, told only when the pack was read and taken. A host whose game has grenade types it plays refuses a machine that
does not tell its own version and pack, with rejection code 68, and drops one in the lobby when the gametype changes to such a game. A stalled
vehicle's driver prediction is ignored by the host while the stall lasts; every machine stalls it in its own update.
The grenade pack is added to a map after every other pack, so every other tag's index is the same with or without it.
Distributed message 93 (`network_damage.c`) needs no new version either,
as a host that does not know it drops it: a client whose players' shots
leave from elsewhere than their units' cameras (a VR build, whose weapon
fires from the player's hand) sends the host where from, unreliably when it
changes and every eighth tick: an offset from the camera of no more than 0.4
world units (a player leaning out and an arm). The host keeps it a second,
for that machine's own players only. When none of the shooter's eyes (nor a
vehicle's gun) had a line to a reported hit's target, the host's line of
sight check then also looks from the hand, with the line from the eye to it
clear (a hand through a wall does not hit) and the hand where one firing at
the target can be: no more than 0.05 world units behind the eye along the
line to the target, 0.2 to its side and 0.1 above it (a client cannot claim
a hand far past a corner). Such hits are counted in the host's log, and the
host's `network.fire_origins` (true by default) turns the hand off.
Then version 40 adds to the join request (`message_client_join_game_request`,
0x70 bytes before) a Discord account's pass, 170 bytes, and its proof, 64
(`port/linux/src/player_link.c`; `docs/master_protocol.md`, "Player keys,
links and passes"), all zero for none: a dedicated server refuses a machine
from a VPN's, Tor exit's or datacenter's address with one of five new
rejection codes (`_rejection_code_vpn_link_required` and the four after it,
`port/linux/game/network_link.c`), and a client refused with the first joins
again at once with its pass, bound to the tunnel's session. A build before
them shows the codes as the game being closed.

Then version 41 changes both vote messages' entries (`network_votekick.c`:
the request's first byte, once the player's index, is the vote's kind; the
status's first byte, once the player's index, is the kind, and it carries
the no votes), adds `_rejection_code_address_full` (a host's
`server.max_machines_per_address`), and a dedicated server's map vote
(`network_map_vote.c`), in the lobby too, over the machines' streams as map
sharing's: the host's choices (map and gametype, 8 at most), their votes,
the time left and the winner (`_distributed_message_map_vote`, 94, to each
client reliably every second and as it changes), and a client's choice
(`_distributed_message_map_vote_choice`, 95), taken only from the machine's
own stream, at most four a second, one counted per machine. A co-op
game's flags also tell its clients whether the host is a dedicated server
(`_network_game_cooperative_dedicated_bit`: its loading zones then ask for
most of the living players).
Arena Evolved 0.2.3-beta to 0.2.5-beta named such maps' files for their
hash (`hugeass_1a2b3c4d.map`): they are still found, and are given their own
names back where no file of that name is there. Arena Evolved follows OpenCE
from version 32 (0.3.5), to 38 from 0.3.9, to 39 from 0.5.0 (OpenCE
build-282 on) and to 41 from 0.7.5 (OpenCE build-334 on): it joins hosts of
41 alone. (The Delta paragraph below is 0.3.9 to 0.4.3's, on 38, until the
ChupathingyCE merge brings its new wire.)

Then version 43 is OpenCE's, taken for the wire alone (OpenCE 42 and 43, so that this build joins an OpenCE
43 host and the reverse; a build of 41 joins neither). It changes: the join request, which carries the
sender's network version (a word, 0x70 + 170 + 64 + 2 bytes); the game settings record, which ends in two
SHA-256 identities of an MCC map's content and metadata (64 bytes, zero for every map this build plays; 13,200
bytes at 128 slots, so `ae_chupa_link_settings_size` has a row for 42 and later); every distributed message's
header, 12 bytes: `checkpoint_epoch` after the tick. The host advances the epoch with each game (never 0) and tells
each client in `_distributed_message_checkpoint` (96, reliably, the header alone, sent ahead of the objects'
snapshot: `network_objects_client_asked`); a machine takes the messages of its own epoch alone, a client with
none takes the boundary alone, and the lobby's own messages (voice, votes, map sharing, Arena Evolved's early
kinds, `_distributed_message_ae_flow`) carry 0 and are never checked against one. The kinds are OpenCE's:
`mcc_grenades` 97, `mcc_campaign` 98, `mcc_object_names` 99, `mcc_game_speed` 100, and OpenCE's 101 to 107
(retired, MCC package sharing, MCC admission and load progress, the map's riding choice), which this build drops as
kinds it does not know. Arena Evolved's own kinds moved up by 8, to 108 to 127 (what the sections above write as 100
to 119 is the old number: `mark_up` 108, `medal` 112, `ae_variant` 113, `ae_round` 114, `ae_pgcr` 115, `ae_grenades`
116, `ae_cache` 117 and `ae_cache_echo` 118, `ae_map_answer` 119 and `ae_map_ask` 120, `ae_server_admin` 121,
`ae_server_offer` 122, `ae_server_lobby` 123, `ae_flow` 124, the grenade shot's 125 and 126, `ae_script_sleep` 127), so
none is a kind an OpenCE 43 build knows; they stay ignorable by it (past its `NUMBER_OF_DISTRIBUTED_MESSAGES`).
A unit state's parts byte has two more bits that this build only reads past: bit 6, a scripted pose (five vectors,
30 bytes, after the camouflage part), bit 7, a rider's deck on a vehicle (28 bytes, after the up part). This build
plays no scripted pose and no riding (OpenCE's `network.vehicle_riding` is off unless its host turns it on), and
plays OpenCE's MCC admission, package sharing and load progress (kinds 103 to 106) as OpenCE does; AE's own earlier MCC
join envelope (`mcc_protocol`, version 61, join wrapped in kind 98) is retired. MCC's own stock and Workshop maps read in place
(`<name>@mcc`, `<name>@ws<id>`) have no package: AE machines identify them by name and map version, an OpenCE client does not play them.

Then version 44 is OpenCE build-355's (taken for the wire: version 44 changes no record, header or message layout from
43's; OpenCE raised it for its MCC package workflow, c3e124ea2: offers automatic under Map Sharing, a dedicated MCC host,
a joiner satisfying omitted base resources with its own validated files). This build announces 44, joins 44 alone, and on
a map that is not an MCC map plays exactly as it did on 43. MCC admission and sharing (kinds 103 to 106) are not played yet:
see "MCC maps with OpenCE" below when that work lands.

`port/linux/network_format.txt` records the wire format of the current
version (`tools/network_format.py`): `test_linux_port.py` fails when the
sources' messages, kinds, bits, structs sent whole or the sizes of their
arrays differ from it. (Arena Evolved's record differs from OpenCE's in
three items that send the same bytes: ChupathingyCE's packet table puts the
begin-game and keep-alive field lists under their own messages
(`network_messages.c`: the Xbox table had each on its neighbour's, so the
wire's begin game is a short and padding, its keep-alive a long), and
`network_distributed.c`'s `DISTRIBUTED_TIME_WINDOW_TICKS` is a local check.)

Arena Evolved announces 38, the table's newest (`delta.h`), and joins hosts
of 38 alone (from 0.3.9; 30 to 32, 34 to 36 and 38 are breaking rows: the
elevator's riders, the keep-alive table and datagram tick window, the host's
aim assist policy, scenery shields and tripmines dealt by the host, OpenCE's
gametypes' longer game settings record, the host's shield effects and its
PLAYERS' OWN). It plays with OpenCE build-268 (network 38), both ways, while
they stay on 38; OpenCE hosts of an older version are refused (OpenCE
build-244 to 256's 32 and main's 36 among them), and OpenCE clients that do
not join 38 do not join Arena Evolved's games, and are told the host is
newer. Its Delta wire ID is its own, `chupa-38z`, from 0.3.9 (`delta.h`; the
letter z keeps it apart from any ChupathingyCE release's wire of 38),
with a range from ChupathingyCE 0.8's `chupa-32a` to it
(`port/linux/src/ae_delta_wire.h`): its host advertises `chupa-32a` in the
old slot and the range `chupa-32a` to `chupa-38z`, so ChupathingyCE 0.8's
clients join it by Delta, whatever its number. ChupathingyCE 0.8.0f plays a
host by the number it advertises (38 here: the longer game settings record,
static targets, message 91), and says 36 in its Delta HELLO; a Delta machine
whose HELLO says a version under 35 (ChupathingyCE 0.8.0e and older, Arena
Evolved 0.3.6 to 0.3.8) can't read this host's record, and is dropped with a
notice (`port/linux/game/ae_chupa_link.c`). As a client it joins a Delta host
whose range has `chupa-38z`, or whose wire is `chupa-32a` (ChupathingyCE 0.8's
hosts, which announce 32 and send every machine the 13,120-byte record), and
plays it by the number the host advertises, as ChupathingyCE 0.8.0f does: a
record of 35's layout from 35 on, else the older one, widened before anything
reads it (OpenCE's game types off); from 34 shield-only scenery and devices
as static targets, under it neither, a static target's own damage reported as
the client's hit. Arena Evolved 0.3.4-beta and earlier were
on ChupathingyCE 0.7.5b's `chupa-29a`, 0.3.5 on `ae-32a`, and 0.3.6 to 0.3.8
on ChupathingyCE 0.8's `chupa-32a` (network 32). ChupathingyCE's signed legacy tables
(Delta, `docs/delta.md`) are not fetched unless `network.legacy_table_fetch`
is on (off by default). Internet play's signalling is OpenCE's version 4
alone. Arena Evolved's own rules travel in the gametype's flags, which a
client that does not know a bit leaves alone. Arena Evolved's own rule on
top: a game with a password never has its invite sent to the game list's
site (`browser.c`: not listed, not claimed, not reported, hosted or joined
through the password).

Version 30 carries the riders of an elevator by its node's movement of the
same tick (sampled before the machine updates, applied after its node
matrices are made: they were carried by the tick before, and went the wrong
way on the tick an elevator reversed), takes a stopped elevator the unit
stands on as riding it (the host takes only where the client's player is
across, not how high), and has a client discard the height of the host's
correction on the elevator it was recorded on up to 4.0 world units; version
31 sends the pregame keep-alive as the 4 bytes its field list always had (the
last two 0, not the sender's stack), drops a datagram stamped more than 450
ticks (15 seconds) from the latest taken from its sender (over a sender's
stream any stamp is taken, and a far one moves the latest), takes
client_ready, client_identity and hit reports from a client's stream alone,
and lets a second game on one computer play (a client takes another port if
the client port is in use; the host answers a machine at the port its
datagrams came from); version 32 adds the host's policy on aiming assist for
the mouse and keyboard: message 90 (12 bytes: the header, a 16-bit 0 or 1,
16 bits of 0) to a client when it has loaded and to every client when the
host's `network.block_mouse_aim_assist` changes, which a client honors by
turning the view's magnetism off for a player aiming with the mouse; a
client is blocked until a host of 32 or later speaks, and a host never takes
the message. A client's input entry says in its third byte (padding before)
whether its player plays co-op without friendly fire; this host reads it and
decides friendly fire by its own setting. Messages 87 to 89 are OpenCE's
text chat, which Delta chat bridges (`docs/delta.md`, Chat): a build without
them drops them as unknown, so they take no version of their own.

A host checks a joining client's version only as "Versions" says (a game on an
MCC map): the client reads the host's from its advertisement and joins only a
version it plays with. The
built-in range is HALO_PORT_NETWORK_VERSION_MINIMUM to
HALO_PORT_NETWORK_VERSION_MAXIMUM (halo_port_limits.h: 43 to 44 in Arena Evolved): versions
that differ from one another only in messages the other machine drops, not
knowing them. The historical example is version 10 (OpenCE's build-73),
which added the host's message of the players' pings, which a machine of
version 9 drops. Today this build has version 29 (OpenCE build-206 onward, while OpenCE stays on 29), and
the range's floor is the newest version that broke compatibility (11). Arena
Evolved's own floor is higher than the range: it refuses hosts below 29
and tells the player that the host needs to update (see above).
The game browser lists the range's games.

Version 43 also carries a rider standing on a vehicle: the deck part of a unit's
state and the host's riding decision for the game, made at its start and
kept until the map ends, a co-op flag of the game's settings
(`_network_game_cooperative_vehicle_riding_bit`, bit 3;
`port/linux/game/vehicle_riding.c`).
It also carries a rider's cabin: its enclosure verdict while it stands as
well as in the air. It ships with the rest of version 43, which no released
build has.
The deck part's verdict bits (1 open, 2 enclosed, 0 unknown) are sent in
every window tick, riding included. Riding, they carry the standing cabin
verdict (its grace counted by the sender: the host for its broadcast, a
client for its own riders' predictions); in a protected jump,
its raw sample; in a shallow jump, the air verdict as before. Bit 3 of the
flags (the part stays 28 bytes) says that a verdict in the air is cabin
evidence, a protected jump's sample or the host's word for it, rather than
that legacy one. A client takes the host's verdict for the cabin of its own
player and of every other rider, whatever its own samples say.

The host takes a rider's word in its vehicle's frame and checks it there; a
client places riders on its own copy of the deck. The host takes the words of
the players riding in a second pass, after the vehicles of the tick have moved
(the first takes those on foot), so a word naming a place on the deck is
checked against the deck where it now is.
For a round trip and a jitter after the host's copy or the client's changed
between riding and not (a take-off or a landing the two disagree about), a
word within `debug.riding_transition_leash` (0.25 world units, host only) of
where the host's copy stands is taken as the place it names in the world
rather than as a deck place: a position allowance during the disagreement,
never a speed. A vehicle's netcode writes (the host's snaps, a client's corrections)
carry its riders along but are recorded apart from its motion, in a
correction each vehicle keeps, so they never count as the deck's speed. A
vehicle a client follows (the host's word is its place, not its updates) is
measured by the time elapsed since the rider's last tick, and a change of the
vehicle's role (simulated or followed) takes no correction across it.
None of this adds a byte: the cabin bit (bit 3 of the flags) is the only change to the deck part,
which stays 28 bytes, and the version stays 43.

Message 107 carries the host's riding rules: the map's choice (its boolean
`vehicle_riding` global or startup call; none when the map makes none) and
the host's latched `debug.riding_` values (damage speed, teleport step, moved
alone, air grip, look carry, enclosure grace ticks; not the transition
leash, which only the host uses). The host sends it reliably to every client
at each map start, again when either changes, and to a late joiner at its
ready. A client prefers the choice to the cooperative bit and takes the
values over its own config (clamped as its own latch clamps them) until the
next game; before the message it keeps its own. The values are the latched
ones, so a config change on the host waits for the next map; a co-op host's
revert or saved-game load reads the config again, and the new values are
sent again then. It ships with
the rest of version 43, which stays 43.

The client also appends an optional platform byte to its reliable build
message (`_distributed_message_client_build`, `network_distributed.c`), and
the host can send a reliable platform map (`_distributed_message_platforms`,
machine index to platform) to every client. This is display metadata only;
builds without it continue without platform indicators.
OpenCE network version 42 adds MCC package identity, admission and host-only
sharing to the shared agreement. Join requests carry this version explicitly;
settings carry a zero MCC identity for Xbox/CE. Checkpoint epochs, recovery,
scripted poses and shared boat/console fixes require matching peers.

Then version 43 changes what the machines simulate and send: on an MCC map a
vector damage impulse follows the damage's direction (`mcc_damage.c`), and on
every map a vehicle on its side (`vehicle_is_flipped`: its up below 0.2)
throws its riders, as the retail game does, not only one upside down. Chat
lines carry `_chat_line_host_bit`, and the chat settings the host's machine
(`_chat_config_host_machine_bit`, `network_chat.c`), so every machine draws
the host's name white; a co-op cutscene's sound event carries in `target` the
milliseconds the host has played of it, so a machine that joins during it
starts it there (`coop_sound_sync.c`). A host now waits for a machine's MCC
conversion (message 106) out of that machine's allowance: holding a round's
start beyond the ordinary wait spends it, time not holding earns it back at a
third of the rate, up to the round's limit (`mcc_load_network.h`), so a
machine that pulses without converting cannot hold every round's start. A
version 42 build computes MCC impulses the other way, and its scripted poses'
validation drops the message's other units with a bad pose.

Version 43 also carries a rider standing on a vehicle: the deck part of a unit's
state and the host's riding decision for the game, made at its start and
kept until the map ends, a co-op flag of the game's settings
(`_network_game_cooperative_vehicle_riding_bit`, bit 3;
`port/linux/game/vehicle_riding.c`).
It also carries a rider's cabin: its enclosure verdict while it stands as
well as in the air. It ships with the rest of version 43, which no released
build has.
The deck part's verdict bits (1 open, 2 enclosed, 0 unknown) are sent in
every window tick, riding included. Riding, they carry the standing cabin
verdict (its grace counted by the sender: the host for its broadcast, a
client for its own riders' predictions); in a protected jump,
its raw sample; in a shallow jump, the air verdict as before. Bit 3 of the
flags (the part stays 28 bytes) says that a verdict in the air is cabin
evidence, a protected jump's sample or the host's word for it, rather than
that legacy one. A client takes the host's verdict for the cabin of its own
player and of every other rider, whatever its own samples say.

The host takes a rider's word in its vehicle's frame and checks it there; a
client places riders on its own copy of the deck. The host takes the words of
the players riding in a second pass, after the vehicles of the tick have moved
(the first takes those on foot), so a word naming a place on the deck is
checked against the deck where it now is.
For a round trip and a jitter after the host's copy or the client's changed
between riding and not (a take-off or a landing the two disagree about), a
word within `debug.riding_transition_leash` (0.25 world units, host only) of
where the host's copy stands is taken as the place it names in the world
rather than as a deck place: a position allowance during the disagreement,
never a speed. A vehicle's netcode writes (the host's snaps, a client's corrections)
carry its riders along but are recorded apart from its motion, in a
correction each vehicle keeps, so they never count as the deck's speed. A
vehicle a client follows (the host's word is its place, not its updates) is
measured by the time elapsed since the rider's last tick, and a change of the
vehicle's role (simulated or followed) takes no correction across it.
None of this adds a byte: the cabin bit (bit 3 of the flags) is the only change to the deck part,
which stays 28 bytes, and the version stays 43.

Message 107 carries the host's riding rules: the map's choice (its boolean
`vehicle_riding` global or startup call; none when the map makes none) and
the host's latched `debug.riding_` values (damage speed, teleport step, moved
alone, air grip, look carry, enclosure grace ticks; not the transition
leash, which only the host uses). The host sends it reliably to every client
at each map start, again when either changes, and to a late joiner at its
ready. A client prefers the choice to the cooperative bit and takes the
values over its own config (clamped as its own latch clamps them) until the
next game; before the message it keeps its own. The values are the latched
ones, so a config change on the host waits for the next map; a co-op host's
revert or saved-game load reads the config again, and the new values are
sent again then. It ships with
the rest of version 43, which stays 43.

Version 44 unifies MCC offers under Map Sharing and lets a receiver satisfy
omitted base resources with its own validated local files. Message layouts
are unchanged; the changed sharing agreement requires matching peers.

Chat lines use UTF-8 in their existing 64-byte field starting with version 45.
The host sets bit 3 in its chat settings when it accepts UTF-8. Until
then a client sends ASCII. A host sends UTF-8 only to machines that
offered it on joining. Others receive ASCII for the same channels.

Version 46 adds two messages on reliable streams during pregame. Once
a second the host sends `_distributed_message_lobby_status` (111) to
machines that asked for it. It carries the host's clock sample, round
trips in milliseconds indexed by machine (including NONE for unknown),
and the co-op extra enemies setting for display. The client echoes the
sample in `_distributed_message_lobby_reply` (112). The host accepts
one reply to the current sample on the joined machine's connection.
Clients discard stale readings after three seconds. Earlier versions
can still play, without this exchange.

Before joining a game in progress, a 46 client can ask the selected
host for a page of up to eight players. Both the request
(`_message_client_preview`, 126) and response (`_message_server_preview`,
127) are 254-byte datagrams including their headers. The request carries
the host's advertised nonce, a random challenge and the page's first row.
The client checks the source, nonce, challenge and requested page before
using the reply. Looking at a page takes no player slot.

The host lists Red before Blue. The client pages each column separately,
so the visible Blue players can span two replies. The client asks for
missing pages first, then refreshes the oldest visible page. A change
of host, total player count or Red count invalidates the cached rows.

The server offers up to six choices. Every ballot starts with the
original eight-slot status, including the short scenario names. For a
ballot with Custom Edition or MCC maps, the host appends six 128-byte
level names only for machines that requested version 46 lobby data.
The paths let the menu find the right local thumbnail when maps share
a scenario name. Older clients still receive only the original status.

A version 46 client can vote on all seven or eight choices from an older
server. It sends back the original choice index. These ballots carry
only short scenario names.

Shield Look uses an optional reliable host policy (distributed message 113).
The host sends it on ready and on change. Its value is 0 for Classic only
or 1 to allow each player's choice. A client starts with 0 and keeps it
with a host that sends no policy. Earlier builds discard the unknown
message. Message 91 still controls glow and overshield independently.
Co-op uses each player's settings. No arc, shader or simulation state
crosses the connection.

The kill feed (`display.kill_feed`) has an optional host policy too
(distributed message 114, `network.kill_feed`), sent as Shield Look's is: 1
lets each player's own setting decide, 0 turns the feed off for everyone. A
client starts with 1, so with a host that sends none it goes by its own
setting. Earlier builds discard the message; they have no kill feed to turn
off. The network version stays 46.

A player killed by a biped that is no player's (an AI enemy) is told to the
clients as one killed by an empty vehicle is: a bit of the dead player's state
(4, a living player's shield bit) and one of the killing blow's flags (3).
Only the extra line for bystanders uses this hint. The victim keeps the
ordinary death message. Earlier builds ignore both bits, and older hosts
leave them clear. The network version stays 46.

For a vehicle pushed by its own looping effect, the host marks bit 4 of
`kill_flags` on the damage aftermath event. Earlier clients read those flags
only on killing blows. Earlier hosts clear the flags on aftermath events.
Until a client receives a marked push it replays the host's pushes without
predicting them. The network version stays 46.

`port/linux/network_format.txt` records the wire format of the current
version (`tools/network_format.py`): `test_linux_port.py` fails when the
sources' messages, kinds, bits, structs sent whole or the sizes of their
arrays differ from it.

Before matching a new OpenCE build's network version, compare its wire
format with ours: extract that build's source (for example `git archive
<its tag> source port/linux | tar -x -C /tmp/opence`) and run
`python3 tools/network_format.py --compare /tmp/opence`. Their own message
kinds (votes to kick, voice, map sharing) are expected there, as is our
`server_pregame_keep_alive` field list (the same bytes on the wire); match
anything else before taking the number. The tool is OpenCE's (addisonbair,
MrBruh), CC0.
### Modded games

A randomized campaign (`port/linux/game/randomizer.c`), a campaign game
with skulls, or one whose enemies drop the host's locked skulls to be found
(`port/linux/game/skulls.c`), and a multiplayer game playing the host's
Tag Injector weapons or a co-op game its campaign profile
(`port/linux/game/tag_multiplayer.c`) is a modded game: only a build with the mod can play it. The network version stays the one builds without the
mod have, so that plain games are played with them as before; a modded game
is told apart by a signature of its own instead (`halo_port_limits.h`):

- Its advertisement puts `0xFF00` plus the mod's own version
  (`HALO_PORT_MOD_NETWORK_VERSION`, raised with any change to what modded
  games' machines send each other) in the version's place, and the host's
  network version in the reserved bytes' last two. A build without the mod
  finds no version of its own there, and tells its player the host is on a
  newer one; a build with it joins when the network version and the mod
  version are its own, and the packs the game copies tags from are written:
  `tag_pack/watanoge_randomizer.pack` for a randomized game, `tag_pack/watanoge_skulls.pack` for one
  with Outbreak (its Flood) or Scarab (its projectiles), or whose enemies
  drop skulls (the skull they carry, Wizard's oddball). A pack missing is
  asked for, written at the main menu, and the player joins again then.
- Its server browser listing is of format 2, which builds without the mod
  do not read, so they do not see it. Its stamp is OpenCE's (the game's
  kind, the bot count's marker and count, the map's format) with the mod
  version in the fifth byte, the first OpenCE leaves reserved (hosts of mod
  version 113 and before put it in the second byte and the map's source in
  the third, where OpenCE now puts the bot count; their listings read as
  another mod version's), and a build with the mod shows only those of its
  own (counting a newer one as a newer version's game).
- A client with the mod says its mod version before its join and in the
  lobby (`_message_client_randomizer_capability`, which a host without the
  mod ignores); the host of a modded game drops, as its level is about to
  load, a machine that did not say its own (one that joined while the game
  was plain), with `_rejection_code_randomizer`.

- Skulls dropped: every machine copies in the skull the enemies carry (the
  advertisement's drops flag), so it is at the same tag on each, and the
  host's dropped skull is one of its objects. The host decides the drops
  and the pickups, and sends its state of them whole
  (`_distributed_message_skulls_state`, 160, reliably): the skulls taken,
  on for the level, unlocked and lost, how many are left, its INSTANT
  UNLOCK and LOSE ON DEATH, and each skull lying about (its object and the
  enemy that dropped it). It sends it when it changes, every three seconds,
  and to a client when it is ready. A client takes the first since its
  level loaded as it is, and plays what changes after: a skull dropped
  (cheer, confetti), taken (the HUD's messages; kept with INSTANT UNLOCK),
  lost, and unlocked when the level is won (kept). A skull a player has
  already is only said.
- Outbreak and Scarab: every machine copies in their tags by the host's
  advertisement alone (the skulls on, and with drops any skull), so they
  are at the same indices on each. The host lets Outbreak's spores loose
  and raises its Flood: they are its objects and actors, which its clients
  have and move as for any other, and it sends each burst
  (`_distributed_message_skulls_outbreak_burst`, 161, unreliably), which
  every client plays. Scarab's rocket or fuel rod is fired in a weapon's
  shot's place on every machine, and the host takes a client's hits with
  it as that weapon's, at its rate of fire (`network_damage.c`).
- Tag Injector weapons (mod version 4; `docs/tag_injector.md`, "In
  multiplayer"): a game on one of the game's own multiplayer maps whose
  host plays a multiplayer profile advertises it
  (`HALO_PORT_ADVERTISED_TAG_SHARE_FLAG`, 0x40 of the flags). The host
  tells each client the hash and size of its share, the profile's weapons
  in one archive (`_distributed_message_tag_share`, 163, reliably over the
  connection, in the lobby too, when it changes and every ten seconds; a
  share of none when the game plays none), and a client without it
  downloads it as map sharing downloads a map (below: the file kind
  `_map_share_file_tags`). Every machine adds the share's tags to the level
  before its own menus' and mods', so they are at the same indices on each;
  the host checks each client's table as for co-op
  (`_distributed_message_mod_tags`). The host swaps the map's weapons and
  gives the loadouts: they are its objects, which its clients have.
- Tag Injector campaign profiles in co-op (mod version 5; `docs/tag_injector.md`,
  "In co-op"): a co-op game on one of the campaign's ten levels whose host
  plays a campaign profile advertises the same flag (and not the
  randomizer's: the profile plays in its place) and shares the profile's
  tags the same way, all of them (its AI, weapons and equipment) with the
  campaign profile. Every machine adds them to each level of the game; the
  host alone swaps the level's weapons and actors, which are its objects.
  With the randomizer on, the host may share a profile for its pools
  instead: the share message's kind byte says so (0 a game's profile, 1 the
  randomizer's), the game is advertised as randomized too, and the
  randomizer's setup bytes carry its TAG INJECTOR pools and custom-type
  bits, so a client with the share copies the host's tags.

Turned off (no swaps, no skulls, no drops, no Tag Injector weapons), the
game is a plain one again: its
advertisement and listing are those of every build, and any build joins.

A client plays by its host's rules: in another's game (searching for it,
in its lobby, or playing it) the developer console, the telnet console
and the cheat buttons run only commands that change nothing of the game
(what the machine shows and how its controls feel: `hs_compile_and_evaluate`),
and each frame and tick the game's cheats, speed, autoaim, magnetism and
rider ejection are put back to the host's, and what it draws of the world
to what everyone's draws (no wireframe, debug drawing mode, environment
left out, fog, grass or water off), as set before joining too
(`cheats_network_client_enforce`); its camera stays the player's own
(no flying or following camera), but for the view over the shoulder on foot
where the game allows it: the host's `network.third_person`, or a mode's
own camera (Floodfection's CAMERA). The host keeps its own. What the map's
scripts set of the cheats, autoaim, magnetism and rider ejection (as
Extinction's turn rider ejection off each tick) is the host's rules, as its
scripts set the same: a client keeps it until the next map
(`cheats_network_client_scripts_ran`). A map downloaded from its host may
set rider ejection too, so that a client keeps its riders in a flipped
vehicle as the host does (Extinction's and Hugeass's set it). What any
map's scripts leave of rider ejection, the host's too, is put back once the
map is gone (`hs_dispose_from_old_map`): a host that kept Extinction's off
into the maps after it kept its riders in flipped vehicles that its clients
threw themselves out of, again each round trip.

The host tells each client whether it allows that view
(`_distributed_message_third_person_policy`, 165, reliably, when the client
is ready and when it changes: `network_third_person.c`). It is sent in plain
games too, numbered clear of upstream's kinds: a build without it drops it as
a kind it does not know and keeps its players in first person, and a client
of a host that never sends it (upstream's) stays in first person. Only the
view changes: the shots, aim assist and every message go from the eye as
before (`third_person.c`).

The host tells each client, the same way, whether its internet game is
listed in the server browser and has a password
(`_distributed_message_game_privacy`, 166: `network_privacy.c`), which the
client's social presence tells its friends (`social.c`): a public game's
players say how to join it, a private one's only that it is private. Until
it arrives (an upstream host never sends it) a game joined by an invite is
taken as private.

The host also finds a client whose game runs faster than time (a speed
hack, which speeds up the machine's own clock, so that nothing on it can
tell): every two seconds it measures how fast the ticks the client's
messages are stamped with go by against its own clock's time, and how far
ahead of its own time they are. A client's clock starts at the host's and
only ever jumps forward to it when behind, so an honest one is never ahead
while going faster (one that caught up, or a host that stalled, is one or
the other, not both). One more than a tenth faster and half a second ahead
has its players' predictions refused at once (the host's copies go as its
own ticks have them). After ten seconds of it, if a message that came over
its connection's stream was that far ahead too, it is dropped, every
machine is told who, in red on its console and in its `debug.txt`, and its
address is kept out of the host's games while the host runs. A datagram is
known to be the machine's only by the address it came from, which another
machine can send one as, so on its datagrams alone it is not dropped: its
players' predictions stay refused while it goes on, and it is logged once,
as unverified (dropped as above if its stream says so later)
(`distributed_note_client_clock`, `network_game_server_kick_machine`,
`_distributed_message_notice`). The host also adds a line to
`cheaters.txt` beside its `debug.txt`: when, the player's address (an
internet play peer's real one), their Discord user and their players'
names, and why (an unverified one says so). The Discord user is marked
`(self-reported)` there and in `bans.txt`. A client tells the host its Discord user as the Discord
client signed in on its machine says (its id and name, none without one:
not running, or internet play off), once it is in the game and again
when it changes; it says what it likes, so the host keeps of it only digits
in the id and letters, digits, "_", "." and "-" in the name, 23 and 39 of
them at most (`p2p_discord_sanitize`), and names it as the player said.
A joining machine tells the host its hardware id: a keyed hash (HMAC-SHA-256,
16 bytes as hex) of what its machine is known by (Windows' SMBIOS UUID, else
its MachineGuid; Linux's `/etc/machine-id`; Android's `ANDROID_ID`, which the
launcher writes to `hardware_id.txt`: `p2p_hardware_id`), kept by the host
as hex only. A player dropped for cheating (on its stream's word, as
above), and one the host bans with the
console's `ban <player name>` (Tab completes the name; the host's alone), is
added to `bans.txt` beside `debug.txt` (a line each, as in `cheaters.txt`,
with `ip=` and `hwid=`): the host refuses a machine joining whose address or
hardware id is in it (a line taken out unbans). Both are as the player's
machine tells them: anyone with administrator or root access can change
them, and players behind one address share it. An internet play peer the
tunnel reaches over IPv6 is known by its /64, the network its router hands
out, in which it picks its addresses at will: `ip=2001:db8:1:2::/64`
(`p2p_peer_endpoint_text`, as RFC 5952 writes it; a line's IPv6 address or
/64 matches however it is written, `2001:DB8:1:2:0::/64` or an address in it), and for the votes a stand-in address in
240.0.0.0/4 made from it (`p2p_peer_endpoint_address`). The console's `kick <player
name>` drops a player as `ban` does (every machine told), but adds no line
and keeps no address out: the player may join again at once. Besides
`bans.txt`, the host keeps out a machine dropped for cheating or banned for
ever while it runs, by its address as it joined (an internet play peer's
stand-in), its real address and its hardware id, any of them; a dedicated
server's ban for a while (`ban <player> 30m`) is left to its `bans.txt`
line, whose `until=` ends it, and its `unban` lets the machine in again by
the line's address or hardware id (`network_game_server_port_forget_kicked_address`).

The players' votes to kick a player and to end the game
(`network_votekick.c`): a client sends `_distributed_message_votekick` (the
vote's kind, the player's absolute index for a kick, and yes or no)
reliably, and the host takes it only from the client's stream. The host
alone counts:
one vote per real address (an internet play peer's endpoint, not its
stand-in), and votes again deduplicated by hardware id, which only ever
removes votes (the players who may vote are counted by address alone, so a
copied hardware id cannot lower the votes needed). A vote needs yes votes
scaled with the players who may vote, the target counted (more than half
up to 8, then 40% and at least 5 up to 32, then 30% and at least 13), or a
fixed percentage of them (`network.votekick_threshold` `static`,
`network.votekick_percent`), at least two, and more yes than no; one the no votes have made lost ends at
once;
starting one needs `network.votekick_minutes` played on this host in its
own ticks, voting two minutes; one vote runs at a time, and a failed vote
cools its starter down and protects its target. A vote that passes kicks as
the `kick` command does, and the host refuses the address and hardware id
for `network.votekick_ban_minutes`. The host sends each client
`_distributed_message_votekick_status` every second while a vote runs (and
as it changes: its kind, yes, no and needed), for the vote's box at the
left of the HUD (F1 votes yes, F2 no) and the scoreboard, whose right click
frees the mouse to pick a player; the host's own scoreboard adds Kick and
Ban. A vote to end the game ("!endgame" in the chat, `network.vote_end_game`)
counts as a kick's with no target, from 30 seconds played and not in a
game's first minute, and ends the game as `sv_end_game` does.

The text chat (`network_chat.c`): a client sends its player's line to the
host (`_distributed_message_chat_up`, reliably), which takes it only from
the client's own stream and from one of that machine's players, at most 5
lines at once and one each 1.5 seconds after (more are dropped; a machine
gone from the game has its count let go, so one new to its slot starts
afresh), its text checked as UTF-8 and cut to at most 63 bytes at a character
boundary. Invalid bytes, controls and `|` (which starts a text drawing code)
become `?`, on the host and again on each client. The host alone sends the line on
(`_distributed_message_chat_down`, reliably, with the sender's absolute
index and its channel, the line's flags): to every client, a team's line
only to the machines with a player of the sender's team (to every one in a
game without teams), and a vehicle's line only to those with a player
riding in the sender's vehicle (the outermost object each unit is a child
of, so any map's vehicles), as the host has them; the sender's machine gets
its own line whatever it is. The host shows it itself if one of its own
players hears it or said it. A client shows only
the host's lines, its own too, so every machine shows them in one order,
and takes them (and the chat settings below) only over the host's
connection's stream: a datagram from the host's address could be anyone's.
Each local player's view shows the lines that player hears.
A person on the machine running the game has their name drawn white, on
that machine and on each client. The host marks the line (the next flag
after the notice). Other names keep their team's colors, and the words
stay pale blue. The line is still 68 bytes. A client whose host does not
mark the line still draws white for a person on the machine the chat
settings name, or on the first machine.
The host's own `/mute <player> [minutes]` and `/unmute <player>` are
commands, not lines: it keeps a mute by the player's name (in ASCII,
matched in either case, as the host keeps names apart) and its minutes by
its own clock, drops the lines of a muted player's machine
when they come up, and sends that machine alone a notice of the minutes
left; it tells every machine of each mute and unmute. A notice is a down
line with `_chat_line_notice_bit` set, its text alone (no sender). A
client's `/mute` is never sent, and the host takes the text of a line that
came up as a line, never a command. The host's scoreboard Mute for everyone
is the same mute (20 minutes), and the host relays none of a muted player's
machine's voice either (`network_voice.c`'s `voice_host_relay`, by the
names of the network game's players, which the lobby has too). A
machine's own scoreboard mute stays its own: it plays none of that
machine's voice and shows none of its players' lines, and tells no one.
The host's chat settings (`network.text_chat`: on, links allowed, or off),
in every game, listed in the server browser or not, go to every client in
`_distributed_message_chat_config` (one byte of flags), reliably, after the
joining client's initial object snapshot, whenever the settings change, and
every 3 seconds. Until the settings arrive, the client blocks outgoing chat
and shows "Waiting for host chat settings" if a player tries to chat.
(Older builds keep the chat
off in a public game a player hosts, whatever its host sends: they take no
line from that host and send none, so their players there have no chat;
the messages are unchanged, and the network version with them.) A client refuses a line the
settings refuse before sending it, and the host refuses it again whatever
the client knew, telling its machine why: a changed build gets no further.
Links are found in the line's text (`chat_text_has_link`): a scheme, `www.`,
an address of four numbers, or a name and a common top-level domain, its
dots also written `(dot)`, `[dot]`, `{dot}`, `(.)`, `[.]` or ` dot `, with
spaces about them or not, or a dot with spaces both sides; a domain that is
a word as well (`me`, `to`, `is`) counts only with a path, a port or another
domain after it (`chat_link_domain`).
Builds without the chat drop the three kinds as unknown, so the network
version is unchanged.

Between rounds the chat goes on (`chat_in_lobby`, `chat_at_carnage_report`).
The carnage report is still the round's: its players and the kinds above
serve it, and its lines are drawn over the report (`network_chat_draw_screen`,
from `render.c`) instead of the HUD. The lobby has no round's players, no
epochs and no game time: the general path drops every distributed message
there, so its chat has three kinds of its own, dispatched before that check
as the map vote's are: `_distributed_message_lobby_chat_up` (108),
`_down` (109) and `_config` (110), each one entry, sent reliably over the
sender's connection with a header of no tick or checkpoint (as
`network_map_vote.c` sends). A line names its sender by their place in the
network game's list (`struct network_game`'s `players`, the lobby's list),
which the host checks is one of the sending machine's players, and the host
sends it on by the same rules as a round's, with the list's teams (a
vehicle's line reaches the sender's machine alone). The checks of a round's
line apply (stream, rate, text, OP, mute, settings, word filter); a
dedicated server's `!switch` gets a notice instead (teams change in a
round). The host sends its settings to every client in the lobby every 3
seconds and to a machine as it comes; until they arrive a client refuses
its own line with "Waiting for host chat settings", so a client never sends
a line up to a host without the lobby's chat. Builds without the three kinds
drop them as unknown (they come after every other kind, above
`NUMBER_OF_DISTRIBUTED_MESSAGES` of those builds): their players neither see
nor send lines in the lobby, so the network version is unchanged.

Voice chat (`network_voice.c`, the sound in `port/linux/src/voice_audio.c`)
travels as distributed messages too, but in the lobby as well as in a game:
`network_voice_handles_message` takes them before the netcode's checks that
a game is running (`network_distributed_handle_message`, and the host's
stream and datagram paths in `network_server_message_handler.c`). A client
sends its 20 ms Opus frames to the host unreliably
(`_distributed_message_voice_up`), each with the key the host gave it over
its stream (`_distributed_message_voice_config`, with the host's settings,
again every ten seconds and when they change), so a datagram sent as from
another machine is dropped; an empty one every two seconds says it hears
voices. The host checks the key, the frame's size against its quality, a
rate of 50 frames a second (a burst of 10), and at most 8 machines talking,
then sends the frame to each machine that may hear it
(`_distributed_message_voice_down`, with that machine's key) by its
`network.voice_mode`, `network.voice_lobby` and `network.voice_proximity`,
or plays it itself. The host never decodes a frame it only relays, and
never sends a machine its own. A listener sets the gain and pan of a voice
heard for being near by its own view of the speaker's unit. Mutes are each
machine's own. Builds without voice chat never say they hear voices, so the
host sends them none, and drop the kinds as unknown.

Marks and calls (`ae_marks.c`, `ae_mark_calls.c`) are four kinds, none with a
version of their own: a build without them drops each as unknown. Messages 98
(a client's plain mark, or its clearing, to the host) and 99 (the host's, to
the team) carry a mark as the first builds with marks had it: the marker's
absolute index, a kind (enemy, item or place; 3 clears), a word and a spot.
Messages 100 (a client to the host) and 101 (the host to the team) carry the
wheel's calls and the answers to a mark, in one 20-byte entry: the player who
acts, a verb (0 mark, 1 OK, 2 NEVER MIND, 3 DIBS, 4 CANCEL, 5 wheel call), the
wheel's entry, the player whose mark an answer is for (for a mark: how many
times over it has been made), a fact's timer (the power item's place among
the item timers, plus one; each machine reads the seconds left itself), a
place's id, the kind and the word, and the spot. Numbers cross, never text: each
machine has the words. The words after HERE (a body's FIGHT, a hill, a
teleporter, a bomb site) are newer than 98 and 99, whose receivers drop a word
they do not know: there they go as HERE, and the true word goes on 100 and
101. A tap goes to the host on 98, as ever, so a host of any build takes it,
unless its word is one of those newer ones (then it goes on 100); the double
tap and the wheel's calls go on 100, over the stream alone. The host takes a
call only from a machine that has the player; sets the spot itself for a
player who is dead (the body's) and for the calls that ask for something to
come to the caller (the feet); checks the rest as it does a plain mark (the
range, and a line to an enemy); counts it with the guard (a double tap rides
the tap before it); and drops it for a player muted by name. A machine one has
muted on the host keeps its marks and answers as the team's state, and is left
out of the host's own drawing and sound. It keeps the mark, and sends it to
the machines with a player on the marker's team: on 99, with the kind a build
without calls knows (an enemy call is an enemy, every other call a place, a
smart call what the aim was on), and on 101 with the detail. A build with both
makes the mark from the detail and lets the plain one be, in either order,
with one tone. An answer is kept only for an active mark, from the marker's
team, once (NEVER MIND only after an OK); each OK adds 3 seconds to the mark's
life, to 10 seconds from its birth; a client's own answer shows when the
host's comes back. A mark's clearing goes on 99; a client's cancel of its own
mark goes on 98 as well as 100 (the clear is the same twice on a host with
calls, and a host without them takes the 98).
A speed hack of less than a tenth is let be: the host's bounds on how far
and how fast a client's player moves and fires hold it to the host's time
anyway.

## Known Delta Peer limitations (upstream)

Delta Peer (ChupathingyCE's, `port/linux/src/delta_peer.c`, `docs/delta.md`)
takes a HELLO by its source address and the machine index it claims
(`host_find_machine`): no secret of the game's own connection proves which
machine sends it. Where the host sees a machine's real address (LAN and
System Link games, DIRECT LINK, a dedicated server reached by its address),
another device behind the same address (the same NAT or carrier-grade NAT,
or a LAN device that forges the address) can claim that machine. Internet
games over the invite tunnel are not affected: each tunnel peer has its
own virtual address (100.64.0.0/10) on a sealed, authenticated tunnel.

What such a device could do: take over the machine's Delta session a
second after it began, receive the room's roster (each machine's capabilities,
platform key, profile revision and, where shared, player ID; the host's
build comes in its WELCOME), show its own claims as that machine's,
and lower the host's player limit with its platform key's `join_players`
(new players are then refused; players in the game stay). It never gets
the invite or a password, and Delta Peer never decides game state.

Arena Evolved's host-side mitigation, with no wire change (ChupathingyCE
0.7.0b's clients play with it, tested both ways): a machine's session,
once made, is never replaced by another session's HELLO while the machine
stays in the game; only its own BYE (which needs the session's random
number) or its leaving frees it. What remains, until the protocol binds a
session to the game's own connection:
- a device behind the same address can claim the Delta slot of a machine
  that does not speak Delta (an OpenCE build, or `network.protocol =
  "opence"`), or of one whose HELLO it beats;
- through that slot, the roster and the player limit as above;
- a Delta client that restarts its session without its BYE arriving is
  played without Delta until it leaves the game.
A host can ignore the platform limits (`network.host_platform_limits =
false`). This is to be reported to ChupathingyCE, whose protocol it is.

## PRE-GAME COUNTDOWN

A gametype's ARENA OPTIONS travel in its flags (bits 16 and up of
`universal_variant.flags`, `game_engine.h`) to every machine, and a client
of another build (OpenCE's, ChupathingyCE's: the same network version)
ignores those it does not know. Most only change what a machine shows, or
what the host alone decides (PRACTICE MODE's respawns). NO SPREAD is the
shooter's own: a client without it keeps the stock spread, which the host
does not check, since it deals the shooter's hits. Its FULL level sets bit
24 along with NHE's bit 21, so a build that knows only NHE's plays NHE's.
The PRE-GAME COUNTDOWN is enforced by the host (game time `0` to
`PREGAME_COUNTDOWN_TICKS`, `game_engine_pregame_countdown_covers`), so that
a client without it cannot move or shoot frozen players:

- every machine lets go of every player's input but the facing during it
  (`player_action_clear_for_pregame_countdown`), so the host's copy of a
  client's player stays at its spawn;
- the host refuses a client's predicted moves (its players' and vehicles')
  stamped with a tick of the countdown or arriving during it, as it does a
  fast clock's (`network_distributed_handle_message`): the host's copy
  stands, and the client is corrected back to it once the countdown ends;
- the host refuses a hit report whose stamp (the host's tick the shooter
  had heard of) is a tick of the countdown (`distributed_report_valid`).

A shot fired in the first tick or two after the countdown, before the
shooter's machine has heard of the host's tick 90, is refused the same way.

The reverse, a client of this port on another build's host with these bits
set (a gametype file written by this port), freezes the client alone and
shows item timers that the host does not keep.
The host's AIM ASSIST option in Player Options defaults to ALLOWED.
BLOCK M+KB overrides optional mouse magnetism on every machine, including
the host. Aiming with the controller or touch retains its existing behavior;
the player's saved preference and the bullets' autoaim are unchanged.
`network_host_policy.c` sends the policy reliably on client ready and on
change. Clients take it only from the host and default to blocked until it
arrives. This adds distributed message 90; network version 32 requires
matching builds so an older client cannot silently ignore the rule.

## The weapon cache's join (0.7.6)

A game that uses the weapon cache (its gametype names any AE weapon, a config of one, a START weapon or a grenade type:
`ae_weapon_selection.h`'s `uses_cache`) is joined only by a machine that holds the SAME cache. Nothing on the wire
changes for a game that does not use it; stock and OpenCE machines are refused earlier, as ever (capability 0).

The join request's machine name (32 16-bit characters) carries the cache's identity in four characters, written LAST
(`ae_silent_join_cache`, `ae_silent_rules.h`): counted from the last character, 3 is `0xAB00 | the cache format`, 4 the
generation (the cache's serial), 5 and 6 the first four bytes of its SHA-256 (low half, high half). The name is cut to end
at 24 at the latest. The block is read only with the AE mark and a zero before it (`ae_silent_join_cache_told`). A cache
build tells capability 1 and never a pack level; the three shipped readers decode a name with the block as without it
(`tools/test_cache_compat.py`, `port/linux/tests/ae_silent_rules_test.c`).

The host's decision (`ae_silent_join_cache_decide`, the caller maps the case to a code and a text): a game that does not
use the cache accepts; no block told is code 66 (`AE_PACKS_REJECTION_CODE`: every build since 0.7.5 knows it and says to
use the newest Arena Evolved); a different format, an older or newer generation, or the same generation with another
digest is code 69 (`AE_CACHE_REJECTION_CODE`) with the four T69 texts of `tools/weapon_cache/COMPAT.md`. A build before the
cache joins only games that name no AE weapon.

The gametype file's `AECW` block (offset 0x80, 40 bytes: `ae_weapon_selection_block.c`; the window 0x80-0x100 is proven
free and every write clears all of it) is VERSION 3, the only version read: magic `AECW`, version u16 3, size u16 12, a
12-byte payload, a 20-byte signature. Payload: `[0]` flags (bit 0 AE WEAPONS; other bits zero), `[1]` zero, `[2]` the
weapon SET id (0 casual, 1 comp, 2 BTB, 3-14 reserved, 15 custom later; 0 when the toggle is off), `[3]` zero, `[4..7]` and
`[8..11]` the two START pairs (u16 weapon, u16 config) that do not fit the legacy bytes. The toggle forces `uses_cache`.
The layout and the set's pool are not in the block (they come from the map and the built-in sets). Versions 1 and 2
(named ids, (weapon, config) pairs, a map mask) never shipped and are refused. Ids 1-16 and START 1-16 keep their 0.7.5
bytes; the grenade mask is options byte 0x2B. Every save carries the block over. Messages 109 (the host's cache id and the selection) and 110 (the client's echo) are
constants in `ae_weapon_cache_format.h`; their handlers arrive with the engine lane.

## Arena Evolved messages 106-110 and no version bump (0.7.6)

0.7.6 adds the messages `_distributed_message_ae_round` (106), `_distributed_message_ae_pgcr` (107),
`_distributed_message_ae_grenades` (108) and the weapon cache's 109 and 110. A 0.7.5 or OpenCE version 41 client drops a message
whose type is at or past its `NUMBER_OF_DISTRIBUTED_MESSAGES`, so it ignores them and plays on. That is why the network version
stays 41: a game that needs one of them (rounds, the cache) is refused at the join by the AE mark and the capability level, not by
the version. Message 106's body is padded to an even length (its largest entry is 246 bytes). `network_format.txt` records the new
enums and the game variant options' hash, which changed in 0.7.5 only by taking the weapon pack's second mask byte and the two START
bytes from `reserved` (same size, zero and ignored by older builds).

## Arena Evolved message 113 and moderation actions 8-11 (0.7.7)

0.7.7 adds `_distributed_message_ae_server_admin` (113; 111 and 112 are the server plan's entry check's): a dedicated
server sends it, reliably and while a game is played, only to a machine whose player signed in to its moderation with a
role (`ae_server_ingame.c`): the role, a bit for each action that role may take there, the server's name, players, bots
and uptime, and the next ten games of its rotation (map, gametype, number, a rejected flag). Its body is 48 + 50 a game
bytes, always even. Older clients drop it (at or past their `NUMBER_OF_DISTRIBUTED_MESSAGES`), so the version stays 41.

Messages 117 and 118 (`_distributed_message_ae_grenade_shot_report`, `_distributed_message_ae_grenade_shot_blast`, 0.7.9:
`ae_grenade_shot.c`, `ae_grenade_shot_rules.c`) are SHOOTABLE GRENADES: every machine has its own copy of a grenade, so the
host decides. A client reports a grenade its own player's bullet passed (the point, the kind, whether a pickup: 117, reliable);
the host checks the shooter's machine, the rate, a grenade of that kind near the point, a bullet it saw of that player in the
last 20 ticks whose line passes the grenade, and a clear line from the shooter's head, sets its copy off and sends the blast (the point, the kind, the shooter: 118, reliable) to every client, each of which
sets off its nearest copy of that kind. The host's own bullets are decided on the host. A machine that does not know them drops
them and its copy goes off at its fuse; the version stays 41. MELEE LUNGE (`ae_sword_lunge.c`) sends nothing: every machine
works it out from the melee press and the gametype's rule (message 105), a client predicts its own player's lunge, and the
host's speed gate (`distributed_on_foot_bound`) lets a lunging player's move be. Both rules are bytes 33 and 34 of the AE block.

JOIN IN PROGRESS: SPLIT SCREEN (`ae_split_join_rules.c`, `ae_glue_split_join.c`) sends nothing of its own. Its switch is byte 37 of the
AE block (message 105), so a guest knows it before it asks; the request is the in-game player addition a lobby player makes
(`_message_client_add_player_request_ingame`) and the host drops it, with a log line and no answer, when the machine already has a
player in the game, asks more than 20 s after its first one and the switch is off. A host that is not an AE build never sends the
block: the guest reads the switch as off and offers nothing, though such a host would take the player; the version stays 44.

GRAVITY and PLAYER SPEED (`ae_traits_rules.c`, `ae_traits.c`) send nothing of their own: they are bytes 40 and 41 of the AE block
(message 105), each a percent of the map's own, 0 the map's own. Every machine moves the bipeds it simulates by them, a client
its own player, and the host's bound on a guest's movement (`distributed_on_foot_bound`) scales the run and the rise's gravity by
the same multipliers. The host gives them only to the players of machines whose Delta build name is this build's, or Arena
Evolved 1.0.0-rc5 or later, and to its own bots; an earlier build zeroes the bytes as reserved, moves as the map has it, and the
host bounds it so.
JUMP HEIGHT is the gametype options' `jump_percent` (the jump's speed, its height the square), as JUMP was; the version stays 44.

STARTING PLASMAS is byte 49 of the AE block (message 105, `starting_plasmas`): 0 the game's own number, else the plasma grenades
a player spawns with plus one (1 to 5: none to four). With it set, STARTING FRAGS' count is given as it is too, over the player
count's, the weapon set's and the map's. The host alone spawns players and sends their grenades; an earlier build zeroes the byte
as reserved and still gets the grenades its host gave. A Content Evolved host's own two grenade bytes are its business alone.

The AE weapon spawners (`ae_spawners.c`) run on the host alone: it places every spot's weapon, and message 128
(`_distributed_message_ae_spawners`, `ae_spawner_msg_rules.h`) gives its clients the set in play and each spot's state and
seconds left, reliably, when a state changes and every two seconds anyway; a build that does not know it drops it. AE
WEAPONS and AE WEAPON SET are the gametype's AECW payload, which a client has from its host. WEAPON SPAWNS is byte 42 of
the AE block (message 105, `spawner_look`): 0 RACKS, 1 CLASSIC, 2 CLASSIC + HOLOGRAMS. On both CLASSICs the host plays
every spot on a fixed timer with one weapon each; a client draws holograms on RACKS and CLASSIC + HOLOGRAMS. RANDOMIZE is
byte 43 (`spawner_randomize`): 0 EVERY GAME, 1 EVERY ROUND, 2 EVERY SPAWN, when a RACKS rack draws its weapon; the draw
is the host's, and a client's hologram shows the weapon it last saw on the spot. An earlier build zeroes a byte it does
not know as reserved, or a value past its own (a build with byte 42's RACKS and CLASSIC alone reads 2 as RACKS). The
version stays 44. A client builds its own spawner table (its item timers and holograms) only once message 128 came from
its host, or when its host's Delta WELCOME names a build that plays spawners (1.0.0-rc5 and later); on an older host it
keeps the map's own timers, which match that host's Halo CE item clocks.

Message 114 (`_distributed_message_ae_server_offer`) is the server's sign-in offer. A game signs in to a server's moderation
(which sends its moderator key's public half) only where this PC has a role: the server first sends a machine that agreed to
moderation a salt of its own (16 bytes), the first 8 bytes of SHA-256(salt, key) of each key row it holds (32 at most; its
owner's key included) and a flag for "the address you joined from holds a role" ("cidr:" rows). The client hashes its own key
with that salt and signs in only on a match, so a stranger's server never learns a key it did not list. Body 20 + 8 a hash
bytes, always even; resent when admins.txt changes; older clients drop it (so they still sign in by themselves on a server
that offers moderation: nothing they send is new).

Messages 111 and 112 (`_distributed_message_ae_map_answer`, `_distributed_message_ae_map_ask`) are the dedicated server's map
check (`ae_map_check.c`): the host sends a client the list of Workshop and MCC maps it plans to play (112), the client answers
with whether it has MCC and which of them it holds (111), both reliable. Message 115 (`_distributed_message_ae_server_lobby`)
is the server's lobby info (`ae_server_lobby.c`): region, join word, message of the day, the people it waits for, its bots on
each team, the lobby's games, the vote's choices with their rules, its team rule and chat commands; sent reliably to every
Arena Evolved machine in its lobby as it changes. Older clients drop all three (at or past their
`NUMBER_OF_DISTRIBUTED_MESSAGES`), so the version stays 41.

Delta Peer's moderation gains four actions, AE's own: 8 a player to a team (minutes: 0 red, 1 blue; reason: the
player's name), 9 the next game (minutes: its rotation number), 10 a line for everyone (reason: the line), 11 a warned
restart (minutes: the seconds). A host that does not know them refuses them as unknown ("This server does not know that
action."), so a client offers them only where the server's message 113 says it takes them. Every action is signed and run
as a server command of the key's role, as a web page's is.

## Joining a game in progress

A game stays open when it starts (on the Xbox it closed, since every
machine had to simulate it from its first tick), and the game list shows
it. A machine that joins it is accepted as in the
pregame, and its players are added as the game adds a player in game:
every machine in the game spawns them, told by the game's own
`_message_server_add_player_ingame`. Then the host sends that machine alone
the game's settings and its start, with the host's game time (the start
message carries 16 bits of it); the machine loads the game, sets its clock
to that time and the ticks it spent loading, and takes the rest of the time
from the first game update if it is ahead (so that the game's timers read
as the host's). It takes up the host's count of updates where it is. When it has loaded, the distributed netcode
gives it the host's objects (network_objects.c), every player's statistics
and the game type's state, and it plays on as any other client.

The netcode names a player by its datum's index, which must be the same on
every machine, the one that joined too. That machine has not the players
who left (their datums stay until the game ends), nor the order in which
the others added players. So each player's datum is
its slot in the host's player list: every machine makes it there, and the
host gives a player added to the game in progress a slot whose datum is
free (`network_game_manager.c`). A player added to the game in progress
also gets its team and the game type's data, as the players at the start
do (in free for all, a team of its own).

The game is closed to joins while its machines load and after it ends.
A machine must join within 10 seconds of connecting; in a game, the host
drops a machine it has heard nothing from for 15 seconds
(`network.client_timeout_seconds`), and one that
joined the game in progress and has not loaded in two minutes.

Until it has loaded, the machine hears none of the game's messages (which a
machine in the pregame refuses, and which the others no longer need), only
a pregame keep-alive every five seconds from the host
(`network_server_manager.c`, `network_server_message_handler.c`).

## Dedicated servers

A dedicated server (`halo --server`: `docs/dedicated_server.md`) is a host
as any other, with these differences, all on the host's side:

- **No player of its own.** The host machine is in the game as machine 0
  but has no player, so its lobby counts the joined machines' players only
  (`network_server_manager.c`'s `server_ok_to_countdown`, which asks
  `server_director_ok_to_countdown` for `server.min_players` and
  `server.team_start`), and a game with one team's players may start (the
  next players to join balance the teams). The host waits for no player of
  its own to precache, and a client's player that quits the game does not
  end the host's (`network_client_manager.c`: only a local player's quit
  leaves).
- **No ticks of its own player.** The host's own action queue may hold no
  action (`player_queues_new.c`), as a game with no local player has none.
- **The director.** `port/linux/game/server_director.c` drives the lobby as
  a player at the pregame screen would: it sets the map and gametype of the
  rotation's entry, starts the countdown once the server's own rule allows
  it (`network_game_server_port_ok_to_countdown`, the rule the server checks
  each tick, then `network_game_server_port_countdown_begin`), and after the postgame
  goes back to the lobby with the next entry. The clients see a lobby, a
  game and a postgame as with any host.
- **Shutdown.** On SIGTERM, a game in progress goes to its postgame, and
  the host tells every machine it goes (`network_game_server_graceful_shutdown`)
  before it exits, so that the clients show the scores rather than a lost
  connection.
- **The flags.** Since version 39 a dedicated server's LAN advertisement
  carries `HALO_PORT_ADVERTISED_DEDICATED_FLAG` and its internet listing the
  dedicated flag (32); a listing published to the master servers is the
  same signed listing (`docs/master_protocol.md`), and the master's probe
  is answered on the tunnel's socket (`p2p.c`, `server_master_probe`).
- **The timeout.** `network.client_timeout_seconds` (15 seconds by
  default) sets how long a host waits for a silent machine, and two more
  waits with it: how long a stream's writes may stall before its connection
  is dropped (`network_connection.c`), on every machine, clients too; and
  how long a host in a game rides out its network going (an address
  renewed, a wifi drop: `network_game_server_network_lost`). So it is not
  the host's alone, and not a dedicated server's only: each machine reads
  its own setting, and nothing on the wire changes (the machines need not
  agree on it).

## Map sharing

(Arena Evolved: OpenCE's map sharing, on ChupathingyCE's Custom Edition maps,
`port/linux/game/ae_map_share.c`. The messages name a map as the game's
settings do, `custom_maps\<name>_<hash>`, so Arena Evolved and OpenCE share
with each other; the game itself names it `<name>_<hash>@ce`. The shared
folders, renamed for the hash and written to, are `maps_ce` and `custom_maps`
where OpenCE has `custom_maps` alone; downloads go to `maps_ce`. A machine
names a map for its hash when it hosts it, or when it joins a game on that
version of it, not as its map lists find it. The resource maps sent are the
ones the game reads: `maps_ce` first, then its older places, then MCC's files
in place.)

A client may join a game on a Custom Edition map it does not have
(`port/linux/game/map_share.c`, `map_share_files.c`). Every map in the
custom_maps folder is named for its contents: once the map lists (or a host
picking it) find it, `hugeass.map` is renamed `hugeass_<8 hex digits>.map`,
the first digits of its hash, with its picture and description, so a game's
level name (`custom_maps\hugeass_0e2b3ee4`) says which version of the map it
is, and two versions never meet. A file's hash is BLAKE2b's (32 bytes) of a
label, its size and the BLAKE2b hashes of its pieces (256 KiB each). The
menus show a map without its hash, unless two versions are listed.

- **Asking.** A client whose settings name a map it lacks
  (`cache_files_map_present`), or one whose resource maps it lacks, asks the
  host over its connection (`_distributed_message_map_share_request`: the
  level, and which of the map, bitmaps.map, sounds.map and loc.map it
  lacks) instead of leaving, if `network.map_download` lets it; the map must
  be named for its hash. Its players wait to join until the host's settings
  have named the map, and for a game in progress until it is downloaded; in
  the lobby they join at once. A host that starts while a machine is still
  downloading starts the others without it: the machine's players are held
  out of the game, and so is any player it asks for meanwhile (a machine
  whose download began in the lobby does not know the game has started),
  and the machine joins the game in progress once the map is there. Not
  told to load, it is neither waited for nor timed out while the others
  load, even if the map is there before they have loaded. A
  client told to start before its download is done (by a host of an earlier
  build) puts the start off until the map is there, rather than loading a
  map it does not have yet (the damaged disc error, which stops the game).
- **Custom Edition resources.** A joiner with MCC's Custom Edition resources
  omits them from the request. For a Custom Edition level, hosts and
  seeding peers can supply the required `bitmaps.map`, `sounds.map` and
  `loc.map` from MCC's `halo1/maps/custom_edition` folder. The catalog
  identifies these files by kind. The desktop builds check the open file
  before hashing and sending it. MCC package offers still exclude base
  resources and copies of them.
- **The offer.** A host that shares maps (`network.map_share`) hashes the
  map, and the resource maps the map needs (its tag index says which: a tag
  whose entry's word at 0x18 is set is held whole by bitmaps.map for a
  bitmap, sounds.map for a sound, loc.map for a font, string list or HUD
  message text) that the client lacks, on a thread of their own, and
  answers with each file's size and hash (`_offer`, or why it does not:
  sharing off, or not the game's map), and which of its other machines may
  have them (`_sources`: an address on a LAN, internet play's key hash on the
  internet), again every ten seconds. A map whose hash is not its name's is
  not offered. The client checks that the map's hash is its name's, and
  that no file is larger than the cache loader takes, and refuses a map
  name Windows takes for a device (`CON`, `NUL`, `COM1` and the like,
  before the first dot). It connects to a LAN machine the host names only
  at an address of the host's kind (a private network's if the host's is,
  loopback only if the host's is; never 0.0.0.0, multicast or internet
  play's), so that a host cannot send its players anywhere.
- **The swarm.** The client connects to the host and up to eight of the
  others on port 5153 (of two downloading, the one of the lower machine
  connects). Each end says which files it has, whole or by piece, and tells
  the other of each piece it gets; the client asks for the rarest pieces
  first (from a random place, so that clients ask for different pieces),
  eight at a time of the host (as many as every version sends at once: it
  refuses more, so this needs no network version; two at a time held a
  download from it to about 15 MB/s, a piece coming a round trip, about two
  frames, after it is asked for), two of another player (who sends 10 MB/s
  at most, so that a slow one holds few of the last pieces), thirty-two in
  all, and the last few again of
  whoever is quicker. The pieces' hashes come from the host (from the
  others it named after ten seconds without them, and from the connections
  other machines made after thirty), all of them within a minute, checked
  against the file's hash; a frame of none is refused. Each piece is
  checked against its own as it arrives, and an end that sends a wrong one
  is not asked again. A machine
  sends of the game's files (its map, the resource maps the map needs, a
  download's pieces) no faster than `network.map_share_upload` (the host,
  1024 KB/s) or `network.map_seed_upload` (a player, 256 KB/s), round all
  its connections a 16 KiB block at a time, so that the game's own traffic
  keeps the rest of the upload; `network.map_seed = false` sends none. When
  both peers have `network.map_share_compress` enabled, each sends an additive
  `_frame_capabilities` (`10`) frame advertising the `zlib` codec right after
  `_frame_hello` on `MHS1` v1 connections; senders compress at most one `256 KiB`
  piece per frame with `zlib -3` and stream it in `16 KiB` slices via
  `_frame_block_compressed` (`11`), falling back cleanly to raw `_frame_block`
  for incompressible pieces or unpatched V1 peers (which silently ignore unknown
  frame types). Compressed pieces are strictly bounded on inflate before the
  existing BLAKE2b-256 piece check. A player that has downloaded the map sends it
  on at once.
- **Connections.** A machine takes up to 24 connections, of which 15 others
  made (the rest are kept for its own download's), four from one address,
  eight at once that have not said hello (the oldest makes way); a
  connection says hello within ten seconds, and one that sends no whole
  frame for 30 seconds is closed. The host takes connections only from its
  game's machines' addresses.
- **Internet play.** The players of an internet game reach its host alone.
  A player that shares answers the holders of the invite it joined with as
  its host does (`p2p_set_answering_players`), and a downloading client asks
  another player, by the key hash the host told, for a session as it asked
  the host (`p2p_reach_player`: up to eight at once, alongside the request to
  the host, in one topic of the invite's token). Its map sharing connection
  then goes through their tunnel, as the game's connections go.
- **Writing.** A download is written to `<file>.part` beside its file in
  maps_ce, each piece at its place as it comes (the file is not made its
  size at once), and renamed when every piece is had. A part file found
  again is checked piece by piece on the hashing thread and taken up where
  it was. A download that stops deletes a part file that holds none of its
  file, and keeps one map's part file at most (the one kept before is
  deleted), so that a host cannot fill a disk with offers.
  The client checks the map again once it has it (`custom_edition_cache_present`),
  and tells the host its progress every two seconds (`_progress`); the host
  does not drop a machine downloading (and for 20 seconds after) for adding
  no players or loading slowly, while what it says it has grew by a piece
  (or to the whole, and no more than the files offered) in the last 80
  seconds, counted from the first offer however often it asks again. A
  download that brings nothing for a minute, or a host that does not answer
  in 30 seconds, leaves the game, saying why.
- The download's progress is drawn at the top of the screen.
- **Tag Injector weapons.** A modded multiplayer game's shared weapons
  (above, "Modded games") are a fifth kind of file, `_map_share_file_tags`
  (bit 4 of a request's files), whatever the game's map: a client whose
  host told it a share it lacks asks for that alone, for the game's level,
  and the host offers its archive (1 GiB at most), whose hash the client
  checks against the one the host told. It is written to
  `tag_injector/.shared/<id>.tagshare` (its hash's first 16 digits), and
  made the share's folder beside it once whole (`port_tag_profiles.c`: its
  files, each named as a profile's folder's are, else it is deleted and the
  game left). The game is held for it as for a map, and a player that has
  it sends it on.

## MCC package sharing

MCC supports host-only delivery (the host alone sends; joiners never relay,
unlike CE sharing) for eligible Steam Workshop packages only: MCC's own files
are never sent (its EULA; `mcc_share_admit` requires a Workshop id).
It uses MCC-owned messages **103** (request) and **104** (response),
separate from CE sharing 83-86. Every map family uses network version **44** for automatic sharing and local base dependencies.
The shared settings record includes two 32-byte MCC digests, zero for Xbox/CE:
the gameplay/resource identity and the required-JSON identity. The distributed
header is 12 bytes, including its checkpoint epoch.

- **Permission and admission.** The existing `network.map_share` setting
  enables both CE and MCC sharing. MCC offers only the current validated
  package automatically; no manual approval list is required. Loose maps and
  `_shared` are not packages to offer. An existing `mcc_share.txt` may supply
  optional maker attribution but cannot enable or block sharing. The client requires `network.map_download`
  (existing default on) and explicit acceptance of the size/maker prompt.
  Before acceptance it receives only an offer; it creates no stage and requests
  no file chunks. If either setting is off, the download action is absent.
  Valid Workshop IDs offer a Workshop page; other content requires manual
  installation. A Workshop page alone does not install anything in a browser.
  Manual-install and failed-download guidance leaves the unjoinable session
  before displaying at the main menu. Only its copied text and Workshop origin
  survive that deliberate disconnect; it holds no host slot or transfer alive.
  Dismissal, another session or leaving the menu clears it. Live download
  consent still requires the current host's exact content identity.
- **The game's start.** A machine fetching the package from the host (its
  download prompt, then the transfer) does not hold the game's start, as a
  Custom Edition map's downloader does not: the host leaves it and its players
  out of the start (`network_game_server_hold_map_fetcher_players`) and it
  joins the game in progress once it has the package. With the gametype's auto
  team balance on, the players who start are evened as the lobby's are, so
  that the held, most of one team, do not leave it almost empty; the held join
  the smaller team when they come. A machine still checking its own copy does
  hold the start, until its admission ends: told to load before then, it could
  not.
- **Messages and bounds.** `MANIFEST` responses carry up to 16 file entries per
  page. The full offer has at most 168 entries, each with kind, a 128-byte path
  buffer, size and SHA-256. Exactly one map is required. `CHUNK` requests up to
  3072 bytes; the client window is 16 and the host supports four transfers.
  When both peers have `network.map_share_compress` enabled, the joiner sends an
  additive `CAPS` request (`MCC_SHARE_OP_CAPS = 5`, advertising the `zlib` codec)
  after receiving the complete manifest and switches to `CHUNK_Z`
  (`MCC_SHARE_OP_CHUNK_Z = 6`) for `64 KiB` sequential `zlib -3` blocks streamed
  inside existing `<= 3072`-byte response frames (`4` blocks in flight).
  Incompressible blocks fall back to uncompressed fragments with zero expansion,
  and older hosts that ignore `CAPS` fall back automatically to uncompressed
  `CHUNK` requests after 500 ms (leaving `HALO_PORT_NETWORK_VERSION` at 44 for
  additive compatibility on `testing`). Inflated blocks are bounded strictly to
  the exact expected uncompressed length before SHA-256 verification.
  Reserved fields, counts, lengths, session IDs, offsets and sender roles are
  checked. Only the sender's established reliable stream is accepted; datagrams
  and responses from other peers cannot supply content. Backpressure retries
  preserve pending responses, and manifest/data traffic consumes the shared
  `network.map_share_upload` allowance.
- **Selected files.** `mcc_share_package_build` uses the validated resource
  selection cached by `mcc_validation_resources`; it does not scan arbitrary
  siblings. Only used package `bitmaps.map`/`sounds.map` are eligible, including
  their resolved Workshop fallback paths. Root/shared base resources and
  package copies matching an installed base are omitted. Joiners must provide
  matching local dependencies; the complete gameplay fingerprint still covers
  their contents, and missing or mismatched resources prevent admission. Recognized
  package/campaign/mission JSON and referenced supported PNG previews travel
  with the map; `credits.txt`, `readme.txt`, `license.txt` and a valid bounded
  Workshop sidecar preserve attribution. `ModInfo.json` is parsed metadata,
  not an unchecked credit file. Map-only local packages are supported.
- **Metadata and size checks.** JSON is limited to 256 KiB per file; PNG to
  8 MiB and 2048 by 2048 pixels, using the existing supported decoder subset.
  The metadata planner allows at most 160 entries and 24 MiB; the staging
  envelope independently caps metadata at 32 MiB, each map/resource at 768 MiB
  and the whole offer at 1 GiB. Credit text is capped at 64 KiB. The client
  checks free space for the offer plus 64 MiB before writing. Nested paths are
  allowed only for recognized JSON/PNG; devices, traversal, duplicate names
  and file/directory collisions are refused. Required JSON is reparsed and
  hashed separately from gameplay. Unreferenced files fail validation; invalid
  optional PNGs are discarded before publication, retaining placeholder art.
- **Staging and identity.** Files are exclusively created in an owned
  `mcc_staging/dl_<digest>` directory and checked in order. With `paths.mcc_maps`
  set, desktop clients check free space and stage in the selected library
  (`.mcc_staging/dl_<digest>`) so publication stays on one filesystem.
  Windows and Linux hold an exclusive lock beside each staging directory
  through publication or cleanup. Another downloader can reclaim interrupted
  files once the process exits. The empty lock file stays in place.
  The staged gameplay and required-metadata identities must match the
  advertised values. Native builds atomically move the complete directory
  to `mcc_maps/dl_<digest>` without replacing an existing destination.
  The client rechecks the installed snapshot before sending `DONE` and
  resuming the join. Cleanup is limited to owned staging entries.
  Native path checks refuse symlinks/reparse points and special files. These
  checks address untrusted remote paths, not concurrent filesystem replacement
  by another process with the same local user's authority.
- **Lifecycle.** The offer expires after two minutes; a waiting client sends
  bounded heartbeats. Initial unanswered requests time out after 30 seconds,
  stalled downloads after 60 seconds. Leaving, map/identity changes, disabling
  downloads and host preparation revision changes invalidate stale transfers
  and consent. Requests remain bound to the host's current package. Required
  campaign JSON is delivered upfront; subsequent mission maps/resources are
  obtained before their own admission, under the same host-only policy.
  A validated successful `DONE` releases its transfer slot and grants at most
  15 seconds for the client's following player-add request. That admission
  grace protects against the host's older playerless-machine deadline, but
  does not report content as still missing or hold players out of the game.
  Player admission, peer/session removal, map/identity changes, host opt-out
  or expiry clears it. Cancelled, expired, premature or replayed `DONE`
  messages cannot grant or renew the grace period.

Installed packages use a separate bounded validation hold, even when both
sharing preferences are off. Reliable MCC message **105** binds a client
generation to the exact advertised map name/origin, checksum, gameplay digest
and metadata digest. The host acknowledges before the client begins its
asynchronous file checks. Five-second heartbeats keep a twenty-second liveness
window, but never extend the absolute two-minute validation deadline. Expired
or completed holds cannot be restarted by replaying `BEGIN` on the same
connection and host revision. `READY` grants only the existing fifteen-second
player-add grace; it does not prove that an untrusted client checked its files.
Actual map loading still fingerprints content independently.

Local validation enumerates distinct usable files only for resource types the
map references. An explicit package override stays authoritative; an unreadable
or invalid override reports its file error instead of trying base alternatives.
Each distinct combination still requires the full gameplay SHA-256. An unchanged
failed exact path is not hashed again after discovery rescans; changed files or
required metadata permit a fresh check. These are local work and diagnostic
changes, with no change to message layouts, fingerprint framing or version 44.

After admission, synchronous MCC conversion has a separate bounded progress
contract in `mcc_load_network.c` and `mcc_load_network_game.c`. Reliable message
**106** carries the exact admitted name/origin, checksum and both digests,
the game round, and an increasing work sequence (204 bytes after the unchanged
12-byte distributed header). Both sending and accepted state advancement are
limited to once per five seconds. A host waits for a progressing joined peer
for at most thirty seconds without new progress and at most four minutes from
the original round binding. Replays cannot restart either expired hold. The
client also has the four-minute absolute bound; its existing 75-second
pre-start transport-silence timeout remains unchanged. Progress never marks a
machine loaded, bypasses file identity checks or reuses the missing-map state.

The server's ordinary distributed-data gate requires an already loaded player,
so minimal MCC-only routes in `network_server_message_handler.c` admit messages
105/106 from joined reliable connections before that gate. Their MCC handlers
still check joined-peer state, exact framing, identity and sender roles; datagrams
cannot establish these holds. The small start, timeout and loaded-ack hooks in
the server/client managers connect the MCC state to the existing lifecycle.
Terminal loaded acknowledgement retires the peer, all-loaded clears the host
binding, and the client's first game update clears its binding. Disconnect,
peer departure, changed identity/revision and round changes invalidate stale
state. Xbox/CE retain their established loading and timeout paths.

`mcc_loading` feeds this contract independently of its visual feedback: null
renderers and disabled loading presentation still begin/end the network work
lifecycle. Conversion pulses only write bounded reliable transport messages.
They never idle or dispatch the network, advance simulation, run widgets or
invoke normal frame callbacks while tags are incomplete.

Downloaded-file verification stays within its existing transfer. Manifest
heartbeats keep the connection responsive while the bounded checker runs,
without resetting the eighty-second last-data-progress bound. Publication
promotes SHA, CRC and selected-resource facts only after the complete file
snapshot remains unchanged. Local installed identity is established before
successful `DONE`, avoiding a second full-content pass. Cancellation joins the
owned checker and closes its readers before any stage cleanup. A package
already published survives a subsequent admission failure.

Implementation lives in `mcc_share.c`, `mcc_share_package.c`,
`mcc_share_session.c`, `mcc_share_stage.c` and the MCC metadata helpers.
Managed-copy receipts and the removal UI preserve separate ownership of
downloaded snapshots.
Browser publication uses an owned OPFS journal and commit record instead of a
directory rename; see [browser storage](../../docs/reading/browser_imports.md).
Browser gameplay, downloads and persistence have their own Milestone 14
validation gates; native results do not establish browser compatibility.

### Arena Evolved: every map but the game's own

Arena Evolved (0.2.3) extends map sharing between its own machines. The
network version, the messages' numbers and the transfer (connections, pieces,
hashes) are unchanged; a machine of another build sees nothing new.
`port/linux/game/ae_map_share_all.c` holds the code, `ae_map_share_rules.c`
its rules (unit-tested), and the hooks are in `ae_hooks.txt`.

**Who is Arena Evolved.** A guest marks its join request (the machine name's
last character, `ae_silent_rules.h`); the host reads it (`ae_peer_is_ae`).
A host tells a marked guest that it runs Arena Evolved with a *hello* frame.
A guest sends nothing new to any host: it asks for maps with the request
message (83) only.

**Frames.** A frame is an offer message (84) whose level name is
`\x7F` + `AE maps` (no map's name), result `0xAE`, file count `0xFF`. After
the offer's 68 bytes: type (1 hello, 2 list), flags (1: shared with you),
expected entries (word), first entry (word), count (byte), one unused byte,
then `count` entries of 92 bytes: name (52, ended), kind (1 Xbox map, 2 mod's
map, 3 Custom Edition map, 4 resource map, 5 a map pack's map, named
`<file>@<pack>`), 3 unused, size (4), hash (32, map
sharing's hash of the file). A host sends frames only to marked guests, over
their connections. A machine without this code that got one would drop it: its
file count is over the 4 an offer may have. A guest of an older build leaves a
kind it does not know out of its list (the entries still count toward the list's
end).

**The list.** A host lists every community map it has and no stock one:
Xbox-format maps the game itself would list (version 5, a build of the
supported list in `cache_files.c`, the header's name equal to the file's name,
at most 128 MiB) from the active mod's `maps`, the `maps` folder (and its
folders) and `maps_shared`; the multiplayer maps of every map pack
(`maps_<pack>`, listed as `<file>@<pack>`, kind 5, whatever their header's
name, at most 128 MiB); Custom Edition maps named for their hashes in
`maps_ce`, `custom_maps` and their group folders; and the three resource maps,
for their sizes alone. A stock map is never listed, never asked for and never
sent, wherever it is kept (`ae_map_share_stock_map`, a pure rule): the 13
multiplayer maps of the Xbox, the 19 of Halo PC, the 10 campaign maps, `ui`,
`bitmaps`, `sounds`, `loc`, and any map the catalogue (`port/assets/ae/maps.txt`)
credits to Bungie alone. A pack's map is the pack's own whatever its file is
called (a modded pack saves its maps under the stock names), but for `ui`, the
campaign and the resource maps. At most 512 entries. The host hashes the list once, a megabyte a
frame, when the first marked guest it shares with joins.

**Asking.** A guest asks for a listed map by its level name with message 83
(a pack's map by `<file>@<pack>`; the file goes into `maps_<pack>` when whole
and checked). A guest never asks for a stock map it lacks, and a host answers
a request for one "unavailable".
For a level that is not the game's map, the host answers only a marked guest
it sent the list to, and only for a listed map. An Xbox map is offered as a
Custom Edition map is (its size and hash); the guest takes the offer only if
both are the list's. Requests are limited per machine (24 at once, then one
every 2.5 seconds); beyond that the host answers "not shared".

**The guest's rules.** No question is asked (the OpenCE way): `network.map_download`
on, and `network.map_download_internet` for a host off the local network, is
the player's yes. A file is refused before a byte is stored if it is over the engine's
limit for its kind (128 MiB an Xbox map, 768 MiB a Custom Edition map, 512 MiB
a resource map), if the host's total would pass `network.map_download_limit`,
or if the disk would be left with under 256 MiB. Xbox maps come from the host
alone, never from the other players, into `maps_shared` under
`<name>_<hash>.map`; once whole and checked the file's header is checked as
the game's lists check a map, then it is renamed `<name>.map`, unless a file of
that name is there (it is kept, and the download removed). The game loads a
map from `maps_shared` only when no other folder has it, and holds its scripts
to a downloaded map's rules in every run.

**The totals.** The host's other maps are fetched by themselves in the lobby,
the game's map first. A file offered again is counted
by its growth over what was counted for it, so a host that lists a map small
and then large is charged the difference; an offer's files must fit the disk
together; a disk whose free space cannot be read takes nothing. A downloaded Xbox map's header must also give the file's own length.

**The host's hashed files.** Map sharing keeps 16 hashed files and replaces
them in turn. Arena Evolved keeps the pieces' hashes of its list and hands
them over when a listed map is asked for (no second read of the file), lets a
machine have one listed map that is not the game's in flight at a time, at most
6 machines' at once, and keeps the places of those and of the game's own map
and resource maps (`ae_map_share_file_kept`, one hook in `map_share_files.c`):
one guest cycling through the list cannot push another guest's file out. A
connection on TCP 5153 is answered for a listed file only from the address of
a machine the host shares with and sent its list to.

**Internet.** A machine is local if its address is private, link-local or
loopback (`ae_map_share_address_local`). A host shares with a machine that is
not local only with `network.map_share_internet`; a guest asks a host that is
not local only with `network.map_download_internet`. Both are off by default,
and both hold for Custom Edition maps and for machines of other builds too: a
stock guest of an Arena Evolved internet host is answered "not shared" until
the host turns INTERNET SHARING on.

**Getting all maps.** In the lobby the guest fetches the listed maps it lacks
one after another, each as a download of its own. Such a download does not
hold the guest's players, and the host does not hold the machine out of a game
that starts (`map_share_machine_needs_map` is for the game's own map). A map
being fetched this way that the host then makes the game's own is the game's
map from then on (`active_promote`): the guest is held for it, and a failure
leaves the game with its text. When
the game starts, or the game's own map must be fetched, the guest stops the
map it was on (its part file is kept) and goes on once it is back in the
lobby.

**What a stock machine sees.** A stock guest of an Arena Evolved host: no
frame; Custom Edition maps as before (on a LAN; over the internet only with
the host's switch on). A stock host of an Arena Evolved guest: requests for
Custom Edition maps as before, sent with the setting on (and over the
internet only with the guest's switch on); a guest that lacks an Xbox map
waits 5 seconds for a hello, then leaves as it did before.

### Arena Evolved: over the game's connection

(0.7.7; `port/linux/game/ae_map_share_channel.c`, its rules
`ae_map_share_channel_rules.c`, unit-tested.) A host reached only at its game
port (a forwarded port, or a tunnel that carries the game port alone) cannot be
reached on TCP 5153. An Arena Evolved guest of an Arena Evolved host of this
build reaches the host over the game's own connection instead. The network
version, the messages' numbers and the wire format are unchanged; a machine of
another build is never sent anything new.

**Who takes it.** The host's hello frame has flag 2 (`AE_MAP_SHARE_FLAG_CHANNEL`)
beside flag 1 (shared with you); a guest of an older build reads flag 1 as
before and leaves flag 2. A guest whose host said so reaches the host this way
(not on TCP 5153), over internet play's tunnel too (an invite or a listed
game: the game's stream goes through it, and so does map sharing's now; the
host must share with internet machines, `network.map_share_internet`, as
before). A guest that has not heard
a hello waits up to 2 seconds after joining before it reaches the host on TCP
5153 (a host of another build says nothing). The others the host names (the
swarm) are reached on TCP 5153 as before; the host still takes connections on
TCP 5153, from the players of other builds.

**The frames.** Map sharing's connection is a byte stream; its frames (hello,
state, pieces, hashes) go unchanged as the stream's bytes. A guest's bytes go
in the request message (83) whose level name is the frames' (`\x7F` + `AE
maps`) and whose `wanted` byte is `0xAE`, after its 72 bytes; the host's in the
offer message (84) of the same name, result `0xAE`, file count `0xFF`, after its
68 bytes. The body: type 4, the stream's session (1-255, the guest's number),
flags (1 open, 2 close, 4 the count below is valid), a zero byte, the bytes of
the other end's the sender took so far (4, little-endian), then up to 3,584
bytes of the stream. A host of an older build drops such a request (its size is
not a request's 72), and a guest of an older build is never sent the offer.

**The rules.** Frames are taken over the sender's stream alone (a datagram is
dropped), a guest's only by a host, from a machine in its game, and the host's
only by its guest on a session the guest opened. The host takes a session as it
takes a connection on TCP 5153 (while it sends maps or downloads one, and has
room for one more of the others' connections); it takes one session a machine
(a new one ends the one before) and tells a guest it has no room with a close.
An end sends no more than 256 KiB that the other has not said it took (it says
so each 64 KiB): what an end holds for the other is 256 KiB at most, and one
that sends past it, or says it took what it was not sent, is closed. An end
writes only while the game's own stream to that machine has nothing waiting to
be written: the game's messages go first, and map sharing's upload limits
(`network.map_share_upload`, `network.map_share_lan_upload`) still pace it.
Nothing waits for the other end: the game's thread never blocks on it. A
session ends with a close from either end, when the machine leaves, or when the
game's connection is gone. `HALO_MAP_SHARE_CHANNEL=off` turns it off at either
end (a host does not offer it, a guest does not use it), as a build before
0.7.7.

## Stages

1. (Done) Decoupled ticks: clients tick on their own clock with local input
   for local players and the latest relayed input for remote ones; the host
   no longer waits for clients; taps are accumulated so a quick button
   press is never lost; out-of-sync checks off. The lockstep netcode is
   gone: the host's per-tick game update carries no actions, and only
   keeps the clients' count of its ticks.
2. (Done) Authority: clients skip damage, deaths, spawns, pickups, item
   spawns, and scoring, and apply the host's state for them
   (`port/linux/game/network_distributed.c`):
   - every tick, every player's unit: which it is, alive or not, the seat
     it rides, shields and health (down, recharging, the damage they show),
     its powerups (camouflage and how long each has left), where it is (a
     client's own player's position is its own, within a tolerance, and the
     host takes it), and when dead who killed it;
   - what a client's players pick up, which the host decides: the client
     shows it (the HUD's message, the sound, a powerup's screen flash);
     only that client is told;
   - every two seconds, each player's ping (unreliable): the round trip
     of its machine's messages to the host and back, as the host smooths
     it, 0 for the host's own players, for the scoreboard;
   - twice a second and with every kill, the players' statistics that
     changed (once a second a few more, round them all, as the message is
     unreliable); when it changes (looked at five times a second, sent at
     most every other look unless the game ended; reliably, so never
     again unchanged), the game type's state (scores, the flags, the balls
     and their carriers, the king's hill, the players' speeds) and whether
     the game is over. A machine that has loaded is sent all of both at
     once. It counts the game type's events (captures, grabs and returns
     of the flags, laps, the balls reset, a ball passed to its carrier's
     killer), and a client announces those it has not had,
     as the host does its own; a client runs the rest of the game type's
     update that only shows the game (waypoints, messages, sounds, a
     carrier's speed).

   The messages are a kind of their own (the game's unused "data" message
   type), unreliable per tick, reliable for what must not be lost.
3. (Done) Object identity (`port/linux/game/network_objects.c`): the
   game's units, vehicles, weapons and equipment are the host's, at the same
   datum index (identifier and all) on every machine, so a message names
   one by its index.
   - The host tells its clients (reliably) of each such object it makes
     (what it is, where, how it looks) and each it deletes; clients make
     and delete theirs to match. A client that has loaded asks for all the
     host's objects and is told when it has them; from then on it deletes
     any such object the host has not told it of, and nothing but the
     host's word deletes the host's. That word has deleted a CTF flag or
     an oddball, which the game itself never deletes (two assertions,
     in `objects.c` and `weapons.c`, stop a build that is not `--release`
     there). Why the host deleted it is not known; the client follows
     the host's word whatever the reason: it takes the flag or ball out
     of its carrier's hands, and the goal its game type shows at it goes
     with it. The two assertions are not made for anything a client
     deletes in `distributed_client_delete`: the host's objects on its
     word, one in the place of an object the host creates, and its own
     the host has not told it of.
   - The objects placed when the map loads are placed alike everywhere:
     the host's word finds a client's already there. Past loading, a
     client's own objects (projectiles, effects: what only it sees) take
     indices from the upper half of the object array, clear of the host's.
   - Ten times a second, what every unit carries (the host's weapons, slot
     for slot, their ammunition, the weapon in hand, the grenades); a
     client moves the same weapon objects in and out of its units, which
     carry no grenades until the host says (not the unit tag's: a player
     spawned with the button held threw one the host's copy had not). A
     change of weapons or grenades goes to every client at once, and
     `INVENTORY_REPEATS` more times in case one is lost; one of
     ammunition only to the unit's player's machine at once, and to the
     others as often as they are sent that player. A client takes its own
     players' ammunition and grenade counts from the host only once a
     round trip has passed since it last fired, reloaded or threw (what
     the host says before then is from before). How old what a unit
     carries is travels in 16 bits. A client keeps an inventory whose
     unit or weapons have not come yet (the stream can trail the datagram)
     and applies it in full once they have, the newest of a unit's winning;
     one is dropped `EMPTY_INVENTORY_TICKS` after the newest came.
   - No grenade is sent: each client's copy of a unit throws its own, from
     the relayed button, and only if it has one. The host's count, less the
     one thrown, can come before the button (a player's last grenade was
     then never seen), or the button be lost: a count of another player's
     one less than the host said before, with no throw here to account for
     it (`GRENADE_THROW_TICKS`), is a throw the client missed, begun then
     (`network_objects_client_grenade_count`). Until the grenade reaches
     the hand, repeated counts leave that grenade in the inventory for
     the hand to take. An AI unit's count tells
     nothing (its grenades are unlimited), so its throw, a flag of one
     tick, goes in `IMPULSE_REPEAT_TICKS` entries, and the client tries it
     for `THROW_HELD_TICKS` or until its unit throws, even if no later
     control clears the flag. The messages and version are unchanged.
     Older hosts send each change once. Older clients apply the repeated
     counts as usual but can still miss a throw.
   - Players take the units the host spawns them with, seats are the
     host's (a client's own player's once it has ridden otherwise for
     longer than a round trip), and the CTF flags and oddballs are the same
     objects everywhere.
4. (Done) Corrections: the host sends each client where its moving objects
   are (vehicles, items, bodies) as often as they are near that client's
   nearest player (every tick within 25 world units, every second within
   60, every third within 120, every fourth further off), to every client
   three times over half a second as an object comes to rest (one lost
   would leave a falling body hanging until its turn round all of them),
   and a few of those at rest, round them all. An object at rest that a
   script moves (objects_attach and objects_detach, object_teleport) stays
   at rest, so the host sends it as a moving one while it moves: Coldsnap's
   Pelicans carry their cargo that way. A client takes the host's
   word on whether each is at rest even when its copy is close enough to
   leave where it is. A body's pose goes with it: one lying limp that the
   host moves stops lying limp (the blast that moved the host's reaches
   only the machines that see the body's player), and one the host has at
   rest is on the ground, so it lies limp again where it stops instead of
   keeping the pose of its fall in the air. A client puts its copies there, and the difference is
   drawn fading over a few ticks (`render_interpolation.c`) instead of a
   jump. A vehicle no player drives, a recording's lifepod as well as a
   Pelican, moves toward each new position the host sends at its path's
   speed (the last two positions' difference over the host's ticks between
   them), and goes on along the path for a few ticks if the next is late,
   coming back to the newest if none comes. A
   jump further than a step of the path is left where the host put it. A client drives its own player's vehicle and sends where it is,
   which the host takes within a tolerance, as it does its own player's
   unit, and no further from an anchor (one it took, a newer once a
   second) than the vehicle moves in the client's ticks since, those no
   more than its own since and a little jitter (twice the tag's top speed,
   or as fast as the host's own ticks sent its copy in the last few
   seconds beyond the velocity it took of the client, whichever is more,
   no more than 3 world units a tick, and a tenth more a tick, with the
   blend distance; its velocity no faster, without the tenth, so that the
   client's word does not raise it. During a boost the host also allows
   the speed its own copy reached under the vehicle's own push. A vehicle
   falls no faster than
   that and a tick's gravity: a long fall's last moves are the host's; a
   teleporter falls back to the tolerance); a vehicle that does not fly,
   float or stay (not a Banshee, a boat or a turret), in the air, no
   higher above where it left the ground than a thing thrown up as fast
   as it went up then, and a tenth of a world unit a tick, falls to since
   (less the client's round trip, half a second at most, and jitter), with
   2 world units more (as a player on foot); a copy at rest that the
   client's word moves wakes, so that it falls and counts its time in the
   air. The host sends the client its own
   vehicle every third tick, with the client's tick it took the vehicle at
   (`_distributed_object_predicted_bit` and a 16-bit time in the object's
   state); the client compares that with where it had the vehicle at that
   tick, and past 4 world units moves it by the difference, as it does
   its own player's unit.
5. (Done) Hits (`port/linux/game/network_damage.c`):
   - A client deals no damage. What its own players' shots, grenades,
     melee and vehicles hit, it reports to the host (reliably), with the
     host's latest tick it had heard of when it made the report.
   - The host deals a report once it has checked it: from that machine's
     player; damage one of their weapons (a vehicle's a driver's or
     gunner's; now or in the last ten seconds), a grenade the host's own game
     saw them throw in the last ten seconds that has not gone off (each
     throw's explosion is taken once, its other hits and its other damage
     (a frag grenade's shock wave) that tick with it: holding grenades
     deals nothing) or the vehicle they drove (in the
     last ten seconds: its collisions) can deal (its projectiles' impacts
     and detonations, followed through the tags), no harder than it can be
     (all of it, but an airborne melee blow's half again); of the shape the
     game gives that damage: what hits at a point (a projectile's impact,
     or its detonation on what it sticks to, and an explosion) there, its
     origin its epicenter; a melee blow from the striker's head (its
     origin) and body (its epicenter), both within a few world units of
     where the host had the player; a collision from the vehicle (its
     epicenter) within a few world units and the vehicle's size of where
     the host had the vehicle the player drove, the target (where the
     client had it) no further from it than their sizes and the push the
     vehicle gives it; the origin at the target in each (an explosion's and
     a melee blow's within its reach); what hits at a point within its
     reach of where the host had the player (their unit, or the vehicle it
     rode, and its size) since it could have been fired: the projectile's
     range, or its speed for as long as its timer runs, what it sets off
     going off from there, with 6 world units more (the host keeps thirteen
     seconds of where each player was, every third tick, as a rocket flies
     and a grenade outlives its thrower, and looks no further back than
     the client's round trip and a second before the report came; not checked for what the tags do
     not bound: a projectile that sticks, which what it sticks to carries,
     one whose timer starts once it bounces or rests, a weapon's own
     detonation; no line of sight); with `network.hit_cover` (an AE
     setting, on by default) an explosion or melee blow also needs a line
     past the level's structure to the target (`game/ae_hit_cover.c`); the target within a few world units of
     where the host had it at the tick the report was made at (a player's
     unit or vehicle: the host keeps a second of where they were) or of
     where it is (more for a fast one; also for one that is no longer a
     player's, a body or a vehicle left);
     and no more reports than the weapon that deals them fires (its rate of
     fire and projectiles a shot, with a margin; an explosion's hits count
     as one, when its damage has a reach, and no object is hit twice by
     one, the explosions of each player's reports told apart on their
     own). A report made more than three seconds ago (a burst of them held
     back while the network was out) is refused. A report is paid for
     before the host looks through its history, so a flood of them costs
     the sender its hits. The damage is dealt as a client's own hit can
     be: only the flags such a hit has, area damage as the game deals that
     damage (the report's only for damage dealt both ways), an explosion's
     direction from its epicenter to the target's centre (where the client
     had it) and its scale no more than its fall off over that distance
     gives (unless it does not fall off), any other's direction one long,
     and the host's multiplier and team, not the report's, its owner the
     player's unit (or the vehicle it rides, or a unit of theirs); a
     report with a number that is not finite, or a node, region or
     material the target does not have, is refused. With
     `network.head_check` (an AE setting, on by default), a shot that
     names a head material counts as a headshot only when its point lies
     within 0.12 world units of the head node, taken from the host's
     target now and put where the host had the target when the shooter
     saw it (a biped's head anywhere between its crouched and standing
     height, since the host has its crouch now, not at the shot); further
     off, the target's body material deals it
     (`game/ae_head_check.c`). Its own copies of a
     client's projectiles deal nothing (the report does), but once that
     client has left the game they deal what they hit, as its own do (a
     hit the client reported just before it left may so be dealt twice).
   - A vehicle's boost can turn it as well as push it. A turn applied a
     round trip late can tip it over. The driver's client predicts the push
     from the vehicle's own looping effect. Each marked push from the host
     cancels one pending prediction for that vehicle, driver and damage tag.
     Predictions expire after two seconds. Other damage using the same tag
     still plays. The host alone decides harm and how fast the vehicle may
     go. A snapshot cannot recreate the attached boost, so the client keeps
     it when discarding predicted effects. Effects that create objects are
     still discarded.
   - The host sends its clients the damage it dealt to units, and a client
     replays what it does besides the harm (which the units' states
     bring): the player's screen flash and shake, the unit's flinch, pain
     sound, knockback and stun, the scope it knocks the player out of, and
     who the HUD shows hit them. A killing blow it replays whole, so the
     body falls as the shot had it and the kill is announced with the
     host's killer (and the killer's score after it, as the host's game
     type has it: the game type's state, which brings the scores, may come
     after the blow), and a telefrag's message (a client does not decide a
     telefrag itself: it sees who blocks a teleporter a latency late); an actor's (a biped no player's, alive until then)
     too, counted by no one there (the host's statistics come as they
     are). A killing blow goes to every client; other damage to
     the machines of the unit's player, its riders and the damage's owner,
     and of the clients sent that player this tick (who can see them); a
     player's screen effects to that player's machine alone, but for a
     weapon's own shake of the player firing it (no one's damage), which
     that player's machine shows itself at once. The killing blow is sent
     with the tick's other damage and once more reliably (a client replays
     one blow of a unit only), so every body falls as the host's did: a
     body the host says is dead (the objects' states say so of an actor's,
     the units' states of a player's) that is still alive half a second on
     is killed with nothing to show.
   - A client's own projectiles respond to what they hit as the game has
     them: the host's shields and health, which the client has, say
     whether the shield or the body took the hit, and how much is left of
     it (the host's own copies of a client's projectiles likewise).

## Transport

What reaches the other machines, and how, decides how the game feels over
a real network as much as the model does (compared with Quake III, Source,
Unity's Netcode for Entities, lightyear, netfox and the Ares source):

- **Datagrams carry only what is theirs.** A datagram is known to be a
  machine's only by the address it came from, which anyone can send one
  as. So a client takes from a datagram only what the host sends in one: its
  game's advertisement, its answer to a ping, and the distributed netcode's
  messages (checked as the host's below); the game's own messages (a player
  added or removed, the game begun or over, its settings), which the host
  sends over its connection, are ignored in a datagram
  (`network_client_message_handler.c`). The host takes a client's hits,
  Discord user and readiness only over its connection too, and every
  machine drops a datagram of the netcode stamped with a tick more than 15
  seconds from the latest it had from that machine (one stamped far ahead
  would have the machine's newer ones taken for stale); a message over the
  connection is taken whatever its tick (`network_distributed.c`).
- **Nothing held back.** The game's connections (the reliable messages:
  objects made and deleted, the game type's state, hits, pickups) send each
  write at once (`TCP_NODELAY`, in `xnet.c` for the game's sockets and in
  `p2p.c` for internet play's): with Nagle's algorithm a small write waited
  for the other end's delayed acknowledgement, up to 200 ms on Windows.
- **Input every tick, unreliably, each tick's buttons several times.** A
  client sends the host its players' input after each tick, with the
  buttons of the three ticks before it, and the host sends every client
  every player's input as its tick ran it, the same way. Each tick's
  buttons are taken once, from whichever message brings them first
  (`player_queues_new.c`), so a press is lost only with four datagrams lost
  in a row, and nothing waits for a lost one to be sent again (the game's
  own per-tick update, reliable and so held up by any loss, now carries no
  input). The host's clock still reaches the clients in it, and the game's
  own client update, whose input the host no longer takes, goes ten times
  a second instead of sixty; the host takes its own players' input at
  each of its ticks.
- **A client's clock catches up slowly (`network.clock_slew`, on).** The
  host's time reached a client's clock only at the start and as a jump when
  it was over a second ahead, so a client a few ticks behind (a hitch)
  stayed behind. Each new host time in a message (the header's tick) is now
  a sample of the error, host time plus half the client's own round trip
  (`distributed_own_round_trip_ticks`, timed from the host's echo of its
  predictions) less its time; the median of the last 8 (none older than a
  second) sets a factor on the client's clock speed, beside the MCC speed:
  1 below 3 ticks behind, up to 1.05 at 30 (in proportion), 1 above 30,
  where the jump stays. Never below 1, never back. The host's speed check
  (`CLIENT_CLOCK_FAST_RATE` 1.1 and `CLIENT_CLOCK_AHEAD_TICKS` 15, both
  needed) cannot see it: the client is behind, not ahead, and runs at most
  1.05 times as fast. A client runs at most 8 ticks in a frame (was 30) of
  a network game; the ticks past that, up to 30, carry to the next frames,
  so a hitch is caught up within a few frames, and only time past 30 is
  dropped, as before. No wire change, the network version is the same
  (`game/ae_clock_slew_rules.c`, `game/ae_clock_slew.c`).
- **As few datagrams a tick as they fill.** The unreliable messages of a
  tick to a machine go together (`_distributed_message_batch`), saving each
  one's headers (internet play's tunnel adds 36 bytes to every datagram: 15
  of its header, 16 of its tag and 5 of its own inside), each message split
  between two where one is full, so none goes out part empty; the machines'
  datagrams go in a turn that starts one further each tick.
- **Stamped with their tick.** Every message carries the sender's tick
  (its header's game time); an unreliable one (the units, the input, the
  objects, the statistics, what units carry, the damage) that arrives after
  a newer of its kind is dropped, so a late datagram never puts anything
  back.
- **Taken at the tick.** The host takes a client's players' and vehicles'
  positions (the latest of each) at its next tick, not as each arrives.
- **Fewer bytes.** Vectors travel in 16 bits a part, shields and health in
  16 bits; a unit's state goes without the parts that are their defaults
  (the vehicle and seat of one that rides nothing, the position of one that
  rides, its up when straight up, the damage its shields and body show,
  powerups and camouflage when it has none, the tick its own client
  predicted it at to any other client), 35 bytes for a player on foot
  instead of 64; a player's input goes with its tick's update once a
  message, and the buttons of the three ticks before only where they
  differ from the tick after (14 to 20 bytes instead of 24); what a unit
  carries is sent when it changes (and once a second); the moving objects
  as often as they are near the client's players, the objects at rest
  round all of them, four a tick; the players' statistics when
  they change (with every kill, twice a second), with sixteen more
  players' once a second round them all; the game type's state when it
  changes, at most two and a half times a second.
- **The players each client needs, when it needs them.** The host sends a
  client every player's unit and input every tick when they are within 25
  world units of the client's own players, every second tick within 60,
  every third within 120, every fourth further off, and every sixth when no
  cluster of the client's players' can see theirs (the map's potentially
  visible set, which errs on the side of seeing: Halo's are coarse, and
  most of a map sees most of it) or they are dead. A client whose players
  are dead is sent the others as from where its players last were alive.
  None is ever left out, but a player who has left the game, whose unit
  goes only when it changes, and a dead player's input, which drives
  nothing. Whatever changes what a client sees goes at once:
  - a player's death, spawn or seat, and a player coming into sight;
  - a player's input every tick while their buttons or weapon choices
    change (the ticks it carries), so no jump, grenade or melee of theirs
    is missed, even out of sight;
  - a player a client's player aims at within 35 degrees at least every
    second tick, and within 20 degrees through a scope every tick, so a
    sniper sees a far player move as smoothly as a near one (as Ares
    raises the priority of what a player zooms onto).

  A client's own players' units go to it every tick, their input never (it
  has its own).
- **The round trip.** A client's input messages tell the host the latest
  host tick the client has had, which gives the host each client's round
  trip (smoothed as TCP smooths its own, once a message). The host keeps a
  second (32 ticks) of where players' units and vehicles were, and checks a
  client's hit against where the target was from the host tick the client
  had last heard of when it made the report (three ticks more), instead of
  against where it is now with a wide margin: however long the report
  took to come (the reliable channel's resending holds it up), that is
  when the shooter saw the target (as far back as the host keeps). A
  report made more than three seconds ago is refused.
- **The latency meter** (`latency_meter.c`, `display.latency_meter`) shows
  the same round trips, timed in milliseconds by when each machine sent the
  tick they come back naming (the last 64 ticks' send times kept), with
  nothing more sent: the host each client's, by the host tick its input
  names; a client its own, by its tick the host's state of its player (or,
  driving, its vehicle) says the host has it at. Each is the network both
  ways plus each machine's wait for its next tick, so a LAN reads 15 to 35
  ms. A client that has heard nothing from the host for two seconds shows
  "Connection problem"; the host logs a client silent as long. With the
  meter on, the scoreboard shows these where the machine has them (the
  host every client's, a client its own players'), and the host's measure
  in ticks, which every machine is sent, for the others.

## Testing

`debug.network_test` (`port/linux/game/network_test.c`) hosts or joins a
game without the menus (in a team game the joining player takes the other
team; `local:<map>` plays a local split screen game instead, which the
bots of `bots.count` join), and `debug.test_input` plays controller 1 with a scripted bot (or,
`look:<seed>`, one that stands still, only turning and looking up and
down); each machine logs every player's position, health and shields,
where they aim and face, their animation state and how hard they move,
weapons, grenades, score, kills and deaths every second, with the objects
made and removed and the hits reported, dealt, rejected and replayed, so
two machines' views of one game can be compared. `debug.network_test_kill`,
`debug.network_test_shoot`, `debug.network_test_vehicle` and
`debug.network_test_pickup` script kills, hits, a vehicle ride and a weapon
swap the bots' wandering does not reach (`debug.network_test_pickup_weapon`
picks the weapon: the first whose tag name has it in it, as "sniper"),
`debug.network_test_chat` has each machine's player say a chat line to
everyone, one to the team and one to the vehicle (the host seats the last
two players in one first), then the host mutes the last player for a
minute, each says a line, the host unmutes them and each says another,
each says a line with a link (a client's sent past its own check, for the
host to refuse), the host turns the text chat off (and on again) as each
says one more, the host mutes the last player for everyone (as its
scoreboard does) around a line each, and the last player's machine mutes
the host's for itself (as a client's scoreboard does) before another; then
each says a line at the carnage report and another two seconds into the
lobby after it, all of
which every machine's `debug.txt` records as
it shows them (the notices as `chat notice:`), and `debug.network_test_score`
shortens the game, to test the next (`host:<map>:<variant>,<variant>...`
plays the variants in turn, the next once a game is over, as the host's
button on the scores does). `debug.network_test_public` lists the host's
game in the server browser, and `browse` joins the one listed there with the
most players (not co-op, if it can), as the server browser does
(port/web/tests/internet.mjs plays the native build and browsers so).
`debug.network_latency` and
`debug.network_loss` hold back what a machine receives and drop some of its
datagrams, to test as over the internet. `debug.network_corrupt` damages
that share of the datagrams a machine receives at random (bytes changed,
cut short, stretched to a full datagram, or replaced throughout: `xnet.c`),
and `debug.network_corrupt_stream` that share of its reads of connections
(a damaged connection is closed, so a little goes a long way), from
`debug.network_corrupt_after` seconds after the start (what a host sends its
own client over the loopback is damaged too, so the game is set up and
started first), to test that nothing another machine sends can crash the
game: a host and a client with a third of their datagrams damaged must play
on, their logs noting what they refused.

With `log`, `debug.network_test` hosts and joins nothing: it logs the game
one machine plays (a `map_name` in `init.txt` plays one without the menus),
as above. `debug.network_test_cues` has the host, or that machine, run
console lines at their ticks, from the first tick every player is in.

The host logs to `debug.txt` when a player on another machine presses the
action button where the host has nothing for them to pick up, with where it
has them and the nearest item: a client that sees a pickup the host does
not.

MCC protocol version 52 reserves OpenCE text chat (87-89) and aim assist (90),
with MCC data messages at 91-94. Ordinary Xbox and Custom Edition sessions
use upstream version 32.

### Arena Evolved: Content Evolved's modded hosts

(`port/linux/game/ae_ce_host.c`, its rules `ae_ce_host_rules.c`, unit-tested.) A Content Evolved host that plays a modded
game (Firefight, or a campaign with the randomizer or skulls) advertises `0xFF00` plus its mod version in the version's
place and its network version in the reserved bytes' last two (offset 24). This build joins such a host when the mod
version is 112 and the network version is its own (44), and says why when not. The network version, the messages'
numbers of every other game and the size of this build's game settings record are unchanged, and nothing this build
advertises or sends to any other host changes.

- The host's version is kept as its network version, so every list, the lobby and the join test treat it as a host of
  44. A listing of format 2 (the lobby's modded games) is read when its stamp holds mod version 112.
- The game settings record of a Firefight game is Content Evolved's longer one: 0x2C bytes more, the Firefight options,
  after the first 0x2C option bytes. A client takes a record of exactly that size, from a host that signed itself or
  whose kind it does not know, makes it this build's record (the engine index 6, Firefight's there, is this build's 7;
  the last five option bytes, which Content Evolved uses for Floodfection, are zeroed) and keeps the Firefight options
  for the game. Any other size is refused as before.
- The client says its mod version in `_message_client_randomizer_capability` (one byte, message 35), before the join and
  every second in the lobby, as the host asks of every machine; an Arena Evolved host never receives it from an Arena
  Evolved client, and ignores it from another.
- Not played: a game that shares Tag Injector tags (the advertisement's flag 0x40, or a Firefight tag profile) which
  this build cannot download; the client says so and leaves.

### Comparing two builds

`tools/net_compare.py` checks that two builds play a network game in step:
a build with a change to the simulation, the compiler or the maths against
one without. It plays them together on the loopback, build A
hosting and B joining (and, with `--swap`, the other way round), on each
map given, each copy's player a seeded bot (`debug.test_input`
`bot:<seed>`, `--events` adds `debug.network_test_shoot` and
`debug.network_test_kill`), headless (`debug.null_renderer`, with no
display; or with `--window` a hidden window, on the display the tool was
started with, `DISPLAY` or `WAYLAND_DISPLAY`, or `--display`'s: a virtual
one, Xvfb, rather than a desktop), and compares the two machines' logs:

```sh
python tools/net_compare.py --a build/linux/halo --b <other checkout>/build/linux/halo \
    --data <folder holding maps/> --maps bloodgulch,beavercreek,hangemhigh --swap
```

It needs the retail maps, so it runs on a developer's machine or a
self-hosted runner, not in the public CI; run it before merging a change to
a build's compiler, maths or the simulation itself. A build
is its executable: a build's (`build/linux/halo`) or a release's. Each copy
gets its own folder (an executable, `config.toml` written in the copy's
folder, a data root linking the maps, and saves) in `build/net_compare/`,
removed when every game passes. It prints PASS, FAIL (with the first
divergent player, tick and field) or ERROR (a copy that did not start, join or log) for each game and
a line of figures; a copy's log and the end of its `debug.txt` are kept for
each game. It exits 0 when every game passes, 1 when any fails, even if
another was an error (a divergence is the finding; an error only a gap in
it), else 2 when any was an error. Each copy runs in a process group of its
own, which the tool ends however it ends: stopped with Ctrl-C, SIGTERM or
SIGHUP, it stops the copies and exits 128 plus the signal's number, and
killed outright, the kernel ends the copies (`PR_SET_PDEATHSIG`). `--compare <host log>
<client log>` judges two logs already written, and
`--a-wrapper`/`--b-wrapper` run a build under another program (a tracer, a
debugger). Both builds
must log the drift (below): one built before it is an error.

The host decides and a client predicts its own player, so the comparison
is not lockstep's bit for bit, but of what the netcode allows:

- **Each second's state.** For every player, what the host logged and what
  the client logged at the same tick (the machines' clocks agree: the
  ticks match). Positions within 1 world unit: a remote player's word
  comes a tick or so late, a client's prediction reaches the host as late,
  and a player runs about 0.08 world units a tick, so identical builds are
  0.04 apart on average and 0.24 at most, and a client puts its copy of a
  remote player where the host has it past `REMOTE_BLEND_DISTANCE` (1
  world unit); out for 2 seconds in a row fails. Aim within 15 degrees,
  body and shield within 0.15, and alive or dead, riding, grenades,
  weapons, score, kills, deaths and team the same: out for 3 seconds in a
  row fails, as the host's word on damage, a death, a pickup or a score is
  a round trip, or a death blow's wait, late, and a player thrown by a
  blast aims as no input says for a second or two. Rounds within 3: out
  for 6 seconds fails, as a client keeps its own player's ammunition
  while it fires and takes the host's (a pickup's) only once it stops
  (`network_objects.c`).
- **Drift.** Those agree between builds that simulate differently too,
  as the netcode corrects every copy toward the host's. What does not is
  how the host moves a client's player: each tick the host moves it on
  from where it took the client's last prediction, with the client's
  input, and then hears the client's prediction of the same tick. Where
  the host took the last a tick ago, it was of the client's tick before,
  and the host has the input of the client's tick, both machines moved
  the player one tick with the same input from much the same place, and
  `distributed_take_prediction` (network_distributed.c) notes how far
  apart the two moves were, and whether further than
  `DIVERGENCE_APART_DISTANCE` (0.0001 world units, far above the last
  bits' rounding). (The moves, not where they end: the host puts its copy
  only halfway to a prediction a little off, so where it ends would be as
  far off for ticks after anything that set them apart.) Identical builds
  move it alike to the last bit but where the player touched something
  the two machines have in slightly different places (the other player,
  a grenade's blast, an item knocked about). A build that moves a player
  otherwise is apart in most of the ticks the player moves. More than 60%
  of the ticks apart fails.

The per-second line each machine logs (`network_test_log_players`) is:

```
network test: tick <tick> player <index>: (<x> <y> <z>) h<body>/<shield>[ riding][ camo] g<grenades>/<grenades> w
  a<aim yaw>/<aim pitch> f<facing yaw> l<look yaw>/<look pitch> as<aiming screen>/<looking screen> st<animation state>
  thr<throttle>[ <weapon tag>:<rounds>...] s<score> k<kills> d<deaths> f<team kills> t<team> m<machine>
  [player <index>: dead s<score> k<kills> d<deaths> f<team kills> t<team> m<machine>] ...
  | items <on the ground> (+<created> -<deleted> !<failed> x<removed>) | <playing|game over> to <score to win>
  | sent <n> received <n> corrected <n> | hits <n> dealt <n> rejected <n> replayed <n>
  | local <player> camera (<x> <y> <z>) respawn <ticks> | drift <ticks> <apart> <mean> <largest>
```

(on one line; a riding player's position is the vehicle's, angles are in
degrees, a weapon's tag is its tag index's low 16 bits in hexadecimal, and
its rounds are those loaded and in reserve). `drift` is the host's: how
many ticks of the second it compared a client's move of its player with
its own (above), how many of them were apart, and the mean and largest
distance apart (world units); a client's is 0. net_compare.py reads every
field but the items, the hits and the camera, and compares the last game a
log has.

Calibration (on one 24-thread computer, with up to four games played at
once, 60 seconds each, both ways round, on bloodgulch, beavercreek,
hangemhigh, chillout, prisoner, ratrace, longest and carousel):

| Builds | Games | Result | Ticks apart |
| --- | --- | --- | --- |
| The Linux build against itself | 64 | 63 pass (one copy crashed, an error) | 0-13%, up to 42% with the frames uneven |
| The Linux build against itself, `--events` | 12 | 12 pass | 7-36% |
| B's players 0.5% faster | 10 | 10 fail, at the first second compared | 77-88% |
| B's players 2% faster | 6 | 6 fail, at the first second compared | 88-93% |
| B's gravity 0.5% or 2% stronger | 14 | 14 pass | 25-38% |

(B a build of the same sources with `movement_desired` or `global_gravity`
scaled in `biped_update_physics`, a change made for the test.) A change to
how players move on the ground is caught in the first second; one that
changes only the ticks in the air, as gravity does, is within what
identical builds show, and not caught. Positions agree to 0.04 world units
on average, 0.24 at most, in every game, perturbed or not: the netcode
corrects them.
