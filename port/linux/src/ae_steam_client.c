/*
AE_STEAM_CLIENT.C

ae_steam_client.h: the client's calls for STEAM ACCOUNT. Built with the Steam client's units (the host's ABI,
tools/steam_client_build.py), so it includes the client's own header.
*/

#if defined(HALO_STEAM_CLIENT)

#include "ae_steam_client.h"

#include "../../android/host/steam_downloads.h"
#include "../../android/host/steam_seal.h"
#include "ae_steam_downloads.h"
#include "ae_steam_qr_matrix.h"
#include "ae_steam_secret.h"
#include "ae_steam_lists_rules.h"
#include "ae_steam_session.h"

#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include <time.h>

const char *platform_data_root(void);

static int opened;

int ae_steam_client_built(void)
{
	return 1;
}

int ae_steam_client_opened(void)
{
	return opened;
}

void ae_steam_client_open(void)
{
	static char root[1024];

	if (opened)
		return;
	opened = 1;
	snprintf(root, sizeof(root), "%s", platform_data_root());
	steam_downloads_open(root);
}

int ae_steam_client_session_kept(void)
{
	char folder[1024];
	char path[1100];
	static time_t checked;
	static int kept;

	if (opened)
	{
		struct ae_steam_status status;

		ae_steam_client_status(&status);
		return status.session == AE_STEAM_SESSION_IN || status.session == AE_STEAM_SESSION_CONNECTING ||
			status.session == AE_STEAM_SESSION_SIGNING_IN;
	}
	/* (the session file's own lines only: its sealed token is not opened, so the key store is not asked, and no
	connection is made; read again each second at most, a page asks every frame) */
	if (checked && time(NULL) - checked < 1)
		return kept;
	checked = time(NULL);
	steam_seal_folder(platform_data_root(), folder, sizeof(folder));
	snprintf(path, sizeof(path), "%s/session.txt", folder);
	kept = ae_steam_session_file_kept(path);
	return kept;
}

/* files were put in mcc_maps since the game last took the news (ae_steam_client_take_rescan) */
static int rescan_pending;

void ae_steam_client_frame(void)
{
	if (opened && steam_downloads_poll())
		rescan_pending = 1;
}

int ae_steam_client_take_rescan(void)
{
	int pending = rescan_pending;

	rescan_pending = 0;
	return pending;
}

void ae_steam_client_status(struct ae_steam_status *out)
{
	struct steam_ae_status client;

	memset(out, 0, sizeof(*out));
	out->owns = -1;
	if (!opened)
		return;
	steam_downloads_ae_status(&client);
	out->session = client.session;
	out->checking = client.checking;
	out->store_waiting = client.store_waiting;
	out->guard_app = client.guard_app;
	out->guard_code = client.guard_code;
	snprintf(out->account, sizeof(out->account), "%s", client.account);
	snprintf(out->message, sizeof(out->message), "%s", client.message);
	out->owns = client.owns;
	out->files_known = client.files_known;
	memcpy(out->shared_present, client.shared_present, sizeof(out->shared_present));
	out->downloading = client.downloading;
	out->queue_count = client.queue_count;
	out->shared_queued = client.shared_queued;
	out->done = client.done;
	out->size = client.size;
	out->speed = client.speed;
	out->packages = client.packages;
	out->loading = client.loading;
	out->total = client.total;
	out->page = client.page;
	out->item_count = client.item_count;
	out->sort = client.sort;
	out->type = client.type;
	snprintf(out->search, sizeof(out->search), "%s", client.search);
	out->item_valid = client.item_valid;
	snprintf(out->item_title, sizeof(out->item_title), "%s", client.item_title);
	snprintf(out->item_description, sizeof(out->item_description), "%s", client.item_description);
	snprintf(out->item_tags, sizeof(out->item_tags), "%s", client.item_tags);
	snprintf(out->item_author, sizeof(out->item_author), "%s", client.item_author);
	out->item_size = client.item_size;
	out->item_subscribers = client.item_subscribers;
	out->item_installed = client.item_installed;
	out->item_downloading = client.item_downloading;
	out->item_queued = client.item_queued;
}

void ae_steam_client_item_row(int index, char *name, int name_size, char *state, int state_size)
{
	steam_downloads_ae_item_row(index, name, name_size, state, state_size);
}

void ae_steam_client_sign_in(char const *account, char const *password)
{
	steam_downloads_ae_sign_in(account, password);
}

void ae_steam_client_guard_code(char const *code) { steam_downloads_ae_guard_code(code); }
void ae_steam_client_cancel_sign_in(void) { steam_downloads_ae_cancel_sign_in(); }
void ae_steam_client_qr_begin(void) { if (opened) steam_downloads_ae_qr_begin(); }
void ae_steam_client_qr_cancel(void) { if (opened) steam_downloads_ae_qr_cancel(); }

/* the QR sign-in as last read: the client's lock is tried and never waited for, so a busy one gives the last copy again */
static struct
{
	int state;
	char reason[AE_STEAM_QR_REASON_SIZE];
	unsigned char code[AE_STEAM_QR_BUFFER];
	unsigned serial;
} qr_copy;

static void qr_refresh(void)
{
	if (opened)
		steam_downloads_ae_qr_read(&qr_copy.state, qr_copy.reason, (int)sizeof(qr_copy.reason), qr_copy.code,
			&qr_copy.serial);
}

int ae_steam_client_qr_state(char *reason, int reason_size)
{
	qr_refresh();
	if (reason_size > 0)
		snprintf(reason, (size_t)reason_size, "%s", opened ? qr_copy.reason : "");
	return opened ? qr_copy.state : AE_STEAM_QR_IDLE;
}

int ae_steam_client_qr_size(unsigned *serial)
{
	int side;

	qr_refresh();
	side = opened && qr_copy.state == AE_STEAM_QR_WAITING ? ae_steam_qr_side(qr_copy.code) : 0;
	if (serial)
		*serial = side ? qr_copy.serial : 0;
	return side;
}

int ae_steam_client_qr_dark(int x, int y)
{
	return opened && qr_copy.state == AE_STEAM_QR_WAITING && ae_steam_qr_module(qr_copy.code, x, y);
}

int ae_steam_client_lists_parse(char *text, void *lists, int list_maximum, void *items, int item_maximum, int *item_count)
{
	return ae_steam_lists_parse(text, (struct ae_steam_list *)lists, list_maximum, (struct ae_steam_list_item *)items,
		item_maximum, item_count);
}
/* the lists the client holds (steam_downloads_ae_lists_*: ae_steam_downloads.h defines AE_STEAM_LISTS_BRIDGE with them; a
client without them answers that the lists failed). The asking goes through the client's own gate (the community services) */
void ae_steam_client_lists_ask(int force)
{
#ifdef AE_STEAM_LISTS_BRIDGE
	if (opened)
		steam_downloads_ae_lists_ask(force);
#else
	(void)force;
#endif
}

int ae_steam_client_lists_read(int *state, void *lists, int list_maximum, void *items, int item_maximum, int *item_count)
{
	*item_count = 0;
#ifdef AE_STEAM_LISTS_BRIDGE
	if (opened)
		return steam_downloads_ae_lists_read(state, (struct ae_steam_list *)lists, list_maximum,
			(struct ae_steam_list_item *)items, item_maximum, item_count);
#else
	(void)lists; (void)list_maximum; (void)items; (void)item_maximum;
#endif
	*state = AE_STEAM_LISTS_STATE_FAILED;
	return 0;
}

void ae_steam_client_log_out(void) { steam_downloads_ae_log_out(); }
void ae_steam_client_download_shared(void) { steam_downloads_ae_download_shared(); }
void ae_steam_client_cancel_shared(void) { steam_downloads_ae_cancel_shared(); }
void ae_steam_client_cancel_all(void) { steam_downloads_ae_cancel_all(); }
void ae_steam_client_workshop(int open) { steam_downloads_ae_workshop(open); }
void ae_steam_client_search(char const *text) { steam_downloads_ae_search(text); }
void ae_steam_client_filter_step(int which) { steam_downloads_ae_filter_step(which); }
void ae_steam_client_page(int delta) { steam_downloads_ae_page(delta); }
void ae_steam_client_item_focus(int index) { steam_downloads_ae_item_focus(index); }
void ae_steam_client_item_choose(int index) { steam_downloads_ae_item_choose(index); }
unsigned long long ae_steam_client_item_id(int index) { return (unsigned long long)steam_downloads_ae_item_id(index); }
int ae_steam_client_item_remove(unsigned long long id) { return opened ? steam_downloads_ae_item_remove((uint64_t)id) : 0; }
int ae_steam_client_fetch_begin(unsigned long long id, unsigned long long item_cap, unsigned long long bytes_left)
{
	return opened ? steam_downloads_ae_fetch_begin((uint64_t)id, (uint64_t)item_cap, (uint64_t)bytes_left) : 0;
}

void ae_steam_client_fetch_status(struct ae_steam_fetch *out)
{
	struct steam_ae_fetch client;

	memset(out, 0, sizeof(*out));
	if (!opened)
		return;
	steam_downloads_ae_fetch_status(&client);
	out->state = client.state;
	out->why = client.why;
	out->id = client.id;
	out->done = client.done;
	out->size = client.size;
	out->taken = client.taken;
	snprintf(out->title, sizeof(out->title), "%s", client.title);
}

void ae_steam_client_fetch_cancel(void) { if (opened) steam_downloads_ae_fetch_cancel(); }
void ae_steam_client_fetch_clear(void) { if (opened) steam_downloads_ae_fetch_clear(); }
int ae_steam_client_store(void) { return ae_steam_secret_store(); }

void ae_steam_client_collection_ask(unsigned long long const *ids, int count)
{
	uint64_t list[64];
	int index;

	for (index = 0; opened && ids && index < count && index < 64; index++)
		list[index] = (uint64_t)ids[index];
	if (opened)
		steam_downloads_ae_collection_ask(list, index);
}

int ae_steam_client_collection_get(unsigned long long const *ids, int count)
{
	uint64_t list[64];
	int index;

	for (index = 0; opened && ids && index < count && index < 64; index++)
		list[index] = (uint64_t)ids[index];
	return opened ? steam_downloads_ae_collection_get(list, index) : 0;
}

int ae_steam_client_collection_remove(unsigned long long const *ids, int count)
{
	uint64_t list[64];
	int index;

	for (index = 0; opened && ids && index < count && index < 64; index++)
		list[index] = (uint64_t)ids[index];
	return opened ? steam_downloads_ae_collection_remove(list, index) : 0;
}

void ae_steam_client_collection_remove_status(int *pending, int *done, int *failed)
{
	*pending = *done = *failed = 0;
	if (opened)
		steam_downloads_ae_collection_remove_status(pending, done, failed);
}

int ae_steam_client_removal_result(unsigned long long id)
{
	return opened ? steam_downloads_ae_removal_result((uint64_t)id) : -1;
}

void ae_steam_client_collection_stop(unsigned long long const *ids, int count)
{
	uint64_t list[64];
	int index;

	for (index = 0; opened && ids && index < count && index < 64; index++)
		list[index] = (uint64_t)ids[index];
	if (opened)
		steam_downloads_ae_collection_stop(list, index);
}

int ae_steam_client_collection_item(unsigned long long id, struct ae_steam_collection_item *out)
{
	struct steam_ae_collection_item item;
	int known;

	memset(out, 0, sizeof(*out));
	out->id = id;
	if (!opened)
		return 0;
	known = steam_downloads_ae_collection_item((uint64_t)id, &item);
	out->size = item.size;
	snprintf(out->title, sizeof(out->title), "%s", item.title);
	out->known = item.known;
	out->failed = item.failed;
	out->recorded = item.recorded;
	out->queued = item.queued;
	out->getting = item.getting;
	out->percent = item.percent;
	out->outdated = item.outdated;
	return known;
}

int ae_steam_client_collection_picture(unsigned long long id, unsigned int *pixels)
{
	return opened ? steam_downloads_ae_collection_picture((uint64_t)id, (uint32_t *)pixels) : 0;
}

int ae_steam_client_picture(unsigned long long *key, unsigned int *pixels)
{
	uint64_t item = 0;
	int side;

	*key = 0;
	if (!opened)
		return 0;
	side = steam_downloads_picture(&item, (uint32_t *)pixels);
	*key = side ? (unsigned long long)item : 0;
	return item ? side : 0;
}

#endif
