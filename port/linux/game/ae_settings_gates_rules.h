#ifndef __AE_SETTINGS_GATES_RULES_H__
#define __AE_SETTINGS_GATES_RULES_H__

/*
AE_SETTINGS_GATES_RULES.H

The rules of three settings that switch a stock behaviour off (plain types, no game state: ae_marks.c and
ae_glue_vehicle_camera.c read the settings and ask these). Defaults (on) keep the stock behaviour.
*/

/* audio.mark_ping (MARK PING SOUND): whether a mark's or call's tone plays: the setting on and a menu sound volume
above zero */
int ae_mark_ping_plays(int setting_on, float menu_volume);

/* display.vehicle_camera_recenter (VEHICLE CAMERA RECENTER): whether a vehicle camera's free-look offset (orbit
yaw, pitch) is cleared on a tick the orbit is not held: when the setting is on, or forced (a passenger's or the
over-the-shoulder view takes no orbit), and an offset is there */
int ae_vehicle_camera_clears_offset(int setting_on, int forced, float yaw, float pitch);

/* the same on a change of seat or vehicle: with the setting off the offset is cleared there (the one way back to
behind the vehicle, as the orbit is no longer cleared on its own); on, the clear above does it as it always did, and
the offset is left alone here */
int ae_vehicle_camera_clears_on_new_seat(int setting_on);

#endif
