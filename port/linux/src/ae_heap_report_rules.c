/*
AE_HEAP_REPORT_RULES.C

See ae_heap_report_rules.h.
*/

#include <stdio.h>

#include "ae_heap_report_rules.h"

int ae_heap_report_pixels_kept(int dedicated_server)
{
	return !dedicated_server;
}

size_t ae_heap_report_largest(size_t largest_free_block, size_t uncarved)
{
	return largest_free_block > uncarved ? largest_free_block : uncarved;
}

size_t ae_heap_report_format(char *out, size_t size, char const *map, int loaded, unsigned long long used_bytes,
	unsigned long free_blocks, unsigned long long largest_bytes)
{
	int length;

	if (!out || !size)
		return 0;
	length = snprintf(out, size, "xbox heap: map %s%s: used %llu MB, free blocks %lu, largest free %llu MB",
		map && map[0] ? map : "(none)", loaded ? "" : " (failed)", used_bytes >> 20, free_blocks, largest_bytes >> 20);
	return length > 0 && (size_t)length < size ? (size_t)length : 0;
}
