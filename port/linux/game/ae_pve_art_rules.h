/*
AE_PVE_ART_RULES.H

The nameplate picture's size and the pixel conversions the art uses. Pure.
*/

#ifndef AE_PVE_ART_RULES_H
#define AE_PVE_ART_RULES_H

enum
{
	/* a nameplate drawn into pixels: his motifs sit at fixed pixel offsets from the plate edges (up to 56 from the right); the picture is 6:1 like the card's top */
	AE_PVE_ART_PLATE_W = 388,
	AE_PVE_ART_PLATE_H = 64,
	AE_PVE_ART_SIDE = 128
};

/* a pixel 0xAARRGGBB laid over under (the same type), straight alpha; the result opaque only where either was */
unsigned int ae_pve_art_over(unsigned int under, unsigned int over);
/* 0xAARRGGBB to bytes r, g, b, a (what ae_draw_image_load takes) */
void ae_pve_art_to_rgba(unsigned int argb, unsigned char *out4);

#endif
