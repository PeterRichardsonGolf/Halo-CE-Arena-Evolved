/*
AE_REPLAY_THEATER.H

What the Theater's lines and dev commands read of, and tell, Content Evolved's replay playback (network_replay_playback.c, which includes
ae_replay_theater.inc at the foot of its drawing: the state is its file's own statics). The playback keeps its controls (the pad's and the
keyboard's, read in its idle) and its cameras; AE's Theater draws the lines over the view (ae_theater_strip.c) in its place.
*/

#ifndef AE_REPLAY_THEATER_H
#define AE_REPLAY_THEATER_H

/* the views Y goes round, in the playback's order */
enum
{
	AE_REPLAY_VIEW_BEHIND,
	AE_REPLAY_VIEW_EYES,
	AE_REPLAY_VIEW_FREE,
	AE_REPLAY_VIEW_CINEMATIC,
	AE_REPLAY_VIEWS
};

/* the player's name: the playback's names are 12 wide, in capitals here */
#define AE_REPLAY_PLAYER_TEXT 16

struct ae_replay_theater_state
{
	/* a replay plays (its game is loaded: nothing to draw while it loads) */
	int playing;
	int loading;
	/* AE's lines are drawn over it: a controller or keyboard on a replay's file (a touchscreen's boxes, the host's live watching and a
	map's explore Theater are drawn by the playback itself) */
	int lines;
	/* the clock: the second it is at, the length, and the speed asked for in percent (0 at the pause speed) */
	long position_seconds;
	long length_seconds;
	long speed_percent;
	/* the pause menu is up; B hid the lines; Back is held (the scores are drawn by the playback); the replay is over; a campaign
	cutscene has the view */
	int paused;
	int hidden;
	int scores;
	int ended;
	int cutscene;
	/* the hints' bars are on (network.replay_hints, the pause menu's Y turns them) */
	int hints;
	/* the level loaded with other tags than the recording's */
	int tags_differ;
	/* the view (AE_REPLAY_VIEW_*) and whether the free camera tracks the player */
	int view;
	int tracking;
	/* the player watched: their number from 1 and their name in capitals (number 0: none, or the free camera that does not track) */
	long player_number;
	char player[AE_REPLAY_PLAYER_TEXT];
	/* a client's recording's other player through their eyes: the host's updates of them, smoothed */
	int smoothed;
	/* a seek plays to its second (a held frame under the card): the second, and how much of the way is played, 0 to 1 */
	int seeking;
	long seek_target_seconds;
	float seek_progress;
};

/* (network_replay.c, DEV MODE `replay keep`) the recording being written is kept even if it ends under 15 seconds; 0 when none is written */
unsigned char network_replay_keep_short(void);

/* (network_replay_playback.c) the replay's game is being loaded */
unsigned char network_replay_playback_starting(void);

/* the playback's state; all zero when none plays */
void ae_replay_theater_read(struct ae_replay_theater_state *state);

/* whether the playback leaves its own lines to AE's (network_replay_playback_draw) */
int ae_replay_theater_draws(void);

/* (DEV MODE `replay ...`) the playback's controls, as the buttons do them. Each returns 1 when done, else 0 with why in a line
(into why, of size bytes; may be NULL) */
int ae_replay_theater_pause(int paused, char *why, long size);
int ae_replay_theater_speed(long percent, char *why, long size);
int ae_replay_theater_view(int view, char *why, long size);
/* the player's eyes: their name (any case) or their number from 1 */
int ae_replay_theater_eyes(char const *player, char *why, long size);
/* to a second of the game, from the start: on from here played fast to it, back by the keyframe before it */
int ae_replay_theater_seek(long seconds, char *why, long size);
/* leaves the replay, as the pause menu's B does */
int ae_replay_theater_leave(char *why, long size);
/* a line: what plays, where, through whom, at what speed */
void ae_replay_theater_status(char *text, long size);

#endif
