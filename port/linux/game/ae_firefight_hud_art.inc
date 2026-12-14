/*
AE_FIREFIGHT_HUD_ART.INC

Included at the end of firefight_hud.c (an AE hook). It reaches his statics for AE's menus (ae_pve_art.h): the rank pictures and the
emblem as pixels, composed by his own routines, and the card of a game just left, taken from him once. It draws nothing and changes
nothing of his.
*/

#include "ae_pve_art.h"

int ae_pve_art_rank_pixels(int kind, int index, unsigned int *argb128)
{
	unsigned char const *pictures = ff_rank_icons();
	unsigned char const *picture;
	int count = kind == 0 ? FIREFIGHT_SERVICE_RANKS : FIREFIGHT_SERVICE_TOURS, each;

	if (!pictures || index < 0 || index >= count)
		return 0;
	picture = pictures + (size_t)(kind == 0 ? FIREFIGHT_SERVICE_TOURS + index : index) * (size_t)FF_RANK_ICON_BYTES;
	for (each = 0; each < FF_ICON_HI_DIM * FF_ICON_HI_DIM; each++)
		argb128[each] = (unsigned int)ff_read_u32(picture + each * 4);
	return 1;
}

int ae_pve_art_emblem_pixels(struct firefight_emblem_info const *emblem, unsigned int *argb128)
{
	struct ff_icon_scratch *scratch = ff_icon_scratch();
	int each;

	if (!scratch || !emblem || emblem->foreground < 0)
		return 0;
	ff_emblem_compose(scratch, emblem, _firefight_emblem_part_whole);
	for (each = 0; each < FF_ICON_HI_DIM * FF_ICON_HI_DIM; each++)
		argb128[each] = (unsigned int)scratch->pixels128[each];
	return 1;
}

int ae_pve_xp_exit_take(struct firefight_postgame_xp_summary *out)
{
	if (!ff_xp_exit.pending)
		return 0;
	*out = ff_xp_summary;
	ff_xp_exit.pending = FALSE;
	return 1;
}
