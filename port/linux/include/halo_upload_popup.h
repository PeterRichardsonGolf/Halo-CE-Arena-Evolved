/*
HALO_UPLOAD_POPUP.H

The panel of a transfer with the community server (port/linux/game/
social_menu.c's social_menu_upload_*): a problem report being sent, a tag
profile's files being uploaded or downloaded; or the question, at the main
menu, whether to report a last session cut short (crash_notice.h). While it is up it is modal,
as the overlay menu is: the game and the menus get no controller, key or
pointer input (xinput_sdl.c, ui_widget.c), only the panel does. B or Escape
cancels the transfer; once it ended, A, B, Enter, Escape or a click on its
button closes it.
*/

#ifndef __HALO_UPLOAD_POPUP_H
#define __HALO_UPLOAD_POPUP_H

struct halo_ui_pointer;

/* whether the panel is up (and takes the input) */
int social_menu_upload_modal(void);
/* a controller's buttons at this read (halo_overlay_menu.h's bits): nonzero
while the panel is up, when the game gets none of the controller */
unsigned char social_menu_upload_take_pad(short port, unsigned long buttons);
/* a key pressed while the panel is up (a virtual key: VK_ESCAPE, VK_RETURN) */
void social_menu_upload_key(int virtual_key);
/* the menus' pointer while the panel is up */
void social_menu_upload_pointer(struct halo_ui_pointer const *pointer);

#endif
