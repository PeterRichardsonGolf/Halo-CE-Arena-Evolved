/*
AE_LISTING_BUILD.H

(0.7.5) An Arena Evolved host says so in its public listing (p2p_lobby.c): the listing's stamp is 8 bytes of which an older
reader takes only the first (the game's kind) and skips the rest. Since network version 46 the stamp is OpenCE's: the kind,
the population format, the bot count, the map format and a modded game's mod version; an Arena Evolved host puts the marker
'A' and its build's three version numbers in the last four (a modded game's listing carries none). Before it the marker
came after the map's source (a modded game: its mod version, then its map source), and before 1.0.0-rc13 right after the
kind. Nothing about the listing's size or signature changes: an older reader sees the same listing it always saw. A browser
asks ae_listing_build_read of a listing's stamp (AE GAMES). Pure C, no engine includes.
*/

#ifndef AE_LISTING_BUILD_H
#define AE_LISTING_BUILD_H

/* the stamp's bytes after its first (7 of them) from a version text ("0.7.5-beta": three numbers, the rest ignored; none
read: the marker alone) */
void ae_listing_build_write(unsigned char *stamp_after_kind, const char *version);
/* the build a stamp's bytes after its first name: 0 when the marker is not there (an older host's, another game's), else
1 << 24 | major << 16 | minor << 8 | patch (each cut to 255) */
unsigned long ae_listing_build_read(const unsigned char *stamp_after_kind);
/* the build in a whole stamp (8 bytes): in its last four (network version 46 on), right after the kind (a host before the
map's source was listed), after the map's source (a game that is not modded: kind, source), or after the mod version and
the map's source (a modded one); 0 when none is there */
unsigned long ae_listing_build_find(const unsigned char *stamp);
/* an Arena Evolved host of before network version 46: its map's source (P2P_MAP_*, which a later host's stamp has as its
fourth byte), its second byte or a modded game's third, never read as OpenCE's bot count; -1 for any other stamp */
int ae_listing_build_older_source(const unsigned char *stamp);

#endif
