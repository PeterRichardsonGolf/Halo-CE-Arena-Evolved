/*
AE_HINT_FILE_RULES.H

SQUAD HINTS: the guide points written in a campaign level's scripts, read from the tag data of the player's own MCC level file, and
which of them is the next one. The rules alone: no engine, unit tested (port/linux/tests/ae_hint_file_rules_test.c). Every offset
and index is bounds checked: damaged or foreign tag data gives no guide points.
*/

#ifndef __AE_HINT_FILE_RULES_H
#define __AE_HINT_FILE_RULES_H

#include <stdint.h>

/* the scenario tag's layout (ae_hint.c checks it against the engine's structures) */
#define AE_HINT_SCENARIO_OBJECT_NAMES 0x204u
#define AE_HINT_SCENARIO_TRIGGER_VOLUMES 0x360u
#define AE_HINT_SCENARIO_SYNTAX 0x474u
#define AE_HINT_SCENARIO_STRINGS 0x488u
#define AE_HINT_SCENARIO_SCRIPTS 0x49Cu
#define AE_HINT_SCENARIO_FLAGS 0x4E4u
#define AE_HINT_SCENARIO_BYTES 0x4F0u
#define AE_HINT_VOLUME_BYTES 0x60u
#define AE_HINT_VOLUME_NAME 4u
#define AE_HINT_VOLUME_POSITION 0x48u
#define AE_HINT_FLAG_BYTES 0x5Cu
#define AE_HINT_FLAG_POSITION 0x24u
#define AE_HINT_OBJECT_NAME_BYTES 0x24u
#define AE_HINT_SCRIPT_BYTES 0x5Cu
#define AE_HINT_SCRIPT_ROOT 0x24u

#define AE_HINT_GUIDES_MOST 64
#define AE_HINT_PLACES_MOST 6

enum { AE_HINT_PLACE_VOLUME = 0, AE_HINT_PLACE_SPHERE };

/* where the level takes a guide point as reached */
struct ae_hint_file_place
{
	int kind;
	char name[32];      /* a volume's */
	float at[3];        /* a volume's position, a sphere's centre */
	float radius;       /* a sphere's */
};

struct ae_hint_file_guide
{
	int has_at;         /* a fixed point; else object names what it stands on, if anything */
	float at[3];
	char object[32];
	int place_count;
	struct ae_hint_file_place places[AE_HINT_PLACES_MOST];
};

struct ae_hint_file_guides
{
	int count;
	struct ae_hint_file_guide guides[AE_HINT_GUIDES_MOST];
};

/* the guide points of the scenario at scenario_address, in the order of the script that shows the most of them; how many.
tags: the level's tag data, loaded at address base */
int ae_hint_file_read(void const *tags, uint32_t bytes, uint32_t base, uint32_t scenario_address,
	struct ae_hint_file_guides *guides);

/* the next guide point, -1 none. done[k]: the player has been in one of k's places; reached[k]: he has been at k's point.
The one after the last done one, past any without places that he has reached; none once he has been at it; the first one
only when he has been watched since the level's start */
int ae_hint_file_pick(struct ae_hint_file_guides const *guides, char const *done, char const *reached, int from_start);

#endif
