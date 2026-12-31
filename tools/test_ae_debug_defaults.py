"""Release audit (weapon pack plan Task 18): every debug.* setting in port/linux/src/port_config.c is off by default,
so a release build plays as a player expects with no config file and no environment. Off is false, 0, an empty
string, or one of the rows listed in INERT with the reason its default does nothing on its own.

Test-only rows (off by default, never for players): debug.test_run and debug.test_run_auto (TEST RUN, DEV MODE only),
like debug.network_test*."""
import re
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
CONFIG = ROOT / "port" / "linux" / "src" / "port_config.c"

ROW = re.compile(r'\{\s*"(debug\.[a-z0-9_.]+)",\s*(_config_\w+),\s*("(?:[^"\\]|\\.)*")')
OFF = {'"false"', '"0"', '"0.0"', '"\\"\\""', '"\\"off\\""'}
# rows whose default is not off but which do nothing unless another setting turns them on (or are not a test aid)
INERT = {
    "debug.riding_teleport_step": "vehicle riding's tuning (OpenCE's value): nothing unless network.vehicle_riding (off) is on",
    "debug.riding_moved_alone": "vehicle riding's tuning (OpenCE's value): nothing unless network.vehicle_riding (off) is on",
    "debug.riding_transition_leash": "vehicle riding's tuning (OpenCE's value): nothing unless network.vehicle_riding (off) is on",
    "debug.riding_look_carry": "vehicle riding's tuning (OpenCE's value): nothing unless network.vehicle_riding (off) is on",
    "debug.riding_air_grip": "vehicle riding's tuning (OpenCE's value): nothing unless network.vehicle_riding (off) is on",
    "debug.riding_enclosure_grace_ticks": "vehicle riding's tuning (OpenCE's value): nothing unless network.vehicle_riding (off) is on",
    "debug.match_film_budget_mb": "the size the films folder is kept to (nothing is written unless debug.match_film is set)",
    "debug.network_test_start": "seconds into a debug.network_test game (none unless debug.network_test is set)",
    "debug.network_test_local_players": "local players of a debug.network_test host",
    "debug.network_test_profiles": "profiles of a debug.network_test host's players",
    "debug.telnet_console_port": "the port of debug.telnet_console (off)",
    "debug.gpu_flush_draws": "-1 is off",
    "debug.gpu_trace_frame": "-1 is off",
    "debug.screenshot_format": "the format of debug.screenshot_every's screenshots (0: none)",
    "debug.memory_watch": "Android's write tracking by page protection, upstream's normal mode (not a test aid)",
    "debug.profile_record_when": "when debug.profile_record (off) starts; profiling builds only",
    "debug.profile_memory": "debug.profile_record's buffer; profiling builds only",
    "debug.bot_links": "the bots' normal use of teleporters and layout jumps (bots only; false is for tests)",
    "debug.network_test_cue_players": "players debug.network_test_cues waits for (none unless cues are set: OpenCE's)",
    "debug.bot_vehicles": "the bots' normal vehicle seats, 1 = guns and riding (bots only; 0 and 2 are for tests)",
    "debug.network_bots": "the host's bots in network games (on; none unless bots.count asks; false is "
                          "the LAN-only 3)",
    "debug.dump_bitmap": "a part of a bitmap tag's name whose decoded pixels are written once (empty, off; for tests)",
    "debug.reticle_growth": "each AE rifle profile's own reticle growth (-1, the normal); a percent is for tests",
    "debug.benchmark_bots": "the computer players of debug.benchmark's games (none unless debug.benchmark is set)",
    "debug.benchmark_quit": "quit at the end of debug.benchmark's run (none unless debug.benchmark is set)",
    "debug.ae_lobby_countdown_ms": "CREATE GAME's START GAME countdown, its normal length (0.4.3: 5, 4, 3, 2, 1); 0, "
                                   "a start at once, is for tests",
    "debug.mcc_convert_threads": "the worker threads that convert an MCC level's sounds, its normal mode (-1: up to 4); "
                                 "0, one thread, gives the same bytes (not a test aid)",
    "debug.log_files": "the engine's event lines in debug.txt (upstream's default, on)",
    "debug.halo_log": "the Android and PS5 hosts' own default (no desktop build reads it)",
    "debug.gpu_draw_scissor": "the Android, Switch and PS5 builds' own default (no desktop build has the row)",
    "debug.gpu_texture_clip": "the Android, Switch and PS5 builds' own default (no desktop build has the row)",
    "debug.profile_hz": "the Android and Switch profilers' own rate (those builds only)",
    "debug.gpu_shader_ranges": "the Switch build's own default (no desktop build has the row)",
    "debug.gpu_blend_discard": "the Switch build's own default (no desktop build has the row)",
    "debug.render_thread": "the Switch build's own default (no desktop build has the row)",
    "debug.vk_static_geometry": "the Vulkan renderer's own default (Android, PS5 and macOS builds only)",
    "debug.vk_render_thread": "the Vulkan renderer's own default (Android, PS5 and macOS builds only)",
    "debug.weapon_set": "auto: the weapon spawners play the gametype's own AE WEAPONS set (none unless it is on); a "
                        "set's name or off is for tests",
}


BUILD_VARIANTS = {"debug.gpu_draw_scissor", "debug.gpu_texture_clip", "debug.original_zoom", "debug.original_blur",
                  "debug.profile_hz"}


def rows():
    return ROW.findall(CONFIG.read_text())


def test_rows_found():
    names = [name for name, _, _ in rows()]
    assert len(names) > 50
    # (a row that differs by build is listed once in each of the #if branches that choose between its forms)
    assert set(n for n in names if names.count(n) > 1) <= BUILD_VARIANTS, "a debug.* row is listed twice"
    # (a settings row is { "debug.x", _config_...; OpenCE's --probe and --server presets are { "debug.x", "value" })
    assert len(re.findall(r'\{ "debug\.[^"]+",\s*_config_', CONFIG.read_text())) == len(names), \
        "a debug.* row the pattern does not read"


def test_every_debug_row_is_off_by_default():
    on = [(name, default) for name, _, default in rows() if default not in OFF and name not in INERT]
    assert not on, f"debug.* rows on by default in a release: {on}"


def test_inert_rows_still_exist():
    names = {name for name, _, _ in rows()}
    assert set(INERT) <= names, set(INERT) - names
