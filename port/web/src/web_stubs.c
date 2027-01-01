/*
WEB_STUBS.C

What the platform layer links against that a browser does not have:
internet play's router (UPnP, port/linux/src/posix_upnp.c), which stays off
in the web build (port/web/src/web_main.c).
*/

#include <string.h>

#include "posix.h"

int posix_upnp_forward_udp(unsigned short port, unsigned short preferred_port, posix_ulong *external_address,
	unsigned short *external_port, char *error, int error_size)
{
	(void)port;
	(void)preferred_port;
	(void)external_address;
	(void)external_port;
	if (error && error_size > 0)
	{
		strncpy(error, "a browser cannot reach the router", (size_t)error_size - 1);
		error[error_size - 1] = '\0';
	}
	return 0;
}

void posix_upnp_stop_forwarding_udp(unsigned short external_port)
{
	(void)external_port;
}

int posix_upnp_forward_tcp(unsigned short port, unsigned short preferred_port, posix_ulong *external_address,
	unsigned short *external_port, char *error, int error_size)
{
	return posix_upnp_forward_udp(port, preferred_port, external_address, external_port, error, error_size);
}

void posix_upnp_stop_forwarding_tcp(unsigned short external_port)
{
	(void)external_port;
}

void posix_upnp_cancel(void)
{
}

/* ---------- the Steam client's TLS (posix_tls.c): Steam refuses other
sites' pages, so steam_cm.c never opens a connection here */

int posix_tls_open(const char *host)
{
	(void)host;
	return -1;
}

void posix_tls_close(int handle)
{
	(void)handle;
}

int posix_tls_input(int handle, const void *data, int size)
{
	(void)handle; (void)data; (void)size;
	return 0;
}

int posix_tls_output(int handle, void *buffer, int size)
{
	(void)handle; (void)buffer; (void)size;
	return 0;
}

int posix_tls_handshake(int handle, char *error, int error_size)
{
	(void)handle; (void)error; (void)error_size;
	return -1;
}

int posix_tls_receive(int handle, void *buffer, int size)
{
	(void)handle; (void)buffer; (void)size;
	return -1;
}

int posix_tls_send(int handle, const void *data, int size)
{
	(void)handle; (void)data; (void)size;
	return 0;
}

/* ---------- MSVC (scenario.c): a compiler barrier, an intrinsic clang knows
only on x86 and ARM */

void _ReadWriteBarrier(void)
{
	__atomic_signal_fence(__ATOMIC_SEQ_CST);
}
