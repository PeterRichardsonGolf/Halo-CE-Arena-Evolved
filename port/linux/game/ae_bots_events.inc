/*
AE_BOTS_EVENTS.INC

Included by ae_bots_lan.inc, so at the end of bots.c: the bots' fight log
(debug.bot_events = true; off by default; analysed by tools/ae_test/bot_report.py).
A bot's tick calls ae_bots_events_begin (before it knows whether it is alive)
and ae_bots_events_end (when its controls are built); object_cause_damage
calls ae_bots_damage_note. Every line has the prefix "bot event: " and
key=value words:

  bot event: t=<tick> bot=<1..> skill=<name> ev=<event> target=<player or -1> dist=<world units or -1> ...

  ev=pos x= y= z= fighting=0|1 [team=<n>]   once a second while alive (stuck spots, fight and alive time); team=
                                 in a team game (0 red, 1 blue); then what it is about: job=<objective behaviour>
                                 crew=<mini squad, 0 none> route=<its route now> with=<the human it stays with, -1>
                                 seat=<none|driver|gunner|passenger> weapon=<its held weapon>
                                 other=<the weapon it carries besides, none>
  ev=edge what=turned|held [kept=level] fighting= air= x= y= z= probe=<near>,<far> (1.0 rc2)   a step over a lethal drop turned or held (once a second at most);
                                 what=give_up goal=<goal kind: 1 enemy, 2 roam, 3 item> power=0|1 x= y= z= gx= gy= gz=:
                                 held a second in all on the way to that goal point, the goal given up
  ev=trap_out x= y= z= to=x,y,z surface=   dist = how far: stuck off the walkable ground with no route for 20 s, moved
                                 to the nearest walkable spot (ae_bots_travel_trapped)
  ev=route kind=ledge|tunnel|left|right|straight crew= [x= y= z= far=]   its squad's route, once a life
  ev=route_end kind= result=reached|passed|dropped why=time|no_progress walked=<s>   how the route ended
  ev=threat gun= self_gun= carrier= aiming= power= driving= score=   the target changed: what ranked it (units nearer)
  ev=seat_order kind=honk|squad|own seat= far=   it set off for a vehicle's seat
  bots: ev=call bot= entry= kind= x= y= z=   (a log line, not a bot event line) the bot made a wheel call (bots.calls): entry the wheel's
                                 AE_WHEEL_* value, kind the mark's AE_MARK_KIND_*, x y z where it points
  ev=seat seat= driver=human|bot|none wait=<s since the order>   it sat down
  ev=seat_lost walked= near= speed= alive= up= holds= carrying= free=   it gave up on the seat
  ev=seat_leave reason= seat= driver= seated= goal= parked= no_driver= going_away=   it got out, and why
  ev=flank_start seconds= x= y= z=   a flanker sets off: the time it has, the place it goes for
  ev=flank_end why=reached|gone|target|unseen|time|edge seconds= left=<units still to go, -1>   how the flank ended
  ev=flank_no_place squad= enemy_x= enemy_y= far=   no place to go round by (once in 5 s a bot)
  ev=objective_lost flags=<last controls, hex> vitality= seat= job=   alive, with the flag or ball no longer in its hands
  ev=seen                        the tick it takes a target (a new one, or after losing it 2 s)
  ev=first_shot since_seen=<ticks>   its first shot at that target
  ev=shot weapon=<tag name>      the weapon fired (its last fired tick moved on; any weapon, any ammo rule); seen one tick late
  ev=hit dmg=<vitality lost>     a player took damage with this bot as the cause (aggregated per damage call)
  ev=melee                       the blow
  ev=strafe dir=<-1|1>           the side it strafes to changed
  ev=crouch state=start|end
  ev=throw                       a grenade left its hand (its grenades went down; seen when they do)
  ev=jump                        it pressed jump while fighting
  ev=kill / ev=death             its kills or deaths counter went up; a death's line has its cause and how it came
                                 (ae_bots_falls.inc: cause= dmg= by= and, while it stood on the ground before,
                                 gx= gy= gz= drop= air= doing=)
  ev=objective_drop / ev=objective_pickup objective=ball|bomb
                                 a carrier put its scoring weapon down to fight, then reclaimed it
  ev=objective_recovery reason=dropper_dead|reset action=handoff|adopt
                                 another bot or a reset objective continues a recovery
  ev=objective_recovery_abandoned reason=taken|dropper_dead|gone|no_goal
                                 why a deliberately dropped objective will not be recovered
*/

boolean config_boolean(char const *name);

#define AE_BOTS_EVENTS_PENDING 32

struct ae_bots_event_state
{
	boolean known;
	long seen_tick;
	boolean first_shot_done;
	long last_target;
	real last_dist;
	long weapon_index;
	long fired;
	boolean rounds_known;
	boolean trigger;
	real strafe_sign;
	boolean crouching;
	long kills, deaths;
	long next_pos_tick;
	/* its grenades, and the unit they were counted on */
	long grenade_unit;
	short grenades;
};

struct ae_bots_event_pending
{
	long bot_index;
	long victim_object_index;
	long victim_player_index;
	real before;
};

static struct ae_bots_event_state ae_bots_event_states[BOTS_BRAINS];
static unsigned long ae_bots_event_last_flags[BOTS_BRAINS];
static void ae_bots_events_role(struct bots_bot *bot, long bot_index, struct bots_tick *tick, char *text, size_t size);
static struct ae_bots_event_pending ae_bots_event_pending[AE_BOTS_EVENTS_PENDING];
static long ae_bots_event_pending_count;

static boolean ae_bots_events_on(void)
{
	static long on = -1;

	if (on < 0)
		on = config_boolean("debug.bot_events") ? 1 : 0;
	return on > 0;
}

static void ae_bots_event_line(long bot_index, long now, char const *event, long target, real dist, char const *extra)
{
	platform_log("bot event: t=%ld bot=%ld skill=%s ev=%s target=%ld dist=%.1f%s%s", now, bot_index + 1,
		ae_bots_skill_definition(bots_globals.skill)->name, event, target, dist, extra[0] ? " " : "", extra);
}

int ae_dev_mode_on(void);

/* WHY (0.7.8, owner: "a in game dev bot log so i know why things aren't happening"): a bot that drops or refuses what it was
asked says why, in the log ("bots: why:") and, in DEV MODE, on the HUD of its team's players on this machine; the same words
from one bot at most once in 5 s. A NONE bot speaks for the call itself (the caller's HUD) */
static void ae_bots_why_to_team(long team_index, char const *who, char const *text)
{
	wchar_t line[64];
	short length = 0, local;
	int at;

	for (at = 0; who[at] && length < 20; at++)
		line[length++] = (wchar_t)(unsigned char)who[at];
	line[length++] = L':';
	line[length++] = L' ';
	for (at = 0; text[at] && length < 63; at++)
		line[length++] = (wchar_t)(unsigned char)text[at];
	line[length] = 0;
	for (local = local_player_get_next(NONE); local != NONE; local = local_player_get_next(local))
	{
		long player_index = local_player_get_player_index(local);

		if (player_index != NONE && player_get(player_index)->team_index == team_index)
			hud_print_message(local, line);
	}
}

/* (0.7.9 view bots) each bot's last WHY and when, and each team's newest (a bot's, or a NEED A RIDE call's: brain -1); the
texts are the callers' static words. The board (ae_bots_view.inc) reads them */
#define AE_BOTS_WHY_TEAMS 16
static long ae_bots_why_last_tick[BOTS_BRAINS];
static char const *ae_bots_why_last_text[BOTS_BRAINS];
static struct { char const *text; long tick; long brain; } ae_bots_why_newest[AE_BOTS_WHY_TEAMS];

static void ae_bots_why_team_note(long team_index, long brain, char const *text, long now)
{
	if (team_index < 0 || team_index >= AE_BOTS_WHY_TEAMS)
		return;
	ae_bots_why_newest[team_index].text = text;
	ae_bots_why_newest[team_index].tick = now;
	ae_bots_why_newest[team_index].brain = brain;
}

static void ae_bots_why(long bot_index, char const *text)
{
	long *last_tick = ae_bots_why_last_tick;
	char const **last_text = ae_bots_why_last_text;
	struct player_datum const *player;
	long now = game_time_get();
	char name[16];
	int at;

	if (bot_index < 0 || bot_index >= BOTS_BRAINS)
		return;
	if (last_text[bot_index] == text && now - last_tick[bot_index] < 5 * TICKS_PER_SECOND && now >= last_tick[bot_index])
		return;
	last_tick[bot_index] = now;
	last_text[bot_index] = text;
	platform_log("bots: why: t=%ld bot %ld %s", now, bot_index + 1, text);
	player = bots_globals.bots[bot_index].player_index != NONE ? player_try_and_get(bots_globals.bots[bot_index].player_index) : NULL;
	if (player)
		ae_bots_why_team_note(player->team_index, bot_index, text, now);
	if (!ae_dev_mode_on() || !player)
		return;
	for (at = 0; at < 12 && player->name[at]; at++)
		name[at] = (char)player->name[at];
	name[at] = 0;
	ae_bots_why_to_team(player->team_index, name, text);
}

/* the target's number in the event lines: -1 none, -2 an AI enemy of the campaign squad (its stand-in, BOTS_FOE_TOKEN) */
static long ae_bots_event_absolute(long player_index)
{
	if (player_index == BOTS_FOE_TOKEN)
		return -2L;
	return player_index == NONE ? -1L : (long)DATUM_INDEX_TO_ABSOLUTE_INDEX(player_index);
}

static real ae_bots_event_vitality(struct object_datum *object)
{
	return object->object.body_vitality + object->object.shield_vitality;
}

/* the damage the pending calls did, now that each is over */
static void ae_bots_events_resolve(long now)
{
	long index;

	for (index = 0; index < ae_bots_event_pending_count; index++)
	{
		struct ae_bots_event_pending *pending = &ae_bots_event_pending[index];
		struct bots_bot *bot = &bots_globals.bots[pending->bot_index];
		struct object_datum *victim = (struct object_datum *)object_try_and_get_and_verify_type(pending->victim_object_index, _object_mask_unit);
		real after = victim ? ae_bots_event_vitality(victim) : 0.0f;
		real lost = pending->before - after;

		if (lost > 0.0005f)
		{
			struct player_datum *player = player_try_and_get(bot->player_index);
			real dist = -1.0f;
			char extra[48];

			if (player && player->unit_index != NONE && victim)
			{
				struct object_datum *own = object_get(player->unit_index);

				dist = bots_distance3d(&own->object.position, &victim->object.position);
			}
			snprintf(extra, sizeof(extra), "dmg=%.3f", lost);
			ae_bots_event_line(pending->bot_index, now, "hit", ae_bots_event_absolute(pending->victim_player_index), dist, extra);
		}
	}
	ae_bots_event_pending_count = 0;
}

/* (ae_bots_travel.inc and ae_bots_falls.inc, included after) */
static void ae_bots_travel_tick_end(void);
static void ae_bots_falls_damage(long owner_player_index, long object_index, long definition_index, unsigned long flags);
static void ae_bots_falls_tick_end(struct bots_bot *bot, long bot_index, struct bots_tick *tick);
static void ae_bots_falls_death_words(struct bots_bot *bot, long bot_index, long now, char *out, size_t size);

/* FOCUS FIRE (ae_bots_combat_rules.h): the last damage each player's unit took from another player, by the victim's
absolute index: when, and whose (plus one: zero is none) */
static struct { long tick; long owner; } ae_bots_focus_hits[HALO_PORT_MAXIMUM_NETWORK_PLAYERS];

/* whether a player other than the bot hurt the enemy's unit lately, on the bot's team; the ticks since, or -1 */
static long ae_bots_focus_ticks_since(struct bots_bot const *bot, long victim_player_index)
{
	long absolute = DATUM_INDEX_TO_ABSOLUTE_INDEX(victim_player_index);
	long now = game_time_get(), owner;
	struct player_datum *mate, *self;

	if (absolute < 0 || absolute >= HALO_PORT_MAXIMUM_NETWORK_PLAYERS || ae_bots_focus_hits[absolute].owner == 0 ||
		ae_bots_focus_hits[absolute].tick > now)
	{
		return -1;
	}
	owner = ae_bots_focus_hits[absolute].owner - 1;
	if (owner == bot->player_index || (mate = player_try_and_get(owner)) == NULL ||
		(self = player_try_and_get(bot->player_index)) == NULL || mate->team_index != self->team_index)
	{
		return -1;
	}
	return now - ae_bots_focus_hits[absolute].tick;
}

/* object_cause_damage: a bot's damage to a player's unit, to be measured when it is done; a bot's unit's damage, the
cause of its death (ae_bots_falls.inc) */
void ae_bots_damage_note(long owner_player_index, long object_index, long definition_index, unsigned long flags)
{
	struct object_datum *victim;
	struct unit_datum *unit;
	long index;

	if (!bots_globals.map_ready)
		return;
	/* (kept with the events off too: FRESH SPAWN GRACE asks who last hurt a bot) */
	ae_bots_falls_damage(owner_player_index, object_index, definition_index, flags);
	unit = unit_try_and_get(object_index);
	if (owner_player_index != NONE && unit && unit->unit.player_index != NONE && unit->unit.player_index != owner_player_index)
	{
		long absolute = DATUM_INDEX_TO_ABSOLUTE_INDEX(unit->unit.player_index);

		if (absolute >= 0 && absolute < HALO_PORT_MAXIMUM_NETWORK_PLAYERS)
		{
			ae_bots_focus_hits[absolute].tick = game_time_get();
			ae_bots_focus_hits[absolute].owner = owner_player_index + 1;
		}
	}
	if (!ae_bots_events_on() || owner_player_index == NONE)
		return;
	ae_bots_events_resolve(game_time_get());
	unit = unit_try_and_get(object_index);
	if (!unit || unit->unit.player_index == NONE || unit->unit.player_index == owner_player_index)
		return;
	for (index = 0; index < BOTS_BRAINS; index++)
	{
		if (bots_globals.bots[index].player_index == owner_player_index)
			break;
	}
	if (index >= BOTS_BRAINS || ae_bots_event_pending_count >= AE_BOTS_EVENTS_PENDING)
		return;
	victim = (struct object_datum *)unit;
	ae_bots_event_pending[ae_bots_event_pending_count].bot_index = index;
	ae_bots_event_pending[ae_bots_event_pending_count].victim_object_index = object_index;
	ae_bots_event_pending[ae_bots_event_pending_count].victim_player_index = unit->unit.player_index;
	ae_bots_event_pending[ae_bots_event_pending_count].before = ae_bots_event_vitality(victim);
	ae_bots_event_pending_count++;
}

void ae_bots_events_begin(struct bots_bot *bot, long bot_index, struct bots_tick *tick)
{
	struct ae_bots_event_state *state;
	long kills, deaths;

	if (!ae_bots_events_on() || bot_index < 0 || bot_index >= BOTS_BRAINS)
		return;
	ae_bots_event_last_flags[bot_index] = (unsigned long)tick->flags;
	state = &ae_bots_event_states[bot_index];
	ae_bots_events_resolve(tick->now);
	kills = (long)tick->player->statistics.kills[0];
	deaths = (long)tick->player->statistics.deaths;
	if (!state->known || kills < state->kills || deaths < state->deaths)
	{
		/* (first sight, or a new game's counters) */
		state->known = TRUE;
		state->weapon_index = NONE;
		state->rounds_known = FALSE;
		state->strafe_sign = 0.0f;
		state->crouching = FALSE;
		state->seen_tick = NONE;
		state->last_target = -1;
		state->last_dist = -1.0f;
		state->next_pos_tick = tick->now + bot_index;
	}
	else
	{
		for (; state->kills < kills; state->kills++)
			ae_bots_event_line(bot_index, tick->now, "kill", state->last_target, state->last_dist, "");
		for (; state->deaths < deaths; state->deaths++)
		{
			char words[320];

			ae_bots_falls_death_words(bot, bot_index, tick->now, words, sizeof(words));
			ae_bots_event_line(bot_index, tick->now, "death", state->last_target, state->last_dist, words);
			state->crouching = FALSE;
			state->rounds_known = FALSE;
		}
	}
	state->kills = kills;
	state->deaths = deaths;
}


void ae_bots_events_end(struct bots_bot *bot, long bot_index, struct bots_tick *tick)
{
	struct ae_bots_event_state *state;
	long now = tick->now;
	boolean shot = FALSE;
	boolean trigger = TEST_FLAG(tick->flags, _unit_control_weapon_primary_trigger_bit);
	boolean crouching = TEST_FLAG(tick->flags, _unit_control_crouch_modifier_bit);
	long target;
	real dist;
	char extra[320];

	ae_bots_travel_tick_end();
	ae_bots_objlog_tick(bot, bot_index, tick);
	if (!ae_bots_events_on() || bot_index < 0 || bot_index >= BOTS_BRAINS)
		return;
	ae_bots_falls_tick_end(bot, bot_index, tick);
	state = &ae_bots_event_states[bot_index];
	if (bot->target_player_index != NONE)
	{
		struct player_datum *target_player = bots_target_player_try(bot);

		state->last_target = target_player ? ae_bots_event_absolute(bot->target_player_index) : -1;
	}
	target = state->last_target;
	if (tick->fighting)
		state->last_dist = tick->target_distance;
	dist = state->last_dist;

	if (tick->fighting && bot->target_first_seen_tick == now && state->seen_tick != now)
	{
		state->seen_tick = now;
		state->first_shot_done = FALSE;
		ae_bots_event_line(bot_index, now, "seen", target, dist, "");
	}

	/* the weapon fired (the weapon unchanged): its last fired tick moved on (weapons.c sets it on each shot, so a
	BOTTOMLESS CLIP's rounds that never go down count, and an empty magazine's clicks do not; the rounds counted
	before missed every shot of the AE OCT drills and logged an empty carbine's clicks as shots) */
	if (tick->weapon_index != NONE)
	{
		struct weapon_datum *weapon = weapon_get(tick->weapon_index);
		long fired = weapon->weapon.game_time_last_fired;

		if (state->weapon_index == tick->weapon_index && state->rounds_known)
			shot = fired != state->fired;
		state->weapon_index = tick->weapon_index;
		state->fired = fired;
		state->rounds_known = TRUE;
		if (shot)
		{
			snprintf(extra, sizeof(extra), "weapon=%s", tag_get_name(weapon->definition_index));
			if (!state->first_shot_done && state->seen_tick != NONE)
			{
				char first[48];

				state->first_shot_done = TRUE;
				snprintf(first, sizeof(first), "since_seen=%ld", now - state->seen_tick);
				ae_bots_event_line(bot_index, now, "first_shot", target, dist, first);
			}
			ae_bots_event_line(bot_index, now, "shot", target, dist, extra);
		}
	}
	else
		state->weapon_index = NONE;
	state->trigger = trigger;

	if (TEST_FLAG(tick->flags, _unit_control_use_equipment_bit) && tick->fighting)
		ae_bots_event_line(bot_index, now, "melee", target, dist, "");
	if (tick->fighting && bot->strafe_sign != state->strafe_sign)
	{
		if (state->strafe_sign != 0.0f)
		{
			struct ae_bots_combat_bot *combat = ae_bots_combat_bot_state(bot_index, tick->player->unit_index);

			/* (why: the timer, or the fall guard's edge; any other flip says other) */
			snprintf(extra, sizeof(extra), "dir=%d why=%s", bot->strafe_sign < 0.0f ? -1 : 1,
				combat->flip_why ? combat->flip_why : "other");
			combat->flip_why = NULL;
			ae_bots_event_line(bot_index, now, "strafe", target, dist, extra);
		}
		state->strafe_sign = bot->strafe_sign;
	}
	{
		short grenades = (short)(tick->unit ? tick->unit->unit.grenade_counts[0] + tick->unit->unit.grenade_counts[1] : 0);
		long unit = tick->unit ? tick->player->unit_index : NONE;

		if (unit != NONE && unit == state->grenade_unit && grenades < state->grenades)
			ae_bots_event_line(bot_index, now, "throw", target, dist, "");
		state->grenade_unit = unit;
		state->grenades = grenades;
	}
	if (tick->fighting && TEST_FLAG(tick->flags, _unit_control_jump_bit))
		ae_bots_event_line(bot_index, now, "jump", target, dist, "");
	if (crouching != state->crouching)
	{
		state->crouching = crouching;
		ae_bots_event_line(bot_index, now, "crouch", target, dist, crouching ? "state=start" : "state=end");
	}
	if (now >= state->next_pos_tick)
	{
		state->next_pos_tick = now + TICKS_PER_SECOND;
		snprintf(extra, sizeof(extra), "x=%.1f y=%.1f z=%.1f fighting=%d", tick->position.x, tick->position.y,
			tick->position.z, tick->fighting ? 1 : 0);
		/* (a team game: its team, for bot_report.py's table by team) */
		if (game_engine_has_teams())
			snprintf(extra + strlen(extra), sizeof(extra) - strlen(extra), " team=%ld", (long)tick->player->team_index);
		ae_bots_events_role(bot, bot_index, tick, extra + strlen(extra), sizeof(extra) - strlen(extra));
		ae_bots_event_line(bot_index, now, "pos", target, dist, extra);
	}
}
