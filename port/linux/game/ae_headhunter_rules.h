/*
AE_HEADHUNTER_RULES.H

Headhunter's HUD as pure rules (port/linux/tests/ae_headhunter_rules_test.c runs them): the host's chat lines read back (which of
them the HUD says itself), and what just happened to a view's player, for the score strip: a delivery, the hills moving, the
game's start. Nothing here knows the engine.

The lines are headhunter.c's (headhunter_carried_text, _delivery_text, _skullamanjaro_text, and its two fixed ones); the formats
they are made with are repeated here, and tools/test_ae_units.py checks that headhunter.c still has each.
*/

#ifndef __AE_HEADHUNTER_RULES_H
#define __AE_HEADHUNTER_RULES_H

#include "ae_pure_types.h"

/* ---------- the host's lines */

enum ae_hh_line
{
	AE_HH_LINE_OTHER,			/* not one of Headhunter's */
	AE_HH_LINE_CARRIED,			/* "You have 9 skulls" */
	AE_HH_LINE_MOVED,			/* "Destination moved!" */
	AE_HH_LINE_START,			/* "Headhunter: bring the skulls of the dead to a hill" */
	AE_HH_LINE_DELIVERY,		/* "Name scored 4 skulls for Red (17/25)" */
	AE_HH_LINE_SKULLAMANJARO	/* "Name earned a Skullamanjaro! (12 at once)" */
};

#define AE_HH_NAME 32

/* what a notice is; a delivery's and a Skullamanjaro's player name (as the host wrote it) and skulls go to name (AE_HH_NAME) and
skulls. A name may hold any words: the last place the rest of the line fits is where it ends */
enum ae_hh_line ae_hh_line_read(char const *text, char name[AE_HH_NAME], long *skulls);

/* a delivery that ends the game ("(26/25)"): its line stays, as the strip goes with the game */
boolean ae_hh_line_wins(char const *text);

/* ---------- what just happened */

enum ae_hh_event { AE_HH_NONE, AE_HH_DELIVERED, AE_HH_MOVED, AE_HH_START };

/* game ticks */
#define AE_HH_DELIVERED_TICKS 60
#define AE_HH_FADE_TICKS 9
#define AE_HH_MOVED_TICKS 75
#define AE_HH_START_TICKS 180
/* the hills a game starts with come in over its first moments: no move is told in them */
#define AE_HH_SETTLE_TICKS 60
/* no step for this long (another game, a stall): what changed meanwhile is not news */
#define AE_HH_GAP_TICKS 60

struct ae_hh_track
{
	boolean primed;
	long player;			/* whose it is */
	long last;				/* the last step's tick */
	long began;				/* the tick this game's play began (the first step of it) */
	boolean fresh;			/* began with a game (its start, or this player's joining it), not after a gap */
	long score;
	unsigned long hills;
	long delivered, delivered_at;
	long told;				/* of those, the skulls the host's line told and the score has yet to show */
	long moved_at;
};

/* each frame while the game is played (not its countdown): now the game's tick, the player, their own score in skulls, the
hills in play as one number */
void ae_hh_track_step(struct ae_hh_track *track, long now, long player, long own_score, unsigned long hills);
/* the host's line told the player's own delivery: a joined machine may have the score later, or in parts */
void ae_hh_track_told(struct ae_hh_track *track, long now, long skulls);
/* the event to show at now (a delivery before a move before the start), the skulls delivered, and the ticks it still has */
enum ae_hh_event ae_hh_track_event(struct ae_hh_track const *track, long now, long *delivered, long *ticks_left);
/* hill numbers as one number, whatever their order */
unsigned long ae_hh_hills_mark(long const *hill_ids, long count);

#endif /* __AE_HEADHUNTER_RULES_H */
