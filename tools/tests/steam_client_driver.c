/* The Steam client's offline parts (port/android/host/steam_*.c), run natively for tools/test_steam_client.py:
 * its crypto against known answers, the session file and its seal (steam_seal.c, with STEAM_SEAL_TEST's secret,
 * STEAM_SEAL_TEST_SECRET), the depots' chunk packings, and where a Workshop item's files may go. Nothing here
 * reaches Steam: the sockets are stubs that fail. steam_downloads.c is included, for its file's static calls. */
#include "../../port/android/host/steam_downloads.c"
#include "../../port/linux/src/update.h"

#include <errno.h>
#include <stdarg.h>
#include <sys/random.h>
#include <sys/stat.h>

void host_logf(int priority, const char *format, ...)
{
	va_list arguments;

	(void)priority;
	va_start(arguments, format);
	vfprintf(stderr, format, arguments);
	va_end(arguments);
	fputc('\n', stderr);
}

/* (port/linux/src/workshop_authors.c's log, as it is built outside Android here) */
void platform_log(const char *format, ...)
{
	(void)format;
}

int update_https_request(const char *method, const char *url, const char *headers, const void *body,
	unsigned long body_size, unsigned long maximum, struct update_response *response, char *error, int error_size)
{
	(void)method; (void)url; (void)headers; (void)body; (void)body_size; (void)maximum; (void)response;
	snprintf(error, (size_t)error_size, "offline");
	return 0;
}

/* (the community services are off here, and no address is set: the lists thread asks nothing) */
static int driver_consent;
int community_net_enabled(void) { return driver_consent; }
int ae_community_services_on(void) { return 0; }
int community_net_address(char *server, int size) { (void)size; server[0] = 0; return 0; }
void update_https_deadline(unsigned long milliseconds) { (void)milliseconds; }

int update_request(const char *method, const char *url, const char *headers, const char *body, char *response,
	int response_size, char *error, int error_size)
{
	(void)method; (void)url; (void)headers; (void)body; (void)response; (void)response_size;
	snprintf(error, (size_t)error_size, "offline");
	return 0;
}

/* (the sockets: none, offline; but for "http", whose CANNED_SOCKET answers
with a file's bytes) */
#define CANNED_SOCKET 7
static unsigned char *canned;
static size_t canned_size, canned_at;

int posix_socket(int family, int type, int protocol) { (void)family; (void)type; (void)protocol; return -1; }
int posix_socket_close(int socket) { (void)socket; return 0; }
int posix_tls_open(const char *host) { (void)host; return -1; }
void posix_tls_close(int handle) { (void)handle; }
int posix_tls_input(int handle, const void *data, int size) { (void)handle; (void)data; (void)size; return 0; }
int posix_tls_output(int handle, void *buffer, int size) { (void)handle; (void)buffer; (void)size; return 0; }
int posix_tls_handshake(int handle, char *error, int error_size)
{
	(void)handle; (void)error; (void)error_size;
	return -1;
}
int posix_tls_receive(int handle, void *buffer, int size) { (void)handle; (void)buffer; (void)size; return -1; }
int posix_tls_send(int handle, const void *data, int size) { (void)handle; (void)data; (void)size; return 0; }
int posix_socket_connect(int socket, const void *address, int length) { (void)socket; (void)address; (void)length; return -1; }
int posix_socket_send(int socket, const void *buffer, int length, int flags)
{
	(void)buffer; (void)flags;
	return canned && socket == CANNED_SOCKET ? length : -1;
}
int posix_socket_recv(int socket, void *buffer, int length, int flags)
{
	size_t count;

	(void)flags;
	if (!canned || socket != CANNED_SOCKET)
		return -1;
	count = canned_size - canned_at < (size_t)length ? canned_size - canned_at : (size_t)length;
	memcpy(buffer, canned + canned_at, count);
	canned_at += count;
	return (int)count;
}
int posix_socket_set_nonblocking(int socket, int on) { (void)socket; (void)on; return 0; }
int posix_socket_set_nodelay(int socket) { (void)socket; return 0; }
int posix_socket_getsockopt(int socket, int level, int name, void *value, int *length)
{
	(void)socket; (void)level; (void)name; (void)value; (void)length;
	return -1;
}
int posix_socket_last_error(void) { return 0; }
int posix_socket_select(int *read, int *read_count, int *write, int *write_count, int *error, int *error_count,
	posix_long seconds, posix_long microseconds, int infinite)
{
	(void)read; (void)read_count; (void)write; (void)write_count; (void)error; (void)error_count;
	(void)seconds; (void)microseconds; (void)infinite;
	return canned ? 1 : -1;
}
posix_ulong posix_resolve_ipv4(const char *host) { (void)host; return 0; }
void posix_random_bytes(void *buffer, posix_ulong size)
{
	if (getrandom(buffer, size, 0) != (ssize_t)size)
		abort();
}

static void print_hex(unsigned char const *bytes, size_t size)
{
	char text[2 * 64 + 1];

	steam_hex(bytes, size, text);
	printf("%s\n", text);
}

static int crypto_answers(void)
{
	static unsigned char const key[32] = { 0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13, 14, 15, 16, 17, 18, 19, 20,
		21, 22, 23, 24, 25, 26, 27, 28, 29, 30, 31 };
	static unsigned char const block[16] = { 0x00, 0x11, 0x22, 0x33, 0x44, 0x55, 0x66, 0x77, 0x88, 0x99, 0xaa, 0xbb,
		0xcc, 0xdd, 0xee, 0xff };
	unsigned char digest[20], out[16], back[16];
	struct steam_aes aes;
	unsigned char decoded[16];
	long count;

	steam_sha1("abc", 3, digest);
	print_hex(digest, 20);
	steam_hmac_sha1("key", 3, "The quick brown fox jumps over the lazy dog", 43, digest);
	print_hex(digest, 20);
	steam_aes_key(&aes, key);
	steam_aes_encrypt_block(&aes, block, out);
	print_hex(out, 16);
	steam_aes_decrypt_block(&aes, out, back);
	print_hex(back, 16);
	count = steam_base64_decode("aGVsbG8gd29ybGQ=", 16, decoded, sizeof(decoded));
	printf("%.*s\n", (int)count, (char const *)decoded);
	printf("%08x\n", (unsigned)steam_crc32("123456789", 9));
	return 0;
}

/* the connection's envelope (and the seal's outside Android): a round trip, and a byte changed refused */
static int envelope(void)
{
	static unsigned char const key[32] = { 9 };
	static unsigned char const hmac_key[16] = { 7 };
	char const *text = "a refresh token, as long as it likes to be";
	unsigned char sealed[256], plain[256];
	size_t size = strlen(text), sealed_size = steam_aes_encrypted_size(size), plain_size = 0;
	struct steam_aes aes;
	int ok;

	steam_aes_key(&aes, key);
	steam_aes_encrypt_hmac(&aes, hmac_key, (unsigned char const *)text, size, sealed);
	ok = steam_aes_decrypt_hmac(&aes, hmac_key, sealed, sealed_size, plain, &plain_size) && plain_size == size &&
		!memcmp(plain, text, size);
	printf("round trip %d\n", ok);
	sealed[sealed_size - 1] ^= 1;
	printf("tampered %d\n", steam_aes_decrypt_hmac(&aes, hmac_key, sealed, sealed_size, plain, &plain_size));
	return 0;
}

int main(int argc, char **argv)
{
	char const *command = argc > 1 ? argv[1] : "";

	if (!strcmp(command, "crypto"))
		return crypto_answers();
	/* a manifest's unzipped bytes (a file's, names not encrypted) read:
	"ok <files> <chunks>" or "fail <error>" */
	if (!strcmp(command, "manifest") && argc == 3)
	{
		static unsigned char content[1 << 20];
		unsigned char key[32];
		struct steam_depot_manifest manifest;
		char error[256] = "";
		FILE *file = fopen(argv[2], "rb");
		size_t size = file ? fread(content, 1, sizeof(content), file) : 0;
		int i, chunks = 0;

		if (file)
			fclose(file);
		memset(key, 0, sizeof(key));
		if (!steam_depot_manifest_parse(content, size, key, &manifest, error, sizeof(error)))
		{
			printf("fail %s\n", error);
			return 0;
		}
		for (i = 0; i < manifest.file_count; i++)
			chunks += manifest.files[i].chunk_count;
		printf("ok %d %d\n", manifest.file_count, chunks);
		steam_depot_manifest_free(&manifest);
		return 0;
	}
	/* the downloader's own package of an item, from a data folder (its mcc_maps and steam/downloads.txt) read as it is at
	start: "<folder or none> <records kept>" for the item (argv[3]) after the folders are looked at */
	if (!strcmp(command, "own_package") && argc == 4)
	{
		uint64_t id = strtoull(argv[3], NULL, 10);
		struct package const *own;
		char path[1100];

		snprintf(steam.data_root, sizeof(steam.data_root), "%s", argv[2]);
		snprintf(path, sizeof(path), "%s/mcc_maps", argv[2]);
		snprintf(steam.root, sizeof(steam.root), "%s", path);
		installed_load();
		files_refresh();
		pthread_mutex_lock(&steam.state_lock);
		own = own_package_of(id);
		printf("%s %d\n", own ? own->folder : "none", steam.installed_count);
		pthread_mutex_unlock(&steam.state_lock);
		return 0;
	}
	/* a staged folder removed, as an install's staging is */
	if (!strcmp(command, "remove_tree") && argc == 3)
	{
		remove_tree(argv[2]);
		return 0;
	}
	/* a content server's answer (a file's bytes) to one request, at most
	maximum bytes of body: "ok <size> <body>" or "fail <error>" */
	if (!strcmp(command, "http") && argc == 4)
	{
		struct steam_http http;
		unsigned char *body = NULL;
		unsigned long size = 0;
		int status = 0;
		char error[256] = "";
		FILE *file = fopen(argv[2], "rb");
		long length;

		if (!file || fseek(file, 0, SEEK_END) || (length = ftell(file)) < 0 || fseek(file, 0, SEEK_SET))
			return 2;
		canned = malloc((size_t)length + 1);
		if (!canned || fread(canned, 1, (size_t)length, file) != (size_t)length)
			return 2;
		fclose(file);
		canned_size = (size_t)length;
		steam_http_init(&http);
		http.socket = CANNED_SOCKET;
		snprintf(http.host, sizeof(http.host), "cache");
		if (steam_http_get(&http, "cache", "/depot/1/chunk/0", strtoul(argv[3], NULL, 10), &body, &size, &status,
			error, sizeof(error)))
			printf("ok %lu %.*s\n", size, (int)size, (char const *)body);
		else
			printf("fail %s\n", error);
		free(body);
		return 0;
	}
	if (!strcmp(command, "envelope"))
		return envelope();
	/* what a refused token logon's EResult means for the saved sign-in */
	if (!strcmp(command, "item_size") && argc == 4)
	{
		printf("%d\n", steam_item_size_check(strtoull(argv[2], NULL, 10), strtoull(argv[3], NULL, 10)));
		return 0;
	}
	if (!strcmp(command, "logon_kind") && argc == 3)
	{
		printf("%d\n", steam_logon_kind(atoi(argv[2])));
		return 0;
	}
	/* the back-off: "<busy results> <ms after the last>" printed as the milliseconds left, and the words */
	if (!strcmp(command, "backoff") && argc == 4)
	{
		struct steam_backoff backoff;
		unsigned long now = 1000ul, remaining;
		int count = atoi(argv[2]), index;
		char text[96];

		steam_backoff_clear(&backoff);
		for (index = 0; index < count; index++)
			steam_backoff_busy(&backoff, now);
		remaining = steam_backoff_remaining(&backoff, now + strtoul(argv[3], NULL, 10));
		steam_busy_text(text, sizeof(text), remaining);
		printf("%lu %s\n", remaining, text);
		return 0;
	}
	if (!strcmp(command, "has_sealed") && argc == 3)
	{
		printf("%d\n", steam_session_file_sealed(argv[2]));
		return 0;
	}
	if (!strcmp(command, "log_clean") && argc == 3)
	{
		char text[256];

		snprintf(text, sizeof(text), "%s", argv[2]);
		steam_log_clean(text);
		printf("%s\n", text);
		return 0;
	}
	if (!strcmp(command, "save") && argc == 5)
	{
		snprintf(steam.data_root, sizeof(steam.data_root), "%s", argv[2]);
		steam_random(steam.seed, sizeof(steam.seed));
		steam.seeded = 1;
		snprintf(steam.account, sizeof(steam.account), "%s", argv[3]);
		snprintf(steam.token, sizeof(steam.token), "%s", argv[4]);
		session_save();
		return 0;
	}
	if (!strcmp(command, "load") && argc == 3)
	{
		snprintf(steam.data_root, sizeof(steam.data_root), "%s", argv[2]);
		session_load();
		printf("account %s\ntoken %s\n", steam.account, steam.token);
		return 0;
	}
	if (!strcmp(command, "forget") && argc == 3)
	{
		snprintf(steam.data_root, sizeof(steam.data_root), "%s", argv[2]);
		session_forget();
		return 0;
	}
	if (!strcmp(command, "unpack") && argc == 4)
	{
		FILE *file = fopen(argv[2], "rb");
		static unsigned char data[1 << 20];
		size_t size = file ? fread(data, 1, sizeof(data), file) : 0;
		size_t expected = (size_t)strtoul(argv[3], NULL, 10);
		unsigned char *out = malloc(expected + 1);
		int ok;

		if (file)
			fclose(file);
		ok = out && steam_unpack_chunk(data, size, out, expected);
		printf("unpacked %d\n", ok);
		if (ok)
			fwrite(out, 1, expected, stdout);
		free(out);
		return 0;
	}
	if (!strcmp(command, "path") && argc == 3)
	{
		char path[260];

		if (item_path(argv[2], path, sizeof(path)))
			printf("%s\n", path);
		else
			printf("(refused)\n");
		return 0;
	}
	/* the SERVER LISTS bridge (steam_downloads_ae_lists_ask / _read): "lists-ask CONSENT" says whether a request would be
	made ("want 0|1"); "lists-read CONSENT LIST_MAX ITEM_MAX" reads a fixture of the model (a list with a name filling its
	field, a list whose items lie past the model's, a list that does not fit a small item room) into buffers with a
	canary after them: "state S lists N items M names L canary 1" and the ids kept */
	if (!strcmp(command, "lists-ask") && argc == 3)
	{
		driver_consent = atoi(argv[2]);
		steam.lists_at = 0;
		steam.want_lists = 0;
		steam_downloads_ae_lists_ask(1);
		printf("want %d\n", steam.want_lists);
		return 0;
	}
	if (!strcmp(command, "lists-read") && argc == 5)
	{
		struct { struct ae_steam_list lists[4]; unsigned char canary_lists[16]; } out;
		struct { struct ae_steam_list_item items[8]; unsigned char canary_items[16]; } room;
		int state = -1, item_count = -1, count, index, list_max = atoi(argv[3]), item_max = atoi(argv[4]);

		driver_consent = atoi(argv[2]);
		memset(&out, 0, sizeof(out));
		memset(&room, 0, sizeof(room));
		memset(out.canary_lists, 0xA5, sizeof(out.canary_lists));
		memset(room.canary_items, 0xA5, sizeof(room.canary_items));
		memset(server_lists, 0, sizeof(server_lists));
		memset(list_items, 0, sizeof(list_items));
		/* (the name fills its field with no NUL: the bridge cuts it) */
		memset(server_lists[0].name, 'N', sizeof(server_lists[0].name));
		snprintf(server_lists[0].id, sizeof(server_lists[0].id), "a/one");
		server_lists[0].first = 0;
		server_lists[0].count = 2;
		snprintf(server_lists[1].id, sizeof(server_lists[1].id), "b/past");
		server_lists[1].first = 1000;
		server_lists[1].count = 1;
		snprintf(server_lists[2].id, sizeof(server_lists[2].id), "c/big");
		server_lists[2].first = 2;
		server_lists[2].count = 3;
		snprintf(server_lists[3].id, sizeof(server_lists[3].id), "d/neg");
		server_lists[3].first = 0;
		server_lists[3].count = -1;
		for (index = 0; index < 5; index++)
		{
			list_items[index].id = 100 + (uint64_t)index;
			memset(list_items[index].title, 'T', sizeof(list_items[index].title));
		}
		steam.list_count = 4;
		steam.list_item_count = 5;
		steam.lists_loading = 0;
		steam.lists_failed = 0;
		count = steam_downloads_ae_lists_read(&state, out.lists, list_max, room.items, item_max, &item_count);
		printf("state %d lists %d items %d names %d canary %d\n", state, count, item_count,
			count > 0 ? (int)strlen(out.lists[0].name) : -1,
			out.canary_lists[0] == 0xA5 && out.canary_lists[15] == 0xA5 && room.canary_items[0] == 0xA5 &&
			room.canary_items[15] == 0xA5);
		for (index = 0; index < item_count && index < 8; index++)
			printf("item %d title %d\n", (int)room.items[index].id, (int)strlen(room.items[index].title));
		for (index = 0; index < count; index++)
			printf("list %s first %d count %d\n", out.lists[index].id, out.lists[index].first, out.lists[index].count);
		return 0;
	}
	fprintf(stderr, "usage: crypto | envelope | save ROOT ACCOUNT TOKEN | load ROOT | forget ROOT | "
		"unpack FILE SIZE | path NAME\n");
	return 2;
}
