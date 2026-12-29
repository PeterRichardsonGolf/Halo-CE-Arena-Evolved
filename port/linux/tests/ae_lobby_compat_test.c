#include <stdio.h>
#include <string.h>
#include "../include/halo_port_limits.h"

static int failures;
#define CHECK(c) do { if (!(c)) { printf("FAIL %s:%d %s\n", __FILE__, __LINE__, #c); failures++; } } while (0)

int main(void)
{
	unsigned int flag = HALO_PORT_ADVERTISED_DISTRIBUTED_FLAG;
	unsigned int minimum = HALO_PORT_NETWORK_VERSION_MINIMUM, maximum = HALO_PORT_NETWORK_VERSION_MAXIMUM;
	unsigned int floor = HALO_PORT_NETWORK_VERSION_OLDEST, version;

	/* a host below this build's version (Arena Evolved 0.3.9 to 0.4.3 and OpenCE build-268 to 281 are 38; OpenCE main past build-256 is 36, ChupathingyCE 0.8.0f's range up to 37; Arena Evolved 0.3.5 to 0.3.8, OpenCE build-244 to 256 and ChupathingyCE 0.8
	are 32; Arena Evolved 0.3.0-beta to 0.3.4-beta, OpenCE build-206 to 237 and
	ChupathingyCE 0.7.5 are 29, OpenCE build-242 31; Arena Evolved 0.2.3-beta to 0.2.5-beta and OpenCE build-201 to 205 are 28,
	OpenCE build-189 to 200, ChupathingyCE 0.7.3e and DamnationCE 0.3.41 27, DamnationCE 0.3.40 and OpenCE
	build-184 to 188 26, Arena Evolved 0.2.2-beta and OpenCE build-169 to 183 25, the published 0.2.0-beta and
	ChupathingyCE 0.7.1e 24, 0.1.0-beta 20) is refused, though inside the range */
	CHECK(floor == 43 && HALO_PORT_NETWORK_VERSION == 46 && HALO_PORT_NETWORK_VERSION_ADVERTISED == 44 && minimum <= floor && floor <= maximum);
	CHECK(!halo_port_advertised_joinable(38, flag, minimum, maximum));
	CHECK(!halo_port_advertised_joinable(36, flag, minimum, maximum));
	CHECK(!halo_port_advertised_joinable(37, flag, minimum, maximum));
	CHECK(!halo_port_advertised_joinable(32, flag, minimum, maximum));
	CHECK(!halo_port_advertised_joinable(33, flag, minimum, maximum));
	CHECK(!halo_port_advertised_joinable(35, flag, minimum, maximum));
	CHECK(halo_port_advertised_join_state(32, flag, minimum, maximum) == HALO_PORT_JOIN_HOST_OLDER);
	CHECK(!halo_port_advertised_joinable(29, flag, minimum, maximum));
	CHECK(!halo_port_advertised_joinable(30, flag, minimum, maximum));
	CHECK(!halo_port_advertised_joinable(31, flag, minimum, maximum));
	CHECK(halo_port_advertised_join_state(29, flag, minimum, maximum) == HALO_PORT_JOIN_HOST_OLDER);
	CHECK(!halo_port_advertised_joinable(25, flag, minimum, maximum));
	CHECK(!halo_port_advertised_joinable(26, flag, minimum, maximum));
	CHECK(!halo_port_advertised_joinable(27, flag, minimum, maximum));
	CHECK(!halo_port_advertised_joinable(28, flag, minimum, maximum));
	CHECK(halo_port_advertised_join_state(28, flag, minimum, maximum) == HALO_PORT_JOIN_HOST_OLDER);
	CHECK(halo_port_advertised_join_state(26, flag, minimum, maximum) == HALO_PORT_JOIN_HOST_OLDER);
	CHECK(halo_port_advertised_join_state(27, flag, minimum, maximum) == HALO_PORT_JOIN_HOST_OLDER);
	for (version = 0; version < floor; version++)
		CHECK(!halo_port_advertised_joinable(version, flag, minimum, maximum));
	/* this build's own version and a newer one inside the range: joined; beyond the range, or off the distributed
	netcode: not */
	CHECK(halo_port_advertised_joinable(floor, flag, minimum, maximum));
	CHECK(halo_port_advertised_joinable(floor, flag | 0x02, minimum, maximum));
	CHECK(!halo_port_advertised_joinable(floor, 0, minimum, maximum));
	CHECK(!halo_port_advertised_joinable(maximum + 1, flag, minimum, maximum));
	CHECK(halo_port_advertised_joinable(floor + 1, flag, minimum, floor + 1));
	/* the range this build plays with: 43 to 46, and on an MCC map's game 44 to 46; a join request says the host's version
	when it is older and in the range, else this build's */
	CHECK(HALO_PORT_NETWORK_VERSION_PLAYS(43, 0) && HALO_PORT_NETWORK_VERSION_PLAYS(44, 0));
	CHECK(!HALO_PORT_NETWORK_VERSION_PLAYS(42, 0) && HALO_PORT_NETWORK_VERSION_PLAYS(45, 0) && HALO_PORT_NETWORK_VERSION_PLAYS(46, 0) && !HALO_PORT_NETWORK_VERSION_PLAYS(47, 0));
	CHECK(!HALO_PORT_NETWORK_VERSION_PLAYS(43, 1) && HALO_PORT_NETWORK_VERSION_PLAYS(44, 1) && HALO_PORT_NETWORK_VERSION_PLAYS(45, 1));
	CHECK(halo_port_advertised_joinable(46, flag, minimum, maximum) && !halo_port_advertised_joinable(47, flag, minimum, maximum));
	CHECK(halo_port_advertised_joinable(43, flag, minimum, maximum) && !halo_port_advertised_joinable(42, flag, minimum, maximum));
	CHECK(halo_port_join_version_to_say(43, 0) == 43 && halo_port_join_version_to_say(44, 0) == 44);
	CHECK(halo_port_join_version_to_say(42, 0) == 46 && halo_port_join_version_to_say(45, 0) == 45 && halo_port_join_version_to_say(46, 0) == 46);
	/* a join by address knows no version of its host: it says one that hosts of 44, 45 and 46 take, on an MCC map too;
	this machine's own game is always told this build's */
	CHECK(halo_port_join_version_to_say(0, 0) == HALO_PORT_NETWORK_VERSION_ADVERTISED);
	CHECK(halo_port_join_version_to_say(0, 0) <= 44 && HALO_PORT_NETWORK_VERSION_PLAYS(halo_port_join_version_to_say(0, 0), 1));
	CHECK(halo_port_join_version_to_say(0, 1) == 46 && halo_port_join_version_to_say(44, 1) == 46);
	/* a legacy table's wider minimum cannot lift a host under the floor */
	CHECK(!halo_port_advertised_joinable(floor - 1, flag, floor - 1, maximum));
	/* the game lists' rows: joined exactly where the test above joins, and the reason otherwise (a row is dimmed and
	says it: browser_screen.c, menu_functions.c) */
	for (version = 0; version <= maximum + 3; version++)
	{
		unsigned int flags;

		for (flags = 0; flags < 4; flags++)
		{
			int state = halo_port_advertised_join_state(version, flags, minimum, maximum);

			CHECK((state == HALO_PORT_JOIN_OK) == (halo_port_advertised_joinable(version, flags, minimum, maximum) != 0));
			CHECK((halo_port_join_reason_format(state, version) == NULL) == (state == HALO_PORT_JOIN_OK));
			if (version < floor)
				CHECK(state == HALO_PORT_JOIN_HOST_OLDER);
			else if (version > maximum)
				CHECK(state == HALO_PORT_JOIN_HOST_NEWER);
			else
				CHECK(state == ((flags & flag) ? HALO_PORT_JOIN_OK : HALO_PORT_JOIN_HOST_LOCKSTEP));
		}
	}
	/* (the published 0.2.0-beta and ChupathingyCE 0.7.1e, 24: the host updates; a host one past this build: this game) */
	{
		char text[64];

		CHECK(halo_port_advertised_join_state(24, flag, minimum, maximum) == HALO_PORT_JOIN_HOST_OLDER);
		snprintf(text, sizeof(text), halo_port_join_reason_format(HALO_PORT_JOIN_HOST_OLDER, 24), 24u);
		CHECK(!strcmp(text, "HOST NEEDS TO UPDATE (VERSION 24)"));
		snprintf(text, sizeof(text), halo_port_join_reason_format(HALO_PORT_JOIN_HOST_NEWER, maximum + 1), maximum + 1);
		CHECK(!strncmp(text, "UPDATE THIS GAME TO JOIN", 24));
		/* a legacy table's wider range: a host inside it and under the floor still must update, one over it is newer */
		CHECK(halo_port_advertised_join_state(floor - 1, flag, floor - 1, floor + 1) == HALO_PORT_JOIN_HOST_OLDER);
		CHECK(halo_port_advertised_join_state(floor + 2, flag, floor - 1, floor + 1) == HALO_PORT_JOIN_HOST_NEWER);
	}
	/* a host that advertises no version (0, built before there was one): must update, the reason without a number */
	{
		char text[64];

		CHECK(halo_port_advertised_join_state(0, 0, minimum, maximum) == HALO_PORT_JOIN_HOST_OLDER);
		CHECK(halo_port_advertised_join_state(0, flag, minimum, maximum) == HALO_PORT_JOIN_HOST_OLDER);
		snprintf(text, sizeof(text), halo_port_join_reason_format(HALO_PORT_JOIN_HOST_OLDER, 0), 0u);
		CHECK(!strcmp(text, "HOST NEEDS TO UPDATE"));
		CHECK(!strchr(text, '0'));
	}
	/* a game list's version field: digits within 16 bits, or none (never narrowed: "-1" is not 65535, "65561" not
	25) */
	CHECK(halo_port_listed_version("25") == 25 && halo_port_listed_version("0") == 0);
	CHECK(halo_port_listed_version(" 24\r\n") == 24 && halo_port_listed_version("65535") == 65535);
	CHECK(halo_port_listed_version("-1") == -1 && halo_port_listed_version("65536") == -1);
	CHECK(halo_port_listed_version("65561") == -1 && halo_port_listed_version("99999999999999999999") == -1);
	CHECK(halo_port_listed_version("") == -1 && halo_port_listed_version("25x") == -1);
	CHECK(halo_port_listed_version("+25") == -1 && halo_port_listed_version("2 5") == -1);
	/* a full game list: hosts this build does not join never push out those it does. A list of 4 places fed newer
	hosts first, as the list server may order them: every joinable game after them is still kept */
	{
		enum { PLACES = 4, FED = 10 };
		/* (1: its host is joined) the first six are not, then four that are */
		static unsigned char const fed[FED] = { 0, 0, 0, 0, 0, 0, 1, 1, 1, 0 };
		unsigned char unjoinable[PLACES];
		int kept[PLACES], count = 0, index, joinable_kept = 0;

		for (index = 0; index < FED; index++)
		{
			int place = halo_port_listed_place(unjoinable, count, PLACES, fed[index]);

			CHECK(place >= -1 && place <= count && place < PLACES);
			/* (room: the next place, whatever the host) */
			CHECK(count >= PLACES || place == count);
			if (place < 0)
				continue;
			kept[place] = index;
			unjoinable[place] = (unsigned char)!fed[index];
			if (place == count)
				count++;
		}
		for (index = 0; index < count; index++)
			joinable_kept += fed[kept[index]];
		CHECK(count == PLACES && joinable_kept == 3);
		/* (full of joinable games: nothing more goes in, joined or not; an unjoinable one never replaces anything) */
		memset(unjoinable, 0, sizeof(unjoinable));
		CHECK(halo_port_listed_place(unjoinable, PLACES, PLACES, 1) == -1);
		CHECK(halo_port_listed_place(unjoinable, PLACES, PLACES, 0) == -1);
		unjoinable[1] = unjoinable[2] = 1;
		CHECK(halo_port_listed_place(unjoinable, PLACES, PLACES, 0) == -1);
		CHECK(halo_port_listed_place(unjoinable, PLACES, PLACES, 1) == 2);
	}
	if (!failures)
		printf("ae_lobby_compat_test: ok\n");
	return failures ? 1 : 0;
}
