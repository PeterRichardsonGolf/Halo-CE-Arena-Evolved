/*
COMPRESSION_BENCHMARK_LZ4.C

LZ4 (port/third_party/lz4), its fast and its high-compression halves as one
unit, for the overlay's compression benchmark (compression_benchmark.c).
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

#include "../../third_party/lz4/lz4.c"
#include "../../third_party/lz4/lz4hc.c"
