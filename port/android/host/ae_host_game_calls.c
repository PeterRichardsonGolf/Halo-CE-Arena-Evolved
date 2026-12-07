/*
AE_HOST_GAME_CALLS.C

The calls of the game's own code that units built into the Android host make, and the host has no game for: the host is
libmain.so, the game runs as the guest image beside it.

platform_log: Workshop authors (workshop_authors.c) log through it; here it goes to the host's log.

update_request: update.h's request with the answer in the caller's buffer (the Workshop authors', host_https.c's), over
update_https_request: Mbed TLS with the certificate and host name checks, the status, or 0 and why in error.

community_net_enabled / community_net_address: whether the community services are on and their server. The consent and the
address are the game's settings (config.toml and the in-game consent), which the host does not read and has no import
for, so the host answers no: the Steam client's SERVER LISTS (ae_steam_downloads_api.inc) is the desktop's screen, which
the Android guest has no call to, and asks nothing here whatever the player has chosen in the game.
*/

#include "host.h"
#include "update.h"

#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

void platform_log(const char *format, ...);
int community_net_enabled(void);
int community_net_address(char *server, int size);

void platform_log(const char *format, ...)
{
	char line[512];
	va_list arguments;

	va_start(arguments, format);
	vsnprintf(line, sizeof(line), format, arguments);
	va_end(arguments);
	host_log(HOST_LOG_INFO, line);
}

int update_request(const char *method, const char *url, const char *headers, const char *body, char *response,
	int response_size, char *error, int error_size)
{
	struct update_response answer;
	unsigned long copied;

	if (!response || response_size <= 0)
	{
		if (error && error_size > 0)
			snprintf(error, (size_t)error_size, "no room for the answer");
		return 0;
	}
	response[0] = 0;
	if (!update_https_request(method, url, headers, body, body ? (unsigned long)strlen(body) : 0,
		(unsigned long)response_size - 1, &answer, error, error_size))
		return 0;
	copied = answer.body_size < (unsigned long)response_size - 1 ? answer.body_size : (unsigned long)response_size - 1;
	if (answer.body)
		memcpy(response, answer.body, copied);
	response[copied] = 0;
	free(answer.body);
	return answer.status;
}

int community_net_enabled(void)
{
	return 0;
}

int community_net_address(char *server, int size)
{
	if (server && size > 0)
		server[0] = 0;
	return 0;
}
