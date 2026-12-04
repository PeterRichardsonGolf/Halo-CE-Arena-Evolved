#ifndef MCC_HUD_DRAW_H
#define MCC_HUD_DRAW_H

#include "cseries.h"
#include "math/real_math.h"

struct bitmap_data;
struct hud_placement_definition;
struct hud_absolute_placement_definition;
struct icon_hud_element_definition;

/* MCC conversion owns this value in native placement padding. */
#define MCC_HUD_NATIVE_FRAME 0x4D53

/* Neutral for every non-MCC cache. No native or CE tag is rewritten. */
real mcc_hud_canvas_scale(void);
real mcc_hud_bitmap_scale(long bitmap_group_index);
/* the weapon HUD being drawn (NULL after): whether it is imported */
void mcc_hud_foreign_begin(void const *definition);
real mcc_hud_foreign_bitmap_scale(void const *placement, struct bitmap_data const *bitmap);
boolean mcc_hud_digits_on_canvas(void const *bitmap_group);
void mcc_hud_mask_begin(struct bitmap_data const *bitmap);
void mcc_hud_mask_end(void);
void mcc_hud_mask_transform(struct bitmap_data const *bitmap,
    real_vector2d *size,real_vector2d *texture_scale);
boolean mcc_hud_icon_draw(long bitmap_group_index, struct bitmap_data const *bitmap,
    real_rectangle2d const *clip, rectangle2d *cursor, pixel32 color,
    struct icon_hud_element_definition const *icon, boolean menu);
void mcc_hud_glyphs_dispose(void);
/* a weapon pack's HUD placed on an MCC map: the crosshairs and overlays that use the map's (high-resolution) bitmaps
get the scale the map's own HUDs have; own(tag) is TRUE for the pack's own bitmaps, left as they are */
struct weapon_hud_interface_definition;
void mcc_hud_pack_weapon_scale(struct weapon_hud_interface_definition *hud, boolean (*own)(long tag_index));
void mcc_hud_view_begin(long unit_index);
void mcc_hud_view_end(void);
void mcc_hud_weapon_frame_begin(long hud_index);
void mcc_hud_weapon_frame_end(void);
struct hud_absolute_placement_definition const *mcc_hud_child_placement(
    struct hud_absolute_placement_definition const *parent, void const *element,
    struct hud_absolute_placement_definition *storage);

boolean mcc_hud_anchor_point(short anchor, struct hud_placement_definition const *placement,
    struct bitmap_data const *bitmap, real scale, rectangle2d const *window,
    rectangle2d const *viewport, point2d *point);
boolean mcc_hud_anchor_bounds(short anchor, real width, real height, real_rectangle2d *bounds);
boolean mcc_hud_anchor_number(short anchor, real width, real origin, short *cursor);
void mcc_hud_title_bounds(rectangle2d *bounds, short justification, unsigned long flags);
short mcc_terminal_line_height(long font, short height);
boolean mcc_terminal_draw(long font, rectangle2d const *bounds, char const *text);

#endif
