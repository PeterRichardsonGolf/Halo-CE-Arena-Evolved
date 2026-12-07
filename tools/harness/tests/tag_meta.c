/* port_tag_meta.c's world: a profile's folder on disk, its profile.toml as a
build before the meta wrote it, and what the scan found of its tags. */
#include <stdarg.h>
#include <sys/stat.h>
#include <unistd.h>
#include "harness.h"
#include "tomlc17.inc"
typedef unsigned long posix_ulong;
static int writes, logs;
static unsigned random_counter;
static void platform_log(const char *format, ...) { (void)format; logs++; }
static void posix_random_bytes(void *buffer, posix_ulong size)
{
    unsigned char *bytes = buffer;
    posix_ulong index;

    for (index = 0; index < size; index++)
        bytes[index] = (unsigned char)(random_counter++ * 37 + 11);
}
static char *config_file_read(const char *path, size_t *size)
{
    FILE *file = fopen(path, "rb");
    char *text;
    long length;

    if (!file)
        return NULL;
    fseek(file, 0, SEEK_END);
    length = ftell(file);
    fseek(file, 0, SEEK_SET);
    text = malloc((size_t)length + 1);
    if (fread(text, 1, (size_t)length, file) != (size_t)length) { fclose(file); free(text); return NULL; }
    fclose(file);
    text[length] = 0;
    *size = (size_t)length;
    return text;
}
static int port_tag_profiles_file_write(const char *path, const void *bytes, unsigned long size)
{
    FILE *file = fopen(path, "wb");

    if (!file)
        return 0;
    writes++;
    fwrite(bytes, 1, size, file);
    return fclose(file) == 0;
}
#include "under_test.inc"

static char root[256];
static const char profile_text[] =
    "# the Tag Injector's profile (Settings > Gameplay > Tag Injector)\n"
    "name = \"MCC Content\"\nformat = 2\n\n[[tags]]\nmap = \"tsce_multiplayerv1\"\ngroup = \"weap\"\n"
    "tag = \"cmt\\\\weapons\\\\evolved\\\\dmr\\\\dmr\"\nfile = \"dmr.weap.tagref\"\nenabled = true\n";

static void folder_make(const char *name, char *path, size_t size)
{
    char file[512];
    FILE *out;

    snprintf(path, size, "%s/%s", root, name);
    mkdir(path, 0755);
    snprintf(file, sizeof(file), "%s/profile.toml", path);
    out = fopen(file, "wb");
    fwrite(profile_text, 1, sizeof(profile_text) - 1, out);
    fclose(out);
}

static int profile_untouched(const char *path)
{
    char file[512];
    size_t size = 0;
    char *text;
    int same;

    snprintf(file, sizeof(file), "%s/profile.toml", path);
    text = config_file_read(file, &size);
    same = text && size == sizeof(profile_text) - 1 && !memcmp(text, profile_text, size);
    free(text);
    return same;
}

static struct port_tag_meta_seen seen[3] = {
    { 'weap', "cmt\\weapons\\evolved\\dmr\\dmr", "tsce_multiplayerv1", 0, 111, 4000, 1700000000 },
    { 'actv', "a \"quoted\" \\ path", "crashsite", 0, 222, 9000, 1700000001 },
    { 'weap', "weapons\\pistol\\pistol", "stock", 1, 333, 0, 0 },
};

int main(int argc, char **argv)
{
    struct port_tag_meta meta, other;
    char path[512], other_path[512];

    CHECK(argc == 2, "case");
    char const *case_name = argv[1];
    snprintf(root, sizeof(root), "/tmp/tag-meta-XXXXXX");
    CHECK(mkdtemp(root), "temporary folder");
    memset(&meta, 0, sizeof(meta));
    memset(&other, 0, sizeof(other));
    folder_make("MCC Content", path, sizeof(path));
    CASE("migrate") {
        CHECK(port_tag_meta_sync(&meta, path, "MCC Content", seen, 3, "", NULL), "sync");
        CHECK(writes == 1 && strlen(meta.id) == 32 && meta.revision == 1 && !strcmp(meta.origin, "local") &&
            !meta.owner[0] && meta.tag_count == 3, "made: %d %s %ld", writes, meta.id, meta.revision);
        CHECK(!strcmp(meta.tags[0].source, "unknown") && !strcmp(meta.tags[2].source, "stock"), "sources");
        CHECK(profile_untouched(path), "profile.toml changed");
        /* (scanned again, unchanged: nothing written, the same identity) */
        strcpy(other.id, meta.id);
        CHECK(port_tag_meta_sync(&meta, path, "MCC Content", seen, 3, "", NULL), "sync again");
        CHECK(writes == 1 && !strcmp(meta.id, other.id) && meta.revision == 1, "rewritten: %d", writes);
        CHECK(!strcmp(meta.tags[1].name, "a \"quoted\" \\ path"), "name read back: %s", meta.tags[1].name);
        CHECK(profile_untouched(path), "profile.toml changed");
        return 0;
    }
    CASE("owner") {
        port_tag_meta_sync(&meta, path, "MCC Content", seen, 3, "", NULL);
        CHECK(port_tag_meta_owner_fill(&meta, path, "ABCD-EFGH") && !strcmp(meta.owner, "ABCD-EFGH") &&
            meta.author_count == 1, "owner filled");
        CHECK(!port_tag_meta_owner_fill(&meta, path, "ZZZZ-ZZZZ") && !strcmp(meta.owner, "ABCD-EFGH"), "owner taken over");
        port_tag_meta_sync(&meta, path, "MCC Content", seen, 3, "ZZZZ-ZZZZ", NULL);
        CHECK(!strcmp(meta.owner, "ABCD-EFGH") && meta.author_count == 1, "owner kept: %s", meta.owner);
        /* (a profile made after the account is known: its owner at once) */
        folder_make("New", other_path, sizeof(other_path));
        port_tag_meta_sync(&other, other_path, "New", seen, 1, "ABCD-EFGH", NULL);
        CHECK(!strcmp(other.owner, "ABCD-EFGH"), "new profile's owner");
        return 0;
    }
    CASE("imported") {
        port_tag_meta_sync(&meta, path, "MCC Content", seen, 3, "ABCD-EFGH", "37b27addf8049f28");
        CHECK(!strcmp(meta.origin, "imported") && !strcmp(meta.share, "37b27addf8049f28") && !meta.owner[0],
            "an imported share's: %s %s", meta.origin, meta.owner);
        CHECK(!port_tag_meta_owner_fill(&meta, path, "ABCD-EFGH") && !meta.owner[0], "the host's made this one's");
        return 0;
    }
    CASE("revision") {
        struct port_tag_meta_seen changed[3];

        port_tag_meta_sync(&meta, path, "MCC Content", seen, 3, "", NULL);
        strcpy(meta.tags[0].data, "0123456789abcdef0123456789abcdef");
        port_tag_meta_write(&meta, path);
        memcpy(changed, seen, sizeof(changed));
        changed[1].settings = 999;
        port_tag_meta_sync(&meta, path, "MCC Content", changed, 3, "", NULL);
        CHECK(meta.revision == 2 && meta.tags[0].data[0], "settings: %ld", meta.revision);
        changed[0].file_time++;
        port_tag_meta_sync(&meta, path, "MCC Content", changed, 3, "", NULL);
        CHECK(meta.revision == 3 && !meta.tags[0].data[0], "bundle written again: %ld", meta.revision);
        port_tag_meta_sync(&meta, path, "MCC Content", changed, 2, "", NULL);
        CHECK(meta.revision == 4 && meta.tag_count == 2, "a tag taken out: %ld", meta.revision);
        writes = 0;
        port_tag_meta_sync(&meta, path, "MCC Content", changed, 2, "", NULL);
        CHECK(meta.revision == 4 && writes == 0, "nothing changed, written");
        CHECK(profile_untouched(path), "profile.toml changed");
        return 0;
    }
    CASE("copy") {
        port_tag_meta_sync(&meta, path, "MCC Content", seen, 3, "ABCD-EFGH", NULL);
        meta.revision = 7;
        folder_make("MCC Content 2", other_path, sizeof(other_path));
        port_tag_meta_sync(&other, other_path, "MCC Content 2", seen, 3, "WXYZ-WXYZ", NULL);
        CHECK(port_tag_meta_copied(&other, other_path, &meta, "WXYZ-WXYZ"), "copied");
        CHECK(strcmp(other.id, meta.id) && !strcmp(other.origin, "copy") && !strcmp(other.copied_from, meta.id) &&
            other.copied_revision == 7 && !strcmp(other.owner, "WXYZ-WXYZ"), "the copy's");
        CHECK(other.author_count == 2 && !strcmp(other.authors[0], "ABCD-EFGH") &&
            !strcmp(other.authors[1], "WXYZ-WXYZ"), "authors: %d", other.author_count);
        /* (a copy of a copy: everyone whose it was) */
        port_tag_meta_copied(&meta, path, &other, "QRST-QRST");
        CHECK(meta.author_count == 3 && !strcmp(meta.authors[2], "QRST-QRST"), "authors kept");
        return 0;
    }
    CASE("split") {
        /* (a folder an earlier build copied whole, its meta with it) */
        char command[1200];

        port_tag_meta_sync(&meta, path, "MCC Content", seen, 3, "", NULL);
        folder_make("MCC Content 2", other_path, sizeof(other_path));
        snprintf(command, sizeof(command), "cp '%s/profile.meta.toml' '%s/'", path, other_path);
        CHECK(system(command) == 0, "copy");
        port_tag_meta_sync(&other, other_path, "MCC Content 2", seen, 3, "", NULL);
        CHECK(other.moved && !strcmp(other.id, meta.id) && !strcmp(other.folder, "MCC Content 2"), "moved");
        port_tag_meta_sync(&meta, path, "MCC Content", seen, 3, "", NULL);
        CHECK(!meta.moved, "the original moved");
        CHECK(port_tag_meta_split(&other, other_path) && strcmp(other.id, meta.id) &&
            !strcmp(other.copied_from, meta.id) && !strcmp(other.origin, "copy"), "split");
        port_tag_meta_sync(&other, other_path, "MCC Content 2", seen, 3, "", NULL);
        CHECK(!other.moved && strcmp(other.id, meta.id), "split kept");
        return 0;
    }
    CASE("unreadable") {
        char file[512];
        FILE *out;

        snprintf(file, sizeof(file), "%s/profile.meta.toml", path);
        out = fopen(file, "wb");
        fputs("this is not = = toml", out);
        fclose(out);
        CHECK(port_tag_meta_sync(&meta, path, "MCC Content", seen, 3, "", NULL), "sync");
        CHECK(strlen(meta.id) == 32 && meta.revision == 1 && meta.tag_count == 3, "made again");
        CHECK(profile_untouched(path), "profile.toml changed");
        return 0;
    }
    CHECK(0, "no case %s", case_name);
    return 1;
}
