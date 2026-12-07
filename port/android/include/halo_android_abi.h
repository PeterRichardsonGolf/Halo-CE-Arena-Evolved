/*
HALO_ANDROID_ABI.H

The contract between the two halves of the Android port (see
port/android/README.md), and of the Linux builds made the same way (the
64-bit ARM and x86 ones, port/linux/host):

- the guest: the game, the platform layer shared with the Linux port and a
  small C runtime, compiled as ILP32 code of the processor (32-bit pointers:
  arm64_32 on AArch64, x32 on x86-64) and linked into a static image that
  runs in the low 4 GB of the process;
- the host: an ordinary 64-bit Android library (libmain.so), or Linux
  executable, that loads the image, owns the process (SDL3, OpenGL, the C
  library) and serves the guest's requests.

The guest calls the host through import stubs that jump through a table of
64-bit function pointers the host fills in at load time. Only types whose
layout and register treatment agree between the two ABIs cross this
boundary: 32-bit integers, 64-bit integers, floats, and pointers (which
arm64_32 and x32 pass zero-extended; the host passes the guest its
arguments as 64-bit values, port/android/host/host_thread.c). Structures shared here are made of
fixed-width members only.

This header is included by both halves.
*/

#ifndef __HALO_ANDROID_ABI_H
#define __HALO_ANDROID_ABI_H

#include <stdint.h>

/* the guest image is linked to run here (tools/guest_arch.py's image_base,
which must agree). The host reserves the range before it places the window
or the guest's own pools take any of it.

AArch64: below the range Halo Custom Edition maps' tag data is linked to
(below), with room to spare for the largest image (the Vulkan one, 40 MB,
ending by 0x3e820000): at 0x40000000, where it was linked before, it covered
that range, and Custom Edition maps could not run. Not above it: at
0x42000000 the image reached 0x43a00000, where a Switch's loader module
sits, and the Switch's host cannot move the image. Where the Java runtime
already holds it, the Android host loads the image somewhere free instead
and moves its pointers (halo_guest.relocs, made by
tools/guest_relocations.py), and tells the guest how far
(halo_guest_boot.image_shift). The Switch's host loads it here always.

x86-64 (x32): below 2 GB, where the 32-bit sign-extended addresses of x32's
static code can reach it, and clear of Custom Edition's tag data; the window
above it is reached through registers. Its hosts load it here always. */
#if defined(__x86_64__)
#define HALO_GUEST_IMAGE_BASE 0x70000000u
#elif defined(HALO_SWITCH_CONSOLE)
#define HALO_GUEST_IMAGE_BASE 0x3c000000u
#else
/* Android (Arena Evolved): just above the Xbox window, where ART keeps its heaps low in the address space and
fills it upwards: the image, .bss included, is about 190 MB, which does not fit below Custom Edition's tag data */
#define HALO_GUEST_IMAGE_BASE 0x88000000u
#endif
/* the most the image may take from there (the loader refuses a larger one:
host_image_validate); on AArch64 it ends at 0x40400000, below Custom
Edition's tag data (the Vulkan image, 73 MB with its three command streams
and upstream's MCC map support, ends by 0x40000000; at 0x3c000000 with
0x04400000 it no longer fitted) */
#if defined(__x86_64__) || defined(HALO_SWITCH_CONSOLE)
#define HALO_GUEST_IMAGE_RESERVE 0x05400000u
#else
/* the room the host reserves for the image there (port/android/host/host_memory.c): 224 MB holds the image with
about 34 MB to grow and ends at 0x96000000, below where ART put its JIT cache on an Nvidia Shield TV (Android 11,
0x9726a000; a room past that stops the app at start-up). The build checks that the image fits
(tools/android_image_fits.py). */
#define HALO_GUEST_IMAGE_RESERVE 0x0e000000u
#endif

/* Custom Edition's tag cache (port/linux/game/cache_file_formats.h's
	CUSTOM_EDITION_TAG_CACHE_ADDRESS and _BYTES), which the guest reserves at
	start-up when game.custom_edition is on (port/linux/src/xbox_memory.c):
	the Android host places neither the window nor a moved image across it */
#define HALO_GUEST_CUSTOM_EDITION_BASE 0x40440000u
#define HALO_GUEST_CUSTOM_EDITION_END 0x41b40000u

/* the Xbox contiguous memory window (port/linux/src/platform.h). The game
data is linked to the addresses of the window, so the host looks for free
space below 4 GB at start-up, prefers HALO_GUEST_WINDOW_BASE, hands the
guest the address it found (halo_guest_boot.contiguous_base), and the port
moves the data with it.

AArch64 (Android, the Switch): the window is as large as the host can find
room for: HALO_GUEST_WINDOW_MAXIMUM, else half that, down to
HALO_GUEST_WINDOW_SIZE, the 128 MB of a development kit, which the game data
is linked into and which is the least the game runs in. The guest is told
which (halo_guest_boot.contiguous_size), and gives what is above the Xbox's
own layout to the texture cache (halo_port_capacity.h).

x86-64: the desktop builds' 512 MB, to 0xA0000000, always (platform.h's
PLATFORM_CONTIGUOUS_SIZE, which must agree: tools/test_guest_layout.py). */
#define HALO_GUEST_WINDOW_BASE 0x80000000u
#if defined(__x86_64__)
#define HALO_GUEST_WINDOW_SIZE 0x20000000u
#else
#define HALO_GUEST_WINDOW_SIZE 0x08000000u
#endif
#if defined(__x86_64__) || defined(HALO_SWITCH_CONSOLE)
#define HALO_GUEST_WINDOW_MAXIMUM 0x20000000u
#else
/* (Android, Arena Evolved: the window is the 128 MB the image's base above it leaves, HALO_GUEST_IMAGE_BASE) */
#define HALO_GUEST_WINDOW_MAXIMUM 0x08000000u
#endif
/* the window starts on a whole number of these, or of its own size where
that is larger, so the game's arithmetic on physical addresses (an offset,
or an address masked with ~base) still works wherever it lands */
#define HALO_GUEST_WINDOW_ALIGNMENT 0x10000000u
#if HALO_GUEST_IMAGE_BASE < HALO_GUEST_WINDOW_BASE + HALO_GUEST_WINDOW_MAXIMUM && \
	HALO_GUEST_IMAGE_BASE + HALO_GUEST_IMAGE_RESERVE > HALO_GUEST_WINDOW_BASE
#error the guest image range overlaps the Xbox window
#endif
#if HALO_GUEST_IMAGE_BASE < HALO_GUEST_CUSTOM_EDITION_END && \
	HALO_GUEST_IMAGE_BASE + HALO_GUEST_IMAGE_RESERVE > HALO_GUEST_CUSTOM_EDITION_BASE
#error the guest image range overlaps the Custom Edition tag cache
#endif

/* Where the Switch port puts the window when the console refuses the one
 * above. Not an ABI value - the Android port has no reason to care - and
 * deliberately a fixed address rather than the first free gap.
 *
 * The first free gap moves between runs: it is whatever the kernel reports
 * free at the moment, which depends on the launcher's own footprint, on
 * anything ASLR'd below 4 GB, and on how much of the low pool the port has
 * already taken for its stacks and pools. Across runs on this console it
 * produced 0x20000000, 0x30000000, 0x32a00000, 0x60000000 and 0x62a00000
 * for the same binary.
 *
 * That matters more than tidiness. The port's behaviour is layout-sensitive
 * - the same build reached 20 seconds and drew a frame in one run and died
 * at 4 seconds in the next - and a window that moves is one more thing that
 * moves. Fixing it takes one variable out of a failure that cannot
 * currently be reproduced on demand, and makes a good run and a bad run
 * directly comparable.
 *
 * Still checked before use, and still falls back to the gap search if the
 * kernel will not map it: a fixed address that cannot be honoured is worse
 * than a moving one that can. */
#define HALO_SWITCH_WINDOW_FALLBACK 0x20000000u

#define HALO_GUEST_MAGIC 0x4f4c4148u /* 'HALO' */
/* 3: the system call interface of halo_guest_syscall.h (_llseek);
4: with it, the boot structure's image_shift and contiguous_size */
#define HALO_GUEST_ABI_VERSION 4

/* at the image's start (HALO_GUEST_IMAGE_BASE, unless the host moved it) */
struct halo_guest_header
{
	uint32_t magic;
	uint32_t abi_version;
	uint32_t image_end;          /* end of .bss */
	uint32_t import_table;       /* uint64_t[import_count], filled by the host */
	uint32_t import_names;       /* import_count NUL-terminated names */
	uint32_t import_count;       /* address of a uint32_t holding the count */
	uint32_t start;              /* void __guest_start(struct halo_guest_boot *) */
	uint32_t thread_start;       /* void __guest_thread_start(uint32_t thread) */
	uint32_t thread_attach;      /* uint32_t __guest_thread_attach(void) */
	uint32_t thread_detach;      /* void __guest_thread_detach(void) */
	uint32_t init_array_start;   /* void (*)(void) entries, 4 bytes each */
	uint32_t init_array_end;
};

/* the host's description of the process, handed to __guest_start */
struct halo_guest_boot
{
	uint32_t argc;
	uint32_t argv;               /* char ** in guest memory */
	uint32_t environment;        /* char ** in guest memory, NULL-terminated */
	uint32_t page_size;
	uint32_t contiguous_base;     /* where the host put the Xbox window */
	uint32_t image_shift;         /* where the host put the image, less HALO_GUEST_IMAGE_BASE */
	uint32_t contiguous_size;     /* how large a window it found room for */
};

#endif
