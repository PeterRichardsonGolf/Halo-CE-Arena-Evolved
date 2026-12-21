#ifndef __AE_GLUE_VEHICLE_CAMERA_H__
#define __AE_GLUE_VEHICLE_CAMERA_H__

/*
AE_GLUE_VEHICLE_CAMERA.H

What the AE hook line of the vehicle camera's free look calls in following_camera.c (ae_hooks.txt lists it).
*/

/* (following_camera.c, where the free look's offset is cleared once the orbit is let go) whether to clear it: always when forced (a passenger's or the
over-the-shoulder view takes no orbit), else that player's display.vehicle_camera_recenter (VEHICLE CAMERA RECENTER on VIEW, each player's own; on by default, as Halo) and an offset to clear */
int ae_vehicle_camera_recenters(short local_player_index, int forced, float yaw, float pitch);
/* (following_camera.c, where the camera meets another seat or vehicle) clears the free look's offset when the setting
is off, so that the view starts behind the new seat */
void ae_vehicle_camera_new_seat(short local_player_index, float *yaw, float *pitch);

#endif
