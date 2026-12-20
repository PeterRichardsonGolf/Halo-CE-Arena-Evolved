/*
AE_SCREEN_PVE_CAREER.H

PVE CAREER (rc12; the approved design, mockups 30-33): Content Evolved's side of the player's career in AE's menus. Four sections
(LB / RB step them): FIREFIGHT (the ten maps' best score and the best game's detail), CAMPAIGN (the ten missions' best difficulty),
ACHIEVEMENTS (his list, in folders) and CHALLENGES (his daily and weekly campaign and Firefight ones). The player card on the right:
the player's nameplate theme as he draws it, the emblem, the name, the service rank with its insignia and tour shield, and the rank bar.
It reads his data through his public functions and writes none. Opens from CAREER (RT) and from the XP page (Y).

Log: "ae pve career: open (player <n>, <section>)", "ae pve career: section <name>", "ae pve career: closed".
*/

#ifndef AE_SCREEN_PVE_CAREER_H
#define AE_SCREEN_PVE_CAREER_H

/* opens it for a local player 0 .. 3; sample: DEV MODE's made-up records (nonzero) instead of the profile's. 0 when it did not open */
int ae_screen_pve_career_open(short local_player, int sample);
/* the section it opens on (0 .. 3), for DEV MODE */
void ae_screen_pve_career_section(int section);
void ae_screen_pve_career_close(void);

#endif
