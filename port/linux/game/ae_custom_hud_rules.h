/*
AE_CUSTOM_HUD_RULES.H

CUSTOM HUD (display.custom_hud), multiplayer games with HUD STYLE AE: whether a map's own unit, weapon and grenade HUD
draws in place of Arena Evolved's two panel groups (shield + health, ammo + grenades). Pure rules: what a tag is
(Arena Evolved's own, the stock game's, a custom one) and which group yields to the map's HUD for the setting.
*/

#ifndef __AE_CUSTOM_HUD_RULES_H
#define __AE_CUSTOM_HUD_RULES_H

/* the setting's values: "off", "custom" (CUSTOM ONLY), "always" */
enum { AE_CUSTOM_HUD_OFF, AE_CUSTOM_HUD_CUSTOM_ONLY, AE_CUSTOM_HUD_ALWAYS };
/* what a HUD tag is. A group with no tag to ask about is asked with AE_CUSTOM_HUD_KIND_AE_OWN: it never yields */
enum { AE_CUSTOM_HUD_KIND_AE_OWN, AE_CUSTOM_HUD_KIND_STOCK, AE_CUSTOM_HUD_KIND_CUSTOM };
/* the two groups: UNIT (the shield and health group, the unit's HUD), ARMS (the ammo and grenade group, the weapon's
HUD and the grenade's together) */
enum { AE_CUSTOM_HUD_UNIT, AE_CUSTOM_HUD_ARMS };

/* the value of the setting's text; anything unknown reads OFF */
int ae_custom_hud_mode(const char *text);
/* a tag is Arena Evolved's own when a weapon pack made it (whether or not its path is the stock game's), the stock
game's when its path is in the stock table, a custom one otherwise */
int ae_custom_hud_kind(int pack_own, int stock_listed);
const char *ae_custom_hud_kind_name(int kind);
/* whether the map's own HUD draws in place of the group, for tags kind_a and kind_b (the two tags of ARMS; UNIT's one
tag is given twice). Never when the AE HUD is not drawn (hud_ae 0). CUSTOM ONLY: when a tag is a custom one. ALWAYS:
when a tag is not Arena Evolved's own */
int ae_custom_hud_yields(int mode, int hud_ae, int kind_a, int kind_b);
/* the kind of the ARMS group as a whole, from its weapon HUD's and its grenade HUD's: custom when either is custom, else the
stock game's when either is, else Arena Evolved's own (the group's name in the log, the pair's) */
int ae_custom_hud_arms_kind(int weapon_kind, int grenade_kind);
/* a tag path as the stock table keeps it: lower case, backslashes */
void ae_custom_hud_path_normalised(const char *path, char *text, int size);
/* whether a path is in a sorted table of normalised paths (case and slash direction aside) */
int ae_custom_hud_listed(const char *const *table, int count, const char *path);

#endif
