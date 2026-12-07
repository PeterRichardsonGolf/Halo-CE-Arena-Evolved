/*
AE_HEAP_REPORT_RULES.H

The rules of the game heap's map-load report and of what a dedicated server keeps of an MCC map's textures (pure: unit
test port/linux/tests/ae_heap_report_rules_test.c).
*/

#ifndef __AE_HEAP_REPORT_RULES_H
#define __AE_HEAP_REPORT_RULES_H

#include <stddef.h>

/* whether a loaded MCC map's converted texture pixels are held: not by a dedicated server, which draws nothing (its
textures keep their converted descriptors and sizes, so the tag data validates and reads as on a client) */
int ae_heap_report_pixels_kept(int dedicated_server);

/* the largest block a request could get: the largest free block, or the heap's room not carved yet, whichever is more */
size_t ae_heap_report_largest(size_t largest_free_block, size_t uncarved);

/* the report's line: "xbox heap: map <name>: used N MB, free blocks N, largest free N MB" (a load that failed says
"failed" after the name); the sizes in whole MB, rounded down; returns the length written (0 when out is too small) */
size_t ae_heap_report_format(char *out, size_t size, char const *map, int loaded, unsigned long long used_bytes,
	unsigned long free_blocks, unsigned long long largest_bytes);

#endif /* __AE_HEAP_REPORT_RULES_H */
