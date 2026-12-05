/* ae_heap_report_rules_test.c: a dedicated server holds no MCC texture pixels, a client does; the heap report's line */

#include <stdio.h>
#include <string.h>

#include "ae_heap_report_rules.h"

static int failures;
#define CHECK(c) do { if (!(c)) { printf("FAIL %s:%d %s\n", __FILE__, __LINE__, #c); failures++; } } while (0)

int main(void)
{
	char line[128];
	char tiny[8];
	size_t length;

	CHECK(ae_heap_report_pixels_kept(0));
	CHECK(!ae_heap_report_pixels_kept(1));

	CHECK(ae_heap_report_largest(5, 9) == 9);
	CHECK(ae_heap_report_largest(9, 5) == 9);
	CHECK(ae_heap_report_largest(0, 0) == 0);

	length = ae_heap_report_format(line, sizeof(line), "bloodgulch", 1, 906ULL << 20, 12, (3ULL << 20) + 1000);
	CHECK(length == strlen(line));
	CHECK(!strcmp(line, "xbox heap: map bloodgulch: used 906 MB, free blocks 12, largest free 3 MB"));
	length = ae_heap_report_format(line, sizeof(line), "x", 0, 0, 0, 0);
	CHECK(!strcmp(line, "xbox heap: map x (failed): used 0 MB, free blocks 0, largest free 0 MB"));
	length = ae_heap_report_format(line, sizeof(line), NULL, 1, (1ULL << 20) - 1, 1, 1ULL << 20);
	CHECK(!strcmp(line, "xbox heap: map (none): used 0 MB, free blocks 1, largest free 1 MB"));
	CHECK(ae_heap_report_format(tiny, sizeof(tiny), "bloodgulch", 1, 1, 1, 1) == 0);
	CHECK(ae_heap_report_format(NULL, 10, "a", 1, 1, 1, 1) == 0);
	CHECK(ae_heap_report_format(line, 0, "a", 1, 1, 1, 1) == 0);

	if (failures)
		return 1;
	printf("ae_heap_report_rules_test: ok\n");
	return 0;
}
