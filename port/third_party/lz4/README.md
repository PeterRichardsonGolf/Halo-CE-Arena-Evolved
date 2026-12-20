# LZ4

LZ4 1.10.0's library (`lib/lz4.c`, `lz4.h`, `lz4hc.c`, `lz4hc.h`; BSD
2-clause licence, LICENSE), unchanged, from
https://github.com/lz4/lz4/releases/download/v1.10.0/lz4-1.10.0.tar.gz
(SHA-256 537512904744b35e232912055ccf8ec66d768639ff3abe5788d90d792ec5f48b).

Built as one unit (port/linux/src/compression_benchmark_lz4.c) for the
overlay's compression benchmark (port/linux/src/compression_benchmark.c),
which measures it against zstd on a map. Nothing else uses it.
