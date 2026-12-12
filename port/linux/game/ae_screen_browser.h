/*
AE_SCREEN_BROWSER.H

AE's SERVER BROWSER and LAN GAMES (ae_screen_browser.c; the 0.3.7 menus): the internet's games or this network's, one
joined and its lobby opened. Opened from AE's MULTIPLAYER.
*/

#ifndef __AE_SCREEN_BROWSER_H
#define __AE_SCREEN_BROWSER_H

enum { AE_BROWSER_INTERNET, AE_BROWSER_LAN };

/* whether this build has the kind (SERVER BROWSER needs the game browser: configure.py --game-browser) */
int ae_screen_browser_available(int kind);
/* opens the kind over the stack (the LAN searched, or the game list's listings followed, while it is open); 0 when
the build lacks it or the stack is full */
int ae_screen_browser_open(int kind);
/* DEV MODE's `menu browser demo [empty|full]`: SERVER BROWSER on five made-up games and made-up SAVED / RECENT lists that are never
written (mode 1: SAVED two, RECENT two; 2: both empty; 3: SAVED full); the folds still follow the profile */
int ae_screen_browser_open_demo(int mode);
/* (0.7.8) closes it wherever it is on the stack: the game has left its main menu (a join that went into a game in
progress left it under the game) */
void ae_screen_browser_close(void);

#endif
