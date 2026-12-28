"""Share v2: a client reads the host's manifest and asks only for the tags it has not got."""
import re
import sys
from pathlib import Path

import pytest

sys.path.insert(0, str(Path(__file__).resolve().parents[2]))
from harness import CHECK_FAILED, build, mutated, read, run
from test_aim_assist import message_ids

CONTROLS = {'fingerprints-ignored': ('\t\t\t\t!strcmp(digits, tag->fingerprint))\n\t\t\t\tcontinue;', '\t\t\t\t0)\n\t\t\t\tcontinue;', 'ask'),
            'unended-taken': ('\treturn ended && strlen(manifest->id) == MANIFEST_ID_DIGITS;',
                              '\treturn strlen(manifest->id) == MANIFEST_ID_DIGITS;', 'bad'),
            'parts-anywhere': ('client.complete || message.offset != client.received ||', 'client.complete ||', 'bad'),
            'asked-every-frame': ('if (client.asked && system_milliseconds() - client.asked_at < DELTA_ASK_AGAIN_MILLISECONDS)',
                                  'if (0)', 'ask'),
            'host-rebuilds': ('if (delta_job.thread && delta_job.machine_index == machine_index &&', 'if (0 &&', 'host-asked-once'),
            'kept-offer-forgotten': ('if (host.deltas[machine_index].made && !host.asks[machine_index].waiting && host.length &&', 'if (0 &&',
                                     'host-kept-offer'),
            'tag-share-always-on': ('return config_boolean("network.tag_share") != 0;', 'return 1;', 'off'),
            'other-share-taken': ('if (!client.total || csmemcmp(client.share_hash, share_hash, sizeof(client.share_hash)))',
                                  'if (!client.total)', 'none-of-it')}


def generated(fault=None):
    code = re.sub(r'^#include .*$', '', read('port/linux/game/tag_share2.c'), flags=re.M)
    # (its prototypes are the world's)
    code = re.sub(r'^(long|int|char const \*|void|boolean|unsigned long) (port_tag_profiles_|network_distributed_|'
                  r'tag_multiplayer_archive_hash|system_milliseconds|config_boolean)[^;]*;\n(\t[^\n]*;\n)?', '', code, flags=re.M)
    if fault:
        before, after, _ = CONTROLS[fault]
        code = mutated(code, before, after)
    header = read('port/linux/game/tag_share2.h')
    enum = re.search(r'enum\s*\{.*?_tag_share2_have\s*\};', header, re.S).group(0)
    prototypes = re.findall(r'^(?:void|boolean|short) tag_share2_[^;]*;', header, re.M)
    return (('under_test.inc', enum + '\n' + '\n'.join(prototypes) + '\n' + code), ('message_ids.inc', message_ids()))


@pytest.mark.parametrize('case', ['parse', 'ask', 'none-of-it', 'bad', 'host-asked-once', 'off'])
def test_case(case):
    status, output = run(build('tag_share2', generated(), ('-Wno-error',)), case)
    assert status == 0, output


@pytest.mark.parametrize('fault', sorted(CONTROLS))
def test_negative_control(fault):
    status, output = run(build('tag_share2', generated(fault), ('-Wno-error',)), CONTROLS[fault][2])
    assert status == CHECK_FAILED and 'check failed:' in output, output


def test_repeat_gets_kept_offer():
    status, output = run(build('tag_share2', generated(), ('-Wno-error',)), 'host-kept-offer')
    assert status == 0, output


def test_message_ids():
    header = read('port/linux/game/network_distributed.h')
    assert '_distributed_message_tag_manifest = 170,' in header
    assert '_distributed_message_tag_delta_request = 171,' in header
    assert '_distributed_message_tag_delta_offer = 172,' in header
