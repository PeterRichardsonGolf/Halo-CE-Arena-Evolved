/*
AE_FIRST_PAGE.H

A page of text shown before the game starts, for where no message box can be
seen or answered (Steam's Game Mode): ae_first_page.c.
*/

#ifndef __AE_FIRST_PAGE_H
#define __AE_FIRST_PAGE_H

/* shows the title and the text over the whole display until any button, key or click, or the window's close; the text's
"\n" breaks a line, a long line is wrapped. Returns 0 where no window opens (the caller's log line is then all there is) */
int ae_first_page_show(const char *title, const char *text);

/* the length in bytes of the part of text that fits one line of width: up to a "\n", else to the last space that fits,
else as many characters as fit (one at least). measure gives a piece's width */
int ae_first_page_line(const char *text, float width, float (*measure)(const char *piece, void *context), void *context);

#endif
