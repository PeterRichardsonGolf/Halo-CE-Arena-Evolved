#ifndef LIGHTING_MENU_H
#define LIGHTING_MENU_H

/* Group controls stage ON/OFF normally in the menu; no legacy CUSTOM state.
   Return -1 for an unrelated setting, otherwise the operation's success. */
int lighting_menu_text(const char *name, char *text, unsigned int size, int defaults);
int lighting_menu_write(const char *name, const char *value);
/* Whether this image has the dynamic lighting: 1 where lighting_config.c is
   linked (the OpenGL builds), 0 where dynamic_lighting_disabled.c takes its
   place (Android, and the Vulkan and deko3d images). Video Setup's Dynamic
   Lighting row is hidden without it (menu_functions.c). */
int lighting_menu_available(void);

#endif
