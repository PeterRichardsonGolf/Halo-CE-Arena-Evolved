#include <stddef.h>
#include <stdio.h>
#include <string.h>
#include "ae_variant_ext_rules.h"

static int failures;
#define CHECK(c) do { if (!(c)) { printf("FAIL %s:%d %s\n", __FILE__, __LINE__, #c); failures++; } } while (0)

int main(void)
{
	struct ae_variant_ext ext;

	/* zero is the gametype's own play, and needs no block */
	ae_variant_ext_default(&ext);
	CHECK(ae_variant_ext_is_default(&ext));
	CHECK(ae_variant_ext_sanitize(&ext));
	CHECK(ae_ext_rounds_count(&ext) == 0 && ae_ext_rounds_to_win(&ext) == 0);
	CHECK(ae_ext_round_time_seconds(&ext) == 0);
	CHECK(ae_ext_weapon_respawn_ticks(&ext, 900) == 900);
	CHECK(ae_ext_king_move_seconds(&ext) == 0);
	CHECK(ae_ext_control_seconds(&ext) == 5 && ae_ext_contest_seconds(&ext) == 5);

	/* rounds: 1/2/4/6 played, best of 3/5/7 to a majority */
	ext.rounds = AE_EXT_ROUNDS_4;
	CHECK(ae_ext_rounds_count(&ext) == 4 && ae_ext_rounds_to_win(&ext) == 0);
	ext.rounds = AE_EXT_ROUNDS_BEST_OF_5;
	CHECK(ae_ext_rounds_count(&ext) == 5 && ae_ext_rounds_to_win(&ext) == 3);
	ext.rounds = AE_EXT_ROUNDS_BEST_OF_7;
	CHECK(ae_ext_rounds_to_win(&ext) == 4);
	CHECK(!ae_variant_ext_is_default(&ext));
	/* (first to 5 of 9: the round modes') */
	ext.rounds = AE_EXT_ROUNDS_BEST_OF_9;
	CHECK(ae_ext_rounds_count(&ext) == 9 && ae_ext_rounds_to_win(&ext) == 5);
	CHECK(ae_variant_ext_sanitize(&ext));

	/* weapons come back never, in half or double the map's time */
	ext.weapon_respawn = AE_EXT_WEAPON_RESPAWN_NONE;
	CHECK(ae_ext_weapon_respawn_ticks(&ext, 900) == -1);
	ext.weapon_respawn = AE_EXT_WEAPON_RESPAWN_HALF;
	CHECK(ae_ext_weapon_respawn_ticks(&ext, 900) == 450);
	ext.weapon_respawn = AE_EXT_WEAPON_RESPAWN_DOUBLE;
	CHECK(ae_ext_weapon_respawn_ticks(&ext, 900) == 1800);

	/* traits */
	CHECK(ae_ext_damage_taken_percent(1) == 50 && ae_ext_damage_taken_percent(0) == 100);
	CHECK(ae_ext_damage_dealt_percent(1) == 200 && ae_ext_damage_dealt_percent(0) == 100);
	CHECK(ae_ext_movement_percent(AE_EXT_MOVEMENT_SLOW) == 75 && ae_ext_movement_percent(AE_EXT_MOVEMENT_FAST) == 125);
	CHECK(ae_ext_movement_percent(AE_EXT_MOVEMENT_GAMETYPE) == 100);

	/* respawn modifier: none; inheritance takes the waiting teammate's time when shorter; cycling waits for the
	next wave, at least a second away */
	CHECK(ae_ext_respawn_wait_ticks(AE_EXT_RESPAWN_MODIFIER_NONE, 150, 30, 1000) == 150);
	CHECK(ae_ext_respawn_wait_ticks(AE_EXT_RESPAWN_MODIFIER_INHERITANCE, 150, 30, 1000) == 30);
	CHECK(ae_ext_respawn_wait_ticks(AE_EXT_RESPAWN_MODIFIER_INHERITANCE, 150, -1, 1000) == 150);
	CHECK(ae_ext_respawn_wait_ticks(AE_EXT_RESPAWN_MODIFIER_CYCLING, 150, -1, 1000) == 50);
	CHECK(ae_ext_respawn_wait_ticks(AE_EXT_RESPAWN_MODIFIER_CYCLING, 150, -1, 1190) == 160);
	CHECK(ae_ext_respawn_wait_ticks(AE_EXT_RESPAWN_MODIFIER_CYCLING, 0, -1, 1140) == 0);

	/* waypoints */
	CHECK(ae_ext_waypoint_shows(AE_EXT_WAYPOINT_GAMETYPE, 0, 0, 0) == -1);
	CHECK(ae_ext_waypoint_shows(AE_EXT_WAYPOINT_ALWAYS, 1, 0, 1) == 1);
	CHECK(ae_ext_waypoint_shows(AE_EXT_WAYPOINT_LOOSE, 0, 0, 0) == 1);
	CHECK(ae_ext_waypoint_shows(AE_EXT_WAYPOINT_LOOSE, 1, 0, 0) == 0);
	CHECK(ae_ext_waypoint_shows(AE_EXT_WAYPOINT_LOOSE, 0, 0, 1) == 0);
	CHECK(ae_ext_waypoint_shows(AE_EXT_WAYPOINT_HELD, 0, 1, 0) == 1);
	CHECK(ae_ext_waypoint_shows(AE_EXT_WAYPOINT_OFF, 1, 1, 1) == 0);
	/* WHEN SPOTTED is the flag's own rule: the shared test leaves it to the gametype */
	CHECK(AE_EXT_WAYPOINT_SPOTTED == 5 && AE_EXT_WAYPOINT_COUNT == 6);
	CHECK(ae_ext_waypoint_shows(AE_EXT_WAYPOINT_SPOTTED, 0, 0, 0) == -1);
	/* the flag under WHEN SPOTTED: home hides it, a dropped flag shows, a carried one only while seen */
	CHECK(ae_ext_flag_spotted_shows(1, 0, 0) == 0);
	CHECK(ae_ext_flag_spotted_shows(1, 1, 1) == 0);
	CHECK(ae_ext_flag_spotted_shows(0, 0, 0) == 1);
	CHECK(ae_ext_flag_spotted_shows(0, 1, 0) == 0);
	CHECK(ae_ext_flag_spotted_shows(0, 1, 1) == 1);
	/* the hold: seen at tick 100, held 45 ticks; never seen, or a clock gone back, holds nothing */
	CHECK(ae_ext_spot_held(100, 100, 45) == 1 && ae_ext_spot_held(144, 100, 45) == 1);
	CHECK(ae_ext_spot_held(145, 100, 45) == 0 && ae_ext_spot_held(99, 100, 45) == 0);
	CHECK(ae_ext_spot_held(100, -1, 45) == 0);

	/* territories: the setting, never past the map's hills or 8 */
	ext.territories = 5;
	CHECK(ae_ext_territories_count(&ext, 8) == 5);
	CHECK(ae_ext_territories_count(&ext, 3) == 3);
	ext.territories = 0;
	CHECK(ae_ext_territories_count(&ext, 12) == 8);

	/* another machine's or a file's garbage: out of range is the default */
	memset(&ext, 0xFF, sizeof(ext));
	CHECK(!ae_variant_ext_sanitize(&ext));
	CHECK(ext.rounds == 0 && ext.round_time_10s == 0 && ext.mode == 0 && ext.territories == 0);
	CHECK(ext.match_flags == 0x07 && ext.player_flags == 0x1F && ext.bomb_flags == 0xFF);
	CHECK(ext.round_flags == AE_EXT_ROUND_FLAGS && ext.zone_wait_s == 0 && ext.zone_shrink_s == 0 &&
		ext.revive_10ths == 0);
	CHECK(ext.reserved[0] == 0);
	CHECK(ae_variant_ext_sanitize(&ext));
	ae_variant_ext_default(&ext);
	ext.max_active_players = 1;
	CHECK(!ae_variant_ext_sanitize(&ext) && ext.max_active_players == 0);
	ext.king_move_10s = 6;
	CHECK(ae_variant_ext_sanitize(&ext) && ae_ext_king_move_seconds(&ext) == 60);

	/* the round modes' bytes: the mode, their flags and times in range kept, out of range the default */
	ae_variant_ext_default(&ext);
	ext.mode = AE_EXT_MODE_ELIMINATION;
	ext.round_flags = AE_EXT_ROUND_NO_REVIVE | AE_EXT_ROUND_NO_ZONE;
	ext.zone_wait_s = 45;
	ext.zone_shrink_s = 20;
	ext.revive_10ths = 25;
	ext.bleedout_s = 30;
	CHECK(ae_variant_ext_sanitize(&ext));
	CHECK(ext.mode == AE_EXT_MODE_ELIMINATION && ext.zone_wait_s == 45 && ext.revive_10ths == 25 && ext.bleedout_s == 30);
	ext.bleedout_s = 4;
	CHECK(!ae_variant_ext_sanitize(&ext) && ext.bleedout_s == 0);
	ext.bleedout_s = 30;
	ext.zone_wait_s = 5;
	ext.revive_10ths = 101;
	ext.round_flags = 0x80;
	CHECK(!ae_variant_ext_sanitize(&ext));
	CHECK(ext.zone_wait_s == 0 && ext.revive_10ths == 0 && ext.round_flags == 0 && ext.zone_shrink_s == 20);
	/* (a build before the mode: an unknown mode is NONE) */
	ext.mode = AE_EXT_MODE_COUNT;
	CHECK(!ae_variant_ext_sanitize(&ext) && ext.mode == AE_EXT_MODE_NONE);
	/* PLAYER MODEL: STANDARD by default, a biped pack's slot 1 to 4 kept, anything else STANDARD; the byte is after MELEE */
	{
		struct ae_variant_ext model;

		ae_variant_ext_default(&model);
		CHECK(model.player_model == 0 && ae_variant_ext_is_default(&model));
		model.player_model = 4;
		CHECK(ae_variant_ext_sanitize(&model) && model.player_model == 4 && !ae_variant_ext_is_default(&model));
		model.player_model = 5;
		CHECK(!ae_variant_ext_sanitize(&model) && model.player_model == 0);
		CHECK(offsetof(struct ae_variant_ext, player_model) == 38 && sizeof(struct ae_variant_ext) == AE_VARIANT_EXT_SIZE);
	}
	/* WEAPON SPAWNS: RACKS (zero) by default, CLASSIC kept, anything else RACKS; byte 42, after PLAYER SPEED */
	{
		struct ae_variant_ext look;

		ae_variant_ext_default(&look);
		CHECK(look.spawner_look == AE_EXT_SPAWNER_LOOK_RACKS && ae_variant_ext_is_default(&look));
		look.spawner_look = AE_EXT_SPAWNER_LOOK_CLASSIC;
		CHECK(ae_variant_ext_sanitize(&look) && look.spawner_look == AE_EXT_SPAWNER_LOOK_CLASSIC);
		look.spawner_look = AE_EXT_SPAWNER_LOOK_CLASSIC_HOLOGRAMS;
		CHECK(ae_variant_ext_sanitize(&look) && look.spawner_look == 2);
		look.spawner_look = AE_EXT_SPAWNER_LOOK_COUNT;
		CHECK(!ae_variant_ext_sanitize(&look) && look.spawner_look == AE_EXT_SPAWNER_LOOK_RACKS);
		CHECK(offsetof(struct ae_variant_ext, spawner_look) == 42);
		/* RANDOMIZE: byte 43, EVERY GAME (zero) by default, EVERY ROUND and EVERY SPAWN kept, anything else EVERY GAME */
		CHECK(offsetof(struct ae_variant_ext, spawner_randomize) == 43 && look.spawner_randomize == 0);
		look.spawner_randomize = AE_EXT_SPAWNER_RANDOMIZE_EVERY_SPAWN;
		CHECK(ae_variant_ext_sanitize(&look) && look.spawner_randomize == 2 && !ae_variant_ext_is_default(&look));
		look.spawner_randomize = AE_EXT_SPAWNER_RANDOMIZE_COUNT;
		CHECK(!ae_variant_ext_sanitize(&look) && look.spawner_randomize == AE_EXT_SPAWNER_RANDOMIZE_EVERY_GAME);
	}

	/* the side block's bytes of the Content Evolved merge: Floodfection's four, the mode variant, at 44-48; the block is 52
	bytes, written and sent as its first version's 48 while they are all zero */
	{
		struct ae_variant_ext side, back;
		unsigned char v1[AE_VARIANT_EXT_V1_SIZE];
		unsigned char whole[AE_VARIANT_EXT_SIZE];
		unsigned char floodfection[4] = { 0x15, 0x2A, 0x05, 0x3F };

		CHECK(sizeof(struct ae_variant_ext) == 52 && AE_VARIANT_EXT_SIZE == 52 && AE_VARIANT_EXT_V1_SIZE == 48);
		CHECK(offsetof(struct ae_variant_ext, floodfection) == 44 && offsetof(struct ae_variant_ext, mode_variant) == 48);
		ae_variant_ext_default(&side);
		CHECK(ae_variant_ext_is_v1(&side));
		side.rounds = AE_EXT_ROUNDS_4;
		CHECK(ae_variant_ext_is_v1(&side));
		/* (version 1: the first 48 bytes carry every field it has; read back with the rest zero it is the same settings) */
		memcpy(v1, &side, sizeof(v1));
		memset(&back, 0, sizeof(back));
		memcpy(&back, v1, sizeof(v1));
		CHECK(!memcmp(&back, &side, sizeof(side)));
		/* Content Evolved's Floodfection gametype: its bytes and its mode variant, taken by the block */
		ae_variant_ext_set_ce_bytes(&side, floodfection, AE_EXT_MODE_VARIANT_FLOODFECTION);
		CHECK(side.mode_variant == AE_EXT_MODE_VARIANT_FLOODFECTION && !memcmp(side.floodfection, floodfection, 4));
		CHECK(!ae_variant_ext_is_v1(&side) && !ae_variant_ext_is_default(&side));
		CHECK(ae_variant_ext_sanitize(&side));
		memcpy(whole, &side, sizeof(whole));
		memset(&back, 0, sizeof(back));
		memcpy(&back, whole, sizeof(whole));
		CHECK(!memcmp(&back, &side, sizeof(side)) && back.rounds == AE_EXT_ROUNDS_4);
		/* the last Floodfection byte holds six bits; Floodfection's settings only with its take on the mode */
		floodfection[3] = 0xFF;
		ae_variant_ext_set_ce_bytes(&side, floodfection, AE_EXT_MODE_VARIANT_FLOODFECTION);
		CHECK(side.floodfection[3] == 0x3F);
		ae_variant_ext_set_ce_bytes(&side, floodfection, AE_EXT_MODE_VARIANT_TAG_GUN_GAME);
		CHECK(side.mode_variant == AE_EXT_MODE_VARIANT_TAG_GUN_GAME && !side.floodfection[0] && !side.floodfection[1] &&
			!side.floodfection[2] && !side.floodfection[3]);
		/* a mode variant out of the list is none */
		ae_variant_ext_set_ce_bytes(&side, floodfection, 9);
		CHECK(side.mode_variant == AE_EXT_MODE_VARIANT_NONE && !side.floodfection[0]);
		CHECK(ae_variant_ext_is_v1(&side));
	}

	/* STARTING PLASMAS: byte 49, the count plus one, out of range the game's own; the frag count goes with it as it is */
	{
		struct ae_variant_ext grenades;
		unsigned char frags = 9, plasmas = 9;

		CHECK(offsetof(struct ae_variant_ext, starting_plasmas) == 49);
		ae_variant_ext_default(&grenades);
		ae_ext_starting_grenades(&grenades, 3, &frags, &plasmas);
		CHECK(frags == 0 && plasmas == 0);
		grenades.starting_plasmas = 5;
		CHECK(ae_variant_ext_sanitize(&grenades) && !ae_variant_ext_is_v1(&grenades) && !ae_variant_ext_is_default(&grenades));
		ae_ext_starting_grenades(&grenades, 0, &frags, &plasmas);
		CHECK(frags == 0 && plasmas == 5);
		ae_ext_starting_grenades(&grenades, 2, &frags, &plasmas);
		CHECK(frags == 3 && plasmas == 5);
		ae_ext_starting_grenades(&grenades, 255, &frags, &plasmas);
		CHECK(frags == 0 && plasmas == 5);
		grenades.starting_plasmas = 1;
		ae_ext_starting_grenades(&grenades, 4, &frags, &plasmas);
		CHECK(frags == 5 && plasmas == 1);
		grenades.starting_plasmas = AE_EXT_STARTING_PLASMAS_COUNT;
		ae_ext_starting_grenades(&grenades, 4, &frags, &plasmas);
		CHECK(frags == 0 && plasmas == 0);
		CHECK(!ae_variant_ext_sanitize(&grenades) && grenades.starting_plasmas == 0);
	}

	if (failures)
		return 1;
	printf("ae_variant_ext_rules_test: ok\n");
	return 0;
}
