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
