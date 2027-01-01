/*
HALO_PORT_LIMITS.H

Multiplayer session limits of the native builds (Windows, Linux, Android),
force-included by halo_linux_prefix.h and halo_windows_prefix.h.

The Xbox game allows 16 players on at most 4 machines (up to 4 players each
on split screen). The native builds allow 128 players on up to 128
machines; split screen stays at 4 players per machine.

128 is the largest session that fits the game's existing records: player,
machine and team indices are stored in signed chars (0..127 with NONE), and
a finishing place in 7 bits.
*/

#ifndef __HALO_PORT_LIMITS_H
#define __HALO_PORT_LIMITS_H

/* what a console build asks of the shared code (its capabilities) */
#include "halo_console_features.h"

/* ---------- session limits */

/* A console's build (HALO_CONSOLE_PLAYERS, the original Xbox's) stays the
Xbox: 16 players, though on as many machines as players, one each, as the
native builds' players come. HALO_CONSOLE_LIMITS gives a desktop build the
console's limits, to test the console's side of cross-play against the PC
builds on one computer (configure.py --console-limits); it is never a
release. */
#if defined(HALO_CONSOLE_PLAYERS) || defined(HALO_CONSOLE_LIMITS)
#define HALO_PORT_CONSOLE_LIMITS 1
#ifdef HALO_CONSOLE_PLAYERS
/* HALO_CONSOLE_PLAYERS (configure.py --console-players) is the players the
console's build takes: 16, the Xbox's, unless a test build asks for 32 or 64
(which a stock console's memory does not hold: the build says so when it
starts). The tables of the players, the machines and the tunnel's peers
(P2P_MAXIMUM_PEERS, p2p_internal.h) are sized by it; a host's game with more
is left as a full game is (network_client_message_handler.c). */
#define HALO_PORT_MAXIMUM_NETWORK_PLAYERS HALO_CONSOLE_PLAYERS
/* one more machine than players: a dedicated host is machine #0, so 16
players are machines #1 to #16 */
#define HALO_PORT_MAXIMUM_NETWORK_MACHINES (HALO_CONSOLE_PLAYERS + 1)
#else
#define HALO_PORT_MAXIMUM_NETWORK_PLAYERS 16
#define HALO_PORT_MAXIMUM_NETWORK_MACHINES 16
#endif
#else
#define HALO_PORT_MAXIMUM_NETWORK_PLAYERS 128
#define HALO_PORT_MAXIMUM_NETWORK_MACHINES 128
#endif

/* the slots on the network: the PC builds' (128 and 128 since network
version 11; network version 28 keeps them), which never change; a build with the console's limits folds the PCs' game settings
record and game type states into its own slots as they arrive
(port/linux/game/network_game_layout.c, docs/cross-play.md) */
#define HALO_PORT_WIRE_NETWORK_PLAYERS 128
#define HALO_PORT_WIRE_NETWORK_MACHINES 128

/* a host polls its listening socket and one socket per machine; the Xbox's
Winsock headers default to 64 (the prefix headers define FD_SETSIZE from
this before any of them is read) */
#define HALO_PORT_FD_SETSIZE 256

/* ---------- memory capacity for these limits (game state and pools) */

#include "halo_port_capacity.h"

/* ---------- the desktop extras a console's build leaves out */

#include "halo_port_features.h"

/* ---------- struct network_game layout

The game settings record (struct network_game) is declared separately in
several networking and interface units; its layout follows from the limits.
Every copy checks its offsets against these values. The Xbox values (4
machines, 16 players) are 0x226 and 0x434. */

#define HALO_PORT_NETWORK_MACHINE_SIZE 0x44
#define HALO_PORT_NETWORK_PLAYER_SIZE 0x20
#define HALO_PORT_NETWORK_GAME_MACHINES_OFFSET 0x114
#define HALO_PORT_NETWORK_GAME_PLAYER_COUNT_OFFSET \
	(HALO_PORT_NETWORK_GAME_MACHINES_OFFSET + HALO_PORT_MAXIMUM_NETWORK_MACHINES * HALO_PORT_NETWORK_MACHINE_SIZE)
#define HALO_PORT_NETWORK_GAME_PLAYERS_OFFSET (HALO_PORT_NETWORK_GAME_PLAYER_COUNT_OFFSET + 2)
#define HALO_PORT_NETWORK_GAME_PLAYERS_END \
	(HALO_PORT_NETWORK_GAME_PLAYERS_OFFSET + HALO_PORT_MAXIMUM_NETWORK_PLAYERS * HALO_PORT_NETWORK_PLAYER_SIZE)
#define HALO_PORT_NETWORK_GAME_RANDOM_SEED_OFFSET (HALO_PORT_NETWORK_GAME_PLAYERS_END + 2)
/* (then the gametype's PC + OpenCE + Firefight options, struct game_variant_options: 0x58 bytes;
stock OpenCE is 0x2C bytes) */
#define HALO_PORT_NETWORK_GAME_VARIANT_OPTIONS_OFFSET (HALO_PORT_NETWORK_GAME_PLAYERS_END + 0xA)
#define HALO_PORT_NETWORK_GAME_LOCAL_DATA_OFFSET (HALO_PORT_NETWORK_GAME_PLAYERS_END + 0x36)
#define HALO_PORT_NETWORK_GAME_SIZE (HALO_PORT_NETWORK_GAME_PLAYERS_END + 0x3A + 64) /* MCC content and metadata SHA-256 */
/* (and after local_data, upstream's MCC content and metadata SHA-256, 64 bytes: the names SlipstreamCE's code uses
for the stock layout; Arena Evolved's records are the stock ones, without its shared agreement) */
#define HALO_PORT_STOCK_NETWORK_GAME_LOCAL_DATA_OFFSET HALO_PORT_NETWORK_GAME_LOCAL_DATA_OFFSET
#define HALO_PORT_STOCK_NETWORK_GAME_SIZE HALO_PORT_NETWORK_GAME_SIZE
/* ... at the network's slots (13,200 bytes) */
#define HALO_PORT_WIRE_NETWORK_GAME_SIZE (HALO_PORT_NETWORK_GAME_MACHINES_OFFSET + \
	HALO_PORT_WIRE_NETWORK_MACHINES * HALO_PORT_NETWORK_MACHINE_SIZE + 2 + \
	HALO_PORT_WIRE_NETWORK_PLAYERS * HALO_PORT_NETWORK_PLAYER_SIZE + 0x3A + 64)

/* ---------- system link protocol

The native builds' messages differ from the Xbox game's (longer arrays, the
game settings record in fragments), so they search for games with their own
protocol version and never see the Xbox game's, or it theirs. */

#define HALO_PORT_NETWORK_GAME_MESSAGE_VERSION 2

/* The native builds' network code has a version of its own (an unsigned
16-bit number). A host advertises a version, with its netcode, in its game's
advertisement's reserved bytes (network_server_message_handler.c), which
hosts built before there was a version send as zeros: version 0. A client
joins a host of a version this build plays with
(HALO_PORT_NETWORK_VERSION_PLAYS), and otherwise tells the player which is
newer (network_client_manager.c); a host takes a client of one.
Raise it when peers can no longer read each other's messages or must
agree on a new rule to play correctly. Compatible optional additions
can keep the version (port/linux/NETCODE.md, Versions). */
/* Version 42 integrates MCC admission/sharing and shared checkpoint, boat,
clock and scripted-pose agreement. Every map family uses the same version.
Version 43: an MCC map's damage impulses follow the damage's direction, a
vehicle on its side throws its riders, chat marks the host's lines, a co-op
cutscene's sound carries how far the host has played it, and a machine's
MCC conversion holds a round's start out of an allowance; a player standing
on a vehicle rides it (a unit's state carries the deck it stands on, the map's
riding choice has its own message: port/linux/NETCODE.md).
Version 44: MCC package offers are automatic under Map Sharing, and a joiner
may satisfy omitted base resources with its own validated local files.
Version 45: hosts announce support for optional features in the join.
Version 46: optional roster previews, lobby status, ballot level names
and separate bot counts in signed browser listings. */
#define HALO_PORT_NETWORK_VERSION 46
/* The oldest network version this build plays with. A version raised for a
change that machines of the version before it still play with (what they
send each other laid out as before, and nothing either side does that the
other's game needs to know) leaves it where it is; a change that older
machines cannot play with raises it to the new version. 43 plays with 44:
44 changed MCC package sharing alone (port/linux/network_format.txt is the
same; NETCODE.md, "Versions"), so a build of 44 joins a host of 43 and takes
its machines, but not on an MCC map: a host of 44 leaves out of a package
the base resources a machine of 43 cannot find on its own, so an MCC game
takes no machine older than HALO_PORT_NETWORK_VERSION_OLDEST_MCC. */
#define HALO_PORT_NETWORK_VERSION_OLDEST 43
/* (Arena Evolved: the range of hosts a client joins: from the oldest version this build plays with to 46, OpenCE
1.1.0's and Content Evolved build-157's. A host of a version past it is shown as newer, never joined until this game
follows it) */
#define HALO_PORT_NETWORK_VERSION_MINIMUM HALO_PORT_NETWORK_VERSION_OLDEST
#define HALO_PORT_NETWORK_VERSION_MAXIMUM 46
#define HALO_PORT_NETWORK_VERSION_OLDEST_MCC 44
/* ... the version a host says it is of when network.advertise_version chooses no other. Builds released before there
was a range join only a host that advertises their own version, so while a newer version plays with an older one, keep
this at the version the players' builds are of (Arena Evolved: 44, as OpenCE 1.1.0 announces: rc11 and later AE builds and
OpenCE 1.0.8 and later join; a client of 45 asks for 45's features by the join request's bits) */
#define HALO_PORT_NETWORK_VERSION_ADVERTISED 44
/* versions from here on are Forge sessions' own (port/forge/include/forge_engine.h,
and Content Extended's), no number of OpenCE's */
#define HALO_PORT_FORGE_VERSIONS 0x4000
/* whether a machine of network version theirs plays with this one (mcc: in
a game on an MCC map) */
#define HALO_PORT_NETWORK_VERSION_PLAYS(theirs, mcc) \
	((unsigned int)(theirs) >= ((mcc) ? HALO_PORT_NETWORK_VERSION_OLDEST_MCC : HALO_PORT_NETWORK_VERSION_OLDEST) && \
	(unsigned int)(theirs) <= HALO_PORT_NETWORK_VERSION_MAXIMUM)
/* ... the version a join request says: the host's advertised one when it is older than this build's and this build plays
with it (a host of a build before the range takes only its own), else this build's. 0: the host's is not known, as in a
join by address, which reads no advertisement: the version this build advertises itself, which every host in the range
takes (a host refuses a version newer than its own). own_host: this machine's own game, always this build's */
static inline unsigned int halo_port_join_version_to_say(unsigned int advertised, int own_host)
{
	if (own_host)
		return HALO_PORT_NETWORK_VERSION;
	if (!advertised)
		return HALO_PORT_NETWORK_VERSION_ADVERTISED;
	return advertised < (unsigned int)HALO_PORT_NETWORK_VERSION &&
		HALO_PORT_NETWORK_VERSION_PLAYS(advertised, 0) ? advertised : (unsigned int)HALO_PORT_NETWORK_VERSION;
}
/* ... the numbers in use (port/linux/src/delta.c): the three above, until a
legacy table (docs/delta.md) widens them; code asks these, not the numbers */
int delta_legacy_announce(void);
int delta_legacy_minimum(void);
int delta_legacy_maximum(void);
/* ... the advertisement's reserved bytes: the version (a little-endian word),
then flags, then the game's kind (an OpenCE gametype's mode, and Hardcore:
port/linux/game/game_modes.h's game_modes_kind), for the server browser;
a randomized campaign's setup (below) takes its byte, a campaign having no
kind */
#define HALO_PORT_ADVERTISED_VERSION_OFFSET 0
#define HALO_PORT_ADVERTISED_FLAGS_OFFSET 2
#define HALO_PORT_ADVERTISED_KIND_OFFSET 3
/* ... the host plays the distributed netcode (always, since the lockstep
netcode was removed; hosts of version 4 built before then may not) */
#define HALO_PORT_ADVERTISED_DISTRIBUTED_FLAG 0x01
/* ... whether a client joins a host that advertises this version and these flags: at least the oldest version this
build plays with (no older host, whatever the wider range above: the range is what the other machines' messages
leave out, the floor is what this build refuses), inside minimum..maximum (delta_legacy_minimum/maximum), and on the
distributed netcode. The one test: the join (network_client_manager.c), AE's lobby (ae_glue_lobby.c) and the game
lists' rows (halo_port_advertised_join_state, below) all ask it,
and port/linux/tests/ae_lobby_compat_test.c checks it. */
static inline int halo_port_advertised_joinable(unsigned int theirs, unsigned int flags, unsigned int minimum,
	unsigned int maximum)
{
	return theirs >= (unsigned int)HALO_PORT_NETWORK_VERSION_OLDEST && theirs >= minimum && theirs <= maximum &&
		(flags & HALO_PORT_ADVERTISED_DISTRIBUTED_FLAG) != 0;
}
/* AE: what the game lists say of a host that advertises this version and these flags, which they keep listed, dimmed,
when it is not joined (the Online Games screen browser_screen.c, the PC menus' lists menu_functions.c): joined (as the
test above says, and only then), or why not. A host under the oldest version this build plays with must update (whatever the range); one
over the maximum is newer than this game, which must; one inside both and off the distributed netcode plays the
lockstep netcode this game no longer has. port/linux/tests/ae_lobby_compat_test.c checks it. */
enum
{
	HALO_PORT_JOIN_OK,
	HALO_PORT_JOIN_HOST_OLDER,
	HALO_PORT_JOIN_HOST_NEWER,
	HALO_PORT_JOIN_HOST_LOCKSTEP,
};
static inline int halo_port_advertised_join_state(unsigned int theirs, unsigned int flags, unsigned int minimum,
	unsigned int maximum)
{
	if (halo_port_advertised_joinable(theirs, flags, minimum, maximum))
		return HALO_PORT_JOIN_OK;
	if (theirs > maximum)
		return HALO_PORT_JOIN_HOST_NEWER;
	if (theirs < (unsigned int)HALO_PORT_NETWORK_VERSION_OLDEST || theirs < minimum)
		return HALO_PORT_JOIN_HOST_OLDER;
	return HALO_PORT_JOIN_HOST_LOCKSTEP;
}
/* ... and the reason a list gives on the row's line, a format taking the host's version (NULL for a host that is
joined). A host that advertises no version (0: built before there was one) has the reason without a number. */
static inline char const *halo_port_join_reason_format(int state, unsigned int version)
{
	switch (state)
	{
	case HALO_PORT_JOIN_HOST_OLDER: return version ? "HOST NEEDS TO UPDATE (VERSION %u)" : "HOST NEEDS TO UPDATE";
	case HALO_PORT_JOIN_HOST_NEWER: return "UPDATE THIS GAME TO JOIN (HOST VERSION %u)";
	case HALO_PORT_JOIN_HOST_LOCKSTEP: return "HOST NEEDS TO UPDATE (OLD NETCODE, VERSION %u)";
	default: return (char const *)0;
	}
}
/* AE: a game list's version field (text, as the list server sends it) as a network version: digits only (spaces
around them allowed), 0 to 65535; -1 for anything else (a sign, letters, a larger number), which is no version:
never narrowed into one (browser.c drops the line) */
static inline long halo_port_listed_version(char const *text)
{
	long version = 0;
	int digits = 0;

	while (*text == ' ' || *text == '\t')
		text++;
	for (; *text >= '0' && *text <= '9'; text++, digits++)
	{
		version = version * 10 + (*text - '0');
		if (version > 0xFFFF)
			return -1;
	}
	while (*text == ' ' || *text == '\t' || *text == '\r' || *text == '\n')
		text++;
	return digits && !*text ? version : -1;
}
/* AE: where a game list's next game goes in an array of maximum games, count of them kept (unjoinable[]: whether
each kept one's host is not joined): the next place while there is room; in a full array a game whose host is joined
takes the place of the last kept one whose host is not (hosts this build does not join never push out those it
does); else -1, the game left out */
static inline int halo_port_listed_place(unsigned char const *unjoinable, int count, int maximum, int joinable)
{
	int index;

	if (count < maximum)
		return count;
	for (index = joinable ? count - 1 : -1; index >= 0; index--)
	{
		if (unjoinable[index])
			return index;
	}
	return -1;
}
/* ... the game is under way (loading, playing or over), not in its lobby:
the menus show it before joining it (hosts built before then never set it) */
#define HALO_PORT_ADVERTISED_IN_PROGRESS_FLAG 0x02
/* ... the host is a dedicated server, with no player of its own (halo
--server: port/linux/src/server_mode.c): the menus say so (from version 39) */
#define HALO_PORT_ADVERTISED_DEDICATED_FLAG 0x04
/* ... the game randomizes a campaign level (0x20: 0x04 is the dedicated flag,
above). The next three reserved bytes are which swaps are on (bit 0 enemies, bit 1 weapon pickups, bit 2 the
weapons actors carry, bit 3 the player's allies with the enemies, bit 4
go crazy; bits 5 to 7 the enemies', the pickups' and the actors' weapons'
one type a custom type of the Tag Injector profile a co-op host shares for
its pools: tag_multiplayer.c), the pool (0 any, 1 covenant, 2 flood, 3
human, 4 one type; 5 the shared profile's, with such a share) and
that type (0 grunt, 1 elite, 2 jackal, 3 hunter, 4 flood combat, 5 flood
carrier, 6 marine, 8 engineer, 9 sentinel). The allies' own pool shares those
bytes: the pool's byte's high four bits are their one type, and the type's
bits 4 to 6 their pool plus one (0, as a replay recorded before they had one
has it: the enemies') and bit 7 that their one type is a custom type. The next
four bytes are the placement roll, a
little-endian unsigned long, so a client lays out the level the host did.
A build that cannot run it leaves its join's capability clear and is refused
only for this game */
#define HALO_PORT_ADVERTISED_RANDOMIZER_FLAG 0x20
#define HALO_PORT_ADVERTISED_RANDOMIZER_SETUP_OFFSET 3
#define HALO_PORT_ADVERTISED_RANDOMIZER_ROLL_OFFSET 6
/* ... then five bytes: the one type's rank (randomizer.c's RANK_; bits 3 to
5 the allies' one type's), the weapon pickups' pool (0 any, 1 covenant, 2 human, 3 precision, 4 automatic,
5 power, 6 one type) and that type (randomizer.c's WEAPON_), and the same
two for the weapons the actors are given. A client copies the same tags as
the host only with all of them */
#define HALO_PORT_ADVERTISED_RANDOMIZER_WEAPONS_OFFSET 10
/* the bytes from the setup's to the last of these */
#define HALO_PORT_ADVERTISED_RANDOMIZER_SETUP_SIZE 12
/* ... the campaign game is played with skulls (port/linux/game/skulls.c).
(0x08 until mod version 113: OpenCE's capabilities flag, below, has it since
its network version 45.) The eight reserved bytes after the randomizer's are which (halo_skulls.h's
skull_set, little-endian: skull n bit n); a client plays with these, not
its own */
#define HALO_PORT_ADVERTISED_SKULLS_FLAG 0x80
#define HALO_PORT_ADVERTISED_SKULLS_OFFSET 15
#define HALO_PORT_ADVERTISED_SKULLS_SIZE 8
/* ... and after the skulls' bytes, the randomizer's Go Crazy's parts: bit 0
any NPC holds any weapon, bit 1 the engineers and sentinels in the pools,
bit 2 the flamethrower in the mixed pools, bit 3 set (a host built before
sends 0: all of them with go crazy), and the high four bits the infection
forms swapped, in tenths (0, one in three, without go crazy) */
#define HALO_PORT_ADVERTISED_RANDOMIZER_CRAZY_OFFSET 23
#define HALO_PORT_ADVERTISED_RANDOMIZER_CRAZY_SET 0x08
/* ... the campaign game's enemies drop the host's locked skulls to be found
(skulls.c): every machine copies in the skull they carry, the host tells
its clients of each dropped and taken, and every player keeps those taken
by the host's rules (a modded game). The high bit of the skulls' last byte
(skull 63, which no skull is), set with or without the skulls flag; 0x10 of
the flags until mod version 114 (OpenCE's preview flag, below, has it since
its network version 46) */
#define HALO_PORT_ADVERTISED_SKULL_DROPS_OFFSET (HALO_PORT_ADVERTISED_SKULLS_OFFSET + 7)
#define HALO_PORT_ADVERTISED_SKULL_DROPS_BIT 0x80
/* ... the multiplayer game plays the weapons of the host's Tag Injector
multiplayer profile (port/linux/game/tag_multiplayer.c): every machine adds
the host's shared weapons to the level, a client downloading them first
(map sharing), and the host swaps the map's weapons for them (a modded
game); or a co-op game plays the AI and weapons of its campaign profile,
shared the same way, which the host swaps the level's for */
#define HALO_PORT_ADVERTISED_TAG_SHARE_FLAG 0x40
/* ... a modded game (randomized, a campaign with skulls, or a game playing
a Tag Injector multiplayer or campaign profile), which builds
without the mod cannot play: its host advertises in the version's place
HALO_PORT_ADVERTISED_MODDED_VERSION, which no build without the mod is on
(it tells its player the host is on a newer version), and its own version
in the last two reserved bytes (little-endian). A game without either keeps
the plain version, and any build of it joins. A modded build joins either
kind: a modded game of its version and mod version, with the packs it
copies tags from written (watanoge_randomizer.pack; watanoge_skulls.pack
for Outbreak, Scarab and the skulls dropped: port/linux/game/tag_pack.c)
(port/linux/NETCODE.md, "Modded games") */
#define HALO_PORT_ADVERTISED_BASE_VERSION_OFFSET 24
/* the mod's own version: raised with any change to what modded games'
machines send each other, which plain games never carry. Builds before the
modded signature sent 1 as their capability (network_client_manager.c); 3
drops skulls in co-op (_distributed_message_skulls_state) and plays Outbreak
there (_distributed_message_skulls_outbreak_burst); 4 plays the Tag Injector's
multiplayer profiles (_distributed_message_tag_share, and map sharing's
shared weapons); 5 its campaign profiles in co-op (the same share, of a
campaign level); 6 copies Floodfection's burst into a level before a
multiplayer profile's tags, which moves theirs (randomizer.c); 7 its
zombies' cries too, which move them again, and tells its first zombies
(_distributed_message_floodfection_originals); 8 its leap and melee cries
and its music, which move them again; 9 advertises the randomizer allies'
own pool, whose tags a client copies too; 10 a Forge game's Tag Injector share
(_distributed_message_tag_share's kind); 11 a Firefight variant's share (its
kind) and the temporary skulls in Firefight's state; 12 a Forge marker's usage
changing (!FU:), which dropship routes hang on, and a dropship's looks in
Firefight's state; 13 a Forge AI spawn's settings (!FA:); 14 its spawn effect,
in !FA: and shown by !FE:, and the campaign effects a Forge game imports; 15
two of those effects gone, which moves the tags after them; 100 a number
Content Extended's fork, of the same signature and on 8, will not come to:
machines of the two would list each other's games; 101 a Firefight variant's
options, ROUND 2 VEHICLE's byte and ENEMY LOADOUT's; 103 Firefight's ordnance pod,
in its state and copied into its levels (which moves the tags after it), and
its variant's MAP CONTENT; 104 the game's props (tag_props.bin: the ordnance
pod's capsule, Forge's weapon rack and their Firefight copies) added to
Firefight's and Forge's levels, which moves the tags after them, and a
weapon an ordnance pod (48 pods' places in Firefight's state); 105 the pods
let go in groups, each player's own, a pod an ammo crate, a health pack or an
overshield (each pod's player, kind and use in Firefight's state); 106
the enemy drop points' kinds (Forge marker types 8-10), the Flood's drop out
of Keyes' Flood form (its time and place in Firefight's state, the form and
its gore copied into Firefight's levels from d20, which moves the tags after
them); 107 Forge's GRAVITY volumes (!FW:'s effect 5, its STRENGTH in the
damage's place, pulling every machine's physics) and an AI spawn's PLAYERS'
teams (!FA:'s team 6-8: ALL PLAYERS, RED, BLUE); 108 Forge's ONE WAY volumes
(!FW:'s effect 6), a GRAVITY volume's FALL DAMAGE OFF (!FW:'s flags, an eighth
field) and a scenery's COLLISION off (!FK:); 109 a volume's FALL DAMAGE
VANILLA/LANDING/EXIT and REMOVE INERTIA (!FW:'s flags 1-2, 4), on any volume; 110 Forge's
AI PATROL volumes (!FW:'s effect 7, the number in its flags' top bits), AI route
points ('airt' markers, all of a point in its !FH:/!FU: team) and an AI spawn's
GOAL (!FJ:); 111 Firefight's objectives (firefight_objectives.c's view, at the
end of Firefight's state); 112 the objectives' marks in that view (Use X only's
weapons, a camp's enemies, Collect's dropped skulls and its deposit's skull)
and an ammo crate's pod the props' resupply rack; 113 the skulls' flag moved
out of the way of OpenCE's capabilities flag; 114 the skull drops' flag moved
into the skulls' bytes, out of the way of OpenCE's preview flag. A Firefight
game is always of this signature (network_server_message_handler.c) */
#define HALO_PORT_MOD_NETWORK_VERSION 114
#define HALO_PORT_MODDED_VERSION_MARK 0xFF00
#define HALO_PORT_ADVERTISED_MODDED_VERSION (HALO_PORT_MODDED_VERSION_MARK | HALO_PORT_MOD_NETWORK_VERSION)
/* Only hosts setting this flag understand the high bits of the join word.
A plain version promises no extensions. */
#define HALO_PORT_ADVERTISED_CAPABILITIES_FLAG 0x08
/* (Arena Evolved: its hosts advertise the capabilities flag, and its clients say the join word's high bits) */
#define HALO_PORT_ADVERTISED_CAPABILITIES_FLAG_SENT 1 /* AE hook */
/* (Arena Evolved: ... only with an advertised version of 45 and up. Below it, the builds of before the flag read 0x08 as
the campaign's skulls (their HALO_PORT_ADVERTISED_SKULLS_FLAG, which they leave unread at 45): an AE host of a game
advertised at 44 leaves the flag out, and an AE client takes it only from a host advertising 45 and up, or one with the
preview flag beside it (a host of 46 advertised at 44), never a build of before the flag's skulls) */
#define HALO_PORT_CAPABILITIES_OLDEST_VERSION 45 /* AE hook */
#define HALO_PORT_CAPABILITIES_ADVERTISED(version, flags) (((unsigned int)(version) >= HALO_PORT_CAPABILITIES_OLDEST_VERSION || ((flags) & HALO_PORT_ADVERTISED_PREVIEW_FLAG) != 0) && (unsigned int)(version) < HALO_PORT_FORGE_VERSIONS && ((flags) & HALO_PORT_ADVERTISED_CAPABILITIES_FLAG) != 0) /* AE hook */
/* A host of version 46 can list as 44. Only this flag together with
capabilities distinguishes it from a version 45 host listing the same way. */
#define HALO_PORT_ADVERTISED_PREVIEW_FLAG 0x10
#define HALO_PORT_JOIN_UTF8 0x4000
#define HALO_PORT_CHAT_CAPABILITIES HALO_PORT_JOIN_UTF8

#define HALO_PORT_JOIN_ENEMY_ENTRY 0x8000
#define HALO_PORT_VEHICLE_CAPABILITIES HALO_PORT_JOIN_ENEMY_ENTRY

#define HALO_PORT_JOIN_FEATURES (HALO_PORT_CHAT_CAPABILITIES | HALO_PORT_VEHICLE_CAPABILITIES)
#define HALO_PORT_JOIN_LOBBY 0x2000
#define HALO_PORT_JOIN_MASK (HALO_PORT_JOIN_UTF8 | HALO_PORT_JOIN_ENEMY_ENTRY | HALO_PORT_JOIN_LOBBY)
#define HALO_PORT_JOIN_VERSION(value) (((value) & ~HALO_PORT_JOIN_MASK) == 46 ? 46 : \
	((value) & ~(HALO_PORT_JOIN_UTF8 | HALO_PORT_JOIN_ENEMY_ENTRY)) == 45 ? 45 : (value))

/* a message header's 12-bit length allows messages of up to 0xFFF bytes,
header included; the per-tick update of 128 players is 3,857 */
#define HALO_PORT_MAXIMUM_NETWORK_MESSAGE_SIZE 0x1000

/* the packet codec's limit on a decoded or encoded packet; the per-tick
update of 128 players decodes to 0x1010 bytes */
#define HALO_PORT_NETWORK_PACKET_SIZE 0x1100

/* the game settings record (HALO_PORT_NETWORK_GAME_SIZE, 13,200 bytes at 128
machines and players) does not fit one message; it is sent in pieces of
this many bytes (4 pieces), each 3,594 bytes on the wire */
#define HALO_PORT_NETWORK_GAME_SETTINGS_FRAGMENT_SIZE 0xE00

#endif /* __HALO_PORT_LIMITS_H */
