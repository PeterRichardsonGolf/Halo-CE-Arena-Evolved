"""Ninja rules for the native Linux build (``ninja linux``).

It compiles the game sources with clang for 32-bit x86 Linux, adds the
platform layer in ``port/linux/src``, and links an ELF executable at
``build/linux/halo``. See port/linux/README.md for the design.
"""

import json
import os
import re
import subprocess
import sys
from dataclasses import dataclass, field
from pathlib import Path
from typing import Any, Dict, List, Optional, Sequence, Set, Tuple

from .forge_build import forge_cflags, forge_source_flags, forge_sources
from .embed_assets import hud_assets_build, hud_configure_inputs, ui_fonts_build, server_ui_build
from .macos_toolchain import default_clang, ld_lld, wayland_scanner
from .ninja_syntax import Writer
from .voice_assets import announcers_build, voices_build
from .version import VERSION_SOURCES, identity_defines, release_build, version
from . import talking_timer_pack

PORT_DIR = Path("port/linux")
PORT_CONFIG = PORT_DIR / "port.json"
# the Xbox SDK declarations the game and the platform layer use, in place of
# the SDK's headers (port/include/xdk/README.md)
XDK_INCLUDE = Path("port/include/xdk")


def xdk_headers() -> List[Path]:
    return sorted(XDK_INCLUDE.glob("*.h"))


# The dynamic lighting's modules (upstream's, docs/reading/modern_dynamic_shadows.md):
# the desktop OpenGL builds (Linux, Windows, the web) link them. The Vulkan and
# deko3d images (Android's Vulkan one, macOS, the Switch) link them too, with
# DYNAMIC_LIGHTING_FIELD_DEFINE (their fields go straight to the renderer's
# image, plasma_occlusion.c) and plasma_model_shader.c's model variant; Modern
# Dynamic Shadows stay OpenGL's there (modern_shadows_gl.c's GLES half). Android's
# GL ES image links dynamic_lighting_disabled.c in their place: stock lighting.
DYNAMIC_LIGHTING_GAME_SOURCES = {
    "plasma_lighting.c", "plasma_falloff.c", "plasma_occlusion.c", "plasma_collision.c", "plasma_collision_scene.c",
    "plasma_collision_models.c", "projectile_lighting.c", "muzzle_lighting.c",
    "object_emitter_lighting.c", "held_weapon_lighting.c", "ammo_counter_falloff.c",
    "authored_emitter_lighting.c", "shield_glow.c", "lighting_config.c",
}
DYNAMIC_LIGHTING_PLATFORM_SOURCES = {"plasma_model_shader.c", "plasma_occlusion_gl.c"}
# (of those, what the Vulkan and deko3d images take, and the defines their game modules get: fields written
# straight to the renderer's images, and Modern Dynamic Shadows, whose game half modern_shadows.c otherwise leaves
# out of an OpenGL ES build)
DYNAMIC_LIGHTING_VULKAN_PLATFORM_SOURCES = {"plasma_model_shader.c"}
DYNAMIC_LIGHTING_FIELD_DEFINE = "-DHALO_FIELD_TEXTURE_WRITE=1 -DHALO_MODERN_SHADOWS=1"
# Modern Dynamic Shadows' game half, compiled for each renderer: with the defines for the Vulkan and deko3d images,
# without for the GL ES image; and the OpenGL renderer's half, whose place modern_shadows_vk.c and
# modern_shadows_dk.c take in those images
MODERN_SHADOWS_GAME_SOURCES = {"modern_shadows.c"}
MODERN_SHADOWS_GL_SOURCE = "modern_shadows_gl.c"
DYNAMIC_LIGHTING_DISABLED = Path("port/android/guest/dynamic_lighting_disabled.c")
# (Arena Evolved) the Windows and web OpenGL builds' define for the field textures written straight to GL
# (port/linux/src/xbox_textures.c, before upstream's build-156; windows_build.py, web_build.py)
GL_DYNAMIC_LIGHTING_DEFINE = "-DHALO_GL_DYNAMIC_LIGHTING=1"


def game_sources(config: Dict[str, Any]) -> List[Path]:
    """the game's C sources (port.json "game"): every one under its root but
    those excluded (a file, or a folder: a name ending in "/")"""
    game = config["game"]
    excluded = game.get("exclude", [])
    return sorted(
        source for source in Path(game["root"]).rglob("*.c")
        if not any(source.as_posix() == name or (name.endswith("/") and source.as_posix().startswith(name))
                   for name in excluded)
    )


# (Arena Evolved) units of port/linux/game compiled as the game's, but only
# for a host tool, never linked into a game: the weapon pack builder
# (port/linux/game/ae_pack_build.c, tools/ae_pack_build.c)
TOOL_ONLY_GAME_SOURCES = ("ae_pack_build.c",
                          # (the game plays Custom Edition maps through ae_map_share.c, which carries the
                          # loader API; the upstream loader is linked by the host tools alone)
                          "cache_file_formats.c")


# (Arena Evolved) units of port/linux/game no game links: the Proving Grounds bots and the Birchwood
# bots' roles, team plays, routes and vantage points, which call bots_common_* and the other
# functions of Content Evolved's bots.c; AE's bots.c does not define them
UNLINKED_GAME_SOURCES = ("bots_roles.c", "bots_routes.c", "bots_team.c", "bots_vantage.c",
                         "pgbots.c", "pgbots_director.c", "pgbots_drive.c", "pgbots_map.c",
                         # (Content Evolved's PC menus' lobby, map selection and vote screens, which its
                         # menu_functions.c calls; Arena Evolved's menu_functions.c draws its own)
                         "menu_lobby.c", "menu_map_selection.c", "menu_map_vote.c",
                         # (its Community Maps and Workshop screens, and their choice as a game is joined)
                         "community_maps.c", "map_share_community.c", "menu_community_maps.c", "menu_mods.c",
                         "menu_workshop.c")


def port_game_sources(config: Dict[str, Any]) -> List[Path]:
    """the port's own game units (port.json "game_sources", port/linux/game),
    but those only a host tool links (TOOL_ONLY_GAME_SOURCES) and those no
    game links (UNLINKED_GAME_SOURCES)"""
    return sorted(source for source in Path(config["game_sources"]).glob("*.c")
                  if source.name not in TOOL_ONLY_GAME_SOURCES and source.name not in UNLINKED_GAME_SOURCES)


def tool_only_game_sources(config: Dict[str, Any]) -> List[Path]:
    """(Arena Evolved) the units of port/linux/game only host tools link"""
    return [Path(config["game_sources"]) / name for name in TOOL_ONLY_GAME_SOURCES]


def pack_checker(validator: Path) -> Path:
    """(Arena Evolved) the weapon pack checker ninja linux builds beside the
    tag validator (tools/ae_pack_check.c)"""
    return validator.parent / "ae_pack_check"


def cache_checker(validator: Path) -> Path:
    """(Arena Evolved) the weapon cache checker ninja linux builds beside the
    pack checker (tools/ae_cache_check.c)"""
    return validator.parent / "ae_cache_check"


def pack_builder(validator: Path) -> Path:
    """(Arena Evolved) the weapon pack builder ninja linux builds beside the
    tag validator (tools/ae_pack_build.c)"""
    return validator.parent / "ae_pack_build"
def quote_path(path: Any) -> str:
    text = str(path).replace(os.sep, "/")
    return f'"{text}"' if " " in text else text


def game_defines_and_includes(config: Dict[str, Any]) -> str:
    """the game sources' defines and include directories (port.json "game")"""
    game = config["game"]
    return " ".join(
        [f"-D{define}" for define in game.get("defines", [])]
        + [f"-I{quote_path(Path(directory))}" for directory in game.get("include_dirs", [])]
    )


def compile_launcher(sln: Any) -> str:
    """what the native ports' compile commands start with: the
    --compiler-launcher (ccache, say) and a space, or nothing"""
    launcher = getattr(sln, "compiler_launcher", None)
    return f"{launcher} " if launcher else ""

# The optimisation level of every unit, and of link-time optimisation.
OPTIMISATION = "-O2"

# The C library on Linux, Android and the web has a 32-bit wchar_t while the
# game uses 16-bit wchar_t (-fshort-wchar); stop clang from turning loops into
# calls to its wide string functions (it rewrites a counting loop as wcslen).
NO_BUILTIN_WCS_FLAGS = tuple(f"-fno-builtin-{name}" for name in (
    "wcslen", "wcsnlen", "wcschr", "wcsrchr", "wcscmp", "wcsncmp", "wcscpy",
    "wcsncpy", "wcscat", "wcsncat", "wmemchr", "wmemcmp", "wmemcpy",
    "wmemmove", "wmemset",
))

# Flags shared by the game and the XDK-facing half of the platform layer.
# They reproduce the MSVC/Xbox ABI the source was written against:
#  - 16-bit wchar_t (UTF-16 strings in tag data and saved games),
#  - MSVC struct layout for 64-bit members (-malign-double),
#  - __declspec, __int64 and calling conventions,
#  - C89 with tentative definitions shared between units (-fcommon),
#  - small structures and unions returned in EAX:EDX, as Win32 does
#    (hs_runtime.c calls union-returning converters through pointers typed
#    as returning long),
#  - no optimisations that assume the absence of MSVC-tolerated UB.
# (the target, first in LINUX_ABI_FLAGS and POSIX_FLAGS)
LINUX_TARGET_FLAGS = ["--target=i686-linux-gnu", "-m32"]
LINUX_ABI_FLAGS = [
    *LINUX_TARGET_FLAGS,
    "-fms-extensions",
    "-fshort-wchar",
    "-malign-double",
    "-fcommon",
    "-fno-pic",
    "-fno-strict-aliasing",
    "-fwrapv",
    "-fno-delete-null-pointer-checks",
    "-freg-struct-return",
    # the game keeps EBP frames (MSVC /Oy-): get_return_eip and the stack
    # walker follow the frame chain
    "-fno-omit-frame-pointer",
    # the same floating point results on every port (every machine in a
    # system link game simulates it from the same inputs): no
    # fused multiply-adds, which -march=native and ARM64 would otherwise
    # emit (port/include/halo_math.h)
    "-ffp-contract=off",
    OPTIMISATION,
    "-g",
    *NO_BUILTIN_WCS_FLAGS,
]

# C89 flags shared by the game sources across every port. Linux, Android and
# the web also pass -D__STRICT_ANSI__ so POSIX names (random, strnlen, ...)
# cannot collide with the game's own declarations.
GAME_BASE_FLAGS = [
    "-std=gnu89",
    "-w",
    "-Wno-error=incompatible-pointer-types",
    "-Wno-error=incompatible-function-pointer-types",
    "-Wno-error=int-conversion",
    "-Wno-error=implicit-function-declaration",
    "-Wno-error=implicit-int",
    "-Wno-error=return-type",
]
GAME_FLAGS = ["-std=gnu89", "-D__STRICT_ANSI__", *GAME_BASE_FLAGS[1:]]

# the TOML parser the platform layer reads config.toml with (port_config.c)
TOML_DIR = Path("port/third_party/tomlc17")
EXPAT_DIR = Path("port/third_party/expat")
EXPAT_SOURCES = ("xmlparse.c", "xmlrole.c", "xmltok.c")
KCP_DIR = Path("port/third_party/kcp")
# Link Profile's QR code (port/linux/src/browser.c)
QRCODEGEN_DIR = Path("port/third_party/qrcodegen")
MONOCYPHER_DIR = Path("port/third_party/monocypher")
MONOCYPHER_SOURCES = ("monocypher.c", "monocypher-ed25519.c")
MUSL_MATH_DIR = Path("port/third_party/musl-math")
# the port's zlib (port/third_party/zlib/zlib_prefixed.h): what inflates and
# deflates the maps, the menus' and the HUD's PNGs, updates and compressed map
# transfers, instead of the game's own 1.1.3 (its names prefixed z_)
ZLIB_DIR = Path("port/third_party/zlib")
ZLIB_SOURCES = ("adler32.c", "crc32.c", "deflate.c", "inffast.c", "inflate.c", "inftrees.c", "trees.c", "uncompr.c",
                "zutil.c")
# (its names prefixed, and the one Z_PREFIX leaves, its error messages, which
# the game's zlib names the same)
ZLIB_DEFINES = ("-DZ_PREFIX", "-Dz_errmsg=z_port_errmsg")
THIRD_PARTY_INCLUDES = (
    f"-I{TOML_DIR}",
    f"-I{EXPAT_DIR}",
    f"-I{KCP_DIR}",
    f"-I{MONOCYPHER_DIR}",
    f"-I{ZLIB_DIR}",
)
# the self-updater's TLS (port/linux/src/posix_update.c)
MBEDTLS_DIR = Path("port/third_party/mbedtls")
STB_DIR = Path("port/third_party/stb")
# the game's data files that every build puts beside config.toml, read at
# run time rather than built into the game (rank_icons.bin:
# port/linux/game/firefight_hud.c; forge_markers.bin: Forge's,
# port/forge/src/forge_runtime_tags.c). Desktop builds copy them beside the
# game, Android's and the PS5's hosts copy theirs there at each start,
# the Switch's deploy and updater do, and the web page writes them into its
# private storage (port/web/site/app.js's GAME_FILES)
GAME_DATA_FILES = [Path("port/assets/firefight/rank_icons.bin"),
                   # (Forge's objective markers' meshes: port/forge/src/forge_runtime_tags.c)
                   Path("port/assets/forge/forge_markers.bin"),
                   # (the game's props, Firefight's and Forge's: tools/prop_assets.py,
                   # port/linux/src/port_tag_profiles.c's port_tag_profiles_props_open)
                   Path("port/assets/props/tag_props.bin"),
                   # (FractumSeraph's map archive's categories, BROWSE MAPS' TYPE:
                   # tools/map_archive_categories.py, port/linux/src/map_archive.c)
                   Path("port/assets/map_archive/map_categories.txt")]
# internet play's UPnP (port/linux/src/posix_upnp.c)
MINIUPNPC_DIR = Path("port/third_party/miniupnpc")
# miniupnpc's own build's definitions (its Makefile), and a static library
MINIUPNPC_DEFINES = ["-DMINIUPNP_STATICLIB", "-DMINIUPNPC_SET_SOCKET_TIMEOUT", "-DMINIUPNPC_GET_SRC_ADDR",
                     "-D_BSD_SOURCE", "-D_DEFAULT_SOURCE"]


def mbedtls_sources() -> List[Path]:
    """Mbed TLS's library sources (port/third_party/mbedtls/library)"""
    return sorted((MBEDTLS_DIR / "library").glob("*.c"))


def miniupnpc_sources() -> List[Path]:
    """miniupnpc's library sources (port/third_party/miniupnpc/src)"""
    return sorted((MINIUPNPC_DIR / "src").glob("*.c"))


def build_repository() -> str:
    """the GitHub repository a build is made from, owner/name, which a client
    tells the servers it joins (network_distributed.c): CI's
    GITHUB_REPOSITORY, else the checkout's origin remote's (its credentials
    left out: only the owner and the name are kept), else none"""
    repository = os.environ.get("GITHUB_REPOSITORY", "")
    if not repository:
        try:
            url = subprocess.run(["git", "remote", "get-url", "origin"], capture_output=True, text=True,
                                 timeout=10, check=False).stdout.strip()
        except (OSError, subprocess.SubprocessError):
            url = ""
        found = re.search(r"github\.com[:/]+([A-Za-z0-9_.-]+/[A-Za-z0-9_.-]+?)(?:\.git)?/*$", url)
        repository = found.group(1) if found else ""
    return repository if re.fullmatch(r"[A-Za-z0-9_.-]{1,39}/[A-Za-z0-9_.-]{1,100}", repository) else ""


def updater_defines(release: bool) -> str:
    """the version's defines (port/linux/src/updater.c, the self-updater, has
    them, and gives the version to the rest): the version (tools/version.py),
    whether this build is a release's (only those look for updates), its
    configuration and the repository it is made from (build_repository); and the channel and commit (build_identity.c)"""
    flavor = "release" if release else "debug"
    return (f'-DHALO_VERSION=\\"{version()}\\" -DHALO_RELEASE_BUILD={int(release_build())} '
            f'-DHALO_BUILD_FLAVOR=\\"{flavor}\\" {identity_defines()} '
            f'-DHALO_BUILD_REPOSITORY=\\"{build_repository()}\\"')

def configuration_defines(sln: Any) -> List[str]:
    """what configure.py's options define for every unit of a native build:
    --release (no assertions), --profile (the profiling build's recording,
    port/linux/src/profile_trace.c)"""
    defines = []
    if getattr(sln, "port_release", False):
        defines.append("-DHALO_RELEASE")
    if getattr(sln, "port_profile", False):
        defines.append("-DHALO_PROFILE")
    return defines


def check_profile_options(profile: bool, pgo: str) -> None:
    """A profiling build is optimised with the committed profiles or none:
    trained, a profile would record the profiling code's own paths."""
    if profile and pgo == "train":
        raise ValueError("--profile cannot be used with --pgo=train: train profiles with a normal build")


PLATFORM_WARNING_FLAGS = [
    "-Wall",
    "-Wno-unused-function",
    "-Wno-unknown-pragmas",
    "-Wno-microsoft-anon-tag",
    "-Wno-pragma-pack",
    "-Wno-ignored-attributes",
    "-Wno-duplicate-decl-specifier",
    "-Wno-missing-braces",
    "-Wno-unused-variable",
    "-Wno-ignored-pragmas",
]

PLATFORM_FLAGS = [
    "-std=gnu11",
    "-D_GNU_SOURCE",
    "-DHALO_LINUX_PLATFORM_LAYER",
    *PLATFORM_WARNING_FLAGS,
]

# Platform files named posix_*.c talk to glibc only. They are built with the
# host's native ABI (no -malign-double, no 16-bit wchar_t, no XDK headers) so
# glibc structures such as struct stat have their real layout.
POSIX_FLAGS = [
    *LINUX_TARGET_FLAGS,
    "-std=gnu11",
    "-D_GNU_SOURCE",
    "-D_FILE_OFFSET_BITS=64",
    "-fno-pic",
    OPTIMISATION,
    "-g",
    "-Wall",
]

# Units compiled with a profile (-fprofile-use) that does not quite match
# them: new or changed functions simply go without.
PROFILE_USE_FLAGS = [
    "-Wno-profile-instr-unprofiled",
    "-Wno-profile-instr-out-of-date",
    "-Wno-profile-instr-missing",
    "-Wno-backend-plugin",
]


# voice chat's codec (port/third_party/opus; network_voice.c): the
# floating-point library in plain C, its files as sources.txt lists them
OPUS_DIR = Path("port/third_party/opus")
# FFmpeg (LGPL) decodes the movies, which the port has no decoder for
# (bink_ffmpeg.c implements the SDK's own entry points behind it, and
# bink_null.c keeps the stubs). The build brings its own, for this target and
# against the build's own system root, rather than taking the build machine's:
# the game is 32-bit code and the build machine's FFmpeg is usually not, a
# build meant to run on older systems must not take the build machine's glibc
# either, and -- the reason this is not optional -- a library called from the
# game's own units has to share their ABI, which a system's FFmpeg does not
# (av_guess_frame_rate returns a structure by value, and with -freg-struct-return
# on one side only it comes back wrong).
FFMPEG_LIBS = ["libavformat", "libavcodec", "libswscale", "libswresample", "libavutil"]

# (the ones of the game's own flags that FFmpeg has to see too)
FFMPEG_ABI_FLAGS = [
    "-fshort-wchar", "-malign-double", "-fcommon", "-fno-pic", "-fno-strict-aliasing",
    "-fwrapv", "-fno-delete-null-pointer-checks", "-freg-struct-return", "-ffp-contract=off",
]

def ffmpeg_build(n: Writer, name: str, root: Path, cc: str, target_os: str, arch: str,
                 target: Sequence[str], abi: Sequence[str] = (), sysroot: Optional[Path] = None,
                 sysroot_stamp: Optional[Path] = None, group: bool = True
                 ) -> Tuple[List[str], List[str], Path, List[Path]]:
    """The movies' FFmpeg for one target, built in root (tools/ffmpeg_build.py).
    Returns its compiler flags, its libraries, the stamp the units wait for, and
    the libraries themselves (which the link waits for). The 64-bit builds and
    macOS's take it too (tools/lp64_build.py)."""
    archives = [root / "build" / library / f"{library}.a" for library in FFMPEG_LIBS]
    stamp = root / "ffmpeg.stamp"
    n.rule(
        name=f"{name}_ffmpeg",
        command=(f"$python {Path('tools/ffmpeg_build.py')} {root} --target-os {target_os} --arch {arch} "
                 f"--cc {cc} --target \"{' '.join(target)}\" --flags \"{' '.join(abi)}\""
                 + (f" --sysroot {sysroot}" if sysroot else "")),
        description=f"{name.upper()} FFMPEG (the movies' decoder)",
        restat=True,
        pool="console",
    )
    n.build(outputs=[*archives, stamp], rule=f"{name}_ffmpeg",
            implicit=[Path("tools/ffmpeg_build.py"), *([sysroot_stamp] if sysroot_stamp else [])])
    # (the sources include FFmpeg's headers, the generated ones among them)
    cflags = ["-DHALO_BINK_FFMPEG", f"-I{root / 'src'}", f"-I{root / 'build'}"]
    # (FFmpeg's libraries call each other's symbols: the group is what a static
    # link needs to resolve them in one pass; Apple's linker needs none)
    link = ([str(archive) for archive in archives] if not group
            else ["-Wl,--start-group", *[str(archive) for archive in archives], "-Wl,--end-group"])
    return cflags, link, stamp, archives


def linux_ffmpeg(n: Writer, build_dir: Path, cc: str, sysroot: Path, sysroot_stamp: Path
                 ) -> Tuple[List[str], List[str], Path, List[Path]]:
    """The 32-bit build's FFmpeg, with the port's ABI and against its system root"""
    return ffmpeg_build(n, "linux", build_dir / "ffmpeg", cc, "linux", "x86",
                        ["--target=i686-linux-gnu", "-m32"], FFMPEG_ABI_FLAGS, sysroot, sysroot_stamp)


OPUS_DEFINES = ("-DOPUS_BUILD", "-DVAR_ARRAYS", "-DHAVE_LRINTF", "-DHAVE_LRINT")


def opus_sources() -> List[Path]:
    """Opus's library sources (port/third_party/opus/sources.txt)"""
    return [OPUS_DIR / line.strip() for line in (OPUS_DIR / "sources.txt").read_text().splitlines() if line.strip()]


def opus_cflags(abi: str) -> str:
    """the flags Opus's sources build with, on the platform layer's ABI"""
    return " ".join([abi, "-std=gnu11", "-O2", *OPUS_DEFINES, *(f"-I{OPUS_DIR / name}" for name in
                                                            ("include", "celt", "silk", "silk/float")), "-w"])


def musl_math_sources() -> List[Path]:
    """musl's maths functions the game uses (port/third_party/musl-math)"""
    return sorted((MUSL_MATH_DIR / "src").glob("*.c"))


def musl_math_cflags(abi: str) -> str:
    """their flags: the game's ABI, and the headers standing in for musl's"""
    return " ".join([abi, "-std=gnu11", "-w", f"-I{MUSL_MATH_DIR}/include",
                     f"-include {MUSL_MATH_DIR}/include/libm.h"])


# Halo PC's maps: Custom Edition's (maps_ce/<name>.map, played as
# <name>@ce), HaloMD's (maps_md/<name>.map, <name>@md) and Halo PC retail's
# (maps_pc/<name>.map, <name>@pc): the port code of
# source/cache, sound, interface and text and port/linux/game/ce_*.c
# (HALO_CUSTOM_EDITION). Every build has them: Linux here (32-bit and
# 64-bit) and the dedicated server, macOS (lp64_build.py), Windows (32-bit
# and 64-bit: windows_build.py) and Android (android_build.py). Only the
# Xbox builds (Warthog) do not. With them the port's own menus' map list
# and map packs' Xbox maps (maps_cex/<name>.map, <name>@cex:
# port/linux/game/ui_map_list.c, map_packs.c; HALO_MAP_LIST), which the
# original Xbox's build has too (port/xbox/build.py).
CUSTOM_EDITION_DEFINES = ["-DHALO_CUSTOM_EDITION", "-DHALO_MAP_LIST"]


def game_browser_defines(sln: Any) -> List[str]:
    """configure.py --game-browser: the game list and server browser
    (port/linux/src/browser.c), on unless --no-game-browser"""
    defines = ["-DHALO_GAME_BROWSER"] if getattr(sln, "game_browser", False) else []
    # configure.py --console-limits: the console's network and object limits
    # (port/linux/include/halo_port_limits.h), to test its side of cross-play
    # on the desktop; never a build to ship
    if getattr(sln, "console_limits", False):
        defines.append("-DHALO_CONSOLE_LIMITS")
    return defines
def common_third_party_objects(abi: str, expat_sources: Sequence[str] = EXPAT_SOURCES) -> List[Tuple[Path, str]]:
    """third-party libraries built directly with the platform layer's ABI
    (tomlc17, expat, kcp, opus, monocypher, zlib, musl-math)"""
    plain = " ".join([abi, "-std=gnu11", "-w"])
    expat = " ".join([abi, "-std=gnu11", f"-I{EXPAT_DIR}", "-w"])
    zlib = " ".join([abi, "-std=gnu11", *ZLIB_DEFINES, "-w"])
    opus = opus_cflags(abi)
    musl = musl_math_cflags(abi)
    return [
        (TOML_DIR / "tomlc17.c", plain),
        *((EXPAT_DIR / name, expat) for name in expat_sources),
        (KCP_DIR / "ikcp.c", plain),
        *((source, opus) for source in opus_sources()),
        *((MONOCYPHER_DIR / name, plain) for name in MONOCYPHER_SOURCES),
        *((ZLIB_DIR / name, zlib) for name in ZLIB_SOURCES),
        *((source, musl) for source in musl_math_sources()),
    ]


def march_flag(sln: Any) -> str:
    """The instruction set of the native x86 builds: this machine's
    (-march=native, the default), or with configure.py --portable the
    baseline every x86-64 processor has (SSE2), for builds that run on other
    computers. The game stays 32-bit code either way."""
    return "-march=x86-64" if getattr(sln, "port_portable", False) else "-march=native"


# The portable build (configure.py --portable, as tools/ci_build.py builds)
# starts on other Linux systems than the one that built it, the Steam Deck's
# among them: it is compiled and linked against Debian 11's glibc 2.31, not
# the build machine's (an executable asks for the glibc version it was built
# with, or older), and it brings its own SDL3, libSDL3.so.0 beside the
# executable, which finds it there (an rpath of $ORIGIN), as few
# distributions have a 32-bit SDL3. tools/linux_sysroot.py downloads the
# system root and SDL's source, and tools/linux_sysroot.cmake builds SDL
# against it.
SYSROOT_SCRIPT = Path("tools/linux_sysroot.py")
SYSROOT_TOOLCHAIN = Path("tools/linux_sysroot.cmake")
# SDL's options: what it would build on a desktop distribution, its X11,
# Wayland (with libdecor's window decorations, which GNOME's Wayland asks
# for), PipeWire, PulseAudio, ALSA and libusb loaded when it starts
# (dlopen; without libusb, a Switch 2 controller on USB is never started, so
# it sends no input), less what needs libraries the system root does not have
# and the game does not use (KMS/DRM without a desktop, input methods, JACK,
# sndio, io_uring) and SDL's own tests
SDL_OPTIONS = [
    "-DCMAKE_BUILD_TYPE=Release", "-DSDL_SHARED=ON", "-DSDL_STATIC=OFF", "-DSDL_TEST_LIBRARY=OFF",
    "-DSDL_TESTS=OFF", "-DSDL_EXAMPLES=OFF", "-DSDL_KMSDRM=OFF", "-DSDL_WAYLAND_LIBDECOR=ON",
    "-DSDL_WAYLAND_LIBDECOR_SHARED=ON", "-DSDL_IBUS=OFF", "-DSDL_HIDAPI_LIBUSB=ON",
    "-DSDL_HIDAPI_LIBUSB_SHARED=ON", "-DSDL_JACK=OFF", "-DSDL_SNDIO=OFF", "-DSDL_LIBURING=OFF", "-DSDL_FRIBIDI=OFF", "-DSDL_LIBTHAI=OFF", "-DSDL_X11_XTEST=OFF",
]
# (the linker's options for the executable that loads the SDL beside it:
# DT_RPATH rather than DT_RUNPATH, as it comes before LD_LIBRARY_PATH, which
# Steam sets for the games it starts, so that the SDL beside the executable
# is the one loaded, whatever other SDL that path holds)
SDL_RPATH_LDFLAGS = ["'-Wl,-rpath,$$ORIGIN'", "-Wl,--disable-new-dtags"]


def sdl3_rule(n: Writer, sln: Any, *, name: str, description: str, source: Path, sdl_build: Path, log_dir: Path,
              cc: str, cmake_args: Sequence[str] = (), check: str = "") -> None:
    """The rule that builds SDL3 from source into sdl_build, as the builds
    that bring their own libSDL3.so.0 do (the portable build, and the
    desktop guest builds of tools/linux_guest_build.py): with SDL_OPTIONS
    and the --compiler-launcher, CMake's cmake_args (a toolchain file, say),
    its logs in log_dir, and then check, a command that stops the build if
    SDL lacks what it needs."""
    launcher = getattr(sln, "compiler_launcher", None)
    options = SDL_OPTIONS + ([f"-DCMAKE_C_COMPILER_LAUNCHER={launcher}"] if launcher else [])
    n.rule(
        name=name,
        # (SDL's build takes the system root's include folders from
        # pkg-config, which splits a path at its spaces: a checkout in a folder
        # with a space in its name is said, rather than failing deep in SDL)
        command=(f"case \"$$PWD\" in *\" \"*) echo \"SDL3: the portable build cannot be made in a folder "
                 f"whose path has a space ($$PWD): move the checkout\" >&2; exit 1;; esac && "
                 f"cmake -S {source} -B {sdl_build} -G Ninja --fresh "
                 + "".join(f"{argument} " for argument in cmake_args)
                 + f"-DCMAKE_C_COMPILER={cc} {' '.join(options)} > {log_dir}/sdl3-configure.log && "
                 f"ninja -C {sdl_build} > {log_dir}/sdl3-build.log"
                 + (f" && {check}" if check else "")),
        description=description,
        pool="console",
        restat=True,
    )


def macos_sdl_args() -> List[str]:
    """CMake's arguments for the portable SDL3 on macOS: Homebrew's ld.lld
    (tools/linux_sysroot.cmake's HALO_LD) and the wayland-scanner of
    tools/macos_toolchain.py, which the PATH may not have; nothing elsewhere"""
    args = []
    lld = ld_lld()
    if lld:
        args.append(f"\"-DHALO_LD={lld}\"")
    scanner = wayland_scanner()
    if scanner:
        args.append(f"\"-DWAYLAND_SCANNER={scanner}\"")
    return args


@dataclass
class PortableSdl:
    """A portable build's system root and SDL3 (portable_sdl)."""
    # the compiler's flags and the linker's
    cflags: List[str]
    ldflags: List[str]
    # what every unit waits for (the system root's stamp)
    stamp: Path
    # the libSDL3.so.0 the executable links to, and SDL's license (which
    # the release carries beside it)
    libsdl: Path
    license: Path


def linux_sysroot(n: Writer, build_dir: Path, name: str = "linux", arch: str = "i386"
                  ) -> Tuple[Path, Path]:
    """The build's system root (Debian 11, tools/linux_sysroot.py): its stamp
    and its folder. The portable build draws against it, and the movies' FFmpeg
    is built against it whichever build this is."""
    third_party = build_dir / "third_party"
    sysroot = third_party / "sysroot"
    stamp = third_party / "stamp"
    label = name.upper()
    n.rule(
        name=f"{name}_sysroot",
        # (AE: Arena Evolved's tools/linux_sysroot.py makes the i386 root only; its
        # 64-bit portable build is tools/linux64_portable_deps.py's)
        command=f"$python {SYSROOT_SCRIPT} {third_party}" if arch == "i386" else
        f"$python {SYSROOT_SCRIPT} --arch {arch} {third_party}",
        description=f"{label} SYSROOT (Debian 11 {arch}, SDL3 source)",
        restat=True,
    )
    sdl_license_source = third_party / "SDL3" / "LICENSE.txt"
    n.build(outputs=stamp, rule=f"{name}_sysroot", implicit=[SYSROOT_SCRIPT],
            implicit_outputs=[sdl_license_source])
    return stamp, sysroot


def portable_sdl(n: Writer, sln: Any, build_dir: Path, cc: str, sysroot: Path, stamp: Path,
                 name: str = "linux", arch: str = "i386",
                 toolchain: Path = SYSROOT_TOOLCHAIN) -> PortableSdl:
    """The portable build's SDL3, in build_dir, with rules named for the build
    (linux, linux64) and its ``{name}_copy`` rule. The system root it draws
    against comes from linux_sysroot()."""
    third_party = build_dir / "third_party"
    sdl_source = third_party / "SDL3"
    sdl_build = build_dir / "sdl3-build"
    libsdl = sdl_build / "libSDL3.so.0"
    label = name.upper()
    # (and SDL's license, which the release carries; linux_sysroot() declares it as an output of the stamp)
    sdl_license_source = sdl_source / "LICENSE.txt"
    sdl3_rule(n, sln, name="linux_sdl3", description="LINUX SDL3", source=sdl_source, sdl_build=sdl_build,
              log_dir=build_dir, cc=cc,
              cmake_args=[f"\"-DCMAKE_TOOLCHAIN_FILE=$$PWD/{SYSROOT_TOOLCHAIN}\"", f"\"-DHALO_SYSROOT=$$PWD/{sysroot}\"",
                          *macos_sdl_args()],
              check=(f"$python {SYSROOT_SCRIPT} --check-sdl "
                     f"{sdl_build}/include-config-release/build_config/SDL_build_config.h"))
    n.build(outputs=libsdl, rule="linux_sdl3", implicit=[stamp, SYSROOT_TOOLCHAIN])
    cflags = [f"--sysroot={quote_path(sysroot)}", f"-isystem {quote_path(sdl_source / 'include')}"]
    ldflags = [f"--sysroot={quote_path(sysroot)}", f"-L{quote_path(sdl_build)}", *SDL_RPATH_LDFLAGS]
    # (on macOS, Homebrew's lld by its path: clang would otherwise reach
    # Apple's ld, which links no Linux executable)
    lld = ld_lld()
    if lld:
        ldflags.append(f"--ld-path={quote_path(lld)}")
    sdl_license = build_dir / "SDL3-LICENSE.txt"
    n.build(outputs=sdl_license, rule=f"{name}_copy", inputs=sdl_license_source)
    return PortableSdl(cflags, ldflags, stamp, libsdl, sdl_license)


def lto_mode(sln: Any) -> str:
    """full, thin or off (configure.py --lto)"""
    return getattr(sln, "port_lto", "full")


def lto_flags(sln: Any, cache_dir: Path) -> Tuple[List[str], List[str]]:
    """compiler and linker flags for link-time optimisation with lld"""
    mode = lto_mode(sln)
    if mode == "off":
        return [], []
    flag = "-flto=thin" if mode == "thin" else "-flto=full"
    ldflags = [flag, "-fuse-ld=lld", OPTIMISATION]
    if mode == "thin":
        ldflags.append(f"-Wl,--thinlto-cache-dir={quote_path(cache_dir)}")
    return [flag], ldflags


# Profiles recorded by playing the game (tools/pgo_train.py), kept in the
# repository so that every build is optimised with them. They are in the
# format of this LLVM version, which older compilers cannot read.
PGO_DIR = Path("pgo")
LINUX_PROFILE = PGO_DIR / "halo_linux.profdata"
WINDOWS_PROFILE = PGO_DIR / "halo_windows.profdata"
PROFILE_LLVM_MAJOR = 22

_clang_majors: Dict[str, Optional[int]] = {}


def clang_major(cc: str) -> Optional[int]:
    """the major version of the clang named cc, or None if unknown"""
    if cc not in _clang_majors:
        try:
            output = subprocess.run([cc, "--version"], capture_output=True, text=True, check=False).stdout
            match = re.search(r"clang version (\d+)", output)
            _clang_majors[cc] = int(match.group(1)) if match else None
        except OSError:
            _clang_majors[cc] = None
    return _clang_majors[cc]


def pgo_mode(sln: Any) -> str:
    """use, train or off (configure.py --pgo)"""
    return getattr(sln, "port_pgo", "use")


def pgo_profile(sln: Any, own: Optional[Path], others: Sequence[Path], cc: str) -> Optional[Path]:
    """The profile a native build is optimised with: --pgo-profile's; with
    --pgo=train, the build's own profile (trained if it is missing);
    otherwise the first committed profile there is, its own first. None with
    --pgo=off, or when cc is too old to read the profiles."""
    explicit = getattr(sln, "port_pgo_profile", None)
    if explicit:
        return explicit
    mode = pgo_mode(sln)
    if mode == "off":
        return None
    major = clang_major(cc)
    if major is not None and major < PROFILE_LLVM_MAJOR:
        print(f"{cc} is clang {major}; the profiles in {PGO_DIR} need clang {PROFILE_LLVM_MAJOR}: "
              "building without profile-guided optimisation", file=sys.stderr)
        return None
    if mode == "train" and own is not None:
        return own
    for profile in ([own] if own else []) + list(others):
        if profile.is_file():
            return profile
    return None


def profile_use_flags(profile: Any) -> List[str]:
    return [f"-fprofile-use={quote_path(profile)}", *PROFILE_USE_FLAGS] if profile else []


def _load_port_config() -> Dict[str, Any]:
    with open(PORT_CONFIG, "r", encoding="utf-8") as f:
        return json.load(f)


def linux_configure_inputs() -> List[Path]:
    """Files whose change must re-run configure.py."""
    if not PORT_CONFIG.is_file():
        return [Path(__file__)]
    # (the folders of the game's sources, so that adding or removing one
    # re-runs it)
    game_folders = sorted({source.parent for source in game_sources(_load_port_config())})
    return [PORT_CONFIG, Path(__file__), Path(__file__).with_name("macos_toolchain.py"), PORT_DIR / "src",
            PORT_DIR / "game", XDK_INCLUDE, *game_folders,
            *hud_configure_inputs()]


def _quote(path: Any) -> str:
    text = str(path).replace(os.sep, "/")
    return f'"{text}"' if " " in text else text


@dataclass
class Linux32Units:
    """What the 32-bit units are built for: `ninja linux` (the defaults) or
    the 32-bit dedicated server (tools/server_build.py)."""
    sln: Any
    config: Dict[str, Any]
    # the game list and the dedicated server (HALO_GAME_BROWSER)
    game_browser: bool
    semantics_header: Path
    platform_semantics_header: Path
    embedded_assets: List[Path]
    # the compile rule
    rule: str = "linux_cc"
    # the target, in place of LINUX_ABI_FLAGS's and POSIX_FLAGS's first two
    target_flags: List[str] = field(default_factory=lambda: list(LINUX_TARGET_FLAGS))
    # more flags for every unit (after the ABI's)
    extra_flags: List[str] = field(default_factory=list)
    # platform units left out ("port/linux/src/name.c")
    excluded: Set[str] = field(default_factory=set)
    # more platform units, with the platform layer's flags (after port/linux/src's)
    platform_sources: List[Path] = field(default_factory=list)
    # more units with the host's ABI, as posix_*.c (after the platform units)
    native_sources: List[Path] = field(default_factory=list)
    # (the movies' FFmpeg: its compiler flags and its libraries, for the build
    # that brings it; the dedicated server leaves both empty and keeps the
    # stubs, since it shows no movies)
    ffmpeg: Tuple[List[str], List[str]] = ([], [])
    # include flags for the platform and host-ABI units (SDL's headers)
    include_flags: List[str] = field(default_factory=list)
    # the portable build's system root (portable_sdl): its flags for every
    # unit, after the processor's, and what its units wait for
    sysroot_flags: List[str] = field(default_factory=list)
    sysroot_inputs: List[Path] = field(default_factory=list)


def _retarget(flags: List[str], target_flags: List[str]) -> List[str]:
    """flags (LINUX_ABI_FLAGS or POSIX_FLAGS) for another target"""
    assert flags[:len(LINUX_TARGET_FLAGS)] == LINUX_TARGET_FLAGS
    return [*target_flags, *flags[len(LINUX_TARGET_FLAGS):]]


def linux32_objects(n: Writer, units: Linux32Units, obj_dir: Path, extra_cflags: List[str],
                    implicit_inputs: List[Path], tool_units: bool = False) -> List[Path]:
    """the 32-bit units' objects, in link order, with the given extra flags
    (and with tool_units, the units only host tools link compiled too, but
    left out of the list: tool_only_game_sources)"""
    sln = units.sln
    config = units.config
    prefix_header = PORT_DIR / "include" / "halo_linux_prefix.h"
    semantics_header = units.semantics_header
    platform_semantics_header = units.platform_semantics_header
    browser_defines = ["-DHALO_GAME_BROWSER"] if units.game_browser else []
    # (a debug build checks its stack frames, and stops at the first one
    # overrun, as it stops at the first failed assertion; a release build
    # does not, so that an overrun nobody has met cannot end a game)
    target = [march_flag(sln), *units.sysroot_flags]
    abi = " ".join(_retarget(LINUX_ABI_FLAGS, units.target_flags) + target + configuration_defines(sln)
                   + ([] if getattr(sln, "port_release", False) else ["-fstack-protector-strong"])
                   + browser_defines + CUSTOM_EDITION_DEFINES + units.extra_flags
                   + units.ffmpeg[0])
    port_include = PORT_DIR / "include"
    sdk_flags = f"-idirafter {XDK_INCLUDE}"
    posix_flags = _retarget(POSIX_FLAGS, units.target_flags)
    extra = " ".join(extra_cflags)
    # the posix_* units have glibc's 32-bit wchar_t, and LLVM will not
    # optimise them together with code that has a 16-bit one: they stay
    # native objects
    posix_extra = " ".join(flag for flag in extra_cflags if not flag.startswith("-flto"))
    objects: List[Path] = []

    def add_object(source: Path, cflags: str, posix: bool = False, link: bool = True) -> None:
        obj = obj_dir / source.with_suffix(".o")
        if link:
            objects.append(obj)
        n.build(
            outputs=obj,
            rule=units.rule,
            inputs=source,
            # (the SDK declarations are system headers, which the depfile
            # leaves out)
            implicit=[*xdk_headers(), prefix_header, semantics_header, platform_semantics_header,
                      *units.sysroot_inputs, *implicit_inputs],
            variables={"cflags": f"{cflags} {posix_extra if posix else extra}"},
        )

    game_cflags = " ".join([
        abi,
        " ".join(GAME_FLAGS),
        f"-include {prefix_header}",
        f"-include {semantics_header}",
        f"-I{port_include}",
        # the headers of the port's own game units (port/linux/game), for
        # the game sources that call them
        f"-iquote {Path(config['game_sources'])}",
        game_defines_and_includes(config),
        sdk_flags,
    ])
    for source in game_sources(config):
        add_object(source, game_cflags)
    # Port-specific units that must see the game exactly as its own
    # sources do (port/linux/game).
    for source in port_game_sources(config):
        add_object(source, game_cflags)
    # (Arena Evolved) the host tools' own game units, compiled as the game's
    if tool_units:
        for source in tool_only_game_sources(config):
            add_object(source, game_cflags, link=False)
    # the dedicated server's director, with the game browser (server/)
    if units.game_browser:
        for source in sorted(Path("server/src").glob("*.c")):
            add_object(source, game_cflags)

    platform_dir = Path(config["platform_sources"])
    platform_cflags = " ".join([
        abi,
        " ".join(PLATFORM_FLAGS),
        f"-include {prefix_header}",
        f"-include {platform_semantics_header}",
        f"-I{platform_dir}",
        f"-I{port_include}",
        f"-I{TOML_DIR}",
        f"-I{EXPAT_DIR}",
        f"-I{KCP_DIR}",
        f"-I{QRCODEGEN_DIR}",
        f"-I{MONOCYPHER_DIR}",
        f"-I{ZLIB_DIR}",
        "-Isource -Isource/cseries",
        sdk_flags,
        *units.include_flags,
    ])
    posix_cflags = " ".join(posix_flags + target + [f"-I{platform_dir}"] + browser_defines
                            + units.extra_flags + units.include_flags)
    # (with Mbed TLS's own locks, as built from its unchanged config by
    # these defines: on Linux the self-updater's thread (posix_update.c)
    # and internet play's (posix_dtls.c) both use it, and two threads
    # setting up its PSA crypto or drawing on its random generator at
    # once crashed it; the other builds use it on one thread: OpenCE build-242)
    mbedtls_include = f"-I{MBEDTLS_DIR / 'include'} -DMBEDTLS_THREADING_C -DMBEDTLS_THREADING_PTHREAD"
    for source in sorted(platform_dir.glob("*.c")):
        if source.as_posix() in units.excluded:
            continue
        if source.name in ("posix_update.c", "posix_browser.c", "posix_dtls.c", "posix_tls.c"):
            add_object(source, f"{posix_cflags} {mbedtls_include}", posix=True)
        elif source.name == "posix_upnp.c":
            add_object(source, f"{posix_cflags} -I{MINIUPNPC_DIR / 'include'} -DMINIUPNP_STATICLIB", posix=True)
        elif source.name == "posix_ui_font.c":
            # (the overlay's fonts: stb_truetype; their data, tools/embed_assets.py --fonts)
            add_object(source, f"{posix_cflags} -I{STB_DIR}", posix=True)
        elif source.name.startswith("posix_"):
            add_object(source, posix_cflags, posix=True)
        elif source.name in VERSION_SOURCES or source.name == "server_mode.c":
            add_object(source, f"{platform_cflags} {updater_defines(getattr(sln, 'port_release', False))}")
        else:
            add_object(source, platform_cflags)
    # (the dedicated server's own: tools/server_build.py)
    for source in units.platform_sources:
        add_object(source, f"{platform_cflags} {updater_defines(getattr(sln, 'port_release', False))}")
    for source in units.embedded_assets:
        add_object(source, platform_cflags)
    for source in units.native_sources:
        add_object(source, posix_cflags, posix=True)
    # the self-updater's TLS (port/third_party/mbedtls), with the host's
    # ABI as the posix_*.c that use it (and no loop turned into glibc's
    # wcslen, which linux_link_check.py rejects: the game's wchar_t is
    # 16-bit)
    for source in sorted((MBEDTLS_DIR / "library").glob("*.c")):
        add_object(source, " ".join(posix_flags + target + [mbedtls_include,
                                                   f"-I{MBEDTLS_DIR / 'library'}", "-fno-builtin-wcslen",
                                                   "-w"]), posix=True)
    # internet play's UPnP (port/third_party/miniupnpc), with the host's
    # ABI as posix_upnp.c, which uses it
    for source in miniupnpc_sources():
        add_object(source, " ".join(posix_flags + target + [*MINIUPNPC_DEFINES,
                                                   f"-I{MINIUPNPC_DIR / 'include'}", f"-I{MINIUPNPC_DIR / 'src'}",
                                                   "-fno-builtin-wcslen", "-w"]), posix=True)
    # the settings file's parser (port/third_party/tomlc17), with the
    # platform layer's ABI (its structs hold doubles) and nothing else
    add_object(TOML_DIR / "tomlc17.c", " ".join([abi, "-std=gnu11", "-w"]))
    # the menus' XML parser (port/third_party/expat; menu_files.c)
    for name in EXPAT_SOURCES:
        add_object(EXPAT_DIR / name, " ".join([abi, "-std=gnu11", f"-I{EXPAT_DIR}", "-w"]))
    # internet play's reliable streams (port/third_party/kcp; p2p.c)
    add_object(KCP_DIR / "ikcp.c", " ".join([abi, "-std=gnu11", "-w"]))
    # voice chat's codec (port/third_party/opus)
    for source in opus_sources():
        add_object(source, opus_cflags(abi))
    # Link Profile's QR code (port/third_party/qrcodegen; browser.c)
    add_object(QRCODEGEN_DIR / "qrcodegen.c", " ".join([abi, "-std=gnu11", "-w"]))
    # internet play's signatures, for public games' listings
    # (port/third_party/monocypher; p2p_crypto.c)
    for name in ("monocypher.c", "monocypher-ed25519.c"):
        add_object(MONOCYPHER_DIR / name, " ".join([abi, "-std=gnu11", "-w"]))
    # the port's zlib
    for name in ZLIB_SOURCES:
        add_object(ZLIB_DIR / name, " ".join([abi, "-std=gnu11", *ZLIB_DEFINES, "-w"]))
    # the game's sin, pow and the rest, the same on every port
    # (port/include/halo_math.h)
    for source in musl_math_sources():
        add_object(source, musl_math_cflags(abi))
    return objects


def generate_linux_build(n: Writer, sln: Any) -> None:
    if not PORT_CONFIG.is_file():
        # a checkout without the port (or a test fixture): nothing to emit
        return
    config = _load_port_config()
    build_dir: Path = sln.build_dir / "linux"
    obj_dir = build_dir / "obj"
    output = build_dir / "halo"
    # (Homebrew's LLVM on macOS: tools/macos_toolchain.py)
    cc = sln.linux_cc or default_clang()
    prefix_header = PORT_DIR / "include" / "halo_linux_prefix.h"
    semantics_header = build_dir / "halo_msvc_semantics.h"
    platform_semantics_header = build_dir / "platform_msvc_semantics.h"

    n.comment("Native Linux build (ninja linux)")
    n.variable("linux_cc", cc)
    n.rule(
        name="linux_msvc_semantics",
        command="$python tools/linux_msvc_semantics.py --output $out $scan",
        description="LINUX MSVC SEMANTICS $out",
        restat=True,
    )
    game_headers = sorted(
        p for p in Path("source").rglob("*") if p.suffix in (".c", ".h")
    )
    # The game sees its own tags and inline functions and those of the SDK
    # declarations (port/include/xdk); the platform layer only includes the
    # SDK declarations and so only needs their inline functions.
    n.build(
        outputs=semantics_header,
        rule="linux_msvc_semantics",
        implicit=[Path("tools/linux_msvc_semantics.py"), *xdk_headers(), *game_headers],
        variables={
            "scan": f"--all-inlines --tags source --inlines source --inlines {XDK_INCLUDE}"
        },
    )
    n.build(
        outputs=platform_semantics_header,
        rule="linux_msvc_semantics",
        implicit=[Path("tools/linux_msvc_semantics.py"), *xdk_headers()],
        variables={"scan": f"--inlines {XDK_INCLUDE}"},
    )
    n.rule(
        name="linux_cc",
        command=f"{compile_launcher(sln)}$linux_cc -MMD -MF $out.d $cflags -c $in -o $out",
        description="LINUX CC $out",
        depfile="$out.d",
        deps="gcc",
    )
    n.rule(
        name="linux_link",
        command=(
            "$linux_cc $ldflags -o $out @$out.rsp $libs"
            " && $python tools/linux_link_check.py $out.rsp $out"
        ),
        description="LINUX LINK $out",
        rspfile="$out.rsp",
        rspfile_content="$in_newline",
    )

    n.rule(
        name="linux_tool_link",
        command="$linux_cc $ldflags -o $out @$out.rsp",
        description="LINUX LINK $out",
        rspfile="$out.rsp",
        rspfile_content="$in_newline",
    )

    n.rule(name="linux_copy", command="cp -L $in $out", description="LINUX COPY $out")

    n.rule(
        name="linux_pgo_train",
        command="$python tools/pgo_train.py --binary $binary --work $work --output $out",
        description="LINUX PGO TRAINING: playing levels in the instrumented build",
        pool="console",
    )

    # the high-res HUD's textures (port/assets/hud; port/linux/src/hud_hires.c)
    embedded_assets = (hud_assets_build(n, "linux", build_dir / "generated" / "hud_hires_assets.c")
                       + ui_fonts_build(n, "linux", build_dir / "generated" / "ui_fonts.c", sln))
    # a dedicated server's admin page (port/assets/server_ui; port/linux/src/server_http.c)
    embedded_assets += server_ui_build(n, "linux", build_dir / "generated" / "server_ui_assets.c")

    # (the movies' FFmpeg, unless this build leaves it out: configure.py
    # --without-ffmpeg. Then the stubs build and the game skips the movies;
    # the system root is then only the portable build's)
    with_ffmpeg = getattr(sln, "with_ffmpeg", True)
    sysroot_stamp: Optional[Path] = None
    sysroot: Optional[Path] = None
    if getattr(sln, "port_portable", False) or with_ffmpeg:
        sysroot_stamp, sysroot = linux_sysroot(n, build_dir)
    ffmpeg_cflags: List[str] = []
    ffmpeg_libs: List[str] = []
    ffmpeg_inputs: List[Path] = []
    if with_ffmpeg:
        ffmpeg_cflags, ffmpeg_libs, ffmpeg_stamp, ffmpeg_archives = linux_ffmpeg(
            n, build_dir, cc, sysroot, sysroot_stamp)
        ffmpeg_inputs = [ffmpeg_stamp, *ffmpeg_archives]

    # the portable build's SDL3, or the build machine's
    sdl = (portable_sdl(n, sln, build_dir, cc, sysroot, sysroot_stamp)
           if getattr(sln, "port_portable", False) else None)
    sysroot_cflags = sdl.cflags if sdl else []
    sysroot_ldflags = sdl.ldflags if sdl else []
    # (what every unit waits for: the system root's stamp and, when this build
    # has them, the movies' FFmpeg, headers and libraries alike)
    sysroot_inputs = ([sdl.stamp] if sdl else ([sysroot_stamp] if sysroot_stamp else [])) + ffmpeg_inputs
    sdl_outputs = [build_dir / sdl.libsdl.name, sdl.license] if sdl else []
    libsdl = sdl.libsdl if sdl else None

    libs = " ".join(f"-l{lib}" for lib in config.get("libraries", []))
    libs = " ".join([libs, *ffmpeg_libs]).strip()
    units = Linux32Units(sln=sln, config=config, game_browser=getattr(sln, "game_browser", False),
                         semantics_header=semantics_header, platform_semantics_header=platform_semantics_header,
                         embedded_assets=embedded_assets, sysroot_flags=sysroot_cflags,
                         sysroot_inputs=sysroot_inputs, ffmpeg=(ffmpeg_cflags, ffmpeg_libs),
                         # configure.py --window-rebase: the memory window wherever
                         # HALO_WINDOW_BASE puts it (source/cseries/xbox_address.h), to
                         # test on the desktop what the Switch needs; never a build to ship
                         extra_flags=["-DHALO_WINDOW_REBASE"] if getattr(sln, "window_rebase", False) else [])

    def emit(obj_dir: Path, output: Path, extra_cflags: List[str], extra_ldflags: List[str],
             implicit_inputs: List[Path], validator: Optional[Path] = None) -> None:
        """the objects and the executable, with the given extra flags (and
        the tag validator alone, tools/map_validate.c, as validator)"""
        objects = linux32_objects(n, units, obj_dir, extra_cflags, implicit_inputs,
                                  tool_units=validator is not None)
        n.build(
            outputs=output,
            rule="linux_link",
            inputs=objects,
            variables={
                "ldflags": " ".join(["--target=i686-linux-gnu", "-m32", "-no-pie", "-g", *sysroot_ldflags,
                                     *extra_ldflags,
                                     # (posix_trace_marker.c's, which the GPU driver's calls must reach)
                                     *(f"-Wl,--export-dynamic-symbol={name}"
                                       for name in ("open", "open64", "openat", "openat64"))]),
                "libs": libs,
            },
            implicit=[Path("tools/linux_link_check.py"), *([libsdl] if libsdl else [])],
        )
        # (the portable build's SDL3, beside the executable)
        if libsdl is not None:
            n.build(outputs=output.parent / libsdl.name, rule="linux_copy", inputs=libsdl)

        # the tag validator (port/linux/game/tag_validate.c, tag_schema*.c)
        # alone on map files: the game's objects of it, and a program that
        # reads maps (tools/map_validate.c)
        if validator is not None:
            game_dir = Path(config["game_sources"])
            platform_dir = Path(config["platform_sources"])
            posix_cflags = " ".join(POSIX_FLAGS + [march_flag(sln), *sysroot_cflags, f"-I{platform_dir}"])
            posix_extra = " ".join(flag for flag in extra_cflags if not flag.startswith("-flto"))
            tool = Path("tools/map_validate.c")
            tool_object = obj_dir / tool.with_suffix(".o")
            n.build(
                outputs=tool_object,
                rule="linux_cc",
                inputs=tool,
                implicit=sysroot_inputs,
                # (and the build's own defines, --window-rebase's: the game's
                # objects it links were compiled with them)
                variables={"cflags": " ".join([posix_cflags, f"-I{ZLIB_DIR}", *ZLIB_DEFINES, posix_extra,
                                               *units.extra_flags])},
            )
            # (and the Custom Edition maps' loader, cache_file_formats.c)
            tool_objects = [tool_object, obj_dir / (game_dir / "tag_validate.o"),
                            obj_dir / (game_dir / "cache_file_formats.o"),
                            *(obj_dir / source.with_suffix(".o") for source in sorted(game_dir.glob("tag_schema*.c"))),
                            obj_dir / (game_dir / "ae_plane_rules.o"),  # (tag_schema_collision.c's plane rule, 0.8.0)
                            *(obj_dir / (ZLIB_DIR / name).with_suffix(".o") for name in ZLIB_SOURCES)]
            n.build(
                outputs=validator,
                rule="linux_tool_link",
                inputs=tool_objects,
                variables={"ldflags": " ".join(["--target=i686-linux-gnu", "-m32", "-no-pie", "-g", *sysroot_ldflags,
                                                *extra_ldflags])},
            )
            # (Arena Evolved) the weapon pack checker beside it: the game's
            # object of the pack reader (port/linux/game/ae_pack_format.c)
            # and a program that prints a pack (tools/ae_pack_check.c)
            pack_tool = Path("tools/ae_pack_check.c")
            pack_tool_object = obj_dir / pack_tool.with_suffix(".o")
            n.build(
                outputs=pack_tool_object,
                rule="linux_cc",
                inputs=pack_tool,
                implicit=sysroot_inputs,
                variables={"cflags": " ".join([posix_cflags, f"-I{game_dir}", posix_extra])},
            )
            n.build(
                outputs=pack_checker(validator),
                rule="linux_tool_link",
                inputs=[pack_tool_object, obj_dir / (game_dir / "ae_pack_format.o"),
                        *(obj_dir / (ZLIB_DIR / name).with_suffix(".o") for name in ZLIB_SOURCES)],
                variables={"ldflags": " ".join(["--target=i686-linux-gnu", "-m32", "-no-pie", "-g", *sysroot_ldflags,
                                                *extra_ldflags])},
            )
            # (Arena Evolved) the weapon cache checker: the same object of the
            # reader and a program that prints a cache (tools/ae_cache_check.c)
            cache_tool = Path("tools/ae_cache_check.c")
            cache_tool_object = obj_dir / cache_tool.with_suffix(".o")
            n.build(
                outputs=cache_tool_object,
                rule="linux_cc",
                inputs=cache_tool,
                implicit=sysroot_inputs,
                variables={"cflags": " ".join([posix_cflags, f"-I{game_dir}", posix_extra,
                                               "-DAE_CACHE_CHECK_SCHEMA"])},
            )
            n.build(
                outputs=cache_checker(validator),
                rule="linux_tool_link",
                inputs=[cache_tool_object, obj_dir / (game_dir / "ae_pack_format.o"),
                        obj_dir / (game_dir / "tag_validate.o"),
                        *(obj_dir / source.with_suffix(".o") for source in sorted(game_dir.glob("tag_schema*.c"))),
                        obj_dir / (game_dir / "ae_plane_rules.o"),  # (tag_schema_collision.c's plane rule, 0.8.0)
                        *(obj_dir / (ZLIB_DIR / name).with_suffix(".o") for name in ZLIB_SOURCES)],
                variables={"ldflags": " ".join(["--target=i686-linux-gnu", "-m32", "-no-pie", "-g", *sysroot_ldflags,
                                                *extra_ldflags])},
            )
            # (Arena Evolved) the weapon pack builder: the tag validator's
            # and schema's objects as map_validate links them, the pack
            # writer's and the builder's (port/linux/game/ae_pack_build.c,
            # a game unit only this tool links), and a program that reads
            # the donor and the side files (tools/ae_pack_build.c)
            builder_tool = Path("tools/ae_pack_build.c")
            builder_tool_object = obj_dir / builder_tool.with_suffix(".o")
            n.build(
                outputs=builder_tool_object,
                rule="linux_cc",
                inputs=builder_tool,
                implicit=sysroot_inputs,
                variables={"cflags": " ".join([posix_cflags, f"-I{game_dir}", f"-I{ZLIB_DIR}", *ZLIB_DEFINES,
                                               posix_extra])},
            )
            n.build(
                outputs=pack_builder(validator),
                rule="linux_tool_link",
                inputs=[builder_tool_object,
                        *(obj_dir / source.with_suffix(".o") for source in tool_only_game_sources(config)),
                        obj_dir / (game_dir / "ae_pack_format.o"), obj_dir / (game_dir / "tag_validate.o"),
                        *(obj_dir / source.with_suffix(".o") for source in sorted(game_dir.glob("tag_schema*.c"))),
                        obj_dir / (game_dir / "ae_plane_rules.o"),  # (tag_schema_collision.c's plane rule, 0.8.0)
                        *(obj_dir / (ZLIB_DIR / name).with_suffix(".o") for name in ZLIB_SOURCES)],
                variables={"ldflags": " ".join(["--target=i686-linux-gnu", "-m32", "-no-pie", "-g", *sysroot_ldflags,
                                                *extra_ldflags])},
            )

    # Profile-guided optimisation: with the committed profile, or with
    # --pgo=train one that an instrumented build records while playing
    # (tools/pgo_train.py). A profile is trained once: code changed since
    # simply goes without, and deleting it trains a new one.
    profile = pgo_profile(sln, LINUX_PROFILE, [], cc)
    if pgo_mode(sln) == "train" and profile == LINUX_PROFILE:
        instrumented = build_dir / "pgo-generate" / "halo"
        emit(build_dir / "pgo-generate" / "obj", instrumented, ["-fprofile-generate"], ["-fprofile-generate"], [])
        n.build(
            outputs=profile,
            rule="linux_pgo_train",
            # (and the portable build's SDL3 beside it, which it loads)
            order_only=[instrumented, *([instrumented.parent / libsdl.name] if libsdl else [])],
            variables={"binary": str(instrumented), "work": str(sln.build_dir / "pgo" / "linux")},
        )

    # Link-time optimisation: the objects are LLVM bitcode, optimised and
    # compiled together when lld links them.
    cflags, ldflags = lto_flags(sln, build_dir / "thinlto-cache")
    cflags += profile_use_flags(profile)
    validator = build_dir / "map_validate"
    emit(obj_dir, output, cflags, ldflags, [profile] if profile else [], validator)
    # internet play's MQTT brokers, a file beside the game (network.brokers_file)
    brokers = build_dir / "brokers.txt"
    n.build(outputs=brokers, rule="linux_copy", inputs=Path("port/assets/network/brokers.txt"))
    # the master servers of dedicated servers, a file beside the game too
    # (network.masters_file, server.masters_file)
    masters = build_dir / "masters.txt"
    n.build(outputs=masters, rule="linux_copy", inputs=Path("port/assets/network/masters.txt"))
    voices = [*voices_build(n, "linux_copy", build_dir), *announcers_build(n, "linux_copy", build_dir)]
    # (and the game's data files: GAME_DATA_FILES)
    data_files = [build_dir / source.name for source in GAME_DATA_FILES]
    for source, target in zip(GAME_DATA_FILES, data_files):
        n.build(outputs=target, rule="linux_copy", inputs=source)
    timer = talking_timer_pack.build(n, "linux", build_dir)
    n.build(outputs="linux", rule="phony",
            inputs=[output, brokers, masters, timer, validator, pack_checker(validator),
                                                   cache_checker(validator), pack_builder(validator), *voices, *sdl_outputs, *data_files])
    n.newline()
