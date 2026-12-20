/*
AE_MEDAL_PACK_RULES.H

The medal pictures' files, as pure rules (port/linux/tests/ae_medal_pack_rules_test.c runs them): the picture pack's index and
its pixels, the career list's medal rows, the pictures' block compression, and a medal's name from its key. The files are the
player's own, read from their MCC install (ae_medal_pack.c); nothing of them ships with the game. Every length and offset in
them is checked against the size of the file it sits in: a file that does not fit gives no picture, never a read past its end.
*/

#ifndef __AE_MEDAL_PACK_RULES_H
#define __AE_MEDAL_PACK_RULES_H

#include <stddef.h>

/* the index file (medalstexturepack.perm.bin): a header of 0x40 bytes, then one record of 480 bytes for each picture, in a row
that ends at the first record whose name does not start with MEDAL_ */
#define AE_MEDAL_INDEX_MAGIC 0xCDBFA090u
#define AE_MEDAL_INDEX_FIRST 0x40u
#define AE_MEDAL_INDEX_STRIDE 480u
/* the bytes of a record that are read: the last record of a file need hold no more than these */
#define AE_MEDAL_INDEX_USED 0x54u
#define AE_MEDAL_INDEX_MOST 1024
/* the pixels' file (medalstexturepack.temp.bin): a header of 16 bytes, then the pictures' blocks */
#define AE_MEDAL_PIXELS_MAGIC 0x5E73CDD7u
#define AE_MEDAL_PIXELS_HEADER 16u
/* a picture: a whole number of 4 by 4 blocks, at most this many pixels each way (the texture is this square) */
#define AE_MEDAL_PICTURE_MOST 128
#define AE_MEDAL_NAME_SIZE 48

struct ae_medal_record
{
	char name[AE_MEDAL_NAME_SIZE];	/* MEDAL_OPENSEASON */
	unsigned int width, height;
	unsigned int size;				/* its bytes in the pixels' file: one byte a pixel, 16 to a block */
	unsigned long offset;			/* where, from the start of that file */
};

/* how many records the index holds: 0 for a file that is too short or not an index */
int ae_medal_index_count(unsigned char const *index, size_t index_size);
/* record number i (0 up to the count): 1 when it is read. Its name is ended and holds printable characters only */
int ae_medal_index_record(unsigned char const *index, size_t index_size, int i, struct ae_medal_record *record);
/* the first record whose name is a career list's icon name (Medal_OpenSeason reads MEDAL_OPENSEASON): the case of the letters and
the underscores are left out of the match. -1 for none */
int ae_medal_index_find(unsigned char const *index, size_t index_size, char const *icon);

/* whether the pixels' file is one (its header) */
int ae_medal_pixels_valid(unsigned char const *pixels, size_t pixels_size);
/* whether a record's picture can be drawn: a size this reader decodes, its blocks wholly inside the pixels' file */
int ae_medal_record_fits(struct ae_medal_record const *record, size_t pixels_size);

/* a picture's blocks (BC3: 8 bytes of alpha, 8 of colour to each 4 by 4) as width * height pixels of r, g, b, a, row by row from
the top. 0 when the size is not width * height bytes or a side is not a whole number of blocks; nothing is written then */
int ae_medal_decode_bc3(unsigned char const *blocks, size_t size, unsigned int width, unsigned int height,
	unsigned char *rgba);

/* the career list's medal row with this id (medal_open_season): its small icon's name. 1 when found, with the name whole in
icon; 0 for none, or a name that does not fit. The list is a text of any length, not ended: only xml_size bytes are read */
int ae_medal_career_icon(char const *xml, size_t xml_size, char const *id, char *icon, size_t icon_size);

/* the career list's medal row with this id: its desc, the line that says what earns it, as text (the five XML entities
read). 1 when found with a text that fits whole in desc; 0 for none: no row, no desc, an empty one, one that names a
string table's line ("$medal_..._desc", which is not read here) or one that does not fit. Only xml_size bytes are read */
int ae_medal_career_desc(char const *xml, size_t xml_size, char const *id, char *desc, size_t desc_size);

/* a name from a medal's key: medal_open_season reads Open Season (upper: OPEN SEASON). Written whole into out, ended, cut short
if it does not fit; returns the length written. A key of none gives an empty name */
int ae_medal_name_from_key(char const *key, char *out, size_t out_size, int upper);
/* the name of AE's own picture of a medal (port/assets/medals, tools/ae_medal_art.py): its key without "medal_", and three_sixty for
"medal_360"; its length, 0 (out empty) for no name or a place too small */
int ae_medal_art_name_from_key(char const *key, char *out, size_t out_size);
/* the name of Content Evolved's picture of a medal in the art table (ae_ce_art: "medal_" and its campaign key, "medal_headshot"): the
multiplayer medals that are the same medal as one of its campaign set's 38. Its length; 0 (out empty) for a medal it has none of, no
key or a place too small */
int ae_medal_ce_art_name_from_key(char const *key, char *out, size_t out_size);
/* that table, for the tests: how many pairs, and pair i's multiplayer key tail (campaign 0) or campaign key (campaign 1); NULL past the end */
int ae_medal_ce_art_pair_count(void);
char const *ae_medal_ce_art_pair(int index, int campaign);
/* whether a medal's picture is MCC's own: it has one (has_picture) and no stand-in (AE's own or Content Evolved's art) is what it uses (own_art 0) */
int ae_medal_pack_is_mcc_picture(int has_picture, int own_art);
/* the PVE / Content Evolved contexts' chain for a medal: MCC's own picture, else Content Evolved's own, else nothing (no name text,
no AE art, no empty slot) */
enum { AE_MEDAL_PVE_NONE, AE_MEDAL_PVE_MCC, AE_MEDAL_PVE_HIS };
int ae_medal_pve_picture_source(int mcc_own_picture, int his_picture);

#endif /* __AE_MEDAL_PACK_RULES_H */
