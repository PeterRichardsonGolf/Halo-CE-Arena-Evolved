/*
POSIX_TLS.C

A TLS 1.2 or 1.3 client with Mbed TLS (port/third_party/mbedtls), over bytes
the caller carries (posix.h): the Steam client's connection (steam_cm.c),
whose sockets are the game's own. As posix_dtls.c it needs neither sockets
nor files, so every native build has it, the consoles' too.

The server's certificate must name the host and chain to one of
tls_roots.h's authorities; nothing is sent before that is checked.

Several threads may each have a connection (steam_downloads.c's); one
connection is one thread's at a time.

Built with the host's ABI, as the other posix_*.c.
*/

#include "posix.h"
#include "tls_roots.h"

#include "mbedtls/error.h"
#include "mbedtls/psa_util.h"
#include "mbedtls/ssl.h"
#include "mbedtls/x509_crt.h"
#include "psa/crypto.h"

#include <pthread.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

enum
{
	MAXIMUM_CONNECTIONS = 16,
};

/* a clock before this (2026-12-29) is one never set, as a console's that
has not reached its maker: no certificate's dates can be told by it */
#define CLOCK_FLOOR 1798502400LL

struct byte_queue
{
	unsigned char *bytes;
	size_t start, end, capacity;
};

struct connection
{
	mbedtls_ssl_context ssl;
	int ready;
	int failed;
	struct byte_queue input;
	struct byte_queue output;
};

static pthread_mutex_t lock = PTHREAD_MUTEX_INITIALIZER;
static struct connection *connections[MAXIMUM_CONNECTIONS];
static struct
{
	int tried;
	int ready;
	mbedtls_x509_crt roots;
	mbedtls_ssl_config config;
} tls;

static int queue_push(struct byte_queue *queue, const void *data, size_t size)
{
	if (queue->start == queue->end)
		queue->start = queue->end = 0;
	if (size > queue->capacity - queue->end && queue->start)
	{
		memmove(queue->bytes, queue->bytes + queue->start, queue->end - queue->start);
		queue->end -= queue->start;
		queue->start = 0;
	}
	if (size > queue->capacity - queue->end)
	{
		size_t capacity = queue->capacity ? queue->capacity : 16384;
		unsigned char *bytes;

		while (capacity - queue->end < size)
			capacity *= 2;
		bytes = realloc(queue->bytes, capacity);
		if (!bytes)
			return 0;
		queue->bytes = bytes;
		queue->capacity = capacity;
	}
	memcpy(queue->bytes + queue->end, data, size);
	queue->end += size;
	return 1;
}

static size_t queue_pop(struct byte_queue *queue, void *buffer, size_t size)
{
	size_t count = queue->end - queue->start;

	if (count > size)
		count = size;
	if (count)
		memcpy(buffer, queue->bytes + queue->start, count);
	queue->start += count;
	return count;
}

/* ---------- Mbed TLS's callbacks */

static int bio_send(void *context, const unsigned char *data, size_t size)
{
	struct connection *connection = context;

	return queue_push(&connection->output, data, size) ? (int)size : MBEDTLS_ERR_SSL_ALLOC_FAILED;
}

static int bio_receive(void *context, unsigned char *buffer, size_t size)
{
	struct connection *connection = context;
	size_t count = queue_pop(&connection->input, buffer, size);

	return count ? (int)count : MBEDTLS_ERR_SSL_WANT_READ;
}

/* (a clock never set makes every certificate one of the future: only that
is let pass, and only then; the chain and the name are checked always) */
static int verify_dates(void *context, mbedtls_x509_crt *certificate, int depth, uint32_t *flags)
{
	(void)context;
	(void)certificate;
	(void)depth;
	if ((long long)time(NULL) < CLOCK_FLOOR)
		*flags &= ~(uint32_t)MBEDTLS_X509_BADCERT_FUTURE;
	return 0;
}

/* (lock held) */
static int tls_ready(void)
{
	if (tls.tried)
		return tls.ready;
	tls.tried = 1;
	mbedtls_x509_crt_init(&tls.roots);
	mbedtls_ssl_config_init(&tls.config);
	if (psa_crypto_init() != PSA_SUCCESS ||
		mbedtls_x509_crt_parse(&tls.roots, (const unsigned char *)tls_roots, sizeof(tls_roots)) != 0 ||
		mbedtls_ssl_config_defaults(&tls.config, MBEDTLS_SSL_IS_CLIENT, MBEDTLS_SSL_TRANSPORT_STREAM,
		MBEDTLS_SSL_PRESET_DEFAULT) != 0)
	{
		return 0;
	}
	mbedtls_ssl_conf_authmode(&tls.config, MBEDTLS_SSL_VERIFY_REQUIRED);
	mbedtls_ssl_conf_ca_chain(&tls.config, &tls.roots, NULL);
	mbedtls_ssl_conf_verify(&tls.config, verify_dates, NULL);
	mbedtls_ssl_conf_rng(&tls.config, mbedtls_psa_get_random, MBEDTLS_PSA_RANDOM_STATE);
	tls.ready = 1;
	return 1;
}

/* ---------- connections */

static void connection_free(struct connection *connection)
{
	mbedtls_ssl_free(&connection->ssl);
	/* (ciphertext alone: nothing to wipe) */
	free(connection->input.bytes);
	free(connection->output.bytes);
	free(connection);
}

int posix_tls_open(const char *host)
{
	struct connection *connection = calloc(1, sizeof(*connection));
	int handle = -1;

	if (!connection)
		return -1;
	mbedtls_ssl_init(&connection->ssl);
	pthread_mutex_lock(&lock);
	if (tls_ready() && mbedtls_ssl_setup(&connection->ssl, &tls.config) == 0 &&
		mbedtls_ssl_set_hostname(&connection->ssl, host) == 0)
	{
		for (handle = 0; handle < MAXIMUM_CONNECTIONS && connections[handle]; handle++)
			;
		if (handle == MAXIMUM_CONNECTIONS)
			handle = -1;
	}
	if (handle >= 0)
	{
		mbedtls_ssl_set_bio(&connection->ssl, connection, bio_send, bio_receive, NULL);
		connections[handle] = connection;
	}
	pthread_mutex_unlock(&lock);
	if (handle < 0)
		connection_free(connection);
	return handle;
}

static struct connection *connection_of(int handle)
{
	struct connection *connection;

	if (handle < 0 || handle >= MAXIMUM_CONNECTIONS)
		return NULL;
	pthread_mutex_lock(&lock);
	connection = connections[handle];
	pthread_mutex_unlock(&lock);
	return connection;
}

void posix_tls_close(int handle)
{
	struct connection *connection = connection_of(handle);

	if (!connection)
		return;
	pthread_mutex_lock(&lock);
	connections[handle] = NULL;
	pthread_mutex_unlock(&lock);
	connection_free(connection);
}

int posix_tls_input(int handle, const void *data, int size)
{
	struct connection *connection = connection_of(handle);

	return connection && size >= 0 && queue_push(&connection->input, data, (size_t)size);
}

int posix_tls_output(int handle, void *buffer, int size)
{
	struct connection *connection = connection_of(handle);

	return connection && size > 0 ? (int)queue_pop(&connection->output, buffer, (size_t)size) : 0;
}

int posix_tls_handshake(int handle, char *error, int error_size)
{
	struct connection *connection = connection_of(handle);
	int result;

	if (!connection || connection->failed)
		return -1;
	if (connection->ready)
		return 1;
	result = mbedtls_ssl_handshake(&connection->ssl);
	if (result == 0)
	{
		connection->ready = 1;
		return 1;
	}
	if (result == MBEDTLS_ERR_SSL_WANT_READ || result == MBEDTLS_ERR_SSL_WANT_WRITE)
		return 0;
	connection->failed = 1;
	if (error && error_size > 0)
	{
		uint32_t flags = mbedtls_ssl_get_verify_result(&connection->ssl);

		if (flags && flags != (uint32_t)-1)
		{
			char reason[160];

			if (mbedtls_x509_crt_verify_info(reason, sizeof(reason), "", flags) < 0)
				reason[0] = 0;
			reason[strcspn(reason, "\n")] = 0;
			snprintf(error, (size_t)error_size, "its certificate was refused (%s)", reason);
		}
		else
			snprintf(error, (size_t)error_size, "the TLS handshake failed (-0x%04X)", (unsigned)-result);
	}
	return -1;
}

int posix_tls_receive(int handle, void *buffer, int size)
{
	struct connection *connection = connection_of(handle);
	int result;

	if (!connection || !connection->ready || connection->failed || size <= 0)
		return -1;
	/* (a TLS 1.3 server's session tickets come between its data) */
	do
		result = mbedtls_ssl_read(&connection->ssl, buffer, (size_t)size);
	while (result == MBEDTLS_ERR_SSL_RECEIVED_NEW_SESSION_TICKET);
	if (result > 0)
		return result;
	if (result == MBEDTLS_ERR_SSL_WANT_READ || result == MBEDTLS_ERR_SSL_WANT_WRITE)
		return 0;
	connection->failed = 1;
	return -1;
}

int posix_tls_send(int handle, const void *data, int size)
{
	struct connection *connection = connection_of(handle);
	const unsigned char *at = data;

	if (!connection || !connection->ready || connection->failed)
		return 0;
	while (size > 0)
	{
		/* (a record's worth at a time) */
		int written = mbedtls_ssl_write(&connection->ssl, at, (size_t)size);

		if (written <= 0)
		{
			connection->failed = 1;
			return 0;
		}
		at += written;
		size -= written;
	}
	return 1;
}
