/*
AE_PVE_SCORE_MENUS.INC

Included at the end of campaign_score.c (the score's statics are in view): what AE's menus read of the score's values. See
ae_pve_score_menus.h.
*/

float ae_pve_score_skulls_multiplier(struct skull_set set)
{
	struct campaign_score_values const *values = &campaign_score_values;
	boolean highest = values->skull_combine == _campaign_score_combine_highest;
	boolean any = FALSE;
	real multiplier = 1.0f;
	int skull;

	for (skull = 0; skull < NUMBER_OF_SKULLS; skull++)
	{
		real value = values->skull_default;
		short index;

		if (!skull_set_has(&set, skull))
			continue;
		for (index = 0; index < values->skull_count; index++)
		{
			if (!strcmp(values->skulls[index].skull, skull_descriptions[skull].key))
			{
				value = values->skulls[index].multiplier;
				break;
			}
		}
		if (highest)
			multiplier = any ? MAX(multiplier, value) : value;
		else
			multiplier *= value;
		any = TRUE;
	}
	return (float)multiplier;
}

long ae_pve_score_par_seconds(char const *level_name, short difficulty)
{
	short index;

	if (!level_name || difficulty < 0 || difficulty >= NUMBER_OF_GAME_DIFFICULTY_LEVELS)
		return NONE;
	for (index = 0; index < campaign_score_values.par_time_count; index++)
	{
		if (!strcmp(campaign_score_values.par_times[index].level, level_name))
			return (long)((real)campaign_score_values.par_times[index].seconds * campaign_score_values.par_difficulty[difficulty] + 0.5f);
	}
	return NONE;
}
