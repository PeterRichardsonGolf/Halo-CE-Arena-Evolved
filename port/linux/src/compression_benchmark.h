/*
COMPRESSION_BENCHMARK.H

The overlay's compression benchmark (compression_benchmark.c): bloodgulch's
map read from the card and unpacked, then packed and unpacked again with LZ4
and zstd, to tell which would load a map faster from this machine's card.
*/

#ifndef __COMPRESSION_BENCHMARK_H
#define __COMPRESSION_BENCHMARK_H

#include <stddef.h>

/* the overlay's command for it (overlay_menu.c) */
#define COMPRESSION_BENCHMARK_COMMAND "compression_benchmark"

/* Starts it on a thread of its own: 1, or 0 with why in `error` (one runs
already, or no thread). */
int compression_benchmark_start(
	char *error,
	size_t error_size);

/* A line on how it goes, for the overlay, while it runs and for a minute
after it ends (the results, or why it stopped): 1 with it in `text`, else 0. */
int compression_benchmark_status(
	char *text,
	size_t size);

#endif
