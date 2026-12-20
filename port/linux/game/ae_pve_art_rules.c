/* ae_pve_art_rules.c: ae_pve_art_rules.h. */

#include "ae_pve_art_rules.h"

unsigned int ae_pve_art_over(unsigned int under, unsigned int over)
{
	unsigned int oa = over >> 24, ua = under >> 24, shift, out_a, out = 0;

	if (oa == 255 || ua == 0)
		return oa == 0 ? under : over;
	if (oa == 0)
		return under;
	out_a = oa + ua * (255 - oa) / 255;
	for (shift = 0; shift <= 16; shift += 8)
	{
		unsigned int o = (over >> shift) & 255, u = (under >> shift) & 255;
		unsigned int value = out_a ? (o * oa * 255 + u * ua * (255 - oa) + out_a * 127) / (out_a * 255) : 0;

		out |= (value > 255 ? 255 : value) << shift;
	}
	return out | (out_a << 24);
}

void ae_pve_art_to_rgba(unsigned int argb, unsigned char *out4)
{
	out4[0] = (unsigned char)(argb >> 16);
	out4[1] = (unsigned char)(argb >> 8);
	out4[2] = (unsigned char)argb;
	out4[3] = (unsigned char)(argb >> 24);
}
