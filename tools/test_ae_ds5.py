"""The DualSense's settings, files and documents agree (port/linux/src/ae_ds5.c; the rules are
port/linux/tests/ae_ds5_rules_test.c's, tools/test_ae_units.py):

- the udev rule the game prints is the line of port/assets/udev/70-ae-dualsense.rules, which the Linux downloads carry
  (tools/ci_build.py) and the README's "DualSense on Linux without Steam" tells how to install;
- (classic menus) the ARENA EVOLVED section's STICKS AND TRIGGERS page has ADAPTIVE TRIGGERS, TRIGGER STRENGTH and LIGHTBAR for input.adaptive_triggers,
  input.trigger_strength and input.lightbar, desktop only, whose values the C side reads, and their rows in
  port_config.c (on, normal, player colour by default) and port/linux/README.md."""
import re
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
sys.path.insert(0, str(ROOT / "tools"))
import port_settings  # noqa: E402

RULE_FILE = ROOT / "port/assets/udev/70-ae-dualsense.rules"
SETTINGS = {"input.adaptive_triggers": ("true", ["true", "false"]),
            "input.trigger_strength": ('"normal"', ["light", "normal", "strong"]),
            "input.lightbar": ('"player_color"', ["off", "player_color", "shield"])}


def _rule_line():
    lines = [line for line in RULE_FILE.read_text().splitlines() if line and not line.startswith("#")]
    assert len(lines) == 1
    return lines[0]


def test_the_printed_rule_is_the_file_s():
    source = (ROOT / "port/linux/src/ae_ds5.c").read_text()
    match = re.search(r'#define AE_DS5_UDEV_RULE \\\n\s*"((?:[^"\\]|\\.)*)"', source)
    assert match
    assert match.group(1).encode().decode("unicode_escape") == _rule_line()
    assert 'KERNELS=="*:054C:0CE6.*|*:054C:0DF2.*"' in _rule_line() and 'TAG+="uaccess"' in _rule_line()


def test_the_linux_downloads_carry_the_rule():
    build = (ROOT / "tools/ci_build.py").read_text()
    assert '"port/assets/udev/70-ae-dualsense.rules", dist / "70-ae-dualsense.rules"' in build
    # (the section moved from README.md to docs/features.md with 0.3.4's short README)
    features = (ROOT / "docs/features.md").read_text()
    section = features[features.index("## DualSense on Linux without Steam"):]
    section = section[:section.index("\n## ") if "\n## " in section else len(section)]
    assert "sudo cp 70-ae-dualsense.rules /etc/udev/rules.d/ && sudo udevadm control --reload" in section
    assert "(#dualsense-on-linux-without-steam)" in features


def test_the_gamepads_screen_rows():
    """classic menus: the DualSense's rows are the ARENA EVOLVED section's STICKS AND TRIGGERS page (profile menu,
    ARENA EVOLVED, CONTROLS), not Content Evolved's Gamepads screen"""
    spec = port_settings.SCREENS["ae_settings/controls/triggers"]
    rows = {row[1]: row for row in spec["rows"]}
    for key, (_, values) in SETTINGS.items():
        assert key in rows, key
        assert [value for _, value in rows[key][2]] == values, key
        assert rows[key][4] == "desktop", key
        assert key not in {row[1] for row in port_settings.SCREENS["gamepad_setup"]["rows"]}, key
    assert [row[0] for row in spec["rows"]][-3:] == ["ADAPTIVE TRIGGERS:", "TRIGGER STRENGTH:", "LIGHTBAR:"]
    # (the generated file is the generator's)
    name = "main_menu.settings_select.player_setup.player_profile_edit.ae_settings.controls.triggers.xml"
    assert (ROOT / "port/assets/menus/ce" / name).read_text() == "\n".join(port_settings.settings_files()[name])


def test_config_rows_and_their_documents():
    config = (ROOT / "port/linux/src/port_config.c").read_text()
    readme = (ROOT / "port/linux/README.md").read_text()
    for key, (default, _) in SETTINGS.items():
        assert re.search(r'\{ "' + re.escape(key) + r'", _config_\w+, "' + re.escape(default.replace('"', '\\"')) +
                         r'"', config), key
        assert any(line.startswith(f"| `{key}` |") for line in readme.splitlines()), key
    assert '{ "debug.ds5_log", _config_boolean, "false"' in config
    assert any(line.startswith("| `debug.ds5_log` |") for line in readme.splitlines())
    # (the values the C side tells apart)
    platform = (ROOT / "port/linux/src/ae_ds5.c").read_text()
    rules = (ROOT / "port/linux/src/ae_ds5_rules.c").read_text()
    assert 'strcmp(lightbar, "off")' in platform and 'strcmp(lightbar, "shield")' in platform
    assert '"light"' in rules and '"strong"' in rules


def test_every_output_is_gated_on_the_dualsense_s_ids_and_every_reset_gives_the_player_lights_back():
    """The pure check (ae_ds5_is_dualsense, tested in ae_ds5_rules_test.c) is the one the platform layer uses on every
    path; no path trusts SDL's PS5 type alone; a reset keeps what a busy write did not send."""
    source = (ROOT / "port/linux/src/ae_ds5.c").read_text()
    assert "SDL_GAMEPAD_TYPE_PS5" not in source
    assert "0x054c" in source and source.count("0x054c") == 1  # (the hidapi listing by vendor only)
    for name in ("hidraw_find", "hid_is_dualsense", "pad_choose_backend"):
        body = source[source.index(f"{name}("):]
        body = body[:body.index("\n}\n")]
        assert "ae_ds5_is_dualsense(" in body, name
    # (the reset: the player lights in it, and the fields a write did not send kept)
    reset = source[source.index("static int pad_reset("):]
    reset = reset[:reset.index("\n}\n")]
    assert "ae_ds5_link_want_player_lights(&pad->link, 0)" in reset
    assert "ae_ds5_link_reset_done(" in reset
    assert "known &= ~fields" not in reset
    frame = source[source.index("void ae_ds5_frame(void)"):]
    frame = frame[:frame.index("\n}\n")]
    assert "AE_DS5_FIELD_LIGHTBAR | AE_DS5_FIELD_PLAYER_LIGHTS" in frame
    assert "AE_DS5_FIELD_TRIGGERS | AE_DS5_FIELD_RUMBLE | AE_DS5_FIELD_PLAYER_LIGHTS" in frame
    # (the retry loop drops the fields whose setting is on again for a bound pad before it sends anything)
    retry = frame[frame.index("what a busy write kept"):]
    retry = retry[:retry.index("memcpy(applied")]
    assert retry.index("ae_ds5_reset_pending_after(") < retry.index("pad_give_back(")
