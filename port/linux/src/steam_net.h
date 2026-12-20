/*
STEAM_NET.H

What the Steam client sends and reads, below its messages: an HTTPS GET on
every native build (the desktop's update_https_request, the Android,
Switch and PS5 hosts' host_https_get), and protocol buffers, written and
read field by field (steam_cm.c's messages are Steam's, as SteamKit and
DepotDownloader document them).

The browser build has neither Steam's connection servers nor its content
servers (Steam refuses other sites' pages): steam_net_available says so.
*/

#ifndef STEAM_NET_H
#define STEAM_NET_H

#include <stddef.h>
#include <stdint.h>

/* whether this build can reach Steam at all */
int steam_net_available(void);

/* memory zeroed in a way the compiler keeps (a password, a refresh token, a
channel's keys, before their memory goes back to the heap) */
void steam_wipe(void *memory, size_t size);

/* a GET of an https:// url, at most maximum bytes of its body (malloc'd,
NUL terminated past its size: the caller frees it); 1 with the status,
else 0 and why in error */
int steam_https_get(char const *url, unsigned long maximum, unsigned char **body, unsigned long *size, int *status,
	char *error, int error_size);

/* ---------- plain TCP and HTTP (the content servers: Steam's own client
reads depots over HTTP, as LAN caches rely on; the chunks are encrypted and
checked against their SHA-1s, the manifests encrypted where it matters) */

/* a TCP connection to host:port within milliseconds: its socket, blocking,
or -1 */
int steam_tcp_connect(char const *host, int port, unsigned long milliseconds);
/* whether the socket can be read (or written, writing) within milliseconds:
1, 0 at the time, -1 on an error */
int steam_socket_wait(int socket, unsigned long milliseconds, int writing);

/* a kept-alive HTTP connection (one thread's) */
struct steam_http
{
	int socket;
	char host[128];
};

void steam_http_init(struct steam_http *http);
void steam_http_close(struct steam_http *http);
/* a GET of http://host/path on the connection (made, or made again, as
needed), at most maximum bytes of body (malloc'd, NUL terminated past
its size): 1 with the status, else 0 and why in error */
int steam_http_get(struct steam_http *http, char const *host, char const *path, unsigned long maximum,
	unsigned char **body, unsigned long *size, int *status, char *error, int error_size);


#endif
