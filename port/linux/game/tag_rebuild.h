/*
TAG_REBUILD.H

A Tag Injector profile made again from its maps (tag_rebuild.c), by the
instructions its owner published (tag_publish.h; api-opence's GET
/tag-profiles/:id): each tag taken out of its map as the owner took it, its
fingerprint checked against the owner's, and its settings and edits theirs.

- The instructions read, the plan: each map the tags come from, and whether
  it is here (that version, in custom_maps or mcc_maps), can be downloaded
  from FractumSeraph's map archive (its size), or is not to be had (an MCC
  map's Workshop item not downloaded, a map of no version known, or none
  the archive has).
- Confirmed (tag_rebuild_confirm), the maps not here downloaded, two at a
  time: Custom Edition's from the archive and MCC's Workshop items installed
  by the Steam client (signed in: MCC's shared files with them), each the
  lightest first; once all are here, each map's tags taken out, then its
  stock tags named, and their settings and edits set. A map not had (its
  download failed) leaves its tags out and the rest goes on: the profile is
  made without them (incomplete). A checklist (tag_rebuild_draw) shows it,
  over everything, nothing taken until it is done. Each map downloaded for it is kept, or deleted
  once its tags are out (tag_rebuild_keep_maps_toggle).
- When its owner uploaded its files (UPLOAD FILES) of the revision
  published, the question offers them too: DOWNLOAD THE TAG PROFILE takes
  them whole from the community server, no maps; files of an older revision
  are said out of date and only the maps are offered.
- Its download (START) is told to the server (tag_publish_downloaded),
  counted on its owner's creator profile.
- Made into: a downloaded profile of the id (in place: an update), or a new
  one: the player's own (made again on another install: its id back, as
  published) or a downloaded profile of its owner's.
*/

#ifndef __TAG_REBUILD_H
#define __TAG_REBUILD_H
#pragma once

#include "cseries.h"

enum
{
	_tag_rebuild_idle,
	/* the instructions asked for */
	_tag_rebuild_fetching,
	/* its maps looked for (the archive's list read) */
	_tag_rebuild_planning,
	/* the plan, waiting for the player */
	_tag_rebuild_planned,
	_tag_rebuild_downloading,
	_tag_rebuild_extracting,
	_tag_rebuild_done,
	_tag_rebuild_failed
};

/* each tick (tag_injector_tick) */
void tag_rebuild_tick(void);

/* the profile of that id made again, into the profile given (a downloaded
one of the id), or a new one (NONE): FALSE when one is being made already */
boolean tag_rebuild_start(char const *id, long into);
void tag_rebuild_cancel(void);
boolean tag_rebuild_confirm(void);
short tag_rebuild_state(void);
/* what it is doing, one line; and the plan or what came of it, lines */
void tag_rebuild_status(char *text, short size);
void tag_rebuild_details(char *text, short size);
boolean tag_rebuild_keep_maps(void);
void tag_rebuild_keep_maps_toggle(void);
/* the profile it made (NONE until done) */
long tag_rebuild_made(void);

/* (a creator profile's DETAILS, social_menu.c) the plan read: the id being
made (""), its name, owner and revision; its tags and each's group; its
maps of each kind (Custom Edition, MCC, and the stock game: one) and
where each is; and of the maps not here, how many come from the archive (and their
size) and how many are not to be had */
enum
{
	_tag_rebuild_maps_custom,
	_tag_rebuild_maps_mcc,
	_tag_rebuild_maps_stock,
	NUMBER_OF_TAG_REBUILD_MAP_KINDS
};
enum
{
	_tag_rebuild_map_looking,
	_tag_rebuild_map_here,
	_tag_rebuild_map_archive,
	/* (an MCC map whose Workshop item cannot be installed here: none named,
	or a build that cannot reach Steam) */
	_tag_rebuild_map_workshop,
	_tag_rebuild_map_missing,
	/* (a Custom Edition map not here, and this build has no map archive) */
	_tag_rebuild_map_no_archive,
	/* (an MCC map whose Workshop item Steam installs: a sign-in needed) */
	_tag_rebuild_map_steam,
	/* (its download failed, or its Workshop item did not have it) */
	_tag_rebuild_map_failed,
	NUMBER_OF_TAG_REBUILD_MAP_WHERES
};
char const *tag_rebuild_id(void);
boolean tag_rebuild_profile(char const **name, char const **owner, long *revision);
short tag_rebuild_tag_count(void);
unsigned long tag_rebuild_tag_group(short tag);
boolean tag_rebuild_tag_stock(short tag);
short tag_rebuild_map_count(short kind);
boolean tag_rebuild_map(short kind, short index, char const **name, short *where);
/* ... and how many of its tags come from that map */
short tag_rebuild_map_tags(short kind, short index);
void tag_rebuild_missing(short *archive, unsigned long long *archive_bytes, short *steam, short *missing);
/* whether some of its maps are Workshop items Steam is to install (a
sign-in needed: tag_rebuild_confirm refuses without one) */
boolean tag_rebuild_steam_needed(void);
/* how many of its tags can be made: stock ones, and those of maps here or
to be downloaded */
short tag_rebuild_makeable(void);

/* DOWNLOAD's question (social_menu.c's modal, menu_functions.c): its text
(lines ended \r) and what it asks: */
enum
{
	/* (no plan ready) */
	_tag_rebuild_ask_none,
	/* (its Workshop items need a Steam sign-in first) */
	_tag_rebuild_ask_sign_in,
	/* (maps to download: kept, or deleted once its tags are out) */
	_tag_rebuild_ask_keep,
	/* (every map here: START alone) */
	_tag_rebuild_ask_start,
};
short tag_rebuild_question(char *text, short size);
void tag_rebuild_keep_maps_set(boolean keep);

/* its owner's uploaded files (UPLOAD FILES), as its instructions say them:
none sent, ready (of its revision, all on the server: DOWNLOAD THE TAG
PROFILE offered beside recreating it from its maps), outdated (of an older
revision: only recreated) or incomplete (not all stored yet); their
revision and size */
enum
{
	_tag_rebuild_files_offer_none,
	_tag_rebuild_files_offer_ready,
	_tag_rebuild_files_offer_outdated,
	_tag_rebuild_files_offer_incomplete,
};
short tag_rebuild_files_offer(long *revision, double *bytes);
boolean tag_rebuild_files_ready(void);
/* the question's answer: its files downloaded (TRUE), or recreated from its
maps (FALSE: the default each tag_rebuild_start) */
void tag_rebuild_use_files_set(boolean use);
/* what DOWNLOAD's answer needs downloaded at once (keep: every map, all
here at the end; else the biggest, each deleted before the next comes),
whether every size is known yet and the space free (may be NULL; all ones
when not known): FALSE when it does not fit */
boolean tag_rebuild_answer_size(boolean keep, unsigned long long *bytes, boolean *sizes_known,
	unsigned long long *free_bytes);

/* the checklist, while it is made (no input taken) and a while after:
interface.c draws it over everything, as tag_pack.c's */
boolean tag_rebuild_checklist_shown(void);
void tag_rebuild_draw(void);

/* whose multiplayer and campaign rules come with the next tag_rebuild_start,
besides its owner's (a creator profile's player: their code) */
void tag_rebuild_rules_by(char const *code);
/* how many multiplayer and campaign rules come with it (planned) */
short tag_rebuild_rules_count(void);
/* a download of a profile's files from the community server (its owner sent
them: UPLOAD FILES), for the popup (social_menu_upload_draw): the
profile's name, a line of how it goes (or how it ended, for a while), how
far (0-1; below 0 not known); its _tag_rebuild_files_*. _dismiss closes
its end's popup; tag_rebuild_cancel stops it */
enum
{
	_tag_rebuild_files_none,
	_tag_rebuild_files_working,
	_tag_rebuild_files_done,
	_tag_rebuild_files_failed,
};
short tag_rebuild_files_status(char *name, long name_size, char *line, long line_size, real *done);
void tag_rebuild_files_dismiss(void);

#endif
