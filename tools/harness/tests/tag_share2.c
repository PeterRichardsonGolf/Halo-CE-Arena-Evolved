/* tag_share2.c's world: a client's downloaded profile and the messages it
sends the host, the host's manifest as it comes in parts. */
#include <stddef.h>
#include "harness.h"
typedef unsigned short word;
typedef word message_header;
enum { _game_connection_local, _game_connection_network_client, _game_connection_network_server };
enum { _error_silent };
enum { _map_share_file_tags = 5 };
#include "message_ids.inc"
#define TAG_MULTIPLAYER_HASH_BYTES 32
#define TAG_MULTIPLAYER_ID_DIGITS 16
#define HALO_PORT_MAXIMUM_NETWORK_MACHINES 16
#define MAP_SHARE_PATH_SIZE 256
#define MIN(a, b) ((a) < (b) ? (a) : (b))
#define csmemset memset
#define csmemcpy memcpy
#define csmemcmp memcmp
#define GET_MESSAGE_TYPE(h) (((h)>>2)&3)
struct distributed_message_header { message_header header; byte type, count; long game_time; unsigned long checkpoint_epoch; };
static int connection = _game_connection_network_client;
static int game_connection(void) { return connection; }
/* (every machine takes the wire additions: the extension is a build of this game on both sides) */
static boolean ae_net_extensions_wire_additions_to(long machine_index) { (void)machine_index; return TRUE; }
static int game_in_progress(void) { return 0; }
static long game_time_get(void) { return 0; }
static void error(int level, char const *format, ...) { (void)level; (void)format; }
static void build_message_header(word *header, word length, byte type, byte flags) { (void)length; (void)flags; *header = (word)(type << 2); }
static int share_on = 1;
static int config_boolean(char const *name) { return !strcmp(name, "network.tag_share") && share_on; }
static unsigned long now = 1000;
static unsigned long system_milliseconds(void) { return now; }
/* (the downloaded profile: two tags, the first's fingerprint the host's) */
static long downloaded = 3;
static int present;
/* (AE: a kept tag whose fingerprint is seeded from the host's, the archive's piece hashes' release and the published
download's note: none changes what these cases look at) */
static int port_tag_profiles_tag_fingerprint_seed(long profile, long tag, const char *digits) { (void)profile; (void)tag; (void)digits; return 0; }
static int port_tag_profiles_meta_save(long profile) { (void)profile; return 1; }
static void tag_multiplayer_archive_hash_free(byte *piece_hashes) { (void)piece_hashes; }
static void tag_publish_downloaded(char const *id, char const *how) { (void)id; (void)how; }
static long port_tag_profiles_scan(void) { return 4; }
static long port_tag_profiles_downloaded_find(char const *id) { return !strcmp(id, "0123456789abcdef0123456789abcdef") ? downloaded : NONE; }
static long port_tag_profiles_tag_find_from(long profile, unsigned long group, char const *name, char const *map)
{ (void)profile; (void)map; return group == 'weap' && !strcmp(name, "weapons\\a\\a") ? 0 : group == 'actv' && !strcmp(name, "characters\\b\\b") ? 1 : NONE; }
static int port_tag_profiles_tag_fingerprint(long profile, long tag, char *digits, unsigned long size)
{ (void)profile; snprintf(digits, size, "%s", tag == 0 ? "aaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaa" : "bbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbb"); return 1; }
static char const *port_tag_profiles_id(long p) { (void)p; return "0123456789abcdef0123456789abcdef"; }
static char const *port_tag_profiles_owner(long p) { (void)p; return "ABCD-EFGH"; }
static long port_tag_profiles_revision(long p) { (void)p; return 4; }
static int port_tag_profiles_unreliable(long p) { (void)p; return 0; }
static int port_tag_profiles_author_count(long p) { (void)p; return 1; }
static char const *port_tag_profiles_author(long p, int a) { (void)p; (void)a; return "ABCD-EFGH"; }
static char const *port_tag_profiles_name(long p) { (void)p; return "Brutes"; }
static int port_tag_profiles_shared_present(char const *id) { (void)id; return present; }
static int port_tag_profiles_shared_unpack(char const *a, char const *id) { (void)a; (void)id; return 1; }
static int port_tag_profiles_shared_delete(char const *id) { (void)id; return 1; }
static int port_tag_profiles_shared_remove(char const *n) { (void)n; return 1; }
static void port_tag_profiles_shared_path(char const *n, char *p, unsigned long s) { snprintf(p, s, "/s/%s", n); }
static long port_tag_profiles_share_manifest(char const *f, char const *id, char const *o, long r, int u, char const *const *a, int c, char *t, unsigned long s)
{ (void)f; (void)id; (void)o; (void)r; (void)u; (void)a; (void)c; (void)t; (void)s; return -1; }
static int builds;
static long port_tag_profiles_share_delta_build(char const *f, long const *t, long c, char const *a) { (void)f; (void)t; (void)c; (void)a; builds++; return 3; }
static unsigned long long port_tag_profiles_share_delta_estimate(char const *f, long const *t, long c) { (void)f; (void)t; (void)c; return 0; }
static int port_tag_profiles_downloaded_apply(long p, char const *d) { (void)p; (void)d; return 1; }
static int port_tag_profiles_downloaded_identity(long p, char const *id, char const *o, char const *const *a, int c, long r, int u, char const *s)
{ (void)p; (void)id; (void)o; (void)a; (void)c; (void)r; (void)u; (void)s; return 1; }
static unsigned char sent[8192];
static word sent_size;
static int sends;
static unsigned char offered[256];
static int offers;
static boolean network_distributed_server_send_to_machine_reliably(long m, void *msg, word size) { (void)m; memcpy(offered, msg, size < sizeof(offered) ? size : sizeof(offered)); offers++; return 1; }
static boolean network_distributed_client_send_reliably(void *msg, word size) { memcpy(sent, msg, size); sent_size = size; sends++; return 1; }
static boolean tag_multiplayer_archive_hash(char const *p, byte *h, unsigned long *s, byte **ph, long *pc) { (void)p; memset(h, 5, 32); *s = 777; *ph = NULL; *pc = 0; return 1; }
static short map_share_file_hashed(char const *p, short k, unsigned long s, byte const *ph, long pc, byte const *h) { (void)p; (void)k; (void)s; (void)ph; (void)pc; (void)h; return 0; }
static void tag_multiplayer_share_name(byte const *h, char *id) { (void)h; strcpy(id, "deltaid"); }
static void tag_multiplayer_share_local_path(byte const *h, char *p, unsigned long s) { (void)h; snprintf(p, s, "/s/delta"); }
static void game_free(void *pointer) { CHECK(pointer != NULL, "free(NULL)"); free(pointer); }
#define free(pointer) game_free(pointer)
/* (the delta thread: what it is given runs when the test says, delta_finish) */
#define __stdcall
struct thread_reference { unsigned long (*run)(void *input); int exited; };
static struct thread_reference delta_thread;
static int threads;
static boolean create_thread(int priority, unsigned long (*run)(void *input), void *input, struct thread_reference **reference)
{ (void)priority; (void)input; delta_thread.run = run; delta_thread.exited = 0; threads++; *reference = &delta_thread; return TRUE; }
static int thread_has_exited(struct thread_reference *thread) { return thread->exited; }
static void dispose_thread(struct thread_reference *thread) { (void)thread; }
static void Sleep(unsigned long milliseconds) { (void)milliseconds; delta_thread.run(NULL); delta_thread.exited = 1; }
static void port_tag_store_lock_init(void) {}
static unsigned long network_game_server_machine_address(long machine_index) { return 100UL + (unsigned long)machine_index; }
#include "under_test.inc"
#undef free

static byte share_hash[32] = { 7 };

/* the manifest's text handed to the client, in parts of `part` bytes */
static void manifest_send(char const *text, unsigned long part)
{
    unsigned long total = (unsigned long)strlen(text);
    unsigned long offset;
    struct manifest_message message;

    for (offset = 0; offset < total; offset += part)
    {
        unsigned long count = MIN(part, total - offset);

        memset(&message, 0, sizeof(message));
        message.header.header = 8;
        message.header.type = _distributed_message_tag_manifest;
        message.header.count = 1;
        memcpy(message.share_hash, share_hash, sizeof(share_hash));
        message.total = total;
        message.offset = offset;
        message.count = count;
        memcpy(message.bytes, text + offset, count);
        tag_share2_handle_message(NONE, (word *)&message, (word)(MANIFEST_HEAD_BYTES + count), TRUE);
    }
}

static char const good[] =
    "OCEM 1\nid 0123456789abcdef0123456789abcdef\nowner ABCD-EFGH\nrevision 5\nunreliable 0\nname Brutes\n"
    "author ABCD-EFGH\n"
    "tag\tweap\taaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaa\t100\tmap one\tweapons\\a\\a\n"
    "tag\tactv\tcccccccccccccccccccccccccccccccc\t200\tmap two\tcharacters\\b\\b\n"
    "tag\teqip\tdddddddddddddddddddddddddddddddd\t300\tmap two\tpowerups\\c\\c\n"
    "tag\tweap\t-\t0\tstock\tweapons\\pistol\\pistol\n"
    "end\n";

int main(int argc, char **argv)
{
    byte hash[32];
    unsigned long size = 0;

    CHECK(argc == 2, "case");
    char const *case_name = argv[1];
    CASE("parse") {
        manifest_send(good, 37);
        CHECK(client.complete && client.parsed, "not read");
        CHECK(client.manifest.revision == 5 && client.manifest.tag_count == 4 && client.manifest.author_count == 1,
            "fields: %ld %d", client.manifest.revision, client.manifest.tag_count);
        CHECK(client.manifest.tags[0].group == 'weap' && !strcmp(client.manifest.tags[1].map, "map two") &&
            !strcmp(client.manifest.tags[3].fingerprint, "-"), "tags");
        return 0;
    }
    CASE("ask") {
        struct delta_request_message *request = (struct delta_request_message *)sent;

        manifest_send(good, 4000);
        CHECK(tag_share2_client_plan(share_hash, "x", hash, &size) == _tag_share2_wait && sends == 1, "not asked");
        /* (the first's fingerprint is the host's; the second's differs; the third is not here; the stock one has none) */
        CHECK(request->count == 2 && request->tags[0] == 1 && request->tags[1] == 2, "asked for: %d", request->count);
        CHECK(tag_share2_client_plan(share_hash, "x", hash, &size) == _tag_share2_wait && sends == 1, "asked again at once");
        now += 20000;
        tag_share2_client_plan(share_hash, "x", hash, &size);
        CHECK(sends == 2, "not asked again");
        /* (the answer: the delta to download) */
        {
            struct delta_offer_message offer;

            memset(&offer, 0, sizeof(offer));
            offer.header.header = 8;
            offer.header.type = _distributed_message_tag_delta_offer;
            offer.header.count = 1;
            memcpy(offer.share_hash, share_hash, 32);
            offer.delta_hash[0] = 9;
            offer.size = 1234;
            offer.made = 1;
            tag_share2_handle_message(NONE, (word *)&offer, sizeof(offer), TRUE);
        }
        CHECK(tag_share2_client_plan(share_hash, "x", hash, &size) == _tag_share2_delta && size == 1234 && hash[0] == 9,
            "the delta not downloaded");
        CHECK(tag_share2_downloaded(hash, "x"), "the delta not taken");
        return 0;
    }
    CASE("none-of-it") {
        /* (no downloaded profile of the id; no manifest; another share's) */
        downloaded = NONE;
        manifest_send(good, 4000);
        CHECK(tag_share2_client_plan(share_hash, "x", hash, &size) == _tag_share2_full, "a profile not here");
        downloaded = 3;
        {
            byte other[32] = { 8 };
            CHECK(tag_share2_client_plan(other, "x", hash, &size) == _tag_share2_full, "another share's manifest");
        }
        present = 1;
        CHECK(tag_share2_client_plan(share_hash, "x", hash, &size) == _tag_share2_have, "the share here");
        return 0;
    }
    CASE("bad") {
        static char const *const bad[] = {
            "OCEM 2\nid 0123456789abcdef0123456789abcdef\nend\n",
            "OCEM 1\nid 0123456789abcdef0123456789abcdef\n",
            "OCEM 1\nid short\nend\n",
            "OCEM 1\nid 0123456789abcdef0123456789abcdef\ntag\tweap\tonly three fields\nend\n",
            "OCEM 1\nid 0123456789abcdef0123456789abcdef\ntag\twe\tx\t1\tm\tp\nend\n",
        };
        size_t index;

        for (index = 0; index < sizeof(bad) / sizeof(bad[0]); index++)
        {
            manifest_send(bad[index], 4000);
            CHECK(client.complete && !client.parsed, "bad manifest %d taken", (int)index);
            CHECK(tag_share2_client_plan(share_hash, "x", hash, &size) == _tag_share2_full, "bad %d not whole", (int)index);
        }
        /* (a part out of its place: none of it) */
        {
            struct manifest_message message;

            memset(&message, 0, sizeof(message));
            message.header.header = 8;
            message.header.type = _distributed_message_tag_manifest;
            message.header.count = 1;
            memcpy(message.share_hash, share_hash, 32);
            message.total = 100;
            message.offset = 0;
            message.count = 50;
            tag_share2_handle_message(NONE, (word *)&message, (word)(MANIFEST_HEAD_BYTES + 50), TRUE);
            message.offset = 60;
            message.count = 40;
            tag_share2_handle_message(NONE, (word *)&message, (word)(MANIFEST_HEAD_BYTES + 40), TRUE);
            CHECK(!client.complete, "a part out of place taken");
            /* (the gap's part: in its place, but the one after it was not) */
            message.offset = 50;
            message.count = 10;
            tag_share2_handle_message(NONE, (word *)&message, (word)(MANIFEST_HEAD_BYTES + 10), TRUE);
            CHECK(!client.complete, "a manifest of parts out of order taken");
            CHECK(tag_share2_client_plan(share_hash, "x", hash, &size) == _tag_share2_wait, "half a manifest");
            message.offset = 60;
            message.count = 40;
            /* (from a client, or with a count past its size) */
            message.offset = 50;
            message.count = 50;
            tag_share2_handle_message(0, (word *)&message, (word)(MANIFEST_HEAD_BYTES + 50), TRUE);
            CHECK(!client.complete, "a client's part taken");
            tag_share2_handle_message(NONE, (word *)&message, (word)(MANIFEST_HEAD_BYTES + 40), TRUE);
            CHECK(!client.complete, "a short part taken");
        }
        return 0;
    }
    CASE("host-asked-once") {
        struct delta_request_message request;
        struct delta_offer_message *offer = (struct delta_offer_message *)offered;

        /* (a host with a manifest; machine 3 asks for two tags, then again while they are built; machine 4 asks
        meanwhile and waits its turn) */
        connection = _game_connection_network_server;
        host.length = 10;
        memcpy(host.hosted_hash, share_hash, sizeof(share_hash));
        memset(&request, 0, sizeof(request));
        request.header.header = 8;
        request.header.type = _distributed_message_tag_delta_request;
        request.header.count = 1;
        memcpy(request.share_hash, share_hash, sizeof(share_hash));
        request.count = 2;
        request.tags[0] = 1;
        request.tags[1] = 2;
        tag_share2_handle_message(3, (word *)&request, (word)(DELTA_REQUEST_HEAD_BYTES + 2 * sizeof(word)), TRUE);
        CHECK(threads == 1 && !builds && !offers, "first ask: %d threads, %d offers", threads, offers);
        tag_share2_handle_message(3, (word *)&request, (word)(DELTA_REQUEST_HEAD_BYTES + 2 * sizeof(word)), TRUE);
        CHECK(!host.asks[3].waiting, "a repeat while it is built was queued");
        tag_share2_handle_message(4, (word *)&request, (word)(DELTA_REQUEST_HEAD_BYTES + 2 * sizeof(word)), TRUE);
        CHECK(threads == 1 && host.asks[4].waiting, "another machine's ask not held: %d threads", threads);
        Sleep(0);
        tag_share2_update();
        CHECK(builds == 1 && offers == 1 && offer->made == 1 && offer->size == 777 && offer->delta_hash[0] == 5,
            "the first delta: %d builds, %d offers", builds, offers);
        CHECK(threads == 2 && !host.asks[4].waiting, "the waiting ask not begun: %d threads", threads);
        Sleep(0);
        tag_share2_update();
        CHECK(builds == 2 && offers == 2 && threads == 2, "the repeat built again: %d builds, %d offers", builds, offers);
        return 0;
    }
    CASE("host-kept-offer") {
        struct delta_request_message request;
        struct delta_offer_message *offer = (struct delta_offer_message *)offered;

        /* (a delta built and offered; the same ask again at once is answered without building it again) */
        connection = _game_connection_network_server;
        host.length = 10;
        memcpy(host.hosted_hash, share_hash, sizeof(share_hash));
        memset(&request, 0, sizeof(request));
        request.header.header = 8;
        request.header.type = _distributed_message_tag_delta_request;
        request.header.count = 1;
        memcpy(request.share_hash, share_hash, sizeof(share_hash));
        request.count = 1;
        request.tags[0] = 1;
        tag_share2_handle_message(3, (word *)&request, (word)(DELTA_REQUEST_HEAD_BYTES + sizeof(word)), TRUE);
        Sleep(0);
        tag_share2_update();
        CHECK(builds == 1 && offers == 1, "first ask: %d builds, %d offers", builds, offers);
        tag_share2_handle_message(3, (word *)&request, (word)(DELTA_REQUEST_HEAD_BYTES + sizeof(word)), TRUE);
        CHECK(threads == 1 && offers == 2, "a repeat built again: %d threads, %d offers", threads, offers);
        CHECK(offer->made == 1 && offer->size == 777 && offer->delta_hash[0] == 5, "the repeat's offer is not the kept one");
        /* (another ask, then a first one's repeat: each is built, none is given the other's) */
        request.tags[0] = 2;
        tag_share2_handle_message(3, (word *)&request, (word)(DELTA_REQUEST_HEAD_BYTES + sizeof(word)), TRUE);
        CHECK(threads == 2 && offers == 2 && !host.deltas[3].made, "another ask was given the kept offer: %d threads, %d offers",
            threads, offers);
        return 0;
    }
    CASE("off") {
        /* (network.tag_share off: a host offers nothing, a client asks for nothing, and no message is read) */
        struct delta_request_message request;
        byte hosted[32] = { 7 };

        share_on = 0;
        connection = _game_connection_network_server;
        host.length = 10;
        memcpy(host.hosted_hash, share_hash, sizeof(share_hash));
        memset(&request, 0, sizeof(request));
        request.header.header = 8;
        request.header.type = _distributed_message_tag_delta_request;
        request.header.count = 1;
        memcpy(request.share_hash, share_hash, sizeof(share_hash));
        request.count = 1;
        request.tags[0] = 1;
        tag_share2_handle_message(3, (word *)&request, (word)(DELTA_REQUEST_HEAD_BYTES + sizeof(word)), TRUE);
        CHECK(builds == 0 && offers == 0 && !host.asks[3].waiting && !threads, "a request read: %d builds, %d offers", builds, offers);
        tag_share2_manifest_send(3);
        CHECK(offers == 0, "a manifest sent");
        tag_share2_hosted(3, hosted, 4000); /* AE hook */
        CHECK(host.length == 0, "a manifest of the host's share made");
        connection = _game_connection_network_client;
        manifest_send(good, 4000);
        CHECK(!client.total && !client.complete, "a manifest taken");
        CHECK(tag_share2_client_plan(share_hash, "x", hash, &size) == _tag_share2_wait && sends == 0, "asked for tags: %d", sends);
        share_on = 1;
        manifest_send(good, 4000);
        CHECK(client.complete && client.parsed, "the manifest not taken with it on");
        return 0;
    }
    CHECK(0, "no case %s", case_name);
    return 1;
}
