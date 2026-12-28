/*
P2P.H

Internet play (p2p.c): machines that shared an invite reach each other's
system link games as if they were on one LAN. xnet.c routes the game's
traffic for them through here; sdl_platform.c passes invite links in and
out through the clipboard, as the player's settings allow.

Addresses and ports are in network byte order.
*/

#ifndef __HALO_LINUX_P2P_H
#define __HALO_LINUX_P2P_H

#include <stddef.h>

/* starts internet play, if network.online is set, when the game starts
its networking; local_address is the address the game's sockets are
reached at (network.address, else 127.0.0.1) */
void p2p_initialize(unsigned long local_address);

/* on the desktop, before anything else: if this process was started with
an invite link (halo://join/...) and another copy of the game is running,
passes the link to it and returns nonzero (this one should quit) */
int p2p_hand_off_invite(void);

/* joins the game an invite link or code leads to; text may hold other
words around it. Returns nonzero if it held an invite */
int p2p_join_invite(const char *text);
#ifdef HALO_GAME_BROWSER
/* the invite of the game this machine hosts on the internet (its 44 digits,
without halo://join/); 0 when it hosts none (browser.c) */
int p2p_hosting_invite(char *text, int size);
/* as p2p_hosting_invite, but 0 also when the game is private or has a
password: only a public game without a password is listed by its invite
(browser.c) */
int p2p_hosting_listable_invite(char *text, int size);
/* the game list took the hosted game's invite (browser.c): the token is
public now, so going private or setting a password makes a new one; one
that is no longer public is replaced at once */
void p2p_hosting_invite_announced(const char *invite);
/* a new invite for the hosted game now (the party leader's, when a member has gone: the invite the party was told is no use to
them), under the lock; the players already in the game stay in it */
void p2p_hosting_rotate_invite(void); /* AE hook */
#ifdef HALO_GAME_BROWSER
unsigned long p2p_peer_public_address(unsigned long game_address);
unsigned long p2p_public_address_number(void);
int p2p_joined_invite(char *text, int size);
/* the same as a link with its host's key and the browser's listing of the game (p2p.c): social.c's invite */
int p2p_joined_invite_details(char *link, int link_size, char *host_key, int key_size, int *listed, int *locked);
void p2p_joining_host(const unsigned char *identifier);
#endif
#endif

/* this machine's identifier, which its XNADDR carries (6 bytes) */
const unsigned char *p2p_identifier(void);
/* the address the game reaches the machine with this identifier at, if it
is an internet play peer (reached yet or not) */
int p2p_peer_address(const unsigned char *identifier, unsigned long *address);
/* Online Games' pings before joining (p2p_probe.c): while on (the screen
is open, and network.ping_games), the hosts asked about may be probed; never
when internet play is off */
void p2p_probe_browse(int on);
/* the round trip in milliseconds to the host of an invite (its code: the
host's key hash and token in hexadecimal), as a probe measured it; -1 if
none has. wanted: probe it (only a host that answers pings, as the list
says, should be asked about) */
int p2p_probe_ping(const char *invite, int wanted);
/* the ping to the machine with this identifier, in milliseconds, if the
tunnel reaches it; -1 if not, or not timed yet */
int p2p_peer_ping(const unsigned char *identifier);

/* a destination the game sends to or connects to (stream: a TCP socket;
socket: the game's UDP socket connected to it, else -1): 1 if it is a peer's
address, rewritten to the local address standing in for it; -1 if it is a
peer's (or was) but the peer cannot be reached now (the game's traffic must
not go to the address itself); 0 if it is not a peer's */
int p2p_outgoing(int stream, int socket, unsigned long *address, unsigned short *port);
/* a source the game received from, accepted from or is connected to: if
it is one standing in for a peer, the peer's address */
int p2p_incoming(int stream, unsigned long *address, unsigned short *port);
/* the local addresses standing in for this port (a broadcast's) on every
peer; returns their count */
int p2p_broadcast_targets(unsigned short port, unsigned long *addresses, unsigned short *ports, int maximum_count);
/* a datagram the game sends from a socket with the local port source_port
(bound: not 0) to address and port, sealed onto the tunnel at once (no
stand-in carries it; one is made for the answers when they come): 1 if it
is a peer's address (sent, or lost as a datagram may be); -1 if it is a
peer's (or was) but the peer cannot be reached now; 0 if it is not a
peer's */
int p2p_send_datagram(unsigned short source_port, unsigned long address, unsigned short port, const void *data,
	int size);
/* the same for a broadcast to port: to every peer the tunnel reaches;
returns their count */
int p2p_broadcast_datagram(unsigned short source_port, unsigned short port, const void *data, int size);

/* the game's socket has this local port: bound, given one, or listening
(stream and listening: it is hosting). Peers reach only these ports (a
stream's only while it listens), and datagram ports it sent them from */
void p2p_socket_port(int socket, int stream, int listening, unsigned short port);
/* a socket that peers are not to reach (bound to 127.0.0.1 alone) has this
local port: traffic from it is not a peer's whose stand-in had the port */
void p2p_port_taken(int stream, unsigned short port);
/* the game closes a socket, a datagram one of this local port (0: none, or
a stream's) */
void p2p_socket_closed(int socket, unsigned short datagram_port);

/* text for the clipboard (a new invite link), once; NULL if none. Called
from the main thread, which copies it only with network.copy_to_clipboard */
const char *p2p_take_clipboard_text(void);

/* whether a game this machine hosts may be joined from the internet (an
invite, Discord): the PC menus' Create Game > Internet (the default), not
> LAN */
void p2p_set_hosting_allowed(int allowed);
/* the invite link of the game this machine hosts (empty, 0: none, or LAN
only) */
int p2p_invite_link(char *link, int size);
/* an invite (a link or a code, or any text holding one) as the log shows
it: its first digits only, since players post their logs and an invite lets
anyone join; the dedicated server's log, its operator's, has it whole */
const char *p2p_invite_log_text(const char *invite, char *text, int size);

/* humans, capacity and bots in the same host roster. Until the game gives
a capacity, the tunnel only knows how many machines it reaches. */
void p2p_set_game_player_counts(int count, int maximum, int bot_count);

/* The public session identifier shared by the host and guests, registered
by XNet. NULL when the session ends. */
struct XNKID;
void p2p_discord_set_session(const struct XNKID *id);

int p2p_presence_enabled(void);

/* what Discord shows of the game played (port/linux/game/discord_presence.c):
its two lines (UTF-8 of whole characters, shorter than P2P_PRESENCE_TEXT_SIZE;
empty: none), its players and the most it takes (0, 0: none), and its timer:
the seconds it has run, or with counting_down the seconds left (-1: none).
Called about once a second; a timer a few seconds from the one shown is not
sent again */
enum
{
	P2P_PRESENCE_TEXT_SIZE = 128,
};
void p2p_set_presence(const char *details, const char *state, int show_server, int player_count,
	int maximum_player_count, long timer_seconds, int counting_down);

/* ---- the server browser's public games (p2p_lobby.c) */

/* whether the game this machine hosts for the internet (not LAN) is listed
in everyone's server browser: Create Game's PUBLIC; a private game is
reached only by its invite. Going private makes a new invite, if the old one
was listed */
void p2p_set_hosting_public(int public);
/* whether the game this machine hosts is listed in everyone's server
browser (PUBLIC, and network.public_lobby) */
int p2p_hosting_listed(void);
/* the network version a host advertises (its game's advertisement, its listings): network.advertise_version's when this
build announces its own and plays with it, else the announced one; in a game on an MCC map (mcc) one an MCC game plays
with (halo_port_limits.h). The _for_map form takes the map's name. */
unsigned int network_version_advertised(int mcc);
/* whether the game this machine hosts has a password (Server Setup's PASSWORD, server.password:
p2p_set_hosting_password): its host then takes a join that comes from the internet straight to its port only
as ae_net_door_rules.h says */
int p2p_hosting_has_password(void);
/* (the names upstream's callers use: social.c, network_privacy.c) whether the game hosted is offered for internet
play, not the local network's alone; and whether it has a password (p2p_hosting_has_password) */
int p2p_hosting_internet(void);
int p2p_hosting_password(void);
unsigned int network_version_advertised_for_map(const char *map);
/* whether the game this machine hosts is on an MCC map (mcc_level_name on the hosted map, told each frame by
port/linux/game/mcc_admission_game.c): a listing's map text cannot tell an @mcc or Workshop map */
void p2p_lobby_hosted_map_mcc(int mcc);
/* the password of the game hosted for the internet (Server Setup's
PASSWORD; NULL or empty: none): its listing lets only those who know it
join from the server browser (its invite link still joins it). Setting or
changing it makes a new invite, if the old one was listed. It takes a few
milliseconds (the password's key) */
void p2p_set_hosting_password(const char *password);
/* whether the game hosted for the internet has a password */
int p2p_hosting_password(void);
/* (AE) the hosted game's invite (as p2p_hosting_invite) only if it has no
password, read with the password in one critical section: what browser.c
publishes (a game with a password's invite goes nowhere). FALSE, and text
empty, for a game with a password or none hosted */
int p2p_hosting_open_invite(char *text, int size);
/* (AE) whether a password opened this invite code (p2p_listing_unlock; the
code as p2p_joined_invite gives it): browser.c sends it nowhere */
int p2p_invite_code_was_locked(const char *code);
/* whether a dedicated server hosts: its listing says so, for browsers that
list dedicated servers apart (the next p2p_set_game_listing publishes it) */
void p2p_set_hosting_dedicated(int dedicated);
/* the hosted game's details as listed (printable ASCII is kept; NULL leaves
one as it was): the game's server calls it as they change (calling it with
the same again costs little) */
/* map format in the signed listing, independent of the displayed title */
enum
{
	P2P_MAP_UNKNOWN = 0,
	P2P_MAP_XBOX = 1,
	P2P_MAP_CE = 2,
	P2P_MAP_MCC = 3
};

/* (this fork's names for where a map is from: OpenCE's map formats, which
took the stamp's byte the fork's map source had) */
#define P2P_LISTING_MAP_SOURCE_UNKNOWN P2P_MAP_UNKNOWN
#define P2P_LISTING_MAP_SOURCE_VANILLA P2P_MAP_XBOX
#define P2P_LISTING_MAP_SOURCE_CUSTOM_EDITION P2P_MAP_CE
#define P2P_LISTING_MAP_SOURCE_MCC P2P_MAP_MCC
void p2p_set_game_listing(const char *name, const char *map, int map_format, const char *gametype,
	int engine_type, int kind, int open, int in_progress, int has_teams, int randomized, int modded,
	unsigned int version);
/* the server browser: while on, the public games are gathered (asked for
when turned on, and by p2p_lobby_refresh) */
void p2p_lobby_browse(int on);
void p2p_lobby_refresh(void);

enum
{
	P2P_LISTING_NAME_SIZE = 32,
	P2P_LISTING_MAP_SIZE = 32,
	P2P_LISTING_GAMETYPE_SIZE = 24,
	/* an invite link's text (P2P_LINK_SIZE) */
	P2P_LISTING_INVITE_SIZE = 77,
	/* the host's identity and a password game's sealed invite */
	P2P_LISTING_SIGNING_KEY_SIZE = 32,
	P2P_LISTING_KEY_HASH_SIZE = 16,
	P2P_LISTING_SEALED_TOKEN_SIZE = 56,
	/* a master server's word on a listed server (master_list.c) */
	P2P_LISTING_PUBLISHER_SIZE = 32,
	P2P_LISTING_REGION_SIZE = 16,
	/* the masters that list it, by their key ids (a Discord link's pass is
	shown from one of them: player_link.c) */
	P2P_LISTING_MAXIMUM_MASTERS = 4,
	P2P_LISTING_MASTER_KEY_ID_SIZE = 8,
};

/* Chupathingy's game list (master_list.c reads it only with network.chupathingy_list, a setting this build does not
have: off): the games by their listing's key hash, each one Chupathingy's or not, a dedicated server's or not, and its
region. This build's lobby keeps none of it */
struct p2p_network_list_entry
{
	unsigned char key_hash[P2P_LISTING_KEY_HASH_SIZE];
	unsigned char chupathingy;
	unsigned char dedicated;
	char region[P2P_LISTING_REGION_SIZE + 1];
};
void p2p_lobby_take_network_list(const struct p2p_network_list_entry *entries, int count);
/* how many hosts list a game that is not shown (of a newer network version, or at a time far from this machine's
clock): none are counted here; and how many seconds this machine's clock is behind the right time, when the platform
learned it: never here (returns 0) */
int p2p_lobby_hidden_games(int *newer, int *wrong_clock);
int p2p_lobby_clock_offset(long *seconds);

/* A system link advertisement has a wide name and the full scenario
path. The browser keeps these with the identity of the advertised game
so it can check the slot again after filtering and sorting. */
struct p2p_local_game
{
	wchar_t name[16];
	char level[128];
	unsigned char key_id[8];
	short index;
};

struct p2p_listing
{
	/* (empty for a locked one until p2p_listing_unlock opens it) */
	char invite[P2P_LISTING_INVITE_SIZE];
	/* the host's (its XNADDR's abEnet once reached) */
	unsigned char identifier[6];
	char name[P2P_LISTING_NAME_SIZE + 1];
	char map[P2P_LISTING_MAP_SIZE + 1];
	/* Only the LAN and Direct Link browsers set this. */
	const struct p2p_local_game *local;
	char gametype[P2P_LISTING_GAMETYPE_SIZE + 1];
	unsigned char player_count, maximum_player_count, engine_type, map_format;
	/* -1 when the host did not report a bot count */
	int bot_count;
	/* the game's kind: an OpenCE gametype's mode, and Hardcore
	(port/linux/game/game_modes.h's game_modes_kind) */
	unsigned char kind;
	unsigned long ae_build; /* AE hook */
	unsigned char open, in_progress, has_teams, dedicated;
	/* joining it failed this run (p2p_lobby_mark_failed) */
	unsigned char failed;
	/* milliseconds, -1 if not known */
	short ping;
	/* its host is being probed for the ping now (a ping known stays), and
	whether Refresh asked for it (until that probe ends) */
	unsigned char probing, refreshing;
	/* it has a password: its invite is sealed with it (p2p_listing_unlock) */
	unsigned char locked, favourite;
	/* the master server's instance id, else this run's host key hash */
	char favourite_id[2 * P2P_LISTING_KEY_HASH_SIZE + 1];
	unsigned char key_hash[P2P_LISTING_KEY_HASH_SIZE];
	unsigned char signing_key[P2P_LISTING_SIGNING_KEY_SIZE];
	unsigned char sealed_token[P2P_LISTING_SEALED_TOKEN_SIZE];
	/* the network version it was listed under (0: not known) */
	unsigned short network_version;
	/* (dedicated, above: a dedicated server's on a master server's word; its
	listing's own flag, which its host sets, is not taken: a game the brokers
	alone list is shown as the players') listed by the master servers
	(master_list.c): by how many, its publisher's name and its region
	(empty: none said) */
	unsigned char master;
	unsigned char master_count;
	char publisher[P2P_LISTING_PUBLISHER_SIZE + 1];
	char region[P2P_LISTING_REGION_SIZE + 1];
	/* the key ids of the masters that listed it this time the browser was
	open (master_list.c): the masters its server publishes to, of those this
	machine asks */
	unsigned char master_key_ids[P2P_LISTING_MAXIMUM_MASTERS][P2P_LISTING_MASTER_KEY_ID_SIZE];
	unsigned char master_key_id_count;
	/* what the AE master says of who can join it now ("all", "ae", "ae+mcc"; empty: not said) */
	char ae_join_now[25]; /* AE hook */
	/* the address a master served for it ("host:port"; empty: none): JOIN goes straight to it */
	char ae_address[48]; /* AE hook */
	unsigned char ae_bots_known, ae_bots; /* AE hook */
	unsigned char ae_join_mixed; /* AE hook */
	/* (network: upstream's, which this build's lobby never sets: 0, as its listings of a build before it) */
	unsigned char network, randomized, modded;
};
enum
{
	P2P_LISTING_NETWORK_OPENCE,
	P2P_LISTING_NETWORK_CHUPATHINGY,
};
enum
{
	P2P_LOBBY_NETWORK_ALL,
	P2P_LOBBY_NETWORK_OPENCE,
	P2P_LOBBY_NETWORK_CHUPATHINGY,
};
/* joins a public game the server browser found (p2p_join_invite with its
invite), remembering its host: nonzero if it held an invite */
int p2p_join_listing(const struct p2p_listing *listing);
/* whether this machine is in the public game it joined from the server
browser: the tunnel still reaches its host, and no other invite was joined
since */
int p2p_joined_listed_host(void);
/* the key ids of the masters that listed the game being joined, if it was
joined from the server browser (master_key_ids): how many, 0 if not known (an
invite's, a LAN's) */
int p2p_joined_listing_masters(unsigned char (*key_ids)[P2P_LISTING_MASTER_KEY_ID_SIZE], int maximum);
/* a copy of the public games found, each once (p2p_listing_older_copy), in
the order shown (the most players first; then those not failed, the open
ones, by name); returns their count */
int p2p_lobby_games(struct p2p_listing *games, int maximum_count);
/* whether games[index] is a copy p2p_lobby_games leaves out (p2p_copies.c):
a host can sign one game's listing once for every network version, each
with a key and an invite of its own. Listings alike in all but their
version (the name, without case or the spaces around it; the map and
gametype, without case; the engine, players, most players and whether under
way) are one game, kept at its newest version, and of copies of that, the
last heard (heard_times: p2p_now's); two hosts' games of one version stay
apart. The game list's rule too (its one_per_version_set) */
int p2p_listing_older_copy(const struct p2p_listing *games, const unsigned long *heard_times, int count, int index);
/* the games the server browser shows, in its order (its sort, after its
tab and Filters): their hosts are probed in that order, those not shown
last */
void p2p_lobby_shown(const struct p2p_listing *games, int count);
/* the master servers' (port/linux/src/master_list.c, server_master.c): a
fresh signed listing of the game this machine hosts for the internet, as
the brokers get it (0 if it hosts none, or none public); a master's entry's
listing taken into the server browser's games (its signature checked) with
the master's word on it, 1 if it was; and the masters' lists fetched again
(each game's count of them starts over) */
int p2p_lobby_host_listing(unsigned char *bytes, int size);
/* network.public_address as last looked up (p2p.c), "a.b.c.d:port": 0 if it
is unset or cannot be looked up (an IPv6 one, which the tunnel does not use) */
int p2p_public_address(char *text, int size);
int p2p_lobby_take_master_listing(const unsigned char *payload, int size, const char *publisher, const char *region,
	int network_version_shown, int dedicated, const unsigned char *master_key_id, const char *server_id);
void p2p_lobby_masters_heard(void);
/* the AE master's join word for a game its list had (by the listing's signing key): kept if richer than what it had */
void p2p_lobby_set_master_join_word(const unsigned char *payload, int size, const char *word); /* AE hook */
void p2p_lobby_set_master_join_mixed(const unsigned char *payload, int size, int mixed); /* AE hook */
void p2p_lobby_set_master_address(const unsigned char *payload, int size, const char *address); /* AE hook */
void p2p_lobby_set_master_bots(const unsigned char *payload, int size, int bots); /* AE hook */
void p2p_direct_endpoint_set(unsigned long address, unsigned short port); /* AE hook */
int p2p_direct_info_ask(unsigned long address, unsigned short port); /* AE hook */
int p2p_direct_info_answer(char *invite, int size); /* AE hook */
/* how many hosts list a game of a newer network version, which is not
shown (an old build sees none of the games) */
int p2p_lobby_newer_games(void);
/* a game the browser could not join: kept, marked failed, for this run */
void p2p_lobby_mark_failed(const unsigned char *identifier);
/* whether a signalling broker answers (the player-hosted games' lists come
through them) */
int p2p_lobby_brokers_reached(void);

/* ---- what the server browser shows of the games found, and in what order:
its category, Filters and the column titles (the menus'
network.browser_* settings). Pure, over a copy of the games (the harness
tests them) */

/* network.browser_source */
enum
{
	P2P_LOBBY_SOURCE_ALL,
	P2P_LOBBY_SOURCE_FAVOURITES,
	P2P_LOBBY_SOURCE_BOTS,
	P2P_LOBBY_SOURCE_HUMANS,
	P2P_LOBBY_SOURCE_DEDICATED,
	P2P_LOBBY_SOURCE_PLAYERS,
	P2P_LOBBY_SOURCE_COOP,
	NUMBER_OF_P2P_LOBBY_SOURCES,
};
/* network.browser_maps: games on maps this machine lacks shown, not, or
those it could download as it joins */
enum
{
	P2P_LOBBY_MAPS_YES,
	P2P_LOBBY_MAPS_NO,
	P2P_LOBBY_MAPS_DOWNLOADABLE,
};
/* what a game's map is to this machine */
enum
{
	P2P_LOBBY_MAP_INSTALLED,
	P2P_LOBBY_MAP_DOWNLOADABLE,
	P2P_LOBBY_MAP_MISSING,
};
/* network.browser_sort's orders (a column title's), each in its own first
direction: dedicated servers first, then the most players, then by name
(servers, the default; dedicated is the same order by its other name); the
most players; by name, map or type (A to Z); those with a password first; the
most bots; the lowest ping first (those not timed yet last, either way) */
enum
{
	P2P_LOBBY_SORT_SERVERS,
	P2P_LOBBY_SORT_PLAYERS,
	P2P_LOBBY_SORT_NAME,
	P2P_LOBBY_SORT_MAP,
	P2P_LOBBY_SORT_TYPE,
	P2P_LOBBY_SORT_LOCKED,
	P2P_LOBBY_SORT_DEDICATED,
	P2P_LOBBY_SORT_BOTS,
	P2P_LOBBY_SORT_PING,
	NUMBER_OF_P2P_LOBBY_SORTS,
};
struct p2p_lobby_choices
{
	int source;
	int show_empty, show_full;
	/* one game engine's only (1 CTF, 2 Slayer, 3 Oddball, 4 King, 5 Race),
	0 any */
	int engine_type;
	int maps;
	const char *favourites;
};
/* the updated list of favourite ids, or zero if it would not fit */
int p2p_listing_toggle_favourite(const struct p2p_listing *game, const char *saved, char *out, size_t size);
/* reported bots occupy slots but do not count towards the player total */
int p2p_listing_full(const struct p2p_listing *game);
/* the games the choices show, kept at the front in their order; returns
how many. map_state tells what a game's map is to this machine (NULL: every
map installed). A game of another network version is kept: shown, greyed,
not joinable */
int p2p_lobby_filter(struct p2p_listing *games, int count, const struct p2p_lobby_choices *choices,
	int (*map_state)(const char *map, int format));
/* incompatible games last. Within each group, favourites first, then
the chosen column in either direction. Equal games keep their order */
void p2p_lobby_sort(struct p2p_listing *games, int count, int order, int reverse);
/* network.browser_sort's text: an order's name, "-" before it reversed
("-players"); an unknown one is players', and so is "servers" (the name
dedicated's order had while it was the default, which every config.toml
was written with) */
int p2p_lobby_sort_parse(const char *text, int *reverse);
void p2p_lobby_sort_text(int order, int reverse, char *text, int size);

/* the join of an invite (or a listing) under way: its stage, and once it
failed why, as a word ("" while it goes on): "no_answer" (the host never
answered), "no_route" (it answered, and the tunnel never reached it); or
the host's game refused it (p2p_join_refused): "full", "closed", "banned",
"password", "version" or "token" (its invite was replaced). Returns the
stage */
enum
{
	P2P_JOIN_NONE,
	/* asking the brokers for the host */
	P2P_JOIN_ASKING,
	/* the host answered: the tunnel being made (hole punching) */
	P2P_JOIN_ANSWERED,
	/* the tunnel reaches the host: the game's own join follows */
	P2P_JOIN_CONNECTED,
	P2P_JOIN_FAILED,
};
int p2p_join_progress(int *stage, char *reason, int size);
/* the host of the game joined refused it (the game's rejection code:
network_game_protocol.h's _rejection_code_*), the game's client says */
void p2p_join_refused(int rejection_code);
/* a locked game's invite (into its invite), if the password is its own:
FALSE if not; TRUE for a game with none. It takes a few milliseconds */
int p2p_listing_unlock(struct p2p_listing *listing, const char *password);

/* the sizes of a Discord user's id and name as kept (with their end), and
the text kept of either as told: only the characters allowed (digits in an
id; letters, digits, "_", "." and "-" in a name), no longer than that */
enum
{
	P2P_DISCORD_ID_SIZE = 24,
	P2P_DISCORD_NAME_SIZE = 40,
};
void p2p_discord_sanitize(char *destination, int size, const char *source, int name);
/* the Discord user signed in to the client on this machine, as its
READY told (empty if none, or internet play is off) */
void p2p_discord_identity(char *id, int id_size, char *name, int name_size);
/* this machine's hardware id, as hex (empty if none), a host told it when
joining (a keyed hash of what the machine is known by: p2p.c); and the hex
kept of one told: lowercase hex digits only, P2P_HARDWARE_ID_BYTES' worth */
enum
{
	P2P_HARDWARE_ID_BYTES = 16,
	P2P_HARDWARE_ID_SIZE = 2 * P2P_HARDWARE_ID_BYTES + 1,
};
void p2p_hardware_id(char *hex, int size);
void p2p_hardware_id_sanitize(char *destination, int size, const char *source);

/* the real address (network byte order) of the internet play peer of this
virtual address (network byte order): where its packets come from; 0 if
it is no peer's. A peer reached over IPv6 has a stand-in in 240.0.0.0/4
(reserved, no machine's) from its /64, the same for every address in it */
unsigned long p2p_peer_endpoint_address(unsigned long virtual_address);
/* the same as text, whole (an IPv4 address, or an IPv6 peer's /64:
"2001:db8:1:2::/64"), for the host's own files; nonzero if it is a peer's */
int p2p_peer_endpoint_text(unsigned long virtual_address, char *text, int size);
/* an IPv6 address or /64 as a person may write it in the host's files
(length bytes of text: "2001:DB8:B:0::/64", "2001:db8:b::1"), as
p2p_peer_endpoint_text writes its /64, into normal; 0 if it is none */
int p2p_address_text_normal(const char *text, int length, char *normal, int size);

/* ---- map sharing between the players of a game (port/linux/game/map_share.c)

The players of an internet game reach its host alone. To share a map they
reach each other too: a host tells a player the key hash of another, which
answers holders of the invite it joined with as its host does (only while
answering), and the player asks it for a session as it asked the host. */

enum
{
	/* the hash of a machine's public key, which reaches it */
	P2P_PLAYER_KEY_HASH_SIZE = 16,
	/* the port each machine takes the others' map sharing connections on:
	its game listens there without hosting */
	P2P_MAP_SHARE_PORT = 5153,
	/* the port of the host's own file connection (port/android/host/host_file_share.c; mcc_share.c's packages between
	two machines that have it); nothing here listens on it in the game itself */
	P2P_FILE_SHARE_PORT = 5154,
};

/* the identifier (6 bytes) and key hash of the internet play peer of this
virtual address (network byte order): 0 if it is no peer's */
int p2p_peer_key_hash(unsigned long virtual_address, unsigned char *identifier, unsigned char *key_hash);
/* the binding of the internet play tunnel's session with the peer of this
virtual address (network byte order), for a Discord link's pass
(player_link_binding of the session's secret, which both ends share and
nobody else has); 0 if it is no peer's */
int p2p_peer_binding(unsigned long virtual_address, unsigned char *binding);
/* whether this machine, a player of an internet game (not its host),
answers the game's other players: holders of the invite it joined with */
void p2p_set_answering_players(int on);
/* asks for a session with another player of the internet game this
machine joined, whose key has this hash (as the game's host told), if there
is none: nonzero if there is one, or it is asked for (for some seconds, or
until reached; asked again, it is asked for anew) */
int p2p_reach_player(const unsigned char *key_hash);
/* whether the tunnel reaches the machine with this identifier, and the
virtual address (network byte order) the game reaches it at */
int p2p_peer_reached(const unsigned char *identifier, unsigned long *address);
/* this network's NAT gives each destination its own port and no router
forwards the tunnel's: only games behind more lenient NATs can be reached */
int p2p_nat_strict(void);
/* (AE, the TAB menu's NETWORK STATUS) what this machine already knows of its internet play port, asking nothing: the
tunnel's UDP port (host byte order; 0 until internet play runs) and P2P_PORT_*: not known (internet play not running),
forwarded by UPnP, a strict NAT with no forwarding, or no strict NAT seen */
enum { P2P_PORT_UNKNOWN, P2P_PORT_FORWARDED, P2P_PORT_STRICT, P2P_PORT_NOT_STRICT };
int p2p_port_status(unsigned short *port);

/* BLAKE2b with a 32-byte digest (Monocypher's): a map's pieces
(map_share.c) */
void p2p_blake2b_256(const void *data, unsigned long size, unsigned char *digest);

#endif
