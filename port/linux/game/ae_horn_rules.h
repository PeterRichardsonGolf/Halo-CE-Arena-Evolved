#ifndef __AE_HORN_RULES_H__
#define __AE_HORN_RULES_H__

/*
AE_HORN_RULES.H

Which vehicles have the horn (plain types, no game state: ae_horn.c asks it with the vehicle's tag name). Human
vehicles honk; Covenant vehicles (Ghost, Banshee, Wraith, Spectre, Shadow, by their tag names) have no horn.
*/

/* 1 when a vehicle of this tag name honks, 0 for a Covenant vehicle or no name */
int ae_horn_vehicle_honks(char const *tag_name);

#endif
