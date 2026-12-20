/*
AE_STEAM_QR_MATRIX.H

A QR code's modules for a sign-in address (Project Nayuki's encoder, port/third_party/qrcodegen, MIT): the whole code
kept in a buffer of AE_STEAM_QR_BUFFER bytes.
*/

#ifndef AE_STEAM_QR_MATRIX_H
#define AE_STEAM_QR_MATRIX_H

enum
{
	/* the largest code made: version 10, 57 modules a side */
	AE_STEAM_QR_VERSION = 10,
	AE_STEAM_QR_BUFFER = 512
};

/* the code of text (medium error correction) into code; its side in modules, or 0 when it does not fit */
int ae_steam_qr_encode(char const *text, unsigned char *code);
/* the side of a code made (0: none), and whether the module at x, y (from the top left) is dark (0 outside) */
int ae_steam_qr_side(unsigned char const *code);
int ae_steam_qr_module(unsigned char const *code, int x, int y);

#endif
