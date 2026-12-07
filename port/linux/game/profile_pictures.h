/*
PROFILE_PICTURES.H

A Tag Injector profile's pictures (profile_pictures.c): what players see of
it before they download it, besides its maps and its tags' count.

- Taken in the firing range (firing_range.c), opened with the profile from
  its PICTURES list (TAKE PICTURES): the shots it needs taken by themselves,
  one of its weapons' benches if it has weapons and one of its AI's lines if
  it has AI, from above at an angle, nothing drawn over them. Then a panel
  asks USE THESE (the game goes back to the Tag Injector, at the profile's
  PICTURES) or TAKE MORE (the player walks the range unarmed, picking
  nothing up; fire or action takes the view as a picture, and the panel
  asks again).
- Each picture a PNG file of PROFILE_PICTURE_WIDTH by PROFILE_PICTURE_HEIGHT
  (the frame's middle, 16 by 9) in the data folder's tag_pictures, named by
  its hash (32 hex digits: the first 16 bytes of its BLAKE2b-512, as the
  server checks it). A profile's own (by its id, tag_pictures/<id>.txt): the
  pictures taken of it, each with the set of tags the profile had then (one
  taken before its tags changed is OLD, and can still be chosen), up to
  PROFILE_PICTURES_CHOSEN chosen, and those the server has.
- Its chosen pictures are sent to the server once it is published
  (tag_publish.c's tick: POST /tag-profiles/:id/pictures, then each picture
  the server lacks); a profile's published pictures (their hashes, from the
  server's lists: a creator profile's, a profile's instructions) are
  downloaded into tag_pictures as they are asked for.
- Publishing a profile with tags to picture and none chosen, or one whose
  tags were added or taken out since its pictures, opens its PICTURES list
  to ask (once for each set of tags): pictures are not needed to publish.
*/

#ifndef __PROFILE_PICTURES_H
#define __PROFILE_PICTURES_H
#pragma once

#include "cseries.h"

/* ---------- constants */

enum
{
	PROFILE_PICTURE_WIDTH = 384,
	PROFILE_PICTURE_HEIGHT = 216,
	/* chosen for a profile, at most, and kept of it to choose from */
	PROFILE_PICTURES_CHOSEN = 4,
	PROFILE_PICTURES_KEPT = 24,
	/* a picture's hash, as text */
	PROFILE_PICTURE_HASH_LENGTH = 32,
	PROFILE_PICTURE_HASH_SIZE = PROFILE_PICTURE_HASH_LENGTH + 1,
};

/* what a profile has to be pictured (the shots TAKE PICTURES makes) */
enum
{
	_profile_pictures_kind_weapons,
	_profile_pictures_kind_ai,
	NUMBER_OF_PROFILE_PICTURES_KINDS
};

/* ---------- prototypes/PROFILE_PICTURES.C */

/* (tag_injector_tick, tag_publish_tick) the sending of chosen pictures and
the downloading of published ones */
void profile_pictures_tick(void);

/* ---- a profile's own pictures (the Tag Injector's PICTURES list) */

/* the shots a profile needs (one for weapons, one for AI: 0 to 2), and
whether it has each kind (kinds: NUMBER_OF_PROFILE_PICTURES_KINDS) */
short profile_pictures_required(long profile, boolean *kinds);
/* the pictures taken of it, newest first: their count, and of each its
hash, whether it is chosen and whether it is old (taken of other tags) */
short profile_pictures_count(long profile);
boolean profile_pictures_get(long profile, short index, char const **hash, boolean *chosen, boolean *old);
short profile_pictures_chosen_count(long profile);
/* a picture chosen, or not (FALSE: PROFILE_PICTURES_CHOSEN are already) */
boolean profile_pictures_choose(long profile, short index);
/* the pictures not chosen let go */
short profile_pictures_delete_unchosen(long profile);
/* the server's: what it has of the chosen (TRUE when it has them all),
and (a downloaded profile) the owner's published pictures */
boolean profile_pictures_uploaded(long profile);
short profile_pictures_server_count(long profile);
char const *profile_pictures_server_hash(long profile, short index);
/* (tag_rebuild.c) a downloaded profile's published pictures, as its
instructions name them */
void profile_pictures_server_set(char const *profile_id, char const *const *hashes, short count);
/* (tag_rebuild.c) the player's own profile made again on this install: its
published pictures its own again, chosen and sent already (downloaded) */
void profile_pictures_adopt(long profile, char const *const *hashes, short count);
/* (MAKE A COPY) the copy given the original's pictures (a downloaded one's:
its owner's published), so it is not asked for new ones until its tags change */
void profile_pictures_copy(char const *from_id, long profile);

/* whether its PICTURES list is to ask for pictures (published, with tags
to picture, and none chosen; or its tags added or taken out since its
pictures, not asked yet for these tags): what to say, then noted as asked */
boolean profile_pictures_ask(long profile, char *text, short size);

/* the picture shown over the Tag Injector's preview (a hash; NULL for
none), and its bitmap (ui_widget.c's tag_preview widget) */
void profile_pictures_menu_show(char const *hash);
struct bitmap_data *profile_pictures_menu_picture(void);

/* ---- published pictures (the creator profile's card) */

/* a picture of a profile's (its id) wanted: its bitmap once downloaded
and read (NULL until then, or when it cannot be had) */
struct bitmap_data *profile_pictures_bitmap(char const *profile_id, char const *hash);

/* ---- TAKE PICTURES: the firing range */

/* the range asked for with the profile (its folder), to take its
pictures: FALSE when it cannot be (the caller starts the range) */
boolean profile_pictures_session_begin(long profile);
/* whether the range is taking pictures (the session's), and whether its
panel (USE THESE / TAKE MORE) is up */
boolean profile_pictures_session_active(void);
boolean profile_pictures_panel_shown(void);
/* (the main menu, just opened) the profile the game left the Tag Injector
for, to open its PICTURES list at: its folder's name, once; FALSE for none */
boolean profile_pictures_return_take(char *folder, short size);

/* main.c's: the camera of a shot being taken (NULL: the player's) */
struct observer_result const *profile_pictures_camera(void);
/* interface.c's and first_person_weapons.c's: nothing drawn over the
frame (a picture is being taken, or its camera is the shot's) */
boolean profile_pictures_hiding(void);
/* interface.c's: the panel, over the game */
void profile_pictures_draw(void);
/* players.c's, before a player's controls are given its unit: none while
the panel is up or a shot's camera is; action takes a picture (TAKE MORE) */
struct unit_control_data;
void profile_pictures_player_control(long unit_index, struct unit_control_data *control);
/* ui_widget.c's: a click at a point of the 640x480 screen; whether it was
on the panel's buttons */
boolean profile_pictures_click(short x, short y);

/* ---------- the renderers' (map_pictures.c hands them on) */

int profile_pictures_capture_wanted(void);
void profile_pictures_capture_take(unsigned char const *pixels, unsigned long width, unsigned long height,
	unsigned long pitch, int bgra);

#endif
