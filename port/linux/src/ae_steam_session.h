/*
AE_STEAM_SESSION.H

Whether the Steam client's session file (steam/session.txt, steam_downloads.c's session_save) holds a kept sign-in:
an account and a sealed token. Pure: stdio only (unit test: port/linux/tests/ae_steam_session_test.c). The token
itself is not opened, so the system's key store is not asked and no connection is made.
*/

#ifndef AE_STEAM_SESSION_H
#define AE_STEAM_SESSION_H

/* 1 when the file at path holds both an account and a sealed token, 0 when it does not, or is missing */
int ae_steam_session_file_kept(char const *path);

#endif
