/* the horn's vehicles: human vehicles honk, Covenant vehicles do not */
#include <stdio.h>
#include "../game/ae_horn_rules.h"

static int failures;

#define CHECK(condition) do { if (!(condition)) { printf("FAIL %s:%d: %s\n", __FILE__, __LINE__, #condition); failures++; } } while (0)

int main(void)
{
	CHECK(ae_horn_vehicle_honks("vehicles\\warthog\\mp_warthog"));
	CHECK(ae_horn_vehicle_honks("vehicles\\rwarthog\\rwarthog"));
	CHECK(ae_horn_vehicle_honks("vehicles\\scorpion\\scorpion_mp"));
	CHECK(ae_horn_vehicle_honks("vehicles\\mongoose\\mongoose"));
	CHECK(!ae_horn_vehicle_honks("vehicles\\ghost\\ghost_mp"));
	CHECK(!ae_horn_vehicle_honks("vehicles\\banshee\\banshee_mp"));
	CHECK(!ae_horn_vehicle_honks("vehicles\\wraith\\wraith"));
	CHECK(!ae_horn_vehicle_honks("vehicles\\Spectre\\spectre"));
	CHECK(!ae_horn_vehicle_honks("vehicles\\shadow\\shadow"));
	CHECK(!ae_horn_vehicle_honks(NULL));
	CHECK(!ae_horn_vehicle_honks(""));
	if (failures)
		return 1;
	printf("ae_horn_rules: all passed\n");
	return 0;
}
