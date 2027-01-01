/*
HALO_KEYBOARD.H

The keyboard and mouse's own controls (port/linux/src/xinput_sdl.c): in the
game they do not drive the first controller, as they do in the menus, but
the player's actions themselves, by the bindings in config.toml's
[controls] (Settings > Controls Setup changes them). The game takes them
with the first controller's (source/input/input_abstraction.c), so the
profile's button layout is the controller's alone, and reloading has a key
of its own (source/game/player_control.c).
*/

#ifndef HALO_KEYBOARD_H
#define HALO_KEYBOARD_H

enum halo_keyboard_action
{
	HALO_KEYBOARD_MOVE_FORWARD,
	HALO_KEYBOARD_MOVE_BACKWARD,
	HALO_KEYBOARD_STRAFE_LEFT,
	HALO_KEYBOARD_STRAFE_RIGHT,
	HALO_KEYBOARD_JUMP,
	HALO_KEYBOARD_CROUCH,
	HALO_KEYBOARD_FIRE,
	HALO_KEYBOARD_THROW_GRENADE,
	HALO_KEYBOARD_MELEE,
	HALO_KEYBOARD_RELOAD,
	HALO_KEYBOARD_ZOOM,
	HALO_KEYBOARD_SWITCH_WEAPON,
	HALO_KEYBOARD_SWITCH_GRENADE,
	HALO_KEYBOARD_ACTION,
	HALO_KEYBOARD_FLASHLIGHT,
	/* (these two press the controller's Back and Start, which the menus
	read from it) */
	HALO_KEYBOARD_SCOREBOARD,
	HALO_KEYBOARD_PAUSE,
	HALO_KEYBOARD_SCREENSHOT,
	/* (voice chat's, which the game itself does not read:
	halo_push_to_talk_held) */
	HALO_KEYBOARD_PUSH_TO_TALK,
	/* (the text chat's, which the game itself does not read: a line to
	everyone, or to the team: port/linux/game/network_chat.c) */
	HALO_KEYBOARD_CHAT,
	HALO_KEYBOARD_TEAM_CHAT,
	/* text chat's (port/linux/game/chat.c reads them; the game does not):
	a line to everyone, to the team, and the recent lines */
	HALO_KEYBOARD_CHAT_ALL,
	HALO_KEYBOARD_CHAT_TEAM,
	HALO_KEYBOARD_CHAT_LOG,
	HALO_KEYBOARD_DEV_CAMERA, /* AE hook */
	HALO_KEYBOARD_DEV_SHOULDER, /* AE hook */
	HALO_KEYBOARD_DEV_FREE_CAMERA, /* AE hook */
	HALO_KEYBOARD_TEST_PASS, /* AE hook */
	HALO_KEYBOARD_TEST_FAIL, /* AE hook */
	HALO_KEYBOARD_TEST_NOTE, /* AE hook */
	HALO_KEYBOARD_TEST_SKIP, /* AE hook */
	HALO_KEYBOARD_TEST_RELOAD, /* AE hook */
	HALO_KEYBOARD_TEST_BACK, /* AE hook */
	HALO_KEYBOARD_TEST_HIDE_CARD, /* AE hook */
	HALO_KEYBOARD_MARK, /* AE hook */
	HALO_KEYBOARD_GRENADE_NEXT, /* AE hook */
	HALO_KEYBOARD_GRENADE_PREVIOUS, /* AE hook */
	/* (the players' votes', yes and no in the vote running: port/linux/game/
	network_votekick.c, read with the chat's keys) */
	HALO_KEYBOARD_VOTE_YES,
	HALO_KEYBOARD_VOTE_NO,
	/* (the callout wheel's eight slices as keys, the squad's orders in a campaign: port/linux/game/ae_marks.c) */
	HALO_KEYBOARD_SQUAD_SMART, /* AE hook */
	HALO_KEYBOARD_SQUAD_ATTACK, /* AE hook */
	HALO_KEYBOARD_SQUAD_ENEMY, /* AE hook */
	HALO_KEYBOARD_SQUAD_REGROUP, /* AE hook */
	HALO_KEYBOARD_SQUAD_DEFEND, /* AE hook */
	HALO_KEYBOARD_SQUAD_RIDE, /* AE hook */
	HALO_KEYBOARD_SQUAD_GOING, /* AE hook */
	HALO_KEYBOARD_SQUAD_WATCH, /* AE hook */
	/* (hides and shows teammates' names above their heads:
	source/interface/hud.c) */
	HALO_KEYBOARD_TEAMMATE_NAMES,
	NUMBER_OF_HALO_KEYBOARD_ACTIONS
};

/* the actions the keyboard and mouse hold for the player on the controller
(a bit for each halo_keyboard_action): theirs is the first's; none while a
menu or the console is up, or a chat line is typed */
unsigned long long halo_keyboard_actions(short controller_index); /* AE hook */
/* ... and in the menus too (none while a line, a menu's text field or the
console is typed in): the fork's chat box's keys (port/linux/game/
social_chat.c) */
unsigned long halo_keyboard_actions_anywhere(void);
/* whether a key of the keyboard was pressed after a controller's buttons or
sticks, or the touchscreen, were last used (sdl_platform.c): a name typed in
the overlay menu shows its on-screen keyboard only when not */
int halo_keyboard_typed_last(void);
/* whether, in a replay's playback, the keyboard or the mouse was used after
the first controller (xinput_sdl.c): its hints name their keys */
int halo_replay_keyboard_last(void);
int halo_teammate_names_shown(void);
/* ... and in the menus (the carnage report's among them), the text chat's
keys alone (HALO_KEYBOARD_CHAT and HALO_KEYBOARD_TEAM_CHAT): none while a
text field or the on-screen keyboard types, the console is up, or a chat
line is typed (port/linux/game/network_chat.c, between a network game's
rounds) */
unsigned long halo_keyboard_menu_chat_actions(void);
/* whether a menu's text field or the game's on-screen keyboard types (the
keys go to it): the text chat hides meanwhile between a network game's
rounds */
int halo_menu_text_typing(void);
/* Current binding label, slot 0/1; zero and empty for unbound or invalid inputs. */
int halo_keyboard_binding_label(int action, int slot, char *shown, unsigned int size);
/* whether voice chat's push to talk is held (controls.push_to_talk), in the
game and in the menus alike */
int halo_push_to_talk_held(void);

/* the first controller's buttons (with the touch controls'), as the text
chat's on-screen keyboard reads them: a bit for each (port/linux/game/
network_chat.c). The game gets none of the controller while that keyboard is
up (network_chat_keyboard_open), nor the touch controls' stick and look */
enum halo_chat_pad_button
{
	HALO_CHAT_PAD_UP,
	HALO_CHAT_PAD_DOWN,
	HALO_CHAT_PAD_LEFT,
	HALO_CHAT_PAD_RIGHT,
	HALO_CHAT_PAD_A,
	HALO_CHAT_PAD_B,
	HALO_CHAT_PAD_X,
	HALO_CHAT_PAD_Y,
	HALO_CHAT_PAD_START,
	/* the left stick, pushed most of the way */
	HALO_CHAT_PAD_STICK_UP,
	HALO_CHAT_PAD_STICK_DOWN,
	HALO_CHAT_PAD_STICK_LEFT,
	HALO_CHAT_PAD_STICK_RIGHT,
	/* the shoulder buttons (the Xbox pad's white and black; the right one turns
	the chat line's channel) */
	HALO_CHAT_PAD_LEFT_SHOULDER,
	HALO_CHAT_PAD_RIGHT_SHOULDER,
	/* the right stick clicked in (R3) */
	HALO_CHAT_PAD_RIGHT_THUMB,
	NUMBER_OF_HALO_CHAT_PAD_BUTTONS
};

unsigned long halo_chat_pad_buttons(void);
/* whether the first player last used a controller (a button pressed, a
stick moved) rather than the keyboard and mouse: the vote's box shows the
D-pad's keys then (port/linux/game/network_votekick.c) */
int halo_gamepad_last_used(void);
/* Raw physical snapshot: suppress the button which opened controller chat. */
unsigned long halo_chat_pad_buttons_for_port(short port);
/* the taps on the touchscreen outside the menus since the last call while
that keyboard is up, and where the latest was (0 to 1 across and down the
window) */
int halo_chat_taps(float *x, float *y);
/* whether the touch controls hold the screen's bottom left, where the chat
then goes at the top left: on Android, and in a browser once its touch
controls have been used */
int halo_chat_touch_layout(void);
/* whether a chat line (and a Tag Editor's name) is typed with the system's
own keyboard, as a player profile's name is (platform_text_typing), and not
with the game's on-screen one: on Android, its touch controls used. What it
types arrives as keys; it comes up while network_chat_system_keyboard is
(xinput_sdl.c), and _again brings it up once more (a tap, after it was
closed by hand) */
int halo_system_keyboard(void);
void halo_system_keyboard_again(void);
/* the mouse wheel's notches turned while a chat line is typed, since the
last call (up positive): they scroll the lines, not the weapons */
int halo_chat_wheel_steps(void);

/* the game's button prompts show the keyboard's keys, not the
controller's buttons (the keyboard or mouse used last, unless
input.keyboard_prompts is false: platform_prompt_scheme), and the key of an action as the menus name it ("E", "Space", "Mouse
Left"): 0 for one with none (xinput_sdl.c) */
int halo_keyboard_prompts(void);
int halo_keyboard_action_shown(int action, char *shown, unsigned long size);

/* text chat's line is being typed, or its log is open (chat.c): the
keyboard's keys go to it alone, as with the console (none drives the
player or the menus) */
void platform_chat_typing(int typing);

/* escape was pressed while text chat's line or log was up (once for each
press): it closes them even if its keystroke never reaches the chat */
int platform_chat_escape(void);
#ifdef HALO_WINDOWS
enum halo_chat_ime_action
{
	_chat_ime_text,
	_chat_ime_cancel,
	_chat_ime_submit,
	_chat_ime_channel,
	_chat_ime_delete,
	_chat_ime_older,
	_chat_ime_newer,
	_chat_ime_paste,
};

/* SDL text and editing keys share a queue so rapid typing and deletion
reach the line in the same order. The preview belongs to the input method. */
int platform_chat_ime_set(int show);
int platform_chat_ime_next(enum halo_chat_ime_action *action, char *text, int size);
void platform_chat_ime_preview(char *text, int size);
#endif

#endif
