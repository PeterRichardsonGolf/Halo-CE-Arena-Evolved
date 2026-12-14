#include <stdio.h>
#include "ae_coop_solo_rules.h"

static int failures;
#define CHECK(c) do { if (!(c)) { printf("FAIL %s:%d %s\n", __FILE__, __LINE__, #c); failures++; } } while (0)

int main(void)
{
	/* one local human + three squad bots: no remote human */
	int local1[4] = {1, 0, 0, 0}, bot1[4] = {0, 1, 1, 1};
	/* a remote human among them */
	int local2[4] = {1, 0, 0, 0}, bot2[4] = {0, 1, 0, 1};
	/* split screen: two local humans */
	int local3[3] = {1, 1, 0}, bot3[3] = {0, 0, 1};

	CHECK(ae_coop_solo_remote_humans(4, local1, bot1) == 0);
	CHECK(ae_coop_solo_remote_humans(4, local2, bot2) == 1);
	CHECK(ae_coop_solo_remote_humans(3, local3, bot3) == 0);
	CHECK(ae_coop_solo_remote_humans(0, local1, bot1) == 0);

	CHECK(ae_coop_solo_session(1, 1, 0) == 1);
	CHECK(ae_coop_solo_session(1, 2, 0) == 1);
	CHECK(ae_coop_solo_session(1, 1, 1) == 0);
	CHECK(ae_coop_solo_session(1, 0, 0) == 0);
	CHECK(ae_coop_solo_session(0, 1, 0) == 0);
	if (!failures)
		printf("ae_coop_solo_rules_test: ok\n");
	return failures ? 1 : 0;
}
