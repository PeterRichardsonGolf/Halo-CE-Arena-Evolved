#include <stdio.h>
#include <string.h>
#include "ae_server_bookmarks.h"

static int failures;
#define CHECK(c) do { if (!(c)) { printf("FAIL %s:%d %s\n", __FILE__, __LINE__, #c); failures++; } } while (0)

static struct ae_bm bm, again;
static char text[AE_BM_TEXT];

static struct ae_bm_entry make(int number)
{
	struct ae_bm_entry entry;

	memset(&entry, 0, sizeof(entry));
	snprintf(entry.id, sizeof(entry.id), "10.0.0.%d:5160", number);
	snprintf(entry.name, sizeof(entry.name), "Server %d", number);
	snprintf(entry.map, sizeof(entry.map), "BLOOD GULCH");
	snprintf(entry.type, sizeof(entry.type), "CTF");
	entry.players = 3;
	entry.maximum = 16;
	entry.when = 1000 + number;
	entry.seen = 2000 + number;
	return entry;
}

int main(void)
{
	struct ae_bm_entry entry, out;
	short shown[AE_BM_RECENT_SHOWN + 5], count;
	int number;

	/* ids: an address, or an invite's first 32 digits; bad ones are refused */
	{
		char id[AE_BM_ID];

		ae_bm_id_make("1.2.3.4:5160", "ffffffffffffffffffffffffffffffff00000000000000000000000000000000", id, sizeof(id));
		CHECK(!strcmp(id, "1.2.3.4:5160"));
		ae_bm_id_make("", "0123456789abcdef0123456789abcdef00000000000000000000000000000000", id, sizeof(id));
		CHECK(!strcmp(id, "key:0123456789abcdef0123456789abcdef"));
		ae_bm_id_make("", "", id, sizeof(id));
		CHECK(!id[0]);
		ae_bm_id_make("a|b", "", id, sizeof(id));
		CHECK(!id[0]);
	}

	/* SAVED: oldest first, a server once, 20 at most */
	ae_bm_init(&bm);
	for (number = 1; number <= AE_BM_SAVED_MAX; number++)
	{
		entry = make(number);
		CHECK(ae_bm_save(&bm, &entry) == AE_BM_DONE);
	}
	CHECK(bm.saved_count == 20 && !strcmp(bm.saved[0].id, "10.0.0.1:5160") && !strcmp(bm.saved[19].id, "10.0.0.20:5160"));
	entry = make(5);
	CHECK(ae_bm_save(&bm, &entry) == AE_BM_NOTHING && bm.saved_count == 20);
	entry = make(21);
	CHECK(ae_bm_save(&bm, &entry) == AE_BM_FULL && bm.saved_count == 20 && ae_bm_saved_find(&bm, entry.id) < 0);
	/* (the 21st refused leaves every place as it was) */
	CHECK(!strcmp(bm.saved[7].id, "10.0.0.8:5160"));
	memset(&entry, 0, sizeof(entry));
	CHECK(ae_bm_save(&bm, &entry) == AE_BM_BAD);

	/* remove: the others keep their order; undo within 5 s puts it back in its place; later is too late */
	CHECK(ae_bm_remove(&bm, "10.0.0.3:5160", 10000) == AE_BM_DONE && bm.saved_count == 19);
	CHECK(!strcmp(bm.saved[2].id, "10.0.0.4:5160") && ae_bm_saved_find(&bm, "10.0.0.3:5160") < 0);
	CHECK(ae_bm_remove(&bm, "10.0.0.3:5160", 10001) == AE_BM_NOTHING);
	CHECK(ae_bm_can_undo(&bm, 10000 + AE_BM_UNDO_MS) && !ae_bm_can_undo(&bm, 10000 + AE_BM_UNDO_MS + 1));
	CHECK(ae_bm_undo(&bm, 10000 + AE_BM_UNDO_MS + 1, &out) == AE_BM_NOTHING && bm.saved_count == 19);
	CHECK(ae_bm_remove(&bm, "10.0.0.3:5160", 10000) == AE_BM_NOTHING);
	CHECK(ae_bm_remove(&bm, "10.0.0.7:5160", 20000) == AE_BM_DONE);
	CHECK(ae_bm_undo(&bm, 24999, &out) == AE_BM_DONE && !strcmp(out.id, "10.0.0.7:5160"));
	CHECK(bm.saved_count == 19 && !strcmp(bm.saved[4].id, "10.0.0.6:5160") && !strcmp(bm.saved[5].id, "10.0.0.7:5160") &&
		!strcmp(bm.saved[6].id, "10.0.0.8:5160"));
	/* an undo is used once; with SAVED full again it is refused and kept */
	CHECK(ae_bm_undo(&bm, 24999, &out) == AE_BM_NOTHING);
	CHECK(ae_bm_remove(&bm, "10.0.0.2:5160", 30000) == AE_BM_DONE);
	entry = make(30);
	CHECK(ae_bm_save(&bm, &entry) == AE_BM_DONE && ae_bm_save(&bm, &(struct ae_bm_entry){ .id = "10.0.0.31:5160" }) != AE_BM_BAD);
	CHECK(bm.saved_count == 20 && ae_bm_undo(&bm, 31000, &out) == AE_BM_FULL && bm.saved_count == 20);
	/* a server saved again by hand: the undo is spent, the entry stays once */
	CHECK(ae_bm_remove(&bm, "10.0.0.30:5160", 40000) == AE_BM_DONE);
	entry = make(30);
	CHECK(ae_bm_save(&bm, &entry) == AE_BM_DONE && ae_bm_undo(&bm, 41000, &out) == AE_BM_NOTHING);
	CHECK(ae_bm_saved_find(&bm, "10.0.0.30:5160") == bm.saved_count - 1);

	/* RECENT: newest first, a repeat moves to the top, 10 kept, 5 shown, none that SAVED holds */
	ae_bm_init(&bm);
	for (number = 1; number <= 12; number++)
	{
		entry = make(number);
		CHECK(ae_bm_recent_add(&bm, &entry) == AE_BM_DONE);
	}
	CHECK(bm.recent_count == AE_BM_RECENT_KEPT && !strcmp(bm.recent[0].id, "10.0.0.12:5160") &&
		!strcmp(bm.recent[9].id, "10.0.0.3:5160"));
	entry = make(5);
	CHECK(ae_bm_recent_add(&bm, &entry) == AE_BM_DONE && bm.recent_count == 10 && !strcmp(bm.recent[0].id, "10.0.0.5:5160") &&
		!strcmp(bm.recent[1].id, "10.0.0.12:5160") && !strcmp(bm.recent[9].id, "10.0.0.3:5160"));
	count = ae_bm_recent_shown(&bm, shown);
	CHECK(count == 5 && shown[0] == 0 && shown[4] == 4);
	entry = make(12);
	CHECK(ae_bm_save(&bm, &entry) == AE_BM_DONE);
	count = ae_bm_recent_shown(&bm, shown);
	CHECK(count == 5 && shown[0] == 0 && shown[1] == 2 && !strcmp(bm.recent[shown[1]].id, "10.0.0.11:5160"));
	memset(&entry, 0, sizeof(entry));
	CHECK(ae_bm_recent_add(&bm, &entry) == AE_BM_BAD && bm.recent_count == 10);

	/* the last-seen values follow a listing; only a shown field says "changed" */
	entry = make(5);
	entry.seen += 100;
	CHECK(!ae_bm_refresh(&bm, &entry));
	entry.players = 9;
	snprintf(entry.name, sizeof(entry.name), "Renamed");
	CHECK(ae_bm_refresh(&bm, &entry) && !strcmp(bm.recent[0].name, "Renamed") && bm.recent[0].players == 9);
	entry = make(12);
	snprintf(entry.map, sizeof(entry.map), "HANG EM HIGH");
	CHECK(ae_bm_refresh(&bm, &entry) && !strcmp(bm.saved[0].map, "HANG EM HIGH"));

	/* per profile: two profiles' stores are two structs and never see each other */
	ae_bm_init(&again);
	CHECK(again.saved_count == 0 && again.recent_count == 0 && bm.saved_count == 1);

	/* the file: through write and read, 7 fields, a '|' or a line end in a name made harmless */
	ae_bm_init(&bm);
	entry = make(1);
	snprintf(entry.name, sizeof(entry.name), "Fri|day\nCTF");
	CHECK(ae_bm_save(&bm, &entry) == AE_BM_DONE && !strchr(bm.saved[0].name, '|') && !strchr(bm.saved[0].name, '\n'));
	entry = make(2);
	CHECK(ae_bm_save(&bm, &entry) == AE_BM_DONE && ae_bm_recent_add(&bm, &entry) == AE_BM_DONE);
	CHECK(ae_bm_write(&bm, text, sizeof(text)) > 0 && strstr(text, "server = 10.0.0.1:5160 | Fri/day CTF | BLOOD GULCH | CTF | 3/16 | 1001 | 2001"));
	CHECK(ae_bm_read(&again, text) && again.saved_count == 2 && again.recent_count == 1 &&
		!strcmp(again.saved[1].id, "10.0.0.2:5160") && again.saved[1].players == 3 && again.saved[1].maximum == 16 &&
		again.saved[1].when == 1002 && again.saved[1].seen == 2002);
	CHECK(ae_bm_write(&bm, text, 20) == -1);
	/* a bad line is dropped, an unknown kind refuses the file whole, an empty file is fine */
	CHECK(ae_bm_read(&again, "server = a|b\nserver = 1.1.1.1:1 | N | M | T | 1/2 | 5 | 6\nserver = x | N | M | T | 1-2 | 5 | 6\n") &&
		again.saved_count == 1);
	CHECK(!ae_bm_read(&again, "favourite = 1.1.1.1:1 | N | M | T | 1/2 | 5 | 6\n") && !again.saved_count);
	CHECK(ae_bm_read(&again, "") && !again.saved_count);
	/* a file over the limits keeps the first 20 SAVED and 10 RECENT, no id twice */
	{
		char big[AE_BM_TEXT * 2];
		int length = 0;

		for (number = 1; number <= 30; number++)
			length += snprintf(big + length, sizeof(big) - (size_t)length, "server = 10.0.0.%d:1 | S | M | T | 1/2 | 5 | 6\n",
				number % 25);
		for (number = 1; number <= 15; number++)
			length += snprintf(big + length, sizeof(big) - (size_t)length, "recent = 10.0.1.%d:1 | R | M | T | 1/2 | 5 | 6\n", number);
		CHECK(ae_bm_read(&again, big) && again.saved_count == 20 && again.recent_count == 10);
	}

	/* ages */
	{
		char age[32];

		ae_bm_age_text(1000, 990, age, sizeof(age));
		CHECK(!strcmp(age, "just now"));
		ae_bm_age_text(10000, 10000 - 600, age, sizeof(age));
		CHECK(!strcmp(age, "10 minutes ago"));
		ae_bm_age_text(100000, 100000 - 7300, age, sizeof(age));
		CHECK(!strcmp(age, "2 hours ago"));
		ae_bm_age_text(1000000, 1000000 - 3 * 86400 - 100, age, sizeof(age));
		CHECK(!strcmp(age, "3 days ago"));
	}

	if (failures) return 1;
	printf("ae_server_bookmarks: ok\n");
	return 0;
}
