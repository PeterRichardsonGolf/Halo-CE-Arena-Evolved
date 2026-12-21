"""halo.exe's version information (port/windows/halo.rc): the strings Explorer's Details tab shows, and the two
placeholders tools/windows_build.py fills from tools/version.py's resource_version."""
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
RC = (ROOT / "port" / "windows" / "halo.rc").read_text(encoding="utf-8")
BUILD = (ROOT / "tools" / "windows_build.py").read_text(encoding="utf-8")


def test_version_strings():
    assert 'VALUE "CompanyName", "Arena Evolved"' in RC
    assert 'VALUE "FileDescription", "Halo CE: Arena Evolved"' in RC
    assert 'VALUE "ProductName", "Halo CE: Arena Evolved"' in RC
    assert 'VALUE "LegalCopyright", "Arena Evolved contributors. AGPL-3.0-or-later."' in RC
    assert 'VALUE "FileVersion", "@VERSION_TEXT@"' in RC and 'VALUE "ProductVersion", "@VERSION_TEXT@"' in RC
    assert "FILEVERSION @FILE_VERSION@" in RC and "PRODUCTVERSION @FILE_VERSION@" in RC
    assert "OpenCE" not in RC.split("1 VERSIONINFO", 1)[1]


def test_placeholders_are_filled_from_version():
    assert "resource_version()" in BUILD
    assert '.replace("@FILE_VERSION@", numbers).replace("@VERSION_TEXT@", text_version)' in BUILD
    assert "@BUILD_NUMBER@" not in RC


def test_build_substitutes_every_placeholder():
    """the resource script the build feeds llvm-rc (windows_build.windows_resources, the ninja rule's input) has no @..@
    left, and a FILEVERSION of four comma-separated numbers"""
    import re
    import sys
    sys.path.insert(0, str(ROOT))
    from tools import windows_build
    import os
    here = os.getcwd()
    os.chdir(ROOT)
    try:
        path = windows_build.windows_resources()
        text = path.read_text(encoding="utf-8")
    finally:
        os.chdir(here)
    assert "@" not in re.sub(r'"[^"\n]*"', "", text), "a placeholder is left"
    assert not re.search(r"@[A-Z_]+@", text)
    for line in ("FILEVERSION", "PRODUCTVERSION"):
        found = re.search(r"^\s*" + line + r"\s+(\S+)$", text, re.M)
        assert found and re.fullmatch(r"\d+,\d+,\d+,\d+", found.group(1)), (line, found and found.group(1))


def test_ninja_rule_takes_the_substituted_script():
    """the rc rule's input is windows_resources(), never port/windows/halo.rc itself"""
    assert 'inputs=windows_resources()' in BUILD and 'inputs=PORT_DIR / "halo.rc"' not in BUILD


def test_rc_rule_carries_the_include_dir():
    """halo.rc is compiled from build/windows: its icon and manifest are found through /I port/windows"""
    assert '/no-preprocess /I {PORT_DIR} /FO $out $in' in BUILD
