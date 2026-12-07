/* CUSTOM HUD's rules (port/linux/game/ae_custom_hud_rules.c): what a tag is, which group yields, the stock table's lookup */
#include <stdio.h>
#include <string.h>

#include "ae_custom_hud_rules.h"

static int failures;
#define CHECK(c) do { if (!(c)) { printf("FAIL %s:%d %s\n", __FILE__, __LINE__, #c); failures++; } } while (0)

enum { OWN = AE_CUSTOM_HUD_KIND_AE_OWN, STOCK = AE_CUSTOM_HUD_KIND_STOCK, CUSTOM = AE_CUSTOM_HUD_KIND_CUSTOM };

int main(void)
{
	static const char *const table[] = { "ui\\hud\\assault rifle", "ui\\hud\\cyborg", "ui\\hud\\frag grenade" };

	/* what a tag is: a pack's own even when listed, then the stock table's, else a custom one */
	CHECK(ae_custom_hud_kind(1, 1) == OWN && ae_custom_hud_kind(1, 0) == OWN);
	CHECK(ae_custom_hud_kind(0, 1) == STOCK);
	CHECK(ae_custom_hud_kind(0, 0) == CUSTOM);
	CHECK(!strcmp(ae_custom_hud_kind_name(OWN), "ae") && !strcmp(ae_custom_hud_kind_name(STOCK), "stock") &&
		!strcmp(ae_custom_hud_kind_name(CUSTOM), "custom"));
	/* the setting's text */
	CHECK(ae_custom_hud_mode("custom") == AE_CUSTOM_HUD_CUSTOM_ONLY && ae_custom_hud_mode("always") == AE_CUSTOM_HUD_ALWAYS);
	CHECK(ae_custom_hud_mode("off") == AE_CUSTOM_HUD_OFF && ae_custom_hud_mode("") == AE_CUSTOM_HUD_OFF &&
		ae_custom_hud_mode(NULL) == AE_CUSTOM_HUD_OFF && ae_custom_hud_mode("nonsense") == AE_CUSTOM_HUD_OFF);
	/* OFF: never */
	CHECK(!ae_custom_hud_yields(AE_CUSTOM_HUD_OFF, 1, CUSTOM, CUSTOM));
	/* CUSTOM ONLY: a group yields when one of its tags is a custom one */
	CHECK(ae_custom_hud_yields(AE_CUSTOM_HUD_CUSTOM_ONLY, 1, CUSTOM, STOCK));
	CHECK(!ae_custom_hud_yields(AE_CUSTOM_HUD_CUSTOM_ONLY, 1, STOCK, STOCK));
	CHECK(ae_custom_hud_yields(AE_CUSTOM_HUD_CUSTOM_ONLY, 1, OWN, CUSTOM));
	CHECK(!ae_custom_hud_yields(AE_CUSTOM_HUD_CUSTOM_ONLY, 1, OWN, OWN));
	/* ARMS: either tag custom => the group yields (weapon custom + grenade stock, the reverse), both stock => AE's, whatever
	the order the two halves are asked in */
	CHECK(ae_custom_hud_yields(AE_CUSTOM_HUD_CUSTOM_ONLY, 1, CUSTOM, STOCK) && ae_custom_hud_yields(AE_CUSTOM_HUD_CUSTOM_ONLY, 1, STOCK, CUSTOM));
	CHECK(!ae_custom_hud_yields(AE_CUSTOM_HUD_CUSTOM_ONLY, 1, STOCK, STOCK));
	CHECK(ae_custom_hud_arms_kind(CUSTOM, STOCK) == CUSTOM && ae_custom_hud_arms_kind(STOCK, CUSTOM) == CUSTOM);
	CHECK(ae_custom_hud_arms_kind(STOCK, STOCK) == STOCK && ae_custom_hud_arms_kind(OWN, STOCK) == STOCK);
	CHECK(ae_custom_hud_arms_kind(OWN, OWN) == OWN && ae_custom_hud_arms_kind(CUSTOM, OWN) == CUSTOM);
	/* ALWAYS: whenever a tag is not Arena Evolved's own */
	CHECK(ae_custom_hud_yields(AE_CUSTOM_HUD_ALWAYS, 1, STOCK, STOCK));
	CHECK(!ae_custom_hud_yields(AE_CUSTOM_HUD_ALWAYS, 1, OWN, OWN));
	CHECK(ae_custom_hud_yields(AE_CUSTOM_HUD_ALWAYS, 1, OWN, STOCK));
	/* the AE HUD is not drawn: nothing yields */
	CHECK(!ae_custom_hud_yields(AE_CUSTOM_HUD_ALWAYS, 0, CUSTOM, CUSTOM) && !ae_custom_hud_yields(AE_CUSTOM_HUD_CUSTOM_ONLY, 0, CUSTOM, STOCK));
	/* the table: case and the slash's direction do not matter */
	CHECK(ae_custom_hud_listed(table, 3, "ui\\hud\\cyborg") && ae_custom_hud_listed(table, 3, "UI/HUD/Assault Rifle"));
	CHECK(ae_custom_hud_listed(table, 3, "ui\\hud\\frag grenade"));
	CHECK(!ae_custom_hud_listed(table, 3, "ui\\hud\\cyborg2") && !ae_custom_hud_listed(table, 3, "ui\\hud\\") &&
		!ae_custom_hud_listed(table, 0, "ui\\hud\\cyborg") && !ae_custom_hud_listed(NULL, 3, "x") &&
		!ae_custom_hud_listed(table, 3, NULL));
	{
		char text[8];

		ae_custom_hud_path_normalised("UI/Hud/Long Name", text, sizeof(text));
		CHECK(!strcmp(text, "ui\\hud\\"));
	}
	if (failures)
	{
		printf("%d failure(s)\n", failures);
		return 1;
	}
	printf("ae_custom_hud_rules: ok\n");
	return 0;
}
