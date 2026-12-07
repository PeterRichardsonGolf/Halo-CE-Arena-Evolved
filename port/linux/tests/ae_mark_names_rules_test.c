/* ae_mark_names_rules_test.c: the word a mark calls an item by. */
#include <stdio.h>
#include <wchar.h>

#include "ae_mark_names_rules.h"

static int failures;
#define CHECK(c) do { if (!(c)) { printf("FAIL %s:%d %s\n", __FILE__, __LINE__, #c); failures++; } } while (0)

static int is(wchar_t const *text, wchar_t const *want)
{
	return !wcscmp(text, want);
}

int main(void)
{
	wchar_t out[40];

	/* a stock name: the tag's own, as before (the multiplayer word dropped, the players' own words) */
	CHECK(ae_mark_name_choose("sniper rifle", NULL, AE_MARK_NAME_WEAPON, out, 40) == 1 && is(out, L"SNIPER RIFLE"));
	CHECK(ae_mark_name_choose("mp_ball", NULL, AE_MARK_NAME_WEAPON, out, 40) == 1 && is(out, L"ODDBALL"));
	CHECK(ae_mark_name_choose("gravity rifle", L"Picked up the thing", AE_MARK_NAME_WEAPON, out, 40) == 1 && is(out, L"FUEL ROD GUN"));
	CHECK(ae_mark_name_choose("flame_thrower_mp", NULL, AE_MARK_NAME_WEAPON, out, 40) == 1 && is(out, L"FLAME THROWER"));
	/* a scrambled name: the pickup message's words (a, an, the, or no article) */
	CHECK(ae_mark_name_choose("=VM@SYM", L"Picked up a beam rifle", AE_MARK_NAME_WEAPON, out, 40) == 2 && is(out, L"BEAM RIFLE"));
	CHECK(ae_mark_name_choose("=VM@SYM", L"Picked up an energy sword.", AE_MARK_NAME_WEAPON, out, 40) == 2 && is(out, L"ENERGY SWORD"));
	CHECK(ae_mark_name_choose("=VM@SYM", L"picked up the Battle Rifle!", AE_MARK_NAME_WEAPON, out, 40) == 2 && is(out, L"BATTLE RIFLE"));
	CHECK(ae_mark_name_choose("=VM@SYM", L"Picked up needler", AE_MARK_NAME_WEAPON, out, 40) == 2 && is(out, L"NEEDLER"));
	CHECK(ae_mark_name_choose("=VM@SYM", L"Beam rifle", AE_MARK_NAME_WEAPON, out, 40) == 2 && is(out, L"BEAM RIFLE"));
	/* protected_<n> reads as scrambled whatever its letters */
	CHECK(!ae_mark_name_readable("protected_12") && ae_mark_name_readable("beam rifle") && !ae_mark_name_readable("=VM@SYM"));
	CHECK(ae_mark_name_choose("protected_12", NULL, AE_MARK_NAME_VEHICLE, out, 40) == 3 && is(out, L"VEHICLE"));
	CHECK(ae_mark_name_choose("protected_12", L"Picked up a beam rifle", AE_MARK_NAME_WEAPON, out, 40) == 2);
	/* no pickup text, or one that is no name: the kind's word */
	CHECK(ae_mark_name_choose("=VM@SYM", L"", AE_MARK_NAME_WEAPON, out, 40) == 3 && is(out, L"WEAPON"));
	CHECK(ae_mark_name_choose("=VM@SYM", NULL, AE_MARK_NAME_GRENADES, out, 40) == 3 && is(out, L"GRENADES"));
	CHECK(ae_mark_name_choose(NULL, L"Picked up a <rounds>", AE_MARK_NAME_POWER_UP, out, 40) == 3 && is(out, L"POWER UP"));
	CHECK(ae_mark_name_choose("=VM@SYM", L"Picked up a ", AE_MARK_NAME_WEAPON, out, 40) == 3 && is(out, L"WEAPON"));
	/* a scrambled pickup text is not shown either */
	CHECK(ae_mark_name_choose("=VM@SYM", L"Picked up a =vm@sym", AE_MARK_NAME_WEAPON, out, 40) == 3);
	/* the buffer's end */
	CHECK(ae_mark_name_choose("sniper rifle", NULL, AE_MARK_NAME_WEAPON, out, 6) == 1 && is(out, L"SNIPE"));
	if (failures)
		printf("%d failures\n", failures);
	return failures != 0;
}
