/*
AE_XP_PAGE.H

What the post-game XP page shows (ae_screen_xp_page.h), and the two places it is made from: Content Evolved's summary of a Firefight
or campaign game (his lines, his 42-rank service ladder) and AE's career XP of a finished multiplayer game (the 30-rank career
ladder). The two ladders stay apart: SERVICE RANK is his, CAREER RANK is AE's. Menus' thread only.
*/

#ifndef AE_XP_PAGE_H
#define AE_XP_PAGE_H

#include "halo_firefight.h"
#include "ae_xp_page_rules.h"

enum { AE_XP_PAGE_PVE = 1, AE_XP_PAGE_MP = 2 };

struct ae_xp_page_row
{
	char label[40];
	long count, xp;
	/* a challenge that paid: its row says so */
	int challenge;
};

struct ae_xp_page_data
{
	int kind;
	short local;
	/* the player's view as the game lays split screen out (ae_glue_postgame_view): its index, how many views, whether it spans two columns */
	short view, views, spans;
	char title[16], subtitle[120], name[48];
	struct firefight_emblem_info emblem;
	int have_emblem;
	struct ae_xp_page_row rows[AE_XPP_ROWS];
	int row_count;
	/* the XP before the game and what the game gave (the sum of the rows) */
	long start_xp, gained;
	/* the three lifetime columns at the panel's foot */
	char life_label[3][24], life_value[3][24];
	/* his service XP a multiplayer game gave as well: the page says so when it is above 0 */
	long also_service_xp;
};

/* a ladder's place for an XP (kind: AE_XP_PAGE_PVE his service rank, AE_XP_PAGE_MP AE's career rank) */
struct ae_xp_ladder
{
	char name[48], next[56];
	int grade, index, rank, rank_count, tour, tour_count;
	/* the XP the rank begins at and its width (0 on the last rank) */
	long rank_start, rank_cost;
	/* the rank's picture and its tour's (ae_draw images, 0 none); square: MCC's art, drawn in a square box */
	int insignia_image, tour_image, square;
	/* a Content Evolved ladder's pictures by index (ae_pve_art_draw_rank): the insignia 0 .. 41 and the tour shield 0 .. 10, -1 for none */
	int insignia_index, tour_index;
	char label[16];
};
void ae_xp_ladder_at(int kind, long xp, struct ae_xp_ladder *out);

/* the made-up game of DEV MODE: a Firefight game (rank_up: it passes ranks) or a multiplayer one */
void ae_xp_page_sample(int kind, int rank_up, struct ae_xp_page_data *data);
/* the page's data from his summary of a game just left (local 0 .. 3: whose emblem and records); 1 when there is something to show */
int ae_xp_page_from_summary(struct firefight_postgame_xp_summary const *summary, short local, struct ae_xp_page_data *data);
/* the page's data from AE's last paid multiplayer game of a local player; subtitle: "TEAM SLAYER ON BLOOD GULCH · WIN"; 1 when
   the game paid */
int ae_xp_page_from_career(short local, char const *subtitle, struct ae_xp_page_data *data);

/* each frame: notes the Firefight or campaign game being played (its map, difficulty, sets and points: the page's subtitle), and
   opens the page for his card of a game just left when the menus are up */
void ae_xp_page_tick(void);
/* DEV MODE: notes a made-up Firefight game for the next page's subtitle (HALO, HEROIC, 2 sets, 48,300 points) */
void ae_xp_page_stage_game(void);
/* DEV MODE: the page of the last paid multiplayer game of local player 0 (`social career last`), opened now; 1 when it opened */
int ae_xp_page_open_career(void);
/* DEV MODE: the made-up multiplayer game's page (with the service XP line), or (split) two seats of a split screen */
int ae_xp_page_open_sample(int split);  /* split 2: two seats, 4: four */

#endif
