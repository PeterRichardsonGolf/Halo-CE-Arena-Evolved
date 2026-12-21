/* Arena Evolved's distributed message kinds to and from a machine before network version 46 (port/linux/game/
ae_net_kinds.h): moved between 200-220 and 108-128 for such a machine alone, every other kind as it is, and each
moved one back where it was */
#include <stdio.h>

#include "ae_net_kinds.h"

static int failures;
#define CHECK(c) do { if (!(c)) { printf("FAIL %s:%d %s\n", __FILE__, __LINE__, #c); failures++; } } while (0)

int main(void)
{
	unsigned kind;

	CHECK(AE_NET_KINDS_FIRST == 200 && AE_NET_KINDS_LAST == 220 && AE_NET_KINDS_LEGACY_FIRST == 108);
	CHECK(AE_NET_KINDS_LEGACY_LAST == 128 && AE_NET_KINDS_VERSION == 46);
	/* (the old numbers: mark_up 108, ae_spawners 128) */
	CHECK(ae_net_kind_out(200, 1) == 108 && ae_net_kind_out(220, 1) == 128 && ae_net_kind_out(204, 1) == 112);
	CHECK(ae_net_kind_in(108, 1) == 200 && ae_net_kind_in(128, 1) == 220 && ae_net_kind_in(112, 1) == 204);
	for (kind = 0; kind < 256; kind++)
	{
		/* a machine of version 46 and up: nothing moves */
		CHECK(ae_net_kind_out((unsigned char)kind, 0) == kind && ae_net_kind_in((unsigned char)kind, 0) == kind);
		/* outside the two ranges nothing moves (OpenCE's kinds, Content Evolved's 160-172, the batch) */
		if (kind < 108 || (kind > 128 && kind < 200) || kind > 220)
			CHECK(ae_net_kind_out((unsigned char)kind, 1) == kind && ae_net_kind_in((unsigned char)kind, 1) == kind);
		/* OpenCE's kinds in the old numbers (its lobby, 108 to 112; the shield look, 113): never sent to such a machine */
		if (kind >= 108 && kind <= 128)
			CHECK(ae_net_kind_out((unsigned char)kind, 1) == 0);
		if (kind >= 200 && kind <= 220)
			CHECK(ae_net_kind_in(ae_net_kind_out((unsigned char)kind, 1), 1) == kind);
		if (kind >= 108 && kind <= 128)
			CHECK(ae_net_kind_out(ae_net_kind_in((unsigned char)kind, 1), 1) == kind); /* (heard from it: AE's, sent back as it numbers them) */
	}
	if (failures)
		printf("%d failures\n", failures);
	return failures != 0;
}
