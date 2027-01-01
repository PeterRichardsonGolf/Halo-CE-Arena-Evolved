/*
NETWORK_DISTRIBUTED.H

What the distributed netcode's modules share (port/linux/NETCODE.md):
network_distributed.c (the messages, the players, the game's state),
network_objects.c (the game's objects: who has which, where they are, what
units carry) and network_damage.c (damage: the host's, replayed on its
clients, and the clients' hits, reported to the host).
*/

#ifndef  NETWORK_DISTRIBUTED_H
#define  NETWORK_DISTRIBUTED_H
#pragma once

#include "bungie_net/common/message_header.h"
#include "networking/network_connection.h"

/* ---------- constants */

/* the messages, all of the game's "data" kind (network_distributed.c) */
enum
{
	/* a client's own players' units, every tick (unreliable) */
	_distributed_message_player_prediction = 1,
	/* every player's unit, every tick (unreliable) */
	_distributed_message_unit_states,
	/* the players' statistics (unreliable) */
	_distributed_message_player_statistics,
	/* what units carry (unreliable) */
	_distributed_message_inventories,
	/* objects created and deleted (reliable) */
	_distributed_message_object_changes,
	/* where objects are (unreliable) */
	_distributed_message_object_states,
	/* the game type's state (reliable) */
	_distributed_message_game_state,
	/* the host's objects all told (reliable, to one client) */
	_distributed_message_objects_synchronized,
	/* a client has loaded the game: it wants the host's objects (reliable) */
	_distributed_message_client_ready,
	/* damage the host dealt, for its clients' effects (unreliable: to the
	machines of the players it concerns, a kill to all) */
	_distributed_message_damage_events,
	/* a client's own players' hits (reliable) */
	_distributed_message_hit_reports,
	/* the vehicle a client's own player drives, every tick (unreliable) */
	_distributed_message_vehicle_prediction,
	/* what players picked up, for their clients to show (reliable, to
	each player's machine) */
	_distributed_message_pickups,
	/* a client's own players' input, every tick, each tick's buttons with
	the next ticks' (unreliable) */
	_distributed_message_player_inputs,
	/* every player's input as the host ran it, every tick, the same way
	(unreliable) */
	_distributed_message_relayed_actions,
	/* the unreliable messages of a tick to one machine, in one datagram */
	_distributed_message_batch,
	/* the host's text to every client, which shows it in red on its
	console (a player dropped for cheating: distributed_note_client_clock) */
	_distributed_message_notice,
	/* a client's Discord user, as its Discord told it (reliable, with its
	ready: distributed_client_send_identity) */
	_distributed_message_client_identity,
	/* every player's ping as the host measures it, every two seconds, for
	the scoreboard (unreliable) */
	_distributed_message_pings,
	/* the host's actors' units: their control and state (network_actors.c).
	Retain its established number, separate from upstream's base kinds.
	The shared checkpoint agreement now requires matching session versions. */
	_distributed_message_actor_states = 64,
	/* co-op (a campaign map, no game engine): the host's structure BSP,
	twice a second, for a client to switch to; numbered as actor_states */
	_distributed_message_structure_bsp,
	/* co-op: the host's cinematic, camera and screen fade, every tick
	(network_coop.c) */
	_distributed_message_coop_presentation,
	/* (0.2.0's co-op script sounds; now part of coop_events. The number
	stays taken so a 0.2.0 build never misreads a newer message.) */
	_distributed_message_coop_sounds_retired,
	/* co-op: device group state (network_coop.c) */
	_distributed_message_coop_device_groups,
	/* co-op: which named objects exist on the host (network_coop.c) */
	_distributed_message_coop_object_names,
	/* co-op: a client's vote to skip the cutscene, to the host (network_coop.c) */
	_distributed_message_coop_skip_vote,
	/* co-op: what the host's scripts did once: sounds, titles, HUD text,
	animations (network_coop.c) */
	_distributed_message_coop_events,
	/* co-op: where the host's scenery and machines are, when they move
	(network_coop.c) */
	_distributed_message_coop_object_transforms,
	/* the damage the host's AI units are taking, which their shields'
	flares are drawn by (network_actors.c); 73 in upstream's AI sync too */
	_distributed_message_actor_damage = 73,
	/* co-op: how the host's objects look (their permutations, scale), when
	that changes (network_coop.c) */
	_distributed_message_coop_object_looks,
	/* the flinch and death animations the host picked for its units, which a
	client plays rather than its own picks (network_objects.c) */
	_distributed_message_damage_animations = 75,
	/* co-op: the host's cinematic screen effect (blur, filters, video), when
	it changes and every two seconds (network_coop.c) */
	_distributed_message_coop_screen_effect = 76,
	/* co-op: where the host's devices are (doors, elevators), when they move
	(network_coop.c) */
	_distributed_message_coop_device_states = 77,
	/* a player's vote to kick a player (network_votekick.c): to the host,
	reliably, which takes it only from the voter's own stream */
	_distributed_message_votekick = 78,
	/* the vote running as the host counts it, to each client, every second
	and when it changes (unreliable: network_votekick.c) */
	_distributed_message_votekick_status = 79,
	/* voice chat (network_voice.c), in the lobby too: a client's frame to
	the host, unreliably, with its key; a frame the host relays to a
	client; the host's settings and the client's key, reliably */
	_distributed_message_voice_up = 80,
	_distributed_message_voice_down = 81,
	_distributed_message_voice_config = 82,
	/* map sharing (map_share.c), in the lobby too, reliably: a client's
	request for the game's map, the host's offer (the files, their sizes and
	hashes) and the machines that may have them, and the client's progress */
	_distributed_message_map_share_request = 83,
	_distributed_message_map_share_offer = 84,
	_distributed_message_map_share_sources = 85,
	_distributed_message_map_share_progress = 86,
	/* the text chat (network_chat.c): a player's line to the host,
	reliably, which takes it only from the player's own machine's stream; and
	the line the host sends on to each machine that hears it, reliably */
	_distributed_message_chat_up = 87,
	_distributed_message_chat_down = 88,
	/* the host's text chat settings (network_chat.c): whether its players
	may chat and send links, to every client, reliably */
	_distributed_message_chat_config = 89,
	/* the host's mouse aim assist policy (network_host_policy.c), to every
	client, reliably, when it is ready and when the policy changes */
	_distributed_message_aim_assist_policy = 90,
	/* the host's shield effects (network_host_policy.c), to every client,
	reliably, when it is ready and when they change */
	_distributed_message_shield_effects = 91,
	/* a client's build, as it tells it: its number, configuration, the
	GitHub repository it is made from, its label and the mods it plays
	(reliable, once a game, with its ready: distributed_client_send_build).
	A host without it drops it as a kind it does not know */
	_distributed_message_client_build = 92,
	/* where a client's players' shots leave from when not from their
	units' cameras (a VR build's hand), to the host, unreliably, every tick
	while they do (network_damage.c): its line of sight check's */
	_distributed_message_fire_origins = 93,
	/* a dedicated server's vote for the next game (network_map_vote.c), in
	the lobby too, reliably: the host's choices and their votes, to every
	client, once a second and as they change, and the one that won; a
	client's choice, to the host, which takes it only from the machine's own
	stream */
	_distributed_message_map_vote = 94,
	_distributed_message_map_vote_choice = 95,
	/* Ordered host boundary for a new world or restored checkpoint. */
	_distributed_message_checkpoint = 96,

	/* MCC-only extra grenade slots; ordinary inventory packets stay exact. */
	_distributed_message_mcc_grenades = 97,
	/* MCC-only campaign gravity and breadcrumb state. */
	_distributed_message_mcc_campaign = 98,
	/* Expanded MCC scenario-name presence, in bounded chunks. */
	_distributed_message_mcc_object_names = 99,
	/* MCC host-authorized speed, ordered on the reliable stream, even paused. */
	_distributed_message_mcc_game_speed = 100,

	/* MCC host-only package transfer; retired fork envelope IDs 101/102 are unused. */
	_distributed_message_mcc_share_request = 103,
	_distributed_message_mcc_share_response = 104,
	/* MCC file validation before player admission, even when sharing is off. */
	_distributed_message_mcc_admission = 105,
	/* MCC conversion progress without dispatching incomplete game state. */
	_distributed_message_mcc_load_progress = 106,

	/* the map's riding choice and the host's riding values (network_host_policy.c), reliably from the host.
	It must stay dispatched before the MCC-only id filter (network_distributed_handle_message), which drops
	ids from _distributed_message_mcc_grenades up outside MCC games */
	_distributed_message_vehicle_riding_map = 107,

	/* the text chat between a network game's rounds (network_chat.c), in its
	lobby, where no round's player is: a line of a player of the network
	game's list (their place in it) to the host, reliably, which takes it only
	from that player's machine's stream; the line the host sends on to each
	machine that hears it, reliably; and the host's chat settings, to every
	client, reliably. Dispatched before the MCC-only id filter, as the riding
	choice's; a build without them drops them, its players neither seeing nor
	sending lines in the lobby */
	_distributed_message_lobby_chat_up = 108,
	_distributed_message_lobby_chat_down = 109,
	_distributed_message_lobby_chat_config = 110,
	/* lobby roster latency and the host's co-op settings (network_lobby.c) */
	_distributed_message_lobby_status = 111,
	_distributed_message_lobby_reply = 112,
	/* Arena Evolved's own kinds (AE hook): from 200, clear of OpenCE's (108 on: its lobby's, network version 46) and
	Content Evolved's (160 on). A machine that joined at a version before 46 (an Arena Evolved build before 1.0.0-rc14)
	numbers them from 108 instead: ae_net_kinds.c translates for it, both ways */
	_distributed_message_mark_up = 200, /* AE hook */
	_distributed_message_mark_down = 201, /* AE hook */
	_distributed_message_call_up = 202, /* AE hook */
	_distributed_message_call_down = 203, /* AE hook */
	/* a medal the host says a player earned (ae_medals.c): from the host to that player's machine, reliably; a build that
	does not know it drops it */
	_distributed_message_medal = 204, /* AE hook */
	/* the host's extra gametype settings (ae_variant_ext.c): to every client, reliably, when ready and when they
	change; a build that does not know it drops it */
	_distributed_message_ae_variant = 205, /* AE hook */
	/* the round modes' state (ae_round_net.c): to every client, reliably, when it changes and every two seconds; a build
	that does not know it drops it */
	_distributed_message_ae_round = 206, /* AE hook */
	/* a player's end-of-game summary for the post-game report (ae_pgcr_stats.c): from the host to every client, reliably,
	once for each player when the game ends; a build that does not know it drops it */
	_distributed_message_ae_pgcr = 207, /* AE hook */
	/* AE's grenade layer's state (ae_grenades_network.c): each player unit's extra grenades and scramble, each
	vehicle's stall, from the host to every client, reliably, only in a game with grenade types (whose host refuses
	the machines without them); 106 and 107 are other AE branches' */
	_distributed_message_ae_grenades = 208, /* AE hook */
	/* the weapon cache (ae_weapon_selection_game.c, design 8.4): the host's cache id and selection, to every client,
	reliably (109); a client's own id when it differs, to the host (110). Numbers 106-108 are other branches' */
	_distributed_message_ae_cache = 209, /* AE hook */
	_distributed_message_ae_cache_echo = 210, /* AE hook */
	/* the dedicated server's map check (ae_map_check.c): a client's answer to the host, reliably (111), the host's list of
	maps to a client, reliably (112); a build that does not know them drops them */
	_distributed_message_ae_map_answer = 211, /* AE hook */
	_distributed_message_ae_map_ask = 212, /* AE hook */
	/* a dedicated server's admin message (ae_server_ingame.c): to a signed-in player with a role, reliably, while a game
	is played; a build that does not know it drops it. 111 and 112 are the plan's entry check's */
	_distributed_message_ae_server_admin = 213, /* AE hook */
	/* a dedicated server's sign-in offer (ae_server_ingame.c): a salt and the salted hashes of the moderator keys it
	holds, to a machine that agreed to moderation, reliably; the player's game signs in only on a match */
	_distributed_message_ae_server_offer = 214, /* AE hook */
	/* a dedicated server's lobby info (ae_server_lobby.c): its region, join word, message of the day, the people it waits
	for, its bots on each team, the lobby's games and the vote's choices with their rules, its team rule and chat
	commands; to every Arena Evolved machine in its lobby, reliably, as it changes; a build that does not know it drops
	it. */
	_distributed_message_ae_server_lobby = 215, /* AE hook */
	/* which machine a datagram is from when machines share an address (ae_net_flow.c): the host's token to each machine,
	reliably, and the machine's token back in a datagram; a build that does not know it drops it. 111-115 are other
	branches' */
	_distributed_message_ae_flow = 216, /* AE hook */
	/* shootable grenades (ae_grenade_shot.c): a client's report of a grenade its own player's bullet passed, to the host,
	reliably (117); the host's blast, to every client, reliably (118); a build that does not know them drops them. 111-116
	are other branches' */
	_distributed_message_ae_grenade_shot_report = 217, /* AE hook */
	_distributed_message_ae_grenade_shot_blast = 218, /* AE hook */
	/* the scenario scripts the host put to sleep forever on an MCC map (ae_script_sleep_network.c): a bit vector, from
	the host to its clients, unreliable, repeated; a build that does not know it drops it. 117 and 118 are shootable
	grenades' */
	_distributed_message_ae_script_sleep = 219, /* AE hook */
	/* the AE weapon spawners' state (ae_spawners.c): the set in play and each spawner's state and seconds left, to every
	client reliably (128: 117-127 are other messages') when a state changes and every two seconds anyway; a build that does not know it drops it */
	_distributed_message_ae_spawners = 220, /* AE hook */
	/* a modded co-op game's skulls to be found (port/linux/game/skulls.c):
	the host's skulls dropped, taken, unlocked and lost, to every client,
	reliably, when they change and to a client when it is ready. Numbered
	clear of the kinds upstream adds: only a build with the mod plays a game
	that sends it (halo_port_limits.h's HALO_PORT_MOD_NETWORK_VERSION) */
	_distributed_message_skulls_state = 160,
	/* a modded co-op game's Outbreak (port/linux/game/skulls_outbreak.c):
	the host's burst of Flood spores, which effects being each machine's,
	every client plays (unreliable) */
	_distributed_message_skulls_outbreak_burst = 161,
	/* a modded co-op game's level, as the host has its tags (their count and
	fingerprint: randomizer.c), to a client when it is ready, which says so
	when its own differ (port/linux/game/skulls.c) */
	_distributed_message_mod_tags = 162,
	/* a modded multiplayer game's shared weapons (port/linux/game/tag_multiplayer.c):
	the hash and size of the host's share (or none), to each client, reliably,
	in the lobby too, when it changes and every ten seconds */
	_distributed_message_tag_share = 163,
	/* a Floodfection game's first zombies (port/linux/game/infection.c): the
	host's, to every client, reliably, when they change and to a client when
	it is ready. A build without it (upstream's) drops it as a kind it does
	not know, and plays the game as Infection */
	_distributed_message_floodfection_originals = 164,
	/* whether the host leaves the view over the shoulder to each player
	(port/linux/game/network_third_person.c), to every client, reliably,
	when it is ready and when it changes. Sent in plain games too: a build
	without it (upstream's) drops it as a kind it does not know, and its
	players stay in first person */
	_distributed_message_third_person_policy = 165,
	/* whether the host's internet game is listed in the server browser, and
	has a password (port/linux/game/network_privacy.c), to every client,
	reliably, when it is ready and when it changes. A build without it
	(upstream's) drops it as a kind it does not know */
	_distributed_message_game_privacy = 166,
	/* the host's platform of each machine, to every client, reliably:
	client builds without one have no platform icon (moved from 96, upstream's checkpoint) */
	_distributed_message_platforms = 167,
	/* a Forge map's event fired on the host (port/forge/src/forge_events.c),
	its number, to every client, reliably, whose effect spots waiting on it
	then play. A build without it (upstream's) drops it as a kind it does not
	know; the host makes what else waits on events itself */
	_distributed_message_forge_event = 168,
	/* the host's tag table: each tag's key (its group and path) and datum
	index, in parts, to a client when it is ready and before its objects
	(port/linux/game/network_tag_table.c), which makes the tags the host's
	messages name its own when its table is not the host's (another disc's
	maps, or tags added after them). A build without it (upstream's) drops it
	as a kind it does not know, and takes the host's indices as its own */
	_distributed_message_tag_table = 169,
	/* share v2 (port/linux/game/tag_share2.c): the host's share's manifest
	(its owner's identity, and its tags' groups, paths, maps and
	fingerprints), in parts, to a client before the share is told
	(_distributed_message_tag_share); a client's ask for the tags of it it
	has not got; and the host's answer, the archive of them (a delta) to
	download. A build without them (upstream's, or one before) drops them,
	and downloads the share whole */
	_distributed_message_tag_manifest = 170,
	_distributed_message_tag_delta_request = 171,
	_distributed_message_tag_delta_offer = 172,

	/* Permission to use a local shield look. Older builds ignore it. */
	_distributed_message_shield_look = 113,
	/* whether the players may have the kill feed (network.kill_feed). Older
	builds ignore it. */
	_distributed_message_kill_feed = 114,

	NUMBER_OF_DISTRIBUTED_MESSAGES = 221 /* AE hook: one past Arena Evolved's last kind, _distributed_message_ae_spawners */
};

/* a client's build, as text (every field printable ASCII and ended; mods a
line each, "folder version", in the load order) */
enum
{
	DISTRIBUTED_CLIENT_BUILD_NUMBER_SIZE = 12,
	DISTRIBUTED_CLIENT_BUILD_FLAVOR_SIZE = 16,
	DISTRIBUTED_CLIENT_BUILD_REPOSITORY_SIZE = 144,
	DISTRIBUTED_CLIENT_BUILD_VERSION_SIZE = 64,
	DISTRIBUTED_CLIENT_BUILD_MODS_SIZE = 512,
};
struct distributed_client_build
{
	char number[DISTRIBUTED_CLIENT_BUILD_NUMBER_SIZE];
	char flavor[DISTRIBUTED_CLIENT_BUILD_FLAVOR_SIZE];
	char repository[DISTRIBUTED_CLIENT_BUILD_REPOSITORY_SIZE];
	char version[DISTRIBUTED_CLIENT_BUILD_VERSION_SIZE];
	char mods[DISTRIBUTED_CLIENT_BUILD_MODS_SIZE];
	byte platform;
};

struct distributed_platform_map
{
	byte platform[HALO_PORT_MAXIMUM_NETWORK_MACHINES];
};

short network_distributed_machine_platform(long machine_index);

/* where a message goes */
enum
{
	_distributed_to_clients,
	_distributed_to_clients_reliably,
	_distributed_to_host,
	_distributed_to_host_reliably,
};

/* how far part of an error is closed rather than jumped (world units): the
host's copy of a client's own player's unit or vehicle, and a client's copy
of the host's units and objects, which it moves half of the way there each
tick, drawn as it goes; further, it is put there, drawn gliding
(network_objects_reconcile). Later Halo engines do the same. */
#define HOST_BLEND_DISTANCE 0.25f
#define HOST_VEHICLE_BLEND_DISTANCE 0.5f
#define REMOTE_BLEND_DISTANCE 1.0f
/* world units: how far a remote unit may be from where the host says
before it is put there, and how far from the origin a unit can be */
#define REMOTE_CORRECTION_TOLERANCE 0.05f
#define UNIT_WORLD_BOUND 32768.0f
#define REMOTE_VEHICLE_BLEND_DISTANCE 2.0f

enum
{
	/* the objects tracked by index: all of them */
	MAXIMUM_TRACKED_OBJECTS = HALO_PORT_MAXIMUM_OBJECTS_PER_MAP,
	MAXIMUM_TRACKED_PLAYERS = HALO_PORT_MAXIMUM_NETWORK_PLAYERS,
	/* a player index in a byte: none */
	NO_PLAYER = 0xFF,
	/* (the host, recording a replay) the recorder's machine index: one past the session's machines, which no client or bot holds, so that a game of every machine is recorded too (network_replay.c); the host's alone: no message names it, and players.c's tables have no row for it */ DISTRIBUTED_RECORDER_MACHINE = HALO_PORT_MAXIMUM_NETWORK_MACHINES, /* AE hook */
	/* the machines a tick's state goes to: the clients' and the recorder's */ DISTRIBUTED_VIEWING_MACHINES = HALO_PORT_MAXIMUM_NETWORK_MACHINES + 1, /* AE hook */
};

/* ---------- structures */

struct distributed_message_header
{
	message_header header;
	byte type;
	byte count;
	long game_time;
	/* OpenCE 42: the world this message belongs to (the host's checkpoint epoch; 0 in the lobby's and the connection's
	own messages, which no world owns). A machine takes a message of its own epoch alone */
	unsigned long checkpoint_epoch;
};

/* a vector in 16-bit parts: a unit vector's of 1/32767, a velocity's of
1/1024 world units a tick, an angular velocity's of 1/4096 of a radian */
struct distributed_vector
{
	short i;
	short j;
	short k;
};

/* (what goes on the wire, as it is on every machine) */
typedef char distributed_message_header_size_assert[
	sizeof(struct distributed_message_header) == 12 ? 1 : -1];
typedef char distributed_message_header_game_time_offset_assert[
	offsetof(struct distributed_message_header, game_time) == 4 ? 1 : -1];
typedef char distributed_message_header_epoch_offset_assert[
	offsetof(struct distributed_message_header, checkpoint_epoch) == 8 ? 1 : -1];
typedef char distributed_vector_size_assert[sizeof(struct distributed_vector) == 6 ? 1 : -1];

/* ---------- macros */

/* the entries of a type that fit one unreliable message, in a tick's batch
(its header, and the message's size and header but for its message header);
a longer message is split where a batch is full */
#define DATAGRAM_ENTRIES(type) \
	((short)((DATAGRAM_MAXIMUM_SIZE - 2 * sizeof(struct distributed_message_header) - sizeof(word) + \
		sizeof(message_header)) / sizeof(type)))
/* ... and one reliable message (its count a byte) */
#define RELIABLE_ENTRIES(type) \
	((short)MIN(255, (MAXIMUM_MESSAGE_SIZE - sizeof(struct distributed_message_header)) / sizeof(type)))

/* ---------- prototypes/NETWORK_DISTRIBUTED.C */

/* sends a message (its header filled in here) where destination says: the
unreliable ones gathered into one datagram a machine each tick */
void distributed_send(void *message, byte type, short count, word size, short destination);
void distributed_client_send_identity(void);
/* (a client) its build, to the host, once a game */
void distributed_client_send_build(void);
/* ... unreliably to one client (the host) */
void distributed_send_to_machine(long machine_index, void *message, byte type, short count, word size);
/* ... reliably to one client (the host) */
void distributed_send_to_machine_reliably(long machine_index, void *message, byte type, short count, word size);
boolean distributed_send_to_machine_reliably_checked(long machine_index, void *message, byte type, short count, word size);
/* The host's ordered world boundary (OpenCE 42), before a full object snapshot. */
void distributed_checkpoint_to_machine(long machine_index);
void network_distributed_reverted(void);
/* A client has received this epoch's ordered snapshot end (creation may retry). */
boolean distributed_checkpoint_ready(void);
/* the player at an absolute index, or NULL */
struct player_datum *distributed_player(short player_index);
/* a player's absolute index for a message, NO_PLAYER for none; and back */
byte distributed_player_to_byte(long player_index);
long distributed_player_from_byte(byte player_index);
/* whether the player is one of this machine's */
boolean distributed_player_is_local(long player_index);
/* whether this tick's host rider pass will attempt the unit's pending prediction */
boolean distributed_rider_prediction_pending(short player_index, long unit_index);
/* the player's living unit, or NONE */
long distributed_living_unit(struct player_datum const *player);
/* whether the player is one of that client machine's (the host) */
boolean distributed_machine_has_player(long machine_index, short player_index);
void distributed_count_correction(void);
/* (the host) the client machines in the game, but for its own; their count */
short distributed_client_machines(long *machine_indices, short maximum);
/* (the host) the client machines and, when a replay is recording, the recorder's (DISTRIBUTED_VIEWING_MACHINES at most): the machines a tick's state goes to */ short distributed_viewing_machines(long *machine_indices, short maximum); /* AE hook */
/* (the host) the replay recorder's machine, NONE when not recording */ long distributed_recorder_machine(void); /* AE hook */
/* (the host) network.full_detail_to_clients, as this tick read it: every
client sent every player every tick and every damage event */
boolean distributed_full_detail_to_clients(void);
/* (a replay's playback) a client's recording's own input of a tick
(network_replay.h's _network_replay_own_actions), given its player as the
host's relayed input is */
void network_distributed_own_actions(byte const *data, long size);
/* (a replay's playback) the player (an absolute index) whose input such a
record is, NONE if it cannot be read */
short network_distributed_own_actions_player(byte const *data, long size);
/* (a replay's playback) the players' facings a record holds, each found
(its player, an absolute index; the tick it is of, the host's or for a
client's own input its own; and its yaw and pitch as the wire has them,
distributed_angle_unpack's): the relayed actions in a message the client
read of its host (one in a batch too), or a client's own input's record */
void network_distributed_replay_facings(byte const *data, long size, boolean own_actions,
	void (*found)(void *context, short player_index, long tick, short yaw, short pitch), void *context);
/* (a replay's playback) a keyframe put back: the times kept by this
machine's clock (the host's last message's) are now's again, not the
keyframe's */
void network_distributed_replay_restored(void);
/* the checkpoint epoch the host's messages must carry; 0 before its boundary
(a replay from before network version 42 has none: network_replay_playback.c
gives it one) */
unsigned long network_distributed_checkpoint_epoch(void);
/* (the host) how long a message takes that client and its answer back, in
ticks (and its jitter), as its players' input messages tell */
real distributed_machine_round_trip_ticks(long machine_index);
/* (a client) the host's latest tick it has had a message of, NONE for none */
long distributed_latest_host_time(void);
/* (a client) how long the host takes to have this machine's players and
tell it back, in ticks (0 before it is measured) */
real distributed_own_round_trip_ticks(void);
/* a player's ping (the round trip of its machine's messages to the host and
back, as the host measures it) in milliseconds: 0 for the host's own
players, NONE before it is known */
long distributed_player_ping(short player_index);
/* the latency meter (latency_meter.c): the round trips above timed in
milliseconds by when this machine sent the tick they come back naming,
nothing more sent; what is shown of them is refreshed twice a second in the
tick (with Latency meter On), so the render reads it whole. (A client) its
round trip to the host, NONE before it is known or on the host */
long distributed_own_ping(void);
/* a player's round trip as this machine times it: the host each client's
(its own players' 0), a client its own players'; NONE for another's, or
before it is known */
long distributed_player_measured_ping(short player_index);
long distributed_machine_measured_ping(long machine_index);
/* (the host) its slowest client's, NONE for none */
long distributed_slowest_client_ping(void);
/* (a client) the host has sent nothing for two seconds */
boolean distributed_connection_problem(void);
/* (a client) the host has its players (or its vehicle) at that tick of this
machine's, as told now: its own round trip timed */
void distributed_note_own_round_trip(long time);
/* (the host, in its tick) the client machine a player is on, NONE for none
(the host's own players') */
long distributed_player_machine(short player_index);
/* (the host, in its tick) whether the client's players can see the player
(or the player is its own, or it has none alive to see with) */
boolean distributed_machine_sees_player(long machine_index, short player_index);
/* what a message says, checked: a number finite; a point's parts finite
and within bound of the origin; an object's index whole (its identifier
never 0, which any object at the index matches) */
boolean distributed_real_valid(real value);
boolean distributed_point_valid(real_point3d const *point, real bound);
boolean distributed_object_index_valid(long object_index);
/* whether a tag index from the host really is a tag of that group */
boolean distributed_tag_of_group(long tag_index, unsigned long group_tag);
/* the graph's animation, if a graph tag and animation index from the host are valid */
struct animation *distributed_graph_animation(long animation_graph_index, short animation_index);
/* ... an orientation's two axes (unpacked): TRUE when they are one long
and about square, then made exactly so */
boolean distributed_axes_make_valid(real_vector3d *forward, real_vector3d *up);
/* the vectors in 16 bits a part (struct distributed_vector) */
void distributed_vector_pack(real_vector3d const *vector, real scale, struct distributed_vector *result);
void distributed_vector_unpack(struct distributed_vector const *vector, real scale, real_vector3d *result);
void distributed_unit_vector_unpack(struct distributed_vector const *vector, real_vector3d *result);
#define DISTRIBUTED_UNIT_SCALE 32767.0f
#define DISTRIBUTED_VELOCITY_SCALE 1024.0f
#define DISTRIBUTED_ANGULAR_VELOCITY_SCALE 4096.0f
/* an angle as a 16-bit fraction of a turn, and back (yaw from 0 to 2 pi,
pitch from -pi to pi) */
short distributed_angle_pack(real angle);
real distributed_angle_unpack(short value, boolean signed_angle);
/* shields and health in 16 bits */
word distributed_vitality_pack(real value);
real distributed_vitality_unpack(word value);

/* (the host) a text in red on every machine's console, or on one client's
(machine_index; NONE: the host's own) */
void distributed_send_notice(char const *text);
void distributed_send_notice_to_machine(long machine_index, char const *text);
/* AE 0.7.7: why a machine is removed (host, to that machine), and what a client was told (the error's reason) */
void distributed_tell_removed(long machine_index, char const *why);
void distributed_tell_banned(long machine_index, unsigned long until);
int distributed_removal_reason(char *out, long size);
/* a client may lack the actor that killed the player */
boolean network_distributed_player_killed_by_biped(long dead_player_index);

/* (the host) a player's multi-kill among everyone's chat lines, as the
announcer names it (game_engine.c): two kills a Double Kill, three a Triple
Kill, four or more a Killtacular; nothing on a client */
void distributed_announce_multiple_kills(long player_index, short multiple_kills);
/* (the host) a player's kills in a row among everyone's chat lines, as the
announcer names them: five a Killing Spree, each five more Running Riot;
nothing on a client */
void distributed_announce_kills_in_a_row(long player_index, short kills_in_a_row);
/* (the host: a dedicated server's ban command) the next ban's reason and end
(seconds since 1970; 0: for ever), written in its bans.txt line */
void network_distributed_ban_details(char const *reason, unsigned long until);
/* (the host: a dedicated server's sv_ban_address) a ban's line in bans.txt
for an address (its text; "none" for none), a hardware id and a verified
Discord account's id (each empty for none), as the ban command writes one:
TRUE if it was written */
boolean network_distributed_ban_record(char const *address, char const *hardware_id, char const *discord_id,
	char const *names, char const *reason, unsigned long until);
/* (the host) a client machine's Discord account, its id and username: a
verified one's (a pass that checked, network_link.c), else the one it told
(empty for none); TRUE if it is verified */
boolean network_distributed_machine_discord(long machine_index, char *discord_id, long discord_id_size,
	char *discord_name, long discord_name_size);
/* whether the next ban drops its machine and keeps it out without its line
in bans.txt (network_distributed_ban_record wrote it) */
void network_distributed_ban_unrecorded(boolean unrecorded);
/* (the host) the names of a client machine's players, in ASCII */
void distributed_machine_player_names(long machine_index, char *names, long size);
/* (the host) a client machine's real IPv4 address (host byte order): an
internet play peer's endpoint, not its stand-in; 0 if not known */
unsigned long distributed_machine_real_address(long machine_index);
/* ... and the real address of a machine's address, as it joined from */
unsigned long distributed_real_address(unsigned long address);
/* (the host) a client machine's build as it told it: FALSE if it told none
(a build before the message, or not yet) */
boolean distributed_machine_client_build(long machine_index, struct distributed_client_build *build);

/* ---------- prototypes/NETWORK_VOTEKICK.C */

void network_votekick_new_game(void);
/* after each tick, on the host */
void network_votekick_host_tick(void);
/* (the host) a client's vote; from_stream: it came over the machine's own
stream (anything else is refused) */
void network_votekick_handle_request(long machine_index, void const *entries, boolean from_stream);
word network_votekick_request_entry_size(void);
/* (a client) the host's count */
void network_votekick_handle_status(void const *entries);
word network_votekick_status_entry_size(void);

/* ---------- prototypes/NETWORK_CHAT.C */

/* (the host) a client's line; from_stream: it came over the machine's own
stream (anything else is refused) */
void network_chat_handle_up(long machine_index, void const *entries, boolean from_stream);
/* (a client) a line the host sent on; from_stream: it came over the host's
connection's stream (anything else is refused) */
void network_chat_handle_down(void const *entries, boolean from_stream);
word network_chat_line_entry_size(void);
/* (a client) the host's chat settings; from_stream: as above */
void network_chat_handle_config(void const *entries, boolean from_stream);
word network_chat_config_entry_size(void);

/* ---------- prototypes/NETWORK_ACTORS.C */

void network_actors_new_game(void);
/* (the host, after each tick) the units its actors drove this tick, to
each client */
void network_actors_host_tick(void);
/* (a client) the host's word on its actors' units */
void network_actors_handle_states(void const *entries, short count);
word network_actors_entry_size(void);
/* (a client) the tags the host's actor states name, made this machine's
(network_tag_table.c) */
void network_actors_translate_tags(void *entries, short count);
/* (a client, in its tick where the host runs its actors) each actor's unit
given the control the host last sent for it */
void network_actors_drive(void);

/* ---------- prototypes/NETWORK_COOP.C */

void network_coop_new_game(void);
/* after each tick, on the host and on a client */
void network_coop_host_tick(void);
void network_coop_client_tick(void);
/* the message handlers, and their entry sizes */
word network_coop_presentation_entry_size(void);
void network_coop_handle_presentation(void const *entries, long host_time);
word network_coop_event_entry_size(void);
void network_coop_handle_events(void const *entries, short count);
/* (a client) the tags the host's co-op messages of this kind name (events,
device groups and states, object transforms and looks), made this
machine's (network_tag_table.c) */
void network_coop_translate_tags(byte type, void *entries, short count);
word network_coop_device_group_entry_size(void);
void network_coop_handle_device_groups(void const *entries, short count);
word network_coop_object_names_entry_size(void);
void network_coop_handle_object_names(void const *entries);
word network_coop_object_transform_entry_size(void);
word network_coop_object_look_entry_size(void);
void network_coop_handle_object_looks(void const *entries, short count);
word network_coop_screen_effect_entry_size(void);
word network_coop_device_state_entry_size(void);
void network_coop_handle_device_states(void const *entries, short count);
void network_coop_handle_screen_effect(void const *entries, short count);
word network_actors_damage_entry_size(void);
void network_actors_handle_damage(void const *entries, short count);
void network_coop_handle_object_transforms(void const *entries, short count);
word network_coop_skip_vote_entry_size(void);
void network_coop_handle_skip_vote(long machine_index, void const *entries);
/* game_sound.c: a sound the host's scripts played */
enum
{
	_coop_sound_impulse,
	_coop_sound_looping_start,
	_coop_sound_looping_stop,
};
void network_coop_note_sound(short kind, long definition_index, long object_index, real scale);

/* ---------- prototypes/NETWORK_OBJECTS.C */

void network_objects_new_game(void);
void network_objects_reverted(void);
void network_objects_discard_client_effects(void);
/* after each tick */
void network_objects_host_tick(void);
word network_objects_damage_animation_entry_size(void);
void network_objects_handle_damage_animations(void const *entries, short count);
void network_objects_client_tick(void);
/* (the host) a client has loaded the game and asks for the host's objects:
again, having failed to make one of them */
void network_objects_client_asked(long machine_index, boolean again);
void network_objects_host_reverted(void);
void network_objects_handle_changes(void const *entries, short count);
void network_objects_handle_synchronized(void);
/* (host_time: the message's, the host's tick its states are of) */
void network_objects_handle_states(void const *entries, short count, long host_time);
void network_objects_handle_inventories(void const *entries, short count);
/* a client: how many grenades of a type its copy of another player's unit is
to have, as the host says it carries count; one fewer than before that the
copy did not throw is thrown now */
short network_objects_client_grenade_count(long unit_index, short grenade_type, short count, boolean may_have_thrown);
/* (a client) its own player picked up the weapon, to ready once its unit has it */
void network_objects_client_picked_up_weapon(short local_player_index, long unit_index, long definition_index);
void network_objects_handle_vehicle_prediction(long machine_index, void const *entries, short count);
/* (the host) the vehicle predictions come in since the last tick, taken */
void network_objects_apply_vehicle_predictions(void);
word network_objects_entry_size(byte type);
/* (a client) the tags the host's object changes name, made this machine's
(network_tag_table.c) */
void network_objects_translate_tags(byte type, void *entries, short count);
/* whether this client has the host's object at this index */
boolean network_objects_client_has(long object_index);
/* Host says alive: recover a dead client copy after a co-op restore. */
void network_objects_expect_live_unit(long object_index);
/* moves the object where the host has it, drawn gliding from where it was */
void network_objects_correct(long object_index, real_point3d const *position, real_vector3d const *forward,
	real_vector3d const *up, real_vector3d const *velocity, real_vector3d const *angular_velocity, short kind);
/* ... or, within blend_distance of it, half of the way there (drawn as it
moves); TRUE when it was put there */
boolean network_objects_reconcile(long object_index, real_point3d const *position, real_vector3d const *forward,
	real_vector3d const *up, real_vector3d const *velocity, real_vector3d const *angular_velocity,
	real blend_distance, short kind);
/* object_set_position, and the object's children moved with it at once */
void network_objects_set_position(long object_index, real_point3d const *position, real_vector3d const *forward,
	real_vector3d const *up);
/* a vehicle's pose the netcode wrote (from before), not its own motion:
every such write calls it */
enum network_vehicle_write
{
	_network_vehicle_write_state,
	_network_vehicle_write_change,
	_network_vehicle_write_carry,
	_network_vehicle_write_prediction,
	_network_vehicle_write_own,
	_network_vehicle_write_coop,
};
void network_objects_vehicle_written(long object_index, real_point3d const *before_position,
	real_vector3d const *before_forward, real_vector3d const *before_up, short kind);
/* (a client) whether the netcode wrote the vehicle's pose this tick or the
last: its physics' kick then is no crash (vehicles.c) */
boolean network_objects_vehicle_corrected(long vehicle_index);
/* a unit in the vehicle's seat as the host has it (NONE: in none) */
void network_objects_set_seat(long unit_index, long vehicle_index, short seat_index);
/* (the host) a vehicle's own looping effect pushes it this tick */
void network_objects_note_own_push(long vehicle_index);
/* (the host) the ticks between sends to a machine of a unit at position, by
how near that machine's players are (network_actors.c) */
short network_objects_send_period(long machine_index, real_point3d const *position);

/* ---------- prototypes/NETWORK_DAMAGE.C */

struct damage_data;
boolean network_damage_vehicle_effect(long object_index, long owner_object_index, long definition_index);
void network_damage_from_effect(struct damage_data *damage, long attached_object_index);

void network_damage_new_game(void);
/* the host: a grenade a player's unit threw (units.c), whose damage that
player's machine reports */
void network_damage_note_grenade(long unit_index, short grenade_type);
void network_damage_host_tick(void);
void network_damage_client_tick(void);
void network_damage_handle_events(void const *entries, short count);
void network_damage_handle_reports(long machine_index, void const *entries, short count);
void network_damage_handle_fire_origins(long machine_index, void const *entries, short count);
word network_damage_entry_size(byte type);
/* (a client) the damage effects the host's damage events name, made this
machine's (network_tag_table.c) */
void network_damage_translate_tags(byte type, void *entries, short count);
/* what says where a local player's shots leave from when that is not their
unit's camera: the offset from it (world units), FALSE when they leave from
the camera; NULL (the default) for a build whose shots always do */
typedef boolean (*network_damage_fire_origin_source)(short local_player_index, real_vector3d *offset);
void network_damage_set_fire_origin_source(network_damage_fire_origin_source source);

#ifdef HALO_BIG_ENDIAN
/* ---------- the wire's byte order (a big-endian console)

The messages go as the PCs and the original Xbox send them, each number
little-endian. A big-endian machine (HALO_BIG_ENDIAN: the Xbox 360's and the
Wii U's PowerPC) turns a message into that order as it is sent and back as
it comes (network_distributed.c's distributed_wire_message), entry by entry
by its kind; the entries the netcode packs itself (the units' states, the
relayed actions) are put in that order as they are packed (distributed_put).
A little-endian build has none of this: its structures are the wire's. */

/* count numbers of size bytes each (2 or 4; any other size is left as it
is) at data, each reversed in place; data need not be aligned */
void distributed_wire_swap(void *data, long count, long size);
/* a field of the structure at entry, its numbers of size bytes each */
#define WIRE_SWAP_FIELD(entry, type, field, size) \
	distributed_wire_swap((byte *)(entry) + offsetof(type, field), \
		(long)(sizeof(((type *)0)->field) / (size)), (size))
/* the fields from first to last of the structure at entry, all of them
numbers of size bytes each, with no padding between them */
#define WIRE_SWAP_FIELDS(entry, type, first, last, size) \
	distributed_wire_swap((byte *)(entry) + offsetof(type, first), \
		(long)((offsetof(type, last) + sizeof(((type *)0)->last) - offsetof(type, first)) / (size)), (size))

/* the entries of a module's kinds of message (count of them at entries, of
size bytes in all: only whole entries are turned) between this machine's
order and the wire's, either way (each entry's layout is fixed); FALSE for
a kind not the module's */
boolean network_objects_wire_entries(byte type, byte *entries, short count, long size);
boolean network_damage_wire_entries(byte type, byte *entries, short count, long size);
boolean network_actors_wire_entries(byte type, byte *entries, short count, long size);
boolean network_coop_wire_entries(byte type, byte *entries, short count, long size);
/* (game_engine.c) the game type's state the host sends (game_engine_write_
network_state), between this machine's order and the wire's */
void game_engine_network_state_byte_swap(byte *buffer, long size);

/* (network_distributed.c) a message of size bytes, its message header in
this machine's order (the transport's on both sides), in the other order:
its tick, then its entries by its kind (a kind no module knows, its header
alone). A copy in one of two buffers (one for messages sent, one for those
received), which the next message that way reuses; the message itself if
it is too large to be one. */
void *distributed_wire_copy(void const *message, word size, boolean received);
/* what the netcode packs itself, a number at a time in the wire's order (a
field of several by its parts' size) */
byte *distributed_wire_put(byte *cursor, void const *data, short size, short part);
boolean distributed_wire_take(byte const **cursor, byte const *end, void *data, short size, short part);
#endif

#if defined(HALO_BIG_ENDIAN) || defined(HALO_NETWORK_WIRE_CAPTURE)
/* ---------- the wire's samples (network_distributed.c's
network_wire_self_test)

A sample of each kind of message, its fields filled one by one with numbers
of their own types' sizes (in this machine's order): a little-endian build
made with HALO_NETWORK_WIRE_CAPTURE writes their bytes, which are the wire's
(wire_samples.h); a big-endian one turns its own into the wire's order and
compares. */
/* the field (of size bytes: a byte, a short or a long) given the next
number */
void wire_sample_set(void *field, long size);
#define WIRE_SAMPLE(field) wire_sample_set(&(field), (long)sizeof(field))
/* ... each element of an array of them */
void wire_sample_array(void *array, long count, long size);
#define WIRE_SAMPLES(array) \
	wire_sample_array(array, (long)(sizeof(array) / sizeof((array)[0])), (long)sizeof((array)[0]))
#define WIRE_SAMPLE_VECTOR(vector) (WIRE_SAMPLE((vector).i), WIRE_SAMPLE((vector).j), WIRE_SAMPLE((vector).k))
/* each module's sample entries of a kind (two, or one of a kind its
handler reads one of): their bytes, 0 for a kind not the module's */
word network_objects_wire_sample(byte type, byte *entries);
word network_damage_wire_sample(byte type, byte *entries);
word network_actors_wire_sample(byte type, byte *entries);
word network_coop_wire_sample(byte type, byte *entries);
#endif

/* network_distributed.c's hooks into its sends (each on the line it goes
with, so that a little-endian build's code is what it was): nothing on a
little-endian machine */
#ifdef HALO_BIG_ENDIAN
#define WIRE_MESSAGE(message, size) distributed_wire_copy(message, size, FALSE)
#define WIRE_MESSAGE_OUT(message, size) ((message) = WIRE_MESSAGE(message, size))
#define WIRE_HEADER_OUT(header) WIRE_SWAP_FIELDS(header, struct distributed_message_header, game_time, checkpoint_epoch, sizeof(long))
#define WIRE_WORD_OUT(value) distributed_wire_swap(value, 1, sizeof(word))
/* (the one prefix, the relayed actions' update: a long) */
#define WIRE_PREFIX_OUT(prefix, size) distributed_wire_swap(prefix, (size) == sizeof(long) ? 1 : 0, sizeof(long))
#define distributed_put(cursor, data, size) distributed_wire_put(cursor, data, size, size)
#define distributed_take(cursor, end, data, size) distributed_wire_take(cursor, end, data, size, size)
#define distributed_put_parts(cursor, data, size, part) distributed_wire_put(cursor, data, size, part)
#define distributed_take_parts(cursor, end, data, size, part) distributed_wire_take(cursor, end, data, size, part)
#else
#define WIRE_MESSAGE(message, size) (message)
#define WIRE_MESSAGE_OUT(message, size)
#define WIRE_HEADER_OUT(header)
#define WIRE_WORD_OUT(value)
#define WIRE_PREFIX_OUT(prefix, size)
#define distributed_put_parts(cursor, data, size, part) distributed_put(cursor, data, size)
#define distributed_take_parts(cursor, end, data, size, part) distributed_take(cursor, end, data, size)
#endif

/* (the host) its clients' round trips, averaged, in milliseconds; 0 for none */
long network_distributed_host_round_trip_milliseconds(void);

#endif //  NETWORK_DISTRIBUTED_H
