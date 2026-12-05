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
/* (then the gametype's PC options, struct game_variant_options: 0x2C bytes) */
#define HALO_PORT_NETWORK_GAME_VARIANT_OPTIONS_OFFSET (HALO_PORT_NETWORK_GAME_PLAYERS_END + 0xA)
#define HALO_PORT_NETWORK_GAME_LOCAL_DATA_OFFSET (HALO_PORT_NETWORK_GAME_PLAYERS_END + 0x36)
#define HALO_PORT_NETWORK_GAME_SIZE (HALO_PORT_NETWORK_GAME_PLAYERS_END + 0x3A + 64) /* MCC content and metadata SHA-256 */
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
16-bit number): machines of different versions cannot play together, and a
client does not join a host of another version, but tells the player which
is newer (network_client_manager.c). A host advertises it, with its netcode,
in its game's advertisement's reserved bytes (network_server_message_handler.c),
which hosts built before there was a version send as zeros: version 0.
Raise it with any change to what the machines send each other. */
/* Version 42 is OpenCE's MCC integration (the settings record's MCC identity, the join request's version, the
checkpoint epoch in every distributed message's header); version 43 its riders standing on vehicles, with the
kinds renumbered (port/linux/NETCODE.md, "Network version 43"). Arena Evolved plays the lobby, the settings record,
the header and the unit state parts as OpenCE 43 does, and none of the riding, MCC sharing or admission. */
/* Version 44 is OpenCE's MCC package workflow (offers automatic under Map Sharing, dedicated MCC hosts); its records
are version 43's, and the version says the machine speaks admission and sharing (messages 103 to 106). */
#define HALO_PORT_NETWORK_VERSION 44
/* ... the versions whose hosts a client joins: its own, and those that differ
from it only in what the other machines leave out (a message a machine of
the other version does not know it drops). Which are which is delta.h's
table (DELTA_LEGACY_VERSIONS): the minimum is its newest breaking version,
the maximum its newest or above it: hosts of OpenCE's next versions are
joined before a release follows them, as most of its raises leave the game's
messages as they were (tools/test_delta.py checks them; they stay numbers
here, which the command repository reads). A host
checks a client's version only for a game on an MCC map (ae_net_door_rules.h):
the client does otherwise (network_client_manager.c), so the range is the
client's. */
#define HALO_PORT_NETWORK_VERSION_MINIMUM 43
/* (Arena Evolved: its own version, as OpenCE, which joins hosts of its own
version alone (39 since OpenCE build-282); ChupathingyCE 0.8.0f (32) joins up to 37, so neither joins the other by number. A host of OpenCE's next version
is shown as newer, never joined until this game follows it; DELTA_LEGACY_PRESUMED is 0 in
Arena Evolved for the same reason) */
#define HALO_PORT_NETWORK_VERSION_MAXIMUM 44
/* ... the oldest version this build plays with (the minimum above, by another name): 43 sends what 44 sends (44 changed
MCC package sharing alone: the wire records are the same), so a build of 44 joins a host of 43 and a host of 44 takes
its machines. A version raised for a change the version before it still plays with leaves this where it is; one it
cannot play with raises it to the new version (and the delta table's row is breaking). */
#define HALO_PORT_NETWORK_VERSION_OLDEST HALO_PORT_NETWORK_VERSION_MINIMUM
/* ... the oldest version a game on an MCC map plays with: a host of 44 leaves out of a package the base resources a
machine of 43 cannot find on its own */
#define HALO_PORT_NETWORK_VERSION_OLDEST_MCC 44
/* ... the version a host says it is of when network.advertise_version chooses no other. Builds released before there
was a range join only a host that advertises their own version, so while a newer version plays with an older one, keep
this at the version the players' builds are of */
#define HALO_PORT_NETWORK_VERSION_ADVERTISED HALO_PORT_NETWORK_VERSION
/* ... whether a machine of network version theirs plays with this build's (mcc: in a game on an MCC map) */
#define HALO_PORT_NETWORK_VERSION_PLAYS(theirs, mcc) \
	((unsigned int)(theirs) >= ((mcc) ? HALO_PORT_NETWORK_VERSION_OLDEST_MCC : HALO_PORT_NETWORK_VERSION_OLDEST) && \
	(unsigned int)(theirs) <= HALO_PORT_NETWORK_VERSION)
/* ... the version a join request says: the host's advertised one when it is older than this build's and this build plays
with it (a host of a build before the range takes only its own), else this build's (0: the host's is not known) */
static inline unsigned int halo_port_join_version_to_say(unsigned int advertised)
{
	return advertised && advertised < (unsigned int)HALO_PORT_NETWORK_VERSION &&
		HALO_PORT_NETWORK_VERSION_PLAYS(advertised, 0) ? advertised : (unsigned int)HALO_PORT_NETWORK_VERSION;
}
/* ... the numbers in use (port/linux/src/delta.c): the three above, until a
legacy table (docs/delta.md) widens them; code asks these, not the numbers */
int delta_legacy_announce(void);
int delta_legacy_minimum(void);
int delta_legacy_maximum(void);
/* ... the advertisement's reserved bytes: the version (a little-endian word),
then flags, then the game's kind (an OpenCE gametype's mode, and Hardcore:
port/linux/game/game_modes.h's game_modes_kind), for the server browser */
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
/* ... a co-op game is played with skulls, or whose enemies drop them
(port/linux/game/skulls.c's skulls_advertisement, which this build does not
call: the game lists do not carry them yet): the flags, and the eight
reserved bytes that name the skulls (skull n, bit n, little-endian) */
#define HALO_PORT_ADVERTISED_SKULLS_FLAG 0x08
#define HALO_PORT_ADVERTISED_SKULL_DROPS_FLAG 0x10
#define HALO_PORT_ADVERTISED_SKULLS_OFFSET 15
#define HALO_PORT_ADVERTISED_SKULLS_SIZE 8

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
