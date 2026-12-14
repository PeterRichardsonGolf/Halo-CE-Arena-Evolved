/*
AE_TICK_HEALTH.H

The tail of a dedicated server's health line (server_director.c, once a minute): the frame rate kept against the target,
the slow frames, each thread's CPU and the cgroup's CPU throttling. Only a dedicated server (halo --server) has it; a
player hosting from the menus gets the line it had. server.tick_health turns it off.
*/

#ifndef AE_TICK_HEALTH_H
#define AE_TICK_HEALTH_H

/* server_mode.c's pace_frame: a frame's work took work_ms (below 0: none yet) with target_hz asked for */
void ae_tick_health_frame(double work_ms, long target_hz);

/* the health line's tail (a leading space; "" when off or not a dedicated server) for the minute since the last call;
the counts start again */
void ae_tick_health_text(char *out, int size);

#endif
