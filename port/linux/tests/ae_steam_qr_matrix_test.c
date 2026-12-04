/* ae_steam_qr_matrix.c: the sign-in address made into a QR code's modules */
#include <stdio.h>
#include <string.h>

#include "ae_steam_qr_matrix.h"

static int failures;
#define CHECK(c) do { if (!(c)) { printf("FAIL %s:%d %s\n", __FILE__, __LINE__, #c); failures++; } } while (0)

int main(void)
{
	unsigned char code[AE_STEAM_QR_BUFFER], again[AE_STEAM_QR_BUFFER];
	char long_text[400];
	int side, x, y, dark = 0;

	memset(code, 0, sizeof(code));
	memset(again, 0, sizeof(again));
	side = ae_steam_qr_encode("https://s.team/q/1/12345678901234567890", code);
	CHECK(side >= 21 && side <= 17 + 4 * AE_STEAM_QR_VERSION && (side - 17) % 4 == 0);
	CHECK(ae_steam_qr_side(code) == side);
	/* the three finder patterns: a dark ring, a light ring, a dark centre */
	CHECK(ae_steam_qr_module(code, 0, 0) && ae_steam_qr_module(code, 6, 0) && ae_steam_qr_module(code, 0, 6) &&
		ae_steam_qr_module(code, 6, 6));
	CHECK(!ae_steam_qr_module(code, 1, 1) && ae_steam_qr_module(code, 3, 3));
	CHECK(ae_steam_qr_module(code, side - 1, 0) && ae_steam_qr_module(code, side - 7, 0) && !ae_steam_qr_module(code, side - 2, 1));
	CHECK(ae_steam_qr_module(code, 0, side - 1) && ae_steam_qr_module(code, 3, side - 4));
	/* outside the code is light */
	CHECK(!ae_steam_qr_module(code, -1, 0) && !ae_steam_qr_module(code, 0, -1) && !ae_steam_qr_module(code, side, 0) &&
		!ae_steam_qr_module(code, 0, side));
	/* not all one colour */
	for (y = 0; y < side; y++)
		for (x = 0; x < side; x++)
			dark += ae_steam_qr_module(code, x, y);
	CHECK(dark > side * side / 5 && dark < side * side * 4 / 5);
	/* the same text, the same modules */
	CHECK(ae_steam_qr_encode("https://s.team/q/1/12345678901234567890", again) == side);
	for (y = 0; y < side; y++)
		for (x = 0; x < side; x++)
			CHECK(ae_steam_qr_module(code, x, y) == ae_steam_qr_module(again, x, y));
	/* another text, another code */
	CHECK(ae_steam_qr_encode("https://s.team/q/1/99", again) > 0);
	/* nothing to make, or too much: no code, and none left over from before */
	CHECK(ae_steam_qr_encode("", code) == 0 && ae_steam_qr_side(code) == 0 && !ae_steam_qr_module(code, 0, 0));
	CHECK(ae_steam_qr_encode(NULL, code) == 0);
	memset(long_text, 'a', sizeof(long_text));
	long_text[sizeof(long_text) - 1] = 0;
	CHECK(ae_steam_qr_encode(long_text, code) == 0 && ae_steam_qr_side(code) == 0);
	/* a buffer never written is no code */
	memset(code, 0, sizeof(code));
	CHECK(ae_steam_qr_side(code) == 0 && !ae_steam_qr_module(code, 3, 3));
	if (failures)
		return 1;
	printf("ok\n");
	return 0;
}
