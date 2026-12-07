/* ae_ui.h: Arena Evolved menus, the UI core (screen stack, owners, event routing, focus memory, key repeat).
 *
 * Pure C with no engine includes, so the unit tests build it on its own (port/linux/tests/ae_ui_test.c).
 *
 * Screens: a stack of up to AE_MAXIMUM_SCREENS; the top screen gets the input, every screen draws from the
 * bottom of the stack to the top (dialogs draw over the screens under them).
 *
 * Owners: a screen belongs to one local player (0-3), to anyone (AE_OWNER_ANY), or inherits the top screen's owner
 * when pushed (AE_OWNER_PARENT; anyone at the root). Inheritance keeps a screen and every dialog or sub-screen it
 * opens with the same player. An event's player is the local player its controller drives (ae_input_rules.h
 * ae_input_player_of_controller, from the game's own bindings), or AE_PLAYER_NONE for a controller no player has.
 * Input from a player who doesn't own the top screen is dropped, except START on a screen whose class sets
 * start_from_anyone (lobbies: join / your own settings). An unhandled BACK from the owner pops the screen.
 *
 * Focus memory: each screen's `focus` is opaque to the core and survives while screens above it come and go,
 * so BACK returns to the row the player left. List screens keep their list's focus (ae_list.focus) as the
 * live value: they copy it into screen->focus in `leave` and restore it from screen->focus in `enter`.
 *
 * Last device: the device of the last event that passed the owner filter (prompts show its glyphs); another
 * player's dropped input doesn't change it.
 *
 * Pointer (mouse, touch): it belongs to the player of the first controller (the keyboard's), named in the pointer.
 * It reaches the top screen's `pointer` handler when that screen is that player's or anyone's; moving the mouse or
 * clicking makes the keyboard and mouse the last device (a touch doesn't: the prompts stay as they were).
 *
 * Key repeat: a held direction steps once on the press, again after 400 ms, then every 80 ms, every 40 ms after
 * it has been held 1 s. At most one step per call: after a stall the missed ticks are skipped, not replayed. A repeat
 * seeded as held (ae_repeat_seed) steps only after it is let go of and pressed again.
 */
#ifndef __AE_UI_H
#define __AE_UI_H

enum ae_action { AE_ACTION_NONE, AE_ACTION_UP, AE_ACTION_DOWN, AE_ACTION_LEFT, AE_ACTION_RIGHT, AE_ACTION_ACCEPT,
	AE_ACTION_BACK, AE_ACTION_TAB_PREVIOUS, AE_ACTION_TAB_NEXT, AE_ACTION_X, AE_ACTION_Y, AE_ACTION_START,
	AE_ACTION_SELECT, AE_ACTION_PAGE_UP, AE_ACTION_PAGE_DOWN,
	/* (0.7.5) the right stick pressed in, G on the keyboard: a screen's own switch */
	AE_ACTION_THUMB,
	/* (0.7.6) Home and End on the keyboard: a list's first and last row, a picker's */
	AE_ACTION_HOME, AE_ACTION_END,
	/* (0.9.3) "/" on the keyboard: a screen's find (SETTINGS' FIND A SETTING); a pad's is the screen's own button */
	AE_ACTION_FIND,
	/* (0.9.4 button canon) the Delete key on the keyboard: the focused row's remove (it asks first); no pad button */
	AE_ACTION_DELETE, AE_NUMBER_OF_ACTIONS };
/* (0.7.6) AE_DEVICE_UNIVERSAL: BUTTON PROMPTS UNIVERSAL on any pad (place dots; the shoulders and triggers as an Xbox pad's) */
enum ae_device { AE_DEVICE_KEYBOARD_MOUSE, AE_DEVICE_XBOX, AE_DEVICE_PLAYSTATION, AE_DEVICE_NINTENDO, AE_DEVICE_UNIVERSAL };
enum { AE_OWNER_ANY = -1, AE_PLAYER_NONE = -2, AE_OWNER_PARENT = -3, AE_MAXIMUM_PLAYERS = 4,
	AE_MAXIMUM_SCREENS = 16 };
/* repeat: a held direction's repeat step (not its press): the cursor sound plays at most every 80 ms for those */
struct ae_event { short player; unsigned char action; unsigned char device; unsigned char repeat; };
/* the pointer this frame, in layout units of the whole frame (ae_layout.h) */
struct ae_pointer { float x, y; unsigned char moved, left_clicks, right_clicks, touch; signed char wheel_steps;
	short player;
	/* (M2) the left button held now (a thumb drag); a change of it is an event of its own */
	unsigned char left_held; };
struct ae_screen;
struct ae_screen_class
{
	const char *name;
	void (*enter)(struct ae_screen *screen);
	void (*leave)(struct ae_screen *screen);
	/* nonzero: handled; BACK not handled pops the screen */
	int (*handle)(struct ae_screen *screen, struct ae_event const *event);
	void (*draw)(struct ae_screen *screen);
	/* nonzero: START from a player who doesn't own the screen still reaches handle (lobbies: join / your settings) */
	int start_from_anyone;
	/* the pointer (hover, clicks, wheel); NULL: the screen takes none */
	void (*pointer)(struct ae_screen *screen, struct ae_pointer const *pointer);
	/* (M2; appended: initialisers that stop earlier zero them) nonzero: a popover (dialog, picker, keyboard): fades
	and scales over the screens under it, which keep drawing; else a screen (slides) */
	int popover;
	/* (M2) once a frame for the top screen, before input (text fields); NULL: none */
	void (*update)(struct ae_screen *screen);
};
struct ae_screen { struct ae_screen_class const *screen_class; short owner; short focus; void *data; };

/* empties the stack (no leave calls) and forgets the last device; then the reset hooks (M2: text editing's, which
ends typing mode; the dialogs', which revert a timed revert) */
void ae_ui_reset(void);
/* (M2) adds a reset hook (once; at most 4): 0 when full */
int ae_ui_add_reset_hook(void (*hook)(void));
/* pushes a screen (focus 0) and calls its enter; AE_OWNER_PARENT inherits the top screen's owner, or anyone at the
root; 0 when the stack is full */
int ae_ui_push(struct ae_screen_class const *screen_class, short owner, void *data);
/* calls the top screen's leave and removes it; its close motion then draws its ghost (its draw, after its leave) for
up to 200 ms, until any input, push or pop: the screen's data must stay drawable that long (use ae_ui_remove to
free it at once) */
void ae_ui_pop(void);
struct ae_screen *ae_ui_top(void);
/* (M2) while a screen draws (its draw may read these): whether it is a closing screen's ghost (drawn after its leave,
going out: it takes no hits), and the alpha and scale its motion gives it (ae_ui_draw passes them to before_draw too) */
int ae_ui_drawing_ghost(void);
float ae_ui_drawing_alpha(void);
float ae_ui_drawing_scale(void);
/* (M2) removes the topmost screen with this data wherever it is, at once with no close motion (the top: its leave, as
ae_ui_pop, but no ghost; under others: its leave): its data may be freed or reused right after; 0 when none has it */
int ae_ui_remove(void const *data);
int ae_ui_depth(void);
/* (M2) whether a screen on the stack has this data (a widget's state: open or left behind by a reset) */
int ae_ui_holds(void const *data);
/* routes one event to the top screen (owner filter, START from anyone, BACK pops) */
void ae_ui_dispatch(struct ae_event const *event);
/* inside a dispatch: whether the event is a held direction's repeat step (value steps clamp then, wrap on a fresh press) */
int ae_ui_event_repeat(void);
/* routes the pointer to the top screen, if it is the pointer's player's or anyone's */
void ae_ui_dispatch_pointer(struct ae_pointer const *pointer);
/* draws every screen, bottom to top */
void ae_ui_draw(void);
/* called before each screen's draw (M1 review M3: no view, clip or alpha leaks between screens): the hooks set
it to reset the view to the whole frame and apply the screen's motion (offset_x_u, alpha, scale: 0, 1, 1 until
Task 5's motion); NULL: none */
typedef void (*ae_ui_before_draw)(struct ae_screen const *screen, int index, float offset_x_u, float alpha,
	float scale);
void ae_ui_set_before_draw(ae_ui_before_draw before);
/* (0.4.0) an event dropped as not the top screen owner's goes to this hook (NULL: none): the pause menu's other
split-screen players, whose own pauses stay theirs while one player's SETTINGS is the top screen */
typedef void (*ae_ui_unowned)(struct ae_event const *event);
void ae_ui_set_unowned(ae_ui_unowned hook);
/* something drawn over the screens that takes the input before any screen: each event and each pointer frame is offered to
these first (nonzero: taken, the screens see none of it); NULL: none */
typedef int (*ae_ui_grab_event)(struct ae_event const *event);
typedef int (*ae_ui_grab_pointer)(struct ae_pointer const *pointer);
void ae_ui_set_grab(ae_ui_grab_event event, ae_ui_grab_pointer pointer);
/* the top screen's update (ae_hooks calls it before ae_input_poll) */
void ae_ui_update(void);
enum ae_device ae_ui_last_device(void);
/* (0.7.6) whether the last input's prompts show the face buttons swapped: the prompt for an action is the glyph of the
button that does it in the family drawn (ae_input.c knows the pad, its A/B SWAP and BUTTON PROMPTS); set before each
dispatch, 0 after a reset */
void ae_ui_set_prompt_swap(int swapped);
/* the device the prompts show, set outside a dispatch (ae_input_prompts_changed: BUTTON PROMPTS changed under the pad pressed) */
void ae_ui_set_last_device(enum ae_device device);
int ae_ui_prompt_swap(void);
/* key repeat: steps due now for a held direction (400 ms, then 80 ms, 40 ms after 1 s held) */
struct ae_repeat { unsigned long since, next; int held; };
int ae_repeat_update(struct ae_repeat *repeat, int held, unsigned long now_ms);
/* starts a repeat as held (a direction already held when a screen opens, or after a stall): no step until it is let
go of and pressed again; not held: as new */
void ae_repeat_seed(struct ae_repeat *repeat, int held, unsigned long now_ms);

#endif
