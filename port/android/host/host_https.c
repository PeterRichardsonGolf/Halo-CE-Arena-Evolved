/*
HOST_HTTPS.C

The host's half of the guest's update_request (guest/runtime/guest_https.c):
posix_update.c's, with Mbed TLS and the system's certificate authorities, in
the Android app, the Linux desktop's host and the PS5's. The Switch has its
own (port/switch/host/host_https.c), over the console's TLS.

And the server browser's requests to the master servers (host_https_get,
port/android/guest/runtime/guest_host.h; port/linux/src/master_list.c), with
posix_update.c's update_https_request: the guest has no TLS of its own, and
its memory is the host's to read and write.
*/

#include "host.h"
#include "update.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

int host_https_request(int post, const char *url, const char *headers, const char *body, char *response,
	int response_size)
{
	char error[256] = "";
	int status = update_request(post ? "POST" : "GET", url, headers, body, response, response_size, error,
		sizeof(error));

	/* (why, in the answer's room: guest_https.c moves it to its caller's) */
	if (!status && response && response_size > 0)
	{
		strncpy(response, error, (size_t)response_size - 1);
		response[response_size - 1] = 0;
	}
	return status;
}

int host_https_get(const char *url, char *headers, char *body, char *error, struct host_https_sizes *sizes)
{
	struct update_response response;
	char range[64];

	/* (numbers, as the guest's pointers are not the host's) */
	snprintf(range, sizeof(range), "Range: bytes=%d-%d\r\n", sizes->range_first,
		sizes->range_first + sizes->range_length - 1);
	sizes->status = 0;
	sizes->body_size = 0;
	if (!update_https_request("GET", url, sizes->range_length > 0 ? range : NULL, NULL, 0, (unsigned long)sizes->body_capacity, &response, error,
		sizes->error_size))
	{
		return 0;
	}
	sizes->status = response.status;
	snprintf(headers, (size_t)sizes->headers_size, "%s", response.headers);
	if (response.body_size > (unsigned long)sizes->body_capacity)
		response.body_size = (unsigned long)sizes->body_capacity;
	memcpy(body, response.body, response.body_size);
	sizes->body_size = (int)response.body_size;
	free(response.body);
	return 1;
}

/* a POST of a JSON body (port/linux/src/ae_party_http.c, the online party): the buffers' sizes and the answer's status
and size in the same structure as host_https_get's, its headers' size unused */
int host_https_post(const char *url, const char *json, char *body, char *error, struct host_https_sizes *sizes)
{
	struct update_response response;

	sizes->status = 0;
	sizes->body_size = 0;
	if (!update_https_request("POST", url, "Content-Type: application/json\r\n", json, (unsigned long)strlen(json),
		(unsigned long)sizes->body_capacity, &response, error, sizes->error_size))
		return 0;
	sizes->status = response.status;
	if (response.body_size > (unsigned long)sizes->body_capacity)
		response.body_size = (unsigned long)sizes->body_capacity;
	memcpy(body, response.body, response.body_size);
	sizes->body_size = (int)response.body_size;
	free(response.body);
	return 1;
}
