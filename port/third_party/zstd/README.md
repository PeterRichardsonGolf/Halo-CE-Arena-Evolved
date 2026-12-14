# Zstandard

Zstandard 1.5.7's library, unchanged (BSD licence, LICENSE), from
https://github.com/facebook/zstd/releases/download/v1.5.7/zstd-1.5.7.tar.gz
(SHA-256 eb33e51f49a15e023950cd7825ca74a4a2b43db8354825ac24fc1b7ee09e6fa3):
`lib/common`, `lib/decompress`, and `lib/compress` but for the multithreaded
compressor's `zstdmt_compress.c` (its header stays, as `zstd_compress.c`
includes it).

- The decompression half, built as one unit the way upstream's
  `build/single_file_libs/zstddeclib-in.c` combines it, without its
  assembly: the game's Steam client uses it for the "VSZa" chunks of Steam's
  depots (port/linux/src/steam_unpack.c).
- Both halves, single-threaded, as one unit the way
  `build/single_file_libs/zstd-in.c` combines them
  (port/linux/src/compression_benchmark_zstd.c), for the overlay's
  compression benchmark (port/linux/src/compression_benchmark.c).
