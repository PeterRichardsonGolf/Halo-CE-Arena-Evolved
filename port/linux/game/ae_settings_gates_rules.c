/*
AE_SETTINGS_GATES_RULES.C

See ae_settings_gates_rules.h.
*/

#include "ae_settings_gates_rules.h"

int ae_mark_ping_plays(int setting_on, float menu_volume)
{
	return setting_on != 0 && menu_volume > 0.0f;
}

int ae_vehicle_camera_clears_offset(int setting_on, int forced, float yaw, float pitch)
{
	return (setting_on != 0 || forced != 0) && (yaw != 0.0f || pitch != 0.0f);
}

int ae_vehicle_camera_clears_on_new_seat(int setting_on)
{
	return setting_on == 0;
}
