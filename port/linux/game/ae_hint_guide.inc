/*
AE_HINT_GUIDE.INC

SQUAD HINTS: the guide points MCC's campaign levels show on the HUD (included by mcc_campaign.c, whose state it reads). The level's
own, from the player's own MCC, read as they are on.
*/

/* the team's guide point after the one at (start with -1) that is on, its place; -1 no more */
int ae_hint_guide_next(int at, short team, real_point3d *position)
{
    if (!mcc_cache_tags_loaded() || !mcc_campaign_owned) return -1;
    for (at=at<0 ? 0 : at+1;at<MCC_NAV_LIMIT;at++) {
        struct mcc_campaign_nav const *nav=&mcc_campaign.nav[at];
        if (!nav->kind || nav->team!=team) continue;
        if (nav->kind==MCC_NAV_FLAG) {
            struct scenario *scenario=global_scenario_get();
            if (nav->reference<0 || nav->reference>=scenario->cutscene_flags.count) continue;
            *position=XBOX_POINTER(struct scenario_cutscene_flag,scenario->cutscene_flags.address)[nav->reference].position;
        } else if (nav->kind==MCC_NAV_OBJECT) {
            real radius;
            if (!object_try_and_get(nav->reference)) continue;
            object_get_bounding_sphere(nav->reference,position,&radius);
        } else *position=nav->position;
        return at;
    }
    return -1;
}
