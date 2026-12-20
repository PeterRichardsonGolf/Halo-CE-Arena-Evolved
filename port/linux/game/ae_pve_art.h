/*
AE_PVE_ART.H

Content Evolved's service-rank art for AE's menus. His insignia, tour shields, emblems and nameplates are drawn by his own code
through the game's quad calls, and AE's screens are drawn over the whole picture afterwards, so his drawing would sit under them.
Here AE asks for the pictures as pixels (ae_firefight_hud_art.inc, an AE hook at the end of firefight_hud.c, composes them with his
own routines) and draws them itself, as an image of its own: the insignia of the rank, the tour's shield, a player's emblem, and
a nameplate theme as he draws it. Menus' thread only.
*/

#ifndef AE_PVE_ART_H
#define AE_PVE_ART_H

#include "ae_pve_art_rules.h"

struct firefight_emblem_info;

/* the pixels (128 x 128, 0xAARRGGBB, row 0 the top) of one rank picture: kind 0 an insignia (index 0 .. 41), kind 1 a tour's shield
   (0 .. 10); 1 when made (his rank pictures file read) */
int ae_pve_art_rank_pixels(int kind, int index, unsigned int *argb128);
/* the pixels of an emblem (128 x 128); 1 when made (not for a player without one) */
int ae_pve_art_emblem_pixels(struct firefight_emblem_info const *emblem, unsigned int *argb128);
/* while a nameplate is made into pixels, his quad call hands its quads here instead of drawing them: 1 when taken */
int ae_pve_art_plate_quad(short x0, short y0, short x1, short y1, unsigned int argb);
/* whether his XP card over the menus is left to AE's page (AE's menus are the ones on) */
int ae_pve_xp_page_owns_card(void);
/* his card's summary when one is waiting (a game just left), taken: 1 and the summary, once */
struct firefight_postgame_xp_summary;
int ae_pve_xp_exit_take(struct firefight_postgame_xp_summary *out);

/* the images, made once and kept until ae_pve_art_forget: the insignia of a rank (0 .. 41) and a tour's shield (0 .. 10), 0 for none */
int ae_pve_art_rank_image(int kind, int index);
/* the picture of a rank (kind 0 an insignia, 1 a tour's shield) cropped to its ink and drawn in proportion inside the box at x, y (width x
   height, left aligned, at the box's top or its bottom), at this opacity */
void ae_pve_art_draw_rank(int kind, int index, float x, float y, float width, float height, int bottom, float alpha);
/* an emblem's image (0: none), kept by the emblem's settings (the last few) */
int ae_pve_art_emblem_image(struct firefight_emblem_info const *emblem);
/* a nameplate theme's image at width x height pixels (ae_pve_art_plate_w / h), the theme (0 .. 9) and the accent colour of the
   first (0xAARRGGBB, 0: the theme's own) */
int ae_pve_art_plate_image(int theme, unsigned int accent);
/* every image let go (the screens call it as they close) */
void ae_pve_art_forget(void);

#endif
