/* ae_restart_rules.c: ae_restart_rules.h. */

#include "ae_restart_rules.h"

wchar_t const *ae_restart_arguments(wchar_t const *command_line)
{
	wchar_t const *at = command_line;

	if (!at)
		return L"";
	while (*at == L' ' || *at == L'\t')
		at++;
	if (*at == L'"')
	{
		at++;
		while (*at && *at != L'"')
			at++;
		if (*at == L'"')
			at++;
	}
	else
	{
		while (*at && *at != L' ' && *at != L'\t')
			at++;
	}
	while (*at == L' ' || *at == L'\t')
		at++;
	return at;
}

int ae_restart_command_line(wchar_t const *exe, wchar_t const *current_command_line, wchar_t *out, int size)
{
	wchar_t const *arguments = ae_restart_arguments(current_command_line);
	int length = 0;

	if (out && size > 0)
		out[0] = 0;
	if (!exe || !out || size < 4)
		return 0;
	out[length++] = L'"';
	for (; *exe; exe++)
	{
		if (length >= size - 3)
			goto fail;
		out[length++] = *exe;
	}
	out[length++] = L'"';
	if (*arguments)
	{
		if (length >= size - 2)
			goto fail;
		out[length++] = L' ';
		for (; *arguments; arguments++)
		{
			if (length >= size - 1)
				goto fail;
			out[length++] = *arguments;
		}
	}
	out[length] = 0;
	return 1;
fail:
	out[0] = 0;
	return 0;
}
