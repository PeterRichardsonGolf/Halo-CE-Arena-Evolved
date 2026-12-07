"""the announcer packs' README lists every key the code knows, and no personal pack"""
import hashlib
import re
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
sys.path.insert(0, str(ROOT / "tools"))

import ae_announcer_readme  # noqa: E402


def test_readme_matches_the_code_tables():
    assert ae_announcer_readme.README.read_text(encoding="utf-8") == ae_announcer_readme.render()


def test_every_table_key_is_listed_and_nothing_personal():
    text = ae_announcer_readme.README.read_text(encoding="utf-8")
    spoken, events = ae_announcer_readme.keys()
    assert len(spoken) > 20 and len(events) > 20
    for name in spoken + events:
        assert "  %s.wav\n" % name in text, name
    assert "my_pack" in text
    # (the words a public README must not hold are kept as SHA-256 digests, so this file does not hold them either)
    hidden = {"fb340d2ec89daaadbfc73d9a78bc4b579f418af162bf43dce516099a40ff6a96", "deec15b5f059d8a7fcbf65870463ed4ce213b9e18caef5cd467322080edb3748", "f2b81d3218a9d643b55f0b1d4e68783ed3484a28633e34cd36ff3ece2334f59b"}
    for word in re.findall(r"[a-z0-9_]+", text.lower()):
        assert hashlib.sha256(word.encode()).hexdigest() not in hidden, word
