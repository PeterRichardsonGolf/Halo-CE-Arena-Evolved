/*
HOST_ZSTD.C

Zstandard (port/third_party/zstd), its compressor and decompressor as one
unit the way upstream's build/single_file_libs/zstd-in.c combines them,
single-threaded, in every host: the Steam client's chunks (steam_unpack.c)
and the maps packed on the storage (packed_map.c, host_packed_maps.c).
*/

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
/* (the same build in every host and the tests: no compiler's SIMD headers) */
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

/* the seek table's checksums (packed_map.c): xxhash's, private to this unit */
unsigned long long packed_map_xxh64(const void *data, size_t size)
{
	return XXH64(data, size, 0);
}
