#include <stdio.h>
#include "ae_settings_gates_rules.h"

static int failures;
#define CHECK(c) do { if (!(c)) { printf("FAIL %s:%d %s\n", __FILE__, __LINE__, #c); failures++; } } while (0)

int main(void)
{
	/* MARK PING SOUND: on and audible plays; off, or a muted menu volume, does not */
	CHECK(ae_mark_ping_plays(1, 1.0f));
	CHECK(ae_mark_ping_plays(1, 0.2f));
	CHECK(!ae_mark_ping_plays(0, 1.0f));
	CHECK(!ae_mark_ping_plays(1, 0.0f));
	CHECK(!ae_mark_ping_plays(0, 0.0f));

	/* VEHICLE CAMERA RECENTER on (the default): an offset clears as it always did, none is left alone */
	CHECK(ae_vehicle_camera_clears_offset(1, 0, 0.5f, 0.0f));
	CHECK(ae_vehicle_camera_clears_offset(1, 0, 0.0f, -0.3f));
	CHECK(!ae_vehicle_camera_clears_offset(1, 0, 0.0f, 0.0f));
	/* off: it stays, whatever the offset... */
	CHECK(!ae_vehicle_camera_clears_offset(0, 0, 0.5f, 0.3f));
	CHECK(!ae_vehicle_camera_clears_offset(0, 0, 0.0f, 0.0f));
	/* ...except where the view takes no orbit (a passenger's, over the shoulder) */
	CHECK(ae_vehicle_camera_clears_offset(0, 1, 0.5f, 0.0f));
	CHECK(!ae_vehicle_camera_clears_offset(0, 1, 0.0f, 0.0f));
	/* a change of seat clears it with the setting off only */
	CHECK(ae_vehicle_camera_clears_on_new_seat(0));
	CHECK(!ae_vehicle_camera_clears_on_new_seat(1));

	if (!failures)
		printf("ae_settings_gates_rules_test: ok\n");
	return failures ? 1 : 0;
}
