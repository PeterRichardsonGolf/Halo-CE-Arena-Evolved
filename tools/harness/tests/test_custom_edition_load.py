"""Run CE refusal, completion and optional data recovery against the engine's entry points."""
import sys
from pathlib import Path

import pytest

sys.path.insert(0, str(Path(__file__).resolve().parents[2]))
from harness import build, enum_with, function, read, run, structure


# Upstream's Custom Edition loader is not linked: its predicate custom_edition_cache_tags_loaded is stubbed FALSE
# (port/linux/game/ae_ce152_glue.c:170), Arena Evolved reads Custom Edition maps through its own path (cache_file_is_ce,
# source/cache/cache_files.c:2072), and these branches of upstream's are not in its sources.
SKIPS = {
    "globals": "scenario_load (source/scenario/scenario.c:1410) has no Custom Edition missing-globals refusal",
    "caches": "scenario_tags_load (source/cache/cache_files.c) has no custom_edition_cache_tags_load branch",
    "orphan": "hs_parse_object_name (source/hs/hs_compile.c:1774) has no Custom Edition missing-type branch",
}


def case_param(name):
    if name in SKIPS:
        return pytest.param(name, marks=pytest.mark.skip(
            reason=SKIPS[name] + "; upstream's loader is not linked (port/linux/game/ae_ce152_glue.c:170)"))
    return name


@pytest.mark.parametrize("case", [case_param(name) for name in (
    "globals", "caches", "solo", "network", "lobby", "server", "resources", "statuses", "names",
    "completion", "jet", "explosion", "reflection", "orphan", "rotation", "placements")])
def test_load(case):
    cache = read("port/linux/game/cev/custom_edition_cache.c")
    header = read("port/linux/game/cev/custom_edition_cache.h")
    formats = read("port/linux/game/cev/cache_file_formats.h")
    errors = read("port/linux/game/custom_edition_errors.c")
    particles = read("source/effects/particle_system_definitions.h")
    server = read("port/linux/game/server_director.c")
    # Exercise the importer up to the return before the original Xbox disc path.
    load = function(read("source/cache/cache_files.c"), "scenario_tags_load")
    load = load[:load.index("if (cache_file_open(")] + "return NONE;\n}"
    network = read("source/networking/network_game_globals.c")
    abort = function(network, "network_game_client_start_frame")
    abort = abort[:abort.index("else if (!global_network_game_client)")] + "else return FALSE; return result;\n}"
    code = [
        next(line for line in header.splitlines() if line.startswith("#define CUSTOM_EDITION_LEVEL_NAME_PREFIX")),
        enum_with(formats, "_resource_map_none"),
        enum_with(formats, "_cache_file_status_ok"),
        function(cache, "custom_edition_level_name"), load,
        function(read("source/networking/network_game_manager.c"), "network_game_end_and_load_ui"),
        function(network, "network_game_abort"), function(network, "network_game_abort_to_main_menu"), abort,
        function(read("source/scenario/scenario.c"), "scenario_load"),
        enum_with(particles, "_particle_system_type_disabled_bit"),
        function(read("port/linux/game/map_load_message.h"), "map_load_message"),
        *[function(server, name) for name in ("server_rotation_after", "server_director_next", "server_advance",
                                             "server_director_map_refused")],
        enum_with(read("port/linux/game/cev/tag_schema.h"), "tag_schema_field_flags"),
        function(read("port/linux/game/cev/tag_validate.c"), "validate_block_extent"),
        function(read("source/hs/hs_compile.c"), "hs_parse_object_name"),
        *[function(errors, name) for name in ("cache_explanation", "load_error_text", "custom_edition_load_begin",
                                             "custom_edition_load_refuse", "custom_edition_cache_error",
                                             "custom_edition_load_failed")],
        function(read("source/main/main.c"), "main_roll_credits"),
        *[enum_with(particles, name) for name in ("_particle_system_type_create_default",
                                                  "_jet_type_definition_physics_constant_velocity",
                                                  "_explosion_type_definition_physics_constant_xy_spread")],
        structure(particles, "particle_system_physics_constant"),
        structure(cache, "custom_edition_jet"),
        function(cache, "custom_edition_particle_constants"),
        function(read("port/linux/game/cev/tag_schema_render.c"), "custom_edition_reflection_check"),
    ]
    status, output = run(build("custom_edition_load", (("under_test.inc", "\n".join(code)),)), case)
    assert status == 0, output
