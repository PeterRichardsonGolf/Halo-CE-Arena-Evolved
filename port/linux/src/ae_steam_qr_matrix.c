/*
AE_STEAM_QR_MATRIX.C

ae_steam_qr_matrix.h. The encoder is built into this unit under names of its own: not every build that has the Steam
client links port/third_party/qrcodegen's object, and those that do have it as it is. Only in a build with the client
(HALO_STEAM_CLIENT): the others have no use of it.
*/

#if defined(HALO_STEAM_CLIENT)

#include "ae_steam_qr_matrix.h"

#define qrcodegen_calcSegmentBufferSize ae_steam_qrcodegen_calcSegmentBufferSize
#define qrcodegen_encodeBinary ae_steam_qrcodegen_encodeBinary
#define qrcodegen_encodeSegments ae_steam_qrcodegen_encodeSegments
#define qrcodegen_encodeSegmentsAdvanced ae_steam_qrcodegen_encodeSegmentsAdvanced
#define qrcodegen_encodeText ae_steam_qrcodegen_encodeText
#define qrcodegen_getModule ae_steam_qrcodegen_getModule
#define qrcodegen_getSize ae_steam_qrcodegen_getSize
#define qrcodegen_isAlphanumeric ae_steam_qrcodegen_isAlphanumeric
#define qrcodegen_isNumeric ae_steam_qrcodegen_isNumeric
#define qrcodegen_makeAlphanumeric ae_steam_qrcodegen_makeAlphanumeric
#define qrcodegen_makeBytes ae_steam_qrcodegen_makeBytes
#define qrcodegen_makeEci ae_steam_qrcodegen_makeEci
#define qrcodegen_makeNumeric ae_steam_qrcodegen_makeNumeric
#include "../../third_party/qrcodegen/qrcodegen.c"

typedef char ae_steam_qr_buffer_fits[AE_STEAM_QR_BUFFER >= qrcodegen_BUFFER_LEN_FOR_VERSION(AE_STEAM_QR_VERSION) ? 1 : -1];

int ae_steam_qr_encode(char const *text, unsigned char *code)
{
	unsigned char scratch[qrcodegen_BUFFER_LEN_FOR_VERSION(AE_STEAM_QR_VERSION)];

	if (!text || !text[0] || !qrcodegen_encodeText(text, scratch, code, qrcodegen_Ecc_MEDIUM, qrcodegen_VERSION_MIN,
		AE_STEAM_QR_VERSION, qrcodegen_Mask_AUTO, true))
	{
		code[0] = 0;
		return 0;
	}
	return qrcodegen_getSize(code);
}

int ae_steam_qr_side(unsigned char const *code)
{
	return code[0] ? qrcodegen_getSize(code) : 0;
}

int ae_steam_qr_module(unsigned char const *code, int x, int y)
{
	int side = ae_steam_qr_side(code);

	return side && x >= 0 && y >= 0 && x < side && y < side && qrcodegen_getModule(code, x, y);
}

#endif
