/* ae_pve_xp_card_rules_test.c: what an input does to his XP card under AE's menus. */
#include <stdio.h>

#include "ae_pve_xp_card_rules.h"

static int failures;
#define CHECK(c) do { if (!(c)) { printf("FAIL %s:%d %s\n", __FILE__, __LINE__, #c); failures++; } } while (0)

int main(void)
{
	CHECK(ae_pve_xp_card_action(AE_ACTION_ACCEPT) == AE_PVE_XP_CARD_FINISH_THEN_CLOSE);
	CHECK(ae_pve_xp_card_action(AE_ACTION_START) == AE_PVE_XP_CARD_FINISH_THEN_CLOSE);
	CHECK(ae_pve_xp_card_action(AE_ACTION_BACK) == AE_PVE_XP_CARD_CLOSE);
	CHECK(ae_pve_xp_card_action(AE_ACTION_UP) == AE_PVE_XP_CARD_NONE && ae_pve_xp_card_action(AE_ACTION_X) == AE_PVE_XP_CARD_NONE);
	if (failures)
		printf("%d failures\n", failures);
	return failures != 0;
}
