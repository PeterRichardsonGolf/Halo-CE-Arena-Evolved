/*
AE_RESTART.H

Starting the game again where the port's execv cannot (port_config.c platform_restart): Windows starts the game's own program with the
command line it was started with and quits this one by the normal exit path; macOS, Android and the browser quit it, so the choice that
asked for the restart applies at the next start. Returns 1 when the game is going away.
*/

#ifndef AE_RESTART_H
#define AE_RESTART_H

int ae_restart_other(void);

#endif
