/*
COMPRESSION_BENCHMARK_ZSTD.C

Zstandard (port/third_party/zstd), its compressor and decompressor as one
unit the way upstream's build/single_file_libs/zstd-in.c combines them,
single-threaded, for the overlay's compression benchmark
(compression_benchmark.c), and the decompressor of the game's Steam client
(steam_unpack.c)
*/

/* (the prefix header's, for the game's sources: they would take this for
an x86 build's) */
/* (a Windows build's are its own: its headers want them, setjmp.h's _JBLEN) */
#ifndef _WIN32
#undef _X86_
#undef _M_IX86
#endif
#undef __inline
#undef _inline
#undef __forceinline
#undef __NO_INLINE__

#define DEBUGLEVEL 0
#define MEM_MODULE
#undef XXH_NAMESPACE
#define XXH_NAMESPACE ZSTD_
#undef XXH_PRIVATE_API
#define XXH_PRIVATE_API
#undef XXH_INLINE_ALL
#define XXH_INLINE_ALL
#define ZSTD_LEGACY_SUPPORT 0
#define ZSTD_STRIP_ERROR_STRINGS
#define ZSTD_TRACE 0
#define ZSTD_DISABLE_ASM 1
#define ZSTD_DEPS_NEED_MALLOC
/* (no SIMD headers: the guests have none of the compilers' own) */
#define ZSTD_NO_INTRINSICS
#include "../../third_party/zstd/lib/common/zstd_deps.h"
#include "../../third_party/zstd/lib/common/debug.c"
#include "../../third_party/zstd/lib/common/entropy_common.c"
#include "../../third_party/zstd/lib/common/error_private.c"
#include "../../third_party/zstd/lib/common/fse_decompress.c"
#include "../../third_party/zstd/lib/common/zstd_common.c"
#include "../../third_party/zstd/lib/compress/fse_compress.c"
#include "../../third_party/zstd/lib/compress/hist.c"
#include "../../third_party/zstd/lib/compress/huf_compress.c"
#include "../../third_party/zstd/lib/compress/zstd_compress_literals.c"
#include "../../third_party/zstd/lib/compress/zstd_compress_sequences.c"
#include "../../third_party/zstd/lib/compress/zstd_compress_superblock.c"
#include "../../third_party/zstd/lib/compress/zstd_preSplit.c"
#include "../../third_party/zstd/lib/compress/zstd_compress.c"
#include "../../third_party/zstd/lib/compress/zstd_double_fast.c"
#include "../../third_party/zstd/lib/compress/zstd_fast.c"
#include "../../third_party/zstd/lib/compress/zstd_lazy.c"
#include "../../third_party/zstd/lib/compress/zstd_ldm.c"
#include "../../third_party/zstd/lib/compress/zstd_opt.c"
#include "../../third_party/zstd/lib/decompress/huf_decompress.c"
#include "../../third_party/zstd/lib/decompress/zstd_ddict.c"
#include "../../third_party/zstd/lib/decompress/zstd_decompress.c"
#include "../../third_party/zstd/lib/decompress/zstd_decompress_block.c"

/* the whole-buffer check the benchmark makes of what it unpacked (xxhash's,
private to this unit) */
unsigned long long compression_benchmark_hash(void const *data, size_t size)
{
	return XXH64(data, size, 0);
}
