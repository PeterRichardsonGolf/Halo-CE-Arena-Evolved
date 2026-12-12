/* host_mcc_hash.c's fingerprints moved to a file packed in the place of
another (host_mcc_hash_file_replaced, for host_packed_maps.c): the key of
an entry made of the map's and a resource's parts takes the new file's part,
the rest as it was, and is saved; an entry without the file is left alone
(tools/test_host_mcc_hash.py) */
#include "../../port/android/host/host_mcc_hash.c"

int main(int argc, char **argv)
{
	char map[1024], resource[1024], before[KEY_SIZE], key[KEY_SIZE], other[KEY_SIZE], expected[KEY_SIZE];
	struct known entries[2], found;
	FILE *file;

	if (argc < 2)
		return 2;
	snprintf(map, sizeof(map), "%s/mercury_falling.map", argv[1]);
	snprintf(resource, sizeof(resource), "%s/bitmaps.map", argv[1]);
	file = fopen(map, "wb");
	fputs("the map before", file);
	fclose(file);
	file = fopen(resource, "wb");
	fputs("a resource", file);
	fclose(file);
	key[0] = other[0] = 0;
	if (!key_append(key, sizeof(key), map) || !key_append(key, sizeof(key), resource) ||
		!key_append(other, sizeof(other), resource) || !host_mcc_hash_key_part(map, before, sizeof(before)))
		return 3;
	memset(entries, 0, sizeof(entries));
	snprintf(entries[0].key, sizeof(entries[0].key), "%s", key);
	entries[0].digest[0] = 0xAB;
	snprintf(entries[1].key, sizeof(entries[1].key), "%s", other);
	entries[1].digest[0] = 0xCD;
	known_store(argv[1], entries, 2);

	/* (the packed file in its place: another file, another size) */
	{
		char packed[1100];

		snprintf(packed, sizeof(packed), "%s.packed", map);
		file = fopen(packed, "wb");
		fputs("the map packed, longer", file);
		fclose(file);
		if (rename(packed, map))
			return 4;
	}
	host_mcc_hash_file_replaced(argv[1], before, map);

	expected[0] = 0;
	key_append(expected, sizeof(expected), map);
	key_append(expected, sizeof(expected), resource);
	if (!known_find(argv[1], expected, &found) || found.digest[0] != 0xAB) {
		printf("FAIL: the entry did not take the packed file's key\n");
		return 1;
	}
	if (known_find(argv[1], key, &found)) {
		printf("FAIL: the entry kept the old key\n");
		return 1;
	}
	if (!known_find(argv[1], other, &found) || found.digest[0] != 0xCD) {
		printf("FAIL: an entry without the file changed\n");
		return 1;
	}
	/* (saved: read again from the card) */
	known_read = 0;
	known_count = 0;
	free(known);
	known = NULL;
	if (!known_find(argv[1], expected, &found) || found.digest[0] != 0xAB) {
		printf("FAIL: the moved key was not saved\n");
		return 1;
	}
	printf("all passed\n");
	return 0;
}
