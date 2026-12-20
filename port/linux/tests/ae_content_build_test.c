/* ae_content_build.h: a build CI did not number shows and sends Content Evolved's build; a numbered one keeps its own */
#include <stdio.h>
#include "ae_content_build.h"

static int failures;
#define CHECK(c) do { if (!(c)) { printf("FAIL %s\n", #c); failures++; } } while (0)

int main(void)
{
	CHECK(AE_CONTENT_EVOLVED_BUILD == 154);
	CHECK(ae_content_build_number(0) == 154);
	CHECK(ae_content_build_number(-1) == 154);
	CHECK(ae_content_build_number(200) == 200);
	/* negative check: the constant is not what a numbered build gets */
	CHECK(ae_content_build_number(7) != AE_CONTENT_EVOLVED_BUILD);
	return failures ? 1 : 0;
}
