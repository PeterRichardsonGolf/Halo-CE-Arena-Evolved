/* ae_pve_xp_card_rules.c: ae_pve_xp_card_rules.h. */

#include "ae_pve_xp_card_rules.h"

int ae_pve_xp_card_action(int action)
{
	if (action == AE_ACTION_ACCEPT || action == AE_ACTION_START)
		return AE_PVE_XP_CARD_FINISH_THEN_CLOSE;
	if (action == AE_ACTION_BACK)
		return AE_PVE_XP_CARD_CLOSE;
	return AE_PVE_XP_CARD_NONE;
}
