/* The Tag Injector's profiles on the community server (tag_publish.h). */

#include "cseries.h"
#include "cseries/errors.h"
#include "interface/ui_widget.h"

#include "social.h"
#include "social_chat.h"
#include "tag_rebuild.h"
#include "tag_publish.h"
#include "tag_files_upload.h"
#include "profile_pictures.h"
#include "../src/community_net.h"
#include "../src/server_json.h"
#include "../src/port_tag_mp_profiles.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/* port/linux/src/port_tag_profiles.c's (port_tag_profiles.h) */
long port_tag_profiles_count(void);
char const *port_tag_profiles_name(long profile);
char const *port_tag_profiles_id(long profile);
char const *port_tag_profiles_owner(long profile);
char const *port_tag_profiles_owner_id(void);
long port_tag_profiles_find(char const *folder);
char const *port_tag_profiles_folder(long profile);
void port_tag_meta_random_digits(char *digits, int count);
long port_tag_profiles_revision(long profile);
char const *port_tag_profiles_origin(long profile);
int port_tag_profiles_unreliable(long profile);
int port_tag_profiles_downloaded(long profile);
int port_tag_profiles_author_count(long profile);
char const *port_tag_profiles_author(long profile, int author);
long port_tag_profiles_tag_count(long profile);
unsigned long port_tag_profiles_tag_group(long profile, long tag);
char const *port_tag_profiles_tag_name(long profile, long tag);
char const *port_tag_profiles_tag_map(long profile, long tag);
int port_tag_profiles_tag_enabled(long profile, long tag);
int port_tag_profiles_tag_is_stock(long profile, long tag);
char const *port_tag_profiles_tag_option(long profile, long tag, char const *key);
long port_tag_profiles_tag_edit_count(long profile, long tag);
char const *port_tag_profiles_tag_edit_key(long profile, long tag, long edit);
double port_tag_profiles_tag_edit_value(long profile, long tag, long edit);
int port_tag_profiles_tag_fingerprint(long profile, long tag, char *digits, unsigned long size);
char const *port_tag_profiles_tag_source(long profile, long tag, char const **map_file, char const **map_version);
char const *port_tag_profiles_tag_source_more(long profile, long tag, char const **map_hash, char const **workshop);
char const *port_tag_profiles_published(long profile, long *revision);
int port_tag_profiles_published_set(long profile, char const *visibility, long revision);
int port_tag_profiles_boosted(long profile);
int port_tag_profiles_boosted_set(long profile, int boosted);
long port_tag_profiles_update_revision(long profile);
int port_tag_profiles_revision_raise(long profile, long revision);
int port_tag_profiles_update_revision_set(long profile, long revision);
void platform_log(char const *format, ...);
unsigned long system_milliseconds(void);

/* ---------- constants */

enum
{
	/* a failed request tried again this long after */
	PUBLISH_RETRY_MILLISECONDS = 60000,
	PUBLISH_FAILED_KEPT = 8,
	/* the downloaded profiles' revisions asked for this often */
	UPDATE_CHECK_MILLISECONDS = 15 * 60 * 1000,
	/* the most a creator profile lists of each */
	PLAYER_ENTRIES = 12,
	PLAYER_CODE_SIZE = 24,
	PUBLISH_BOOSTS_QUEUED = 16,
	/* the most downloads waiting to be told */
	PUBLISH_DOWNLOADS_QUEUED = 16,
};

enum
{
	_ask_none,
	_ask_publish,
	_ask_withdraw,
	_ask_boost,
	_ask_revisions,
	_ask_player,
	_ask_downloaded,
	/* (the server's revision of the player's own, which refused an older one) */
	_ask_raise,
	/* (players' names by public id: owners and authors shown) */
	_ask_names,
	/* (a multiplayer or campaign profile's rules published, or taken down) */
	_ask_rules,
	_ask_rules_withdraw,
};

/* the multiplayer and campaign profiles' rules waiting to be sent or taken
down (by their share_id) */
enum
{
	PUBLISH_RULES_QUEUED = 16,
};

/* the names of players known by public id (a profile's owner and authors
are kept by it), asked of the server as they are shown */
enum
{
	PUBLISH_NAMES = 128,
	PUBLISH_NAMES_ASKED = 64,
	PUBLISH_NAME_SIZE = 48,
};

/* (the most profiles waiting to be sent at once: PUBLISH, UPDATE CHANGES) */
enum
{
	PUBLISH_PUSHES_QUEUED = 16,
};

/* the settings sent (port_tag_profiles.c's, but for "failed": this machine's) */
static char const *const setting_keys[] = { "faction", "type", "class", "custom_type", "hud", "name", "pickup",
	"pickup_text", "third_person" };

/* ---------- globals */

static struct
{
	int ticket;
	short asking;
	/* what is asked about: a profile's id, and its revision then */
	char id[40];
	long revision;
	char visibility[12];
	boolean boost_on;
	/* the ids lately not answered, each not asked about again for
	PUBLISH_RETRY_MILLISECONDS (one kept alone let two failing profiles take
	turns, each sent again every second) */
	struct
	{
		char id[40];
		unsigned long at;
	} failed[PUBLISH_FAILED_KEPT];
	/* the player's own the server refused as older (another install of
	theirs sent a newer revision): its revision asked for, this one's raised
	past it and sent again (the last sent is the one kept) */
	char raise_id[40];
	unsigned long revisions_at;
	boolean revisions_asked;
	/* the profiles to send, as the player asked (PUBLISH, UPDATE CHANGES,
	LISTING): a profile's changes are sent only then */
	char pushes[PUBLISH_PUSHES_QUEUED][40];
	short push_count;
	/* the boosts to send (an id, on or off) */
	struct
	{
		char id[40];
		boolean on;
	} boosts[PUBLISH_BOOSTS_QUEUED];
	short boost_count;
	/* the downloads to tell (an id, and how: "join" or "rebuild") */
	struct
	{
		char id[40];
		char via[8];
	} downloads[PUBLISH_DOWNLOADS_QUEUED];
	short download_count;
	char download_via[8];
	/* the player whose profiles are wanted, and those come */
	char player_wanted[PLAYER_CODE_SIZE];
	char player_had[PLAYER_CODE_SIZE];
	struct
	{
		char id[40];
		char name[64];
		char owner[PLAYER_CODE_SIZE];
		long revision;
		long downloads;
		/* its published pictures' hashes (profile_pictures.c) */
		char pictures[PROFILE_PICTURES_CHOSEN][PROFILE_PICTURE_HASH_SIZE];
		short picture_count;
	} entries[2][PLAYER_ENTRIES];
	short entry_counts[2];
	/* players' names by public id: each asked of the server once a run (a
	failed ask tried again a while later) */
	struct
	{
		char id[PLAYER_CODE_SIZE];
		char name[PUBLISH_NAME_SIZE];
		boolean asked;
	} names[PUBLISH_NAMES];
	short name_count;
	unsigned long names_failed_at;
	/* the rules to send (or take down), and the one asked about: whose, and
	the fingerprint of the text sent */
	struct
	{
		boolean campaign;
		boolean withdraw;
		char id[40];
	} rules[PUBLISH_RULES_QUEUED];
	short rules_count;
	boolean rules_campaign;
	char rules_sent[20];
	unsigned long rules_failed_at;
	/* the newest revisions said already, so each is said once */
	unsigned long said_hash;
	char answer[COMMUNITY_NET_ANSWER_MAXIMUM];
} publish;

/* ---------- private code */

/* (an id not answered: kept in its own place, else the oldest's) */
static void failed_note(
	char const *id)
{
	short index;
	short chosen = 0;

	for (index = 0; index < PUBLISH_FAILED_KEPT; index++)
	{
		if (!strcmp(publish.failed[index].id, id))
		{
			chosen = index;
			break;
		}
		if (publish.failed[index].at < publish.failed[chosen].at)
			chosen = index;
	}
	snprintf(publish.failed[chosen].id, sizeof(publish.failed[chosen].id), "%s", id);
	publish.failed[chosen].at = system_milliseconds() | 1;
}

static boolean failed_recently(
	char const *id,
	unsigned long now)
{
	short index;

	for (index = 0; index < PUBLISH_FAILED_KEPT; index++)
	{
		if (publish.failed[index].at && !strcmp(publish.failed[index].id, id))
			return now - publish.failed[index].at < PUBLISH_RETRY_MILLISECONDS;
	}
	return FALSE;
}

/* (asked for again by the player: sent at once) */
static void failed_forget(
	char const *id)
{
	short index;

	for (index = 0; index < PUBLISH_FAILED_KEPT; index++)
	{
		if (!strcmp(publish.failed[index].id, id))
			csmemset(&publish.failed[index], 0, sizeof(publish.failed[index]));
	}
}

static short push_find(
	char const *id)
{
	short index;

	for (index = 0; id[0] && index < publish.push_count; index++)
	{
		if (!strcmp(publish.pushes[index], id))
			return index;
	}
	return NONE;
}

static void push_remove(
	char const *id)
{
	short index = push_find(id);

	if (index == NONE)
		return;
	publish.push_count--;
	memmove(&publish.pushes[index], &publish.pushes[index + 1],
		(publish.push_count - index) * sizeof(publish.pushes[0]));
}

static boolean push_add(
	char const *id)
{
	if (!id[0])
		return FALSE;
	if (push_find(id) != NONE)
		return TRUE;
	if (publish.push_count == PUBLISH_PUSHES_QUEUED)
		return FALSE;
	snprintf(publish.pushes[publish.push_count++], sizeof(publish.pushes[0]), "%s", id);
	return TRUE;
}

static boolean publish_online(
	void)
{
	return social_enabled() && community_net_enabled();
}

static long profile_of_id(
	char const *id)
{
	long profile;

	for (profile = 0; id[0] && profile < port_tag_profiles_count(); profile++)
	{
		if (!strcmp(port_tag_profiles_id(profile), id))
			return profile;
	}
	return NONE;
}

static void group_text(
	unsigned long group,
	char text[5])
{
	short index;

	for (index = 0; index < 4; index++)
	{
		char character = (char)(group >> (24 - 8 * index));

		text[index] = character >= 0x20 && character < 0x7F ? character : '?';
	}
	text[4] = 0;
}

/* a profile's instructions, as POST /tag-profiles/:id takes them */
static boolean publish_body(
	long profile,
	char const *visibility,
	struct server_json *json)
{
	long tag;
	int author;

	server_json_begin(json);
	server_json_object_begin(json, NULL);
	server_json_string(json, "name", port_tag_profiles_name(profile));
	server_json_integer(json, "revision", port_tag_profiles_revision(profile));
	server_json_string(json, "visibility", visibility);
	server_json_boolean(json, "unreliable", port_tag_profiles_unreliable(profile));
	server_json_array_begin(json, "authors");
	for (author = 0; author < port_tag_profiles_author_count(profile); author++)
	{
		/* (public ids alone: an earlier build's friend codes left out) */
		if (port_tag_profiles_author(profile, author)[0] == 'p')
			server_json_string(json, NULL, port_tag_profiles_author(profile, author));
	}
	server_json_array_end(json);
	server_json_array_begin(json, "tags");
	for (tag = 0; tag < port_tag_profiles_tag_count(profile); tag++)
	{
		char group[5];
		char digits[40];
		char const *map_file = "";
		char const *map_version = "";
		char const *map_hash = "";
		char const *workshop = "";
		char const *source = port_tag_profiles_tag_source(profile, tag, &map_file, &map_version);
		short key;
		long edit;
		long edit_count = port_tag_profiles_tag_edit_count(profile, tag);

		port_tag_profiles_tag_source_more(profile, tag, &map_hash, &workshop);
		group_text(port_tag_profiles_tag_group(profile, tag), group);
		server_json_object_begin(json, NULL);
		server_json_string(json, "group", group);
		server_json_string(json, "path", port_tag_profiles_tag_name(profile, tag));
		server_json_string(json, "map", port_tag_profiles_tag_map(profile, tag));
		server_json_string(json, "source", port_tag_profiles_tag_is_stock(profile, tag) ? "stock" :
			source[0] ? source : "unknown");
		if (map_file[0])
			server_json_string(json, "mapFile", map_file);
		if (strlen(map_version) == 8)
			server_json_string(json, "mapVersion", map_version);
		if (strlen(map_hash) == 64)
			server_json_string(json, "mapHash", map_hash);
		if (workshop[0])
			server_json_string(json, "workshop", workshop);
		if (port_tag_profiles_tag_fingerprint(profile, tag, digits, sizeof(digits)) && strlen(digits) == 32)
			server_json_string(json, "fingerprint", digits);
		server_json_boolean(json, "enabled", port_tag_profiles_tag_enabled(profile, tag));
		server_json_object_begin(json, "settings");
		for (key = 0; key < (short)NUMBEROF(setting_keys); key++)
		{
			char const *value = port_tag_profiles_tag_option(profile, tag, setting_keys[key]);

			if (value && value[0])
				server_json_string(json, setting_keys[key], value);
		}
		server_json_object_end(json);
		if (edit_count)
		{
			server_json_object_begin(json, "edits");
			for (edit = 0; edit < edit_count; edit++)
				server_json_real(json, port_tag_profiles_tag_edit_key(profile, tag, edit),
					port_tag_profiles_tag_edit_value(profile, tag, edit));
			server_json_object_end(json);
		}
		server_json_object_end(json);
	}
	server_json_array_end(json);
	server_json_object_end(json);
	return !json->failed;
}

/* ---- a multiplayer or campaign profile's rules (port_tag_mp_profiles.c) */

static char const *rules_option(
	boolean campaign,
	long rules,
	char const *key)
{
	return campaign ? port_tag_campaign_profiles_option(rules, key) : port_tag_mp_profiles_option(rules, key);
}

static boolean rules_set(
	boolean campaign,
	long rules,
	char const *key,
	char const *value)
{
	return (campaign ? port_tag_campaign_profiles_set_option(rules, key, value) :
		port_tag_mp_profiles_set_option(rules, key, value)) != 0;
}

/* the text it is published with and its fingerprint (FNV-1a, 16 digits):
FALSE when it cannot be made */
static boolean rules_fingerprint(
	boolean campaign,
	long rules,
	char *digits,
	size_t size)
{
	char *text = port_tag_rules_text(campaign, rules);
	unsigned long long hash = 1469598103934665603ULL;
	char const *at;

	if (!text)
		return FALSE;
	for (at = text; *at; at++)
		hash = (hash ^ (unsigned char)*at) * 1099511628211ULL;
	port_tag_rules_text_free(text);
	snprintf(digits, size, "%016llx", hash);
	return TRUE;
}

/* its tag profile, here (NONE: none), and the id it is published by ("":
it cannot be published: an OLD FORMAT one, or another's not downloaded) */
static long rules_base(
	boolean campaign,
	long rules,
	char const **id)
{
	long base = port_tag_profiles_find(rules_option(campaign, rules, "profile"));

	*id = "";
	if (base == NONE)
		return NONE;
	if (tag_publish_allowed(base) || (port_tag_profiles_downloaded(base) &&
		!strcmp(port_tag_profiles_origin(base), "downloaded")))
		*id = port_tag_profiles_id(base);
	return base;
}

static short rules_queued(
	char const *id)
{
	short index;

	for (index = 0; id && id[0] && index < publish.rules_count; index++)
	{
		if (!strcmp(publish.rules[index].id, id))
			return index;
	}
	return NONE;
}

static void rules_dequeue(
	void)
{
	publish.rules_count--;
	memmove(&publish.rules[0], &publish.rules[1], publish.rules_count * sizeof(publish.rules[0]));
}

/* the first rules of the queue sent (TRUE: asked, or let go); FALSE while
they wait for their tag profile to be published first */
static boolean rules_next(
	void)
{
	struct server_json json;
	char path[96];
	char const *base_id;
	boolean campaign = publish.rules[0].campaign;
	long rules = port_tag_rules_find(campaign, "share_id", publish.rules[0].id);
	long base;
	char *text;

	snprintf(publish.id, sizeof(publish.id), "%s", publish.rules[0].id);
	publish.rules_campaign = campaign;
	if (publish.rules[0].withdraw)
	{
		snprintf(path, sizeof(path), "/tag-rules/%s/withdraw", publish.rules[0].id);
		publish.ticket = social_send(path, "{}");
		if (publish.ticket)
		{
			publish.asking = _ask_rules_withdraw;
			rules_dequeue();
		}
		return TRUE;
	}
	base = rules == NONE ? NONE : rules_base(campaign, rules, &base_id);
	if (base == NONE || !base_id[0])
	{
		rules_dequeue();
		return TRUE;
	}
	/* (the player's own tag profile published first: PUBLISH asked it) */
	if (tag_publish_allowed(base) && (!tag_publish_published(base) || tag_publish_sending(base)))
	{
		if (tag_publish_sending(base))
			return FALSE;
		social_chat_notice_text("Its tag profile isn't published: the rules weren't sent.");
		rules_dequeue();
		return TRUE;
	}
	text = port_tag_rules_text(campaign, rules);
	if (!text || !rules_fingerprint(campaign, rules, publish.rules_sent, sizeof(publish.rules_sent)))
	{
		if (text)
			port_tag_rules_text_free(text);
		rules_dequeue();
		return TRUE;
	}
	server_json_begin(&json);
	server_json_object_begin(&json, NULL);
	server_json_string(&json, "profile", base_id);
	server_json_string(&json, "kind", campaign ? "campaign" : "multiplayer");
	server_json_string(&json, "name", campaign ? port_tag_campaign_profiles_name(rules) : port_tag_mp_profiles_name(rules));
	server_json_string(&json, "text", text);
	server_json_object_end(&json);
	port_tag_rules_text_free(text);
	snprintf(path, sizeof(path), "/tag-rules/%s", publish.rules[0].id);
	publish.ticket = json.failed ? 0 : social_send(path, server_json_text(&json));
	server_json_free(&json);
	if (publish.ticket)
	{
		publish.asking = _ask_rules;
		rules_dequeue();
	}
	return TRUE;
}

/* (an ask of names failed) those not named asked again a while later */
static void names_asked_again(
	unsigned long now)
{
	short index;

	for (index = 0; index < publish.name_count; index++)
	{
		if (!publish.names[index].name[0])
			publish.names[index].asked = FALSE;
	}
	publish.names_failed_at = now | 1;
}

/* the next thing to tell the server, if any: a publish or withdraw, a
boost, the downloaded profiles' revisions */
static void publish_next(
	unsigned long now)
{
	char path[128];
	long profile;
	struct server_json json;

	/* (the server's revision of one refused as older) */
	if (publish.raise_id[0])
	{
		server_json_begin(&json);
		server_json_object_begin(&json, NULL);
		server_json_array_begin(&json, "ids");
		server_json_string(&json, NULL, publish.raise_id);
		server_json_array_end(&json);
		server_json_object_end(&json);
		publish.ticket = social_send("/tag-profiles/revisions", server_json_text(&json));
		server_json_free(&json);
		if (!publish.ticket)
			return;
		publish.asking = _ask_raise;
		snprintf(publish.id, sizeof(publish.id), "%s", publish.raise_id);
		publish.raise_id[0] = 0;
		return;
	}
	/* (a profile published whose revision the server has not; or withdrawn) */
	for (profile = 0; profile < port_tag_profiles_count(); profile++)
	{
		long sent = 0;
		char const *visibility = port_tag_profiles_published(profile, &sent);
		char const *id = port_tag_profiles_id(profile);

		if (!id[0] || port_tag_profiles_downloaded(profile))
			continue;
		/* (being made again from its maps: not sent while its tags come) */
		if (!strcmp(tag_rebuild_id(), id) && (tag_rebuild_state() == _tag_rebuild_downloading ||
			tag_rebuild_state() == _tag_rebuild_extracting))
			continue;
		if (failed_recently(id, now))
			continue;
		/* (sent only as the player asked: PUBLISH, UPDATE CHANGES) */
		if (visibility[0] && sent != port_tag_profiles_revision(profile) && tag_publish_allowed(profile) &&
			push_find(id) != NONE)
		{
			if (!publish_body(profile, visibility, &json))
			{
				server_json_free(&json);
				continue;
			}
			snprintf(path, sizeof(path), "/tag-profiles/%s", id);
			publish.ticket = social_send(path, server_json_text(&json));
			server_json_free(&json);
			if (!publish.ticket)
				return;
			publish.asking = _ask_publish;
			snprintf(publish.id, sizeof(publish.id), "%s", id);
			snprintf(publish.visibility, sizeof(publish.visibility), "%s", visibility);
			publish.revision = port_tag_profiles_revision(profile);
			return;
		}
		if (!visibility[0] && sent > 0)
		{
			snprintf(path, sizeof(path), "/tag-profiles/%s/withdraw", id);
			publish.ticket = social_send(path, "{}");
			if (!publish.ticket)
				return;
			publish.asking = _ask_withdraw;
			snprintf(publish.id, sizeof(publish.id), "%s", id);
			return;
		}
	}
	/* (a multiplayer or campaign profile's rules, once its tag profile is
	published) */
	if (publish.rules_count && (!publish.rules_failed_at || now - publish.rules_failed_at >= PUBLISH_RETRY_MILLISECONDS) &&
		rules_next())
		return;
	/* (a boost turned on or off) */
	if (publish.boost_count)
	{
		snprintf(path, sizeof(path), "/tag-profiles/%s/boost", publish.boosts[0].id);
		publish.ticket = social_send(path, publish.boosts[0].on ? "{\"on\":true}" : "{\"on\":false}");
		if (!publish.ticket)
			return;
		publish.asking = _ask_boost;
		snprintf(publish.id, sizeof(publish.id), "%s", publish.boosts[0].id);
		publish.boost_on = publish.boosts[0].on;
		publish.boost_count--;
		memmove(&publish.boosts[0], &publish.boosts[1], publish.boost_count * sizeof(publish.boosts[0]));
		return;
	}
	/* (a download of another's profile told, to be counted on it) */
	if (publish.download_count && !failed_recently(publish.downloads[0].id, now))
	{
		char body[32];

		snprintf(path, sizeof(path), "/tag-profiles/%s/downloaded", publish.downloads[0].id);
		snprintf(body, sizeof(body), "{\"via\":\"%s\"}", publish.downloads[0].via);
		publish.ticket = social_send(path, body);
		if (!publish.ticket)
			return;
		publish.asking = _ask_downloaded;
		snprintf(publish.id, sizeof(publish.id), "%s", publish.downloads[0].id);
		snprintf(publish.download_via, sizeof(publish.download_via), "%s", publish.downloads[0].via);
		publish.download_count--;
		memmove(&publish.downloads[0], &publish.downloads[1], publish.download_count * sizeof(publish.downloads[0]));
		return;
	}
	/* (the names of players shown by public id) */
	if (!publish.names_failed_at || now - publish.names_failed_at >= PUBLISH_RETRY_MILLISECONDS)
	{
		short count = 0;
		short index;

		server_json_begin(&json);
		server_json_object_begin(&json, NULL);
		server_json_array_begin(&json, "ids");
		for (index = 0; index < publish.name_count && count < PUBLISH_NAMES_ASKED; index++)
		{
			if (publish.names[index].asked)
				continue;
			server_json_string(&json, NULL, publish.names[index].id);
			publish.names[index].asked = TRUE;
			count++;
		}
		server_json_array_end(&json);
		server_json_object_end(&json);
		if (count)
		{
			publish.ticket = social_send("/tag-profiles/names", server_json_text(&json));
			if (publish.ticket)
				publish.asking = _ask_names;
			else
				names_asked_again(now);
		}
		server_json_free(&json);
		if (count)
			return;
	}
	/* (a player's profiles, for their creator profile) */
	if (publish.player_wanted[0] && strcmp(publish.player_wanted, publish.player_had))
	{
		snprintf(path, sizeof(path), "/players/%s/tag-profiles", publish.player_wanted);
		publish.ticket = social_send(path, NULL);
		if (publish.ticket)
		{
			publish.asking = _ask_player;
			snprintf(publish.id, sizeof(publish.id), "%s", publish.player_wanted);
		}
		return;
	}
	/* (the downloaded profiles' newer revisions, at the main menu) */
	if (main_menu_is_active() && (!publish.revisions_asked || now - publish.revisions_at >= UPDATE_CHECK_MILLISECONDS))
	{
		short count = 0;

		publish.revisions_asked = TRUE;
		publish.revisions_at = now;
		server_json_begin(&json);
		server_json_object_begin(&json, NULL);
		server_json_array_begin(&json, "ids");
		for (profile = 0; profile < port_tag_profiles_count() && count < 128; profile++)
		{
			if (!strcmp(port_tag_profiles_origin(profile), "downloaded"))
			{
				server_json_string(&json, NULL, port_tag_profiles_id(profile));
				count++;
			}
		}
		server_json_array_end(&json);
		server_json_object_end(&json);
		if (count)
		{
			publish.ticket = social_send("/tag-profiles/revisions", server_json_text(&json));
			if (publish.ticket)
				publish.asking = _ask_revisions;
		}
		server_json_free(&json);
	}
}

/* an answer's document and its data's token (-1 for none) */
static int answer_data(
	struct server_json_document *document)
{
	if (!server_json_parse(document, publish.answer, (int)strlen(publish.answer), 12))
		return -1;
	return server_json_member(document, 0, "data");
}

static void publish_answered(
	int result,
	int status)
{
	long profile = profile_of_id(publish.id);
	boolean answered = result == _community_net_answered && status == 200;
	struct server_json_document document;
	int data;

	switch (publish.asking)
	{
	case _ask_publish:
		if (answered && profile != NONE)
		{
			port_tag_profiles_published_set(profile, publish.visibility, publish.revision);
			push_remove(publish.id);
			platform_log("tag publish: %s published (%s, revision %ld)", port_tag_profiles_name(profile),
				publish.visibility, publish.revision);
		}
		else if (result == _community_net_answered && status == 409 && strstr(publish.answer, "older_revision") &&
			profile != NONE)
		{
			platform_log("tag publish: the server has a newer revision of %s than %ld: raised past it and sent again",
				port_tag_profiles_name(profile), publish.revision);
			snprintf(publish.raise_id, sizeof(publish.raise_id), "%s", publish.id);
		}
		else if (result == _community_net_answered && (status == 403 || status == 422) && profile != NONE)
		{
			/* (another's id, or what the server does not take: not sent again) */
			platform_log("tag publish: %s was not taken (%d): %.200s", port_tag_profiles_name(profile), status,
				publish.answer);
			port_tag_profiles_published_set(profile, "", 0);
			push_remove(publish.id);
		}
		else
		{
			failed_note(publish.id);
		}
		break;
	case _ask_withdraw:
		if (profile != NONE && (answered || (result == _community_net_answered && status == 404)))
			port_tag_profiles_published_set(profile, "", 0);
		else
		{
			failed_note(publish.id);
		}
		break;
	case _ask_boost:
		if (!answered && result != _community_net_answered && publish.boost_count < PUBLISH_BOOSTS_QUEUED)
		{
			/* (tried again later: the server did not answer) */
			snprintf(publish.boosts[publish.boost_count].id, sizeof(publish.boosts[0].id), "%s", publish.id);
			publish.boosts[publish.boost_count++].on = publish.boost_on;
		}
		break;
	case _ask_rules:
	case _ask_rules_withdraw:
	{
		long rules = port_tag_rules_find(publish.rules_campaign, "share_id", publish.id);

		data = answered ? answer_data(&document) : -1;
		if (answered && rules != NONE && publish.asking == _ask_rules)
		{
			double revision = 0;
			char digits[24];
			int sent = data >= 0 ? server_json_member(&document, data, "rules") : -1;

			if (sent >= 0)
				server_json_get_number(&document, server_json_member(&document, sent, "revision"), &revision);
			snprintf(digits, sizeof(digits), "%ld", (long)revision);
			rules_set(publish.rules_campaign, rules, "share_revision", digits);
			rules_set(publish.rules_campaign, rules, "share_sent", publish.rules_sent);
			error(_error_silent, "tag publish: rules %s sent (revision %ld)", publish.id, (long)revision);
		}
		else if (answered && rules != NONE)
		{
			rules_set(publish.rules_campaign, rules, "share_sent", "");
			rules_set(publish.rules_campaign, rules, "share_revision", "");
			error(_error_silent, "tag publish: rules %s taken down", publish.id);
		}
		else if (result == _community_net_answered && status == 404 && publish.asking == _ask_rules_withdraw)
		{
			/* (not the server's any more: taken down already) */
			if (rules != NONE)
				rules_set(publish.rules_campaign, rules, "share_sent", "");
		}
		else if (result == _community_net_answered && status >= 400 && status < 500)
		{
			char text[160];

			snprintf(text, sizeof(text), "The community server refused the rules (%d): they weren't published.", status);
			social_chat_notice_text(text);
			error(_error_silent, "tag publish: rules %s refused (%d)", publish.id, status);
		}
		else
		{
			/* (sent again a while later) */
			if (publish.rules_count < PUBLISH_RULES_QUEUED && rules_queued(publish.id) == NONE)
			{
				memmove(&publish.rules[1], &publish.rules[0], publish.rules_count * sizeof(publish.rules[0]));
				publish.rules[0].campaign = publish.rules_campaign;
				publish.rules[0].withdraw = publish.asking == _ask_rules_withdraw;
				snprintf(publish.rules[0].id, sizeof(publish.rules[0].id), "%s", publish.id);
				publish.rules_count++;
			}
			publish.rules_failed_at = system_milliseconds() | 1;
		}
		if (data >= -1 && answered)
			server_json_document_free(&document);
		break;
	}
	case _ask_names:
		data = answered ? answer_data(&document) : -1;
		if (data >= 0)
		{
			int list = server_json_member(&document, data, "names");
			short index;

			for (index = 0; list >= 0 && index < publish.name_count; index++)
			{
				char name[PUBLISH_NAME_SIZE] = "";

				if (server_json_get_string(&document, server_json_member(&document, list, publish.names[index].id), name,
					sizeof(name)) && name[0])
					snprintf(publish.names[index].name, sizeof(publish.names[index].name), "%s", name);
			}
		}
		else if (result != _community_net_answered || status >= 500)
			names_asked_again(system_milliseconds());
		if (data >= -1 && answered)
			server_json_document_free(&document);
		break;
	case _ask_downloaded:
		if (!answered && result != _community_net_answered)
		{
			/* (told again a while later: the server did not answer) */
			tag_publish_downloaded(publish.id, publish.download_via);
			failed_note(publish.id);
		}
		/* (the creator profile shown asked for again: its count changed) */
		else if (answered && publish.player_had[0])
			publish.player_had[0] = 0;
		break;
	case _ask_raise:
	{
		boolean raised = FALSE;

		data = answered ? answer_data(&document) : -1;
		if (data >= 0 && profile != NONE)
		{
			int entry = server_json_member(&document, server_json_member(&document, data, "revisions"), publish.id);
			double revision = 0;

			raised = entry >= 0 && server_json_get_number(&document, server_json_member(&document, entry, "revision"),
				&revision) && port_tag_profiles_revision_raise(profile, (long)revision + 1);
			if (raised)
				platform_log("tag publish: %s is revision %ld now", port_tag_profiles_name(profile), (long)revision + 1);
		}
		/* (not raised: not sent again for a while, nor asked again at once) */
		if (!raised)
		{
			failed_note(publish.id);
		}
		if (data >= 0)
			server_json_document_free(&document);
		break;
	}
	case _ask_revisions:
		data = answered ? answer_data(&document) : -1;
		if (data >= 0)
		{
			int revisions = server_json_member(&document, data, "revisions");
			short newer = 0;
			unsigned long said = 2166136261UL;

			for (profile = 0; revisions >= 0 && profile < port_tag_profiles_count(); profile++)
			{
				int entry = strcmp(port_tag_profiles_origin(profile), "downloaded") ? -1 :
					server_json_member(&document, revisions, port_tag_profiles_id(profile));
				double revision = 0;

				if (entry < 0 || !server_json_get_number(&document, server_json_member(&document, entry, "revision"),
					&revision))
					continue;
				port_tag_profiles_update_revision_set(profile, (long)revision);
				if ((long)revision > port_tag_profiles_revision(profile))
				{
					char const *id = port_tag_profiles_id(profile);

					newer++;
					for (; *id; id++)
						said = (said ^ (unsigned char)*id) * 16777619UL;
					said = (said ^ (unsigned long)revision) * 16777619UL;
				}
			}
			/* (said once for each set of newer revisions) */
			if (newer && said != publish.said_hash)
			{
				char text[160];

				publish.said_hash = said;
				/* (FORGE, TAG INJECTOR and DOWNLOADED PROFILES shown yellow lead
				to it: menu_functions.c's tags_updates_waiting) */
				snprintf(text, sizeof(text), "%d downloaded tag profile%s %s an update", newer, newer == 1 ? "" : "s",
					newer == 1 ? "has" : "have");
				social_chat_notice_text(text);
			}
		}
		if (data >= -1 && answered)
			server_json_document_free(&document);
		break;
	case _ask_player:
		data = answered ? answer_data(&document) : -1;
		publish.entry_counts[0] = 0;
		publish.entry_counts[1] = 0;
		if (data >= 0)
		{
			short kind;

			for (kind = 0; kind < 2; kind++)
			{
				int list = server_json_member(&document, data, kind ? "boosted" : "made");
				short index;

				for (index = 0; list >= 0 && index < PLAYER_ENTRIES; index++)
				{
					int entry = server_json_element(&document, list, index);
					double revision = 0;

					if (entry < 0)
						break;
					server_json_get_string(&document, server_json_member(&document, entry, "id"),
						publish.entries[kind][index].id, sizeof(publish.entries[kind][index].id));
					server_json_get_string(&document, server_json_member(&document, entry, "name"),
						publish.entries[kind][index].name, sizeof(publish.entries[kind][index].name));
					/* (its owner by name, else by public id) */
					{
						char owner_id[PLAYER_CODE_SIZE] = "";
						char owner_name[PUBLISH_NAME_SIZE] = "";

						server_json_get_string(&document, server_json_member(&document, entry, "owner"), owner_id,
							sizeof(owner_id));
						server_json_get_string(&document, server_json_member(&document, entry, "ownerName"), owner_name,
							sizeof(owner_name));
						tag_publish_name_learn(owner_id, owner_name);
						snprintf(publish.entries[kind][index].owner, sizeof(publish.entries[kind][index].owner), "%s",
							owner_name[0] ? owner_name : owner_id);
					}
					server_json_get_number(&document, server_json_member(&document, entry, "revision"), &revision);
					publish.entries[kind][index].revision = (long)revision;
					revision = 0;
					server_json_get_number(&document, server_json_member(&document, entry, "downloads"), &revision);
					publish.entries[kind][index].downloads = (long)revision;
					/* (its pictures, as the server has them) */
					{
						int pictures = server_json_member(&document, entry, "pictures");
						short picture;

						publish.entries[kind][index].picture_count = 0;
						for (picture = 0; pictures >= 0 && picture < PROFILE_PICTURES_CHOSEN; picture++)
						{
							int element = server_json_element(&document, pictures, picture);
							char hash[PROFILE_PICTURE_HASH_SIZE + 8];

							if (element < 0)
								break;
							if (server_json_get_string(&document, element, hash, sizeof(hash)) &&
								strlen(hash) == PROFILE_PICTURE_HASH_LENGTH)
							{
								snprintf(publish.entries[kind][index].pictures[publish.entries[kind][index].picture_count++],
									PROFILE_PICTURE_HASH_SIZE, "%s", hash);
							}
						}
					}
					publish.entry_counts[kind]++;
				}
			}
		}
		if (answered)
			server_json_document_free(&document);
		/* (had, whatever came: asked again when another is wanted) */
		snprintf(publish.player_had, sizeof(publish.player_had), "%s", publish.id);
		break;
	}
}

/* ---------- public code */

void tag_publish_tick(
	void)
{
	unsigned long now = system_milliseconds();

	/* (UPLOAD FILES' parts: tag_files_upload.c) */
	tag_files_upload_tick();

	if (!publish_online())
		return;
	/* (the profiles' pictures, sent and downloaded: profile_pictures.c) */
	profile_pictures_tick();
	if (publish.ticket)
	{
		int status = 0;
		int result = community_net_poll(publish.ticket, &status, publish.answer, sizeof(publish.answer));

		if (result == _community_net_waiting)
			return;
		publish.ticket = 0;
		publish_answered(result, status);
		publish.asking = _ask_none;
		return;
	}
	publish_next(now);
}

boolean tag_publish_allowed(
	long profile)
{
	char const *origin = port_tag_profiles_origin(profile);

	return profile != NONE && port_tag_profiles_id(profile)[0] && !port_tag_profiles_unreliable(profile) &&
		(!strcmp(origin, "local") || !strcmp(origin, "copy"));
}

boolean tag_publish_published(
	long profile)
{
	char const *visibility = port_tag_profiles_published(profile, NULL);

	return tag_publish_allowed(profile) && visibility && visibility[0];
}

boolean tag_publish_unlisted(
	long profile)
{
	char const *visibility = port_tag_profiles_published(profile, NULL);

	/* (an earlier build's PRIVATE: unlisted, the nearest) */
	return visibility && visibility[0] && strcmp(visibility, "public");
}

boolean tag_publish_changes(
	long profile)
{
	long sent = 0;

	if (!tag_publish_published(profile))
		return FALSE;
	port_tag_profiles_published(profile, &sent);
	return sent != port_tag_profiles_revision(profile) && push_find(port_tag_profiles_id(profile)) == NONE;
}

boolean tag_publish_sending(
	long profile)
{
	long sent = 0;
	char const *visibility = port_tag_profiles_published(profile, &sent);

	if (profile == NONE || !visibility)
		return FALSE;
	return push_find(port_tag_profiles_id(profile)) != NONE || (!visibility[0] && sent > 0);
}

boolean tag_publish_send(
	long profile,
	boolean unlisted)
{
	long sent = 0;
	char const *visibility;
	char const *wanted = unlisted ? "unlisted" : "public";

	if (!tag_publish_allowed(profile))
		return FALSE;
	visibility = port_tag_profiles_published(profile, &sent);
	/* (a new listing: sent again, this revision too) */
	if (!visibility || strcmp(visibility, wanted))
		sent = 0;
	if (!port_tag_profiles_published_set(profile, wanted, sent))
		return FALSE;
	/* (already the server's: nothing to send) */
	if (sent == port_tag_profiles_revision(profile))
		return TRUE;
	failed_forget(port_tag_profiles_id(profile));
	return push_add(port_tag_profiles_id(profile));
}

boolean tag_publish_withdraw(
	long profile)
{
	long sent = 0;

	if (!tag_publish_published(profile))
		return FALSE;
	port_tag_profiles_published(profile, &sent);
	push_remove(port_tag_profiles_id(profile));
	failed_forget(port_tag_profiles_id(profile));
	/* (the server's withdrawn once told: tag_publish_tick) */
	return port_tag_profiles_published_set(profile, "", sent) != 0;
}

void tag_publish_boost_text(
	long profile,
	char *text,
	short size)
{
	if (!port_tag_profiles_downloaded(profile) || strcmp(port_tag_profiles_origin(profile), "downloaded"))
		snprintf(text, size, "-");
	else
		snprintf(text, size, "%s", port_tag_profiles_boosted(profile) ? "ON" : "OFF");
}

boolean tag_publish_boost_toggle(
	long profile)
{
	boolean on;

	if (strcmp(port_tag_profiles_origin(profile), "downloaded") || publish.boost_count >= PUBLISH_BOOSTS_QUEUED)
		return FALSE;
	on = !port_tag_profiles_boosted(profile);
	if (!port_tag_profiles_boosted_set(profile, on))
		return FALSE;
	snprintf(publish.boosts[publish.boost_count].id, sizeof(publish.boosts[0].id), "%s", port_tag_profiles_id(profile));
	publish.boosts[publish.boost_count++].on = on;
	return TRUE;
}

void tag_publish_player_want(
	char const *code)
{
	if (code && strcmp(code, publish.player_wanted))
	{
		snprintf(publish.player_wanted, sizeof(publish.player_wanted), "%s", code);
		publish.entry_counts[0] = 0;
		publish.entry_counts[1] = 0;
		publish.player_had[0] = 0;
	}
}

boolean tag_publish_player_had(
	char const *code)
{
	return code && code[0] && !strcmp(code, publish.player_had);
}

short tag_publish_player_count(
	boolean boosted)
{
	return publish.entry_counts[boosted ? 1 : 0];
}

boolean tag_publish_player_entry(
	boolean boosted,
	short index,
	char const **name,
	char const **owner,
	long *revision)
{
	short kind = boosted ? 1 : 0;

	if (index < 0 || index >= publish.entry_counts[kind])
		return FALSE;
	*name = publish.entries[kind][index].name;
	*owner = publish.entries[kind][index].owner;
	*revision = publish.entries[kind][index].revision;
	return TRUE;
}

char const *tag_publish_player_entry_id(
	boolean boosted,
	short index)
{
	short kind = boosted ? 1 : 0;

	return index >= 0 && index < publish.entry_counts[kind] ? publish.entries[kind][index].id : "";
}

void tag_publish_player_refresh(
	void)
{
	publish.player_had[0] = 0;
}

long tag_publish_player_entry_downloads(
	boolean boosted,
	short index)
{
	short kind = boosted ? 1 : 0;

	return index >= 0 && index < publish.entry_counts[kind] ? publish.entries[kind][index].downloads : 0;
}

short tag_publish_player_entry_pictures(
	boolean boosted,
	short index,
	char const **hashes)
{
	short kind = boosted ? 1 : 0;
	short picture;

	if (index < 0 || index >= publish.entry_counts[kind])
		return 0;
	for (picture = 0; picture < publish.entries[kind][index].picture_count; picture++)
		hashes[picture] = publish.entries[kind][index].pictures[picture];
	return publish.entries[kind][index].picture_count;
}

void tag_publish_downloaded(
	char const *id,
	char const *via)
{
	short index;

	if (!id || strlen(id) != 32 || !via)
		return;
	for (index = 0; index < publish.download_count; index++)
	{
		if (!strcmp(publish.downloads[index].id, id))
			return;
	}
	if (publish.download_count == PUBLISH_DOWNLOADS_QUEUED)
		return;
	snprintf(publish.downloads[publish.download_count].id, sizeof(publish.downloads[0].id), "%s", id);
	snprintf(publish.downloads[publish.download_count].via, sizeof(publish.downloads[0].via), "%s", via);
	publish.download_count++;
}

/* ---------- players' names by public id */

static short name_find(
	char const *id)
{
	short index;

	for (index = 0; index < publish.name_count; index++)
	{
		if (!strcmp(publish.names[index].id, id))
			return index;
	}
	return NONE;
}

/* (a public id: "p" and eleven digits or lowercase letters) */
static boolean name_id_valid(
	char const *id)
{
	short index;

	if (!id || id[0] != 'p' || strlen(id) != 12)
		return FALSE;
	for (index = 1; index < 12; index++)
	{
		if (!(id[index] >= '0' && id[index] <= '9') && !(id[index] >= 'a' && id[index] <= 'z'))
			return FALSE;
	}
	return TRUE;
}

static short name_add(
	char const *id)
{
	short index = name_find(id);

	if (index != NONE)
		return index;
	/* (full: the oldest let go) */
	if (publish.name_count == PUBLISH_NAMES)
	{
		publish.name_count--;
		memmove(&publish.names[0], &publish.names[1], publish.name_count * sizeof(publish.names[0]));
	}
	index = publish.name_count++;
	csmemset(&publish.names[index], 0, sizeof(publish.names[index]));
	snprintf(publish.names[index].id, sizeof(publish.names[index].id), "%s", id);
	return index;
}

void tag_publish_name_learn(
	char const *id,
	char const *name)
{
	short index;

	if (!name_id_valid(id) || !name || !name[0])
		return;
	index = name_add(id);
	snprintf(publish.names[index].name, sizeof(publish.names[index].name), "%s", name);
	publish.names[index].asked = TRUE;
}

char const *tag_publish_name_of(
	char const *id)
{
	static char own[PUBLISH_NAME_SIZE];
	short index;

	if (!id || !id[0])
		return "";
	/* (the player's own: their name as the chat shows it) */
	if (port_tag_profiles_owner_id()[0] && !strcmp(id, port_tag_profiles_owner_id()))
	{
		social_account_name(own, sizeof(own));
		if (own[0])
			return own;
	}
	if (!name_id_valid(id))
		return id;
	index = name_add(id);
	return publish.names[index].name[0] ? publish.names[index].name : id;
}

/* ---------- a multiplayer or campaign profile's rules */

short tag_publish_rules_state(
	boolean campaign,
	long rules)
{
	static struct
	{
		boolean campaign;
		long rules;
		unsigned long scans;
		char fingerprint[20];
		boolean made;
	} cached;
	char const *base_id;
	long base;
	char const *id;
	unsigned long scans = campaign ? port_tag_campaign_profiles_scans() : port_tag_mp_profiles_scans();

	if (rules == NONE || (rules >= (campaign ? port_tag_campaign_profiles_count() : port_tag_mp_profiles_count())))
		return _tag_publish_rules_none;
	base = rules_base(campaign, rules, &base_id);
	if (base == NONE || !base_id[0])
		return _tag_publish_rules_none;
	id = rules_option(campaign, rules, "share_id");
	if (rules_queued(id) != NONE || (publish.ticket && (publish.asking == _ask_rules ||
		publish.asking == _ask_rules_withdraw) && !strcmp(publish.id, id)))
		return _tag_publish_rules_sending;
	if (!id[0] || !rules_option(campaign, rules, "share_sent")[0] ||
		(tag_publish_allowed(base) && !tag_publish_published(base)))
		return _tag_publish_rules_unpublished;
	/* (its fingerprint made again only when a profile was written) */
	if (!cached.made || cached.campaign != campaign || cached.rules != rules || cached.scans != scans)
	{
		cached.made = rules_fingerprint(campaign, rules, cached.fingerprint, sizeof(cached.fingerprint));
		cached.campaign = campaign;
		cached.rules = rules;
		cached.scans = scans;
	}
	return cached.made && strcmp(cached.fingerprint, rules_option(campaign, rules, "share_sent")) ?
		_tag_publish_rules_changed : _tag_publish_rules_published;
}

boolean tag_publish_rules_send(
	boolean campaign,
	long rules,
	char *why,
	short size)
{
	char const *base_id;
	long base;
	char id[40];
	short queued;

	why[0] = 0;
	base = rules == NONE ? NONE : rules_base(campaign, rules, &base_id);
	if (base == NONE)
	{
		snprintf(why, size, "Its tag profile isn't there: choose one first.");
		return FALSE;
	}
	if (!base_id[0])
	{
		snprintf(why, size, "Its tag profile can't be published (an OLD FORMAT copy): choose another.");
		return FALSE;
	}
	if (!publish_online())
	{
		snprintf(why, size, "Not signed in to the community server.");
		return FALSE;
	}
	/* (its own id, made once) */
	snprintf(id, sizeof(id), "%s", rules_option(campaign, rules, "share_id"));
	if (strlen(id) != 32)
	{
		port_tag_meta_random_digits(id, 16);
		id[32] = 0;
		if (!rules_set(campaign, rules, "share_id", id))
		{
			snprintf(why, size, "Its file can't be written (the log says why).");
			return FALSE;
		}
	}
	/* (the player's tag profile published first, as it is listed or public) */
	if (tag_publish_allowed(base) && !tag_publish_published(base) && !tag_publish_send(base, FALSE))
	{
		snprintf(why, size, "Its tag profile can't be published (the log says why).");
		return FALSE;
	}
	queued = rules_queued(id);
	if (queued == NONE)
	{
		if (publish.rules_count == PUBLISH_RULES_QUEUED)
		{
			snprintf(why, size, "Too much is waiting to be sent: try again in a moment.");
			return FALSE;
		}
		queued = publish.rules_count++;
	}
	publish.rules[queued].campaign = campaign;
	publish.rules[queued].withdraw = FALSE;
	snprintf(publish.rules[queued].id, sizeof(publish.rules[queued].id), "%s", id);
	publish.rules_failed_at = 0;
	return TRUE;
}

boolean tag_publish_rules_withdraw(
	boolean campaign,
	long rules)
{
	char const *id = rules == NONE ? "" : rules_option(campaign, rules, "share_id");
	short queued = rules_queued(id);

	if (strlen(id) != 32)
		return FALSE;
	if (queued == NONE)
	{
		if (publish.rules_count == PUBLISH_RULES_QUEUED)
			return FALSE;
		queued = publish.rules_count++;
	}
	publish.rules[queued].campaign = campaign;
	publish.rules[queued].withdraw = TRUE;
	snprintf(publish.rules[queued].id, sizeof(publish.rules[queued].id), "%s", id);
	publish.rules_failed_at = 0;
	return TRUE;
}

void tag_publish_rules_mark_sent(
	boolean campaign,
	long rules)
{
	char digits[20];

	if (rules != NONE && rules_fingerprint(campaign, rules, digits, sizeof(digits)))
		rules_set(campaign, rules, "share_sent", digits);
}
