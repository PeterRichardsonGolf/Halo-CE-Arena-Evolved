#!/usr/bin/env python3
"""Embeds the high-res HUD textures (port/assets/hud, made by
tools/hud_assets.py), the menus' titles (port/assets/titles, made by
tools/title_assets.py), their controller button icons (port/assets/buttons,
made by tools/button_assets.py), the fonts the text is drawn with
(port/assets/fonts), the emblems' masks and lists (port/assets/emblems, made
by tools/emblem_assets.py), the menus' files (port/assets/menus, made by
tools/ce_menus.py), the game's own sounds (port/assets/sounds, WAV files of
16-bit PCM), the tag packs' manifests (port/assets/tag_packs, TOML) and
SMAA's shader and lookup textures (port/third_party/smaa) in the game as C
data:

    python tools/embed_assets.py [--platform PORT] [--host HOST.c] OUTPUT.c

writes OUTPUT.c with each PNG and the bitmap it stands for (its tag, index
and checksum of its pixels, from port/assets/hud/layout.json,
port/assets/titles/titles.json and port/assets/buttons/buttons.json), the
fonts and their tags from port/assets/fonts/fonts.json, the menu files
listed in port/assets/menus/menus.json, every .toml file of
port/assets/tag_packs, and SMAA's shader and lookup textures, as
port/linux/src/hud_hires.h, text_hires.h, menu_files.h, port_tag_packs.h and
xgpu_post.c declare them. With --platform, a port's own button art
(port/assets/buttons/platforms/PORT, made by tools/button_assets.py platform)
is embedded beside the common PNGs it has: one row each, with the contexts
its letters are right in and whose art it is (hud_hires.h), for
display.xbox_buttons to choose the port's or the Xbox's. The builds generate it
(hud_assets_build, called by tools/linux_build.py, windows_build.py and
android_build.py), so the assets are the committed source and Android needs
no files beside its guest image.

The PNGs, the fonts and the menus' files are numbered, and their tables
give each its number (port/linux/src/embedded_assets.h: embedded_asset).
With --host, they are written to HOST.c, which the host is built with, and
OUTPUT.c has only the tables and the guest's embedded_asset, which asks the
host for a file (host_embedded_asset_read) the first time and keeps it: a
guest image's 64 MB window has little room (port/android/guest/guest.ld).
Without it, OUTPUT.c has them too, and an embedded_asset that points at
them.

The data are 32-bit words, not bytes: the Android build passes the guest's
assembly through tools/android_asm_convert.py, which rewrites identifiers in
operands (it keeps .ascii strings as they are, but once garbled them).
"""

import json
import os
import struct
import zlib
import sys
from pathlib import Path
from typing import Any, Dict, List, Optional

sys.path.insert(0, str(Path(__file__).resolve().parent)); import ae_button_glyphs, ae_medal_art, ae_ce_art  # AE hook

ROOT = Path(__file__).resolve().parent.parent
HUD_ASSETS = Path("port/assets/hud")
LAYOUT = HUD_ASSETS / "layout.json"
CE_LAYOUT = HUD_ASSETS / "ce_layout.json"
MCC_LAYOUT = HUD_ASSETS / "mcc_layout.json"
CE_STOCK = HUD_ASSETS / "ce_stock.json"
# the HUD textures whose bitmaps Halo Custom Edition lays out alike
CUSTOM_EDITION_HUD = HUD_ASSETS / "custom_edition.json"
TITLE_ASSETS = Path("port/assets/titles")
TITLE_LIST = TITLE_ASSETS / "titles.json"
BUTTON_ASSETS = Path("port/assets/buttons")
BUTTON_LIST = BUTTON_ASSETS / "buttons.json"
# a port's own button art (button_assets.py platform), by the port's name
BUTTON_PLATFORMS = BUTTON_ASSETS / "platforms"
PLATFORM_ICON_ASSETS = BUTTON_PLATFORMS / "icons"
PLATFORM_ICON_FILES = (
    ("pc_web", "keyboard.png"),
    ("switch", "controller_switch.png"),
    ("android", "touch_tap.png"),
)
CONTROLLER_ASSETS = Path("port/assets/controller_buttons")
CONTROLLER_LIST = CONTROLLER_ASSETS / "buttons.json"
FONT_ASSETS = Path("port/assets/fonts")
FONT_LIST = FONT_ASSETS / "fonts.json"
MENU_ASSETS = Path("port/assets/menus")
# the tag packs' manifests, each tag_pack/<name>.pack (port/linux/src/port_tag_packs.c)
TAG_PACK_ASSETS = Path("port/assets/tag_packs")
MENU_LIST = MENU_ASSETS / "menus.json"
# the tag packs' manifests, each tag_pack/<name>.pack (port/linux/src/port_tag_packs.c)
TAG_PACK_ASSETS = Path("port/assets/tag_packs")
# the settings' Credits (menu_functions.c's credits screen)
CREDITS_TEXT = ROOT / "port/assets/credits.txt"
# SMAA's files and the names port/linux/src/xgpu_post.c declares them by
SMAA_ASSETS = Path("port/third_party/smaa")
SMAA_FILES = (("SMAA.hlsl", "xgpu_smaa_shader"), ("area_tex.zlib", "xgpu_smaa_area_texture"),
              ("search_tex.zlib", "xgpu_smaa_search_texture"))
# the desktop windows' icon (port/linux/src/sdl_platform.c): Arena Evolved's
# own logo (tools/ae_logo.py), not OpenCE's opence-icon-256.png (tools/app_icon.py)
WINDOW_ICON = Path("port/assets/icon/ae-icon-256.png")
# the game's own sounds, WAV files of 16-bit PCM (port/assets/sounds), and the
# names their makers declare them by (port/linux/game/skulls.c): Grunt
# Birthday Party's cheer; a skull to be found picked up, dropped by the enemy
# killed, and humming on the floor
SOUND_ASSETS = Path("port/assets/sounds")
SOUND_FILES = (("grunt_birthday_party.wav", "skulls_party_sound"), ("skull_sfx1.wav", "skulls_pickup_sound"),
               ("skull_sfx2.wav", "skulls_carrier_sound"), ("skull_sfx3.wav", "skulls_floor_sound"))
# the emblems' masks and lists (tools/emblem_assets.py; port/linux/game/firefight_hud.c)
EMBLEM_LIST = Path("port/assets/emblems/emblems.json")
EMBLEM_MASKS = Path("port/assets/emblems/emblems.bin")
# the pointer the menus show in place of the system's (port/linux/src/sdl_platform.c)
MENU_CURSOR = Path("port/assets/cursor/menu_cursor.png")
# the head-related impulse responses (dsound_sdl.c's hrtf)
HRTF_FILE = Path("port/assets/hrtf/sadie_d2_48k.hrtf")
# the stock maps' shader key list (port/linux/src/xgpu_shader_keys.c; made
# by tools/shader_keys.py)
SHADER_KEYS_FILE = Path("port/assets/shaders/stock.keys")
PNG_SIGNATURE = b"\x89PNG\r\n\x1a\n"
# the overlay's fonts (the game browser's; posix_ui_font.c), in its order
UI_FONTS = Path("port/linux/ui/fonts")
UI_FONT_FILES = [UI_FONTS / name for name in ("NotoSans-Regular.ttf", "NotoSans-Bold.ttf", "input_xbox.ttf",
                                               "input_playstation.ttf", "input_nintendo.ttf", "input_keyboard.ttf")]


def role_font(role: str) -> str:
    """The font file fonts.json gives the role ("large" or "small") first."""
    for font in json.loads((ROOT / FONT_LIST).read_text())["fonts"]:
        if font.get("role", "small") == role:
            return font["file"]
    raise SystemExit(f"{FONT_LIST}: no font for the {role} role")


# (then the menus' faces, which the text's fonts are too, by their roles in
# fonts.json: Online Games is drawn in them)
UI_FONT_FILES += [FONT_ASSETS / role_font("large"), FONT_ASSETS / role_font("small"),
                  FONT_ASSETS / "OpenCE-Regular.ttf"]
# (then the scoreboard's platform logos)
UI_FONT_FILES += [UI_FONTS / "platform_icons.ttf"]
# the controller's button icons the overlay's prompts draw (port/assets/prompts,
# tools/prompt_assets.py), in ui_overlay.c's order: A, B, X, Y, Start, LT, RT,
# LB, RB, Back
PROMPT_ICONS = [Path("port/assets/prompts") / f"{name}.png" for name in (
    "button-a", "button-b", "button-x", "button-y", "button-start", "trigger-left", "trigger-right", "bumper-left",
    "bumper-right", "button-back")]


def font_files() -> List[str]:
    """The font files fonts.json uses, each once."""
    if not (ROOT / FONT_LIST).is_file():
        return []
    fonts = json.loads((ROOT / FONT_LIST).read_text())["fonts"]
    return sorted({font["file"] for font in fonts})


# hud_hires.h's HUD_HIRES_CONTEXT_* bits: where a picture's buttons are right
# (the Switch's menus with A and B swapped, its menus without, a game: all
# three), and whose art it is where a port has its own
CONTEXT_PLACES = 1 | 2 | 4
CONTEXT_PLATFORM_ART = 8
CONTEXT_XBOX_ART = 16


def platform_overrides(platform: Optional[str]) -> Dict[str, List[dict]]:
    """The port's own button art, by the common PNG's name: each PNG and its contexts."""
    listing = BUTTON_PLATFORMS / (platform or "") / "buttons.json"
    if not platform or not (ROOT / listing).is_file():
        return {}
    result: Dict[str, List[dict]] = {}
    for override in json.loads((ROOT / listing).read_text())["overrides"]:
        result.setdefault(override["name"], []).append(override)
    return result


def textures(platform: Optional[str] = None) -> List[tuple]:
    """The textures: each one's folder, its entry in its list, whether it
    is the menus' (a title or a button icon, drawn with the high-res text),
    its PNG's name and the contexts it is drawn in (0: all); a port's own
    button art beside the common PNG it stands for, each marked as whose."""
    result = []
    overrides = platform_overrides(platform)
    for folder, listing, title in ((HUD_ASSETS, LAYOUT, False), (TITLE_ASSETS, TITLE_LIST, True),
                                   (BUTTON_ASSETS, BUTTON_LIST, True), (HUD_ASSETS, CE_LAYOUT, False),
                                   (HUD_ASSETS, MCC_LAYOUT, False),
                                   (CONTROLLER_ASSETS, CONTROLLER_LIST, True)):
        if not (ROOT / listing).is_file():
            continue
        for asset in json.loads((ROOT / listing).read_text())["assets"]:
            if listing == BUTTON_LIST and asset["name"] in overrides:
                # (the port's art, and the Xbox's beside it, for display.xbox_buttons to choose:
                # hud_hires.h's HUD_HIRES_CONTEXT_PLATFORM_ART and _XBOX_ART)
                result += [(BUTTON_PLATFORMS / platform, asset, title, override["png"],
                            (override["contexts"] or CONTEXT_PLACES) | CONTEXT_PLATFORM_ART)
                           for override in overrides[asset["name"]]]
                result.append((folder, asset, title, f"{asset['name']}.png", CONTEXT_PLACES | CONTEXT_XBOX_ART))
            else:
                result.append((folder, asset, title, f"{asset['name']}.png", 0))
    return result


def platform_icon_files() -> List[tuple]:
    """The small player platform badges, in platform_icon_kind order."""
    return [(kind, PLATFORM_ICON_ASSETS / name) for kind, name in PLATFORM_ICON_FILES]


def menu_files() -> List[str]:
    """The menus' files menus.json lists, relative to their folder."""
    if not (ROOT / MENU_LIST).is_file():
        return []
    return json.loads((ROOT / MENU_LIST).read_text())["files"]


def tag_pack_files() -> List[str]:
    """The tag packs' manifests, by name."""
    if not (ROOT / TAG_PACK_ASSETS).is_dir():
        return []
    return sorted(path.name for path in (ROOT / TAG_PACK_ASSETS).glob("*.toml"))


def smaa_files() -> List[tuple]:
    """SMAA's files that the checkout has, with their symbols."""
    return [(name, symbol) for name, symbol in SMAA_FILES if (ROOT / SMAA_ASSETS / name).is_file()]


def platform_of(prefix: str) -> Optional[str]:
    """The port whose own button art a build embeds: its prefix, if it has some."""
    return prefix if (ROOT / BUTTON_PLATFORMS / prefix / "buttons.json").is_file() else None


def hud_asset_inputs(platform: Optional[str] = None) -> List[Path]:
    """The files the generated source is made from."""
    inputs = [listing for listing in (LAYOUT, CE_LAYOUT, MCC_LAYOUT, CE_STOCK, CUSTOM_EDITION_HUD, TITLE_LIST, BUTTON_LIST, CONTROLLER_LIST, FONT_LIST, MENU_LIST)
              if (ROOT / listing).is_file()]
    if platform:
        inputs.append(BUTTON_PLATFORMS / platform / "buttons.json")
    return [*inputs, *(folder / png for folder, _, _, png, _ in textures(platform)),
            *ae_button_glyphs.inputs(), *ae_medal_art.inputs(), *ae_ce_art.inputs(),  # AE hook
            *(FONT_ASSETS / name for name in font_files()), *(MENU_ASSETS / name for name in menu_files()),
            *(TAG_PACK_ASSETS / name for name in tag_pack_files()),
            *(SMAA_ASSETS / name for name, _ in smaa_files()),
            EMBLEM_LIST, EMBLEM_MASKS,
            *([WINDOW_ICON] if (ROOT / WINDOW_ICON).is_file() else []),
            *([MENU_CURSOR] if (ROOT / MENU_CURSOR).is_file() else []),
            *([HRTF_FILE] if (ROOT / HRTF_FILE).is_file() else []),
            *([SHADER_KEYS_FILE] if (ROOT / SHADER_KEYS_FILE).is_file() else []),  # AE hook
            *(path for _, path in platform_icon_files()),
            *(SOUND_ASSETS / name for name, _ in SOUND_FILES if (ROOT / SOUND_ASSETS / name).is_file())]


def hud_configure_inputs() -> List[Path]:
    """What configure.py is run again for: the lists of assets (and the
    folders, for files added or removed), not each file, which a change of a
    list may rename or remove."""
    inputs = []
    for folder, listing in ((HUD_ASSETS, LAYOUT), (HUD_ASSETS, CE_LAYOUT), (HUD_ASSETS, MCC_LAYOUT), (TITLE_ASSETS, TITLE_LIST), (BUTTON_ASSETS, BUTTON_LIST),
                            (CONTROLLER_ASSETS, CONTROLLER_LIST),
                            (FONT_ASSETS, FONT_LIST), (MENU_ASSETS, MENU_LIST)):
        if (ROOT / listing).is_file():
            inputs += [folder, listing]
    if (ROOT / TAG_PACK_ASSETS).is_dir():
        inputs.append(TAG_PACK_ASSETS)
    if (ROOT / SMAA_ASSETS).is_dir():
        inputs.append(SMAA_ASSETS)
    inputs += ae_button_glyphs.configure_inputs() + ae_medal_art.configure_inputs() + ae_ce_art.configure_inputs()  # AE hook
    if (ROOT / SOUND_ASSETS).is_dir():
        inputs.append(SOUND_ASSETS)
    if (ROOT / BUTTON_PLATFORMS).is_dir():
        inputs += [BUTTON_PLATFORMS, *(listing.relative_to(ROOT) for listing in sorted((ROOT / BUTTON_PLATFORMS).glob("*/buttons.json")))]
    if (ROOT / PLATFORM_ICON_ASSETS).is_dir():
        inputs.append(PLATFORM_ICON_ASSETS)
    return inputs


def build_number_argument() -> str:
    """the build number for the command line of the rule that embeds it
    (HALO_BUILD_NUMBER, which configure.py is run with for a release's build:
    tools/release.py; its regeneration keeps it), "" for none"""
    number = os.environ.get("HALO_BUILD_NUMBER", "")
    return f"--build-number {number} " if number.isdigit() else ""


def words(data: bytes) -> List[str]:
    """data as lines of 32-bit words (padded with zeros)."""
    padded = data + b"\0" * (-len(data) % 4)
    values = struct.unpack(f"<{len(padded) // 4}I", padded)
    return ["\t" + ", ".join(f"W(0x{word:08x})" for word in values[start:start + 8]) + ","
            for start in range(0, len(values), 8)]


def hud_assets_build(n: Any, prefix: str, output: Path, hud: bool = True, host_output: Optional[Path] = None) -> List[Path]:
    """Emits the rule that generates output (and host_output, the files a
    guest image's host keeps for it: --host); returns [output]. It is made
    whatever assets the checkout has (with none, its tables are empty), so
    that the symbols the platform layer refers to are always defined. With
    hud False the high-res HUD's and titles' pictures are left out (their
    table is empty) and only the fonts are embedded."""
    platform = platform_of(prefix)
    inputs = hud_asset_inputs(platform)
    n.rule(
        name=f"{prefix}_embed_assets",
        command="$python tools/embed_assets.py " + ("" if hud else "--no-hud ") + (f"--platform {platform} " if platform else "") +
        build_number_argument() + (f"--host {host_output} " if host_output else "") + f"{output}",
        description=f"{prefix.upper()} EMBED {output}",
    )
    n.build(outputs=[output, host_output] if host_output else output, rule=f"{prefix}_embed_assets",
            implicit=[Path("tools/embed_assets.py"), CREDITS_TEXT.relative_to(ROOT), *inputs])
    return [output]


def ui_fonts_build(n: Any, prefix: str, output: Path, sln: Any) -> List[Path]:
    """Emits the rule that generates the overlay's fonts' source (with the
    game browser); returns [output], or nothing"""
    if not getattr(sln, "game_browser", False):
        return []
    n.rule(
        name=f"{prefix}_embed_fonts",
        command="$python tools/embed_assets.py --fonts $out",
        description=f"{prefix.upper()} EMBED $out",
    )
    n.build(outputs=output, rule=f"{prefix}_embed_fonts",
            implicit=[Path("tools/embed_assets.py"), FONT_LIST, *UI_FONT_FILES, *PROMPT_ICONS])
    return [output]


# The words hold the files' bytes in little-endian order; a big-endian
# machine (the Xbox 360) gets each one swapped, so the bytes stay the file's.
WORD_MACRO = [
    "#if defined(__BIG_ENDIAN__) || (defined(__BYTE_ORDER__) && __BYTE_ORDER__ == __ORDER_BIG_ENDIAN__)",
    "#define W(x) ((((x) & 0xffU) << 24) | (((x) & 0xff00U) << 8) | (((x) >> 8) & 0xff00U) | (((x) >> 24) & 0xffU))",
    "#else",
    "#define W(x) (x)",
    "#endif",
    "",
]


def write(output: Path, lines: List[str]) -> None:
    output.parent.mkdir(parents=True, exist_ok=True)
    text = "\n".join(lines) + "\n"
    if not output.is_file() or output.read_text() != text:
        output.write_text(text)


def overlay_fonts(output: Path) -> None:
    lines = [
        "/* generated by tools/embed_assets.py --fonts from port/linux/ui/fonts and port/assets/fonts: do not edit */",
        "",
        *WORD_MACRO,
    ]
    for index, name in enumerate(UI_FONT_FILES):
        lines.append(f"static const unsigned int font{index}[] = {{")
        lines.extend(words((ROOT / name).read_bytes()))
        lines.append("};")
        lines.append("")
    lines.append("/* (posix_ui_font.c's: each font's data, as words) */")
    lines.append(f"const unsigned int *const ui_font_files[{len(UI_FONT_FILES)}] =")
    lines.append("{")
    lines.append("\t" + ", ".join(f"font{index}" for index in range(len(UI_FONT_FILES))) + ",")
    lines.append("};")
    lines.append("")
    # the prompts' icons, as their pixels (RGBA, rows from the top), each
    # square and of one size
    size = 0
    for index, path in enumerate(PROMPT_ICONS):
        width, height, pixels = png_rgba((ROOT / path).read_bytes(), str(path))
        if width != height or (size and width != size):
            sys.exit(f"{path}: the prompts' icons must be square and of one size")
        size = width
        lines.append(f"static const unsigned int icon{index}[] = {{")
        lines.extend(words(pixels))
        lines.append("};")
        lines.append("")
    lines.append("/* (ui_overlay.c's: the prompts' icons, each ui_prompt_icon_size square) */")
    lines.append(f"const int ui_prompt_icon_size = {size};")
    lines.append(f"const unsigned int *const ui_prompt_icons[{len(PROMPT_ICONS)}] =")
    lines.append("{")
    lines.append("\t" + ", ".join(f"icon{index}" for index in range(len(PROMPT_ICONS))) + ",")
    lines.append("};")
    write(output, lines)


def png_rgba(data: bytes, name: str) -> tuple:
    """An 8-bit RGBA, non-interlaced PNG's width, height and pixels (rows from
    the top, 4 bytes a pixel), its filters undone."""
    width, height = png_size(data, name)
    compressed = b""
    offset = 8
    while offset < len(data):
        length, kind = struct.unpack(">I4s", data[offset:offset + 8])
        if kind == b"IDAT":
            compressed += data[offset + 8:offset + 8 + length]
        offset += 12 + length
    raw = zlib.decompress(compressed)
    stride = width * 4
    pixels = bytearray(stride * height)
    previous = bytearray(stride)
    for row in range(height):
        kind = raw[row * (stride + 1)]
        line = bytearray(raw[row * (stride + 1) + 1:(row + 1) * (stride + 1)])
        for index in range(stride):
            left = line[index - 4] if index >= 4 else 0
            up = previous[index]
            corner = previous[index - 4] if index >= 4 else 0
            if kind == 1:
                line[index] = (line[index] + left) & 0xFF
            elif kind == 2:
                line[index] = (line[index] + up) & 0xFF
            elif kind == 3:
                line[index] = (line[index] + (left + up) // 2) & 0xFF
            elif kind == 4:
                guess = left + up - corner
                a, b, c = abs(guess - left), abs(guess - up), abs(guess - corner)
                line[index] = (line[index] + (left if a <= b and a <= c else up if b <= c else corner)) & 0xFF
        pixels[row * stride:(row + 1) * stride] = line
        previous = line
    return width, height, bytes(pixels)


def server_ui_build(n: Any, prefix: str, output: Path) -> List[Path]:
    """Emits the rule that generates a dedicated server's admin page as C
    (tools/server_ui_embed.py, port/assets/server_ui); returns [output]"""
    ui = Path("port/assets/server_ui")
    inputs = sorted(path for path in (ROOT / ui).glob("*") if path.is_file())
    n.rule(
        name=f"{prefix}_server_ui",
        command="$python tools/server_ui_embed.py $out",
        description=f"{prefix.upper()} EMBED $out",
    )
    n.build(outputs=output, rule=f"{prefix}_server_ui",
            implicit=[Path("tools/server_ui_embed.py"), Path("tools/server_sim.py"),
                      *(ui / path.name for path in inputs)])
    return [output]


def guest_accessor(sizes: List[int]) -> List[str]:
    """The guest's embedded_asset (embedded_assets.h): a file copied from the
    host into the guest's memory the first time, then kept (two threads that
    both ask keep one copy)."""
    count = len(sizes)
    return [
        "",
        "#include <stdint.h>",
        "#include <stdlib.h>",
        "",
        '#include "embedded_assets.h"',
        "",
        "/* the host's (port/android/guest/runtime/guest_host.h) */",
        "int host_embedded_asset_read(unsigned int asset, unsigned int destination, unsigned int size);",
        "",
        f"#define EMBEDDED_ASSET_COUNT {count}u",
        "static const unsigned int embedded_asset_sizes[EMBEDDED_ASSET_COUNT + 1] = {",
        *(f"	{size}," for size in sizes),
        "	0,",
        "};",
        "static void *embedded_asset_copies[EMBEDDED_ASSET_COUNT + 1];",
        "",
        "const void *embedded_asset(unsigned int asset)",
        "{",
        "	void *copy;",
        "	void *expected = NULL;",
        "	unsigned int size;",
        "",
        "	if (asset >= EMBEDDED_ASSET_COUNT)",
        "		return NULL;",
        "	copy = __atomic_load_n(&embedded_asset_copies[asset], __ATOMIC_ACQUIRE);",
        "	if (copy)",
        "		return copy;",
        "	size = embedded_asset_sizes[asset];",
        "	copy = malloc(size + 1);",
        "	if (!copy)",
        "		return NULL;",
        "	if (!host_embedded_asset_read(asset, (unsigned int)(uintptr_t)copy, size))",
        "	{",
        "		free(copy);",
        "		return NULL;",
        "	}",
        "	((unsigned char *)copy)[size] = 0;",
        "	if (!__atomic_compare_exchange_n(&embedded_asset_copies[asset], &expected, copy, 0, __ATOMIC_ACQ_REL,",
        "		__ATOMIC_ACQUIRE))",
        "	{",
        "		free(copy);",
        "		copy = expected;",
        "	}",
        "	return copy;",
        "}",
    ]


def host_file(blobs: List[tuple]) -> List[str]:
    """HOST.c: the files, and host_embedded_asset_read, which copies one into
    the guest's memory (its addresses the host's own)."""
    lines = ["/* generated by tools/embed_assets.py from port/assets: do not edit */", "",
             "#include <stdint.h>", "#include <string.h>", "", *WORD_MACRO]
    for symbol, data in blobs:
        lines.append(f"static const unsigned int {symbol}[] = {{")
        lines.extend(words(data))
        lines.append("};")
        lines.append("")
    lines.append(f"#define EMBEDDED_ASSET_COUNT {len(blobs)}u")
    lines.append("static const struct { const unsigned int *words; unsigned int size; } "
                 "embedded_assets[EMBEDDED_ASSET_COUNT + 1] =")
    lines.append("{")
    lines.extend(f"	{{ {symbol}, {len(data)} }}," for symbol, data in blobs)
    lines.append("	{ 0, 0 },")
    lines.append("};")
    lines += [
        "",
        "/* the asset's bytes, when it is of that size (the host's own reads: host_embedded_assets.h) */",
        "const unsigned char *host_embedded_asset_bytes(unsigned int asset, unsigned int size)",
        "{",
        "\tif (asset >= EMBEDDED_ASSET_COUNT || size != embedded_assets[asset].size)",
        "\t\treturn 0;",
        "\treturn (const unsigned char *)embedded_assets[asset].words;",
        "}",
        "",
        "/* the asset's bytes into the guest's memory at destination, size of them (its size, or none is",
        "copied): 1 if they are */",
        "int host_embedded_asset_read(unsigned int asset, unsigned int destination, unsigned int size)",
        "{",
        "	if (asset >= EMBEDDED_ASSET_COUNT || !destination || size != embedded_assets[asset].size)",
        "		return 0;",
        "	/* (a guest address: the base register's offset on macOS, port/android/host/host.h) */",
        "#ifdef HALO_GUEST_BASE",
        "	extern uintptr_t host_guest_base;",
        "	memcpy((void *)(host_guest_base + destination), embedded_assets[asset].words, size);",
        "#else",
        "	memcpy((void *)(uintptr_t)destination, embedded_assets[asset].words, size);",
        "#endif",
        "	return 1;",
        "}",
        "",
    ]
    return lines


def png_size(data: bytes, name: str) -> tuple:
    """The width and height of an 8-bit RGBA, non-interlaced PNG (the only
    kind port/linux/src/hud_hires.c reads)."""
    if data[:8] != PNG_SIGNATURE or data[12:16] != b"IHDR":
        sys.exit(f"{name}: not a PNG")
    width, height, depth, colour, _, _, interlace = struct.unpack(">IIBBBBB", data[16:29])
    if depth != 8 or colour != 6 or interlace != 0:
        sys.exit(f"{name}: must be 8-bit RGBA and not interlaced")
    return width, height


def emblem_lines() -> List[str]:
    """The emblems' masks, the palette and the names the menus show, as
    halo_firefight.h declares them."""
    lists = json.loads((ROOT / EMBLEM_LIST).read_text())
    lines = ["", "const unsigned int firefight_emblem_masks[] = {"]
    lines.extend(words((ROOT / EMBLEM_MASKS).read_bytes()))
    lines += ["};", "", "const unsigned int firefight_emblem_palette[] = {"]
    lines += [f"\t0xff{color['rgb']}u, /* {color['name']} */" for color in lists["colors"]]
    lines.append("};")
    for symbol, names in (("foreground", [entry["name"] for entry in lists["foregrounds"]]),
                          ("background", ["None", *(entry["name"] for entry in lists["backgrounds"])]),
                          ("color", [color["name"] for color in lists["colors"]])):
        lines += ["", f"char const *const firefight_emblem_{symbol}_names[] = {{"]
        lines += ["\t" + json.dumps(name) + "," for name in names]
        lines.append("};")
    return lines


def main() -> None:
    arguments = sys.argv[1:]
    if len(arguments) == 2 and arguments[0] == "--fonts":
        overlay_fonts(Path(arguments[1]))
        return
    hud = True
    if len(arguments) >= 2 and arguments[0] == "--no-hud":
        hud = False
        arguments = arguments[1:]
    platform = None
    build_number = 0
    host_output = None
    if len(arguments) >= 3 and arguments[0] == "--platform":
        platform, arguments = arguments[1], arguments[2:]
    if len(arguments) >= 3 and arguments[0] == "--build-number" and arguments[1].isdigit():
        build_number, arguments = int(arguments[1]), arguments[2:]
    if len(arguments) >= 3 and arguments[0] == "--host":
        host_output, arguments = Path(arguments[1]), arguments[2:]
    if len(arguments) != 1:
        sys.exit("usage: embed_assets.py [--fonts | --no-hud] [--platform PORT] [--build-number N] [--host HOST.c] OUTPUT.c")
    # the numbered files (embedded_assets.h): their symbols and bytes, in order
    blobs = []

    def blob(symbol: str, data: bytes) -> int:
        blobs.append((symbol, data))
        if host_output is None:
            # (in this file, with a NUL after the bytes, as the guest's copies have)
            lines.append(f"static const unsigned int {symbol}[] = {{")
            lines.extend(words(data + b"\0"))
            lines.append("};")
            lines.append("")
        return len(blobs) - 1

    lines = [
        "/* generated by tools/embed_assets.py from port/assets: do not edit */",
        "",
        *WORD_MACRO,
        "",
        '#include "hud_hires.h"',
        '#include "../../../port/linux/game/platform_icons_data.h"',
        "",
    ]
    table = []
    custom_edition = {}
    if (ROOT / CUSTOM_EDITION_HUD).is_file():
        custom_edition = {(entry["tag"], entry["bitmap"]): entry
                          for entry in json.loads((ROOT / CUSTOM_EDITION_HUD).read_text())["assets"]}
    for index, (folder, asset, title, name, contexts) in enumerate(textures(platform) if hud else []):
        data = (ROOT / folder / name).read_bytes()
        width, height = png_size(data, name)
        scale = asset["scale"]
        if (width, height) != (asset["width"] * scale, asset["height"] * scale):
            sys.exit(f"{name}: {width}x{height}, not {scale}x its bitmap's {asset['width']}x{asset['height']}")
        number = blob(f"asset{index}", data)
        tag = asset["tag"].replace("\\", "\\\\")
        coverage = int(asset.get("coverage", False) or any(cell.get("kind") == "meter" for cell in asset.get("cells", [])))
        point_threshold = int(asset.get("point_threshold", False) or any(cell.get("thresholds") for cell in asset.get("cells", [])))
        # (the sequences whose sprites it stands for, a bit each of 32; 0: the whole bitmap)
        sequences = [sprite["sequence"] for sprite in asset.get("sprites", [])]
        if any(not 0 <= sequence < 32 for sequence in sequences):
            sys.exit(f"{name}: sprite sequences must be 0 to 31 (hud_hires.h: sprites)")
        sprites = sum(1 << sequence for sequence in sequences)
        ce = custom_edition.get((asset["tag"], asset["bitmap"]), {})
        if ce.get("replacement", asset["name"]) != asset["name"]:
            ce = {}
        table.append(f'\t{{ "{tag}", {asset["bitmap"]}, {width}, {height}, 0x{asset["crc"]:08x}u, {coverage}, '
                     f'{point_threshold}, {int(title)}, 0x{sprites:x}u, '
                     f'{int(bool(ce))}, {int(asset.get("ce_only", False))}, {ce.get("width", 0)}, {ce.get("height", 0)}, '
                     f'{ce.get("size", 0)}, 0x{ce.get("crc", 0):08x}u, {number}u, {len(data)}, {contexts} }},')
    lines.append("const struct hud_hires_embedded hud_hires_embedded[] =")
    lines.append("{")
    lines.extend(table)
    if not table:
        lines.append("\t{ 0 },")
    lines.append("};")
    lines.append(f"const unsigned int hud_hires_embedded_count = {len(table)};")
    for index, (_, path) in enumerate(platform_icon_files()):
        if not (ROOT / path).is_file():
            sys.exit(f"{path}: platform icon is missing")
        data = (ROOT / path).read_bytes()
        png_size(data, str(path))
        lines.append("")
        lines.append(f"static const unsigned int platform_icon_png{index}[] = {{")
        lines.extend(words(data))
        lines.append("};")
    lines.append("")
    lines.append("const struct platform_icon_image platform_icon_images[] =")
    lines.append("{")
    for index, (kind, _) in enumerate(platform_icon_files(), start=1):
        size = (ROOT / platform_icon_files()[index - 1][1]).stat().st_size
        lines.append(f"\t{{ {index}, platform_icon_png{index - 1}, {size} }}, /* {kind} */")
    lines.append("};")
    lines.append(f"const unsigned int platform_icon_image_count = {len(platform_icon_files())};")
    stock = json.loads((ROOT / CE_STOCK).read_text())["bitmaps"] if (ROOT / CE_STOCK).is_file() else []
    lines.append("const struct hud_hires_ce_stock hud_hires_ce_stock[] = {")
    for item in stock:
        tag = item['tag'].replace('\\', '\\\\')
        lines.append(f'\t{{ "{tag}", {item["bitmap"]}, {item["width"]}, {item["height"]}, '
                     f'{item["size"]}, 0x{item["crc"]:08x}u }},')
    lines.append("};")
    lines.append(f"const unsigned int hud_hires_ce_stock_count = {len(stock)};")
    lines.append("")
    lines.extend(ae_button_glyphs.embedded_lines(words, png_size) + ae_medal_art.embedded_lines(words, png_size) + ae_ce_art.embedded_lines(words, png_size))  # AE hook
    # the fonts, and which draws each font tag (text_hires.h)
    lines.append('#include "text_hires.h"')
    lines.append("")
    files = font_files()
    font_numbers = [blob(f"font{index}", (ROOT / FONT_ASSETS / name).read_bytes()) for index, name in enumerate(files)]
    fonts = json.loads((ROOT / FONT_LIST).read_text())["fonts"] if files else []
    lines.append("const struct text_hires_embedded text_hires_embedded[] =")
    lines.append("{")
    for font in fonts:
        index = files.index(font["file"])
        tag = font["tag"].replace("\\", "\\\\")
        size = (ROOT / FONT_ASSETS / font["file"]).stat().st_size
        role = font.get("role", "small")
        width = float(font.get("width", 1.0))
        lines.append(f'\t{{ "{tag}", "{font["file"]}", {font_numbers[index]}u, {size}, "{role}", {width!r}f }},')
    if not fonts:
        lines.append("\t{ 0 },")
    lines.append("};")
    lines.append(f"const unsigned int text_hires_embedded_count = {len(fonts)};")
    lines.append("")
    # the menus' files (menu_files.h)
    lines.append('#include "menu_files.h"')
    lines.append("")
    menus = menu_files()
    menu_numbers = []
    for index, name in enumerate(menus):
        data = (ROOT / MENU_ASSETS / name).read_bytes()
        if name.endswith(".png"):
            png_size(data, name)
        menu_numbers.append(blob(f"menu{index}", data))
    lines.append("const struct menu_file_embedded menu_files_embedded[] =")
    lines.append("{")
    for index, name in enumerate(menus):
        size = (ROOT / MENU_ASSETS / name).stat().st_size
        lines.append(f'\t{{ "{name}", {menu_numbers[index]}u, {size} }},')
    if not menus:
        lines.append("\t{ 0 },")
    lines.append("};")
    lines.append(f"const unsigned int menu_files_embedded_count = {len(menus)};")
    lines.append("")
    # the tag packs' manifests (port_tag_packs.h), their text as it is
    lines.append('#include "port_tag_packs.h"')
    lines.append("")
    manifests = tag_pack_files()
    for index, name in enumerate(manifests):
        lines.append(f"static const unsigned int tag_pack{index}[] = {{")
        lines.extend(words((ROOT / TAG_PACK_ASSETS / name).read_bytes()))
        lines.append("};")
        lines.append("")
    lines.append("const struct tag_pack_manifest_embedded tag_pack_manifests_embedded[] =")
    lines.append("{")
    for index, name in enumerate(manifests):
        size = (ROOT / TAG_PACK_ASSETS / name).stat().st_size
        lines.append(f'\t{{ "{name}", tag_pack{index}, {size} }},')
    if not manifests:
        lines.append("\t{ 0 },")
    lines.append("};")
    lines.append(f"const unsigned int tag_pack_manifests_embedded_count = {len(manifests)};")
    # the settings' Credits (port/assets/credits.txt), ASCII ending in a NUL
    data = CREDITS_TEXT.read_text(encoding="ascii").replace("\r", "").encode("ascii") + b"\0"
    lines.append("")
    lines.append("const unsigned int halo_credits_words[] = {")
    lines.extend(words(data))
    lines.append("};")
    lines.append("")
    # the sounds (each of size 0 that the checkout does not have), on every
    # renderer
    for name, symbol in SOUND_FILES:
        path = ROOT / SOUND_ASSETS / name
        data = path.read_bytes() if path.is_file() else b""
        lines.append("")
        lines.append(f"const unsigned int {symbol}[] = {{")
        lines.extend(words(data) if data else ["\t0,"])
        lines.append("};")
        lines.append(f"const unsigned long {symbol}_size = {len(data)};")
    lines.extend(emblem_lines())
    lines.append("")
    # this build's number (community.c's: the main menu's news says whether
    # a newer release is out), 0 for a build made without one
    lines.append(f"const int halo_build_number = {build_number};")
    lines.append("")
    lines.append("#ifndef HALO_GLES")
    # SMAA's shader, as text a GLSL compiler takes (ASCII, ending in a NUL),
    # and its lookup textures (xgpu_post.c); each of size 0 that the
    # checkout does not have. The OpenGL ES renderer has no SMAA.
    present = dict(smaa_files())
    for name, symbol in SMAA_FILES:
        data = (ROOT / SMAA_ASSETS / name).read_bytes() if name in present else b""
        if data and name.endswith(".hlsl"):
            data = bytes(byte if byte < 0x80 else 0x20 for byte in data) + b"\0"
        lines.append("")
        lines.append(f"const unsigned int {symbol}[] = {{")
        lines.extend(words(data) if data else ["\t0,"])
        lines.append("};")
        lines.append(f"const unsigned long {symbol}_size = {len(data)};")
    # the windows' icon, a PNG (of size 0 where the checkout has none)
    data = (ROOT / WINDOW_ICON).read_bytes() if (ROOT / WINDOW_ICON).is_file() else b""
    lines.append("")
    lines.append("const unsigned int platform_window_icon[] = {")
    lines.extend(words(data) if data else ["\t0,"])
    lines.append("};")
    lines.append(f"const unsigned long platform_window_icon_size = {len(data)};")
    # the menus' pointer, a PNG (of size 0 where the checkout has none)
    data = (ROOT / MENU_CURSOR).read_bytes() if (ROOT / MENU_CURSOR).is_file() else b""
    lines.append("")
    lines.append("const unsigned int platform_menu_cursor[] = {")
    lines.extend(words(data) if data else ["\t0,"])
    lines.append("};")
    lines.append(f"const unsigned long platform_menu_cursor_size = {len(data)};")
    lines.append("")
    lines.append("#endif")
    # the mixer's head-related impulse responses (dsound_sdl.c), of size 0
    # if the checkout does not have them
    data = (ROOT / HRTF_FILE).read_bytes() if (ROOT / HRTF_FILE).is_file() else b""
    lines.append("")
    lines.append("const unsigned int dsound_hrtf_data[] = {")
    lines.extend(words(data) if data else ["\t0,"])
    lines.append("};")
    lines.append(f"const unsigned long dsound_hrtf_data_size = {len(data)};")
    # the stock maps' shader key list, deflated (xgpu_shader_keys.c), of size
    # 0 if the checkout does not have it
    text = (ROOT / SHADER_KEYS_FILE).read_bytes() if (ROOT / SHADER_KEYS_FILE).is_file() else b""  # AE hook
    data = zlib.compress(text, 9) if text else b""  # AE hook
    lines.append("")  # AE hook
    lines.append("const unsigned int xgpu_shader_keys_stock_data[] = {")  # AE hook
    lines.extend(words(data) if data else ["\t0,"])  # AE hook
    lines.append("};")  # AE hook
    lines.append(f"const unsigned long xgpu_shader_keys_stock_data_size = {len(data)};")  # AE hook
    lines.append(f"const unsigned long xgpu_shader_keys_stock_text_size = {len(text)};")  # AE hook
    # the numbered files' accessor (embedded_assets.h): the host's copies, or these
    if host_output is not None:
        lines.extend(guest_accessor([len(data) for _, data in blobs]))
    else:
        lines += ["", '#include "embedded_assets.h"', "",
                  "static const unsigned int *const embedded_asset_words[] =", "{",
                  *(f"\t{symbol}," for symbol, _ in blobs), "\t0,", "};", "",
                  "const void *embedded_asset(unsigned int asset)", "{",
                  f"\treturn asset < {len(blobs)}u ? embedded_asset_words[asset] : 0;", "}"]
    if host_output is not None:
        host_output.parent.mkdir(parents=True, exist_ok=True)
        host_text = "\n".join(host_file(blobs))
        if not host_output.is_file() or host_output.read_text() != host_text:
            host_output.write_text(host_text)
    output = Path(arguments[0])
    output.parent.mkdir(parents=True, exist_ok=True)
    text = "\n".join(lines) + "\n"
    if not output.is_file() or output.read_text() != text:
        output.write_text(text)


if __name__ == "__main__":
    main()
