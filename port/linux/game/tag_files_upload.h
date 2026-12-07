/* tag_files_upload.h

UPLOAD FILES (a published profile's PUBLISH list, for an account of FILE
publish power: social_publish_power_file): the profile's folder sent to the
community server as a network game's share has it, its files as they are on
disk (only those the server has not got, or that changed), of the revision
published (api-opence's database/halo_tag_files.js). Never sent by itself:
only as its owner presses it. A tag of MCC's own content is never sent (its
EULA). Players then download the files whole (tag_rebuild.c), not the maps. */

#ifndef __TAG_FILES_UPLOAD_H
#define __TAG_FILES_UPLOAD_H

#include "cseries/cseries.h"

/* the files of a published profile, its changes sent (no UPDATE CHANGES
waiting), sent: FALSE, and why in `why`, when they cannot be */
boolean tag_files_upload_start(
	long profile,
	char *why,
	long why_size);

/* the upload stopped (the popup's B); what was sent stays on the server */
void tag_files_upload_cancel(
	void);

/* its end's popup closed (A or B on it) */
void tag_files_upload_dismiss(
	void);

/* whether the profile's files are being sent, and how far (0-100) */
boolean tag_files_upload_busy(
	long profile,
	short *percent);

/* the popup's (social_menu.c's): what it shows */
enum
{
	_tag_files_status_none,
	_tag_files_status_working,
	_tag_files_status_done,
	_tag_files_status_failed,
};

/* the profile's name, a line of how it goes (or how it ended, till it is
dismissed or a while after), and how far (0-1; below 0 not known): its
_tag_files_status_* */
short tag_files_upload_status(
	char *name,
	long name_size,
	char *line,
	long line_size,
	real *done);

/* what the last upload ended with, once (NULL for nothing new) */
char const *tag_files_upload_message(
	void);

/* what the community server has of a published profile's files (its
owner's UPLOAD FILES row): not known yet (asked, the answer to come; asked
again now and then, and after each upload), none sent, of the revision
published and all stored (current), of it but not all stored (a stopped
upload), or of an older revision (outdated: UPLOAD FILES again); the
revision they are of in `revision` (NONE: not known or none) */
enum
{
	_tag_files_server_unknown,
	_tag_files_server_none,
	_tag_files_server_current,
	_tag_files_server_incomplete,
	_tag_files_server_outdated,
};
short tag_files_upload_server_state(
	long profile,
	long *revision);

/* each frame (tag_publish_tick's) */
void tag_files_upload_tick(
	void);

#endif
