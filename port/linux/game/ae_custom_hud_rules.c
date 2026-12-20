/*
AE_CUSTOM_HUD_RULES.C

CUSTOM HUD's rules (ae_custom_hud_rules.h).
*/

#include <ctype.h>
#include <string.h>

#include "ae_custom_hud_rules.h"

int ae_custom_hud_mode(const char *text)
{
	if (text && !strcmp(text, "custom"))
		return AE_CUSTOM_HUD_CUSTOM_ONLY;
	if (text && !strcmp(text, "always"))
		return AE_CUSTOM_HUD_ALWAYS;
	return AE_CUSTOM_HUD_OFF;
}

int ae_custom_hud_kind(int pack_own, int stock_listed)
{
	if (pack_own)
		return AE_CUSTOM_HUD_KIND_AE_OWN;
	return stock_listed ? AE_CUSTOM_HUD_KIND_STOCK : AE_CUSTOM_HUD_KIND_CUSTOM;
}

const char *ae_custom_hud_kind_name(int kind)
{
	return kind == AE_CUSTOM_HUD_KIND_AE_OWN ? "ae" : kind == AE_CUSTOM_HUD_KIND_STOCK ? "stock" : "custom";
}

static int yields_for(int mode, int kind)
{
	if (mode == AE_CUSTOM_HUD_ALWAYS)
		return kind != AE_CUSTOM_HUD_KIND_AE_OWN;
	if (mode == AE_CUSTOM_HUD_CUSTOM_ONLY)
		return kind == AE_CUSTOM_HUD_KIND_CUSTOM;
	return 0;
}

int ae_custom_hud_yields(int mode, int hud_ae, int kind_a, int kind_b)
{
	return hud_ae && (yields_for(mode, kind_a) || yields_for(mode, kind_b));
}

int ae_custom_hud_arms_kind(int weapon_kind, int grenade_kind)
{
	if (weapon_kind == AE_CUSTOM_HUD_KIND_CUSTOM || grenade_kind == AE_CUSTOM_HUD_KIND_CUSTOM)
		return AE_CUSTOM_HUD_KIND_CUSTOM;
	if (weapon_kind == AE_CUSTOM_HUD_KIND_STOCK || grenade_kind == AE_CUSTOM_HUD_KIND_STOCK)
		return AE_CUSTOM_HUD_KIND_STOCK;
	return AE_CUSTOM_HUD_KIND_AE_OWN;
}

void ae_custom_hud_path_normalised(const char *path, char *text, int size)
{
	int at = 0;

	if (size <= 0)
		return;
	for (; path && *path && at < size - 1; path++)
		text[at++] = *path == '/' ? '\\' : (char)tolower((unsigned char)*path);
	text[at] = 0;
}

int ae_custom_hud_listed(const char *const *table, int count, const char *path)
{
	char text[256];
	int low = 0, high = count - 1;

	if (!table || count <= 0 || !path)
		return 0;
	ae_custom_hud_path_normalised(path, text, sizeof(text));
	while (low <= high)
	{
		int middle = (low + high) / 2, order = strcmp(text, table[middle]);

		if (!order)
			return 1;
		if (order < 0)
			high = middle - 1;
		else
			low = middle + 1;
	}
	return 0;
}
