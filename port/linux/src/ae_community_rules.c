/*
AE_COMMUNITY_RULES.C

Arena Evolved: the community services' opt-in, its rules (ae_community_rules.h).
*/

#include "ae_community_rules.h"

#include <ctype.h>
#include <string.h>

static int same_word(char const *value, char const *word)
{
	while (*value && *word)
	{
		if (tolower((unsigned char)*value) != *word)
			return 0;
		value++;
		word++;
	}
	return !*value && !*word;
}

int ae_community_state_of(char const *value)
{
	if (!value)
		return AE_COMMUNITY_ASK;
	if (same_word(value, "yes"))
		return AE_COMMUNITY_YES;
	if (same_word(value, "no"))
		return AE_COMMUNITY_NO;
	return AE_COMMUNITY_ASK;
}

int ae_community_state_versioned(char const *value, long answered_version, long page_version)
{
	int state = ae_community_state_of(value);

	if (state != AE_COMMUNITY_ASK && answered_version < page_version)
		return AE_COMMUNITY_ASK;
	return state;
}

int ae_community_on(int state)
{
	return state == AE_COMMUNITY_YES;
}

int ae_community_should_ask(struct ae_community_context const *context)
{
	return context && context->state == AE_COMMUNITY_ASK && context->pc_menus && context->renderer &&
		!context->headless;
}

void ae_community_answer(int use, int list_row_on, struct ae_community_writes *writes)
{
	writes->page_version = AE_COMMUNITY_PAGE_VERSION;
	writes->write_community_enabled = use != 0;
	writes->services = use ? "yes" : "no";
	writes->list_hosted_games = use && list_row_on;
	writes->report_joined_games = use != 0;
	writes->report_events = use != 0;
}

int ae_community_input_open(unsigned long opened_at, unsigned long now)
{
	return now - opened_at >= AE_COMMUNITY_INPUT_GUARD_MS;
}

int ae_first_profile_asks(int asked, int headless, int profile_count, int only_profile_is_default)
{
	if (asked || headless)
		return 0;
	return profile_count == 0 || (profile_count == 1 && only_profile_is_default);
}

int ae_profile_name_is_default(const char *name)
{
	char word[8];
	int length = 0, end;

	if (!name)
		return 0;
	while (*name == ' ')
		name++;
	end = 0;
	while (name[end])
		end++;
	while (end > 0 && name[end - 1] == ' ')
		end--;
	if (end != 6)
		return 0;
	for (length = 0; length < end; length++)
		word[length] = name[length];
	word[length] = 0;
	return same_word(word, "player");
}

int ae_community_files_entry_ok(double size, double total)
{
	/* (the comparisons are false for a number that is not one) */
	return size >= 0.0 && size <= AE_COMMUNITY_FILE_MAX && total >= 0.0 && total <= AE_COMMUNITY_FILES_TOTAL_MAX;
}

/* ---------- a report's text without the player's folder, name and peers' addresses */

static int redact_word(char c)
{
	return (c >= '0' && c <= '9') || (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') || c == '_';
}

static int redact_hex(char c)
{
	return (c >= '0' && c <= '9') || (c >= 'a' && c <= 'f') || (c >= 'A' && c <= 'F');
}

static int redact_digit(char c)
{
	return c >= '0' && c <= '9';
}

static long redact_length(char const *text)
{
	long length = 0;

	while (text[length])
		length++;
	return length;
}

/* whether pattern (length n) stands at text[at], a slash and a backslash the same */
static int redact_matches(char const *text, long size, long at, char const *pattern, long n)
{
	long index;

	if (at + n > size)
		return 0;
	for (index = 0; index < n; index++)
	{
		char a = text[at + index], b = pattern[index];

		if (a == b || ((a == '/' || a == '\\') && (b == '/' || b == '\\')))
			continue;
		return 0;
	}
	return 1;
}

/* the length of an IPv4 address at text[at] (0: none, or loopback / unspecified) */
static long redact_ipv4(char const *text, long size, long at, char before)
{
	long index = at;
	int part;
	int first = -1;

	if (redact_word(before) || before == '.')
		return 0;
	for (part = 0; part < 4; part++)
	{
		int value = 0, digits = 0;

		while (index < size && redact_digit(text[index]) && digits < 4)
		{
			value = value * 10 + (text[index] - '0');
			digits++;
			index++;
		}
		if (digits == 0 || digits > 3 || value > 255)
			return 0;
		if (part == 0)
			first = value;
		if (part < 3)
		{
			if (index >= size || text[index] != '.')
				return 0;
			index++;
		}
	}
	if (index < size && (redact_digit(text[index]) || (text[index] == '.' && index + 1 < size && redact_digit(text[index + 1]))))
		return 0;
	if (first == 127 || first == 0)
		return 0;
	return index - at;
}

/* the length of an IPv6 address at text[at] (0: none): hex digits and colons with a "::" or five colons and a digit */
static long redact_ipv6(char const *text, long size, long at, char before)
{
	long index = at;
	int colons = 0, doubled = 0, digit = 0;

	if (redact_word(before) || before == ':')
		return 0;
	while (index < size && (redact_hex(text[index]) || text[index] == ':'))
	{
		if (text[index] == ':')
		{
			colons++;
			if (index > at && text[index - 1] == ':')
				doubled = 1;
		}
		else if (redact_digit(text[index]))
			digit = 1;
		index++;
	}
	if (index < size && redact_word(text[index]))
		return 0;
	if (index - at < 4 || !digit || (!doubled && colons < 5))
		return 0;
	return index - at;
}

long ae_community_redact_report(char *text, long size, char const *home, char const *user)
{
	long home_length = home ? redact_length(home) : 0;
	long user_length = user ? redact_length(user) : 0;
	long read = 0, write = 0;
	/* (the text read last, as it was: what is written may differ from it) */
	char before = 0;

	if (!text || size <= 0)
		return 0;
	while (read < size)
	{
		long length = 0;
		char const *token = NULL;

		if (home_length >= 2 && redact_matches(text, size, read, home, home_length) &&
			(read + home_length >= size || !(redact_word(text[read + home_length]) || text[read + home_length] == '-' ||
				text[read + home_length] == '.')))
		{
			length = home_length;
			token = "~";
		}
		else if (user_length >= 3 && read + user_length <= size && !redact_word(before) &&
			(read + user_length == size || !redact_word(text[read + user_length])) &&
			redact_matches(text, size, read, user, user_length))
		{
			length = user_length;
			token = "*";
		}
		else if ((length = redact_ipv4(text, size, read, before)) > 0)
			token = "x.x.x.x";
		else if ((length = redact_ipv6(text, size, read, before)) > 0)
			token = "[ip]";
		if (token)
		{
			before = text[read + length - 1];
			memcpy(text + write, token, strlen(token));
			write += (long)strlen(token);
			read += length;
		}
		else
		{
			before = text[read];
			text[write++] = text[read++];
		}
	}
	text[write] = 0;
	return write;
}
