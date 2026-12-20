/*
AE_GLUE_VEHICLE_CAMERA.C

See ae_glue_vehicle_camera.h. The rule is ae_settings_gates_rules.c's.
*/

#include "../src/ae_config_players.h"
#include "../src/port_config.h"
#include "ae_glue_vehicle_camera.h"
#include "ae_settings_gates_rules.h"

int ae_vehicle_camera_recenters(short local_player_index, int forced, float yaw, float pitch)
{
	return ae_vehicle_camera_clears_offset(ae_config_player_boolean(local_player_index, "display.vehicle_camera_recenter"), forced, yaw, pitch);
}

void ae_vehicle_camera_new_seat(short local_player_index, float *yaw, float *pitch)
{
	if (ae_vehicle_camera_clears_on_new_seat(ae_config_player_boolean(local_player_index, "display.vehicle_camera_recenter")))
		*yaw = *pitch = 0.0f;
}
