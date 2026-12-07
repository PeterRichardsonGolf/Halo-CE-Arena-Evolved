/*
AE_STEAM_LISTS_RULES.C

ae_steam_lists_rules.h.
*/

#include "ae_steam_lists_rules.h"

#include <string.h>

/* a field's text into to: printable ASCII, other bytes '?', cut to the size */
static void field_copy(char *to, size_t size, char const *from)
{
	size_t i;

	for (i = 0; from[i] && i + 1 < size; i++)
		to[i] = (unsigned char)from[i] >= 32 && (unsigned char)from[i] < 127 ? from[i] : '?';
	to[i] = 0;
}

/* whether the host name's tail of length bytes is name (letters of either case) */
static int tail_is(char const *tail, char const *name, size_t length)
{
	size_t i;

	for (i = 0; i < length; i++)
	{
		char c = tail[i];

		if (c >= 'A' && c <= 'Z')
			c = (char)(c - 'A' + 'a');
		if (c != name[i])
			return 0;
	}
	return 1;
}

/* plain decimal digits, at most 19 of them (fits 64 bits): 1 and the value, or 0 */
static int number(char const *text, uint64_t *value)
{
	size_t length = strlen(text), index;
	uint64_t result = 0;

	if (!length || length > 19)
		return 0;
	for (index = 0; index < length; index++)
	{
		if (text[index] < '0' || text[index] > '9')
			return 0;
		result = result * 10 + (uint64_t)(text[index] - '0');
	}
	*value = result;
	return 1;
}

int ae_steam_lists_preview_ok(char const *url)
{
	static char const prefix[] = "https://";
	static char const *const hosts[] = { "steamusercontent.com", "steamstatic.com", "akamaihd.net", "steamcommunity.com",
		"steampowered.com" };
	size_t length, host_start, host_end, index;

	if (!url)
		return 0;
	length = strlen(url);
	if (length >= AE_STEAM_LIST_URL_SIZE || length <= sizeof(prefix) - 1 || strncmp(url, prefix, sizeof(prefix) - 1))
		return 0;
	for (index = sizeof(prefix) - 1; index < length; index++)
		if ((unsigned char)url[index] <= 32 || (unsigned char)url[index] >= 127 || url[index] == '\\')
			return 0;
	host_start = sizeof(prefix) - 1;
	for (host_end = host_start; host_end < length && url[host_end] != '/' && url[host_end] != '?' && url[host_end] != '#';
		host_end++)
	{
		char c = url[host_end];

		if (!((c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') || (c >= '0' && c <= '9') || c == '.' || c == '-'))
			return 0;
	}
	if (host_end == host_start)
		return 0;
	for (index = 0; index < sizeof(hosts) / sizeof(hosts[0]); index++)
	{
		size_t host_length = strlen(hosts[index]), name_length = host_end - host_start;

		if (name_length < host_length)
			continue;
		if (!tail_is(url + host_end - host_length, hosts[index], host_length))
			continue;
		if (name_length == host_length || url[host_end - host_length - 1] == '.')
			return 1;
	}
	return 0;
}

int ae_steam_lists_parse(char *text, struct ae_steam_list *lists, int list_max, struct ae_steam_list_item *items,
	int item_max, int *item_count)
{
	static char const header[] = "OPENCE-WORKSHOP-LISTS ";
	char *line, *next;
	int count = 0, taking = 0, i;
	size_t length = 0;

	*item_count = 0;
	while (length <= AE_STEAM_LISTS_ANSWER_MAX && text[length])
		length++;
	if (length > AE_STEAM_LISTS_ANSWER_MAX)
		return AE_STEAM_LISTS_TOO_LARGE;
	if (strncmp(text, header, sizeof(header) - 1))
		return AE_STEAM_LISTS_NOT_LISTS;
	for (line = text; line && *line; line = next)
	{
		char *fields[8];
		char *at;
		int n = 0;
		size_t line_length;

		next = strchr(line, '\n');
		if (next)
			*next++ = 0;
		line_length = strlen(line);
		if (line_length && line[line_length - 1] == '\r')
			line[--line_length] = 0;
		if (line_length > AE_STEAM_LISTS_LINE_MAX)
		{
			/* (a line too long is left out, and the items after it belong to no list taken) */
			if (line[0] == 'L')
				taking = 0;
			continue;
		}
		for (at = line; n < (int)(sizeof(fields) / sizeof(fields[0]));)
		{
			fields[n++] = at;
			at = strchr(at, '\t');
			if (!at)
				break;
			*at++ = 0;
		}
		if (!strcmp(fields[0], "L") && n >= 6)
		{
			struct ae_steam_list *list;

			taking = count < list_max;
			if (!taking)
				continue;
			list = &lists[count++];
			memset(list, 0, sizeof(*list));
			field_copy(list->id, sizeof(list->id), fields[1]);
			field_copy(list->server, sizeof(list->server), fields[2]);
			field_copy(list->name, sizeof(list->name), fields[3]);
			field_copy(list->description, sizeof(list->description), fields[4]);
			list->first = *item_count;
		}
		else if (!strcmp(fields[0], "I") && n >= 6 && taking && *item_count < item_max)
		{
			struct ae_steam_list_item *item = &items[*item_count];
			uint64_t id = 0, size = 0, updated = 0, subscriptions = 0;

			if (!number(fields[1], &id) || !id)
				continue;
			memset(item, 0, sizeof(*item));
			item->id = id;
			if (number(fields[2], &size) && size <= ((uint64_t)1 << 40))
				item->size = size;
			if (number(fields[3], &updated) && updated <= 0xffffffffu)
				item->updated = (uint32_t)updated;
			if (number(fields[4], &subscriptions) && subscriptions <= 0xffffffffu)
				item->subscriptions = (uint32_t)subscriptions;
			field_copy(item->title, sizeof(item->title), fields[5]);
			if (n >= 7 && ae_steam_lists_preview_ok(fields[6]))
				field_copy(item->preview_url, sizeof(item->preview_url), fields[6]);
			(*item_count)++;
			lists[count - 1].count++;
		}
	}
	/* (a list kept in full but for its items: it has what was kept) */
	for (i = 0; i < count; i++)
		if (lists[i].first + lists[i].count > *item_count)
			lists[i].count = *item_count - lists[i].first;
	return count;
}
