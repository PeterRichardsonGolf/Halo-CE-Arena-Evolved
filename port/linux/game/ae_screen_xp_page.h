/*
AE_SCREEN_XP_PAGE.H

The post-game XP page: one full-screen page after every game (rc12).
Title SERVICE XP (a Firefight game or a campaign level: Content Evolved's lines and his service ladder) or CAREER XP (a multiplayer game:
AE's lines and its career ladder), the game in a line, the player, the XP lines counting up one after another (600 ms hold, 400 ms a
line), the total, and the rank panel: the ladder's name, the rank's picture, a bar of what the player had and what this game gave,
the XP to go and the next rank, and the lifetime columns. A rank up plays one beat in the panel at the count's end. A skips the count,
then continues; Y opens PVE CAREER (his game) or CAREER (a multiplayer game); B does nothing; a click is A; REDUCE MOTION shows
the end state at once.

Log: "ae xp page: open (<kind>, <n> lines, +<xp>)", "ae xp page: skipped", "ae xp page: rank up beat", "ae xp page: continue".
*/

#ifndef AE_SCREEN_XP_PAGE_H
#define AE_SCREEN_XP_PAGE_H

struct ae_xp_page_data;

/* opens the page for this data; on_continue (may be NULL) is called after A closes it. 0 when it did not open (one is up) */
int ae_screen_xp_page_open(struct ae_xp_page_data const *data, void (*on_continue)(void));
/* one page for several local players (split screen): each seat's own page in its own pane (data.view / views / spans: the game's place of
   that player's view), its own A and Y; the page goes when every seat has gone on. count 1 .. 4 */
int ae_screen_xp_page_open_seats(struct ae_xp_page_data const *seats, int count, void (*on_continue)(void));
int ae_screen_xp_page_up(void);
void ae_screen_xp_page_close(void);
/* DEV MODE: the next page that opens is in its end state (the count over, the beat played), or 700 ms into its beat (in_beat) */
void ae_screen_xp_page_stage_settled(int in_beat);

#endif
