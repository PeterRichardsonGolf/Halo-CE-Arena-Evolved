/*
VIRTUAL_KEYBOARD.H

header included in hcex build.
*/

#ifndef __VIRTUAL_KEYBOARD_H
#define __VIRTUAL_KEYBOARD_H
#pragma once

/* ---------- headers */

#include "cseries/cseries.h"

/* ---------- constants */

/* ---------- macros */

/* ---------- structures */

/* ---------- prototypes/EXAMPLE.C */

boolean virtual_keyboard_initialize(
	void);
void virtual_keyboard_dispose(
	void);
boolean virtual_keyboard_launch(
	wchar_t *text_buffer,
	word buffer_size,
	short caption_index);
/* port: the next launch keeps a name that is not a player profile
(the campaign randomizer's). One launch, then it is a profile's again */
void virtual_keyboard_allow_any_name(
	void);
/* port: the next launch's Done keeps an empty text, not refused as a
saved game's empty name (one launch) */
void virtual_keyboard_allow_empty_text(
	void);
/* port: the next launch's caption, the caller's own text (one launch) */
void virtual_keyboard_set_caption(
	wchar_t const *caption);
/* port: the keyboard for a menu's text field (menu_functions.c's text
fields, on the consoles and Android): any text, of up to buffer_size bytes
with its end (63 characters at most), under its own caption; a password's
(masked) shown as stars. Done keeps whatever was typed
(virtual_keyboard_last_exit_saved_text), B leaves it as it was */
boolean virtual_keyboard_launch_text(
	wchar_t *text_buffer,
	word buffer_size,
	char const *caption,
	boolean masked);
boolean virtual_keyboard_active(
	void);
void virtual_keyboard_close(
	void);
boolean virtual_keyboard_last_exit_saved_text(
	void);
void virtual_keyboard_process(
	void);
void virtual_keyboard_render(
	void);

/* port: a tap presses a key, or activates a footer shortcut. The hit index
matches virtual_keyboard_target_rectangles, or NONE outside the targets. */
boolean virtual_keyboard_click(
	short x,
	short y,
	long *hit);

/* port: keys, optional Backspace and Shift shortcuts, then Back and Select/Done */
long virtual_keyboard_target_rectangles(
	rectangle2d *rectangles,
	long maximum);

/* ---------- globals */

/* ---------- public code */

#endif // __VIRTUAL_KEYBOARD_H
