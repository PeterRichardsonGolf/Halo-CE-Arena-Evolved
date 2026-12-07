/* tag_files_upload.c

UPLOAD FILES (tag_files_upload.h): a published profile's folder sent to the
community server as a network game's share has it (port_tag_profiles_
upload_files: its tags' .tagref files, the pack they share and its index, as
they are on disk, and a profile.toml of them), so the server holds what the
owner's tag_injector folder holds, and a player downloads it whole.

	listing    the files named, each hashed a few megabytes a frame
	asking     POST /tag-profiles/<id>/files: the server answers those it
	           has not got (a changed one: its hash differs), and how much
	           of each it has (a part sent before goes on from there)
	sending    each in parts of TAG_FILES_PART_BYTES, deflated then base64
	           (the platforms' HTTPS layers send text alone), up to
	           TAG_FILES_LANES files at once, each its parts in order (POST
	           /tag-profiles/<id>/files/<name>?offset=&z=1); a part the
	           server is not at says where it is (409, error.have)

Cancelled (the popup's B: tag_files_upload_cancel), what was sent stays on
the server: the next UPLOAD FILES goes on from it. */

#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "cseries/cseries.h"

#include "../src/community_net.h"
#include "../src/server_json.h"
#include "social.h"
#include "tag_files_upload.h"
#include "tag_publish.h"

/* (a part's bytes, deflated (zlib's fastest) then base64, under the
server's 8 MB body and 4 MB part; how many files go at once; and how many
bytes are hashed a frame) */
#define TAG_FILES_PART_BYTES (4L * 1024L * 1024L)
#define TAG_FILES_DEFLATE_LEVEL 1
#define TAG_FILES_LANES 3
#define TAG_FILES_HASH_STEP (8UL * 1024UL * 1024UL)
#define TAG_FILES_MAXIMUM 600
#define TAG_FILES_ANSWER_SIZE COMMUNITY_NET_ANSWER_MAXIMUM
/* (the end shown on the popup this long, unless dismissed) */
#define TAG_FILES_ENDED_SHOWN 6000UL

/* (the game's zlib, source/memory/zlib 1.1.3: port_tag_store.c's) */
extern int compress2(unsigned char *destination, unsigned long *destination_length, unsigned char const *source,
	unsigned long source_length, int level);
extern unsigned long system_milliseconds(void);
extern char const *port_tag_profiles_name(long profile);
extern char const *port_tag_profiles_id(long profile);
extern char const *port_tag_profiles_published(long profile, long *revision);
extern int port_tag_profiles_downloaded(long profile);
extern void port_tag_profiles_shared_path(char const *name, char *path, unsigned long size);
extern int port_tag_profiles_shared_folder_make(void);
extern long port_tag_profiles_upload_files(long profile, char const *toml_path, char (*names)[128], char (*paths)[1024],
	unsigned long *sizes, long maximum, long *left_out);
extern int port_tag_profiles_file_read_at(char const *path, unsigned long offset, void *buffer, unsigned long size);
extern void *port_tag_profiles_file_hash_begin(char const *path);
extern int port_tag_profiles_file_hash_step(void *state, unsigned long step, char *digits, unsigned long size);
extern void port_tag_profiles_file_hash_end(void *state);
extern void platform_log(char const *format, ...);

enum
{
	_upload_idle,
	_upload_hashing,
	_upload_asking,
	_upload_sending,
};

/* a file being sent, one part at a time (its parts in order) */
struct upload_lane
{
	short file;
	int ticket;
	short stalls;
};

struct upload_file
{
	char name[128];
	char path[1024];
	char hash[33];
	unsigned long size;
	unsigned long have;
};

static struct
{
	short state;
	long profile;
	char id[40];
	char name[64];
	long revision;
	int ticket;
	struct upload_file *files;
	short file_count;
	/* (hashing: the file at, and its state) */
	short hashing;
	void *hash_state;
	unsigned long hashed;
	unsigned long listed_bytes;
	/* those missing, by their index in files, and the next a lane takes */
	short missing[TAG_FILES_MAXIMUM];
	short missing_count;
	short next;
	struct upload_lane lanes[TAG_FILES_LANES];
	unsigned long total;
	unsigned long sent;
	/* (for its speed: when the parts began, and what was sent by then) */
	unsigned long began;
	unsigned long began_sent;
	char message[200];
	boolean message_new;
	/* (the popup's: when it ended, whether it failed, and whether it was
	dismissed) */
	unsigned long ended_at;
	boolean failed;
	boolean dismissed;
	char answer[TAG_FILES_ANSWER_SIZE];
} upload;

/* what the server has of a profile's files (GET /tag-profiles/<id>/files?
summary=1), for its owner's UPLOAD FILES row: the profile asked about, the
revision they are of (NONE: none sent), its published revision there,
whether all are stored; asked once a while, and again after an upload */
#define TAG_FILES_STATE_AGAIN 60000UL
#define TAG_FILES_STATE_ANSWER 16384
static struct
{
	char id[40];
	int ticket;
	boolean known;
	unsigned long asked_at;
	long revision;
	long profile_revision;
	boolean complete;
	char answer[TAG_FILES_STATE_ANSWER];
} server_files;

/* (what the server has of them asked again: they changed, or may have) */
static void server_files_forget(
	char const *id)
{
	if (strcmp(server_files.id, id))
		return;
	if (server_files.ticket)
		community_net_forget(server_files.ticket);
	server_files.ticket = 0;
	server_files.known = FALSE;
	server_files.asked_at = 0;
}

static void upload_release(
	void)
{
	short lane;

	if (upload.ticket)
		community_net_forget(upload.ticket);
	upload.ticket = 0;
	for (lane = 0; lane < TAG_FILES_LANES; lane++)
	{
		if (upload.lanes[lane].ticket)
			community_net_forget(upload.lanes[lane].ticket);
		upload.lanes[lane].ticket = 0;
	}
	if (upload.hash_state)
		port_tag_profiles_file_hash_end(upload.hash_state);
	upload.hash_state = NULL;
	if (upload.files)
		free(upload.files);
	upload.files = NULL;
}

static void upload_end(
	boolean failed,
	char const *format,
	...)
{
	va_list arguments;

	va_start(arguments, format);
	vsnprintf(upload.message, sizeof(upload.message), format, arguments);
	va_end(arguments);
	upload_release();
	server_files_forget(upload.id);
	upload.message_new = TRUE;
	upload.state = _upload_idle;
	upload.ended_at = system_milliseconds() | 1;
	upload.failed = failed;
	upload.dismissed = FALSE;
	platform_log("tag files: %s", upload.message);
}

static void upload_finish(
	void)
{
	upload_end(FALSE, "%d file%s sent, %lu MB", upload.missing_count, upload.missing_count == 1 ? "" : "s",
		(upload.total + 0x80000) >> 20);
}

/* the answer's data's token, else -1 (and the server's error.have, when it says one, in *have) */
static int upload_answer_data(
	struct server_json_document *document,
	int status,
	unsigned long *have)
{
	int data;
	int error;
	int token;
	double number = 0.0;

	memset(document, 0, sizeof(*document));
	if (!server_json_parse(document, upload.answer, (int)strlen(upload.answer), 16))
	{
		memset(document, 0, sizeof(*document));
		return -1;
	}
	data = status == 200 ? server_json_member(document, 0, "data") : -1;
	error = server_json_member(document, 0, "error");
	token = error >= 0 ? server_json_member(document, error, "have") : -1;
	if (have && token >= 0 && server_json_get_number(document, token, &number) && number >= 0.0)
		*have = (unsigned long)number;
	return data;
}

/* a name in an address: its spaces and the like as %XX */
static void url_name(
	char const *name,
	char *encoded,
	size_t size)
{
	static char const digits[] = "0123456789ABCDEF";
	size_t length = 0;

	for (; *name && length + 4 < size; name++)
	{
		unsigned char character = (unsigned char)*name;

		if ((character >= 'A' && character <= 'Z') || (character >= 'a' && character <= 'z') ||
			(character >= '0' && character <= '9') || character == '-' || character == '_' || character == '.')
		{
			encoded[length++] = (char)character;
		}
		else
		{
			encoded[length++] = '%';
			encoded[length++] = digits[character >> 4];
			encoded[length++] = digits[character & 15];
		}
	}
	encoded[length] = 0;
}

boolean tag_files_upload_start(
	long profile,
	char *why,
	long why_size)
{
	char (*names)[128];
	char (*paths)[1024];
	unsigned long *sizes;
	char toml_path[1024];
	long left_out = 0;
	long count;
	long index;

	why[0] = 0;
	if (upload.state != _upload_idle)
	{
		snprintf(why, (size_t)why_size, "Files are being sent already.");
		return FALSE;
	}
	if (!social_enabled() || !community_net_enabled())
	{
		snprintf(why, (size_t)why_size, "The community server is not reached.");
		return FALSE;
	}
	if (!social_publish_power_file())
	{
		snprintf(why, (size_t)why_size, "This account publishes recipes alone.");
		return FALSE;
	}
	upload.revision = 0;
	if (port_tag_profiles_downloaded(profile) || !port_tag_profiles_published(profile, &upload.revision)[0])
	{
		snprintf(why, (size_t)why_size, "Publish it first: its files go with a published revision.");
		return FALSE;
	}
	if (tag_publish_sending(profile) || tag_publish_changes(profile))
	{
		snprintf(why, (size_t)why_size, "UPDATE CHANGES first: the files sent are the published revision's.");
		return FALSE;
	}
	upload_release();
	/* (malloc, never calloc: the game's free is its debug allocator's, which
	takes only its own malloc's, cseries.h) */
	upload.files = (struct upload_file *)malloc(TAG_FILES_MAXIMUM * sizeof(*upload.files));
	names = malloc(TAG_FILES_MAXIMUM * sizeof(*names));
	paths = malloc(TAG_FILES_MAXIMUM * sizeof(*paths));
	sizes = malloc(TAG_FILES_MAXIMUM * sizeof(*sizes));
	if (upload.files)
		memset(upload.files, 0, TAG_FILES_MAXIMUM * sizeof(*upload.files));
	snprintf(upload.id, sizeof(upload.id), "%s", port_tag_profiles_id(profile));
	/* (its profile.toml of the files sent, written beside the shares) */
	port_tag_profiles_shared_folder_make();
	port_tag_profiles_shared_path("upload_profile.toml", toml_path, sizeof(toml_path));
	count = upload.files && names && paths && sizes ?
		port_tag_profiles_upload_files(profile, toml_path, names, paths, sizes, TAG_FILES_MAXIMUM, &left_out) : -1;
	for (index = 0; index < count; index++)
	{
		snprintf(upload.files[index].name, sizeof(upload.files[0].name), "%s", names[index]);
		snprintf(upload.files[index].path, sizeof(upload.files[0].path), "%s", paths[index]);
		upload.files[index].size = sizes[index];
	}
	if (names)
		free(names);
	if (paths)
		free(paths);
	if (sizes)
		free(sizes);
	if (count <= 0)
	{
		upload_release();
		snprintf(why, (size_t)why_size, count < 0 ? "Its files could not be listed (the log says why)." : left_out ?
			"Its tags are MCC's own content, which is never uploaded." : "It has no tags on to send.");
		return FALSE;
	}
	if (left_out)
		platform_log("tag files: %ld tags of MCC's own content left out of %s", left_out, port_tag_profiles_name(profile));
	upload.profile = profile;
	snprintf(upload.name, sizeof(upload.name), "%s", port_tag_profiles_name(profile));
	upload.file_count = (short)count;
	upload.hashing = 0;
	upload.hashed = 0;
	upload.listed_bytes = 0;
	for (index = 0; index < count; index++)
		upload.listed_bytes += upload.files[index].size;
	upload.missing_count = 0;
	upload.next = 0;
	upload.total = 0;
	upload.sent = 0;
	upload.ended_at = 0;
	upload.dismissed = FALSE;
	upload.state = _upload_hashing;
	return TRUE;
}

/* the files hashed a step a frame; then named to the server */
static void upload_hash_step(
	void)
{
	struct server_json json;
	unsigned long step = TAG_FILES_HASH_STEP;
	char path[96];
	short index;

	while (step && upload.hashing < upload.file_count)
	{
		struct upload_file *file = &upload.files[upload.hashing];
		int result;

		if (!upload.hash_state)
			upload.hash_state = port_tag_profiles_file_hash_begin(file->path);
		result = upload.hash_state ? port_tag_profiles_file_hash_step(upload.hash_state, step, file->hash,
			sizeof(file->hash)) : -1;
		if (result < 0)
		{
			upload_end(TRUE, "A file could not be read");
			return;
		}
		if (!result)
		{
			upload.hashed += step;
			return;
		}
		port_tag_profiles_file_hash_end(upload.hash_state);
		upload.hash_state = NULL;
		step = step > file->size ? step - file->size : 0;
		upload.hashed = 0;
		upload.hashing++;
	}
	if (upload.hashing < upload.file_count)
		return;
	server_json_begin(&json);
	server_json_object_begin(&json, NULL);
	server_json_integer(&json, "revision", upload.revision);
	server_json_array_begin(&json, "files");
	for (index = 0; index < upload.file_count; index++)
	{
		server_json_object_begin(&json, NULL);
		server_json_string(&json, "name", upload.files[index].name);
		server_json_integer(&json, "size", (long long)upload.files[index].size);
		server_json_string(&json, "hash", upload.files[index].hash);
		server_json_object_end(&json);
	}
	server_json_array_end(&json);
	server_json_object_end(&json);
	snprintf(path, sizeof(path), "/tag-profiles/%s/files", upload.id);
	upload.ticket = json.failed ? 0 : social_send(path, server_json_text(&json));
	server_json_free(&json);
	if (!upload.ticket)
	{
		upload_end(TRUE, "Could not send: try again");
		return;
	}
	upload.state = _upload_asking;
}

/* a lane sending its file's next part: the next file not taken when its own
is done; FALSE when it has nothing left (or failed: ended) */
static boolean upload_lane_send(
	short lane)
{
	struct upload_lane *sending = &upload.lanes[lane];
	struct upload_file *file;
	unsigned long count;
	unsigned long packed_size;
	unsigned char *bytes;
	unsigned char *packed;
	char *text;
	char name[400];
	char path[512];

	sending->ticket = 0;
	/* (its file done, or none yet: the next one not taken; an empty file is
	sent as one part of nothing) */
	while (sending->file == NONE ||
		(upload.files[sending->file].have >= upload.files[sending->file].size && upload.files[sending->file].size))
	{
		if (upload.next >= upload.missing_count)
		{
			sending->file = NONE;
			return FALSE;
		}
		sending->file = upload.missing[upload.next++];
		sending->stalls = 0;
	}
	file = &upload.files[sending->file];
	count = file->size - file->have < (unsigned long)TAG_FILES_PART_BYTES ? file->size - file->have :
		(unsigned long)TAG_FILES_PART_BYTES;
	/* (zlib 1.1.3's bound: a thousandth more, and 12 bytes) */
	packed_size = count + count / 1000 + 16;
	bytes = (unsigned char *)malloc(count ? count : 1);
	packed = (unsigned char *)malloc(packed_size);
	text = (char *)malloc(4 * ((packed_size + 2) / 3) + 1);
	if (!bytes || !packed || !text || (count && !port_tag_profiles_file_read_at(file->path, file->have, bytes, count)) ||
		compress2(packed, &packed_size, bytes, count, TAG_FILES_DEFLATE_LEVEL) != 0)
	{
		if (bytes)
			free(bytes);
		if (packed)
			free(packed);
		if (text)
			free(text);
		upload_end(TRUE, "A file changed: send again");
		return FALSE;
	}
	free(bytes);
	server_base64_encode(packed, (int)packed_size, text);
	free(packed);
	url_name(file->name, name, sizeof(name));
	snprintf(path, sizeof(path), "/tag-profiles/%s/files/%s?offset=%lu&z=1", upload.id, name, file->have);
	sending->ticket = social_enabled() ? community_net_send_text(path, text, "text/plain", NULL) : 0;
	free(text);
	if (!sending->ticket)
	{
		upload_end(TRUE, "Server not reached");
		return FALSE;
	}
	return TRUE;
}

/* the server's list of those missing, taken; the lanes started */
static void upload_listed(
	int status)
{
	struct server_json_document document;
	int data = upload_answer_data(&document, status, NULL);
	int missing = data >= 0 ? server_json_member(&document, data, "missing") : -1;
	short lane;
	boolean any = FALSE;
	int index;

	if (data < 0 || missing < 0)
	{
		char type[32] = "";
		int error = document.tokens ? server_json_member(&document, 0, "error") : -1;
		int token = error >= 0 ? server_json_member(&document, error, "type") : -1;

		if (token >= 0)
			server_json_get_string(&document, token, type, sizeof(type));
		if (document.tokens)
			server_json_document_free(&document);
		upload_end(TRUE, "%s", !strcmp(type, "no_file_power") ? "No file publish power" :
			!strcmp(type, "not_published_revision") ? "UPDATE CHANGES first" :
			status ? "Server refused the files" : "Server did not answer");
		return;
	}
	for (index = 0; ; index++)
	{
		int element = server_json_element(&document, missing, index);
		int token;
		char name[128];
		double have = 0.0;
		short file;

		if (element < 0)
			break;
		token = server_json_member(&document, element, "name");
		if (token < 0 || !server_json_get_string(&document, token, name, sizeof(name)))
			continue;
		token = server_json_member(&document, element, "have");
		if (token >= 0)
			server_json_get_number(&document, token, &have);
		for (file = 0; file < upload.file_count; file++)
		{
			if (!strcmp(upload.files[file].name, name) && upload.missing_count < TAG_FILES_MAXIMUM)
			{
				upload.files[file].have = have > 0.0 && (unsigned long)have < upload.files[file].size ?
					(unsigned long)have : 0;
				upload.missing[upload.missing_count++] = file;
				upload.total += upload.files[file].size;
				upload.sent += upload.files[file].have;
				break;
			}
		}
	}
	server_json_document_free(&document);
	if (!upload.missing_count)
	{
		upload_end(FALSE, "Already up to date");
		return;
	}
	platform_log("tag files: %d of %d files of %s to send, %lu bytes", upload.missing_count, upload.file_count,
		upload.name, upload.total - upload.sent);
	upload.began = system_milliseconds();
	upload.began_sent = upload.sent;
	upload.next = 0;
	upload.state = _upload_sending;
	for (lane = 0; lane < TAG_FILES_LANES; lane++)
	{
		upload.lanes[lane].file = NONE;
		upload.lanes[lane].ticket = 0;
	}
	for (lane = 0; lane < TAG_FILES_LANES && upload.state == _upload_sending; lane++)
		any |= upload_lane_send(lane);
	if (!any && upload.state == _upload_sending)
		upload_finish();
}

/* a lane's part answered: its next sent, or from where the server is */
static void upload_lane_answered(
	short lane,
	int status)
{
	struct server_json_document document;
	struct upload_lane *sending = &upload.lanes[lane];
	struct upload_file *file = &upload.files[sending->file];
	unsigned long have = file->have;
	int data = upload_answer_data(&document, status, &have);
	int token = data >= 0 ? server_json_member(&document, data, "have") : -1;
	double number = 0.0;
	boolean whole_before = !file->size;
	short other;

	if (data >= 0 && token >= 0 && server_json_get_number(&document, token, &number))
		have = (unsigned long)number;
	if (document.tokens)
		server_json_document_free(&document);
	if (data < 0 && status != 409)
	{
		upload_end(TRUE, "Stopped (%d): send again", status);
		return;
	}
	if (have > file->size)
		have = file->size;
	/* (a refusal that says no new place: tried again a few times, then ended) */
	sending->stalls = (short)(have == file->have && !whole_before ? sending->stalls + 1 : 0);
	if (sending->stalls >= 3)
	{
		upload_end(TRUE, "Server refused a file (%d)", status);
		return;
	}
	upload.sent = upload.sent - file->have + have;
	file->have = have;
	/* (an empty file: done once answered) */
	if (whole_before)
		sending->file = NONE;
	if (upload_lane_send(lane) || upload.state != _upload_sending)
		return;
	for (other = 0; other < TAG_FILES_LANES; other++)
	{
		if (upload.lanes[other].ticket)
			return;
	}
	upload_finish();
}

/* the server's summary of the files asked about, read */
static void server_files_answered(
	int result,
	int status)
{
	struct server_json_document document;
	int data;
	int token;
	double number;
	int complete = 0;

	server_files.revision = NONE;
	server_files.profile_revision = NONE;
	server_files.complete = FALSE;
	if (result != _community_net_answered || status != 200 ||
		!server_json_parse_tokens(&document, server_files.answer, (int)strlen(server_files.answer), 8, 4096))
	{
		/* (not known: asked again a while later) */
		return;
	}
	data = server_json_member(&document, 0, "data");
	token = data >= 0 ? server_json_member(&document, data, "revision") : -1;
	number = -1.0;
	if (token >= 0 && server_json_get_number(&document, token, &number) && number >= 0.0)
		server_files.revision = (long)number;
	token = data >= 0 ? server_json_member(&document, data, "profileRevision") : -1;
	number = -1.0;
	if (token >= 0 && server_json_get_number(&document, token, &number) && number >= 0.0)
		server_files.profile_revision = (long)number;
	token = data >= 0 ? server_json_member(&document, data, "complete") : -1;
	if (token >= 0)
		server_json_get_boolean(&document, token, &complete);
	else
	{
		/* (a server without ?summary=1 answers its whole list: complete when
		each is stored; its own revision unknown) */
		int list = data >= 0 ? server_json_member(&document, data, "files") : -1;
		int index;

		complete = list >= 0 && server_json_element(&document, list, 0) >= 0;
		for (index = 0; complete; index++)
		{
			int element = server_json_element(&document, list, index);
			int stored = 0;

			if (element < 0)
				break;
			token = server_json_member(&document, element, "stored");
			if (token >= 0)
				server_json_get_boolean(&document, token, &stored);
			complete = stored != 0;
		}
		if (list < 0)
		{
			server_json_document_free(&document);
			return;
		}
	}
	server_files.complete = complete != 0;
	server_files.known = data >= 0;
	server_json_document_free(&document);
}

short tag_files_upload_server_state(
	long profile,
	long *revision)
{
	char const *id = port_tag_profiles_id(profile);
	unsigned long now = system_milliseconds();
	long published = 0;

	if (revision)
		*revision = NONE;
	if (!id || !id[0] || port_tag_profiles_downloaded(profile) || !port_tag_profiles_published(profile, &published)[0])
		return _tag_files_server_unknown;
	/* (another profile: asked about instead) */
	if (strcmp(server_files.id, id))
	{
		if (server_files.ticket)
			community_net_forget(server_files.ticket);
		memset(&server_files, 0, sizeof(server_files));
		snprintf(server_files.id, sizeof(server_files.id), "%s", id);
	}
	if (server_files.ticket)
	{
		int status = 0;
		int result = community_net_poll(server_files.ticket, &status, server_files.answer, sizeof(server_files.answer));

		if (result == _community_net_waiting)
			return _tag_files_server_unknown;
		server_files.ticket = 0;
		server_files_answered(result, status);
	}
	/* (asked when not known, at most each 5 s; known, again each minute) */
	if ((!server_files.asked_at || now - server_files.asked_at > (server_files.known ? TAG_FILES_STATE_AGAIN : 5000UL)) &&
		upload.state == _upload_idle && social_enabled() && community_net_enabled())
	{
		char server[256];
		char url[384];

		if (community_net_address(server, sizeof(server)))
		{
			snprintf(url, sizeof(url), "%s/tag-profiles/%s/files?summary=1", server, id);
			server_files.ticket = community_net_get(url, NULL, TAG_FILES_STATE_ANSWER);
			server_files.asked_at = now | 1;
		}
	}
	if (!server_files.known)
		return _tag_files_server_unknown;
	if (revision)
		*revision = server_files.revision;
	if (server_files.revision == NONE)
		return _tag_files_server_none;
	/* (of an older revision than the one published, there or here) */
	if (server_files.revision != published ||
		(server_files.profile_revision != NONE && server_files.revision != server_files.profile_revision))
	{
		return _tag_files_server_outdated;
	}
	return server_files.complete ? _tag_files_server_current : _tag_files_server_incomplete;
}

/* the files hashed a step a frame; then named to the server */
void tag_files_upload_tick(
	void)
{
	short lane;

	switch (upload.state)
	{
	case _upload_hashing:
		upload_hash_step();
		return;
	case _upload_asking:
	{
		int status = 0;
		int result = community_net_poll(upload.ticket, &status, upload.answer, sizeof(upload.answer));

		if (result == _community_net_waiting)
			return;
		upload.ticket = 0;
		if (result != _community_net_answered)
			upload_end(TRUE, "Server did not answer");
		else
			upload_listed(status);
		return;
	}
	case _upload_sending:
		for (lane = 0; lane < TAG_FILES_LANES && upload.state == _upload_sending; lane++)
		{
			struct upload_lane *sending = &upload.lanes[lane];
			int status = 0;
			int result;

			if (!sending->ticket)
				continue;
			result = community_net_poll(sending->ticket, &status, upload.answer, sizeof(upload.answer));
			if (result == _community_net_waiting)
				continue;
			sending->ticket = 0;
			if (result != _community_net_answered)
			{
				upload_end(TRUE, "Server did not answer");
				return;
			}
			upload_lane_answered(lane, status);
		}
		return;
	default:
		return;
	}
}

void tag_files_upload_cancel(
	void)
{
	if (upload.state == _upload_idle)
		return;
	upload_end(TRUE, "Cancelled");
}

void tag_files_upload_dismiss(
	void)
{
	upload.dismissed = TRUE;
}

boolean tag_files_upload_busy(
	long profile,
	short *percent)
{
	if (upload.state == _upload_idle || upload.profile != profile)
		return FALSE;
	if (percent)
		*percent = (short)(upload.total ? (unsigned long long)upload.sent * 100 / upload.total : 0);
	return TRUE;
}

short tag_files_upload_status(
	char *name,
	long name_size,
	char *line,
	long line_size,
	real *done)
{
	unsigned long now = system_milliseconds();

	*done = 0.0f;
	snprintf(name, (size_t)name_size, "%s", upload.name);
	switch (upload.state)
	{
	case _upload_hashing:
	{
		unsigned long checked = 0;
		short index;

		for (index = 0; index < upload.hashing; index++)
			checked += upload.files[index].size;
		checked += upload.hashed;
		*done = upload.listed_bytes ? (real)((double)checked / (double)upload.listed_bytes) : 0.0f;
		snprintf(line, (size_t)line_size, "Checking %d files", upload.file_count);
		return _tag_files_status_working;
	}
	case _upload_asking:
		*done = -1.0f;
		snprintf(line, (size_t)line_size, "Asking the server");
		return _tag_files_status_working;
	case _upload_sending:
	{
		unsigned long seconds = (now - upload.began) / 1000;
		unsigned long rate = seconds ? (upload.sent - upload.began_sent) / seconds : 0;

		*done = upload.total ? (real)((double)upload.sent / (double)upload.total) : 0.0f;
		snprintf(line, (size_t)line_size, "%lu of %lu MB, %lu KB/s", upload.sent >> 20, (upload.total + 0x80000) >> 20,
			rate >> 10);
		return _tag_files_status_working;
	}
	default:
		if (!upload.ended_at || upload.dismissed || now - upload.ended_at > TAG_FILES_ENDED_SHOWN)
			return _tag_files_status_none;
		snprintf(line, (size_t)line_size, "%s", upload.message);
		*done = upload.failed ? 0.0f : 1.0f;
		return upload.failed ? _tag_files_status_failed : _tag_files_status_done;
	}
}

char const *tag_files_upload_message(
	void)
{
	if (!upload.message_new)
		return NULL;
	upload.message_new = FALSE;
	return upload.message;
}
