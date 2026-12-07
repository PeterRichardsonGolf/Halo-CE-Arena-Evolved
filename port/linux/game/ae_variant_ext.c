/* AE's extra gametype settings in play (see the header). The host's settings travel to every client reliably,
when the game is ready and when they change (network_shield_effects.c's way); a build without message 105 drops
it, and plays Halo CE's rules, which are what the default is. */
#include "cseries.h"
#include "game/game.h"
#include "interface/ui_widget.h"
#include "main/main.h"
#include "networking/network_game_globals.h"
#include "saved games/playlist_profile.h"
#include "saved games/saved_game_files.h"
#include "scenario/scenario.h"
#include "scenario/scenario_definitions.h"
#include "tag_files/files.h"
#include "interface/player_ui.h"
#include "network_distributed.h"
#include "ae_variant_ext.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <xtl.h>

struct ae_variant_ext_header
{
	unsigned long magic;
	unsigned short version;
	unsigned short size;
};

typedef char ae_variant_ext_header_size[sizeof(struct ae_variant_ext_header) == 8 ? 1 : -1];
typedef char ae_variant_ext_fits[AE_VARIANT_EXT_OFFSET >= 0x1AC &&
	AE_VARIANT_EXT_OFFSET + AE_VARIANT_EXT_BLOCK_SIZE <= SAVED_GAME_FILE_BLOCK_SIZE ? 1 : -1];
typedef char ae_variant_ext_signature_size[sizeof(XCALCSIG_SIGNATURE) == 20 ? 1 : -1];

static struct ae_variant_ext chosen;
static struct ae_variant_ext received;
static struct ae_variant_ext sent;
static int sent_valid;

struct ae_variant_ext_message
{
	struct distributed_message_header header;
	unsigned short version;
	unsigned short reserved;
	struct ae_variant_ext ext;
};

/* (version 1's message, the first 48 bytes of the settings: sent while the later bytes are all zero, and read from a host
of a build before them) */
struct ae_variant_ext_message_v1
{
	struct distributed_message_header header;
	unsigned short version;
	unsigned short reserved;
	unsigned char ext[AE_VARIANT_EXT_V1_SIZE];
};

int ae_variant_ext_from_block(unsigned char const *block, struct ae_variant_ext *ext)
{
	unsigned char const *data = block + AE_VARIANT_EXT_OFFSET;
	struct ae_variant_ext_header header;
	XCALCSIG_SIGNATURE checksum;
	unsigned long size;

	ae_variant_ext_default(ext);
	memcpy(&header, data, sizeof(header));
	/* (version 1's 48 bytes, written while the later ones are all zero, and version 2's 52) */
	if (header.magic != AE_VARIANT_EXT_MAGIC ||
		!((header.version == AE_VARIANT_EXT_VERSION && header.size == AE_VARIANT_EXT_SIZE) ||
			(header.version == AE_VARIANT_EXT_V1_VERSION && header.size == AE_VARIANT_EXT_V1_SIZE)))
	{
		return 0;
	}
	size = sizeof(header) + header.size;
	saved_game_file_generate_checksum((byte *)data, (word)size, &checksum);
	if (memcmp(&checksum, data + size, sizeof(checksum)))
		return 0;
	memcpy(ext, data + sizeof(header), header.size);
	ae_variant_ext_sanitize(ext);
	return 1;
}

void ae_variant_ext_to_block(unsigned char *block, struct ae_variant_ext const *ext)
{
	unsigned char *data = block + AE_VARIANT_EXT_OFFSET;
	struct ae_variant_ext_header header;
	unsigned long ext_size;
	unsigned long size;

	memset(data, 0, AE_VARIANT_EXT_BLOCK_SIZE);
	if (!ext || ae_variant_ext_is_default(ext))
		return;
	/* (version 1 while the bytes it does not have are zero: a build before them reads every other gametype as before) */
	ext_size = ae_variant_ext_is_v1(ext) ? AE_VARIANT_EXT_V1_SIZE : AE_VARIANT_EXT_SIZE;
	size = sizeof(header) + ext_size;
	header.magic = AE_VARIANT_EXT_MAGIC;
	header.version = ext_size == AE_VARIANT_EXT_SIZE ? AE_VARIANT_EXT_VERSION : AE_VARIANT_EXT_V1_VERSION;
	header.size = (unsigned short)ext_size;
	memcpy(data, &header, sizeof(header));
	memcpy(data + sizeof(header), ext, ext_size);
	saved_game_file_generate_checksum(data, (word)size, (XCALCSIG_SIGNATURE *)(data + size));
}

void ae_variant_ext_carry(unsigned char *block, unsigned char const *old_block)
{
	struct ae_variant_ext ext;

	if (ae_variant_ext_from_block(old_block, &ext))
		ae_variant_ext_to_block(block, &ext);
}

/* (a whole read of the gametype's 512 bytes: a valid file only) */
static int read_block(long playlist_profile_index, unsigned char *block, int writable)
{
	struct file_reference file;
	int read = 0;

	if (playlist_profile_index == NONE ||
		!TEST_FLAG(playlist_profile_index, _saved_game_file_index_valid_bit) ||
		(writable && TEST_FLAG(playlist_profile_index, _saved_game_file_index_read_only_bit)))
	{
		return 0;
	}
	playlist_profile_wait_for_write();
	if (saved_game_files_take_mutex())
	{
		if (saved_game_file_open(&file, playlist_profile_index))
		{
			read = file_set_position(&file, 0) && file_read(&file, SAVED_GAME_FILE_BLOCK_SIZE, block);
			saved_game_file_close(&file, playlist_profile_index);
		}
		saved_game_files_release_mutex();
	}
	return read;
}

int playlist_profile_get_ext(long playlist_profile_index, struct ae_variant_ext *ext)
{
	unsigned char block[SAVED_GAME_FILE_BLOCK_SIZE];

	ae_variant_ext_default(ext);
	return read_block(playlist_profile_index, block, 0) && ae_variant_ext_from_block(block, ext);
}

int playlist_profile_set_ext(long playlist_profile_index, struct ae_variant_ext const *ext)
{
	unsigned char block[SAVED_GAME_FILE_BLOCK_SIZE];
	struct file_reference file;
	int written = 0;

	if (!read_block(playlist_profile_index, block, 1))
		return 0;
	ae_variant_ext_to_block(block, ext);
	if (saved_game_files_take_mutex())
	{
		if (saved_game_file_open(&file, playlist_profile_index))
		{
			written = file_set_position(&file, 0) && file_write(&file, SAVED_GAME_FILE_BLOCK_SIZE, block);
			saved_game_file_close(&file, playlist_profile_index);
		}
		saved_game_files_release_mutex();
	}
	playlist_profile_content_changed();
	return written;
}

void platform_log(char const *format, ...);

void ae_variant_ext_choose(struct ae_variant_ext const *ext)
{
	if (ext)
	{
		chosen = *ext;
		ae_variant_ext_sanitize(&chosen);
	}
	else
		ae_variant_ext_default(&chosen);
	/* (each choice in the log: which rules the next game plays, and when a later choice replaced them) */
	platform_log("ae variant ext: %s chosen (ctf flags %02x, flag return %d, own flag waypoint %d, shootable grenades %d)",
		ext ? "a gametype's rules" : "Halo CE's rules", (unsigned)chosen.ctf_flags, (int)chosen.ctf_return,
		(int)chosen.ctf_own_flag_waypoint, (int)chosen.shootable_grenades);
}

void ae_variant_ext_choose_profile(long playlist_profile_index)
{
	struct ae_variant_ext ext;

	playlist_profile_get_ext(playlist_profile_index, &ext);
	ae_variant_ext_choose(&ext);
}

static struct ae_variant_ext pending;
static int pending_valid;

void ae_variant_ext_pending_block(unsigned char const *block)
{
	/* (a file without a block plays Halo CE's rules, as ae_variant_ext_choose_profile has it) */
	pending_valid = block != NULL;
	if (block)
		ae_variant_ext_from_block(block, &pending);
}

void ae_variant_ext_pending_profile(long playlist_profile_index)
{
	playlist_profile_get_ext(playlist_profile_index, &pending);
	pending_valid = playlist_profile_index != NONE;
}

void ae_variant_ext_pending_apply(void)
{
	if (pending_valid)
		ae_variant_ext_choose(&pending);
	pending_valid = 0;
}

void ae_variant_ext_pending_clear(void)
{
	pending_valid = 0;
}

void ae_variant_ext_set_variant_keeping(struct game_variant *variant)
{
	struct ae_variant_ext keep = chosen;

	player_ui_set_game_variant(variant);
	ae_variant_ext_choose(&keep);
}

/* HALO_AE_EXT=<hex of the block's 48 bytes>: settings for a headless game without a gametype file that holds them
(host and offline games only; a client plays the host's). Read once. */
static struct ae_variant_ext const *env_override(void)
{
	static int read;
	static int have;
	static struct ae_variant_ext env;

	if (!read)
	{
		char const *text = getenv("HALO_AE_EXT");
		size_t length = text ? strlen(text) : 0;
		size_t index;

		read = 1;
		if (length == 2 * AE_VARIANT_EXT_SIZE || length == 2 * AE_VARIANT_EXT_V1_SIZE)
		{
			unsigned char bytes[AE_VARIANT_EXT_SIZE] = { 0 };
			size_t count = length / 2;

			for (index = 0; index < count; index++)
			{
				unsigned int value;

				if (sscanf(text + 2 * index, "%2x", &value) != 1)
					break;
				bytes[index] = (unsigned char)value;
			}
			if (index == count)
			{
				memcpy(&env, bytes, sizeof(env));
				ae_variant_ext_sanitize(&env);
				have = 1;
			}
		}
	}
	return have ? &env : NULL;
}

/* (a campaign level plays Halo CE's rules on every machine: the rules of the multiplayer gametype picked or joined
before it are not its own) */
static int campaign_level(void)
{
	struct scenario *scenario = global_scenario_try_and_get();

	return scenario != NULL && scenario->type == _scenario_type_solo;
}

struct ae_variant_ext const *ae_variant_ext_game(void)
{
	static struct ae_variant_ext campaign;
	struct ae_variant_ext const *env;

	env = env_override();
	if (!env && campaign_level())
	{
		ae_variant_ext_default(&campaign);
		return &campaign;
	}
	if (game_connection() == _game_connection_network_client)
		return &received;
	return env ? env : &chosen;
}

void ae_variant_ext_reset(void)
{
	ae_variant_ext_default(&received);
	sent_valid = 0;
}

void ae_variant_ext_set_received(struct ae_variant_ext const *ext)
{
	received = *ext;
	ae_variant_ext_sanitize(&received);
}

static void message_make(struct ae_variant_ext_message *message)
{
	memset(message, 0, sizeof(*message));
	message->version = AE_VARIANT_EXT_VERSION;
	message->ext = chosen;
}

/* the message as it goes: version 2's whole while Floodfection's bytes are used, else version 1's, which every build of
this message reads; returns the message's size */
static unsigned short message_pack(unsigned char *out)
{
	struct ae_variant_ext_message message;

	message_make(&message);
	if (ae_variant_ext_is_v1(&chosen))
	{
		struct ae_variant_ext_message_v1 v1;

		memset(&v1, 0, sizeof(v1));
		v1.header = message.header;
		v1.version = AE_VARIANT_EXT_V1_VERSION;
		memcpy(v1.ext, &chosen, sizeof(v1.ext));
		memcpy(out, &v1, sizeof(v1));
		return (unsigned short)sizeof(v1);
	}
	memcpy(out, &message, sizeof(message));
	return (unsigned short)sizeof(message);
}

void ae_variant_ext_send(long machine_index)
{
	unsigned char bytes[sizeof(struct ae_variant_ext_message)];
	unsigned short size;

	if (game_connection() != _game_connection_network_server)
		return;
	size = message_pack(bytes);
	distributed_send_to_machine_reliably(machine_index, bytes, _distributed_message_ae_variant, 1, size);
}

void ae_variant_ext_update(void)
{
	unsigned char bytes[sizeof(struct ae_variant_ext_message)];
	unsigned short size;

	if (!game_in_progress() || main_menu_is_active() || game_connection() != _game_connection_network_server)
		return;
	if (sent_valid && !memcmp(&sent, &chosen, sizeof(sent)))
		return;
	sent = chosen;
	sent_valid = 1;
	size = message_pack(bytes);
	distributed_send(bytes, _distributed_message_ae_variant, 1, size, _distributed_to_clients_reliably);
}

int ae_variant_ext_handles_message(unsigned short const *message, unsigned short size)
{
	struct distributed_message_header header;

	if (size < sizeof(header))
		return 0;
	memcpy(&header, message, sizeof(header));
	return header.type == _distributed_message_ae_variant;
}

/* (the host's alone, over its stream, whole) */
void ae_variant_ext_handle_message(long machine_index, unsigned short const *data, unsigned short size)
{
	struct ae_variant_ext_message message;

	if (machine_index != NONE || game_connection() != _game_connection_network_client ||
		network_connection_last_read_was_unreliable())
		return;
	/* (version 2's whole message, or version 1's: the first 48 bytes of the settings, the rest zero) */
	if (size == sizeof(struct ae_variant_ext_message_v1))
	{
		struct ae_variant_ext_message_v1 v1;

		memcpy(&v1, data, sizeof(v1));
		memset(&message, 0, sizeof(message));
		message.header = v1.header;
		message.version = v1.version;
		message.reserved = v1.reserved;
		memcpy(&message.ext, v1.ext, sizeof(v1.ext));
		if (message.version != AE_VARIANT_EXT_V1_VERSION)
			return;
	}
	else if (size == sizeof(message))
	{
		memcpy(&message, data, sizeof(message));
		if (message.version != AE_VARIANT_EXT_VERSION)
			return;
	}
	else
		return;
	if (GET_MESSAGE_TYPE(message.header.header) != 2 || message.header.type != _distributed_message_ae_variant ||
		message.header.count != 1)
		return;
	ae_variant_ext_sanitize(&message.ext);
	received = message.ext;
}
