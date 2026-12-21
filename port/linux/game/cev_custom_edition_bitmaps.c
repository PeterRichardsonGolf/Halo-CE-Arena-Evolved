/*
CEV_CUSTOM_EDITION_BITMAPS.C

The Custom Edition copy of custom_edition_bitmaps.c (cev/), under its prefixed names.
*/

#include "cev/cev_names.h"

#include "cseries.h"

/* (the texture cache's format conversion, and the renderer's note of a bitmap's channel order, which this build
answers in cev_glue.c) */
long bitmap_format_to_d3d_format(short format, word flags);
void halo_custom_edition_texels_register(void const *texels, unsigned char channel_order, int normalized);
#include "cev/custom_edition_bitmaps.c"
