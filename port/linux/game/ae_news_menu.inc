/*
AE_NEWS_MENU.INC

Included by menu_functions.c's news window: the sections row, the line saying where the section's news comes from, and
the event that turns to the other section (ae_news.h; tools/port_settings.py's _news_screen).
*/

/* an ASCII text into a text box that holds NEWS_LINE_LENGTH characters (text_set holds fewer) */
static void ae_news_long_text_set(struct widget_instance *text_box, char const *text)
{
	wchar_t wide[NEWS_LINE_LENGTH];
	long index;

	for (index = 0; text[index] && index < NEWS_LINE_LENGTH - 1; index++)
		wide[index] = (wchar_t)(unsigned char)text[index];
	wide[index] = 0;
	text_set_length(text_box, wide, NEWS_LINE_LENGTH);
}

/* the source line in one row, or in two cut at the space that makes the longer row shortest (a row holds some 80
characters of the small font across the widest the menus' 640 units give it) */
static void ae_news_source_set(struct widget_instance *screen, char const *text)
{
	long length = (long)strlen(text);
	long cut = 0, best = length, index;

	if (length <= 80)
	{
		ae_news_long_text_set(named(screen, "news_source_1", 0), text);
		ae_news_long_text_set(named(screen, "news_source_2", 0), "");
		return;
	}
	for (index = 1; index < length - 1; index++)
	{
		long longer = MAX(index, length - index - 1);

		if (text[index] == ' ' && longer < best)
		{
			best = longer;
			cut = index;
		}
	}
	{
		char first[NEWS_LINE_LENGTH];

		snprintf(first, sizeof(first), "%.*s", (int)cut, text);
		ae_news_long_text_set(named(screen, "news_source_1", 0), first);
		ae_news_long_text_set(named(screen, "news_source_2", 0), text + cut + 1);
	}
}

/* the section names (the chosen one blue), LB and RB (Q and C while the keyboard was used last) and the source line */
static void ae_news_update_widgets(struct widget_instance *screen)
{
	int section = ae_news_section();
	boolean arena = ae_news_has_arena_section();
	boolean keyboard = menu_button_glyph_keyboard_active(controller_of(screen));
	static short pages_last = NONE;
	static char const *text_last;

	/* (the notes came, or the page's reason changed, while the window was open: its text wrapped again) */
	if (community_news_count() != pages_last || community_news_text(news_screen.release) != text_last)
	{
		pages_last = community_news_count();
		text_last = community_news_text(news_screen.release);
		news_screen.wrapped_release = NONE;
	}
	visible_set(named(screen, "news_section_ce_on", 0), section == AE_NEWS_CE);
	visible_set(named(screen, "news_section_ce_off", 0), section != AE_NEWS_CE);
	visible_set(named(screen, "news_section_ae_on", 0), arena && section == AE_NEWS_AE);
	visible_set(named(screen, "news_section_ae_off", 0), arena && section != AE_NEWS_AE);
	visible_set(named(screen, "news_section_lb", 0), arena);
	visible_set(named(screen, "news_section_rb", 0), arena);
	news_text_set(named(screen, "news_section_lb", 0), keyboard ? "Q" : "LB");
	news_text_set(named(screen, "news_section_rb", 0), keyboard ? "C" : "RB");
	ae_news_source_set(screen, ae_news_source_line(section));
}

/* "ae news section" (LB, RB: the other section) and "ae news section ce" / "ae news section ae" (a click on a name):
that section, from its first page */
static boolean ae_news_section_event(char const *which)
{
	if (!strcmp(which, " ce"))
		ae_news_section_set(AE_NEWS_CE);
	else if (!strcmp(which, " ae"))
		ae_news_section_set(ae_news_has_arena_section() ? AE_NEWS_AE : AE_NEWS_CE);
	else
		ae_news_section_flip();
	return news_initialize();
}
