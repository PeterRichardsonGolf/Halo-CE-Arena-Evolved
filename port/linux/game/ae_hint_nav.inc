/*
AE_HINT_NAV.INC

SQUAD HINTS: the nav points a level's scripts put on the players' HUD (included by source/interface/hud_nav_points.c).
*/

/* the local player's nav point after the one at (start with -1), its place; -1 no more */
int ae_hint_nav_next(int at, short local_player, real_point3d *position)
{
	struct hud_nav_point_player_datum const *points;

	if (!nav_point_data || local_player < 0 || local_player >= MAXIMUM_NUMBER_OF_LOCAL_PLAYERS)
		return -1;
	points = get_nav_point_datum(local_player);
	for (at = at < 0 ? 0 : at + 1; at < MAXIMUM_NUMBER_OF_NAV_POINTS; at++)
	{
		struct hud_nav_point_datum const *point = &points->nav_points[at];

		if (point->nav_index == NONE || point->reference_index == NONE)
			continue;
		if (point->type == _hud_nav_point_type_flag)
		{
			struct scenario *scenario = global_scenario_get();

			if (point->reference_index < 0 || point->reference_index >= scenario->cutscene_flags.count)
				continue;
			*position = TAG_BLOCK_GET_ELEMENT(&scenario->cutscene_flags, point->reference_index, struct scenario_cutscene_flag)->position;
			return at;
		}
		if (point->type == _hud_nav_point_type_object && object_try_and_get(point->reference_index))
		{
			real radius;

			object_get_bounding_sphere(point->reference_index, position, &radius);
			return at;
		}
	}
	return -1;
}
