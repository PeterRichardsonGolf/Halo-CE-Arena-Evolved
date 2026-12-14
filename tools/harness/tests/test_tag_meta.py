"""A Tag Injector profile's identity: made for a profile of an earlier build without touching it, kept, copied."""
import re
import sys
from pathlib import Path

import pytest

sys.path.insert(0, str(Path(__file__).resolve().parents[2]))
from harness import CHECK_FAILED, build, mutated, read, run

CONTROLS = {'id-remade': ('\tmade = !meta_read(meta, folder_path);', '\tmade = 1; meta_read(meta, folder_path);', 'migrate'),
            'no-revision': ('\t\tmeta->revision++;', '', 'revision'),
            'written-unchanged': ('\tif (changed || content_changed)', '\tif (1)', 'revision'),
            'imported-owned': ('!strcmp(meta->origin, "local"))\n\t{', '1)\n\t{', 'imported'),
            'authors-lost': ('\tfor (author = 0; author < original->author_count; author++)\n\t\tmeta_author_add(meta, original->authors[author]);',
                             '', 'copy'),
            'not-moved': ('\tmeta->moved = !made && strcmp(meta->folder, folder);', '\tmeta->moved = 0;', 'split'),
            'escape-lost': ("\t\telse if (character == '\"' || character == '\\\\')", "\t\telse if (0)", 'migrate')}


def generated(fault=None):
    toml = read('port/third_party/tomlc17/tomlc17.c')
    code = read('port/linux/src/port_tag_meta.c')
    # (its own headers are the world's; the standard ones stay)
    code = re.sub(r'^#include "(?!port_tag_meta\.h).*$', '', code, flags=re.M)
    if fault:
        before, after, _ = CONTROLS[fault]
        code = mutated(code, before, after)
    return (('tomlc17.inc', toml), ('tomlc17.h', read('port/third_party/tomlc17/tomlc17.h')),
            ('port_tag_meta.h', read('port/linux/src/port_tag_meta.h')), ('under_test.inc', code))


CASES = ['migrate', 'owner', 'imported', 'revision', 'copy', 'split', 'unreadable']


@pytest.mark.parametrize('case', CASES)
def test_case(case):
    status, output = run(build('tag_meta', generated(), ('-std=gnu11', '-Wno-error')), case)
    assert status == 0, output


@pytest.mark.parametrize('fault', sorted(CONTROLS))
def test_negative_control(fault):
    status, output = run(build('tag_meta', generated(fault), ('-std=gnu11', '-Wno-error')), CONTROLS[fault][2])
    assert status == CHECK_FAILED and 'check failed:' in output, output


def test_profile_toml_never_written_by_scan():
    """the scan reads profile.toml and writes the meta alone"""
    store = read('port/linux/src/port_tag_profiles.c')
    sync = store.split('static void profile_meta_sync(struct tag_profile *profile, const char *root)\n{', 1)[1]
    sync = sync.split('\n}\n', 1)[0]
    assert 'profile_write' not in sync and 'file_write' not in sync
    scan = store.split('long port_tag_profiles_scan(void)\n{', 1)[1].split('\n}\n', 1)[0]
    assert 'profile_write' not in scan
    assert '#define TAG_PROFILES_FORMAT 2' in store
