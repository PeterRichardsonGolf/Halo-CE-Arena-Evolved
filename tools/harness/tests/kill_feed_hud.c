/* A burst of other players' deaths must leave the viewer's own lines alone. */
#include "harness.h"
#include <limits.h>
#include <wchar.h>

typedef unsigned short word;
#define NUMBEROF(a) (sizeof(a) / sizeof((a)[0]))
#define ustrncpy wcsncpy
#include "messages.inc"

struct hud_messaging_datum_definition
{
	struct hud_message_definition messages[NUMBER_OF_HUD_MESSAGES_PER_DATUM];
	boolean leave_first_line_blank;
};
static struct
{
	struct hud_messaging_datum_definition message_data[2];
	byte magic_number;
} globals, *hud_messaging_globals = &globals;

static long tick;
static long game_time_get(void) { return tick; }

/* (Arena Evolved's hooks: with no feed line in the list the oldest line's slot, as the game chooses) */
static boolean ae_hud_message_new_is_feed;
static void ae_test_capture_hud(wchar_t const *text) {}
static struct hud_message_definition *ae_hud_message_slot(struct hud_messaging_datum_definition *datum, boolean new_is_feed)
{
	struct hud_message_definition *oldest = &datum->messages[0];
	int index;

	for (index = 1; index < NUMBER_OF_HUD_MESSAGES_PER_DATUM; index++)
	{
		if (datum->messages[index].time < oldest->time)
			oldest = &datum->messages[index];
	}
	return oldest;
}

#include "under_test.inc"

int main(int argc, char **argv)
{
	struct hud_message_definition *lines = globals.message_data[0].messages;
	int players = atoi(argv[1]);

	hud_print_message(0, L"Pickup");
	lines[0].item_definition_index = 10;
	tick++;
	hud_print_message(0, L"Your kill");
	for (tick = 2; tick < players; tick++)
		hud_print_kill_feed_message(0, L"Other kill");
	CHECK(lines[0].item_definition_index == 10 && !wcscmp(lines[0].text, L"Pickup"), "lost pickup");
	CHECK(!wcscmp(lines[1].text, L"Your kill"), "lost personal message");
	CHECK(!wcscmp(lines[2].text, L"Other kill"), "no feed");
	hud_print_kill_feed_message(1, L"Second viewer");
	CHECK(globals.message_data[1].messages[0].valid, "one full HUD blocked another");
	lines[0].valid = FALSE;
	hud_print_kill_feed_message(0, L"Next kill");
	CHECK(!wcscmp(lines[0].text, L"Next kill"), "feed did not resume after expiry");
	hud_print_message(0, L"Your death");
	CHECK(!wcscmp(lines[1].text, L"Your death"), "ordinary messages no longer replace the oldest");
	return 0;
}
