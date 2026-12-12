/*
AE_GLUE_SERVER_BOOKMARKS.H

The SERVER BROWSER's SAVED and RECENT servers on disk (ae_server_bookmarks.h), one set a PROFILE: player 1's, as the
browser joins with player 1 (the profile active when the browser opens; a guest's, or none on this PC, are kept for the
session only). The file is saved-servers-<profile>.txt in the save root's private folder (ae_private_files.h); it is read
when a profile's list is asked for and written at each change. A file the reader refuses is kept aside as <file>.bad and
the profile starts afresh. Menus' thread only.

Log: "ae browser: <file>: N saved, M recent" / "ae browser: <file>: none yet" / "ae browser: <file> refused: kept as
<file>.bad, a fresh one started" as read, "ae browser: <file> could not be written".
*/

#ifndef __AE_GLUE_SERVER_BOOKMARKS_H
#define __AE_GLUE_SERVER_BOOKMARKS_H

#include "ae_server_bookmarks.h"

/* player 1's profile's lists (read again when player 1's profile is not the one read last); never NULL */
struct ae_bm *ae_bookmarks(void);
/* the lists written to their file (a guest's are not: 1 for those, nothing to write); 1 when written */
int ae_bookmarks_save(void);
/* the file's name for the lists now held ("" for a session-only set) */
char const *ae_bookmarks_file(void);

#endif
