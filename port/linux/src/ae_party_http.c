/*
AE_PARTY_HTTP.C

See ae_party_http.h.
*/

#include <stdlib.h>
#include <string.h>

#include "ae_party_http.h"

enum { MAXIMUM_ANSWER = 65536 };

#if defined(HALO_WEB)

int ae_party_http_post(const char *url, const char *json, int *status, char **body, unsigned long *size)
{
	(void)url;
	(void)json;
	*status = 0;
	*body = NULL;
	*size = 0;
	return 0;
}

#elif defined(HALO_ANDROID)

/* the app's host (port/android/host/host_https.c) */
/* (as master_list.c's and port/android/guest/runtime/guest_host.h's) */
struct host_https_sizes
{
	int headers_size;
	int body_capacity;
	int error_size;
	int status;
	int body_size;
};
int host_https_post(const char *url, const char *json, char *body, char *error, struct host_https_sizes *sizes);

int ae_party_http_post(const char *url, const char *json, int *status, char **body, unsigned long *size)
{
	char error[256];
	struct host_https_sizes sizes;

	memset(&sizes, 0, sizeof(sizes));
	sizes.body_capacity = MAXIMUM_ANSWER;
	sizes.error_size = (int)sizeof(error);
	*status = 0;
	*body = malloc(MAXIMUM_ANSWER + 1);
	*size = 0;
	if (!*body || !host_https_post(url, json, *body, error, &sizes))
	{
		*status = sizes.status;
		free(*body);
		*body = NULL;
		return 0;
	}
	*status = sizes.status;
	(*body)[sizes.body_size] = 0;
	*size = (unsigned long)sizes.body_size;
	return 1;
}

#else

#include "update.h"

/* the longest a party request may take, answer included (as the daily challenge's requests) */
#define PARTY_DEADLINE_MILLISECONDS 15000

int ae_party_http_post(const char *url, const char *json, int *status, char **body, unsigned long *size)
{
	struct update_response response;
	char error[256];
	int sent;

	*status = 0;
	*body = NULL;
	*size = 0;
	/* (a whole request, answer included, within PARTY_DEADLINE_MILLISECONDS: a party service that stalls or trickles
	cannot keep the shared TLS lock, which the server browser, map downloads and the updater wait on) */
	update_https_deadline(PARTY_DEADLINE_MILLISECONDS);
	sent = update_https_request("POST", url, "Content-Type: application/json\r\n", json, (unsigned long)strlen(json), MAXIMUM_ANSWER,
		&response, error, sizeof(error));
	update_https_deadline(0);
	if (!sent)
		return 0;
	*status = response.status;
	*body = response.body;
	*size = response.body_size;
	return 1;
}

#endif
