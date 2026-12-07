/* the build machine's zlib in the port's place, for tools/test_packed_maps.py:
the test deflates its own Xbox maps, which the port's zlib (inflate only)
cannot */
#include <zlib.h>
