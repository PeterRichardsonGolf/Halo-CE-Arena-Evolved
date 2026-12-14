"""The committed cache lock: header PRESENT 1 and in step with tools/weapon_cache/cache.lock (release-kit check)."""
import json
import sys
import unittest
from pathlib import Path

HERE = Path(__file__).resolve().parent
sys.path.insert(0, str(HERE / "weapon_cache"))
import check_release_lock  # noqa: E402
import lock_header  # noqa: E402

HEADER = HERE.parent / "port" / "linux" / "game" / "ae_weapon_cache_lock.h"


class CacheLock(unittest.TestCase):
    def test_header_is_present_and_matches_the_lock(self):
        text = HEADER.read_text()
        self.assertIn("#define AE_WEAPON_CACHE_LOCK_PRESENT 1", text)
        lock = json.loads((HERE / "weapon_cache" / "cache.lock").read_text())
        self.assertEqual(text, lock_header.render(lock))
        self.assertEqual(len(bytes.fromhex(lock["cache_sha256"])), 32)

    def test_a_missing_or_wrong_cache_is_refused(self):
        import tempfile
        with tempfile.TemporaryDirectory() as folder:
            wrong = Path(folder) / "x.aecache"
            wrong.write_bytes(b"not a cache" * 20)
            self.assertIsNotNone(check_release_lock.check(wrong))
class CacheSchemaTest(unittest.TestCase):
    def test_the_locked_cache_is_made_for_this_trees_tag_schema(self):
        """the game refuses a cache made for another tag schema and plays with stock weapons only (1.0.0-rc11 shipped
        one: the merge changed the schema, the cache was not re-stamped). The lock names the schema the cache was made
        for; this tree's ae_cache_check says the build's"""
        import os
        import re
        import subprocess
        lock = json.loads((HERE / "weapon_cache" / "cache.lock").read_text())
        self.assertIn("schema_hash", lock)
        candidates = [os.environ.get("AE_CACHE_CHECK", "")] + [str(HERE.parent / "build" / d / "ae_cache_check")
                                                                 for d in ("linux64", "linux")]
        checker = next((c for c in candidates if c and os.path.isfile(c)), None)
        if not checker:
            self.skipTest("no ae_cache_check built (ninja linux or linux64)")
        out = subprocess.run([checker, "--schema-hash"], capture_output=True, text=True).stdout
        match = re.search(r"\b([0-9a-fA-F]{16})\b", out)
        self.assertIsNotNone(match, f"ae_cache_check --schema-hash printed no hash: {out[:200]!r}")
        self.assertEqual(match.group(1).lower(), lock["schema_hash"].lower())


if __name__ == "__main__":
    unittest.main()
