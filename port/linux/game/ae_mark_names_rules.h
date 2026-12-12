/*
AE_MARK_NAMES_RULES.H

The word a mark (and its chat line, "P4: BEAM RIFLE here") calls an item by, as pure rules
(port/linux/tests/ae_mark_names_rules_test.c runs them). The chain: the item's tag name, when it reads as a name (the
stock game's tags do); else the map's own pickup message for the item ("Picked up a beam rifle" gives BEAM RIFLE); else the
plain word of its kind (WEAPON, VEHICLE, GRENADES, POWER UP). A name that looks scrambled is never shown: a protected map's tag
names are not text.
*/

#ifndef __AE_MARK_NAMES_RULES_H
#define __AE_MARK_NAMES_RULES_H

#include <wchar.h>

enum { AE_MARK_NAME_WEAPON, AE_MARK_NAME_VEHICLE, AE_MARK_NAME_GRENADES, AE_MARK_NAME_POWER_UP };

/* whether text (a tag's last part or a pickup message's words) is a name: not empty, only letters, digits, space, - and ',
and not protected_<number> */
int ae_mark_name_readable(char const *text);

/* the item's word in capitals (out, size characters with the end). leaf: the tag path's last part (NULL: none). pickup: the
map's pickup message text for the item (NULL or empty: none), "Picked up a/an/the <name>" or just the name. kind: one of
AE_MARK_NAME_*. Returns 1 when out is the tag's name, 2 when it is the pickup message's, 3 when it is the kind's word */
int ae_mark_name_choose(char const *leaf, wchar_t const *pickup, int kind, wchar_t *out, int size);

#endif
