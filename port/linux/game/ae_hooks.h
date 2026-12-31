/*
AE_HOOKS.H

What the AE hook lines in upstream files call (ae_hooks.txt lists those lines;
notes/ae-hooks.md says where each goes). Included after cseries.h (boolean).
*/

#ifndef __AE_HOOKS_H
#define __AE_HOOKS_H

/* AE_SAVED_GAMES_MAXIMUM (the multiplayer settings list's size) */
#include "ae_saved_limits.h"
/* (0.4.0) the pause menu's hooks: ui_check_for_pause_game's START */
#include "ae_pause.h"

struct halo_ui_pointer;
struct event_record;
struct widget_instance;
union rectangle2d;
union point2d;

/* (map folders, ui_widget.c's spinner_string_list_get_string) the PC map lists' chooser's value's name, a page's, or
NULL for another string list's (ae_map_folders.c) */
wchar_t const *ae_map_pages_spinner_string(long string_list_index, short string_index);
/* display.arena_menus (HALO_ARENA_MENUS), read once */
boolean ae_menus_active(void);
/* (0.7.5) game.intro_movies: the opening movie and the main menu's idle movies play (the credits' always does) */
boolean ae_intro_movies_on(void);
/* (0.7.5) a movie is playing and a key (Escape, Enter, Space) or the left mouse button was pressed since the last call:
the movie stops, its sound stream with it */
boolean ae_bink_skip_pressed(void);
/* (0.7.0) the game's main menu not drawn while AE's is about to take its place (ui_widget.c render_ui_widgets) */
boolean ae_hooks_classic_main_menu_hidden(void);
/* (0.4.0, display_error) TRUE: AE shows the game's error as its own error dialog (its menus on, at the main menu or
over an AE screen; port_text the port's own text, else the game's for error_code), and the game's error widget is not
loaded (ae_glue_errors.c) */
boolean ae_errors_take(short error_code, wchar_t const *port_text);
/* a co-op network client is losing its host while its game record still says so; true when AE will replace the error */
int ae_campaign_host_left_mark(void);
/* (ae_glue_campaign.c) a Workshop mission is a level the game hosted alone for the AI squad may play (the co-op level choice) */
int ae_campaign_hosted_map_allowed(char const *map_name);
/* (ae_glue_campaign.c) the hosted game's level has loaded and its players spawned: a CONTINUE with the squad reads the saved
game here, once, as main_new_map does for a game played alone */
void ae_campaign_hosted_loaded(void);
/* (0.7.7) a join by address still trying its tunnel: the game's network errors wait (ae_glue_lobby.c) */
int ae_lobby_join_holds_errors(void);
/* (ae_ui_process) an error taken before AE's screens were there opens once they are */
void ae_errors_tick(void);
/* TRUE: AE's menus handled this frame (process_ui_widgets returns) */
boolean ae_ui_process(void);
/* draws AE's screens over the widgets of one view (render_ui_widgets) */
void ae_ui_render(short local_player_index, union rectangle2d const *window_bounds);
/* TRUE: AE's menus took the pointer (ui_widgets_process_mouse drops its clicks) */
boolean ae_ui_pointer(struct halo_ui_pointer const *pointer);
/* TRUE while AE's screens are up (the flag, a screen open, a renderer, no server browser): upstream's menus then
keep the pointer and the keys (early check A) */
boolean ae_ui_takes_pointer(void);
/* (social_chat.c, once a frame) TRUE once, as one of AE's menus opens over a game */
boolean ae_ui_opened_over_chat(void);
/* TEST RUN: closes AE's screens and reads debug.ae_test_screen again as the main menu next shows (ae_hooks.c) */
void ae_ui_test_screen_rearm(void);
/* TEST RUN: the test screen debug.ae_test_screen asked for is up (1) */
int ae_ui_test_screen_open(void);
/* closes upstream's widgets because an AE screen replaces them (gallery, lobby drives, AE's lobby session) */
void ae_ui_replace_menus(void);
/* (ae_classic_screen.c) AE's screens closed and its main menu kept out, for a screen of the PC menus */
void ae_ui_classic_prepare(void);
/* (TEST RUN's setup undone) a classic page it staged goes: AE's main menu comes back */
void ae_ui_classic_release(void);
/* the game loaded its main menu (main_screen_shell_load, through ae_community_main_menu_loaded): AE's main menu may
take its place (ae_hooks.c) */
void ae_ui_game_main_menu_loaded(void);
/* a level or game was just started from AE's screens (CAMPAIGN): the main menu stays closed while the game still
shows its main menu for a frame or more, until it leaves it (or a few seconds pass) */
void ae_ui_game_starting(void);
/* (M2, ui_widget.c network_game_reset_to_pregame_ui, preflight P19) TRUE when AE shows its own lobby for its own
session back from a game, instead of upstream's pregame / SELECT MAP screens (ae_glue_lobby.c) */
boolean ae_lobby_take_pregame_ui(void);
/* (M2, network_client_manager.c where an advertisement's network version is stored) a LAN host advertising: its
network version and netcode flags (HALO_PORT_ADVERTISED_*), for AE's join reasons (ae_glue_lobby.c) */
void ae_lobby_advertised(unsigned short version, unsigned char flags);
/* the settings the widgets read, cached; ae_settings_refresh re-reads config (M3 calls it after a change) */
float ae_settings_ui_scale(void);
boolean ae_settings_reduce_motion(void);
float ae_settings_menu_volume(void);
void ae_settings_refresh(void);
/* a validated CE split-pause screen opened, for its regression log */
void ae_ce_map_widget_opened(long tag_index, short local_player_index);
/* a CE split-pause screen's centring in its view: its offset moved by the view's centring less the one the menus
add, its clip (the bounds) opened out by it (any other widget: nothing) */
void ae_ce_map_view_place(long tag_index, union rectangle2d const *window_bounds, union point2d *offset,
	union rectangle2d *bounds);
/* a validated CE pause tag's Halo PC-only function, before the Xbox table */
int ae_ce_map_event_function(struct widget_instance *widget, struct event_record *event,
	word function_index, boolean *widget_deleted, boolean *result);
/* (0.5.0, network_client_manager.c) a joining client's player additions map sharing held, asked for once the hold
is over (ae_held_players.c): note an ask held or not (TRUE, as add_player returns for a held one), send the held
ones from the client's idle, forget them all at the client's reset */
struct network_game_client;
struct network_game;
boolean ae_held_player_note(short local_player_index, boolean is_held);
/* (0.7.9 join race) a removal ask: the controller is no longer wanted in the game (no ask again for it) */
void ae_held_player_removed(short local_player_index);
/* (ready: the client in the pregame or in a game in progress it has loaded) */
void ae_held_players_send(struct network_game_client *client, boolean ready, long machine_index,
	struct network_game const *game);
void ae_held_players_clear(void);
/* (0.7.9, network_client_manager.c) the dedicated server's own load of a game failed and the director kept the session
(back to the lobby, server_director.c): the host's client has not failed its connection. Asked once, clears */
boolean server_director_load_failure_kept(void);

#endif
