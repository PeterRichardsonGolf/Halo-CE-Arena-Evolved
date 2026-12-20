#include "harness.h"
/* ae_match_film.c's films_trim on a films folder with no film in it: nothing allocated for the names, sizes or picks,
and nothing given to the engine's free (which ends the game on NULL) */

#define AE_FILM_NAME 160
struct posix_file_information { unsigned long flags, size_low, size_high; };
static char film_folder[400] = "films";
static char film_name[AE_FILM_NAME];
static int null_frees, entries;
static void *posix_directory_open(char const *path) { return (void *)1; }
static int posix_directory_next(void *directory, char *name, int size)
{
	if (!entries)
		return 0;
	entries--;
	snprintf(name, (size_t)size, "film-%d.aefilm", entries);
	return 1;
}
static void posix_directory_close(void *directory) {}
static int posix_stat(char const *path, struct posix_file_information *information) { return 1; }
static long config_integer(char const *name) { return 100; }
static long ae_match_film_budget_mb(long value) { return value; }
static int ae_match_film_name_is_film(char const *name) { return 1; }
static int ae_match_film_pick_removals(long long const *sizes, int count, long long budget, int current, int *picked)
{
	return 0;
}
static void platform_log(char const *format, ...) {}
static int films_compare(void const *a, void const *b) { return strcmp(a, b); }
static void engine_free(void *pointer)
{
	if (!pointer)
		null_frees++;
	else
		free(pointer);
}
#define free engine_free
#include "under_test.inc"
#undef free

int main(int argc, char **argv)
{
	char const *case_name = argv[1];

	CASE("empty")
	{
		films_trim();
		CHECK(null_frees == 0, "%d frees of NULL with no film", null_frees);
		entries = 3;
		films_trim();
		CHECK(null_frees == 0, "%d frees of NULL with 3 films", null_frees);
		return 0;
	}
	fprintf(stderr, "unknown case %s\n", case_name);
	return 2;
}
