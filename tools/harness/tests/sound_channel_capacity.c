/* The real platform macros and sound preferences select the intended pools. */
#include "harness.h"
/* Arena Evolved's tag blocks hold their pointers as XPTR fields (the 64-bit
builds keep the Xbox's 32-bit layout: source/cseries/xbox_address.h); this
32-bit harness takes that file's 32-bit form, plain pointers */
#define XPTR(type) type *
#include "under_test.inc"
int main(void)
{
    short *v = default_sound_preferences.virtual_channel_counts;
    short *a = default_sound_preferences.actual_channel_counts;
    int n = (int)(sizeof default_sound_preferences.actual_channel_counts / sizeof(short));
    printf("{\"virtual\":[%d,%d,%d,%d],\"actual\":[%d,%d,%d,%d],\"all_virtual\":[",
        v[0], v[1], v[2], v[3], a[0], a[1], a[2], a[3]);
    for (int i = 0; i < n; i++)
        printf("%s%d", i ? "," : "", v[i]);
    printf("],\"all_actual\":[");
    for (int i = 0; i < n; i++)
        printf("%s%d", i ? "," : "", a[i]);
    printf("]}\n");
    return 0;
}
