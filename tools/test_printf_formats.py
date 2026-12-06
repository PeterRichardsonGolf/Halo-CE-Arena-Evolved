"""The format strings of the printf-family calls in the C sources: every '%' starts a valid conversion.

The game's units build with -w, so the compiler's own format check is silent there. A '%' the C library cannot read
('50% with' reads as '% w') is undefined: the Windows C library ends the game on it. This test reads each call whose
format is a string literal and checks each conversion in it.
"""

import re
from pathlib import Path

import pytest

ROOT = Path(__file__).resolve().parent.parent
SOURCE_DIRS = ("port/linux", "source")
# the calls whose first string literal is a format
CALL = re.compile(r"\b(?:v?s?n?printf|fprintf|vfprintf|snwprintf|platform_log|error_printf|log_printf)\s*\(")
LITERALS = re.compile(r'[^;"]*?((?:"(?:[^"\\]|\\.)*"\s*)+)', re.S)
STRING = re.compile(r'"((?:[^"\\]|\\.)*)"')
# no 'n' conversion and no ' flag (the Windows C library refuses both); a space flag counts only before a width, so that
# prose such as '50% of' or '100% sure' does not read as '% o' or '% s'
CONVERSION = re.compile(r"%([-+ #0]*)(\*|\d+)?(\.(\*|\d+))?(hh|h|ll|l|z|j|t|L|I64|I32|I)?([diouxXeEfFgGaAcsp%])")


def bad_conversions(text):
    """the places in a format string where a '%' starts no valid conversion"""
    bad = []
    at = 0
    while True:
        at = text.find("%", at)
        if at < 0:
            return bad
        match = CONVERSION.match(text, at)
        if not match or (" " in match.group(1) and match.group(2) is None):
            bad.append(text[max(0, at - 20):at + 12])
            return bad
        at = match.end()


def format_strings(source):
    """(line, format) for each printf-family call in a C source whose format is a string literal"""
    for call in CALL.finditer(source):
        literals = LITERALS.match(source, call.end(), call.end() + 600)
        if not literals:
            continue
        yield source.count("\n", 0, call.start()) + 1, "".join(STRING.findall(literals.group(1)))


def test_a_bare_percent_sign_is_found():
    source = 'void f(char *b) { snprintf(b, 9, "50% with 3 players"); }'
    found = [bad_conversions(text) for _, text in format_strings(source)]
    assert len(found) == 1 and len(found[0]) == 1 and found[0][0].startswith("50% with")


@pytest.mark.parametrize("text", ["50% of the team", "100% sure", "20% need it", "count %n", "%'d each"])
def test_prose_after_a_percent_sign_is_found(text):
    assert bad_conversions(text)


def test_valid_conversions_pass():
    source = 'void f(char *b) { snprintf(b, 64, "%d%% %-5s %.2f %llu %zu %c %p % 4d", 1, "a", 1.0, 2ull, 3, 4, b, 5); }'
    assert [bad_conversions(text) for _, text in format_strings(source)] == [[]]


@pytest.mark.parametrize("folder", SOURCE_DIRS)
def test_every_format_string_reads(folder):
    problems = []
    for path in sorted((ROOT / folder).rglob("*.c")):
        source = path.read_text(errors="ignore")
        for line, text in format_strings(source):
            for place in bad_conversions(text):
                problems.append(f"{path.relative_to(ROOT)}:{line}: ...{place!r}")
    assert not problems, "a '%' that starts no conversion (write '%%'):\n" + "\n".join(problems)
