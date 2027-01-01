/*
AE_SETUP_OPTIONS.C

The game setup spike's GAME OPTIONS model. See ae_setup_options.h. The texts are the PC editor's (tools/port_settings.py
for AE's rows, the stock screens' for the rest, as the shelved M4's ae_strings.c has them) with the usual names where
the brief gives them (ACTIVE CAMO, MOTION SENSOR, FORCE EVEN TEAMS, BETRAYAL PENALTY, GRENADES ON MAP, SHIELD TYPE),
and the 0.3.6 drafts' for GRENADES ON MAP and SENSOR RANGE. Each row's values are in the order of the glue's raw
values (ae_glue_setup_options.c), which are menu_functions.c's gametype_options[] order.
*/

#include <stddef.h>
#include <stdio.h>
#include <string.h>
#include "ae_setup_options.h"
#include "ae_hijack_rules.h"
#include "ae_weapon_registry.h"

#define COUNT(list) ((short)(sizeof(list) / sizeof((list)[0])))
#define ENGINE(engine) (short)(1 << (engine))
#define ALL_BUT_SLAYER (short)(ENGINE(AE_SETUP_ENGINE_CTF) | ENGINE(AE_SETUP_ENGINE_ODDBALL) | \
	ENGINE(AE_SETUP_ENGINE_KING) | ENGINE(AE_SETUP_ENGINE_RACE) | ENGINE(AE_SETUP_ENGINE_BOMB))
#define BOMB ENGINE(AE_SETUP_ENGINE_BOMB)
#define TEAM_ENGINES (short)(ENGINE(AE_SETUP_ENGINE_SLAYER) | ENGINE(AE_SETUP_ENGINE_ODDBALL) | \
	ENGINE(AE_SETUP_ENGINE_KING) | ENGINE(AE_SETUP_ENGINE_RACE))

/* ---------- the texts */

static const char *const yes_no[] = { "YES", "NO" };
static const char *const on_off[] = { "ON", "OFF" };
static const char *const off_on[] = { "OFF", "ON" };

static const char *const kills_values[] = { "5", "10", "15", "25", "50", "75", "100", "150", "200", "250", "500" };
static const char *const kills_help[] = { "The kills the leading player or team needs to win, from 5 to 500." };
static const char *const captures_values[] = { "1", "3", "5", "10", "15" };
static const char *const captures_help[] = { "The flag captures a team needs to win." };
static const char *const minutes_score_values[] = { "1 MINUTE", "2 MINUTES", "5 MINUTES", "10 MINUTES", "15 MINUTES" };
static const char *const hill_help[] = { "The time on the hill a player or team needs to win." };
static const char *const ball_score_help[] = { "Minutes with the ball, or as It, to win; Juggernaut games count kills "
	"instead." };
static const char *const laps_values[] = { "1", "3", "5", "10", "15", "25" };
static const char *const laps_help[] = { "The laps a player or team needs to win." };
static const char *const rounds_values[] = { "1", "2", "3", "4", "5", "7", "10" };
static const char *const rounds_help[] = { "The rounds a team needs to win: a goal wins a round." };
static const char *const time_values[] = { "NONE", "1 MINUTE", "2 MINUTES", "3 MINUTES", "4 MINUTES", "5 MINUTES",
	"6 MINUTES", "7 MINUTES", "8 MINUTES", "9 MINUTES", "10 MINUTES", "12 MINUTES", "15 MINUTES", "20 MINUTES",
	"25 MINUTES", "30 MINUTES", "45 MINUTES", "60 MINUTES" };
static const char *const time_help[] = { "The game ends when the time is up, or sooner when someone reaches the score "
	"to win. NONE: only the score ends it." };
static const char *const countdown_help[] = { "The game starts at once.",
	"A 3-2-1 countdown on a black screen starts the game, so everyone sees the map at the same time." };

static const char *const lives_values[] = { "UNLIMITED", "1", "3", "5" };
static const char *const lives_help[] = { "You respawn without limit until the game ends.", "You have one life.",
	"You have three lives.", "You have five lives." };
static const char *const respawn_values[] = { "INSTANT", "5 SECONDS", "7.5 SECONDS", "10 SECONDS", "15 SECONDS" };
static const char *const respawn_help[] = { "You respawn at once.", "You wait five seconds to respawn.",
	"You wait seven and a half seconds to respawn, as in Halo 1: NHE's objective gametypes.",
	"You wait ten seconds to respawn.", "You wait fifteen seconds to respawn." };
static const char *const growth_values[] = { "NONE", "5 SECONDS", "10 SECONDS", "15 SECONDS" };
static const char *const growth_help[] = { "Your respawn time stays at its starting value.",
	"Each death adds five seconds to your respawn time and each kill takes five off.",
	"Each death adds ten seconds to your respawn time and each kill takes ten off.",
	"Each death adds fifteen seconds to your respawn time and each kill takes fifteen off." };
static const char *const suicide_help[] = { "Ending your own life costs nothing.",
	"Your own death adds a five-second wait before you respawn.",
	"Your own death adds a ten-second wait before you respawn.",
	"Your own death adds a fifteen-second wait before you respawn." };
static const char *const shields_values[] = { "NORMAL", "NONE" };
static const char *const shields_help[] = { "Your suit has shields, which makes you harder to kill.",
	"Your suit has no shields, so everyone dies much more easily." };
static const char *const health_amount_values[] = { "50%", "100%", "150%", "200%", "300%", "400%" };
static const char *const health_amount_help[] = { "You start with half your health and half-capacity shields.",
	"You start with full health and shields.", "You start with one and a half times the health and shield strength.",
	"You start with twice the health and shield strength.", "You start with three times the health and shield strength.",
	"You start with four times the health and shield strength." };
static const char *const camo_help[] = { "All players are always invisible.",
	"All players are visible, unless they pick up active camouflage." };
static const char *const sensor_values[] = { "ALL", "FRIENDS", "ENEMIES", "NONE" };
static const char *const sensor_help[] = { "Every moving player shows on your motion sensor.",
	"Only your moving friends show on your motion sensor.",
	"Only enemies show on your motion sensor when moving, never your teammates. In a free for all, every other player.",
	"Other players never show on your motion sensor." };
static const char *const range_values[] = { "STOCK", "10 M", "15 M", "25 M" };
static const char *const range_help[] = { "The motion sensor keeps the map's own range.",
	"The motion sensor shows players within 10 m of you.", "The motion sensor shows players within 15 m of you.",
	"The motion sensor shows players within 25 m of you." };
static const char *const odd_man_help[] = { "The odd man out cannot respawn until someone else dies and takes the place.",
	"You respawn at once, without waiting for someone else to die." };
static const char *const crouch_values[] = { "STAYS DOWN", "HALO CE" };
static const char *const crouch_help[] = { "Holding crouch on a controller keeps you down, stick pushed all the way "
	"too, as on a keyboard.", "As Halo CE: on a controller, pushing the stick all the way stands you up from a crouch." };
static const char *const melee_unzoom_help[] = { "A melee while zoomed takes the zoom off and strikes.",
	"As Halo CE: no melee while zoomed; take the zoom off first." };
static const char *const melee_lunge_values[] = { "OFF", "AE", "STRONG" };
static const char *const melee_lunge_help[] = { "As Halo CE: a melee only reaches what is in front of you.",
	"A melee at an enemy just past its reach carries you a step toward him as you swing: a nudge of 1.1 units' reach, "
	"once a second.",
	"The same, shorter in reach but quicker and with a stronger pull toward him." };
static const char *const shootable_grenades_help[] = { "As Halo CE: grenades only go off at their fuse or when they hit something.",
	"A bullet that passes a thrown grenade sets it off. A grenade lying on the ground takes a real hit (one battle rifle "
	"burst) once it has lain 1.5 seconds. The shooter gets the kill." };
static const char *const split_join_help[] = { "As Halo CE: a machine's players are the ones it joined the game with.",
	"A pad on this game's machine can join the game in progress as another split screen player, from its pause menu or "
	"its START." };
static const char *const mouse_aim_values[] = { "OFF", "ALLOWED" };
static const char *const mouse_aim_help[] = { "No aim assist for the mouse, for every player; controllers keep theirs.",
	"Each player's own MOUSE AIM ASSIST setting decides, unless the host blocks it." };

static const char *const team_play_help[] = { "The players play in teams.", "Every player plays for themselves." };
static const char *const friendly_fire_values[] = { "OFF", "ON", "SHIELDS ONLY", "EXPLOSIVES ONLY" };
static const char *const friendly_fire_help[] = { "Players cannot be hurt by their teammates.",
	"Players can be hurt by their teammates' weapons and explosives.",
	"Friendly fire only reduces shields; health is unaffected.", "Players can be hurt by their teammates' explosives only." };
static const char *const splatter_values[] = { "HALO CE", "FAST ONLY" };
static const char *const splatter_help[] = { "A vehicle that touches a teammate can kill them, as in Halo CE.",
	"A vehicle hurts a teammate only when it hits them fast. Enemies are splattered as always." };
static const char *const betrayal_help[] = { "Killing a teammate costs no respawn time.",
	"Killing a teammate adds five seconds to your next respawn.",
	"Killing a teammate adds ten seconds to your next respawn.",
	"Killing a teammate adds fifteen seconds to your next respawn." };
static const char *const even_teams_help[] = { "Players may change teams freely.",
	"Players cannot join a fuller team." };
static const char *const x_keep_parties_help[] = { "A split screen's players join, switch and are balanced as one: they stay on a team together.",
	"Each player of a split screen is placed on a team on their own." };
static const char *const friends_help[] = { "A green triangle marks your teammates so you do not shoot them.",
	"Teammates are told apart only by the colour of their armour." };

static const char *const weapon_set_values[] = { "NORMAL", "PISTOLS", "RIFLES", "PLASMA WEAPONS", "SNIPER",
	"NO SNIPING", "ROCKET LAUNCHERS", "SHOTGUNS", "SHORT RANGE", "HUMAN", "COVENANT", "CLASSIC", "HEAVY WEAPONS",
	"NO GRENADES" };
static const char *const weapon_set_help[] = { "The map keeps the weapons its designers placed.",
	"Every weapon on the map becomes a pistol.", "Every weapon on the map becomes an assault rifle or plasma rifle.",
	"Every weapon on the map becomes a plasma weapon.", "The guns on the map become weapons with sniper scopes.",
	"Sniper rifles and pistols do not appear on the map.", "Every weapon on the map becomes a rocket launcher.",
	"Every weapon on the map becomes a shotgun.", "Only weapons that work at short range appear.",
	"Only human weapons appear.", "Only Covenant weapons appear.", "The flamethrower and fuel rod gun do not appear.",
	"Only the most powerful weapons appear.", "The map's weapons, without any grenades." };
static const char *const map_weapons_help[] = { "The map's weapons appear where its designers placed them.",
	"No weapons appear on the map; with a loadout of NONE and NONE you have melee and grenades only." };
static const char *const ae_weapons_help[] = { "The map's weapons appear as the map and the rows above place them.",
	"AE weapon spawners fill the map's weapon spots from a weapon set: each spot is a rack or a power pad with its own "
	"class and timer, and the pads show on the timers list." };
static const char *const ae_weapon_set_values[] = { "CASUAL", "COMP", "BTB" };
static const char *const ae_weapon_set_help[] = { "Every weapon class on the map; a rack refills 30 seconds after its "
	"weapon is taken, and power weapons return on the map's own timers.",
	"Power weapons wait on fixed timers from the start; a rack holds its next weapon until the one taken is gone, and "
	"gives no walk-over ammo.", "The big-team set: a wider pool for large maps, with timed drops of power weapons." };
static const char *const spawner_look_values[] = { "RACKS", "CLASSIC + HOLOGRAMS", "CLASSIC" };
static const char *const spawner_look_help[] = { "Each spot is a rack or a power pad: a hologram of the next weapon "
	"fills as its timer runs, and the weapon set decides when it returns.", "Plain weapons on the ground, each spot one "
	"weapon on a fixed timer, with a hologram of the weapon filling on its spot while it is away.", "The same spots with "
	"plain weapons on the ground: each weapon returns on a fixed timer, as in Halo CE, with no holograms." };
static const char *const spawner_randomize_values[] = { "EVERY GAME", "EVERY ROUND", "EVERY SPAWN" };
static const char *const spawner_randomize_help[] = { "Each rack draws its weapon from its class as the game starts "
	"and keeps it all game; racks of a class share the draw, so no two hold the same weapon while others remain.",
	"The same, drawn again as each round starts.", "Each time a rack's weapon returns, the next one of its class is drawn." };
static const char *const map_grenades_help[] = { "The map's grenades appear where its designers placed them.",
	"No grenades on the map: players have only the ones they spawn with." };
static const char *const equipment_values[] = { "MAP'S OWN", "GENERIC" };
static const char *const equipment_help[] = { "You start with the weapons the map designers chose for the map.",
	"You start with the generic weapons on every map." };
static const char *const loadout_values[] = { "CATEGORY", "CUSTOM" };
static const char *const loadout_help[] = { "The weapons follow the weapon set.",
	"Everyone starts with the primary and secondary weapons below." };
/* the game's own weapons (values 0-11); the weapons after them come from the registry (weapon_row) */
static const char *const loadout_weapon_values[] = { "NONE", "RANDOM", "ASSAULT RIFLE", "PISTOL", "SHOTGUN",
	"SNIPER RIFLE", "ROCKET LAUNCHER", "PLASMA PISTOL", "PLASMA RIFLE", "NEEDLER", "FUEL ROD",
	"FLAMETHROWER" };
static const char *const primary_help[] = { "The weapon everyone spawns with in hand. Lists the stock weapons and "
	"the weapons of the weapon cache (WEAPON PACKS)." };
static const char *const secondary_help[] = { "The weapon everyone spawns with on their back. Lists the stock weapons "
	"and the weapons of the weapon cache (WEAPON PACKS)." };
static const char *const weapon_packs_values[] = { "NONE" };
static const char *const weapon_packs_help[] = { "Turn the weapon packs the game adds on or off, and choose which "
	"can be start weapons." };
static const char *const name_values[] = { "" };
static const char *const name_help[] = { "The gametype's name, up to eleven characters. SAVE AS NEW keeps it." };
static const char *const pack_help_br[] = { "The battle rifle is not added to the map.",
	"The battle rifle pack is added to the map: the game may spawn and give it." };
static const char *const pack_help_smg[] = { "The SMG is not added to the map.",
	"The SMG pack is added to the map: the game may spawn and give it." };
static const char *const pack_help_smg_silenced[] = { "The suppressed SMG is not added to the map.",
	"The suppressed SMG pack is added to the map: the game may spawn and give it." };
static const char *const pack_help_carbine[] = { "The carbine is not added to the map.",
	"The carbine pack is added to the map: the game may spawn and give it." };
static const char *const pack_help_ar_silenced[] = { "The suppressed assault rifle is not added to the map.",
	"The suppressed assault rifle pack is added to the map: the game may spawn and give it." };
static const char *const pack_help_dmr[] = { "The DMR is not added to the map.",
	"The DMR pack is added to the map: the game may spawn and give it." };
static const char *const pack_help_evo_rifle[] = { "The EVO RIFLE is not added to the map.",
	"The EVO RIFLE pack is added to the map: the game may spawn and give it." };
static const char *const pack_help_needler[] = { "The NEEDLER is not added to the map.",
	"The NEEDLER pack is added to the map: it takes the place of the map's own needler, and the game may give it." };
static const char *const pack_help_sniper_bolt[] = { "The bolt-action sniper is not added to the map.",
	"The bolt-action sniper pack is added to the map: the game may spawn and give it." };
static const char *const pack_help_magnum_scoped[] = { "Suppressed, with a 2x scope.",
	"Suppressed, with a 2x scope." };
static const char *const pack_help_brute_shot[] = { "The brute shot is not added to the map.",
	"The brute shot pack is added to the map: the game may spawn and give it." };
static const char *const pack_help_ar_modern[] = { "The combat assault rifle is not added to the map.",
	"The combat assault rifle pack is added to the map: the game may spawn and give it." };
static const char *const pack_help_sidearm[] = { "The sidearm is not added to the map.",
	"The sidearm pack is added to the map: the game may spawn and give it." };
static const char *const pack_help_energy_sword[] = { "The energy sword is not added to the map.",
	"The energy sword pack is added to the map: the game may spawn and give it." };
static const char *const packs_on_map_help[] = { "The map's weapons are the game's own.",
	"The map's assault rifles and snipers become AE's, and on a Halo 2 map its magnums and brute shots too." };
static const char *const packs_all_help[] = { "No weapon pack is added to the map, and none can be a start weapon.",
	"Every weapon pack this PC has is added to the map, and any can be a start weapon. A game that names a pack "
	"only some players have keeps those players out." };
static const char *const frags_values[] = { "GAME'S OWN", "NONE", "1", "2", "3", "4" };
static const char *const frags_help[] = { "Players start with the game's own number of frag grenades.",
	"Players start with no frag grenades, and no plasma grenades unless STARTING PLASMAS gives them.",
	"Players start with one frag grenade.",
	"Players start with two frag grenades.", "Players start with three frag grenades.",
	"Players start with four frag grenades." };
static const char *const plasmas_help[] = { "Players start with the game's own number of plasma grenades.",
	"Players start with no plasma grenades.", "Players start with one plasma grenade.",
	"Players start with two plasma grenades.", "Players start with three plasma grenades.",
	"Players start with four plasma grenades." };
static const char *const bottomless_help[] = { "A shot takes a round from the magazine, as in Halo CE.",
	"A shot takes nothing from the magazine and adds no heat; you still reload when you like." };
static const char *const grenades_help[] = { "Everyone has an unlimited supply of grenades.",
	"Each player carries up to four grenades of each type." };
static const char *const ammo_help[] = { "Weapons run out of ammo as in Halo CE.",
	"A reload takes nothing from your reserve, and energy weapons never run down." };

static const char *const vehicle_respawn_values[] = { "NEVER", "30 SECONDS", "60 SECONDS", "90 SECONDS", "2 MINUTES",
	"3 MINUTES", "5 MINUTES" };
static const char *const vehicle_respawn_help[] = { "How long a vehicle waits to respawn; heavier ones take longer (a "
	"tank 3x); NEVER: 30 s when destructible." };
static const char *const vehicles_destructible_help[] = { "Gunfire and explosives damage vehicles, and destroy them; one cannot "
	"die while someone rides in it.", "As Halo CE: vehicles never die." };
static const char *const vehicle_set_values[] = { "DEFAULT", "NONE", "WARTHOGS", "GHOSTS", "SCORPIONS",
	"ROCKET WARTHOGS", "BANSHEES", "GUN TURRETS", "PC", "CUSTOM" };
static const char *const vehicle_set_help[] = { "The map's default vehicles.", "No vehicles; you travel on foot.",
	"Warthogs only.", "Ghosts only.", "Scorpion tanks only.", "Rocket warthogs only.", "Banshees only.",
	"Covenant gun turrets only.", "Every vehicle the map places, as Halo PC places them.",
	"Choose how many of each vehicle below." };
static const char *const count_values[] = { "NONE", "1", "2", "3", "4" };
static const char *const count_help[] = { "How many of this vehicle the map may place. Changing it makes the set "
	"CUSTOM." };

static const char *const death_bonus_help[] = { "Each time you respawn you run a little faster, which helps newer "
	"players keep up.", "You run at the same speed however often you die." };
static const char *const kill_penalty_help[] = { "Each time you kill another player you run a little slower, a "
	"handicap for sharp shooters.", "You run at the same speed however many players you kill." };
static const char *const kill_order_help[] = { "You only score by killing your designated target, which changes with "
	"each kill.", "Every kill counts toward your score." };
static const char *const assault_help[] = { "You must carry your own flag into the opposing base to score.",
	"You must capture the enemy flag and bring it back to your own base." };
static const char *const single_flag_values[] = { "OFF", "1 MINUTE", "2 MINUTES", "3 MINUTES", "5 MINUTES",
	"10 MINUTES" };
static const char *const single_flag_help[] = { "OFF: each team has its own flag. A time: one flag on the map, and "
	"the teams swap offense and defense on that clock." };
static const char *const must_reset_help[] = { "You cannot return a dropped flag by touching it; it returns itself "
	"after a while.", "A dropped flag returns to its base when its own team walks over it." };
static const char *const at_home_help[] = { "Your own flag must be at home for you to score.",
	"You can score even while the enemy holds your flag." };
static const char *const moving_hill_help[] = { "During the game the hill moves to a random place.",
	"The hill stays in the same place." };
static const char *const trait_values[] = { "NONE", "INVISIBLE", "EXTRA DAMAGE", "DAMAGE RESISTANT" };
static const char *const trait_with_help[] = { "No special ability while you carry the ball.",
	"You are invisible to the other players while you carry the ball.", "You do extra damage while you carry the ball.",
	"You take less damage while you carry the ball." };
static const char *const trait_without_help[] = { "No special ability while you do not carry the ball.",
	"Only the ball carrier is visible; everyone else is invisible.", "Players without the ball do extra damage.",
	"Players without the ball take less damage." };
static const char *const speed_values[] = { "NORMAL", "SLOW", "FAST" };
static const char *const speed_help[] = { "You run at the same speed with or without the ball.",
	"You run slower than the others while you carry the ball.", "You run faster than the others while you carry the ball." };
static const char *const ball_type_values[] = { "NORMAL", "REVERSE TAG", "JUGGERNAUT" };
static const char *const ball_type_help[] = { "Hold the ball as long as you can.",
	"The first player to score a kill becomes It; others become It by killing It. There is no ball.",
	"The first player to kill becomes the Juggernaut and scores for all kills. There is no ball." };
static const char *const random_start_help[] = { "The ball appears at random places on the map.",
	"The ball always appears at the same place." };
static const char *const ball_count_values[] = { "1", "2", "3", "4", "5", "6", "7", "8", "9", "10", "11", "12", "13",
	"14", "15", "16" };
static const char *const ball_count_help[] = { "How many balls are on the map at once, from 1 to 16." };
static const char *const ball_melee_values[] = { "STOCK", "LETHAL" };
static const char *const ball_melee_help[] = { "The ball carrier's melee is as in Halo CE: it takes the shield and a "
	"little health, and kills from behind.", "The ball carrier's melee kills in one hit, shields and all." };
static const char *const race_type_values[] = { "NORMAL", "ANY ORDER", "RALLY" };
static const char *const race_type_help[] = { "You reach all the flags in order to complete a lap.",
	"You touch all the flags in any order to complete a lap.",
	"Everyone races to the same point; the first to reach it scores a lap." };
static const char *const team_scoring_values[] = { "MINIMUM", "MAXIMUM", "SUM" };
static const char *const team_scoring_help[] = { "A team is ranked by its lowest-scoring member.",
	"A team's score is its highest-scoring member's.", "A team's score is the sum of its members' scores." };
static const char *const arm_time_values[] = { "ON CONTACT", "1 SECOND", "3 SECONDS", "5 SECONDS", "10 SECONDS" };
static const char *const arm_time_help[] = { "The bomb scores the moment its carrier reaches the goal, as in Grifball.",
	"The carrier stands in the goal for a second to arm the bomb; leaving the goal starts it over.",
	"The carrier stands in the goal for three seconds to arm the bomb; leaving the goal starts it over.",
	"The carrier stands in the goal for five seconds to arm the bomb; leaving the goal starts it over.",
	"The carrier stands in the goal for ten seconds to arm the bomb; leaving the goal starts it over." };
static const char *const reset_time_values[] = { "NEVER", "10 SECONDS", "15 SECONDS", "30 SECONDS", "60 SECONDS" };
static const char *const reset_time_help[] = { "A dropped bomb lies where it fell until someone picks it up.",
	"A dropped bomb nobody touches for 10 seconds goes back to its spawn.",
	"A dropped bomb nobody touches for 15 seconds goes back to its spawn.",
	"A dropped bomb nobody touches for 30 seconds goes back to its spawn.",
	"A dropped bomb nobody touches for a minute goes back to its spawn." };
static const char *const round_time_values[] = { "NONE", "1 MINUTE", "2 MINUTES", "3 MINUTES", "5 MINUTES",
	"10 MINUTES" };
static const char *const round_time_help[] = { "A round lasts until a team scores.",
	"A round ends after a minute without a score, and a new one starts.",
	"A round ends after two minutes without a score, and a new one starts.",
	"A round ends after three minutes without a score, and a new one starts.",
	"A round ends after five minutes without a score, and a new one starts.",
	"A round ends after ten minutes without a score, and a new one starts." };
static const char *const new_round_help[] = { "After a goal everyone goes back to their own end, whole again, and a new "
	"round starts.", "After a goal the bomb goes back to its spawn and play goes on." };
static const char *const melee_only_help[] = { "No guns, grenades or powerups: a sword where the map has one, else "
	"fists. The start weapons are set to none.", "The start weapons and the map's weapons as set in EQUIPMENT." };
static const char *const bomb_drop_help[] = { "Search and Destroy: the carrier drops the bomb at their feet by holding "
	"the action button with nothing in reach.", "Search and Destroy: the bomb is dropped only when its carrier dies." };
static const char *const bomb_traits_values[] = { "NONE", "GRIFBALL", "OPEN PITCH" };
static const char *const bomb_traits_help[] = { "Everyone plays as usual; the carrier is highlighted.",
	"One hit kills (10% health, double damage, no shields); the carrier is faster and has an overshield.",
	"Grifball's, everyone 175% fast and the carrier 200%: for a big map." };
static const char *const objectives_values[] = { "MOTION SENSOR", "NAV POINTS", "NONE", "LINE OF SIGHT" };
static const char *const objectives_help[] = { "The objectives (hills, flags, balls) show on your motion sensor.",
	"The objectives have markers on screen.", "The objectives show neither on the motion sensor nor on screen.",
	"The objectives have markers on screen only while you can see them." };

static const char *const health_values[] = { "HALO CE", "REACH", "HALO 2", "HALO 3" };
static const char *const health_help[] = { "Your health only comes back with a health pack.",
	"Health comes back 4 s after you were last hurt, up to the top of its third; shields refill "
	"in 3 s. Packs fill the rest.", "Your health comes back 10 s after you were last hurt, with or "
	"without shields.", "The same as HALO 2: your health comes back 10 s after you were last hurt." };
static const char *const hijack_values[] = { "OFF", "ENEMIES", "ANYONE" };
static const char *const hijack_help[] = { "A player's driver seat can't be taken.",
	"Press the action button by the driver's seat of a slow vehicle an enemy drives to throw him out and take it. An "
	"enemy riding in another seat no longer keeps you out of a free one.",
	"As ENEMIES, but teammates can be thrown out too." };
static const char *const mixed_vehicles_values[] = { "OFF", "ON" };
static const char *const mixed_vehicles_help[] = { "An enemy riding in a vehicle keeps you out of its free seats.",
	"Enemies can ride in the same vehicle." };
static const char *const shield_bleed_values[] = { "CLASSIC", "HALO 2" };
static const char *const shield_bleed_help[] = {
	"When a shield pops, the damage left over goes on to health as in HALO CE.",
	"When a shield pops, the damage left over goes on to health without the shield's own multiplier: weapons strong "
	"against shields carry less into health, explosions more." };
static const char *const melee_values[] = { "CLASSIC", "MODERN" };
static const char *const melee_help[] = {
	"A melee hits as in Halo CE: after the shield breaks it can take a second blow.",
	"A melee finishes: it kills a player whose shield is down or nearly down, and always from behind. Every weapon's "
	"melee reaches the same." };
static const char *const fall_stun_help[] = {
	"A hard landing freezes you for a moment: no moving or jumping, as in Halo CE.",
	"A hard landing never freezes you: you keep moving and can jump at once. Fall damage is the FALL DAMAGE row's." };
static const char *const player_model_values[] = { "STANDARD", "MODEL 1", "MODEL 2", "MODEL 3", "MODEL 4" };
#define PLAYER_MODEL_PACK_HELP "Every player looks like the biped of the pack in this slot. Weapons, vehicles, speed, shield and " \
	"health stay the game's own. A machine that has not the same biped packs cannot join."
static const char *const player_model_help[] = {
	"Every player is the map's own biped.", PLAYER_MODEL_PACK_HELP, PLAYER_MODEL_PACK_HELP, PLAYER_MODEL_PACK_HELP,
	PLAYER_MODEL_PACK_HELP };
static char const *player_model_names[4];
static const char *const fall_values[] = { "OFF", "CLASSIC", "HALO 2" };
static const char *const fall_help[] = { "Landings never hurt, from any height. Pits and leaving the map still kill.",
	"A hard landing hurts, and a long enough fall kills, as the map says.",
	"Landings hurt from 6 world units, and a fall past 14 kills, whatever the map says." };
static const char *const spread_values[] = { "OFF", "FIRST SHOT", "FULL" };
static const char *const spread_help[] = { "The pistol and sniper rifle spread as in stock Halo.",
	"The pistol's first shot from rest, and every unzoomed sniper rifle shot, go exactly where you aim.",
	"Every pistol and sniper rifle shot goes exactly where you aim, held fire too: no spread and no bloom." };
static const char *const feedback_values[] = { "HALO CE", "ARENA EVOLVED" };
static const char *const feedback_help[] = { "Shields and hits look as in Halo CE.",
	"Shields show their state: a pop when one headshot will finish, a flicker while down, a sweep as they recharge; "
	"a blood pop on the kill. No damage change." };
static const char *const drop_values[] = { "HALO CE", "ALWAYS", "EXCEPT POWER" };
static const char *const drop_help[] = { "As Halo CE: your spawn's second weapon vanishes when you die.",
	"Both your weapons drop when you die, and stay 30 seconds.",
	"Both drop and stay 30 seconds, but a holstered rocket launcher, sniper rifle or shotgun vanishes." };
static const char *const practice_help[] = { "Weapons and powerups respawn as the map sets.",
	"Every weapon and powerup respawns every 30 seconds, for practising grenade tricks." };
static const char *const timers_values[] = { "OFF", "HUD", "HUD + WAYPOINTS", "LINE OF SIGHT" };
static const char *const timers_help[] = { "No timers: learn the spawns the hard way.",
	"When the power items (rockets, sniper, shotgun, overshield, camo) spawn, in a list for everyone.",
	"The power items' list, and waypoints over their spots from 10 seconds before they spawn, seen through walls.",
	"Waypoints over the power items' spots only while you can see them, from 10 seconds before they spawn." };
static const char *const training_help[] = { "No training aids.",
	"Waypoints over the power items as they come up, and the player spawns. For learning a map." };
static const char *const spawn_heat_help[] = { "Spawn markers show where players are likely to spawn next (with "
	"TRAINING).", "Plain spawn markers for everyone." };

static const char *const preset_values[] = { "CUSTOM", "SPLIT SCREEN" };
static const char *const preset_help[] = { "SILENT MOVEMENT and SILENT WEAPONS as set below.",
	"For players sharing speakers: SILENT MOVEMENT and SILENT WEAPONS both SILENT." };
static const char *const silent_values[] = { "NORMAL", "JUST ME", "SILENT" };
static const char *const movement_help[] = { "Footsteps, jumps and landings sound as in Halo CE.",
	"You hear your own footsteps, jumps and landings; everyone else moves silently. Only Arena Evolved players can join.",
	"Nobody's footsteps, jumps or landings make a sound, yours included. Only Arena Evolved players can join." };
static const char *const weapons_help[] = { "Readying and putting away weapons sound as in Halo CE.",
	"You hear your own weapon swaps; everyone else's are silent. Only Arena Evolved players can join.",
	"Nobody's weapon swaps make a sound, yours included. Only Arena Evolved players can join." };

/* (JUMP HEIGHT's, GRAVITY's and PLAYER SPEED's: percents of the map's own) */
static const char *const percent_values[] = { "50%", "60%", "70%", "80%", "90%", "100%", "110%", "120%", "130%",
	"140%", "150%", "160%", "170%", "180%", "190%", "200%" };
static const char *const jump_help[] = { "How high players jump: 100% is the map's own jump. A map's own jump height, "
	"where its layout has one, replaces it. Players on builds without it jump as the map has it." };
static const char *const gravity_help[] = { "How hard players are pulled down: 100% is the map's own. Less floats "
	"your jumps higher and lands your falls softer. Grenades, vehicles and bodies keep the map's own." };
static const char *const player_speed_help[] = { "How fast players move on foot: 100% is the map's own. A flag or "
	"bomb carrier's speed goes on top. Players on builds without it move at the map's own speed." };
static const char *const marks_walls_help[] = { "A teammate's enemy mark shows only while you could see the spot.",
	"A teammate's enemy mark shows through walls." };
static const char *const crosshairs_help[] = { "Everyone sees each weapon's own reticle. A player's RETICLE SIZE, SCALING and COLOR still apply.",
	"Each player's own crosshair from SETTINGS > HUD > RETICLE shows. Players on older builds see their weapon's own reticle." };
static const char *const spawns_values[] = { "CLASSIC", "MODERN" };
static const char *const spawns_help[] = { "Halo CE's own spawns.",
	"Modern spawns: you come back away from enemies and danger, near living teammates, out of the enemy's sight." };
static const char *const nhe_values[] = { "BY VEHICLE SET", "VANILLA", "TIMER ONLY", "CLASSIC & TIMER", "CLASSIC & POWERUPS",
	"TRAINING" };
static const char *const nhe_help[] = { "NHE's maps only: the vehicle set picks NHE's mode, as NHE did.",
	"NHE's maps: no timers, as retail with NHE's messages.", "NHE's maps: NHE's talking and on-screen timers.",
	"NHE's maps: NHE's talking and on-screen timers (its host teleport stays off).",
	"NHE's maps: NHE's timers and its powerup calls.",
	"NHE's maps: NHE's training: the countdown, spawn markers, randoms and waypoints." };
static const char *const nhe_extras_help[] = { "Stock teams and camera.", "As Halo 1: NHE: everyone joins red and keeps "
	"their colour between games, the dead camera stays on you, and the match clock counts up." };

/* OpenCE's gametypes (game_modes.c; its OPENCE OPTIONS screen's words, tools/port_settings.py's OPENCE_ROWS) */
static const char *const opence_mode_values[] = { "NONE", "SWAT", "INFECTION", "GUN GAME" };
static const char *const opence_mode_help[] = { "Slayer's own rules.",
	"OpenCE's SWAT: no shields, and a shot to the head kills.",
	"OpenCE's Infection: humans killed join the zombies, who win when no human is left. Teams.",
	"OpenCE's Gun Game: each kill gives the next weapon; a kill with the last wins. Free for all." };
static const char *const hardcore_help[] = { "The motion sensor and aim assist as the gametype has them.",
	"OpenCE's Hardcore: no motion sensor, no aim assist, and a kill restores the killer's health and shields." };
static const char *const zombies_values[] = { "1", "2", "3", "4", "8", "16" };
static const char *const zombies_help[] = { "The zombies chosen when the round starts (a human is always left)." };
static const char *const zombie_speed_values[] = { "100%", "110%", "125%", "150%", "175%", "200%" };
static const char *const zombie_speed_help[] = { "How fast zombies move, of a human's speed." };
static const char *const skull_damage_values[] = { "100%", "150%", "200%", "250%" };
static const char *const skull_damage_help[] = { "The damage of a zombie's skull's melee." };
static const char *const zombie_respawn_values[] = { "1 SECOND", "3 SECONDS", "5 SECONDS", "10 SECONDS", "15 SECONDS",
	"30 SECONDS" };
static const char *const zombie_respawn_help[] = { "How long a dead zombie waits to respawn." };
static const char *const infection_countdown_values[] = { "NONE", "5 SECONDS", "10 SECONDS", "15 SECONDS",
	"30 SECONDS" };
static const char *const infection_countdown_help[] = { "How long the round waits, once two players are alive, before "
	"the first zombies are chosen." };
static const char *const zombie_shields_help[] = { "Zombies have no shields.", "Zombies have shields, as humans do." };
static const char *const gun_order_values[] = { "STRONGEST FIRST", "WEAKEST FIRST", "RANDOM" };
static const char *const gun_order_help[] = { "From the rocket launcher to the pistol.",
	"From the pistol to the rocket launcher.", "In an order the host draws for each game." };
static const char *const melee_demotes_help[] = { "A melee kill takes nothing from the victim.",
	"A melee kill takes the victim back a weapon." };


/* ---------- the second-generation game's settings (the AE block, ae_variant_ext_rules.h) */

static const char *const x_rounds_values[] = { "GAMETYPE'S", "1", "2", "4", "6", "BEST OF 3", "BEST OF 5", "BEST OF 7" };
static const char *const x_rounds_help[] = { "How many rounds a game plays. GAMETYPE'S plays it as one game; best of plays "
	"until a team has won most of them." };
static const char *const x_round_time_values[] = { "NONE", "1:00", "2:00", "3:00", "4:00", "5:00", "6:00", "8:00", "10:00",
	"15:00", "20:00" };
static const char *const x_round_time_help[] = { "How long each round lasts. When it runs out the round ends." };
static const char *const x_rounds_reset_help[] = { "Each round starts the map fresh: weapons, vehicles and power-ups back "
	"in place.", "The map carries on from round to round." };
static const char *const x_resolve_ties_help[] = { "A tied game stays a tie.",
	"A tied game plays on until a team or player takes the lead." };
static const char *const x_respawn_modifier_values[] = { "NONE", "INHERITANCE", "CYCLING" };
static const char *const x_respawn_modifier_help[] = { "Each player waits their own respawn time.",
	"A player who dies comes back with the teammate who is already waiting.",
	"A team's players come back together, in waves of the respawn time." };
static const char *const x_damage_resistance_help[] = { "Players take normal damage.", "Players take half damage." };
static const char *const x_extra_damage_help[] = { "Players deal normal damage.", "Players deal double damage." };
static const char *const x_overshields_help[] = { "Players spawn with normal shields.",
	"Players spawn with an overshield." };
static const char *const x_max_active_values[] = { "ALL", "2", "3", "4", "5", "6", "7", "8", "9", "10", "11", "12", "13",
	"14", "15", "16" };
static const char *const x_max_active_help[] = { "How many players play at once. The others wait their turn and come in "
	"as players die." };
static const char *const x_weapon_respawn_values[] = { "MAP'S", "NONE", "HALF", "DOUBLE" };
static const char *const x_weapon_respawn_help[] = { "Map weapons come back as the map sets.",
	"A map weapon taken never comes back.", "Map weapons come back in half the time.",
	"Map weapons take twice as long to come back." };
static const char *const x_camo_map_help[] = { "Active camo power-ups spawn on the map.",
	"No active camo power-ups on the map." };
static const char *const x_overshield_map_help[] = { "Overshield power-ups spawn on the map.",
	"No overshield power-ups on the map." };
static const char *const x_death_loss_help[] = { "Dying costs nothing.", "Dying costs a point." };
static const char *const x_suicide_loss_help[] = { "A suicide costs nothing.", "A suicide costs a point." };
static const char *const x_bonus_points_help[] = { "A kill is worth a point.",
	"A kill is worth a point, and more for killing the leader or killing sprees." };
static const char *const x_hill_moves_values[] = { "GAMETYPE'S", "30 SEC", "1 MIN", "2 MIN", "3 MIN", "5 MIN" };
static const char *const x_hill_moves_help[] = { "How often the hill moves. GAMETYPE'S moves it as MOVING HILL sets." };
static const char *const x_uncontested_help[] = { "The hill scores for whoever holds it, even when an enemy is in it.",
	"The hill scores only while nobody else is in it." };
static const char *const x_team_time_help[] = { "A team scores a point a second while it holds the hill.",
	"A team scores a point a second for each of its players in the hill." };
static const char *const x_hill_camo_help[] = { "No camo in the hill.", "Players in the hill are camouflaged." };
static const char *const x_hill_resistance_help[] = { "Normal damage in the hill.", "Players in the hill take half damage." };
static const char *const x_hill_damage_help[] = { "Normal damage in the hill.", "Players in the hill deal double damage." };
static const char *const x_territories_mode_help[] = { "King of the hill.",
	"Territories: teams take places on the map by standing in them, and score a point a second for each they hold." };
static const char *const x_territories_values[] = { "MAP'S", "1", "2", "3", "4", "5", "6", "7", "8" };
static const char *const x_territories_help[] = { "How many territories are in play (at most the map's places)." };
static const char *const x_seconds_values[] = { "DEFAULT", "3 SEC", "5 SEC", "10 SEC", "15 SEC", "20 SEC", "30 SEC" };
static const char *const x_control_help[] = { "How long a team stands in a territory, alone, to take it." };
static const char *const x_contest_help[] = { "How long an enemy stands in a team's territory to make it neutral again." };
static const char *const x_waypoint_values[] = { "GAMETYPE'S", "ALWAYS", "NEUTRAL", "TEAM CONTROL", "OFF" };
static const char *const x_ball_waypoint_help[] = { "The ball's waypoint shows as the gametype has it.",
	"The ball's waypoint always shows.", "The ball's waypoint shows while nobody holds it.",
	"The ball's waypoint shows while a team holds it.", "The ball has no waypoint." };
static const char *const x_ball_camo_help[] = { "The carrier is seen.", "The carrier is camouflaged." };
static const char *const x_ball_toughness_help[] = { "The carrier takes normal damage.", "The carrier takes half damage." };
static const char *const x_ball_vehicles_help[] = { "The carrier can drive and ride.",
	"The carrier can't get into vehicles." };
static const char *const x_movement_values[] = { "GAMETYPE'S", "SLOW", "NORMAL", "FAST" };
static const char *const x_jug_movement_help[] = { "The juggernaut moves as the gametype has it." , "The juggernaut is slow.",
	"The juggernaut moves at normal speed.", "The juggernaut is fast." };
static const char *const x_jug_camo_help[] = { "The juggernaut is seen.", "The juggernaut is camouflaged." };
static const char *const x_jug_resistance_help[] = { "The juggernaut takes normal damage.",
	"The juggernaut takes half damage." };
static const char *const x_jug_damage_help[] = { "The juggernaut deals normal damage.", "The juggernaut deals double damage." };
static const char *const x_jug_ammo_help[] = { "The juggernaut's ammo runs out.", "The juggernaut never runs out of ammo." };
static const char *const x_jug_overshield_help[] = { "The juggernaut has normal shields.",
	"The juggernaut has an overshield." };
static const char *const x_jug_sensor_help[] = { "The juggernaut's motion sensor is the gametype's.",
	"The juggernaut's motion sensor shows every moving player, whatever the gametype's sensor setting." };
static const char *const x_jug_betrayal_help[] = { "A team kill costs the killer nothing.",
	"A player who kills a teammate loses a point, never going below none (AE's Juggernaut games)." };
static const char *const x_flag_reset_values[] = { "GAMETYPE'S", "5 SEC", "10 SEC", "15 SEC", "30 SEC", "45 SEC", "60 SEC" };
static const char *const x_flag_reset_help[] = { "How long a dropped flag lies before it goes back." };
static const char *const x_flag_pickup_values[] = { "TOUCH", "HOLD" };
static const char *const x_flag_pickup_help[] = { "Run over the enemy flag to take it.",
	"Hold the action button by the enemy flag to take it, as a weapon is picked up. Your own flag goes home as FLAG "
	"RETURN says." };
static const char *const x_flag_return_values[] = { "HALO CE", "HALO 2", "STAND-BY" };
static const char *const x_flag_return_help[] = {
	"A dropped flag goes back after its time (17 s, or FLAG RESET TIME), or when its team touches it (unless FLAG MUST "
	"RESET).",
	"As HALO CE, 30 s, but the time stops while an enemy is by the flag.",
	"Its team stands by a dropped flag to send it back: 30 s alone, faster with one or two defenders by it; a touch does "
	"nothing, and an enemy by it stops the count." };
static const char *const x_sudden_death_help[] = { "The game ends on time.",
	"At time up, a game with its objective in play goes on until it is settled." };
static const char *const x_slow_help[] = { "The carrier moves at normal speed.", "The carrier is slowed." };
static const char *const x_flag_melee_help[] = { "A blow with the flag deals normal damage.", "A blow with the flag kills." };
static const char *const x_flag_camo_help[] = { "The flag carrier is seen.", "The flag carrier is camouflaged." };
static const char *const x_flag_resistance_help[] = { "The flag carrier takes normal damage.",
	"The flag carrier takes half damage." };
static const char *const x_flag_drive_help[] = { "The flag carrier can drive.", "The flag carrier can't drive (a passenger seat only)." };
static const char *const x_flag_waypoint_values[] = { "GAMETYPE'S", "ALWAYS", "AWAY FROM HOME", "OFF", "WHEN SPOTTED" };
static const char *const x_flag_waypoint_help[] = { "A team's own flag shows as the gametype has it.",
	"A team's own flag always shows.", "A team's own flag shows while it is away from home.",
	"A team's own flag never shows.",
	"A team's own flag shows while it is away from home; carried by an enemy, only while a teammate sees the carrier." };
static const char *const x_sticky_help[] = { "Stepping off the site loses the arming.",
	"Stepping off the site keeps the arming done so far." };
static const char *const x_bomb_touch_help[] = { "A dropped bomb goes back on its own.",
	"A defender touching a dropped bomb sends it back." };
static const char *const x_bomb_melee_help[] = { "A blow with the bomb deals normal damage.", "A blow with the bomb kills." };
static const char *const x_bomb_drive_help[] = { "The bomb carrier can drive.", "The bomb carrier can't drive (a passenger seat only)." };
static const char *const x_bomb_camo_help[] = { "The bomb carrier is seen.", "The bomb carrier is camouflaged." };
static const char *const x_bomb_resistance_help[] = { "The bomb carrier takes normal damage.",
	"The bomb carrier takes half damage." };
static const char *const x_bomb_type_values[] = { "GAMETYPE'S", "SINGLE", "NEUTRAL" };
static const char *const x_bomb_type_help[] = { "The bomb starts as the gametype has it.",
	"One team attacks each round and the bomb starts at its flag; the teams swap each round.",
	"One bomb in the middle of the map, anyone's to carry." };
static const char *const x_indicator_values[] = { "GAMETYPE'S", "ALWAYS", "UNCONTROLLED", "ARMED", "OFF" };
static const char *const x_indicator_help[] = { "Defenders see the bomb as the gametype has it.",
	"Defenders always see the bomb.", "Defenders see the bomb while nobody carries it.",
	"Defenders see the bomb once it is armed.", "Defenders never see the bomb." };

/* ---------- the rows */

#include "ae_setup_firefight_texts.inc"

#define VALUES(list) list, COUNT(list)
#define ROW(label, group, engines, team_only, ae, values, helps) \
	{ label, group, engines, team_only, ae, VALUES(values), VALUES(helps) }
#define VEHICLE_COUNT(label, team_only) ROW(label, AE_SG_VEHICLES, 0, team_only, 0, count_values, count_help)
/* (a row of the WEAPON PACKS screen, or of both screens) */
#define PAGE_ROW(label, page, values, helps) \
	{ label, AE_SG_WEAPONS, 0, 0, AE_SRC_AE, VALUES(values), VALUES(helps), page }

static struct ae_setup_row const rows[AE_SETUP_OPTIONS] =
{
	[AE_SO_KILLS_TO_WIN] = ROW("KILLS TO WIN", AE_SG_MATCH, ENGINE(AE_SETUP_ENGINE_SLAYER), 0, AE_SRC_CLASSIC, kills_values, kills_help),
	[AE_SO_CAPTURES_TO_WIN] = ROW("CAPTURES TO WIN", AE_SG_MATCH, ENGINE(AE_SETUP_ENGINE_CTF), 0, AE_SRC_CLASSIC, captures_values,
		captures_help),
	[AE_SO_HILL_SCORE] = ROW("SCORE TO WIN", AE_SG_MATCH, ENGINE(AE_SETUP_ENGINE_KING), 0, AE_SRC_CLASSIC, minutes_score_values,
		hill_help),
	[AE_SO_BALL_SCORE] = ROW("SCORE TO WIN", AE_SG_MATCH, ENGINE(AE_SETUP_ENGINE_ODDBALL), 0, AE_SRC_CLASSIC, minutes_score_values,
		ball_score_help),
	[AE_SO_LAPS_TO_WIN] = ROW("LAPS TO WIN", AE_SG_MATCH, ENGINE(AE_SETUP_ENGINE_RACE), 0, AE_SRC_CLASSIC, laps_values, laps_help),
	[AE_SO_ROUNDS_TO_WIN] = ROW("ROUNDS TO WIN", AE_SG_MATCH, BOMB, 0, AE_SRC_COMMUNITY, rounds_values, rounds_help),
	[AE_SO_TIME_LIMIT] = ROW("TIME LIMIT", AE_SG_MATCH, 0, 0, AE_SRC_CLASSIC, time_values, time_help),
	[AE_SO_COUNTDOWN] = ROW("PRE-GAME COUNTDOWN", AE_SG_MATCH, 0, 0, AE_SRC_AE, off_on, countdown_help),

	[AE_SO_X_SPLIT_JOIN] = ROW("JOIN IN PROGRESS: SPLIT SCREEN", AE_SG_MATCH, 0, 0, AE_SRC_AE, off_on, split_join_help),
	[AE_SO_NAME] = ROW("NAME", AE_SG_MATCH, 0, 0, AE_SRC_CLASSIC, name_values, name_help),

	[AE_SO_LIVES] = ROW("NUMBER OF LIVES", AE_SG_RESPAWN, 0, 0, AE_SRC_CLASSIC, lives_values, lives_help),
	[AE_SO_RESPAWN_TIME] = ROW("RESPAWN TIME", AE_SG_RESPAWN, 0, 0, AE_SRC_CLASSIC, respawn_values, respawn_help),
	[AE_SO_RESPAWN_GROWTH] = ROW("RESPAWN TIME GROWTH", AE_SG_RESPAWN, 0, 0, AE_SRC_CLASSIC, growth_values, growth_help),
	[AE_SO_SUICIDE_PENALTY] = ROW("SUICIDE PENALTY", AE_SG_RESPAWN, 0, 0, AE_SRC_CLASSIC, growth_values, suicide_help),
	[AE_SO_SHIELDS] = ROW("SHIELD TYPE", AE_SG_SPARTAN, 0, 0, AE_SRC_CLASSIC, shields_values, shields_help),
	[AE_SO_MAXIMUM_HEALTH] = ROW("MAXIMUM HEALTH", AE_SG_SPARTAN, 0, 0, AE_SRC_CLASSIC, health_amount_values, health_amount_help),
	[AE_SO_ACTIVE_CAMO] = ROW("ACTIVE CAMO", AE_SG_SPARTAN, 0, 0, AE_SRC_CLASSIC, on_off, camo_help),
	[AE_SO_MOTION_SENSOR] = ROW("MOTION SENSOR", AE_SG_SPARTAN, 0, 0, AE_SRC_CLASSIC, sensor_values, sensor_help),
	[AE_SO_SENSOR_RANGE] = ROW("SENSOR RANGE", AE_SG_SPARTAN, 0, 0, AE_SRC_AE, range_values, range_help),
	[AE_SO_ODD_MAN_OUT] = ROW("ODD MAN OUT", AE_SG_MATCH, 0, 0, AE_SRC_CLASSIC, yes_no, odd_man_help),
	[AE_SO_CONTROLLER_CROUCH] = ROW("CONTROLLER CROUCH", AE_SG_CONTROLS, 0, 0, AE_SRC_AE, crouch_values, crouch_help),
	[AE_SO_MELEE_UNZOOMS] = ROW("MELEE UNZOOMS", AE_SG_CONTROLS, 0, 0, AE_SRC_AE, on_off, melee_unzoom_help),
	[AE_SO_X_MELEE_LUNGE] = ROW("MELEE LUNGE", AE_SG_CONTROLS, 0, 0, AE_SRC_AE, melee_lunge_values, melee_lunge_help),
	[AE_SO_MOUSE_AIM_ASSIST] = ROW("MOUSE AIM ASSIST", AE_SG_CONTROLS, 0, 0, AE_SRC_AE, mouse_aim_values, mouse_aim_help),
	[AE_SO_HARDCORE] = ROW("HARDCORE", AE_SG_SPARTAN, 0, 0, AE_SRC_COMMUNITY, off_on, hardcore_help),

	[AE_SO_TEAM_PLAY] = ROW("TEAM PLAY", AE_SG_TEAMS, TEAM_ENGINES, 0, AE_SRC_CLASSIC, yes_no, team_play_help),
	[AE_SO_FRIENDLY_FIRE] = ROW("FRIENDLY FIRE", AE_SG_TEAMS, 0, 1, AE_SRC_CLASSIC, friendly_fire_values, friendly_fire_help),
	[AE_SO_FRIENDLY_SPLATTER] = ROW("FRIENDLY SPLATTER", AE_SG_TEAMS, 0, 1, AE_SRC_AE, splatter_values, splatter_help),
	[AE_SO_BETRAYAL_PENALTY] = ROW("BETRAYAL PENALTY", AE_SG_TEAMS, 0, 1, AE_SRC_CLASSIC, growth_values, betrayal_help),
	[AE_SO_X_KEEP_PARTIES] = ROW("KEEP PARTIES TOGETHER", AE_SG_TEAMS, 0, 1, AE_SRC_AE, on_off, x_keep_parties_help),
	[AE_SO_FORCE_EVEN_TEAMS] = ROW("FORCE EVEN TEAMS", AE_SG_TEAMS, 0, 1, AE_SRC_CLASSIC, off_on, even_teams_help),
	[AE_SO_FRIENDS_ON_SCREEN] = ROW("FRIENDS ON SCREEN", AE_SG_HUD, 0, 1, AE_SRC_CLASSIC, on_off, friends_help),

	[AE_SO_WEAPON_SET] = ROW("WEAPON SET", AE_SG_WEAPONS, 0, 0, AE_SRC_CLASSIC, weapon_set_values, weapon_set_help),
	[AE_SO_MAP_WEAPONS] = ROW("MAP WEAPONS", AE_SG_WEAPONS, 0, 0, AE_SRC_COMMUNITY, yes_no, map_weapons_help),
	[AE_SO_GRENADES_ON_MAP] = ROW("GRENADES ON MAP", AE_SG_WEAPONS, 0, 0, AE_SRC_AE, yes_no, map_grenades_help),
	[AE_SO_X_SHOOTABLE_GRENADES] = ROW("SHOOTABLE GRENADES", AE_SG_WEAPONS, 0, 0, AE_SRC_AE, off_on, shootable_grenades_help),
	[AE_SO_WEAPON_PACKS] = ROW("WEAPON PACKS", AE_SG_WEAPONS, 0, 0, AE_SRC_AE, weapon_packs_values, weapon_packs_help),
	[AE_SO_AE_WEAPONS] = ROW("AE WEAPONS", AE_SG_WEAPONS, 0, 0, AE_SRC_AE, off_on, ae_weapons_help),
	[AE_SO_AE_WEAPON_SET] = ROW("AE WEAPON SET", AE_SG_WEAPONS, 0, 0, AE_SRC_AE, ae_weapon_set_values, ae_weapon_set_help),
	[AE_SO_X_SPAWNER_LOOK] = ROW("WEAPON SPAWNS", AE_SG_WEAPONS, 0, 0, AE_SRC_AE, spawner_look_values, spawner_look_help),
	[AE_SO_X_SPAWNER_RANDOMIZE] = ROW("RANDOMIZE", AE_SG_WEAPONS, 0, 0, AE_SRC_AE, spawner_randomize_values,
		spawner_randomize_help),
	[AE_SO_PACK_BATTLE_RIFLE] = PAGE_ROW("BATTLE RIFLE PACK", AE_SETUP_PAGE_PACKS, off_on, pack_help_br),
	[AE_SO_PACK_SMG] = PAGE_ROW("SMG PACK", AE_SETUP_PAGE_PACKS, off_on, pack_help_smg),
	[AE_SO_PACK_SMG_SILENCED] = PAGE_ROW("SUPPRESSED SMG PACK", AE_SETUP_PAGE_PACKS, off_on,
		pack_help_smg_silenced),
	[AE_SO_PACK_CARBINE] = PAGE_ROW("CARBINE PACK", AE_SETUP_PAGE_PACKS, off_on, pack_help_carbine),
	[AE_SO_PACK_AR_SILENCED] = PAGE_ROW("SUPPRESSED AR PACK", AE_SETUP_PAGE_PACKS, off_on,
		pack_help_ar_silenced),
	[AE_SO_PACK_DMR] = PAGE_ROW("DMR PACK", AE_SETUP_PAGE_PACKS, off_on, pack_help_dmr),
	[AE_SO_PACK_EVO_RIFLE] = PAGE_ROW("EVO RIFLE PACK", AE_SETUP_PAGE_PACKS, off_on, pack_help_evo_rifle),
	[AE_SO_PACK_NEEDLER] = PAGE_ROW("NEEDLER PACK", AE_SETUP_PAGE_PACKS, off_on, pack_help_needler),
	[AE_SO_PACK_SNIPER_BOLT] = PAGE_ROW("BOLT SNIPER PACK", AE_SETUP_PAGE_PACKS, off_on, pack_help_sniper_bolt),
	[AE_SO_PACK_MAGNUM_SCOPED] = PAGE_ROW("HJ MAGNUM PACK", AE_SETUP_PAGE_PACKS, off_on, pack_help_magnum_scoped),
	[AE_SO_PACK_BRUTE_SHOT] = PAGE_ROW("BRUTE SHOT PACK", AE_SETUP_PAGE_PACKS, off_on, pack_help_brute_shot),
	[AE_SO_PACK_AR_MODERN] = PAGE_ROW("COMBAT AR PACK", AE_SETUP_PAGE_PACKS, off_on, pack_help_ar_modern),
	[AE_SO_PACK_SIDEARM] = PAGE_ROW("SIDEARM PACK", AE_SETUP_PAGE_PACKS, off_on, pack_help_sidearm),
	[AE_SO_PACK_ENERGY_SWORD] = PAGE_ROW("ENERGY SWORD PACK", AE_SETUP_PAGE_PACKS, off_on, pack_help_energy_sword),
	[AE_SO_PACKS_ON_MAP] = PAGE_ROW("PACK WEAPONS ON MAP", AE_SETUP_PAGE_PACKS, off_on, packs_on_map_help),
	[AE_SO_PACKS_ALL] = PAGE_ROW("WEAPON PACKS", AE_SETUP_PAGE_PACKS, off_on, packs_all_help),
	[AE_SO_STARTING_EQUIPMENT] = ROW("STARTING EQUIPMENT", AE_SG_LOADOUT, 0, 0, AE_SRC_CLASSIC, equipment_values, equipment_help),
	[AE_SO_STARTING_GRENADES] = ROW("STARTING FRAGS", AE_SG_LOADOUT, 0, 0, AE_SRC_AE, frags_values, frags_help),
	[AE_SO_X_STARTING_PLASMAS] = ROW("STARTING PLASMAS", AE_SG_LOADOUT, 0, 0, AE_SRC_AE, frags_values, plasmas_help),
	[AE_SO_LOADOUT] = ROW("LOADOUT", AE_SG_LOADOUT, 0, 0, AE_SRC_CLASSIC, loadout_values, loadout_help),
	[AE_SO_PRIMARY] = { "PRIMARY WEAPON", AE_SG_LOADOUT, 0, 0, 0, VALUES(loadout_weapon_values), VALUES(primary_help),
		AE_SETUP_PAGE_BOTH },
	[AE_SO_SECONDARY] = { "SECONDARY WEAPON", AE_SG_LOADOUT, 0, 0, 0, VALUES(loadout_weapon_values),
		VALUES(secondary_help), AE_SETUP_PAGE_BOTH },
	[AE_SO_INFINITE_GRENADES] = ROW("INFINITE GRENADES", AE_SG_WEAPONS, 0, 0, AE_SRC_CLASSIC, on_off, grenades_help),
	[AE_SO_INFINITE_AMMO] = ROW("INFINITE AMMO", AE_SG_WEAPONS, 0, 0, AE_SRC_AE, off_on, ammo_help),
	[AE_SO_BOTTOMLESS_CLIP] = ROW("BOTTOMLESS CLIP", AE_SG_WEAPONS, 0, 0, AE_SRC_AE, off_on, bottomless_help),

	[AE_SO_VEHICLE_RESPAWN] = ROW("VEHICLE RESPAWN TIME", AE_SG_VEHICLES, 0, 0, AE_SRC_CLASSIC, vehicle_respawn_values,
		vehicle_respawn_help),
	[AE_SO_X_HIJACK] = ROW("HIJACK", AE_SG_VEHICLES, 0, 0, AE_SRC_AE, hijack_values, hijack_help),
	[AE_SO_X_MIXED_VEHICLES] = ROW("MIXED-TEAM VEHICLES", AE_SG_VEHICLES, 0, 0, AE_SRC_AE, mixed_vehicles_values,
		mixed_vehicles_help),
	[AE_SO_VEHICLES_DESTRUCTIBLE] = ROW("VEHICLES DESTRUCTIBLE", AE_SG_VEHICLES, 0, 0, AE_SRC_AE, on_off,
		vehicles_destructible_help),
	[AE_SO_VEHICLE_SET_RED] = ROW("RED VEHICLES", AE_SG_VEHICLES, 0, 0, AE_SRC_CLASSIC, vehicle_set_values, vehicle_set_help),
	[AE_SO_VEHICLE_COUNT_RED + 0] = VEHICLE_COUNT("WARTHOGS", 0),
	[AE_SO_VEHICLE_COUNT_RED + 1] = VEHICLE_COUNT("GHOSTS", 0),
	[AE_SO_VEHICLE_COUNT_RED + 2] = VEHICLE_COUNT("SCORPIONS", 0),
	[AE_SO_VEHICLE_COUNT_RED + 3] = VEHICLE_COUNT("ROCKET WARTHOGS", 0),
	[AE_SO_VEHICLE_COUNT_RED + 4] = VEHICLE_COUNT("BANSHEES", 0),
	[AE_SO_VEHICLE_COUNT_RED + 5] = VEHICLE_COUNT("GUN TURRETS", 0),
	[AE_SO_VEHICLE_SET_BLUE] = ROW("BLUE VEHICLES", AE_SG_VEHICLES, 0, 1, AE_SRC_CLASSIC, vehicle_set_values, vehicle_set_help),
	[AE_SO_VEHICLE_COUNT_BLUE + 0] = VEHICLE_COUNT("WARTHOGS", 1),
	[AE_SO_VEHICLE_COUNT_BLUE + 1] = VEHICLE_COUNT("GHOSTS", 1),
	[AE_SO_VEHICLE_COUNT_BLUE + 2] = VEHICLE_COUNT("SCORPIONS", 1),
	[AE_SO_VEHICLE_COUNT_BLUE + 3] = VEHICLE_COUNT("ROCKET WARTHOGS", 1),
	[AE_SO_VEHICLE_COUNT_BLUE + 4] = VEHICLE_COUNT("BANSHEES", 1),
	[AE_SO_VEHICLE_COUNT_BLUE + 5] = VEHICLE_COUNT("GUN TURRETS", 1),

	[AE_SO_DEATH_BONUS] = ROW("DEATH BONUS", AE_SG_MODE, ENGINE(AE_SETUP_ENGINE_SLAYER), 0, AE_SRC_CLASSIC, yes_no, death_bonus_help),
	[AE_SO_KILL_PENALTY] = ROW("KILL PENALTY", AE_SG_MODE, ENGINE(AE_SETUP_ENGINE_SLAYER), 0, AE_SRC_CLASSIC, yes_no,
		kill_penalty_help),
	[AE_SO_KILL_IN_ORDER] = ROW("KILL IN ORDER", AE_SG_MODE, ENGINE(AE_SETUP_ENGINE_SLAYER), 0, AE_SRC_CLASSIC, yes_no,
		kill_order_help),
	[AE_SO_OPENCE_MODE] = ROW("OPENCE MODE", AE_SG_MODE, ENGINE(AE_SETUP_ENGINE_SLAYER), 0, AE_SRC_COMMUNITY, opence_mode_values,
		opence_mode_help),
	[AE_SO_INFECTION_ZOMBIES] = ROW("FIRST ZOMBIES", AE_SG_MODE, ENGINE(AE_SETUP_ENGINE_SLAYER), 0, AE_SRC_COMMUNITY, zombies_values,
		zombies_help),
	[AE_SO_INFECTION_SPEED] = ROW("ZOMBIE SPEED", AE_SG_MODE, ENGINE(AE_SETUP_ENGINE_SLAYER), 0, AE_SRC_COMMUNITY, zombie_speed_values,
		zombie_speed_help),
	[AE_SO_INFECTION_DAMAGE] = ROW("SKULL DAMAGE", AE_SG_MODE, ENGINE(AE_SETUP_ENGINE_SLAYER), 0, AE_SRC_COMMUNITY,
		skull_damage_values, skull_damage_help),
	[AE_SO_INFECTION_RESPAWN] = ROW("ZOMBIE RESPAWN", AE_SG_MODE, ENGINE(AE_SETUP_ENGINE_SLAYER), 0, AE_SRC_COMMUNITY,
		zombie_respawn_values, zombie_respawn_help),
	[AE_SO_INFECTION_COUNTDOWN] = ROW("INFECTION COUNTDOWN", AE_SG_MODE, ENGINE(AE_SETUP_ENGINE_SLAYER), 0, AE_SRC_COMMUNITY,
		infection_countdown_values, infection_countdown_help),
	[AE_SO_INFECTION_SHIELDS] = ROW("ZOMBIE SHIELDS", AE_SG_MODE, ENGINE(AE_SETUP_ENGINE_SLAYER), 0, AE_SRC_COMMUNITY, off_on,
		zombie_shields_help),
	[AE_SO_GUN_GAME_ORDER] = ROW("WEAPON ORDER", AE_SG_MODE, ENGINE(AE_SETUP_ENGINE_SLAYER), 0, AE_SRC_COMMUNITY, gun_order_values,
		gun_order_help),
	[AE_SO_GUN_GAME_MELEE] = ROW("MELEE DEMOTES", AE_SG_MODE, ENGINE(AE_SETUP_ENGINE_SLAYER), 0, AE_SRC_COMMUNITY, off_on,
		melee_demotes_help),
	[AE_SO_ASSAULT] = ROW("ASSAULT", AE_SG_MODE, ENGINE(AE_SETUP_ENGINE_CTF), 0, AE_SRC_CLASSIC, yes_no, assault_help),
	[AE_SO_SINGLE_FLAG] = ROW("SINGLE FLAG", AE_SG_MODE, ENGINE(AE_SETUP_ENGINE_CTF), 0, AE_SRC_CLASSIC, single_flag_values,
		single_flag_help),
	[AE_SO_FLAG_MUST_RESET] = ROW("FLAG MUST RESET", AE_SG_MODE, ENGINE(AE_SETUP_ENGINE_CTF), 0, AE_SRC_CLASSIC, yes_no,
		must_reset_help),
	[AE_SO_FLAG_AT_HOME] = ROW("FLAG AT HOME TO SCORE", AE_SG_MODE, ENGINE(AE_SETUP_ENGINE_CTF), 0, AE_SRC_CLASSIC, yes_no,
		at_home_help),
	[AE_SO_MOVING_HILL] = ROW("MOVING HILL", AE_SG_MODE, ENGINE(AE_SETUP_ENGINE_KING), 0, AE_SRC_CLASSIC, yes_no, moving_hill_help),
	[AE_SO_TRAIT_WITH_BALL] = ROW("TRAIT WITH BALL", AE_SG_MODE, ENGINE(AE_SETUP_ENGINE_ODDBALL), 0, AE_SRC_CLASSIC, trait_values,
		trait_with_help),
	[AE_SO_TRAIT_WITHOUT_BALL] = ROW("TRAIT WITHOUT BALL", AE_SG_MODE, ENGINE(AE_SETUP_ENGINE_ODDBALL), 0, AE_SRC_CLASSIC,
		trait_values, trait_without_help),
	[AE_SO_SPEED_WITH_BALL] = ROW("SPEED WITH BALL", AE_SG_MODE, ENGINE(AE_SETUP_ENGINE_ODDBALL), 0, AE_SRC_CLASSIC, speed_values,
		speed_help),
	[AE_SO_BALL_TYPE] = ROW("BALL TYPE", AE_SG_MODE, ENGINE(AE_SETUP_ENGINE_ODDBALL), 0, AE_SRC_CLASSIC, ball_type_values,
		ball_type_help),
	[AE_SO_RANDOM_START] = ROW("RANDOM START", AE_SG_MODE, ENGINE(AE_SETUP_ENGINE_ODDBALL), 0, AE_SRC_CLASSIC, yes_no,
		random_start_help),
	[AE_SO_BALL_COUNT] = ROW("BALLS", AE_SG_MODE, ENGINE(AE_SETUP_ENGINE_ODDBALL), 0, AE_SRC_CLASSIC, ball_count_values,
		ball_count_help),
	[AE_SO_BALL_MELEE] = ROW("BALL MELEE", AE_SG_MODE, ENGINE(AE_SETUP_ENGINE_ODDBALL), 0, AE_SRC_AE, ball_melee_values,
		ball_melee_help),
	[AE_SO_RACE_TYPE] = ROW("RACE TYPE", AE_SG_MODE, ENGINE(AE_SETUP_ENGINE_RACE), 0, AE_SRC_CLASSIC, race_type_values,
		race_type_help),
	[AE_SO_TEAM_SCORING] = ROW("TEAM SCORING", AE_SG_MODE, ENGINE(AE_SETUP_ENGINE_RACE), 1, AE_SRC_CLASSIC, team_scoring_values,
		team_scoring_help),
	[AE_SO_BOMB_ARM_TIME] = ROW("ARM TIME", AE_SG_MODE, BOMB, 0, AE_SRC_COMMUNITY, arm_time_values, arm_time_help),
	[AE_SO_BOMB_RESET_TIME] = ROW("BOMB RESET TIME", AE_SG_MODE, BOMB, 0, AE_SRC_COMMUNITY, reset_time_values, reset_time_help),
	[AE_SO_BOMB_ROUND_TIME] = ROW("ROUND TIME LIMIT", AE_SG_MODE, BOMB, 0, AE_SRC_COMMUNITY, round_time_values, round_time_help),
	[AE_SO_BOMB_NEW_ROUND] = ROW("NEW ROUND ON SCORE", AE_SG_MODE, BOMB, 0, AE_SRC_COMMUNITY, yes_no, new_round_help),
	[AE_SO_BOMB_MELEE_ONLY] = ROW("MELEE ONLY", AE_SG_MODE, BOMB, 0, AE_SRC_COMMUNITY, yes_no, melee_only_help),
	[AE_SO_BOMB_DROP] = ROW("BOMB DROP", AE_SG_MODE, BOMB, 0, AE_SRC_AE, yes_no, bomb_drop_help),
	[AE_SO_BOMB_TRAITS] = ROW("PLAYER TRAITS", AE_SG_MODE, BOMB, 0, AE_SRC_COMMUNITY, bomb_traits_values, bomb_traits_help),
	[AE_SO_OBJECTIVES] = ROW("OBJECTIVES", AE_SG_MODE, ALL_BUT_SLAYER, 0, AE_SRC_CLASSIC, objectives_values, objectives_help),

	[AE_SO_HEALTH] = ROW("HEALTH", AE_SG_SPARTAN, 0, 0, AE_SRC_AE, health_values, health_help),
	[AE_SO_X_SHIELD_BLEED] = ROW("SHIELD BLEED", AE_SG_SPARTAN, 0, 0, AE_SRC_AE, shield_bleed_values, shield_bleed_help),
	[AE_SO_X_MELEE] = ROW("MELEE", AE_SG_SPARTAN, 0, 0, AE_SRC_AE, melee_values, melee_help),
	[AE_SO_X_PLAYER_MODEL] = ROW("PLAYER MODEL", AE_SG_SPARTAN, 0, 0, AE_SRC_AE, player_model_values, player_model_help),
	[AE_SO_X_FALL_STUN] = ROW("FALL STUN", AE_SG_SPARTAN, 0, 0, AE_SRC_AE, on_off, fall_stun_help),
	[AE_SO_X_GRAVITY] = ROW("GRAVITY", AE_SG_SPARTAN, 0, 0, AE_SRC_AE, percent_values, gravity_help),
	[AE_SO_X_PLAYER_SPEED] = ROW("PLAYER SPEED", AE_SG_SPARTAN, 0, 0, AE_SRC_AE, percent_values, player_speed_help),
	[AE_SO_FALL_DAMAGE] = ROW("FALL DAMAGE", AE_SG_SPARTAN, 0, 0, AE_SRC_AE, fall_values, fall_help),
	[AE_SO_NO_SPREAD] = ROW("NO SPREAD", AE_SG_WEAPONS, 0, 0, AE_SRC_AE, spread_values, spread_help),
	[AE_SO_COMBAT_FEEDBACK] = ROW("COMBAT FEEDBACK", AE_SG_HUD, 0, 0, AE_SRC_AE, feedback_values, feedback_help),
	[AE_SO_DROP_SECONDARY] = ROW("DROP SECONDARY", AE_SG_WEAPONS, 0, 0, AE_SRC_AE, drop_values, drop_help),
	[AE_SO_PRACTICE] = ROW("PRACTICE MODE", AE_SG_HUD, 0, 0, AE_SRC_AE, off_on, practice_help),
	[AE_SO_TIMERS] = ROW("TIMERS", AE_SG_HUD, 0, 0, AE_SRC_AE, timers_values, timers_help),
	[AE_SO_TRAINING] = ROW("TRAINING", AE_SG_HUD, 0, 0, AE_SRC_AE, off_on, training_help),
	[AE_SO_MARKS_THROUGH_WALLS] = ROW("ENEMY MARKS THROUGH WALLS", AE_SG_HUD, 0, 0, AE_SRC_AE, off_on, marks_walls_help),
	[AE_SO_CUSTOM_CROSSHAIRS] = ROW("CUSTOM CROSSHAIRS", AE_SG_HUD, 0, 0, AE_SRC_AE, off_on, crosshairs_help),
	[AE_SO_SPAWN_HEAT] = ROW("SPAWN HEAT", AE_SG_RESPAWN, 0, 0, AE_SRC_AE, on_off, spawn_heat_help),

	[AE_SO_SOUND_PRESET] = ROW("SOUND PRESET", AE_SG_SOUND, 0, 0, AE_SRC_AE, preset_values, preset_help),
	[AE_SO_SILENT_MOVEMENT] = ROW("SILENT MOVEMENT", AE_SG_SOUND, 0, 0, AE_SRC_AE, silent_values, movement_help),
	[AE_SO_SILENT_WEAPONS] = ROW("SILENT WEAPONS", AE_SG_SOUND, 0, 0, AE_SRC_AE, silent_values, weapons_help),

	[AE_SO_NHE_MODE] = ROW("CLASSIC MODE", AE_SG_NHE, 0, 0, AE_SRC_NHE, nhe_values, nhe_help),
	[AE_SO_NHE_EXTRAS] = ROW("CLASSIC EXTRAS", AE_SG_NHE, 0, 0, AE_SRC_NHE, off_on, nhe_extras_help),

	[AE_SO_SPAWNS] = ROW("SPAWNS", AE_SG_RESPAWN, 0, 0, AE_SRC_AE, spawns_values, spawns_help),
	[AE_SO_JUMP] = ROW("JUMP HEIGHT", AE_SG_SPARTAN, 0, 0, AE_SRC_AE, percent_values, jump_help),

	[AE_SO_X_ROUNDS] = ROW("NUMBER OF ROUNDS", AE_SG_MATCH, (short)(ENGINE(AE_SETUP_ENGINE_CTF) | ENGINE(AE_SETUP_ENGINE_SLAYER) | ENGINE(AE_SETUP_ENGINE_ODDBALL) | ENGINE(AE_SETUP_ENGINE_KING) | ENGINE(AE_SETUP_ENGINE_RACE)), 0, AE_SRC_AE, x_rounds_values, x_rounds_help),
	[AE_SO_X_ROUND_TIME] = ROW("ROUND TIME LIMIT", AE_SG_MATCH, (short)(ENGINE(AE_SETUP_ENGINE_CTF) | ENGINE(AE_SETUP_ENGINE_SLAYER) | ENGINE(AE_SETUP_ENGINE_ODDBALL) | ENGINE(AE_SETUP_ENGINE_KING) | ENGINE(AE_SETUP_ENGINE_RACE)), 0, AE_SRC_AE, x_round_time_values, x_round_time_help),
	[AE_SO_X_ROUNDS_RESET] = ROW("ROUNDS RESET MAP", AE_SG_MATCH, 0, 0, AE_SRC_AE, yes_no, x_rounds_reset_help),
	[AE_SO_X_RESOLVE_TIES] = ROW("RESOLVE TIES", AE_SG_MATCH, 0, 0, AE_SRC_AE, off_on, x_resolve_ties_help),
	[AE_SO_X_RESPAWN_MODIFIER] = ROW("RESPAWN TIME MODIFIER", AE_SG_RESPAWN, 0, 1, AE_SRC_AE, x_respawn_modifier_values,
		x_respawn_modifier_help),
	[AE_SO_X_DAMAGE_RESISTANCE] = ROW("DAMAGE RESISTANCE", AE_SG_SPARTAN, 0, 0, AE_SRC_AE, off_on, x_damage_resistance_help),
	[AE_SO_X_EXTRA_DAMAGE] = ROW("EXTRA DAMAGE", AE_SG_SPARTAN, 0, 0, AE_SRC_AE, off_on, x_extra_damage_help),
	[AE_SO_X_OVERSHIELDS] = ROW("SPAWN WITH OVERSHIELD", AE_SG_SPARTAN, 0, 0, AE_SRC_AE, off_on, x_overshields_help),
	[AE_SO_X_MAX_ACTIVE] = ROW("MAX ACTIVE PLAYERS", AE_SG_MATCH, 0, 0, AE_SRC_AE, x_max_active_values, x_max_active_help),
	[AE_SO_X_WEAPON_RESPAWN] = ROW("WEAPON RESPAWN", AE_SG_WEAPONS, 0, 0, AE_SRC_AE, x_weapon_respawn_values,
		x_weapon_respawn_help),
	[AE_SO_X_CAMO_ON_MAP] = ROW("CAMO ON MAP", AE_SG_WEAPONS, 0, 0, AE_SRC_AE, on_off, x_camo_map_help),
	[AE_SO_X_OVERSHIELDS_ON_MAP] = ROW("OVERSHIELDS ON MAP", AE_SG_WEAPONS, 0, 0, AE_SRC_AE, on_off, x_overshield_map_help),
	[AE_SO_X_DEATH_POINT_LOSS] = ROW("DEATH POINT LOSS", AE_SG_MODE, ENGINE(AE_SETUP_ENGINE_SLAYER), 0, AE_SRC_AE, off_on, x_death_loss_help),
	[AE_SO_X_SUICIDE_POINT_LOSS] = ROW("SUICIDE POINT LOSS", AE_SG_MODE, ENGINE(AE_SETUP_ENGINE_SLAYER), 0, AE_SRC_AE, off_on, x_suicide_loss_help),
	[AE_SO_X_BONUS_POINTS] = ROW("BONUS POINTS", AE_SG_MODE, ENGINE(AE_SETUP_ENGINE_SLAYER), 0, AE_SRC_AE, off_on, x_bonus_points_help),
	[AE_SO_X_HILL_MOVES] = ROW("HILL MOVES EVERY", AE_SG_MODE, ENGINE(AE_SETUP_ENGINE_KING), 0, AE_SRC_AE, x_hill_moves_values, x_hill_moves_help),
	[AE_SO_X_UNCONTESTED_HILL] = ROW("UNCONTESTED HILL", AE_SG_MODE, ENGINE(AE_SETUP_ENGINE_KING), 0, AE_SRC_AE, off_on, x_uncontested_help),
	[AE_SO_X_TEAM_TIME] = ROW("TEAM TIME MULTIPLIER", AE_SG_MODE, ENGINE(AE_SETUP_ENGINE_KING), 1, AE_SRC_AE, off_on, x_team_time_help),
	[AE_SO_X_HILL_CAMO] = ROW("CAMO IN HILL", AE_SG_MODE, ENGINE(AE_SETUP_ENGINE_KING), 0, AE_SRC_AE, off_on, x_hill_camo_help),
	[AE_SO_X_HILL_RESISTANCE] = ROW("DAMAGE RESISTANCE IN HILL", AE_SG_MODE, ENGINE(AE_SETUP_ENGINE_KING), 0, AE_SRC_AE, off_on,
		x_hill_resistance_help),
	[AE_SO_X_HILL_DAMAGE] = ROW("EXTRA DAMAGE IN HILL", AE_SG_MODE, ENGINE(AE_SETUP_ENGINE_KING), 0, AE_SRC_AE, off_on, x_hill_damage_help),
	[AE_SO_X_TERRITORIES_MODE] = ROW("TERRITORIES", AE_SG_MODE, ENGINE(AE_SETUP_ENGINE_KING), 1, AE_SRC_AE, off_on, x_territories_mode_help),
	[AE_SO_X_TERRITORIES] = ROW("NUMBER OF TERRITORIES", AE_SG_MODE, ENGINE(AE_SETUP_ENGINE_KING), 1, AE_SRC_AE, x_territories_values,
		x_territories_help),
	[AE_SO_X_CONTROL_TIME] = ROW("CONTROL TIME", AE_SG_MODE, ENGINE(AE_SETUP_ENGINE_KING), 1, AE_SRC_AE, x_seconds_values, x_control_help),
	[AE_SO_X_CONTEST_TIME] = ROW("CONTEST TIME", AE_SG_MODE, ENGINE(AE_SETUP_ENGINE_KING), 1, AE_SRC_AE, x_seconds_values, x_contest_help),
	[AE_SO_X_BALL_WAYPOINT] = ROW("BALL WAYPOINT", AE_SG_MODE, ENGINE(AE_SETUP_ENGINE_ODDBALL), 0, AE_SRC_AE, x_waypoint_values, x_ball_waypoint_help),
	[AE_SO_X_BALL_CAMO] = ROW("CARRIER CAMO", AE_SG_MODE, ENGINE(AE_SETUP_ENGINE_ODDBALL), 0, AE_SRC_AE, off_on, x_ball_camo_help),
	[AE_SO_X_BALL_TOUGHNESS] = ROW("BALL TOUGHNESS", AE_SG_MODE, ENGINE(AE_SETUP_ENGINE_ODDBALL), 0, AE_SRC_AE, off_on, x_ball_toughness_help),
	[AE_SO_X_BALL_VEHICLES] = ROW("CARRIER IN VEHICLES", AE_SG_MODE, ENGINE(AE_SETUP_ENGINE_ODDBALL), 0, AE_SRC_AE, yes_no, x_ball_vehicles_help),
	[AE_SO_X_JUG_MOVEMENT] = ROW("JUGGERNAUT MOVEMENT", AE_SG_MODE, ENGINE(AE_SETUP_ENGINE_ODDBALL), 0, AE_SRC_AE, x_movement_values, x_jug_movement_help),
	[AE_SO_X_JUG_CAMO] = ROW("JUGGERNAUT CAMO", AE_SG_MODE, ENGINE(AE_SETUP_ENGINE_ODDBALL), 0, AE_SRC_AE, off_on, x_jug_camo_help),
	[AE_SO_X_JUG_RESISTANCE] = ROW("JUGGERNAUT DAMAGE RESISTANCE", AE_SG_MODE, ENGINE(AE_SETUP_ENGINE_ODDBALL), 0, AE_SRC_AE, off_on,
		x_jug_resistance_help),
	[AE_SO_X_JUG_DAMAGE] = ROW("JUGGERNAUT EXTRA DAMAGE", AE_SG_MODE, ENGINE(AE_SETUP_ENGINE_ODDBALL), 0, AE_SRC_AE, off_on, x_jug_damage_help),
	[AE_SO_X_JUG_AMMO] = ROW("JUGGERNAUT INFINITE AMMO", AE_SG_MODE, ENGINE(AE_SETUP_ENGINE_ODDBALL), 0, AE_SRC_AE, off_on, x_jug_ammo_help),
	[AE_SO_X_JUG_OVERSHIELD] = ROW("JUGGERNAUT OVERSHIELD", AE_SG_MODE, ENGINE(AE_SETUP_ENGINE_ODDBALL), 0, AE_SRC_AE, off_on, x_jug_overshield_help),
	[AE_SO_X_JUG_MOTION_SENSOR] = ROW("JUGGERNAUT MOTION SENSOR", AE_SG_MODE, ENGINE(AE_SETUP_ENGINE_ODDBALL), 0, AE_SRC_AE, off_on,
		x_jug_sensor_help),
	[AE_SO_X_JUG_BETRAYAL] = ROW("JUGGERNAUT BETRAYAL POINT LOSS", AE_SG_MODE, ENGINE(AE_SETUP_ENGINE_ODDBALL), 1, AE_SRC_AE, off_on,
		x_jug_betrayal_help),
	[AE_SO_X_FLAG_RESET] = ROW("FLAG RESET TIME", AE_SG_MODE, ENGINE(AE_SETUP_ENGINE_CTF), 0, AE_SRC_AE, x_flag_reset_values, x_flag_reset_help),
	[AE_SO_X_FLAG_SUDDEN_DEATH] = ROW("SUDDEN DEATH", AE_SG_MODE, ENGINE(AE_SETUP_ENGINE_CTF), 0, AE_SRC_AE, off_on, x_sudden_death_help),
	[AE_SO_X_FLAG_SLOW] = ROW("SLOW FLAG CARRIER", AE_SG_MODE, ENGINE(AE_SETUP_ENGINE_CTF), 0, AE_SRC_AE, off_on, x_slow_help),
	[AE_SO_X_FLAG_MELEE] = ROW("FLAG MELEE KILLS", AE_SG_MODE, ENGINE(AE_SETUP_ENGINE_CTF), 0, AE_SRC_AE, off_on, x_flag_melee_help),
	[AE_SO_X_FLAG_CAMO] = ROW("FLAG CARRIER CAMO", AE_SG_MODE, ENGINE(AE_SETUP_ENGINE_CTF), 0, AE_SRC_AE, off_on, x_flag_camo_help),
	[AE_SO_X_FLAG_RESISTANCE] = ROW("FLAG CARRIER DAMAGE RESISTANCE", AE_SG_MODE, ENGINE(AE_SETUP_ENGINE_CTF), 0, AE_SRC_AE, off_on,
		x_flag_resistance_help),
	[AE_SO_X_FLAG_PICKUP] = ROW("FLAG PICKUP", AE_SG_MODE, ENGINE(AE_SETUP_ENGINE_CTF), 0, AE_SRC_AE, x_flag_pickup_values, x_flag_pickup_help),
	[AE_SO_X_FLAG_RETURN] = ROW("FLAG RETURN", AE_SG_MODE, ENGINE(AE_SETUP_ENGINE_CTF), 0, AE_SRC_AE, x_flag_return_values, x_flag_return_help),
	[AE_SO_X_FLAG_DRIVE] = ROW("DRIVE WITH FLAG", AE_SG_MODE, ENGINE(AE_SETUP_ENGINE_CTF), 0, AE_SRC_AE, yes_no, x_flag_drive_help),
	[AE_SO_X_FLAG_WAYPOINT] = ROW("OWN FLAG WAYPOINT", AE_SG_MODE, ENGINE(AE_SETUP_ENGINE_CTF), 0, AE_SRC_AE, x_flag_waypoint_values,
		x_flag_waypoint_help),
	[AE_SO_X_BOMB_TYPE] = ROW("BOMB TYPE", AE_SG_MODE, BOMB, 0, AE_SRC_AE, x_bomb_type_values, x_bomb_type_help),
	[AE_SO_X_BOMB_STICKY] = ROW("STICKY ARMING", AE_SG_MODE, BOMB, 0, AE_SRC_AE, off_on, x_sticky_help),
	[AE_SO_X_BOMB_TOUCH_RETURN] = ROW("BOMB TOUCH RETURN", AE_SG_MODE, BOMB, 0, AE_SRC_AE, off_on, x_bomb_touch_help),
	[AE_SO_X_BOMB_SUDDEN_DEATH] = ROW("BOMB SUDDEN DEATH", AE_SG_MODE, BOMB, 0, AE_SRC_AE, off_on, x_sudden_death_help),
	[AE_SO_X_BOMB_SLOW] = ROW("SLOW BOMB CARRIER", AE_SG_MODE, BOMB, 0, AE_SRC_AE, off_on, x_slow_help),
	[AE_SO_X_BOMB_MELEE] = ROW("BOMB MELEE KILLS", AE_SG_MODE, BOMB, 0, AE_SRC_AE, off_on, x_bomb_melee_help),
	[AE_SO_X_BOMB_DRIVE] = ROW("DRIVE WITH BOMB", AE_SG_MODE, BOMB, 0, AE_SRC_AE, yes_no, x_bomb_drive_help),
	[AE_SO_X_BOMB_CAMO] = ROW("BOMB CARRIER CAMO", AE_SG_MODE, BOMB, 0, AE_SRC_AE, off_on, x_bomb_camo_help),
	[AE_SO_X_BOMB_RESISTANCE] = ROW("BOMB CARRIER DAMAGE RESISTANCE", AE_SG_MODE, BOMB, 0, AE_SRC_AE, off_on,
		x_bomb_resistance_help),
	[AE_SO_X_BOMB_INDICATOR] = ROW("ENEMY BOMB INDICATOR", AE_SG_MODE, BOMB, 0, AE_SRC_AE, x_indicator_values,
		x_indicator_help),
#include "ae_setup_firefight_rows.inc"
};

static const char *const group_names[AE_SETUP_GROUPS] = { "MATCH", "RESPAWN", "SPARTAN", "LOADOUT", "WEAPONS", "TEAMS",
	"VEHICLES", "MODE", "CONTROLS", "HUD & AIDS", "SOUND", "CLASSIC COMP", "WAVES & LIVES", "ENEMIES & AI", "ENEMY UNITS",
	"VEHICLES & DROPS", "SKULLS & PLAYERS" };

/* the order of the rows in their groups (every option once: the unit test checks); a group's rows keep this order
whatever the enum's */
static const short display_order[] = {
	AE_SO_NAME, AE_SO_KILLS_TO_WIN, AE_SO_CAPTURES_TO_WIN, AE_SO_HILL_SCORE, AE_SO_BALL_SCORE, AE_SO_LAPS_TO_WIN,
	AE_SO_ROUNDS_TO_WIN, AE_SO_TIME_LIMIT, AE_SO_X_ROUNDS, AE_SO_X_ROUND_TIME, AE_SO_X_ROUNDS_RESET, AE_SO_X_RESOLVE_TIES,
	AE_SO_X_MAX_ACTIVE, AE_SO_COUNTDOWN, AE_SO_X_SPLIT_JOIN, AE_SO_ODD_MAN_OUT,
	AE_SO_LIVES, AE_SO_RESPAWN_TIME, AE_SO_RESPAWN_GROWTH, AE_SO_SUICIDE_PENALTY, AE_SO_X_RESPAWN_MODIFIER, AE_SO_SPAWNS, AE_SO_SPAWN_HEAT,
	AE_SO_SHIELDS, AE_SO_MAXIMUM_HEALTH, AE_SO_HEALTH, AE_SO_X_SHIELD_BLEED, AE_SO_X_MELEE, AE_SO_X_PLAYER_MODEL, AE_SO_HARDCORE, AE_SO_FALL_DAMAGE, AE_SO_X_FALL_STUN, AE_SO_JUMP, AE_SO_X_GRAVITY, AE_SO_X_PLAYER_SPEED, AE_SO_ACTIVE_CAMO,
	AE_SO_MOTION_SENSOR, AE_SO_SENSOR_RANGE, AE_SO_X_DAMAGE_RESISTANCE, AE_SO_X_EXTRA_DAMAGE, AE_SO_X_OVERSHIELDS,
	AE_SO_LOADOUT, AE_SO_PRIMARY, AE_SO_SECONDARY, AE_SO_STARTING_GRENADES, AE_SO_X_STARTING_PLASMAS, AE_SO_STARTING_EQUIPMENT,
	AE_SO_WEAPON_SET, AE_SO_MAP_WEAPONS, AE_SO_GRENADES_ON_MAP, AE_SO_X_SHOOTABLE_GRENADES, AE_SO_WEAPON_PACKS, AE_SO_AE_WEAPONS,
	AE_SO_AE_WEAPON_SET, AE_SO_X_SPAWNER_LOOK, AE_SO_X_SPAWNER_RANDOMIZE, AE_SO_PACK_BATTLE_RIFLE,
	AE_SO_PACK_SMG, AE_SO_PACK_SMG_SILENCED, AE_SO_PACK_CARBINE, AE_SO_PACK_AR_SILENCED, AE_SO_PACK_DMR,
	AE_SO_PACK_EVO_RIFLE, AE_SO_PACK_NEEDLER, AE_SO_PACK_SNIPER_BOLT, AE_SO_PACK_MAGNUM_SCOPED, AE_SO_PACK_BRUTE_SHOT,
	AE_SO_PACK_AR_MODERN, AE_SO_PACK_SIDEARM, AE_SO_PACK_ENERGY_SWORD, AE_SO_PACKS_ON_MAP, AE_SO_PACKS_ALL, AE_SO_NO_SPREAD, AE_SO_DROP_SECONDARY, AE_SO_INFINITE_AMMO,
	AE_SO_INFINITE_GRENADES, AE_SO_BOTTOMLESS_CLIP, AE_SO_X_WEAPON_RESPAWN, AE_SO_X_CAMO_ON_MAP,
	AE_SO_X_OVERSHIELDS_ON_MAP,
	AE_SO_TEAM_PLAY, AE_SO_FRIENDLY_FIRE, AE_SO_FRIENDLY_SPLATTER, AE_SO_BETRAYAL_PENALTY, AE_SO_FORCE_EVEN_TEAMS,
	AE_SO_X_KEEP_PARTIES,
	AE_SO_VEHICLE_RESPAWN, AE_SO_VEHICLES_DESTRUCTIBLE, AE_SO_X_HIJACK, AE_SO_X_MIXED_VEHICLES, AE_SO_VEHICLE_SET_RED,
	AE_SO_VEHICLE_COUNT_RED, AE_SO_VEHICLE_COUNT_RED + 1, AE_SO_VEHICLE_COUNT_RED + 2, AE_SO_VEHICLE_COUNT_RED + 3,
	AE_SO_VEHICLE_COUNT_RED + 4, AE_SO_VEHICLE_COUNT_RED + 5,
	AE_SO_VEHICLE_SET_BLUE,
	AE_SO_VEHICLE_COUNT_BLUE, AE_SO_VEHICLE_COUNT_BLUE + 1, AE_SO_VEHICLE_COUNT_BLUE + 2, AE_SO_VEHICLE_COUNT_BLUE + 3,
	AE_SO_VEHICLE_COUNT_BLUE + 4, AE_SO_VEHICLE_COUNT_BLUE + 5,
	AE_SO_DEATH_BONUS, AE_SO_KILL_PENALTY, AE_SO_KILL_IN_ORDER, AE_SO_X_DEATH_POINT_LOSS,
	AE_SO_X_SUICIDE_POINT_LOSS, AE_SO_X_BONUS_POINTS, AE_SO_OPENCE_MODE, AE_SO_INFECTION_ZOMBIES,
	AE_SO_INFECTION_SPEED, AE_SO_INFECTION_DAMAGE, AE_SO_INFECTION_RESPAWN, AE_SO_INFECTION_COUNTDOWN,
	AE_SO_INFECTION_SHIELDS, AE_SO_GUN_GAME_ORDER, AE_SO_GUN_GAME_MELEE, AE_SO_ASSAULT, AE_SO_SINGLE_FLAG,
	AE_SO_FLAG_MUST_RESET, AE_SO_FLAG_AT_HOME, AE_SO_X_FLAG_PICKUP, AE_SO_X_FLAG_RETURN, AE_SO_X_FLAG_RESET,
	AE_SO_X_FLAG_SUDDEN_DEATH, AE_SO_X_FLAG_SLOW, AE_SO_X_FLAG_MELEE, AE_SO_X_FLAG_CAMO, AE_SO_X_FLAG_RESISTANCE,
	AE_SO_X_FLAG_DRIVE, AE_SO_X_FLAG_WAYPOINT,
	AE_SO_X_TERRITORIES_MODE, AE_SO_MOVING_HILL, AE_SO_X_HILL_MOVES, AE_SO_X_UNCONTESTED_HILL, AE_SO_X_TEAM_TIME,
	AE_SO_X_HILL_CAMO, AE_SO_X_HILL_RESISTANCE, AE_SO_X_HILL_DAMAGE, AE_SO_X_TERRITORIES, AE_SO_X_CONTROL_TIME,
	AE_SO_X_CONTEST_TIME, AE_SO_TRAIT_WITH_BALL, AE_SO_TRAIT_WITHOUT_BALL,
	AE_SO_SPEED_WITH_BALL, AE_SO_BALL_TYPE, AE_SO_RANDOM_START, AE_SO_BALL_COUNT, AE_SO_BALL_MELEE, AE_SO_X_BALL_WAYPOINT, AE_SO_X_BALL_CAMO,
	AE_SO_X_BALL_TOUGHNESS, AE_SO_X_BALL_VEHICLES, AE_SO_X_JUG_MOVEMENT, AE_SO_X_JUG_CAMO, AE_SO_X_JUG_RESISTANCE,
	AE_SO_X_JUG_DAMAGE, AE_SO_X_JUG_AMMO, AE_SO_X_JUG_OVERSHIELD, AE_SO_X_JUG_MOTION_SENSOR, AE_SO_X_JUG_BETRAYAL, AE_SO_RACE_TYPE,
	AE_SO_TEAM_SCORING, AE_SO_BOMB_ARM_TIME, AE_SO_BOMB_RESET_TIME, AE_SO_BOMB_ROUND_TIME, AE_SO_BOMB_NEW_ROUND,
	AE_SO_BOMB_MELEE_ONLY, AE_SO_BOMB_DROP, AE_SO_BOMB_TRAITS, AE_SO_OBJECTIVES,
	AE_SO_X_BOMB_TYPE, AE_SO_X_BOMB_STICKY, AE_SO_X_BOMB_TOUCH_RETURN, AE_SO_X_BOMB_SUDDEN_DEATH, AE_SO_X_BOMB_SLOW,
	AE_SO_X_BOMB_MELEE, AE_SO_X_BOMB_DRIVE, AE_SO_X_BOMB_CAMO, AE_SO_X_BOMB_RESISTANCE, AE_SO_X_BOMB_INDICATOR,
	AE_SO_CONTROLLER_CROUCH, AE_SO_MOUSE_AIM_ASSIST, AE_SO_MELEE_UNZOOMS, AE_SO_X_MELEE_LUNGE,
	AE_SO_COMBAT_FEEDBACK, AE_SO_TIMERS, AE_SO_TRAINING, AE_SO_PRACTICE, AE_SO_FRIENDS_ON_SCREEN, AE_SO_MARKS_THROUGH_WALLS, AE_SO_CUSTOM_CROSSHAIRS,
	AE_SO_SOUND_PRESET, AE_SO_SILENT_MOVEMENT, AE_SO_SILENT_WEAPONS,
	AE_SO_NHE_MODE, AE_SO_NHE_EXTRAS,
	AE_SO_FF_SET_LIMIT, AE_SO_FF_START_LIVES, AE_SO_FF_ROUND_LIVES, AE_SO_FF_BONUS_LIVES, AE_SO_FF_MAX_LIVES,
	AE_SO_FF_PREP_TIME, AE_SO_FF_WAVE_LIMIT, AE_SO_FF_BONUS_ROUND, AE_SO_FF_BONUS_DUR, AE_SO_FF_FACTION,
	AE_SO_FF_ALLEGIANCE, AE_SO_FF_DIFFICULTY, AE_SO_FF_ESCALATION, AE_SO_FF_ENEMY_HP, AE_SO_FF_ENEMY_SHD,
	AE_SO_FF_WAVE_SIZE, AE_SO_FF_BOSS_FREQ, AE_SO_FF_PLASMA_FLINCH, AE_SO_FF_ENEMY_LOADOUT, AE_SO_FF_U_GRUNTS,
	AE_SO_FF_U_JACKALS, AE_SO_FF_U_ELITES, AE_SO_FF_U_SPECOPS, AE_SO_FF_U_ZEALOTS, AE_SO_FF_U_HUNTERS,
	AE_SO_FF_U_FLOOD_C, AE_SO_FF_U_FLOOD_K, AE_SO_FF_U_SENTS, AE_SO_FF_DROPSHIPS, AE_SO_FF_BOSS_VEH, AE_SO_FF_ORDNANCE,
	AE_SO_FF_ALLIES, AE_SO_FF_GENERATORS, AE_SO_FF_GEN_FAIL, AE_SO_FF_GEN_ATTACKERS, AE_SO_FF_PROG_SKULLS,
	AE_SO_FF_START_SKULLS, AE_SO_FF_PRIMARY, AE_SO_FF_SECONDARY, AE_SO_FF_SHIELDS, AE_SO_FF_SPEED, AE_SO_FF_GRAVITY,
	AE_SO_FF_AMMO, AE_SO_FF_GEN_HP, AE_SO_FF_TAG_PROFILE
};
#define DISPLAY_ORDER_COUNT ((int)(sizeof(display_order) / sizeof(display_order[0])))

int ae_setup_display_order_count(void)
{
	return DISPLAY_ORDER_COUNT;
}

int ae_setup_display_order_at(int index)
{
	return index >= 0 && index < DISPLAY_ORDER_COUNT ? display_order[index] : -1;
}

/* ---------- texts */

/* PRIMARY / SECONDARY: the game's weapons, then one value per weapon id of the registry (value AE_SETUP_WEAPON_PACK_FIRST - 1
+ id), named by the registry's display name; built once. An id the registry does not hold has no text and is never offered */
static struct ae_setup_row weapon_rows[2];
static char const *weapon_texts[AE_SETUP_WEAPON_VALUES_MAXIMUM];
static char weapon_names[AE_SETUP_WEAPON_VALUES_MAXIMUM][32];
static int weapon_rows_built;

static void weapon_rows_build(void)
{
	unsigned int index;
	short count = AE_SETUP_WEAPON_PACK_FIRST;

	if (weapon_rows_built)
		return;
	weapon_rows_built = 1;
	for (index = 0; index < (unsigned int)AE_SETUP_WEAPON_PACK_FIRST; index++)
		weapon_texts[index] = loadout_weapon_values[index];
	for (index = AE_SETUP_WEAPON_PACK_FIRST; index < (unsigned int)AE_SETUP_WEAPON_VALUES_MAXIMUM; index++)
		weapon_texts[index] = "";
	for (index = 0; index < ae_weapon_registry_count(); index++)
	{
		struct ae_weapon_registry_row const *row = ae_weapon_registry_at(index);
		unsigned int value, other;

		if (!row || row->id < 1 || row->id > AE_SETUP_WEAPON_ID_LAST)
			continue;
		value = (unsigned int)AE_SETUP_WEAPON_PACK_FIRST - 1 + row->id;
		if (value >= (unsigned int)AE_SETUP_WEAPON_VALUES_MAXIMUM)
			continue;
		/* (a name a stock weapon has too, the NEEDLER's: AE's own is told apart) */
		snprintf(weapon_names[value], sizeof(weapon_names[value]), "%s", row->display);
		for (other = 0; other < (unsigned int)AE_SETUP_WEAPON_PACK_FIRST; other++)
		{
			if (!strcmp(loadout_weapon_values[other], row->display))
			{
				snprintf(weapon_names[value], sizeof(weapon_names[value]), "AE %s", row->display);
				break;
			}
		}
		weapon_texts[value] = weapon_names[value];
		if ((short)(value + 1) > count)
			count = (short)(value + 1);
	}
	for (index = 0; index < 2; index++)
	{
		weapon_rows[index] = rows[index ? AE_SO_SECONDARY : AE_SO_PRIMARY];
		weapon_rows[index].values = weapon_texts;
		weapon_rows[index].value_count = count;
	}
}

short ae_setup_weapon_value_count(void)
{
	weapon_rows_build();
	return weapon_rows[0].value_count;
}

struct ae_setup_row const *ae_setup_row(int option)
{
	if (option == AE_SO_PRIMARY || option == AE_SO_SECONDARY)
	{
		weapon_rows_build();
		return &weapon_rows[option == AE_SO_SECONDARY];
	}
	return option >= 0 && option < AE_SETUP_OPTIONS && rows[option].label ? &rows[option] : NULL;
}

static char name_text[16];

void ae_setup_firefight_summary_set(int option, const char *text)
{
	int slot = option == AE_SO_FF_START_SKULLS ? 0 : option == AE_SO_FF_TAG_PROFILE ? 1 : -1;

	if (slot >= 0)
		snprintf(ff_summary_text[slot], sizeof(ff_summary_text[slot]), "%s", text ? text : "");
}

void ae_setup_name_set(const char *name)
{
	size_t length = name ? strlen(name) : 0;

	if (length > sizeof(name_text) - 1)
		length = sizeof(name_text) - 1;
	if (length)
		memcpy(name_text, name, length);
	name_text[length] = 0;
}

void ae_setup_player_model_set(char const *const *names)
{
	int slot;

	for (slot = 0; slot < 4; slot++)
		player_model_names[slot] = names && names[slot] && names[slot][0] ? names[slot] : NULL;
}

const char *ae_setup_value_text(int option, int value_index)
{
	struct ae_setup_row const *row = ae_setup_row(option);

	if (option == AE_SO_NAME && value_index == 0)
		return name_text;
	if (option == AE_SO_X_PLAYER_MODEL && value_index >= 1 && value_index <= 4 && player_model_names[value_index - 1])
		return player_model_names[value_index - 1];

	return row && value_index >= 0 && value_index < row->value_count ? row->values[value_index] : "";
}

const char *ae_setup_help(int option, int value_index)
{
	struct ae_setup_row const *row = ae_setup_row(option);

	if (!row)
		return "";
	if (row->help_count == 1)
		return row->helps[0];
	return value_index >= 0 && value_index < row->help_count ? row->helps[value_index] : "";
}

const char *ae_setup_label(struct ae_setup_access const *access, int option)
{
	struct ae_setup_row const *row = ae_setup_row(option);

	if (!row)
		return "";
	if (option == AE_SO_VEHICLE_SET_RED && access && !ae_setup_team(access))
		return "VEHICLE SET";
	return row->label;
}

const char *ae_setup_group_name(struct ae_setup_access const *access, int group)
{
	if (group < 0 || group >= AE_SETUP_GROUPS)
		return "";
	if (group == AE_SG_MODE && access)
	{
		switch (access->engine)
		{
		case AE_SETUP_ENGINE_CTF: return "CAPTURE THE FLAG";
		case AE_SETUP_ENGINE_SLAYER: return "SLAYER";
		case AE_SETUP_ENGINE_ODDBALL: return "ODDBALL";
		case AE_SETUP_ENGINE_KING: return "KING OF THE HILL";
		case AE_SETUP_ENGINE_RACE: return "RACE";
		case AE_SETUP_ENGINE_BOMB: return "BOMB";
		}
	}
	return group_names[group];
}

/* ---------- what shows: derived from the access every time, never kept (as M4's S1-23) */

static int value_is(struct ae_setup_access const *access, int option, int value_index)
{
	return access->get(access->context, option) == value_index;
}

int ae_setup_team(struct ae_setup_access const *access)
{
	if (!access)
		return 0;
	/* (CTF and Bomb are team games only) */
	if (access->engine == AE_SETUP_ENGINE_CTF || access->engine == AE_SETUP_ENGINE_BOMB)
		return 1;
	return value_is(access, AE_SO_TEAM_PLAY, AE_SETUP_TEAM_PLAY_YES);
}

int ae_setup_applies(struct ae_setup_access const *access, int option)
{
	struct ae_setup_row const *row = ae_setup_row(option);

	if (!row || !access || access->get(access->context, option) < 0)
		return 0;
	/* (HIJACK is held from 0.8.0: no row, so no menu line, no DEV MODE option, no change count) */
	if (option == AE_SO_X_HIJACK && !AE_HIJACK_SHIPPED)
		return 0;
	/* (a row of no engine in particular is every engine's but Firefight's: its rules are the five pages' alone) */
	if (!row->engines)
		return access->engine != AE_SETUP_ENGINE_FIREFIGHT;
	return access->engine > 0 && access->engine < 16 && (row->engines & ENGINE(access->engine));
}

static int vehicle_count_side(int option)
{
	if (option >= AE_SO_VEHICLE_COUNT_RED && option < AE_SO_VEHICLE_COUNT_RED + AE_SETUP_VEHICLE_KINDS)
		return 0;
	if (option >= AE_SO_VEHICLE_COUNT_BLUE && option < AE_SO_VEHICLE_COUNT_BLUE + AE_SETUP_VEHICLE_KINDS)
		return 1;
	return -1;
}

int ae_setup_visible(struct ae_setup_access const *access, int option)
{
	struct ae_setup_row const *row = ae_setup_row(option);
	int side = vehicle_count_side(option);

	if (!ae_setup_applies(access, option))
		return 0;
	if (row->team_only && !ae_setup_team(access))
		return 0;
	if (side >= 0)
		return value_is(access, side ? AE_SO_VEHICLE_SET_BLUE : AE_SO_VEHICLE_SET_RED, AE_SETUP_VEHICLE_SET_CUSTOM);
	if (option == AE_SO_X_PLAYER_MODEL)
	{
		int slot, any = 0;

		for (slot = 0; slot < 4; slot++)
			any |= player_model_names[slot] != NULL;
		return access->player_model_offered && (any || !value_is(access, AE_SO_X_PLAYER_MODEL, 0));
	}
	if (option == AE_SO_WEAPON_SET)
		return !value_is(access, AE_SO_LOADOUT, AE_SETUP_LOADOUT_CUSTOM) || access->ae_rules;
	if (option == AE_SO_PRIMARY || option == AE_SO_SECONDARY)
		return value_is(access, AE_SO_LOADOUT, AE_SETUP_LOADOUT_CUSTOM);
	/* (AE WEAPON SET and WEAPON SPAWNS: only while AE WEAPONS is on) */
	if (option == AE_SO_AE_WEAPON_SET || option == AE_SO_X_SPAWNER_LOOK)
		return value_is(access, AE_SO_AE_WEAPONS, 1);
	/* (RANDOMIZE: RACKS' alone) */
	if (option == AE_SO_X_SPAWNER_RANDOMIZE)
		return value_is(access, AE_SO_AE_WEAPONS, 1) && value_is(access, AE_SO_X_SPAWNER_LOOK, 0);
	/* (OpenCE's MODE's own rows: Infection's, Gun Game's) */
	if (option >= AE_SO_INFECTION_ZOMBIES && option <= AE_SO_INFECTION_SHIELDS)
		return value_is(access, AE_SO_OPENCE_MODE, AE_SETUP_OPENCE_INFECTION);
	if (option == AE_SO_GUN_GAME_ORDER || option == AE_SO_GUN_GAME_MELEE)
		return value_is(access, AE_SO_OPENCE_MODE, AE_SETUP_OPENCE_GUN_GAME);
	/* (WEAPON PACKS: while the gametype has a pack row to open it on) */
	if (option == AE_SO_WEAPON_PACKS)
	{
		int slot;

		for (slot = 1; slot <= AE_SETUP_PACKS; slot++)
		{
			if (ae_setup_applies(access, AE_SO_PACK_FIRST + slot - 1))
				return 1;
		}
		return ae_setup_applies(access, AE_SO_PACKS_ON_MAP);
	}
	return 1;
}

/* ---------- the list */

/* whether the row is listed under the filter (it is visible; NHE's rows only on an NHE map, or under NHE) */
/* (0.9.3) a row of the WEAPON PACKS screen differs from where the edit started: the WEAPON PACKS row is then a changed one
(its own value, the one switch, is never "changed") */
static int packs_any_changed(struct ae_setup_access const *access)
{
	int option;

	for (option = AE_SO_PACK_FIRST; option < AE_SO_PACK_FIRST + AE_SETUP_PACKS; option++)
	{
		if (ae_setup_applies(access, option) && access->changed(access->context, option))
			return 1;
	}
	return ae_setup_applies(access, AE_SO_PACKS_ON_MAP) && access->changed(access->context, AE_SO_PACKS_ON_MAP);
}

static int row_listed(struct ae_setup_access const *access, int option, int filter)
{
	struct ae_setup_row const *row = ae_setup_row(option);

	if (!ae_setup_visible(access, option) || row->page == AE_SETUP_PAGE_PACKS)
		return 0;
	switch (filter)
	{
	case AE_SF_ALL: return row->group != AE_SG_NHE || access->nhe_here;
	case AE_SF_CHANGED:
		return (option == AE_SO_WEAPON_PACKS ? packs_any_changed(access) : access->changed(access->context, option)) &&
			(row->group != AE_SG_NHE || access->nhe_here);
	case AE_SF_CLASSIC: return row->source == AE_SRC_CLASSIC;
	case AE_SF_COMMUNITY: return row->source == AE_SRC_COMMUNITY;
	case AE_SF_AE: return row->source == AE_SRC_AE;
	case AE_SF_NHE: return row->source == AE_SRC_NHE;
	}
	return 0;
}

short ae_setup_entries_filtered(struct ae_setup_access const *access, int filter, short *entries, short maximum)
{
	short written = 0;
	int group, index;

	if (!access || !entries || maximum <= 0 || filter < 0 || filter >= AE_SETUP_FILTERS)
		return 0;
	for (group = 0; group < AE_SETUP_GROUPS; group++)
	{
		int headed = 0;

		for (index = 0; index < DISPLAY_ORDER_COUNT; index++)
		{
			int option = display_order[index];

			if (rows[option].group != group || !row_listed(access, option, filter))
				continue;
			if (!headed)
			{
				/* (a header with no room for a row under it is left out) */
				if (written + 2 > maximum)
					return written;
				entries[written++] = (short)(-1 - group);
				headed = 1;
			}
			else if (written + 1 > maximum)
				return written;
			entries[written++] = (short)option;
		}
	}
	return written;
}

short ae_setup_entries(struct ae_setup_access const *access, short *entries, short maximum)
{
	return ae_setup_entries_filtered(access, AE_SF_ALL, entries, maximum);
}

short ae_setup_filter_count(struct ae_setup_access const *access, int filter)
{
	short count = 0;
	int option;

	if (!access || filter < 0 || filter >= AE_SETUP_FILTERS)
		return 0;
	for (option = 0; option < AE_SETUP_OPTIONS; option++)
		count = (short)(count + (ae_setup_row(option) && row_listed(access, option, filter)));
	return count;
}

int ae_setup_filter_selectable(struct ae_setup_access const *access, int filter)
{
	/* (a Firefight variant's rules have the two chips: the source chips sort rows its pages do not have) */
	if (access && access->engine == AE_SETUP_ENGINE_FIREFIGHT)
		return filter == AE_SF_ALL || filter == AE_SF_CHANGED;
	/* (0.9.3 CHANGED stays a place to go with nothing in it: its card says so) */
	return filter == AE_SF_ALL || filter == AE_SF_CHANGED || ae_setup_filter_count(access, filter) > 0;
}

short ae_setup_changed_names(struct ae_setup_access const *access, char *text, int size)
{
	short entries[AE_SETUP_OPTIONS + AE_SETUP_GROUPS + 2], count, index, rows_found = 0, shown = 0;
	char const *names[3];
	int used = 0;

	if (text && size > 0)
		text[0] = 0;
	count = ae_setup_entries_filtered(access, AE_SF_CHANGED, entries, (short)(sizeof(entries) / sizeof(entries[0])));
	for (index = 0; index < count; index++)
	{
		if (ae_setup_entry_is_header(entries[index]))
			continue;
		if (shown < 3)
			names[shown++] = ae_setup_label(access, entries[index]);
		rows_found++;
	}
	if (!text || size <= 0)
		return rows_found;
	for (index = 0; index < shown; index++)
	{
		char const *joiner = index == 0 ? "" : index + 1 < shown || rows_found > shown ? ", " : " and ";

		if (used < size - 1)
			used += snprintf(text + used, (size_t)(size - used), "%s%s", joiner, names[index]);
	}
	if (rows_found > shown && used < size - 1)
		snprintf(text + used, (size_t)(size - used), " and %d more", rows_found - shown);
	return rows_found;
}

static const char *const filter_names[AE_SETUP_FILTERS] = { "ALL", "CHANGED", "CLASSIC", "COMMUNITY", "AE", "CLASSIC COMP" };
static const char *const filter_helps[AE_SETUP_FILTERS] = {
	"Every option the gametype has.",
	"Options you changed from the gametype this started from.",
	"Options Halo CE has.",
	"Options from OpenCE and ChupathingyCE, the community projects Arena Evolved is built on.",
	"Options Arena Evolved adds to Halo CE.",
	"Options for NHE's maps." };

const char *ae_setup_filter_name(int filter)
{
	return filter >= 0 && filter < AE_SETUP_FILTERS ? filter_names[filter] : "";
}

const char *ae_setup_filter_help(int filter)
{
	return filter >= 0 && filter < AE_SETUP_FILTERS ? filter_helps[filter] : "";
}

const char *ae_setup_source_badge(struct ae_setup_row const *row)
{
	static const char *const badges[] = { "", "COMMUNITY", "AE", "CLASSIC COMP" };

	return row && row->source >= 0 && row->source <= AE_SRC_NHE ? badges[row->source] : "";
}

void ae_setup_groups(struct ae_setup_access const *access, short const *entries, short count,
	struct ae_setup_group_info *groups)
{
	short index;
	int group, option;

	for (group = 0; group < AE_SETUP_GROUPS; group++)
	{
		groups[group].header = -1;
		groups[group].rows = 0;
		groups[group].changed = 0;
	}
	for (index = 0; index < count; index++)
	{
		if (ae_setup_entry_is_header(entries[index]))
			groups[ae_setup_entry_group(entries[index])].header = index;
		else
			groups[rows[entries[index]].group].rows++;
	}
	if (!access)
		return;
	for (option = 0; option < AE_SETUP_OPTIONS; option++)
	{
		if (ae_setup_applies(access, option) && access->changed(access->context, option))
			groups[rows[option].group].changed++;
	}
}

short ae_setup_group_at(short const *entries, short count, short index)
{
	if (index < 0 || index >= count)
		return -1;
	for (; index >= 0; index--)
	{
		if (ae_setup_entry_is_header(entries[index]))
			return (short)ae_setup_entry_group(entries[index]);
	}
	return -1;
}

short ae_setup_group_first_row(short const *entries, short count, int group)
{
	short index;

	for (index = 0; index + 1 < count; index++)
	{
		if (entries[index] == -1 - group)
			return (short)(index + 1);
	}
	return -1;
}

short ae_setup_group_step(short const *entries, short count, short index, short direction)
{
	short headers[AE_SETUP_GROUPS], shown = 0, at = -1, k, current = ae_setup_group_at(entries, count, index);

	for (k = 0; k < count && shown < AE_SETUP_GROUPS; k++)
	{
		if (!ae_setup_entry_is_header(entries[k]))
			continue;
		if (ae_setup_entry_group(entries[k]) == current)
			at = shown;
		headers[shown++] = k;
	}
	if (shown < 2 || at < 0)
		return index;
	at = (short)((at + (direction > 0 ? 1 : shown - 1)) % shown);
	return (short)(headers[at] + 1);
}

short ae_setup_row_step(short const *entries, short count, short index, short direction)
{
	short next = index;

	do
		next = (short)(next + (direction < 0 ? -1 : 1));
	while (next >= 0 && next < count && ae_setup_entry_is_header(entries[next]));
	return next >= 0 && next < count ? next : index;
}

short ae_setup_changes(struct ae_setup_access const *access)
{
	short changes = 0;
	int option;

	if (!access)
		return 0;
	for (option = 0; option < AE_SETUP_OPTIONS; option++)
		changes = (short)(changes + (ae_setup_applies(access, option) && access->changed(access->context, option)));
	return changes;
}

/* ---------- the WEAPON PACKS screen */

static const char *const section_names[] = { "PACKS", "START WEAPONS" };

const char *ae_setup_section_name(struct ae_setup_access const *access, int section)
{
	if (section >= AE_SETUP_SECTION_PACKS && section < AE_SETUP_SECTIONS_END)
		return section_names[section - AE_SETUP_SECTION_PACKS];
	return ae_setup_group_name(access, section);
}

short ae_setup_packs_entries(struct ae_setup_access const *access, short *entries, short maximum)
{
	/* (one switch for every pack, 0.9.2: the per-pack rows are the model's, no screen lists them) */
	static const short list[] = { -1 - AE_SETUP_SECTION_PACKS, AE_SO_PACKS_ALL, AE_SO_PACKS_ON_MAP,
		-1 - AE_SETUP_SECTION_START, AE_SO_PRIMARY, AE_SO_SECONDARY };
	short written = 0, index, header = -1;

	if (!access || !entries || maximum <= 0)
		return 0;
	for (index = 0; index < COUNT(list); index++)
	{
		/* (a section's header is written with its first row, when both have room) */
		if (ae_setup_entry_is_header(list[index]))
		{
			header = list[index];
			continue;
		}
		if (!ae_setup_applies(access, list[index]))
			continue;
		if (header != -1)
		{
			if (written + 2 > maximum)
				break;
			entries[written++] = header;
			header = -1;
		}
		else if (written + 1 > maximum)
			break;
		entries[written++] = list[index];
	}
	return written;
}

int ae_setup_pack_on(struct ae_setup_access const *access, int slot)
{
	return access && slot >= 1 && slot <= AE_SETUP_PACKS && value_is(access, AE_SO_PACK_FIRST + slot - 1, 1);
}

/* the packs' names as the summary and the help say them */
static const char *const pack_names[AE_SETUP_PACKS] = { "BATTLE RIFLE", "SMG", "SUPPRESSED SMG", "CARBINE",
	"SUPPRESSED AR", "DMR", "EVO RIFLE", "NEEDLER", "BOLT SNIPER", "HJ MAGNUM", "BRUTE SHOT", "COMBAT AR", "SIDEARM",
	"ENERGY SWORD" };
static const char *const pack_facts[AE_SETUP_PACKS] = {
	"Battle rifle: three-round bursts, 3x zoom.",
	"SMG: fast and close range, 60 rounds a magazine.",
	"Suppressed SMG: quiet, tight grouping; it loses damage past 9 units.",
	"Carbine: single shots, 3x zoom, 18 rounds a magazine.",
	"Suppressed AR: a quiet, steady rifle for range.",
	"DMR: single shots, no bloom, 3x zoom, 15 rounds a magazine.",
	"EVO RIFLE: single shots, 2x zoom, 15 rounds a magazine.",
	"NEEDLER: pink needles, 12 a second, homing; seven in one target blow up together. It replaces the map's needler.",
	"Bolt sniper: one round a bolt, 4 a magazine, 2x and 8x zoom.",
	"HJ magnum: a precise, suppressed sidearm, 12 rounds a magazine, 2x zoom.",
	"Brute shot: bouncing grenades with splash, 6 a magazine, and a blade.",
	"Combat AR: a steady automatic, 36 rounds a magazine, a light zoom.",
	"Sidearm: a quick pistol, 12 rounds a magazine, a light 1.4x zoom.",
	"Energy sword: swing with the trigger; a swing at a target ahead lunges to it." };
enum { SUMMARY_NAMES_MAXIMUM = 14 };

void ae_setup_packs_summary(struct ae_setup_access const *access, char *text, int size)
{
	int slot, on = 0;
	size_t length = 0;
	char names[96];

	if (!text || size <= 0)
		return;
	names[0] = 0;
	for (slot = 1; slot <= AE_SETUP_PACKS; slot++)
	{
		if (!ae_setup_pack_on(access, slot))
			continue;
		length += (size_t)snprintf(names + length, sizeof(names) - length, "%s%s", on ? ", " : "",
			pack_names[slot - 1]);
		if (length >= sizeof(names))
			length = sizeof(names) - 1;
		on++;
	}
	if (!on)
		snprintf(text, (size_t)size, "NONE");
	else if (strlen(names) > SUMMARY_NAMES_MAXIMUM)
		snprintf(text, (size_t)size, "%d ON", on);
	else
		snprintf(text, (size_t)size, "%s", names);
}

const char *ae_setup_pack_help(struct ae_setup_access const *access, int option, int installed, char *text, int size)
{
	int slot = option - AE_SO_PACK_FIRST + 1;

	if (!text || size <= 0 || slot < 1 || slot > AE_SETUP_PACKS)
		return NULL;
	if (!ae_setup_pack_on(access, slot) && !installed)
	{
		snprintf(text, (size_t)size, "Not installed on this PC. Copy its .aepack into the packs folder next to the "
			"game and restart.");
		return text;
	}
	if (!ae_setup_pack_on(access, slot))
	{
		snprintf(text, (size_t)size, "%s {A} or left / right turns the pack on.", pack_facts[slot - 1]);
		return text;
	}
	snprintf(text, (size_t)size, "%s On the map; it can also be a start weapon.", pack_facts[slot - 1]);
	return text;
}

/* whether the weapon packs are on in the gametype (the one switch, or any slot's row) */
static int packs_any_on(struct ae_setup_access const *access)
{
	int slot;

	if (value_is(access, AE_SO_PACKS_ALL, 1))
		return 1;
	for (slot = 1; slot <= AE_SETUP_PACKS; slot++)
	{
		if (ae_setup_pack_on(access, slot))
			return 1;
	}
	return 0;
}

int ae_setup_weapon_offered(struct ae_setup_access const *access, unsigned int weapon_id)
{
	struct ae_weapon_registry_row const *row = weapon_id >= 1 && weapon_id <= AE_SETUP_WEAPON_ID_LAST ?
		ae_weapon_registry_row(weapon_id) : NULL;

	/* (the registry says which rows the cache is meant to carry; the glue says which this PC's cache does) */
	if (!row || !row->active || !access || !packs_any_on(access))
		return 0;
	return !access->weapon_carried || access->weapon_carried(access->context, weapon_id);
}

int ae_setup_value_offered(struct ae_setup_access const *access, int option, int value_index)
{
	struct ae_setup_row const *row = ae_setup_row(option);

	if (!row || value_index < 0 || value_index >= row->value_count)
		return 0;
	if ((option != AE_SO_PRIMARY && option != AE_SO_SECONDARY) || value_index < AE_SETUP_WEAPON_PACK_FIRST || !access)
		return 1;
	/* (the value the gametype has stays offered: a saved gametype's weapon is never reset silently) */
	if (access->get(access->context, option) == value_index)
		return 1;
	/* (every active registry weapon the cache carries, in either slot: the same weapon in both is the glue's to keep) */
	return ae_setup_weapon_offered(access, (unsigned int)(value_index - AE_SETUP_WEAPON_PACK_FIRST + 1));
}

short ae_setup_value_step_filtered(struct ae_setup_access const *access, int option, short current, short direction,
	int repeat, int (*offered)(struct ae_setup_access const *access, int option, int value))
{
	struct ae_setup_row const *row = ae_setup_row(option);
	short next = current, tries;

	if (!row || row->value_count <= 0)
		return current;
	/* (round past the ends on a fresh press, a held repeat stops at the end, the values not offered skipped: owner
	2026-10-23. The same rule as ae_value_step_by, which this file cannot link) */
	for (tries = 0; tries < row->value_count; tries++)
	{
		short beyond = (short)(next + (direction < 0 ? -1 : 1));

		if (repeat && (beyond < 0 || beyond >= row->value_count))
			break;
		next = (short)((beyond + row->value_count) % row->value_count);
		if (next == current)
			break;
		if (offered(access, option, next))
			return next;
	}
	return current;
}

static int setup_offered(struct ae_setup_access const *access, int option, int value)
{
	return ae_setup_value_offered(access, option, value);
}

short ae_setup_value_step(struct ae_setup_access const *access, int option, short current, short direction, int repeat)
{
	return ae_setup_value_step_filtered(access, option, current, direction, repeat, setup_offered);
}

short ae_setup_offered_values(struct ae_setup_access const *access, int option, short *indexes, short maximum)
{
	struct ae_setup_row const *row = ae_setup_row(option);
	short count = 0, index;

	if (!row || !indexes)
		return 0;
	for (index = 0; index < row->value_count && count < maximum; index++)
	{
		if (ae_setup_value_offered(access, option, index))
			indexes[count++] = index;
	}
	return count;
}
