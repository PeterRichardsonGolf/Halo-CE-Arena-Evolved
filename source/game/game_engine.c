/*
GAME_ENGINE.C

symbols in this file:
00096780 0020:
	_game_globals_get_weapon (0000)
000967A0 0070:
	_game_engine_get_team_score (0000)
00096810 0020:
	_linear_to_non_linear_alpha (0000)
00096830 0020:
	_game_engine_dispose (0000)
00096850 0040:
	_initialize_player_multiplayer_data (0000)
00096890 0120:
	_game_engine_build_lighting (0000)
000969B0 0020:
	_game_engine_dispose_from_old_map (0000)
000969D0 0020:
	_game_engine_game_ending (0000)
000969F0 0020:
	_game_engine_game_starting (0000)
00096A10 0040:
	_players_in_game (0000)
00096A50 0020:
	_game_engine_statistics_append (0000)
00096A70 0020:
	_game_engine_handle_client_message (0000)
00096A90 0020:
	_game_engine_handle_server_message (0000)
00096AB0 0030:
	_sort_statistic_buffer (0000)
00096AE0 0050:
	_sort_statistic_buffer_ranking (0000)
00096B30 0010:
	_is_place_tied (0000)
00096B40 0010:
	_place_get_position (0000)
00096B50 0050:
	_get_place_string (0000)
00096BA0 0070:
	_drawline (0000)
00096C10 0020:
	_get_selected_color (0000)
00096C30 0050:
	_get_postgame_hilite_colors (0000)
00096C80 0060:
	_find_closest_player_callback (0000)
00096CE0 0020:
	_game_engine_post_rasterize_objects (0000)
00096D00 0030:
	_can_delete_item (0000)
00096D30 0100:
	_game_engine_update_purge (0000)
00096E30 00a0:
	_update_weapon_inventory (0000)
00096ED0 0150:
	_game_engine_update_weapons (0000)
00097020 00b0:
	_item_collection_get_total (0000)
000970D0 0050:
	_game_engine_load_stage (0000)
00097120 0030:
	_game_engine_playlist_begin (0000)
00097150 0060:
	_game_engine_get_current_stage (0000)
000971B0 0030:
	_game_engine_end_game (0000)
000971E0 0020:
	_game_engine_allow_pick_up (0000)
00097200 0050:
	_game_engine_player_damaged_player (0000)
00097250 00a0:
	_game_engine_player_is_odd_man_out (0000)
000972F0 0040:
	_game_engine_player_is_out_of_lives (0000)
00097330 0100:
	_game_engine_should_spawn_player (0000)
00097430 0070:
	_game_engine_player_get_team_index (0000)
000974A0 0040:
	_game_engine_prespawn_player_update (0000)
000974E0 0010:
	_game_engine_running (0000)
000974F0 0020:
	_game_engine_can_score (0000)
00097510 0020:
	_game_engine_force_single_screen (0000)
00097530 0030:
	_get_blink_alpha (0000)
00097560 0010:
	_game_engine_press_start_to_begin (0000)
00097570 00f0:
	_nearby_vehicle (0000)
00097660 0100:
	_game_engine_rasterize_message (0000)
00097760 00e0:
	_game_engine_picking_up (0000)
00097840 0080:
	_goal_matches_player (0000)
000978C0 00a0:
	_game_engine_player_get_custom_motion_sensor_positions (0000)
00097960 0030:
	_get_flag_definition_index (0000)
00097990 0030:
	_get_ball_definition_index (0000)
000979C0 0040:
	_game_engine_switch_to_postgame (0000)
00097A00 0010:
	_game_engine_get_variant (0000)
00097A10 0020:
	_game_engine_get_goal_in_use (0000)
00097A30 0060:
	_game_engine_get_goal_position (0000)
00097A90 0080:
	_game_engine_set_goal_position (0000)
00097B10 0020:
	_game_engine_clear_goal_position (0000)
00097B30 00d0:
	_game_engine_render_nav_points (0000)
00097C00 0020:
	_game_engine_infinite_grenades_internal (0000)
00097C20 0030:
	_game_engine_infinite_grenades (0000)
00097C50 0020:
	_game_engine_has_teams (0000)
00097C70 0030:
	_game_engine_display_team_indicators (0000)
00097CA0 0030:
	_game_engine_has_shield (0000)
00097CD0 0060:
	_weapon_definition_index_to_list_index (0000)
00097D30 0030:
	_list_index_to_weapon_definition_index (0000)
00097D60 00c0:
	_game_engine_remap_vehicle (0000)
00097E20 0190:
	_game_engine_remap_weapon (0000)
00097FB0 0070:
	_game_engine_man_out (0000)
00098020 0030:
	_game_engine_state_message (0000)
00098050 0090:
	_game_engine_player_get_change_color (0000)
000980E0 0070:
	_game_engine_player_has_flag (0000)
00098150 0050:
	_game_engine_player_depower_active_camo (0000)
000981A0 00e0:
	_get_place_name (0000)
00098280 0170:
	_game_engine_get_place (0000)
000983F0 0040:
	_game_engine_hud_draw_motion_sensor (0000)
00098430 0020:
	_game_engine_test_flag (0000)
00098450 0020:
	_game_engine_test_trait (0000)
00098470 00a0:
	_netgame_flag_verify_no_team_duplicates (0000)
00098510 0070:
	_netgame_flag_verify_team_range (0000)
00098580 0070:
	_game_engine_playlist_next (0000)
000985F0 0090:
	_build_game_variant_slayer (0000)
00098680 0090:
	_build_game_variant_slayer_pro (0000)
00098710 0090:
	_build_game_variant_elimination (0000)
000987A0 0090:
	_build_game_variant_phantoms (0000)
00098830 0090:
	_build_game_variant_endurance (0000)
000988C0 0090:
	_build_game_variant_rockets (0000)
00098950 0090:
	_build_game_variant_snipers (0000)
000989E0 0090:
	_build_game_variant_team_slayer (0000)
00098A70 0090:
	_build_game_variant_oddball (0000)
00098B00 0090:
	_build_game_variant_team_oddball (0000)
00098B90 0090:
	_build_game_variant_reverse_tag (0000)
00098C20 00a0:
	_build_game_variant_accumulation (0000)
00098CC0 00a0:
	_build_game_variant_juggernaut (0000)
00098D60 00a0:
	_build_game_variant_stalker (0000)
00098E00 0080:
	_build_game_variant_king (0000)
00098E80 0090:
	_build_game_variant_king_pro (0000)
00098F10 0080:
	_build_game_variant_crazy_king (0000)
00098F90 0090:
	_build_game_variant_team_king (0000)
00099020 0090:
	_build_game_variant_ctf (0000)
000990B0 0090:
	_build_game_variant_ctf_pro (0000)
00099140 0090:
	_build_game_variant_invasion (0000)
000991D0 0090:
	_build_game_variant_iron_ctf (0000)
00099260 0090:
	_build_game_variant_race (0000)
000992F0 0090:
	_build_game_variant_rally (0000)
00099380 0090:
	_build_game_variant_team_race (0000)
00099410 0090:
	_build_game_variant_team_rally (0000)
000994A0 0030:
	_game_engine_override_map_name (0000)
000994D0 0020:
	_game_engine_override_game_variant (0000)
000994F0 01a0:
	_rasterize_in_game_score_draw_line (0000)
00099690 0060:
	_game_engine_hud_draw_messages (0000)
000996F0 0080:
	_game_engine_player_has_stealth_weapon (0000)
00099770 0110:
	_game_engine_weapon_fired (0000)
00099880 0030:
	_test_any_gamepad_button (0000)
000998B0 00c0:
	_ticks_to_unicode_time_string (0000)
00099970 0060:
	_game_engine_flag_reset (0000)
000999D0 01b0:
	_game_engine_variant_cleanup (0000)
00099B80 0010:
	_game_engine_allow_pause (0000)
00099B90 0270:
	_game_engine_predict_resources (0000)
00099E00 0020:
	_game_engine_draw_object_in_motion_sensor (0000)
00099E20 0020:
	_game_engine_allow_dynamic_lighting (0000)
00099E40 0020:
	_game_engine_allow_integrated_lights (0000)
00099E60 0030:
	_game_engine_force_autopickup (0000)
00099E90 0060:
	_game_engine_initialize (0000)
00099EF0 0100:
	_multiple_teams_alive (0000)
00099FF0 00f0:
	_team_has_players (0000)
0009A0E0 0020:
	_game_engine_should_end_game (0000)
0009A100 0080:
	_adjust_score_for_ranking (0000)
0009A180 0230:
	_populate_statistic_buffer (0000)
0009A3B0 0080:
	_game_engine_get_player_place (0000)
0009A430 0060:
	_postgame_statistic_get_rating (0000)
0009A490 01f0:
	_select_players_to_display (0000)
0009A680 01c0:
	_find_closest_player_index (0000)
0009A840 0100:
	_internal_rasterize_target_name (0000)
0009A940 0920:
	_internal_rasterize_score (0000)
0009B260 0080:
	_random_item (0000)
0009B2E0 0020:
	_game_engine_get_type (0000)
0009B300 00a0:
	_match_game_type (0000)
0009B3A0 0150:
	_game_engine_update_item_spawn (0000)
0009B4F0 0070:
	_game_engine_update_player_no_shield (0000)
0009B560 0060:
	_game_engine_update_player_always_invis (0000)
0009B5C0 00e0:
	_game_engine_update_non_deterministic (0000)
0009B6A0 0040:
	_multiplayer_message_internal (0000)
0009B6E0 0090:
	_multiplayer_message (0000)
0009B770 0010:
	_game_show_score_one_player (0000)
0009B780 0060:
	_game_show_score_team (0000)
0009B7E0 00d0:
	_game_show_score_you_ally_enemy (0000)
0009B8B0 0080:
	_game_show_score_extended (0000)
0009B930 0020:
	_game_show_score (0000)
0009B950 0110:
	_find_netgame_flags (0000)
0009BA60 0040:
	_find_netgame_flag (0000)
0009BAA0 0130:
	_handle_custom_starting_equipment (0000)
0009BBD0 0150:
	_game_engine_postspawn_player_update (0000)
0009BD20 00d0:
	_game_engine_get_damage_multiplier (0000)
0009BDF0 03e0:
	_game_engine_update_teleporter (0000)
0009C1D0 0170:
	_game_engine_get_distance_rating_for_spawn (0000)
0009C340 0120:
	_game_engine_get_friendly_bonus (0000)
0009C460 00b0:
	_default_starting_location_rate_function (0000)
0009C510 0060:
	_game_engine_get_starting_location_rating (0000)
0009C570 0220:
	_game_engine_get_variant_by_name (0000)
0009C790 0130:
	_game_engine_remap_equipment (0000)
0009C8C0 0070:
	_game_engine_remap_object_definition (0000)
0009C930 0140:
	_game_engine_get_state_message (0000)
0009CA70 00c0:
	_game_engine_did_player_win_default (0000)
0009CB30 0030:
	_game_engine_did_player_win (0000)
0009CB60 0080:
	_game_engine_did_team_win (0000)
0009CBE0 0040:
	_netgame_flag_verify_team_exists (0000)
0009CC20 0060:
	_netgame_verify_spawn_points (0000)
0009CC80 0070:
	_netgame_verify_equipment (0000)
0009CCF0 0280:
	_game_engine_verify_current_map (0000)
0009CF70 0010:
	_game_engine_playlist_initialize (0000)
0009CF80 0080:
	_game_engine_initialize_for_new_map (0000)
0009D000 0140:
	_game_engine_player_added (0000)
0009D140 0480:
	_game_engine_generate_title_string (0000)
0009D5C0 09e0:
	_game_engine_post_rasterize_post_game (0000)
0009DFA0 02f0:
	_game_engine_update (0000)
0009E290 0340:
	_game_engine_player_killed (0000)
0009E5D0 00a0:
	_game_engine_nonplayer_post_rasterize (0000)
0009E670 0350:
	_game_engine_rasterize_in_game_score (0000)
0009E9C0 0140:
	_game_engine_post_rasterize_in_game (0000)
0009EB00 0060:
	_game_engine_post_rasterize (0000)
0025B190 0008:
	__real@3ffe666660000000 (0000)
0025B198 0002:
	??_C@_11LOCGONAA@?$AA?$AA@ (0000)
0025B19C 0019:
	??_C@_0BJ@IAIEOKNM@ui?2multiplayer_game_text?$AA@ (0000)
0025B1B8 001d:
	??_C@_0BN@BLHEDFPC@weapon_is_flag?$CIweapon_index?$CJ?$AA@ (0000)
0025B1D8 0022:
	??_C@_0CC@HKAICMNO@c?3?2halo?2SOURCE?2game?2game_engine?4@ (0000)
0025B1FC 003c:
	??_C@_0DM@INOFLLBD@?$CIitem?9?$DOobject?4scale?5?$DO?$DN?50?45f?$CJ?5?$CG?$CG?5@ (0000)
0025B238 0014:
	??_C@_0BE@PEGHDBAP@NULL?5?$CB?$DN?5game_engine?$AA@ (0000)
0025B24C 0014:
	??_C@_0BE@CKCLKIJA@variant?5?$CG?$CG?5map_name?$AA@ (0000)
0025B260 001a:
	??_C@_0BK@EKPIBKAB@dead_player_index?5?$CB?$DN?5NONE?$AA@ (0000)
0025B27C 000c:
	??_C@_0M@CLNODINK@game_engine?$AA@ (0000)
0025B288 0008:
	__real@3f53104b57cf969e (0000)
0025B290 0007:
	??_C@_06IEOJBDIK@object?$AA@ (0000)
0025B298 0097:
	??_C@_0JH@PNHLNBOL@?$CBallow_pick_up?5?$HM?$HM?5?$CBTEST_FLAG?$CIwea@ (0000)
0025B330 001a:
	??_C@_0BK@LOIEOAAE@global_goal?$FLindex?$FN?4in_use?$AA@ (0000)
0025B34C 0004:
	__real@3f2147ae (0000)
0025B350 0015:
	??_C@_0BF@MOJDLNAG@NONE?5?$CB?$DN?5lookup_index?$AA@ (0000)
0025B368 001d:
	??_C@_0BN@OIBHHACP@place?4place?5?$DM?5maximum_places?$AA@ (0000)
0025B388 002c:
	??_C@_0CM@IEEKPKHB@?$CI?$CBall_tied?5?$HM?$HM?5?$CItied?$CJ?$CJ?5?$HM?$HM?5?$CI1?5?$DN?$DN?5g@ (0000)
0025B3B4 001e:
	??_C@_0BO@HPNHAHOG@levels?2test?2carousel?2carousel?$AA@ (0000)
0025B3D4 000c:
	??_C@_1M@CDCAHPKB@?$AA?$CF?$AAs?$AA?3?$AA?$CF?$AAs?$AA?$AA@ (0000)
0025B3E0 0008:
	??_C@_17PMDFIHDK@?$AA0?$AA?$CF?$AAd?$AA?$AA@ (0000)
0025B3E8 0006:
	??_C@_15KNBIKKIN@?$AA?$CF?$AAd?$AA?$AA@ (0000)
0025B3F0 0004:
	??_C@_13HOIJIPNN@?$AA?5?$AA?$AA@ (0000)
0025B3F8 0046:
	??_C@_0EG@GDPJDEHO@NETGAME?5CODE?5FAILURE?3?5game_engin@ (0000)
0025B440 001b:
	??_C@_0BL@FBPHGMEB@player?9?$DOteam_index?5?$CB?$DN?5NONE?$AA@ (0000)
0025B45C 0013:
	??_C@_0BD@JDPLED@player_index?$CB?$DNNONE?$AA@ (0000)
0025B470 002b:
	??_C@_0CL@DLMKKJM@player_count?5?$DM?5MULTIPLAYER_MAXIM@ (0000)
0025B49C 0022:
	??_C@_0CC@FPLNHLNP@place?$DMMULTIPLAYER_MAXIMUM_PLAYER@ (0000)
0025B4C0 0013:
	??_C@_0BD@EGHPGJBP@found?5local?5player?$AA@ (0000)
0025B4D4 001d:
	??_C@_0BN@LMCPNAFN@player_count?$DN?$CFd?0?5maxcount?$DN?$CFd?$AA@ (0000)
0025B4F8 0008:
	__real@3fc0bf25a0000000 (0000)
0025B500 0015:
	??_C@_0BF@IHIEPAI@NONE?5?$CB?$DN?5player_index?$AA@ (0000)
0025B518 0016:
	??_C@_0BG@OJNPNGFL@failed?5to?5teleport?5?$CFd?$AA@ (0000)
0025B530 0008:
	__real@3fe3333340000000 (0000)
0025B538 000a:
	??_C@_09DOOCKEDN@team_king?$AA@ (0000)
0025B544 0005:
	??_C@_04PJOEONHN@king?$AA@ (0000)
0025B54C 0008:
	??_C@_07LIOCHKOH@ironctf?$AA@ (0000)
0025B554 0004:
	??_C@_03JHHHHEKD@ctf?$AA@ (0000)
0025B558 0008:
	??_C@_07JHGHBFJP@oddball?$AA@ (0000)
0025B560 000d:
	??_C@_0N@JBNPINGA@accumulation?$AA@ (0000)
0025B570 000d:
	??_C@_0N@CPCFMJOB@team_oddball?$AA@ (0000)
0025B580 0008:
	??_C@_07IAHNGGND@stalker?$AA@ (0000)
0025B588 000c:
	??_C@_0M@MLMHALFL@elimination?$AA@ (0000)
0025B594 000c:
	??_C@_0M@NOCMPHHF@team_slayer?$AA@ (0000)
0025B5A0 0007:
	??_C@_06CBFFIGEC@slayer?$AA@ (0000)
0025B5A8 0006:
	??_C@_05GCEFBECL@rally?$AA@ (0000)
0025B5B0 000a:
	??_C@_09KMEIIIPA@team_race?$AA@ (0000)
0025B5BC 0005:
	??_C@_04GLEOMBLA@race?$AA@ (0000)
0025B5C4 0004:
	__real@3f0ccccd (0000)
0025B5C8 003b:
	??_C@_0DL@MBPNEOKF@NETGAME?5MAP?5FAILURE?3?5failed?5to?5f@ (0000)
0025B604 003b:
	??_C@_0DL@FDFHGCGI@NETGAME?5MAP?5FAILURE?3?5failed?5to?5f@ (0000)
0025B640 003e:
	??_C@_0DO@GDPJBCBM@NETGAME?5MAP?5FAILURE?3?5failed?5to?5f@ (0000)
0025B680 003d:
	??_C@_0DN@GLOHFEFE@NETGAME?5MAP?5FAILURE?3?5failed?5to?5f@ (0000)
0025B6C0 003a:
	??_C@_0DK@COLEDOMN@NETGAME?5MAP?5FAILURE?3?5failed?5to?5f@ (0000)
0025B700 0047:
	??_C@_0EH@GJGBEMDH@NETGAME?5MAP?5FAILURE?3?5failed?5to?5f@ (0000)
0025B748 0047:
	??_C@_0EH@BMGHBGKH@NETGAME?5MAP?5FAILURE?3?5failed?5to?5f@ (0000)
0025B790 004a:
	??_C@_0EK@DHDLIGMN@NETGAME?5MAP?5FAILURE?3?5failed?5to?5f@ (0000)
0025B7E0 0049:
	??_C@_0EJ@FACIONE@NETGAME?5MAP?5FAILURE?3?5failed?5to?5f@ (0000)
0025B830 004f:
	??_C@_0EP@CGHPHLAM@NETGAME?5MAP?5FAILURE?3?5failed?5to?5f@ (0000)
0025B880 004f:
	??_C@_0EP@MJLNBADC@NETGAME?5MAP?5FAILURE?3?5failed?5to?5f@ (0000)
0025B8D0 0039:
	??_C@_0DJ@MPJKFIIJ@NETGAME?5MAP?5FAILURE?3?5duplicate?5r@ (0000)
0025B90C 0031:
	??_C@_0DB@KDFIELID@NETGAME?5MAP?5FAILURE?3?5missing?5rac@ (0000)
0025B940 0034:
	??_C@_0DE@KIBANADL@NETGAME?5MAP?5FAILURE?3?5missing?5odd@ (0000)
0025B974 0031:
	??_C@_0DB@IKODHNKI@NETGAME?5MAP?5FAILURE?3?5missing?5hil@ (0000)
0025B9A8 0035:
	??_C@_0DF@EHBELDKM@NETGAME?5MAP?5FAILURE?3?5ctf?5flag?5ou@ (0000)
0025B9E0 0032:
	??_C@_0DC@DCAAPLNK@NETGAME?5MAP?5FAILURE?3?5duplicate?5c@ (0000)
0025BA14 0030:
	??_C@_0DA@LKKJMHEH@NETGAME?5MAP?5FAILURE?3?5missing?5ctf@ (0000)
0025BA48 0057:
	??_C@_0FH@ODDMDCIB@failed?5to?5initialize?5custome?5gam@ (0000)
0025BAA0 000d:
	??_C@_0N@MABFIMPF@title_string?$AA@ (0000)
0025BAB0 001e:
	??_C@_1BO@NNCACCCJ@?$AA?5?$AA?7?$AA?5?$AA?7?$AA?5?$AA?7?$AA?5?$AA?7?$AA?5?$AA?7?$AA?5?$AA?7?$AA?$CF?$AAd?$AA?$AA@ (0000)
0025BAD0 001a:
	??_C@_1BK@JPAKMPFP@?$AA?5?$AA?7?$AA?5?$AA?7?$AA?5?$AA?7?$AA?5?$AA?7?$AA?5?$AA?7?$AA?$CF?$AAd?$AA?$AA@ (0000)
0025BAEC 0016:
	??_C@_1BG@EEDCCJKF@?$AA?5?$AA?7?$AA?5?$AA?7?$AA?5?$AA?7?$AA?5?$AA?7?$AA?$CF?$AAd?$AA?$AA@ (0000)
0025BB04 0012:
	??_C@_1BC@DGONEHBJ@?$AA?5?$AA?7?$AA?5?$AA?7?$AA?5?$AA?7?$AA?$CF?$AAs?$AA?$AA@ (0000)
0025BB18 000e:
	??_C@_1O@HAEHHN@?$AA?5?$AA?7?$AA?5?$AA?7?$AA?$CF?$AAs?$AA?$AA@ (0000)
0025BB28 000a:
	??_C@_19GCIMBEIF@?$AA?5?$AA?7?$AA?$CF?$AAs?$AA?$AA@ (0000)
0025BB34 0026:
	??_C@_1CG@MDCDIADO@?$AA?7?$AA?$CF?$AAs?$AA?7?$AA?$CF?$AAs?$AA?7?$AA?$CF?$AAs?$AA?7?$AA?$CF?$AAs?$AA?7?$AA?$CF?$AAs?$AA?7?$AA?$CF?$AAs?$AA?$AA@ (0000)
0025BB5C 0012:
	??_C@_0BC@FNEEDLLE@ambient_computers?$AA@ (0000)
0025BB70 0012:
	??_C@_0BC@GOFPLFEH@ambient_machinery?$AA@ (0000)
0025BB84 000f:
	??_C@_0P@PLBDAHNN@ambient_nature?$AA@ (0000)
0025BB94 0014:
	??_C@_1BE@EFJKLKFF@?$AA?7?$AA?$CF?$AAs?$AA?7?$AA?$CF?$AAs?$AA?7?$AA?$CF?$AAs?$AA?$AA@ (0000)
0025BBA8 001b:
	??_C@_0BL@NPJONDMM@NONE?5?$CB?$DN?5local_player_index?$AA@ (0000)
002DE3E0 0020:
	_debug_player_color (0000)
0043E498 047c:
	_global_goal (0000)
	_global_variant (0400)
	_game_engine (0468)
	_global_autogenerate_list (0474)
	_global_autogenerate_count (0478)
*/

/* ---------- headers */

#include "cseries.h"
#include "game_modes.h" /* port: port/linux/game/game_modes.c */
#include "halo_firefight.h" /* port: port/linux/game/firefight.c */
#include "keyboard_glyphs.h" /* port: port/linux/game/keyboard_glyphs.c */
#include "infection.h" /* port: port/linux/game/infection.c */
#include "tag_multiplayer.h" /* port: port/linux/game/tag_multiplayer.c */
#include "cseries_windows.h"
#include "errors.h"
#include "aim_assist.h"
#include "game_engine.h"
#include "game_engine_list.h"
#include "game_engine_place.h"

#include "bitmaps/bitmap_group.h"
#include "bitmaps/bitmap_group_lookup.h"
#include "cache/cache_files.h"
#include "effects/player_effects.h"
#include "game_allegiance.h"
#include "game.h"
#include "game_globals.h"
#include "interface/interface.h"
#include "interface/hud.h"
#include "interface/hud_definitions.h"
#include "interface/hud_messaging.h"
#include "interface/player_ui.h"
#include "interface/terminal.h"
#include "interface/ui_widget.h"
#include "input/input.h"
#include "input/input_abstraction.h"
#include "items/equipment_definitions.h"
#include "items/item_definitions.h"
#include "items/weapon_definitions.h"
#include "items/weapons.h"
#include "game/callouts.h"
#include "game/item_timers.h"
#include "game/spawn_heat.h"
#include "hs/hs.h"
#include "main/console.h"
#include "main/main.h"
#include "math/integer_math.h"
#include "networking/network_game_globals.h"
#include "networking/network_server_manager.h"
#include "networking/network_game_manager.h"
#include "network_coop.h" /* port: port/linux/game/network_coop.c */
#include "network_votekick.h" /* port: port/linux/game/network_votekick.c */
#include "network_voice.h" /* port: port/linux/game/network_voice.c */
#include "platform_icons.h" /* port: port/linux/game/platform_icons.h */
#include "network_chat.h" /* port: port/linux/game/network_chat.c */
#include "follow_camera.h" /* port: port/linux/game/follow_camera.c */
#include "network_distributed.h" /* port: port/linux/game/network_distributed.c */
#include "network_host_policy.h" /* port: port/linux/game/network_host_policy.c */
/* (network_server_manager_internal.h's: the host's game record) */
struct network_game *network_game_server_get_game(struct network_game_server *server);
#include "objects.h"
#include "objects/damage_effect_definitions.h"
#include "physics/collision_features.h"
#include "player_rumble.h"
#include "players.h"
#include "players_runtime.h"
#include "rasterizer/rasterizer.h"
#include "rasterizer/rasterizer_console_vars.h"
#include "render/render.h"
#include "saved games/player_profile.h"
#include "saved games/arena_gametypes.h"
#include "scenario/scenario.h"
#include "scenario/scenario_definitions.h"
#include "sound/sound_classes.h"
#include "text/draw_string.h"
#include "text/font_group.h"
#include "cache/cache_files.h"
#include "text/text_group.h"
#include "text/unicode.h"
#include "units/bipeds.h"
#include "units/units.h"
#include <stdarg.h> /* port: game_engine_log_append */
#include "ae_h2_objectives.h" /* AE hook */
#include "ae_h2_traits.h" /* AE hook */
#include "ae_h2_king.h" /* AE hook */
#include "ae_party_teams.h" /* AE hook */
#include "ae_glue_mouse.h" /* AE hook */
#include "ae_variant_ext.h" /* port/linux/game: the gametype side block (game_modes_variant_kind_name) */
#include "ae_glue_player_settings.h" /* AE hook */
#include "ae_companion.h" /* AE hook */
#include "ae_dev_wheel.h" /* AE hook */
#include "ae_dev_cmd.h" /* AE hook */
#include "ae_objective_log.h" /* AE hook */
#include "ae_glue_zoom.h" /* AE hook */
#include "ae_silent.h" /* AE hook */
#include "ae_map_volumes.h" /* AE hook */
#include "ae_bots_vehicle.h" /* AE hook */
#include "ae_hit_feedback.h" /* AE hook */
#include "ae_juggernaut.h" /* AE hook */
#include "ae_pause.h" /* AE hook */
#include "ae_gametype_ammo.h" /* AE hook */
#include "ae_crouch.h" /* AE hook */
#include "ae_melee_unzoom.h" /* AE hook */
#include "ae_map_weapons.h" /* AE hook */
#include "ae_mouse_aim.h" /* AE hook */
#include "ae_hud_style.h" /* AE hook */
#include "ae_lan_bots.h" /* AE hook */
#include "ae_test_hooks.h" /* AE hook */
#include "ae_bots.h" /* AE hook */
#include "ae_strip_engine.h" /* AE hook */
#include "ae_postgame.h" /* AE hook */
#include "ae_stage_map.h" /* AE hook */
#include "ae_scoreboard_header.h" /* AE hook */
#include "ae_scoreboard.h" /* AE hook */
#include "ae_hud_style_draw.h" /* AE hook */
#include "ae_radar.h" /* AE hook */
#include "ae_mode_guard.h" /* AE hook */
#include "ae_layout.h" /* AE hook */
#include "ae_key_prompts.h" /* AE hook */
#include "ae_weapon_slots.h" /* AE hook */
#include "ae_weapon_ids.h" /* AE hook */
#include "ae_weapon_selection_game.h" /* AE hook */
#include "ae_pack_spawns.h" /* AE hook */
#include "ae_spawners.h" /* AE hook */
#include "ae_vehicle_death.h" /* AE hook */
#include "ae_spike_ghost.h" /* AE hook */
#include "ae_vehicle_sides.h" /* AE hook */
#include "ae_bomb_assault.h" /* AE hook */
#include "ae_revive_hud.h" /* AE hook */
#include "ae_spawn_modern.h" /* AE hook */
#include "ae_shield_fx.h" /* AE hook */
#include "ae_marks.h" /* AE hook */
#include "ae_medals_glue.h" /* AE hook */
#include "ae_grenade_shot.h" /* AE hook */
#include "ae_killfeed.h" /* AE hook */
#include "ae_ghost_tune.h" /* AE hook */
#include "ae_smoke_grenade.h" /* AE hook */
#include "ae_grenades.h" /* AE hook */
#include "ae_team_wait.h" /* AE hook */
#include "ae_fireteam.h" /* AE hook */
#include "ae_fall_damage.h" /* AE hook */
#include "ae_h2_match.h" /* AE hook */
#include "ae_round.h" /* AE hook */
#include "ae_weapon_pack.h" /* port: weapon pack (the pack's weapon on this map: the loadout, its resources) */
#ifdef HALO_64BIT
#include "main/console.h"
#endif
#ifdef HALO_GAME_BROWSER
#include "../../port/linux/src/browser.h"
#include "../../port/linux/src/ui_overlay.h"
/* port/linux/game/game_stats.c's */
void game_stats_player_killed(long killing_player_index, long dead_player_index, boolean friendly_fire);
void game_stats_player_extra(long player_index, char *text, long size, short *multikills);
void game_stats_game_extra(boolean host, char *text, long size);
boolean game_stats_line_full(long player_index, boolean host);
#endif

#ifdef HALO_CUSTOM_EDITION
/* cache_files.c's */
boolean cache_file_tags_are_ce(void);
#endif
#include "mcc_cache.h"
#include "mcc_objects.h"
#include "mcc_player.h"
#include "mcc_ui_teams.h" /* port: port/linux/game/mcc_ui_teams.c */
#include "server_team_switch.h" /* port: port/linux/game/server_team_switch.c */
#include "latency_meter.h" /* port: port/linux/game/latency_meter.c */
#include "campaign_score.h" /* port: port/linux/game/campaign_score.c */
#include "halo_firefight.h" /* port: port/linux/game/firefight.c */
#include "opence_features.h"
#include "social_extensions.h"
#include "network_replay.h" /* port: port/linux/game/network_replay_playback.c */
#include "menu_button_glyphs.h" /* port: port/linux/game/menu_button_glyphs.c */
#include "touch_postgame.h" /* port: port/linux/game/touch_postgame.c */

/* network_game_globals.c's */
boolean network_game_distributed_client(void);
/* port/linux/game/network_distributed.c's */
void network_distributed_player_killed(long *killing_player_index, long *killing_object_index,
	long dead_player_index, boolean *friendly_fire);
/* port/linux/game/network_damage.c's */
boolean network_damage_killer_score(long player_index, long *score);
/* port/linux/game/team_change.c's */
boolean team_change_death(long dead_player_index);
void team_change_player_died(long dead_player_index);

/* ---------- constants */

enum
{
	/* port: the native builds' session limit (halo_port_limits.h) */
	MULTIPLAYER_MAXIMUM_PLAYERS = HALO_PORT_MAXIMUM_NETWORK_PLAYERS,
	/* ui\multiplayer_game_text only has strings for the first 16 places */
	NUMBER_OF_PLACE_STRINGS = 16,
};

/* scenario_starting_equipment.flags (HCEX names) */
enum
{
	_netgame_starting_equipment_flag_no_grenades_bit = 0,
	_netgame_starting_equipment_flag_plasma_greandes_bit, /* (sic) HCEX spelling */
};

/* game_engine_globals.flags and universal_variant.flags bits used only by this file
   (the lower bits are declared with their siblings in game_engine.h) */
enum
{
	_game_engine_9_or_more_players_bit = 3,
	_game_engine_game_over_sound_disabled_bit,
};

enum
{
	_game_engine_all = 12,
	_game_engine_all_non_team,
	_game_engine_all_normal,
};

enum
{
	_multiplayer_sound_game_over = 0x1,
	_multiplayer_sound_double_kill = 0xE,
	_multiplayer_sound_triple_kill,
	_multiplayer_sound_killtacular_kill,
	_multiplayer_sound_running_riot,
	_multiplayer_sound_killing_spree,
	_multiplayer_sound_teleporter_activate = 0x1B,
	_multiplayer_sound_countdown_for_respawn = 0x1D,
	_multiplayer_sound_respawn = 0x1F,
};

enum game_engine_mode
{
	game_engine_mode_active = 0,
	game_engine_mode_postgame_delay,
	game_engine_mode_postgame_rasterize_delay,
	game_engine_mode_postgame_rasterize,
};

enum postgame_statistic
{
	_postgame_statistic_ranking = 0,
	_postgame_statistic_score,
	_postgame_statistic_kills,
	_postgame_statistic_assists,
	_postgame_statistic_deaths,
	NUMBER_OF_POSTGAME_STATISTICS,
};

enum game_engine_weapons
{
	_game_engine_weapons_normal = 0,
	_game_engine_weapons_pistols,
	_game_engine_weapons_assault_rifles,
	_game_engine_weapons_plasma_weapons,
	_game_engine_weapons_sniping,
	_game_engine_weapons_no_sniping,
	_game_engine_weapons_rocket_launchers,
	_game_engine_weapons_shotguns,
	_game_engine_weapons_short_range,
	_game_engine_weapons_human,
	_game_engine_weapons_no_grenades,
	/* port: the PC version's */
	_game_engine_weapons_covenant,
	_game_engine_weapons_classic,
	_game_engine_weapons_heavy,
	NUMBER_OF_GAME_ENGINE_WEAPON_SETS,
};

enum goal_radar
{
	_radar_motion_tracker = 0,
	_radar_nav_point,
	_radar_none,
	/* port: nav points only while in view, with no arrow at the screen's
	edge (Headhunter's hills); a build without it shows none, as for
	_radar_none */
	_radar_nav_point_in_view,
};

enum game_engine_vehicles
{
	_game_engine_vehicles_default = 0,
	_game_engine_vehicles_none,
	_game_engine_vehicles_warthog,
	_game_engine_vehicles_ghost,
	_game_engine_vehicles_tank,
	NUMBER_OF_GAME_ENGINE_VEHICLE_SETS,
};

enum
{
	_weapon_list_assault_rifle = 0,
	_weapon_list_flamethrower,
	_weapon_list_gravity_rifle,
	_weapon_list_needler,
	_weapon_list_pistol,
	_weapon_list_plasma_pistol,
	_weapon_list_plasma_rifle,
	_weapon_list_rocket_launcher,
	_weapon_list_shotgun,
	_weapon_list_sniper_rifle,
	_weapon_list_ball,
	_weapon_list_flag,
	_weapon_list_frag_grenade,
	_weapon_list_plasma_grenade,
};

/* ---------- macros */

#define hud_globals_definition_get(index) \
	((struct hud_globals_definition *)tag_get('hudg', (index)))

#define item_collection_definition_get(index) ((struct item_collection_definition *)tag_get(ITEM_COLLECTION_DEFINITION_TAG, index))

/* ---------- structures */

struct netgame_goal
{
	real_point3d position;
	boolean in_use;
	long player_index;
	short team_index;
	long ignore_player_index;
	short nav_index;
};

struct game_engine_globals
{
	unsigned long flags;
	long next_team_index;
	real postgame_timer;
	real postgame_progress;
	long postgame_state;
	real hud_message_timers[MAXIMUM_LOCAL_PLAYERS];
};

struct game_engine_stage
{
	char map_name[64];
	struct game_variant variant;
};

struct statistic_buffer
{
	long player_index;
	long score;
	long custom;
	long kills;
	long deaths;
	long assists;
	long place;
};

typedef char verify_statistic_buffer_size[
	sizeof(struct statistic_buffer) == 0x1C ? 1 : -1];
typedef char verify_netgame_goal_size[sizeof(struct netgame_goal) == 0x20 ? 1 : -1];
typedef char verify_game_engine_globals_postgame_timer_offset[
	offsetof(struct game_engine_globals, postgame_timer) == 0x8 ? 1 : -1];
typedef char verify_game_engine_globals_next_team_index_offset[
	offsetof(struct game_engine_globals, next_team_index) == 0x4 ? 1 : -1];
typedef char verify_game_engine_globals_postgame_progress_offset[
	offsetof(struct game_engine_globals, postgame_progress) == 0xC ? 1 : -1];
typedef char verify_game_engine_globals_postgame_state_offset[
	offsetof(struct game_engine_globals, postgame_state) == 0x10 ? 1 : -1];
typedef char verify_game_engine_globals_hud_message_timers_offset[
	offsetof(struct game_engine_globals, hud_message_timers) == 0x14 ? 1 : -1];
typedef char verify_game_engine_globals_size[
	sizeof(struct game_engine_globals) == 0x24 ? 1 : -1];
typedef char verify_game_engine_stage_variant_offset[
	offsetof(struct game_engine_stage, variant) == 0x40 ? 1 : -1];
typedef char verify_game_engine_stage_size[
	sizeof(struct game_engine_stage) == 0xA8 ? 1 : -1];

/* ---------- prototypes */

void game_engine_playlist_next(
	long parameter0,
	long parameter1,
	long playlist_type);

static void game_engine_build_lighting(
	void);

static boolean is_place_tied(
	struct statistic_buffer const *entry);

int __cdecl sort_statistic_buffer(
	void const *entry0_pointer,
	void const *entry1_pointer);

int __cdecl sort_statistic_buffer_ranking(
	void const *entry0_pointer,
	void const *entry1_pointer);

static void drawline(
	wchar_t const *string,
	long row_index,
	short justification);

static boolean game_engine_infinite_grenades_internal(
	void);

static long select_players_to_display(
	enum postgame_statistic statistic,
	long player_index,
	struct statistic_buffer *output,
	long maximum_count);

static void netgame_flag_verify_no_team_duplicates(
	short flag_type,
	char const *error_message);

static void netgame_flag_verify_team_range(
	short flag_type,
	short minimum_index,
	short maximum_index,
	char const *error_message);

static void netgame_verify_spawn_points(
	short game_type,
	short unused_team_index,
	short minimum_count,
	char const *error_message);

static void netgame_verify_equipment(
	short game_type,
	char const *error_message);

boolean multiple_teams_alive(
	void);

static void game_engine_post_rasterize_in_game(
	void);

static void game_engine_rasterize_in_game_score(
	long player_index,
	real alpha);

static void game_engine_predict_resources(
	void);

static void game_engine_verify_current_map(
	void);

void game_engine_post_rasterize_post_game(
	void);

static boolean internal_rasterize_score(
	long player_index,
	long message,
	long message_data,
	wchar_t *buffer,
	long buffer_size);

static void game_engine_update_player_no_shield(
	long player_index);

static void game_engine_update_teleporter(
	long player_index);

static void game_engine_update_weapons(
	void);

static void game_engine_update_item_spawn(
	void);

boolean team_has_players(
	long team_index);

static struct statistic_buffer game_engine_get_player_place(
	long player_index);

long postgame_statistic_get_rating(
	long player_index,
	enum postgame_statistic statistic,
	boolean inverse);

long populate_statistic_buffer(
	struct statistic_buffer *statistic_buffer,
	enum postgame_statistic statistic,
	boolean inverse);

static boolean find_closest_player_callback(
	long object_index,
	void *custom_data);

static long find_closest_player_index(
	long player_index);

static void internal_rasterize_target_name(
	long player_index);

static long adjust_score_for_ranking(
	long score,
	long player_index);

/* ---------- globals */

short debug_player_color = NONE;

/* port: slayer's kill-in-order target uses the player's absolute index as
its goal index, so every player needs a goal slot */
struct netgame_goal global_goal[MAX(32, MULTIPLAYER_MAXIMUM_PLAYERS)] = { 0 };
struct game_variant global_variant = { 0 };
struct game_engine *game_engine = NULL;

extern struct game_engine_globals game_engine_globals;
extern struct game_engine_stage global_stage;
extern long timeout_for_endgame_sound;

/* whether a client has had the host's game type state this game (what
changes in the first, from this machine's own start, it only takes: the
game types show what changes in the next) */
static boolean game_engine_network_state_read = FALSE;

/* ---------- public code */

long game_globals_get_weapon(
	struct game_globals *game_globals,
	long weapon_list_index)
{
	struct tag_reference *weapon;
	long weapon_definition_index;

	/* port: none past the globals' list (a Halo PC map's may be shorter
	than the Xbox's: mermaids_plaza's ends before the grenades), as for a
	weapon a game has none of */
	if (weapon_list_index < 0 || weapon_list_index >= game_globals->weapon_list.count)
		return NONE;
	weapon = TAG_BLOCK_GET_ELEMENT(
		&game_globals->weapon_list,
		weapon_list_index,
		struct tag_reference);
	weapon_definition_index = weapon->index;

	return weapon_definition_index;
}

long game_engine_get_team_score(
	long team_index)
{
	/* port: read the gametype's score even when the team has no players. */
	if (!game_engine || team_index < 0 || team_index > 1)
		return 0;
	switch (game_engine->type)
	{
	case game_engine_ctf: return ctf_get_team_score(team_index);
	case game_engine_slayer:
		return infection_enabled() ? infection_team_score(team_index) : slayer_get_team_score(team_index);
	case game_engine_oddball: return oddball_get_team_score(team_index);
	case game_engine_king: return king_get_team_score(team_index);
	case game_engine_race: return race_get_team_score(team_index);
	default: return 0;
	}
}

#ifdef HALO_GAME_BROWSER
/* every player's score added up: the dedicated server's sign that a game is
being played (server/src/dedicated.c) */
long game_engine_total_score(
	void)
{
	struct data_iterator iterator;
	long total = 0;

	if (!game_engine || !game_engine->get_player_score)
		return 0;
	data_iterator_new(&iterator, player_data);
	while (data_iterator_next(&iterator))
		total += game_engine->get_player_score(iterator.datum_index, FALSE);

	return total;
}
#endif

real linear_to_non_linear_alpha(
	real linear_alpha)
{
	real non_linear_alpha = (real)pow((double)linear_alpha, 1.9f);

	return non_linear_alpha;
}

static void initialize_player_multiplayer_data(
	long player_index)
{
	struct player_datum *player = player_get(player_index);

	player->state_message = NONE;
	player->state_message_player_index = NONE;
	player->speed_multiplier = 1.0f;
	player->teleporter_index = NONE;
	player->player_display_index = NONE;
	csmemset(
		&player->statistics.multiplayer_statistics,
		0,
		sizeof(long));

	return;
}

/* port: English ordinal for a zero-based place past the string list's 16
("17th", "22nd", "111th"; "tied for 17th" when tied), in a static buffer */
static wchar_t *place_ordinal_string(
	long place,
	boolean tied)
{
	static wchar_t string[32];
	long number = place + 1;
	wchar_t const *suffix = L"th";

	if (number % 100 < 11 || number % 100 > 13)
	{
		switch (number % 10)
		{
		case 1:
			suffix = L"st";
			break;
		case 2:
			suffix = L"nd";
			break;
		case 3:
			suffix = L"rd";
			break;
		}
	}

	usnprintf(
		string,
		NUMBEROF(string),
		tied ? L"tied for %d%s" : L"%d%s",
		number,
		suffix);
	string[NUMBEROF(string) - 1] = 0;

	return string;
}

static wchar_t *get_place_string(
	struct statistic_buffer *entry)
{
	long string_index = PIN(entry->place & 0x7F, 0, 15);
	long string_list_index;

	/* port: places past the 16th are spelled out instead of clamped (the
	caller's format string marks a tie) */
	if ((entry->place & 0x7F) >= NUMBER_OF_PLACE_STRINGS)
		return place_ordinal_string(entry->place & 0x7F, FALSE);
	string_list_index = tag_loaded('ustr', "ui\\multiplayer_game_text");
	if (string_list_index != NONE)
		return unicode_string_list_get_string(
			string_list_index,
			string_index + 36);

	return L"";
}

static long game_engine_did_team_win(
	long team_index)
{
	struct data_iterator iterator;
	struct player_datum *player;
	long result = FALSE;

	data_iterator_new(&iterator, player_data);
	player = (struct player_datum *)data_iterator_next(&iterator);
	while (player)
	{
		if (player->team_index == team_index)
		{
			result = FALSE;
			if (game_engine)
			{
				if (game_engine->did_player_win)
					result =
						game_engine->did_player_win(iterator.datum_index);
				else
					result = game_engine_did_player_win_default(
						iterator.datum_index);
			}
			break;
		}

		player = (struct player_datum *)data_iterator_next(&iterator);
	}

	return result;
}



/* port: the ticks left of the gametype's time limit (game_variant_options),
none below zero; Infection's round's time starts after its countdown. NONE
without a time limit */
static long game_engine_time_limit_ticks_left(
	void)
{
	long left;

	if (game_variant_options_get()->time_limit <= 0)
		return NONE;
	left = infection_enabled() ? infection_remaining_ticks() :
		game_variant_options_get()->time_limit * 60L * TICKS_PER_SECOND - game_time_get() + ae_dev_cmd_time_extra(); /* AE hook */

	return MAX(left, 0);
}

static void game_engine_generate_title_string(
	wchar_t *title_string,
	long player_index)
{
	wchar_t *secondary_string;
	wchar_t life_string[128];
	wchar_t time_left_string[160];
	wchar_t score_string[256];
	long string_list_index;
	wchar_t *format_string;

	player_get(player_index);
	secondary_string = L"";
	match_assert(
		"c:\\halo\\SOURCE\\game\\game_engine.c",
		0x36E,
		title_string);
	/* port: firefight */
	if (firefight_active() && firefight_hud_format_scoreboard_title(title_string, 80))
		return;
	if (global_variant.universal_variant.lives > 0)
	{
		struct player_datum *player = player_get(player_index);
		long remaining_lives =
			global_variant.universal_variant.lives - player->statistics.deaths;

		switch (remaining_lives)
		{
		case 0:
			string_list_index =
				tag_loaded('ustr', "ui\\multiplayer_game_text");
			if (string_list_index != NONE)
			{
				secondary_string = unicode_string_list_get_string(
					string_list_index,
					0x34);
			}
			else
				secondary_string = L"";
			break;

		case 1:
			string_list_index =
				tag_loaded('ustr', "ui\\multiplayer_game_text");
			if (string_list_index != NONE)
			{
				secondary_string = unicode_string_list_get_string(
					string_list_index,
					0x35);
			}
			else
				secondary_string = L"";
			break;

		default:
			string_list_index =
				tag_loaded('ustr', "ui\\multiplayer_game_text");
			if (string_list_index != NONE)
			{
				format_string = unicode_string_list_get_string(
					string_list_index,
					0x36);
			}
			else
				format_string = L"";

			usnprintf(
				life_string,
				NUMBEROF(life_string),
				ustring_format_checked(format_string, "d"),
				remaining_lives);
			life_string[NUMBEROF(life_string) - 1] = 0;
			secondary_string = life_string;
			break;
		}
	}

	/* port: the gametype's time limit's time left (game_variant_options),
	whatever MATCH CLOCK says: HUD STYLE AE has no corner clock, and the
	strip shows one clock only (owner 2026-10-20); HUD STYLE AE's header
	says it instead (ae_scoreboard_header.c) */
	if (game_variant_options_get()->time_limit > 0 &&
		game_engine_globals.postgame_state == game_engine_mode_active &&
		ae_scoreboard_header_rows(1) != 0) /* AE hook */
	{
		long left = game_engine_time_limit_ticks_left();
		wchar_t time_string[32];
		wchar_t *remaining_string;

		game_engine_format_clock(left, TRUE, time_string, NUMBEROF(time_string));
		/* the tag's " Remaining" (its leading space is part of it) */
		string_list_index = tag_loaded('ustr', "ui\\multiplayer_game_text");
		remaining_string = string_list_index != NONE ?
			unicode_string_list_get_string(string_list_index, 189) : L"";
		if (secondary_string[0] && secondary_string != time_left_string)
		{
			usnprintf(time_left_string, NUMBEROF(time_left_string), L"%s, %s%s", secondary_string, time_string,
				remaining_string);
		}
		else
			usnprintf(time_left_string, NUMBEROF(time_left_string), L"%s%s", time_string, remaining_string);
		time_left_string[NUMBEROF(time_left_string) - 1] = 0;
		secondary_string = time_left_string;
	}

	if (game_engine_globals.postgame_state == game_engine_mode_postgame_delay)
	{
		long did_player_win = game_engine_did_player_win(player_index);
		boolean has_teams = game_engine_has_teams();
		wchar_t *outcome_string;

		switch (did_player_win)
		{
		case NONE:
			string_list_index =
				tag_loaded('ustr', "ui\\multiplayer_game_text");
			if (string_list_index != NONE)
			{
				outcome_string = unicode_string_list_get_string(
					string_list_index,
					0x37);
			}
			else
				outcome_string = L"";
			ustrncpy_terminated(title_string, outcome_string, 80);
			break;

		case FALSE:
			if (has_teams)
			{
				string_list_index =
					tag_loaded('ustr', "ui\\multiplayer_game_text");
				if (string_list_index != NONE)
				{
					outcome_string = unicode_string_list_get_string(
						string_list_index,
						0x38);
				}
				else
					outcome_string = L"";
				ustrncpy_terminated(title_string, outcome_string, 80);
			}
			else
			{
				string_list_index =
					tag_loaded('ustr', "ui\\multiplayer_game_text");
				if (string_list_index != NONE)
				{
					outcome_string = unicode_string_list_get_string(
						string_list_index,
						0x39);
				}
				else
					outcome_string = L"";
				ustrncpy_terminated(title_string, outcome_string, 80);
			}
			break;

		case TRUE:
			if (has_teams)
			{
				string_list_index =
					tag_loaded('ustr', "ui\\multiplayer_game_text");
				if (string_list_index != NONE)
				{
					outcome_string = unicode_string_list_get_string(
						string_list_index,
						0x3A);
				}
				else
					outcome_string = L"";
				ustrncpy_terminated(title_string, outcome_string, 80);
			}
			else
			{
				string_list_index =
					tag_loaded('ustr', "ui\\multiplayer_game_text");
				if (string_list_index != NONE)
				{
					outcome_string = unicode_string_list_get_string(
						string_list_index,
						0x3B);
				}
				else
					outcome_string = L"";
				ustrncpy_terminated(title_string, outcome_string, 80);
			}
			break;
		}
	}
	else if (game_engine_has_teams())
	{
		wchar_t team0_name[8];
		wchar_t team1_name[8];
		long team0_score;
		long team1_score;

		game_engine->format_team_name(
			0,
			team0_name);
		game_engine->format_team_name(
			1,
			team1_name);
		team0_score = game_engine_get_team_score(0);
		team1_score = game_engine_get_team_score(1);

		if (team0_score > team1_score)
		{
			string_list_index =
				tag_loaded('ustr', "ui\\multiplayer_game_text");
			if (string_list_index != NONE)
			{
				format_string =
					unicode_string_list_get_string(string_list_index, 0x3C);
			}
			else
				format_string = L"";

			usnprintf(
				title_string,
				80,
				ustring_format_checked(format_string, "sss"),
				team0_name,
				team1_name,
				secondary_string);
		}
		else if (team0_score < team1_score)
		{
			string_list_index =
				tag_loaded('ustr', "ui\\multiplayer_game_text");
			if (string_list_index != NONE)
			{
				format_string =
					unicode_string_list_get_string(string_list_index, 0x3D);
			}
			else
				format_string = L"";

			usnprintf(
				title_string,
				80,
				ustring_format_checked(format_string, "sss"),
				team1_name,
				team0_name,
				secondary_string);
		}
		else
		{
			string_list_index =
				tag_loaded('ustr', "ui\\multiplayer_game_text");
			if (string_list_index != NONE)
			{
				format_string =
					unicode_string_list_get_string(string_list_index, 0x3E);
			}
			else
				format_string = L"";

			usnprintf(
				title_string,
				80,
				ustring_format_checked(format_string, "ss"),
				team1_name,
				secondary_string);
		}
	}
	else
	{
		struct statistic_buffer entry;

		entry = game_engine_get_player_place(player_index);
		game_engine->format_player_score(player_index, score_string);

		if (is_place_tied(&entry))
		{
			string_list_index =
				tag_loaded('ustr', "ui\\multiplayer_game_text");
			if (string_list_index != NONE)
			{
				format_string = unicode_string_list_get_string(
					string_list_index,
					0x3F);
			}
			else
				format_string = L"";

			usnprintf(
				title_string,
				80,
				ustring_format_checked(format_string, "sss"),
				get_place_string(&entry),
				score_string,
				secondary_string);
		}
		else
		{
			string_list_index =
				tag_loaded('ustr', "ui\\multiplayer_game_text");
			if (string_list_index != NONE)
			{
				format_string = unicode_string_list_get_string(
					string_list_index,
					0x40);
			}
			else
				format_string = L"";

			usnprintf(
				title_string,
				80,
				ustring_format_checked(format_string, "sss"),
				get_place_string(&entry),
				score_string,
				secondary_string);
		}
	}

	title_string[79] = 0;

	return;
}

/* port: the split-screen scoreboard's place in the view (view coordinates):
its bounds, from the title's left, and its three tab stops. Centred in the view
(the Xbox drew it from the view's left edge, far off centre in a wide
split-screen view): the columns, from the first tab stop to the last and
room for the score, are centred, and the title starts over the first
column (tab stops are view coordinates, so they move too) */
static void rasterize_in_game_score_layout(
	rectangle2d *bounds,
	short *tab_stops)
{
	short left;
	short right;
	short shift;

	*bounds = render.camera.window_bounds;
	if (bounds->x1 - bounds->x0 > 320)
	{
		tab_stops[0] = 130;
		tab_stops[1] = 195;
		tab_stops[2] = 315;
	}
	else
	{
		tab_stops[0] = 80;
		tab_stops[1] = 125;
		tab_stops[2] = 200;
	}
	offset_rectangle2d(
		bounds,
		-render.camera.viewport_bounds.x0,
		-render.camera.viewport_bounds.y0);

	left = tab_stops[0];
	right = (short)(tab_stops[2] + (tab_stops[2] - tab_stops[1]) / 2);
	shift = (short)(((bounds->x0 + bounds->x1) - (left + right)) / 2);
	if (left + shift > bounds->x0)
	{
		short tab_index;

		for (tab_index = 0; tab_index < 3; tab_index++)
			tab_stops[tab_index] += shift;
		bounds->x0 = tab_stops[0];
	}

	return;
}

/* port: the in-game score's rows drawn without the tab stops: the title's,
and the gametype's display name's under it when it has one
(game_engine_rasterize_in_game_score) */
static long rasterize_in_game_score_untabbed_rows = 1;

/* port: a seeded gametype's display name (arena_gametype_names.c), or a player's own
gametype's longer one, for the scoreboards' line under their title: "TEAM AE SLAYER"; FALSE
for any other gametype, which has no such line, an old name (an alias, which has no
description and would only repeat the stored name) too */
static boolean game_engine_scoreboard_gametype_name(
	wchar_t *text,
	short size)
{
	wchar_t stored_name[NUMBEROF(global_variant.human_readable_game_description) + 1];
	struct arena_gametype_info info;

	text[0] = 0;
	if (!game_engine)
		return FALSE;
	csmemcpy(stored_name, global_variant.human_readable_game_description,
		sizeof(global_variant.human_readable_game_description));
	stored_name[NUMBEROF(stored_name) - 1] = 0;
	/* (a player's own gametype's longer display name, if it has one) */
	if (arena_gametype_own_display_name_for_stored_name(stored_name, &global_variant, text, size))
		return TRUE;
	if (!arena_gametype_info(stored_name, &info) || !info.description)
		return FALSE;
	arena_gametype_display_name(stored_name, text, size);
	return TRUE;
}

static void rasterize_in_game_score_draw_line(
	wchar_t const *string,
	boolean brighten,
	real_argb_color *color,
	long row_index)
{
	rectangle2d bounds;
	short tab_stops[3];
	boolean splitscreen;
	long font_index;

	splitscreen = local_player_count() > 1;
	font_index = splitscreen ? hud_get_split_scoreboard_font_index() : hud_get_font_index(); /* AE hook */
	rasterize_in_game_score_layout(&bounds, tab_stops);
	if (row_index >= rasterize_in_game_score_untabbed_rows)
		draw_string_set_tab_stops(tab_stops, 3);
	else
		draw_string_set_tab_stops(NULL, 0);

	if (font_index != NONE)
	{
		struct font_header *font = font_definition_get(font_index);
		long row_offset = 4 * (splitscreen == FALSE) + 4;
		long line_height = font->leading_height;

		if (!splitscreen)
			line_height += font->descending_height;
		line_height += font->ascending_height;

		if (brighten)
		{
			color->red += 0.4f;
			color->green += 0.4f;
			color->blue += 0.4f;

			if (color->red > 1.0f)
				color->red = 1.0f;
			if (color->green > 1.0f)
				color->green = 1.0f;
			if (color->blue > 1.0f)
				color->blue = 1.0f;
		}

		row_index += row_offset;
		bounds.y0 = (short)(row_index * line_height);
		bounds.y1 = (short)((row_index + 1) * line_height);
		ae_scoreboard_header_row(row_index - row_offset, &bounds, color->alpha); /* AE hook */
		draw_string_set_draw_mode(font_index, NONE, _text_justification_left, 0, color);
		rasterizer_draw_unicode_string(&bounds, NULL, NULL, 0, string);
		ae_scoreboard_header_row_drawn(); /* AE hook */
	}

	draw_string_set_tab_stops(NULL, 0);

	return;
}

/* port: the in-game scoreboard's lists (game_engine_rasterize_scoreboard,
game_engine_rasterize_in_game_score): the players in the game, not those who
quit, ranked and placed among themselves, unless display.show_quit_players
keeps them listed as the original game did (only what this machine draws) */
static boolean statistic_buffer_in_game_only = FALSE;

int config_boolean(const char *name);

static boolean scoreboard_in_game_only(
	void)
{
	return !config_boolean("display.show_quit_players");
}

long populate_statistic_buffer(
	struct statistic_buffer *statistic_buffer,
	enum postgame_statistic statistic,
	boolean inverse)
{
	long player_count = 0;
	boolean invert = statistic == _postgame_statistic_deaths ? !inverse : inverse;
	struct data_iterator player_iterator;
	struct player_datum *player;
	long statistic_index;

	data_iterator_new(&player_iterator, player_data);
	while ((player = (struct player_datum *)data_iterator_next(&player_iterator)) != NULL)
	{
		match_assert(
			"c:\\halo\\SOURCE\\game\\game_engine.c",
			0x2C8,
			player_count < MULTIPLAYER_MAXIMUM_PLAYERS);
		if (statistic_buffer_in_game_only && player->quit_out_of_game)
			continue;
		if (player_count < MULTIPLAYER_MAXIMUM_PLAYERS)
		{
			statistic_buffer[player_count].player_index = player_iterator.datum_index;
			player_count++;
		}
	}

	for (statistic_index = 0; statistic_index < player_count; statistic_index++)
	{
		long player_index = statistic_buffer[statistic_index].player_index;

		player = player_get(player_index);
		switch (statistic)
		{
		case _postgame_statistic_ranking:
			statistic_buffer[statistic_index].custom = 0;
			if (game_engine->get_player_score)
			{
				statistic_buffer[statistic_index].custom = adjust_score_for_ranking(
					game_engine->get_player_score(player_index, FALSE),
					player_index);
			}
			/* port: firefight */
			statistic_buffer[statistic_index].kills = firefight_active() ? firefight_player_kills(player_index) : player->statistics.kills[0];
			statistic_buffer[statistic_index].assists = firefight_active() ? firefight_player_assists(player_index) : player->statistics.assists[0];
			statistic_buffer[statistic_index].deaths = player->statistics.deaths;
			break;

		case _postgame_statistic_score:
			statistic_buffer[statistic_index].score = 0;
			if (game_engine->get_player_score)
			{
				statistic_buffer[statistic_index].score = adjust_score_for_ranking(
					game_engine->get_player_score(player_index, FALSE),
					player_index);
			}
			break;

		case _postgame_statistic_kills:
			statistic_buffer[statistic_index].score = firefight_active() ? firefight_player_kills(player_index) : player->statistics.kills[0];
			break;

		case _postgame_statistic_assists:
			statistic_buffer[statistic_index].score = firefight_active() ? firefight_player_assists(player_index) : player->statistics.assists[0];
			break;

		case _postgame_statistic_deaths:
			statistic_buffer[statistic_index].score = player->statistics.deaths;
			break;

		default:
			match_assert(
				"c:\\halo\\SOURCE\\game\\game_engine.c",
				0x2FD,
				!"unreachable");
			break;
		}

		if (invert)
			statistic_buffer[statistic_index].score = -statistic_buffer[statistic_index].score;
	}

	if (statistic == _postgame_statistic_ranking)
	{
		qsort(
			statistic_buffer,
			player_count,
			sizeof(*statistic_buffer),
			sort_statistic_buffer_ranking);
	}
	else
	{
		qsort(
			statistic_buffer,
			player_count,
			sizeof(*statistic_buffer),
			sort_statistic_buffer);
	}

	for (statistic_index = 0; statistic_index < player_count; statistic_index++)
	{
		if (statistic_index != 0 &&
			sort_statistic_buffer_ranking(
				&statistic_buffer[statistic_index - 1],
				&statistic_buffer[statistic_index]) == 0)
		{
			statistic_buffer[statistic_index - 1].place |= 0x80000000;
			statistic_buffer[statistic_index].place = statistic_buffer[statistic_index - 1].place;
		}
		else
		{
			statistic_buffer[statistic_index].place = statistic_index;
		}
	}

	return player_count;
}






static long select_players_to_display(
	enum postgame_statistic statistic,
	long player_index,
	struct statistic_buffer *output,
	long maximum_count)
{
	struct statistic_buffer statistic_buffer[MULTIPLAYER_MAXIMUM_PLAYERS];
	long player_count = populate_statistic_buffer(statistic_buffer, statistic, FALSE);
	boolean debug = rasterizer_debug_options.pad3 == 'E';
	long local_player_count = 0;
	long statistic_index;

	if (debug)
	{
		terminal_printf(
			global_real_argb_white,
			"player_count=%d, maxcount=%d",
			player_count,
			maximum_count);
	}

	for (statistic_index = 0; statistic_index < player_count; statistic_index++)
	{
		struct player_datum *player = player_get(statistic_buffer[statistic_index].player_index);

		if (player->local_player_index != NONE)
			local_player_count++;
	}

	if (player_count > maximum_count)
	{
		long outside_range_count = 0;
		struct statistic_buffer outside_range[MAXIMUM_LOCAL_PLAYERS];
		long outside_range_index;

		for (statistic_index = maximum_count; statistic_index < player_count; statistic_index++)
		{
			struct player_datum *player = player_get(statistic_buffer[statistic_index].player_index);

			if (player && player->local_player_index != NONE)
			{
				if (debug)
				{
					terminal_printf(
						global_real_argb_white,
						"found local player");
				}

				outside_range[outside_range_count] = statistic_buffer[statistic_index];
				outside_range_count++;
			}
		}

		for (outside_range_index = 0; outside_range_index < outside_range_count; outside_range_index++)
		{
			long insertion_index;

			for (insertion_index = maximum_count - 1; insertion_index >= 0; insertion_index--)
			{
				struct player_datum *player = player_get(statistic_buffer[insertion_index].player_index);

				if (player->local_player_index == NONE)
				{
					csmemmove(
						&statistic_buffer[insertion_index],
						&statistic_buffer[insertion_index + 1],
						maximum_count * sizeof(struct statistic_buffer) -
							(insertion_index + 1) * sizeof(struct statistic_buffer));
					statistic_buffer[maximum_count - 1] = outside_range[outside_range_index];
					break;
				}
			}
		}
	}

	csmemcpy(
		output,
		statistic_buffer,
		MIN(maximum_count, player_count) *
			sizeof(struct statistic_buffer));
	return MIN(maximum_count, player_count);
}

/* port: network co-op's scoreboard list (game_engine_rasterize_scoreboard):
the players in the game, as they joined */
static long populate_campaign_player_buffer(
	struct statistic_buffer *statistic_buffer)
{
	struct data_iterator iterator;
	struct player_datum *player;
	long player_count = 0;

	data_iterator_new(&iterator, player_data);
	while ((player = data_iterator_next(&iterator)) != NULL && player_count < MULTIPLAYER_MAXIMUM_PLAYERS)
	{
		if (player->quit_out_of_game)
			continue;
		csmemset(&statistic_buffer[player_count], 0, sizeof(*statistic_buffer));
		statistic_buffer[player_count++].player_index = iterator.datum_index;
	}

	return player_count;
}

/* port: the scoreboard of a full-screen view (game_engine_rasterize_in_game_score;
a split-screen view's keeps the Xbox's six rows): SCOREBOARD_SCALE times the
HUD's text, centred, on a panel (display.scoreboard_background). A team game's
players in a column for each team (display.scoreboard_team_layout), else in
order of score in one column, or two when one has too few rows; each with
the player's score, optionally kills and deaths, and the ping in a
network game (the host's measure: network_distributed.c). More players than
a page are scrolled to with the mouse wheel and Page Up/Down
(platform_scoreboard_scroll), a footer telling which are shown; opened, it
shows the viewer's own player's page. Network co-op's campaign, with no game
engine, lists its players as they joined, with their names and pings, and
with display.scoreboard_stats the enemies they killed and their deaths. */
enum
{
	/* the rows' widths (in the scoreboard's text, before it is scaled):
	place, name, score, ping (the last as wide as "Ping" or three digits,
	so that the columns centred are their text centred) */
	SCOREBOARD_PLACE_WIDTH = 45,
	SCOREBOARD_ICON_PREFIX_WIDTH = 44,
	SCOREBOARD_NAME_WIDTH = 195,
	SCOREBOARD_SCORE_WIDTH = 95,
	SCOREBOARD_PING_WIDTH = 40,
	SCOREBOARD_COLUMN_GAP = 40,
	/* the rows a column has: as many as fit between 6 rows of the screen
	from its top and 2 from its bottom (the motion sensor); the scoreboard
	is centred on the screen, but never nearer its top than 4 rows (the
	HUD's shields and health; its messages, such as "hold BACK for score",
	are hidden while the scoreboard shows) */
	SCOREBOARD_LAYOUT_TOP_ROWS = 6,
	SCOREBOARD_BOTTOM_ROWS = 2,
	SCOREBOARD_MINIMUM_TOP_ROWS = 4,
	/* the entries (or a team column's rows) a notch of the wheel scrolls */
	SCOREBOARD_WHEEL_STEP = 3,
};

#define SCOREBOARD_SCALE 0.75f
#define SCOREBOARD_MINIMUM_SCALE 0.6f

/* port: drawing and picking use the same layout for the frame. */
static struct
{
	real scale;
	/* (the campaign's score's places are a digit, none for a single player) */
	short place_width;
	short name_width;
	short score_width;
	short kills_width;
	short deaths_width;
} scoreboard_layout;

enum
{
	SCOREBOARD_CAMPAIGN_PLACE_WIDTH = 30,
	SCOREBOARD_CAMPAIGN_SCORE_WIDTH = 70,
	/* (its stops: scoreboard_draw_row) */
	SCOREBOARD_FIREFIGHT_COLUMN_WIDTH = 530,
	/* the multipliers' table (Difficulty, Skulls, Time, Total): where the
	skulls' and the time's columns start (the total's is the score's) */
	SCOREBOARD_MULTIPLIER_SKULLS_LEFT = 120,
	SCOREBOARD_MULTIPLIER_TIME_LEFT = 205,
};

/* network_distributed.c's */
long distributed_player_ping(short player_index);
/* port_config.c's */
int config_boolean(const char *name);
const char *config_string(const char *name);
unsigned long config_changes(void);
unsigned long ae_config_player_changes(void); /* AE hook */
/* cinematics.c's */
void draw_quad(rectangle2d *rectangle, pixel32 color);

/* display.scoreboard_background(_color): the panel behind the scoreboard's
text, its colour "red, green, blue, alpha" (0 to 255 each), or 0 for none */
static pixel32 scoreboard_background_color(
	void)
{
	static unsigned long read_at = (unsigned long)-1;
	static pixel32 color = 0;

	/* (read again when Settings changes it) */
	if (read_at != ae_config_player_changes()) /* AE hook */
	{
		char const *text = config_string("display.scoreboard_background_color");
		long parts[4] = { 16, 16, 16, 150 };
		short part;

		read_at = ae_config_player_changes(); /* AE hook */
		color = 0;
		if (!config_boolean("display.scoreboard_background"))
			return color;
		for (part = 0; part < 4 && text && *text; part++)
		{
			long value = 0;
			boolean digits = FALSE;

			while (*text == ' ' || *text == ',')
				text++;
			while (*text >= '0' && *text <= '9')
			{
				value = value * 10 + (*text++ - '0');
				digits = TRUE;
			}
			if (digits)
				parts[part] = PIN(value, 0, 255);
			while (*text && *text != ',')
				text++;
		}
		color = ((pixel32)parts[3] << 24) | ((pixel32)parts[0] << 16) | ((pixel32)parts[1] << 8) | (pixel32)parts[2];
	}

	return color;
}

static void get_player_mcc_rank_and_emblem(
	long player_index,
	struct firefight_mcc_rank_info *out_rank,
	struct firefight_emblem_info *out_emblem)
{
	struct player_datum const *p = (player_index != NONE) ? player_try_and_get(player_index) : NULL;
	long prof_idx = NONE;

	if (p && p->local_player_index != NONE && p->local_player_index < MAXIMUM_NUMBER_OF_LOCAL_PLAYERS)
	{
		prof_idx = player_ui_get_active_player_profile_index(p->local_player_index);
		if (out_rank)
			firefight_stats_get_mcc_rank(prof_idx, out_rank);
		if (out_emblem)
			firefight_stats_get_emblem(prof_idx, out_emblem);
		return;
	}
	if (p)
	{
		social_extensions_get_wide_name_rank_and_emblem(
			p->name,
			p->network_player_data.primary_color_index,
			out_rank,
			out_emblem);
		return;
	}
	if (out_rank)
		firefight_stats_get_mcc_rank(NONE, out_rank);
	if (out_emblem)
		firefight_stats_get_emblem(NONE, out_emblem);
}

/* port: for Firefight's report (port/linux/game/campaign_score.c) */
void game_engine_player_rank_and_emblem(
	long player_index,
	struct firefight_mcc_rank_info *out_rank,
	struct firefight_emblem_info *out_emblem)
{
	get_player_mcc_rank_and_emblem(player_index, out_rank, out_emblem);
}

/* Firefight's board: its score and its counts' columns each as wide as the others (Score, Kills, Assists, Deaths, Ping), and
the board as wide as the last one needs (in the scoreboard's text, before it is scaled) */
enum
{
	SCOREBOARD_FIREFIGHT_STAT_WIDTH = 70,
	SCOREBOARD_FIREFIGHT_BOARD_WIDTH = 235 + 5 * SCOREBOARD_FIREFIGHT_STAT_WIDTH,
};

/* a row of the scoreboard: its text (tab separated) from the column's left
(tabs: the column's stops), on the row below the title's (at top) */
static void scoreboard_draw_row(
	wchar_t const *string,
	boolean brighten,
	real_argb_color const *row_color,
	long row_index,
	short top,
	short left,
	boolean tabs)
{
	rectangle2d bounds = render.camera.window_bounds;
	long font_index = hud_get_font_index();
	/* (brightened as a copy: the team colours serve every row) */
	real_argb_color color = *row_color;
	short tab_stops[7];
	short tab_count = 4;
	struct font_header *font;
	long line_height;

	if (font_index == NONE)
		return;
	offset_rectangle2d(&bounds, -render.camera.viewport_bounds.x0, -render.camera.viewport_bounds.y0);
	font = font_definition_get(font_index);
	line_height = font->leading_height + font->descending_height + font->ascending_height;
	if (brighten)
	{
		color.red = MIN(color.red + 0.4f, 1.0f);
		color.green = MIN(color.green + 0.4f, 1.0f);
		color.blue = MIN(color.blue + 0.4f, 1.0f);
	}
	if (firefight_active())
	{
		tab_stops[0] = left;
		tab_stops[1] = (short)(left + 45 + SCOREBOARD_ICON_PREFIX_WIDTH);
		tab_stops[2] = (short)(left + 235);
		tab_stops[3] = (short)(left + 235 + SCOREBOARD_FIREFIGHT_STAT_WIDTH);
		tab_stops[4] = (short)(left + 235 + 2 * SCOREBOARD_FIREFIGHT_STAT_WIDTH);
		tab_stops[5] = (short)(left + 235 + 3 * SCOREBOARD_FIREFIGHT_STAT_WIDTH);
		tab_stops[6] = (short)(left + 235 + 4 * SCOREBOARD_FIREFIGHT_STAT_WIDTH);
		tab_count = 7;
	}
	else
	{
		tab_stops[0] = left;
		tab_stops[1] = (short)(left + scoreboard_layout.place_width + SCOREBOARD_ICON_PREFIX_WIDTH);
		tab_stops[2] = (short)(left + scoreboard_layout.place_width + scoreboard_layout.name_width);
		tab_stops[3] = (short)(tab_stops[2] + scoreboard_layout.score_width);
		tab_stops[4] = (short)(tab_stops[3] + scoreboard_layout.kills_width);
		tab_stops[5] = (short)(tab_stops[4] + scoreboard_layout.deaths_width);
		tab_count = scoreboard_layout.kills_width ? 6 : 4;
	}
	draw_string_set_tab_stops(tabs ? tab_stops : NULL, tabs ? tab_count : 0);
	/* (the row as wide as the screen once scaled) */
	bounds.x1 = (short)(bounds.x0 + (bounds.x1 - bounds.x0) / scoreboard_layout.scale);
	if (!tabs)
		bounds.x0 = left;
	bounds.y0 = (short)(top + row_index * line_height);
	bounds.y1 = (short)(bounds.y0 + line_height);
	draw_string_set_draw_mode(font_index, NONE, 0, 0, &color);
	rasterizer_draw_unicode_string(&bounds, NULL, NULL, 0, string);
	draw_string_set_tab_stops(NULL, 0);

	return;
}

/* sdl_platform.c's: the wheel's and Page Up/Down's moves of the open
scoreboard (notches and pages, down positive) */
void platform_scoreboard_scroll(int open, long *notches, long *pages);

/* the scoreboard's scroll (entries of one list, or rows of the team
columns), and whether it showed last frame (opened, it shows the viewer's
own player) */
static long scoreboard_scroll = 0;
static boolean scoreboard_open = FALSE;

/* display.scoreboard_team_layout: a team game's players in a column for each
team ("teams", the red team's on the left), or all in order of score
("score") */
static boolean scoreboard_team_columns(
	void)
{
	static short setting = NONE;
	static unsigned long read_at = (unsigned long)-1;

	if (read_at != ae_config_player_changes()) /* AE hook */
	{
		char const *value = config_string("display.scoreboard_team_layout");

		read_at = ae_config_player_changes(); /* AE hook */
		setting = value && !csstrcmp(value, "score") ? FALSE : TRUE;
	}

	return (boolean)setting;
}

/* port: a network game's scoreboard offers actions on another player */
enum
{
	_scoreboard_item_mute,
	_scoreboard_item_host_mute,
	_scoreboard_item_vote,
	_scoreboard_item_kick,
	_scoreboard_item_ban,
	_scoreboard_item_cancel,
	NUMBER_OF_SCOREBOARD_ITEMS,

	/* the menu's width (the scoreboard's text, before it is scaled) */
	SCOREBOARD_MENU_WIDTH = 220,
};

/* port: the menu under a player's name, or NONE when closed */
static struct
{
	long player_index;
	long row_index;
	short left;
	short pending_item;
} scoreboard_menu = { NONE, 0, 0, NONE };

/* port: a confirmation belongs to one visit to the menu */
static void scoreboard_menu_open(
	long player_index,
	long row_index,
	short left)
{
	scoreboard_menu.player_index = player_index;
	scoreboard_menu.row_index = row_index;
	scoreboard_menu.left = left;
	scoreboard_menu.pending_item = NONE;
}

/* port: a network game's scoreboard picked from with a controller (the
console and the phones have no mouse), while its Back holds it open (not
the one that shows by itself at a game's end): the right stick moves the pick
over the other machines' players, a flick at a time, and A votes to kick
the one picked (network_votekick_request: starts the vote, or votes in the
one against them). The controller's right stick and A are the game's again
when the scoreboard closes (halo_scoreboard_controller_set). */
#define SCOREBOARD_PICK_STICK 16000
#define SCOREBOARD_PICK_STICK_REST 8000

static struct
{
	long player_index;
	boolean stick_moved;
	boolean a_down;
} scoreboard_pick = { NONE, TRUE, TRUE };

/* the scoreboard closed: its scroll forgotten, the wheel the weapons' again */
static void game_engine_scoreboard_closed(
	void)
{
	if (scoreboard_open)
	{
		struct halo_ui_pointer pointer;

		scoreboard_open = FALSE;
		platform_scoreboard_scroll(FALSE, NULL, NULL);
		halo_scoreboard_pointer_update(FALSE, &pointer);
	}
	scoreboard_menu.player_index = NONE;
	/* (port: the controller's right stick and A, the game's again) */
	halo_scoreboard_controller_set(-1);
	scoreboard_pick.player_index = NONE;
	scoreboard_pick.stick_moved = TRUE;
	scoreboard_pick.a_down = TRUE;
}

/* the menu's items for the player: whether each is offered, and what it says */
static void scoreboard_menu_items(
	wchar_t (*labels)[48],
	boolean *offered)
{
	struct network_votekick_status status;
	short item;
	boolean confirm_vote = scoreboard_menu.pending_item == _scoreboard_item_vote;

	for (item = 0; item < NUMBER_OF_SCOREBOARD_ITEMS; item++)
	{
		offered[item] = FALSE;
		labels[item][0] = 0;
	}
	offered[_scoreboard_item_vote] = TRUE;
	if (network_votekick_get_status(&status) && status.kind == _network_vote_kick &&
		status.player_index == DATUM_INDEX_TO_ABSOLUTE_INDEX(scoreboard_menu.player_index) &&
		(status.voted || status.voted_no || !confirm_vote))
	{
		usprintf(labels[_scoreboard_item_vote], status.voted ? L"Voted to kick (%d of %d)" :
			status.voted_no ? L"Voted not to kick (%d of %d)" : L"Vote to kick (%d of %d)",
			status.votes, status.needed);
	}
	else
	{
		usprintf(labels[_scoreboard_item_vote], confirm_vote ? L"Kick vote: pick again" : L"Start a vote to kick");
	}
	/* (its machine's voice and text chat lines: this machine's own choice) */
	{
		struct player_datum *player = player_try_and_get(scoreboard_menu.player_index);

		if (player)
		{
			offered[_scoreboard_item_mute] = TRUE;
			usprintf(labels[_scoreboard_item_mute],
				network_voice_machine_muted(player->network_player_data.machine_index) ? L"Unmute voice and chat" :
					L"Mute voice and chat");
		}
	}
	if (network_votekick_host())
	{
		/* (the host's mute of their voice and lines, for every machine:
		network_chat.c) */
		offered[_scoreboard_item_host_mute] = TRUE;
		usprintf(labels[_scoreboard_item_host_mute],
			network_chat_host_mute_minutes((short)DATUM_INDEX_TO_ABSOLUTE_INDEX(scoreboard_menu.player_index)) ?
				L"Unmute for everyone" : L"Mute for everyone");
		offered[_scoreboard_item_kick] = TRUE;
		offered[_scoreboard_item_ban] = TRUE;
		usprintf(labels[_scoreboard_item_kick], L"Kick");
		usprintf(labels[_scoreboard_item_ban],
			scoreboard_menu.pending_item == _scoreboard_item_ban ? L"Ban: pick again to ban" : L"Ban");
	}
	offered[_scoreboard_item_cancel] = TRUE;
	usprintf(labels[_scoreboard_item_cancel], L"Cancel");
}

/* port: a stray click on the next name must only cancel. Keep Cancel
next to the name whether the menu fits below it or opens above it. */
static short scoreboard_menu_layout(
	boolean const *offered,
	long last_row,
	short *items,
	long *first_row)
{
	short item;
	short count = 0;
	short row = 0;
	boolean below;

	for (item = 0; item < NUMBER_OF_SCOREBOARD_ITEMS; item++)
		count += offered[item] ? 1 : 0;
	below = scoreboard_menu.row_index + 1 + count <= last_row;
	/* (row zero is the title. The margin above it fits the rest of a
	six-item menu even for the first player, on row two.) */
	*first_row = below ? scoreboard_menu.row_index + 1 : scoreboard_menu.row_index - count;
	if (below)
		items[row++] = _scoreboard_item_cancel;
	for (item = 0; item < NUMBER_OF_SCOREBOARD_ITEMS; item++)
	{
		if (item != _scoreboard_item_cancel && offered[item])
			items[row++] = item;
	}
	if (!below)
		items[row++] = _scoreboard_item_cancel;
	return row;
}

/* a rectangle of the scoreboard's text (laid out at full size, from left
and the row from the title's) as it is drawn: scaled about the title's top
left (bounds_left, top) */
static void scoreboard_rectangle(
	rectangle2d *rectangle,
	short bounds_left,
	short top,
	long line_height,
	short left,
	short width,
	long row_index,
	long row_count)
{
	rectangle->x0 = (short)(bounds_left + (left - bounds_left) * scoreboard_layout.scale);
	rectangle->x1 = (short)(rectangle->x0 + width * scoreboard_layout.scale);
	rectangle->y0 = (short)(top + row_index * line_height * scoreboard_layout.scale);
	rectangle->y1 = (short)(top + (row_index + row_count) * line_height * scoreboard_layout.scale);
}

static boolean scoreboard_point_in(
	rectangle2d const *rectangle,
	short x,
	short y)
{
	return x >= rectangle->x0 && x < rectangle->x1 && y >= rectangle->y0 && y < rectangle->y1;
}

/* the item picked, done */
static void scoreboard_menu_pick(
	short item)
{
	short player_index = (short)DATUM_INDEX_TO_ABSOLUTE_INDEX(scoreboard_menu.player_index);

	/* port: picking the other action cancels the first confirmation */
	if ((item == _scoreboard_item_vote || item == _scoreboard_item_ban) && scoreboard_menu.pending_item != item)
	{
		scoreboard_menu.pending_item = item;
		return;
	}
	switch (item)
	{
	case _scoreboard_item_vote:
		network_votekick_request(player_index);
		break;
	case _scoreboard_item_mute:
	{
		struct player_datum *player = player_try_and_get(scoreboard_menu.player_index);

		if (player)
		{
			long machine_index = player->network_player_data.machine_index;

			network_voice_mute_machine(machine_index, !network_voice_machine_muted(machine_index));
		}
		break;
	}
	case _scoreboard_item_host_mute:
		network_chat_host_mute(player_index, !network_chat_host_mute_minutes(player_index));
		break;
	case _scoreboard_item_kick:
		network_votekick_host_kick(player_index, FALSE);
		break;
	case _scoreboard_item_ban:
		network_votekick_host_kick(player_index, TRUE);
		break;
	default:
		break;
	}
	scoreboard_menu.player_index = NONE;
}

/* port: a player by their Delta profile's name, as long as the column (16
characters) */
#define SCOREBOARD_PROFILE_NAME_LENGTH 17
#if defined(HALO_GAME_BROWSER) && !defined(HALO_CONSOLE_NO_DELTA_PROFILE)
/* port/linux/game/profile_names.c's */
boolean profile_names_player(long player_index, wchar_t *name, long size);
#endif

/* port: the name a scoreboard shows a player by: their Delta profile's when
they share it (port/linux/game/profile_names.c; in buffer, as long as the
column), else their own */
static wchar_t const *scoreboard_player_name(
	long player_index,
	struct player_datum const *player,
	wchar_t *buffer,
	long size)
{
#if defined(HALO_GAME_BROWSER) && !defined(HALO_CONSOLE_NO_DELTA_PROFILE)
	if (profile_names_player(DATUM_INDEX_TO_ABSOLUTE_INDEX(player_index), buffer, size))
		return buffer;
#else
	(void)player_index;
	(void)buffer;
	(void)size;
#endif
	return player->name;
}
const wchar_t *ae_game_engine_scoreboard_name(long player_index, wchar_t *buffer, long size) { struct player_datum *player = player_try_and_get(player_index); return player ? scoreboard_player_name(player_index, player, buffer, size) : L""; } /* AE hook */

/* port: allow for the map's translated headings. A heading wider than
the available space falls back to the ordinary scoreboard. */
static short scoreboard_heading_width(
	wchar_t const *heading,
	short minimum)
{
	rectangle2d bounds = { 0 };
	rectangle2d ink;
	rectangle2d cursor;

	if (!heading[0])
		return minimum;
	bounds.x1 = 4096;
	bounds.y1 = 4096;
	draw_unicode_string_compute_bounds(&bounds, heading, &ink, &cursor);
	return (short)MAX(minimum, ink.x1 + 6);
}

static short scoreboard_column_width(
	boolean stats,
	short available,
	wchar_t const *score,
	wchar_t const *kills,
	wchar_t const *deaths)
{
	short fixed_width = SCOREBOARD_PLACE_WIDTH + SCOREBOARD_PING_WIDTH;

	scoreboard_layout.scale = SCOREBOARD_SCALE;
	scoreboard_layout.place_width = SCOREBOARD_PLACE_WIDTH;
	scoreboard_layout.name_width = SCOREBOARD_NAME_WIDTH;
	if (stats)
	{
		/* port: co-op has no score. Give its space to long names. */
		short name_width = SCOREBOARD_NAME_WIDTH + (score ? 0 : SCOREBOARD_SCORE_WIDTH);
		short score_width = score ? scoreboard_heading_width(score, 68) : 0;
		short kills_width = scoreboard_heading_width(kills, 52);
		short deaths_width = scoreboard_heading_width(deaths, 70);
		long width = fixed_width + name_width + score_width + kills_width + deaths_width;

		if (width * SCOREBOARD_SCALE <= available)
		{
			scoreboard_layout.name_width = name_width;
			scoreboard_layout.score_width = score_width;
			scoreboard_layout.kills_width = kills_width;
			scoreboard_layout.deaths_width = deaths_width;
			return (short)width;
		}
	}
	scoreboard_layout.score_width = SCOREBOARD_SCORE_WIDTH;
	scoreboard_layout.kills_width = 0;
	scoreboard_layout.deaths_width = 0;
	return (short)(fixed_width + SCOREBOARD_NAME_WIDTH + SCOREBOARD_SCORE_WIDTH);
}

static void scoreboard_fit_columns(
	short available,
	short column_width,
	short gap)
{
	real fit = (real)available / (2 * column_width + gap + 1);

	if (fit >= SCOREBOARD_MINIMUM_SCALE && fit < SCOREBOARD_SCALE)
		scoreboard_layout.scale = fit;
}

static long scoreboard_scroll_position(
	long position,
	long notches,
	long pages,
	long page,
	long total)
{
	position += notches * SCOREBOARD_WHEEL_STEP + pages * page;
	return PIN(position, 0, MAX(total - page, 0));
}

/* the rows of players a column has at the scoreboard's scale */
static long scoreboard_row_count(
	rectangle2d const *bounds,
	long line_height,
	long head_rows,
	long extra_rows)
{
	long rows = (long)((bounds->y1 - SCOREBOARD_LAYOUT_TOP_ROWS * line_height) / scoreboard_layout.scale / line_height) - head_rows -
		SCOREBOARD_BOTTOM_ROWS - extra_rows;

	return MAX(rows, 1);
}

static void game_engine_rasterize_scoreboard(
	long player_index,
	real alpha)
{
	struct statistic_buffer ranked[MULTIPLAYER_MAXIMUM_PLAYERS];
	/* (the players of each column's list, as indices into ranked: a team
	game's by team, else all in one list over both columns) */
	short lists[2][MULTIPLAYER_MAXIMUM_PLAYERS];
	long list_counts[2] = { 0, 0 };
	wchar_t row_string[256];
	wchar_t score_string[256];
	wchar_t title_string[80];
	wchar_t kills_string[16];
	wchar_t deaths_string[16];
	wchar_t ping_string[16];
	real_argb_color text_color;
	real_argb_color team_colors[2];
	real_argb_color color;
	rectangle2d bounds = render.camera.window_bounds;
	boolean has_teams = game_engine_has_teams();
	boolean network = game_connection() == _game_connection_network_client ||
		game_connection() == _game_connection_network_server;
	boolean campaign = !game_engine;
	/* port: the campaign's score (game.campaign_score), each player's in
	the score's column, the players in order of it */
	boolean scored = campaign && campaign_score_enabled();
	/* (the rows over the players': the title and the columns' heading, and
	the campaign's score's multipliers, a heading and their values, between) */
	long head_rows = scored ? 4 : 2;
	wchar_t place_string[16];
	wchar_t name_string[16];
	boolean team_columns;
	long font_index = hud_get_font_index();
	long string_list_index;
	long line_height;
	long rows;
	long columns;
	long ranked_count;
	long total;
	long page;
	long shown_rows;
	long index;
	boolean stats = config_boolean("display.scoreboard_stats");
	short column_width;
	short gap;
	short width;
	short left;
	short top;
	wchar_t *column_name;
	wchar_t *score_name;
	wchar_t *kills_name;
	wchar_t *deaths_name;
	wchar_t *ping_name;
	/* port: the pointer (1: picking; -1: none on this platform), where it
	is in the drawing's coordinates, and whether its click was taken */
	struct halo_ui_pointer pointer;
	int pointer_state;
	short pointer_x;
	short pointer_y;
	short click_x;
	short click_y;
	boolean clicked;
	struct network_votekick_status vote;
	boolean voting;
	/* port: picking with the controller (scoreboard_pick), and its right
	stick and A this frame */
	boolean picking = FALSE;
	short pick_stick_x = 0;
	short pick_stick_y = 0;
	int pick_a = 0;
	long extra_rows;
	long next_row;
	wchar_t menu_labels[NUMBER_OF_SCOREBOARD_ITEMS][48];
	boolean menu_offered[NUMBER_OF_SCOREBOARD_ITEMS];
	short menu_items[NUMBER_OF_SCOREBOARD_ITEMS];
	short menu_item_count = 0;
	long menu_first_row = 0;
	long last_row;

	if (font_index == NONE)
		return;
	offset_rectangle2d(&bounds, -render.camera.viewport_bounds.x0, -render.camera.viewport_bounds.y0);
	{
		struct font_header *font = font_definition_get(font_index);

		line_height = font->leading_height + font->descending_height + font->ascending_height;
	}
	if (line_height <= 0)
		return;
	/* (port: a network game's lines beneath, the vote running and how to
	pick a player, have their rows) */
	pointer_state = halo_scoreboard_pointer_update(network && network_votekick_available(), &pointer);
	if (campaign && ae_companion_squad_only()) pointer_state = -1; /* AE hook */
	voting = network && network_votekick_get_status(&vote);
	if (network && network_votekick_available())
	{
		struct player_datum *viewer = player_try_and_get(player_index);

		picking = viewer && viewer->local_player_index != NONE &&
			halo_scoreboard_controller_read(viewer->local_player_index, &pick_stick_x, &pick_stick_y, &pick_a);
	}
	halo_scoreboard_controller_set(picking ? player_try_and_get(player_index)->local_player_index : -1);
	/* (A and the stick, held as Back is pressed, count once let go of) */
	if (!picking)
	{
		scoreboard_pick.stick_moved = TRUE;
		scoreboard_pick.a_down = TRUE;
	}
	extra_rows = (voting ? 1 : 0) + (network && (pointer_state >= 0 || picking) ? 1 : 0);
	if (campaign)
	{
		ranked_count = populate_campaign_player_buffer(ranked);
		if (scored)
		{
			for (index = 0; index < ranked_count; index++)
				ranked[index].custom = campaign_score_player_points(ranked[index].player_index);
			/* (the most points first; those even, as they joined) */
			for (index = 1; index < ranked_count; index++)
			{
				struct statistic_buffer entry = ranked[index];
				long other = index;

				for (; other > 0 && ranked[other - 1].custom < entry.custom; other--)
					ranked[other] = ranked[other - 1];
				ranked[other] = entry;
			}
		}
	}
	else
	{
		statistic_buffer_in_game_only = TRUE;
		ranked_count = populate_statistic_buffer(ranked, _postgame_statistic_ranking, FALSE);
		statistic_buffer_in_game_only = FALSE;
	}
	if (!campaign && pointer_state <= 0 && ae_scoreboard_on()) { long ae_notches = 0, ae_pages = 0; halo_scoreboard_controller_set(-1); platform_scoreboard_scroll(TRUE, &ae_notches, &ae_pages); if (!scoreboard_open) { scoreboard_open = TRUE; scoreboard_scroll = NONE; } scoreboard_scroll = ae_scoreboard_draw(player_index, alpha, (const struct ae_scoreboard_stat *)ranked, ranked_count, scoreboard_scroll, ae_notches, ae_pages); return; } /* AE hook */
	string_list_index = tag_loaded('ustr', "ui\\multiplayer_game_text");
	column_name = string_list_index != NONE && !campaign ? unicode_string_list_get_string(string_list_index, 0x43) : L"";
	score_name = string_list_index != NONE ? unicode_string_list_get_string(string_list_index, 0x44) : L"";
	/* (the carnage report's names for them) */
	kills_name = string_list_index != NONE && stats ? unicode_string_list_get_string(string_list_index, 0x45) : L"";
	deaths_name = string_list_index != NONE && stats ? unicode_string_list_get_string(string_list_index, 0x47) : L"";
	ping_name = string_list_index != NONE ? unicode_string_list_get_string(string_list_index, 191) : L"";
	score_string[0] = 0;
	if (!campaign)
		game_engine->format_score_name(score_string);
	else if (scored)
		usprintf(score_string, L"Score");
	/* (Firefight has its own columns, the campaign's score its own too) */
	if (firefight_active() || scored)
		stats = FALSE;
	/* port: scale both columns together on narrow screens. */
	if (stats)
		draw_string_set_draw_mode(font_index, NONE, 0, 0, global_real_argb_white);
	column_width = scoreboard_column_width(stats, (short)(bounds.x1 - bounds.x0), campaign ? NULL : score_string,
		kills_name, deaths_name);
	stats = scoreboard_layout.kills_width != 0;
	if (firefight_active())
		column_width = SCOREBOARD_FIREFIGHT_BOARD_WIDTH; /* AE hook */
	/* (the campaign's score's columns across the whole of the board: the
	name from the title's start, the score at its end, or the ping's) */
	if (scored)
	{
		scoreboard_layout.place_width = ranked_count > 1 ? SCOREBOARD_CAMPAIGN_PLACE_WIDTH : 0;
		scoreboard_layout.score_width = SCOREBOARD_CAMPAIGN_SCORE_WIDTH;
		scoreboard_layout.name_width = (short)(column_width - (network ? SCOREBOARD_PING_WIDTH : 0) -
			scoreboard_layout.place_width - scoreboard_layout.score_width);
	}
	gap = stats ? 20 : SCOREBOARD_COLUMN_GAP;
	rows = scoreboard_row_count(&bounds, line_height, head_rows, extra_rows);
	if (stats && ((has_teams && scoreboard_team_columns()) || ranked_count > rows))
	{
		scoreboard_fit_columns((short)(bounds.x1 - bounds.x0), column_width, gap);
		rows = scoreboard_row_count(&bounds, line_height, head_rows, extra_rows);
	}
	width = (short)((bounds.x1 - bounds.x0) / scoreboard_layout.scale);
	team_columns = !firefight_active() && has_teams && scoreboard_team_columns() && width >= 2 * column_width + gap;
	for (index = 0; index < ranked_count; index++)
	{
		struct player_datum *player = player_try_and_get(ranked[index].player_index);
		short list = team_columns && player ? (short)PIN(player->team_index, 0, 1) : 0;

		if (firefight_active() && player && player->team_index != 0)
			continue;
		lists[list][list_counts[list]++] = (short)index;
	}
	/* (a page: the rows of both team columns, or both columns of one list;
	the scroll in rows of the team columns, or entries of the list) */
	if (team_columns)
	{
		columns = 2;
		total = MAX(list_counts[0], list_counts[1]);
		page = rows;
	}
	else if (firefight_active())
	{
		columns = 1;
		total = list_counts[0];
		page = rows;
	}
	else
	{
		columns = list_counts[0] > rows && width >= 2 * column_width + gap ? 2 : 1;
		total = list_counts[0];
		page = rows * columns;
	}
	/* (opened, at the viewer's own player's page; then where the wheel and
	Page Up/Down take it) */
	{
		long notches = 0;
		long pages = 0;

		platform_scoreboard_scroll(TRUE, &notches, &pages);
		if (!scoreboard_open)
		{
			scoreboard_open = TRUE;
			scoreboard_scroll = 0;
			for (index = 0; index < 2; index++)
			{
				long position;

				for (position = 0; position < list_counts[index]; position++)
				{
					if (ranked[lists[index][position]].player_index == player_index)
						scoreboard_scroll = position / page * page;
				}
			}
		}
		scoreboard_scroll = scoreboard_scroll_position(scoreboard_scroll, notches, pages, page, total);
	}
	/* port: the controller's pick moved (a flick of the right stick: along
	its list up and down, to the other team's column or the next column of
	the list left and right), shown (the scroll following it), and voted
	against with A */
	if (picking)
	{
		long pick_list = NONE;
		long pick_position = NONE;
		long list;
		long position;

		for (list = 0; list < 2 && pick_list == NONE; list++)
		{
			for (position = 0; position < list_counts[list]; position++)
			{
				if (ranked[lists[list][position]].player_index == scoreboard_pick.player_index)
				{
					pick_list = list;
					pick_position = position;
					break;
				}
			}
		}
		if (abs(pick_stick_x) < SCOREBOARD_PICK_STICK_REST && abs(pick_stick_y) < SCOREBOARD_PICK_STICK_REST)
		{
			scoreboard_pick.stick_moved = FALSE;
		}
		else if (!scoreboard_pick.stick_moved &&
			(abs(pick_stick_x) >= SCOREBOARD_PICK_STICK || abs(pick_stick_y) >= SCOREBOARD_PICK_STICK))
		{
			long step = 0;
			long wanted_list;
			long wanted_position;

			scoreboard_pick.stick_moved = TRUE;
			if (pick_list == NONE)
			{
				/* (the first flick picks the first player shown) */
				wanted_list = 0;
				wanted_position = scoreboard_scroll;
				step = 1;
			}
			else if (abs(pick_stick_y) >= abs(pick_stick_x))
			{
				wanted_list = pick_list;
				step = pick_stick_y > 0 ? -1 : 1;
				wanted_position = pick_position + step;
			}
			else if (team_columns)
			{
				wanted_list = 1 - pick_list;
				wanted_position = MIN(pick_position, list_counts[wanted_list] - 1);
				step = -1;
			}
			else
			{
				wanted_list = 0;
				step = pick_stick_x > 0 ? 1 : -1;
				wanted_position = pick_position + step * rows;
				wanted_position = PIN(wanted_position, 0, list_counts[0] - 1);
			}
			/* (this machine's own players are not picked: past them) */
			for (position = wanted_position; step && position >= 0 && position < list_counts[wanted_list];
				position += step)
			{
				struct player_datum *candidate =
					player_try_and_get(ranked[lists[wanted_list][position]].player_index);

				if (candidate && candidate->local_player_index == NONE)
				{
					scoreboard_pick.player_index = ranked[lists[wanted_list][position]].player_index;
					pick_list = wanted_list;
					pick_position = position;
					break;
				}
			}
		}
		if (pick_list != NONE)
		{
			/* (the rows a page shows of the pick's list) */
			long shown = team_columns ? rows : page;

			if (pick_position < scoreboard_scroll)
				scoreboard_scroll = pick_position;
			else if (pick_position >= scoreboard_scroll + shown)
				scoreboard_scroll = pick_position - shown + 1;
			scoreboard_scroll = PIN(scoreboard_scroll, 0, MAX(total - page, 0));
		}
		else
		{
			scoreboard_pick.player_index = NONE;
		}
		if (pick_a && !scoreboard_pick.a_down && scoreboard_pick.player_index != NONE)
			network_votekick_request((short)DATUM_INDEX_TO_ABSOLUTE_INDEX(scoreboard_pick.player_index));
		scoreboard_pick.a_down = pick_a != 0;
	}
	left = (short)(bounds.x0 + (width - (columns * column_width + (columns - 1) * gap)) / 2);
	/* (centred on the rows shown: the title's, the heading's, the longest
	column's, and the footer telling where the scroll is) */
	shown_rows = MIN(rows, total);
	if (total > page)
		shown_rows++;
	shown_rows += extra_rows;
	{
		real height = (head_rows + shown_rows) * line_height * scoreboard_layout.scale;

		top = (short)(bounds.y0 + ((bounds.y1 - bounds.y0) - height) / 2);
		top = MAX(top, (short)(SCOREBOARD_MINIMUM_TOP_ROWS * line_height));
		/* (the panel behind it, half a row beyond its text, fading with it) */
		{
			pixel32 background = scoreboard_background_color();
			real padding = 0.5f * line_height * scoreboard_layout.scale;
			real block_width = (columns * column_width + (columns - 1) * gap) * scoreboard_layout.scale;
			real block_left = bounds.x0 + (left - bounds.x0) * scoreboard_layout.scale;

			if (background >> 24)
			{
				rectangle2d panel;
				long panel_alpha = (long)((background >> 24) * PIN(alpha, 0.0f, 1.0f) + 0.5f);

				panel.x0 = (short)(block_left - padding);
				/* (the ping, nearly as wide as its column, given room) */
				panel.x1 = (short)(block_left + block_width + padding + 8.0f * scoreboard_layout.scale);
				panel.y0 = (short)(top - padding);
				panel.y1 = (short)(top + height + padding);
				draw_quad(&panel, ((pixel32)panel_alpha << 24) | (background & 0x00FFFFFF));
			}
		}
	}
	rasterizer_text_set_scale(scoreboard_layout.scale, (real)bounds.x0, (real)top);

	/* port: the pointer's click, on the menu's items (where they are
	drawn), else on a player's row (below); one elsewhere closes the menu */
	pointer_x = (short)(pointer.x - render.camera.viewport_bounds.x0);
	pointer_y = (short)(pointer.y - render.camera.viewport_bounds.y0);
	click_x = (short)(pointer.click_x - render.camera.viewport_bounds.x0);
	click_y = (short)(pointer.click_y - render.camera.viewport_bounds.y0);
	clicked = pointer_state > 0 && pointer.left_clicks > 0;
	/* (the menu opens below its row, beyond the scoreboard if need be, but
	above the motion sensor's rows) */
	last_row = (long)((bounds.y1 - top) / (line_height * scoreboard_layout.scale)) - SCOREBOARD_BOTTOM_ROWS;
	if (pointer_state <= 0 || (scoreboard_menu.player_index != NONE && !player_try_and_get(scoreboard_menu.player_index)))
		scoreboard_menu.player_index = NONE;
	if (scoreboard_menu.player_index != NONE)
	{
		scoreboard_menu_items(menu_labels, menu_offered);
		menu_item_count = scoreboard_menu_layout(menu_offered, last_row, menu_items, &menu_first_row);
		if (clicked)
		{
			rectangle2d rectangle;
			short row;

			for (row = 0; row < menu_item_count && clicked; row++)
			{
				scoreboard_rectangle(&rectangle, bounds.x0, top, line_height, scoreboard_menu.left,
					SCOREBOARD_MENU_WIDTH, menu_first_row + row, 1);
				if (scoreboard_point_in(&rectangle, click_x, click_y))
				{
					scoreboard_menu_pick(menu_items[row]);
					clicked = FALSE;
				}
			}
			if (clicked)
				scoreboard_menu.player_index = NONE;
			else if (scoreboard_menu.player_index != NONE)
				scoreboard_menu_items(menu_labels, menu_offered);
		}
	}

	team_colors[0].alpha = alpha;
	team_colors[0].red = 0.6f;
	team_colors[0].green = 0.3f;
	team_colors[0].blue = 0.3f;
	team_colors[1].alpha = alpha;
	team_colors[1].red = 0.3f;
	team_colors[1].green = 0.3f;
	team_colors[1].blue = 0.6f;

	/* (the level's title, its time at the other end of the row) */
	if (scored)
		campaign_score_level_title(title_string, NUMBEROF(title_string));
	else if (campaign)
		usprintf(title_string, L"Co-op");
	else
		game_engine_generate_title_string(title_string, player_index);
	color.alpha = alpha;
	color.red = color.green = color.blue = 0.7f;
	scoreboard_draw_row(title_string, FALSE, &color, 0, top, left, FALSE);
	/* port: the level's time, right at the end of the scoreboard's columns */
	if (scored)
	{
		rectangle2d score_bounds;
		wchar_t total_string[24];

		campaign_score_time_text(total_string, NUMBEROF(total_string));
		score_bounds.x0 = left;
		score_bounds.x1 = (short)(left + columns * column_width + (columns - 1) * gap);
		score_bounds.y0 = top;
		score_bounds.y1 = (short)(top + line_height);
		/* (right justified: 1) */
		draw_string_set_draw_mode(font_index, NONE, 1, 0, &color);
		rasterizer_draw_unicode_string(&score_bounds, NULL, NULL, 0, total_string);
	}
	/* port: the campaign's score's multipliers now, a column each across
	the board: the difficulty's, the skulls', the time's and their total */
	if (scored)
	{
		real const multipliers[4] =
		{
			campaign_score_difficulty_multiplier(),
			campaign_score_skulls_multiplier(),
			campaign_score_time_multiplier(),
			campaign_score_total_multiplier(),
		};
		wchar_t const *const headings[4] = { L"Difficulty", L"Skulls", L"Time", L"Total" };
		/* (where each starts: the difficulty's at the left, room past its
		heading, the widest; the total's over the players' scores) */
		short const cell_lefts[4] =
		{
			0,
			SCOREBOARD_MULTIPLIER_SKULLS_LEFT,
			SCOREBOARD_MULTIPLIER_TIME_LEFT,
			(short)(scoreboard_layout.place_width + scoreboard_layout.name_width),
		};
		real_argb_color value_color;
		short cell;

		value_color = *hud_get_text_color(&text_color);
		value_color.alpha = alpha;
		for (cell = 0; cell < 4; cell++)
		{
			wchar_t value_string[16];

			color.alpha = alpha;
			color.red = color.green = color.blue = 0.5f;
			scoreboard_draw_row(headings[cell], FALSE, &color, 1, top, (short)(left + cell_lefts[cell]), FALSE);
			campaign_score_multiplier_text(multipliers[cell], value_string, NUMBEROF(value_string));
			scoreboard_draw_row(value_string, cell == 3, &value_color, 2, top, (short)(left + cell_lefts[cell]),
				FALSE);
		}
	}

	/* port: bounded (the map's column names) */
	if (firefight_active())
	{
		usnprintf(
			row_string,
			NUMBEROF(row_string),
			L"\t%s\t%s\t%s\tKills\tAssists\tDeaths\tPing",
			column_name[0] ? column_name : L"Place",
			score_name[0] ? score_name : L"Player",
			score_string[0] ? score_string : L"Score");
	}
	else if (stats)
		usnprintf(row_string, NUMBEROF(row_string), L"\t%s\t%s\t%s\t%s\t%s\t%s", column_name, score_name,
			score_string, kills_name, deaths_name, network ? ping_name : L"");
	else
	{
		usnprintf(row_string, NUMBEROF(row_string), L"\t%s\t%s\t%s\t%s", column_name, score_name, score_string,
			network ? ping_name : L"");
	}
	row_string[NUMBEROF(row_string) - 1] = 0;
	{
		long column;

		for (column = 0; column < columns; column++)
		{
			/* (a team column's heading in its team's colour, brightened) */
			if (team_columns || firefight_active())
			{
				color = team_colors[firefight_active() ? 0 : column];
				color.red = MIN(color.red + 0.25f, 1.0f);
				color.green = MIN(color.green + 0.25f, 1.0f);
				color.blue = MIN(color.blue + 0.25f, 1.0f);
			}
			else
			{
				color.alpha = alpha;
				color.red = color.green = color.blue = 0.5f;
			}
			scoreboard_draw_row(row_string, FALSE, &color, head_rows - 1, top,
				(short)(left + column * (column_width + gap)), TRUE);
		}
	}

	/* each slot of the page: a team column's row, or a place in the list */
	for (index = 0; index < rows * columns; index++)
	{
		long column = team_columns ? index % 2 : index / rows;
		long row = team_columns ? index / 2 : index % rows;
		long list = team_columns ? column : 0;
		long position = scoreboard_scroll + (team_columns ? row : index);
		struct statistic_buffer *entry;
		struct player_datum *player;
		wchar_t *status_string;
		real_argb_color *row_color;
		long ping = NONE;
		boolean ping_colored;

		if (row >= rows || position >= list_counts[list])
			continue;
		entry = &ranked[lists[list][position]];
		player = player_try_and_get(entry->player_index);
		if (!player)
			continue;
		color = *hud_get_text_color(&text_color);
		color.alpha = alpha;
		score_string[0] = 0;
		status_string = score_string;
		place_string[0] = 0;
		if (scored)
		{
			long place = 1;
			long other;

			/* (ties share their place; a single player has none) */
			for (other = 0; other < ranked_count; other++)
			{
				if (ranked[other].custom > entry->custom)
					place++;
			}
			if (ranked_count > 1)
				usprintf(place_string, L"%ld", place);
			usprintf(score_string, L"%ld", entry->custom);
		}
		if (!campaign)
		{
			game_engine->format_player_score(entry->player_index, score_string);
			if (game_engine_player_is_out_of_lives(entry->player_index))
				status_string = string_list_index != NONE ? unicode_string_list_get_string(string_list_index, 0x8A) : L"";
			else if (player->quit_out_of_game)
				status_string = string_list_index != NONE ? unicode_string_list_get_string(string_list_index, 0x8B) : L"";
		}
		/* port: a campaign's player of this machine has no name of their
		own: their profile's (campaign_score.c) */
		if (campaign)
			campaign_score_player_display_name(entry->player_index, name_string, NUMBEROF(name_string));
		else
			usnprintf(name_string, NUMBEROF(name_string), L"%s", player->name);
		ping_string[0] = 0;
		if (network)
		{
			/* port: as this machine times it, with the latency meter on
			(latency_meter.c); else the host's measure, as before */
			ping = latency_meter_player_ping((short)DATUM_INDEX_TO_ABSOLUTE_INDEX(entry->player_index));

			/* (three digits at most: its column's width) */
			if (ping == NONE)
				usprintf(ping_string, L"-");
			else if (ping > 999)
				usprintf(ping_string, L"999+");
			else
				usprintf(ping_string, L"%ld", ping);
		}
		if (campaign && ae_companion_squad_row(entry->player_index)) { ping = NONE; ping_string[0] = 0; } /* AE hook */
		/* port: with the latency meter on, a known ping is drawn on its own,
		in the meter's colour for it (display.latency_meter) */
		ping_colored = ping != NONE && latency_meter_shown();
		if (firefight_active())
		{
			usnprintf(
				row_string,
				NUMBEROF(row_string),
				L"\t%s\t%s\t%s\t%ld\t%ld\t%ld\t%s",
				get_place_string(entry),
				name_string,
				status_string,
				(long)firefight_player_kills(entry->player_index),
				(long)firefight_player_assists(entry->player_index),
				(long)player->statistics.deaths,
				ping_colored ? L"" : (ping_string[0] ? ping_string : L"0"));
		}
		else if (stats)
		{
			usprintf(kills_string, L"%d", (long)player->statistics.kills[0]);
			usprintf(deaths_string, L"%d", (long)player->statistics.deaths);
			usnprintf(row_string, NUMBEROF(row_string), L"\t%s\t%s\t%s\t%s\t%s\t%s",
				campaign ? place_string : get_place_string(entry), name_string, status_string, kills_string,
				deaths_string, ping_colored ? L"" : ping_string);
		}
		else
		{
			usnprintf(
				row_string,
				NUMBEROF(row_string),
				L"\t%s\t%s\t%s\t%s",
				campaign ? place_string : get_place_string(entry),
				name_string,
				status_string,
				ping_colored ? L"" : ping_string);
		}
		row_string[NUMBEROF(row_string) - 1] = 0;
		row_color = firefight_active() ? &team_colors[0] :
			(has_teams ? &team_colors[PIN(player->team_index, 0, 1)] : &color);
		/* port: [Rank] [Medal] Name [Platform icon] */
		{
			rectangle2d icon_col;
			rectangle2d prefix_rect;
			rectangle2d text;
			rectangle2d ink;
			rectangle2d cursor;
			short row_left = (short)(left + column * (column_width + gap));
			short prefix_left = firefight_active() ? (short)(row_left + 45) : (short)(row_left + scoreboard_layout.place_width);
			short name_col_left = (short)(prefix_left + SCOREBOARD_ICON_PREFIX_WIDTH);
			short name_col_width = firefight_active() ? (235 - 45 - SCOREBOARD_ICON_PREFIX_WIDTH) : (short)(scoreboard_layout.name_width - SCOREBOARD_ICON_PREFIX_WIDTH);
			short size;
			short middle;
			short cur_x;

			text.x0 = name_col_left;
			text.x1 = (short)(text.x0 + name_col_width);
			text.y0 = (short)(top + (head_rows + row) * line_height);
			text.y1 = (short)(text.y0 + line_height);
			draw_string_set_draw_mode(font_index, NONE, 0, 0, row_color);
			draw_unicode_string_compute_bounds(&text, name_string, &ink, &cursor);
			middle = (short)(top + (draw_unicode_string_capital_middle(&text, name_string) - top) * scoreboard_layout.scale);
			scoreboard_rectangle(&prefix_rect, bounds.x0, top, line_height, prefix_left, SCOREBOARD_ICON_PREFIX_WIDTH, head_rows + row, 1);
			scoreboard_rectangle(&icon_col, bounds.x0, top, line_height, text.x0, name_col_width, head_rows + row, 1);
			size = (short)((icon_col.y1 - icon_col.y0) * 2 / 3);
			cur_x = (short)(bounds.x0 + (MAX(ink.x1, text.x0) - bounds.x0) * scoreboard_layout.scale + 4);

#if OPENCE_ENABLE_SERVICE_RANK
			{
				struct firefight_mcc_rank_info rk;
				struct firefight_emblem_info emb;
				short badge_sz = (short)MAX(12, (prefix_rect.y1 - prefix_rect.y0) - 2);
				short badge_y = (short)(middle - badge_sz / 2);

				get_player_mcc_rank_and_emblem(entry->player_index, &rk, &emb);
				firefight_draw_mcc_rank_icon(
					prefix_rect.x0,
					badge_y,
					badge_sz,
					rk.tour_number,
					rk.rank_in_tour,
					alpha);
				firefight_draw_player_emblem(
					(short)(prefix_rect.x0 + badge_sz + 2),
					badge_y,
					badge_sz,
					&emb,
					alpha);
			}
#endif

			if (network && (network_voice_machine_speaking(player->network_player_data.machine_index) ||
				network_voice_machine_muted(player->network_player_data.machine_index)))
			{
				if (cur_x + size <= icon_col.x1)
				{
					rectangle2d icon;
					icon.x0 = cur_x;
					icon.x1 = (short)(cur_x + size);
					icon.y0 = (short)(middle - size / 2);
					icon.y1 = (short)(icon.y0 + size);
					network_voice_draw_icon(&icon, network_voice_machine_muted(player->network_player_data.machine_index),
						alpha);
					cur_x = (short)(cur_x + size + 4);
				}
			}
			if (network)
			{
				short platform = platform_icon_for_machine(player->network_player_data.machine_index);
				if (platform != _platform_icon_none && cur_x + size <= icon_col.x1)
				{
					rectangle2d icon;
					icon.x0 = cur_x;
					icon.x1 = (short)(cur_x + size);
					icon.y0 = (short)(middle - size / 2);
					icon.y1 = (short)(icon.y0 + size);
					platform_icon_draw(platform, &icon,
						((pixel32)(long)(255.0f * PIN(alpha, 0.0f, 1.0f) + 0.5f) << 24) | 0x00FFFFFF);
					cur_x = (short)(cur_x + size + 4);
				}
			}
		}
		/* port: the player picked with the controller, lit */
		if (picking && entry->player_index == scoreboard_pick.player_index)
		{
			rectangle2d rectangle;
			short row_left = (short)(left + column * (column_width + gap));

			scoreboard_rectangle(&rectangle, bounds.x0, top, line_height, row_left, column_width,
				head_rows + row, 1);
			draw_quad(&rectangle, ((pixel32)(long)(110 * PIN(alpha, 0.0f, 1.0f)) << 24) | 0x00FFFFFF);
		}
		/* port: another machine's player, picked with the pointer: lit
		under it (not under the menu), and its menu opened when clicked */
		if (pointer_state > 0 && player->local_player_index == NONE && !ae_companion_squad_row(entry->player_index)) /* AE hook */
		{
			rectangle2d rectangle;
			rectangle2d menu_rectangle;
			short row_left = (short)(left + column * (column_width + gap));

			scoreboard_rectangle(&rectangle, bounds.x0, top, line_height, row_left, column_width,
				head_rows + row, 1);
			scoreboard_rectangle(&menu_rectangle, bounds.x0, top, line_height, scoreboard_menu.left,
				SCOREBOARD_MENU_WIDTH, menu_first_row, menu_item_count);
			if (scoreboard_point_in(&rectangle, pointer_x, pointer_y) &&
				(scoreboard_menu.player_index == NONE || !scoreboard_point_in(&menu_rectangle, pointer_x, pointer_y)))
			{
				draw_quad(&rectangle, ((pixel32)(long)(80 * PIN(alpha, 0.0f, 1.0f)) << 24) | 0x00FFFFFF);
			}
			if (clicked && scoreboard_point_in(&rectangle, click_x, click_y))
			{
				scoreboard_menu_open(entry->player_index, head_rows + row, (short)(row_left + scoreboard_layout.place_width));
				clicked = FALSE;
			}
		}
		scoreboard_draw_row(
			row_string,
			player_index == entry->player_index,
			row_color,
			head_rows + row,
			top,
			(short)(left + column * (column_width + gap)),
			TRUE);
		if (ping_colored)
		{
			real_argb_color ping_color;

			latency_meter_color(ping, &ping_color);
			ping_color.alpha = alpha;
			if (firefight_active())
				usnprintf(row_string, NUMBEROF(row_string), L"\t\t\t\t\t\t\t%s", ping_string);
			else
				usnprintf(row_string, NUMBEROF(row_string), stats ? L"\t\t\t\t\t\t%s" : L"\t\t\t\t%s", ping_string);
			row_string[NUMBEROF(row_string) - 1] = 0;
			scoreboard_draw_row(
				row_string,
				FALSE,
				&ping_color,
				head_rows + row,
				top,
				(short)(left + column * (column_width + gap)),
				TRUE);
		}
	}
	/* (where the scroll is, and how to move it) */
	if (total > page)
	{
		long first = scoreboard_scroll + 1;
		long last = MIN(scoreboard_scroll + page, total);

		color.alpha = alpha;
		color.red = color.green = color.blue = 0.6f;
		usprintf(row_string, L"%ld-%ld of %ld   (Page Up / Page Down, mouse wheel)", first, last, total);
		scoreboard_draw_row(row_string, FALSE, &color, head_rows + rows, top, left, FALSE);
	}
	/* port: the vote running, and how to pick a player */
	next_row = head_rows + MIN(rows, total) + (total > page ? 1 : 0);
	if (voting)
	{
		struct data_iterator iterator;
		struct player_datum *target;
		wchar_t const *name = L"?";
		/* port: offer the vote keys only once they count */
		wchar_t const *note = vote.voted ? L" (you voted yes)" : vote.voted_no ? L" (you voted no)" :
			!vote.may_vote ? L" (too new to vote)" :
			network_vote_wait_seconds(vote.seconds_left) ? L" (opens soon)" : L"  F1 yes, F2 no";

		data_iterator_new(&iterator, player_data);
		while (vote.kind == _network_vote_kick &&
			(target = (struct player_datum *)data_iterator_next(&iterator)) != NULL)
		{
			if (DATUM_INDEX_TO_ABSOLUTE_INDEX(iterator.datum_index) == vote.player_index)
			{
				name = target->name;
				if (target->local_player_index != NONE)
					note = L" (against you)";
			}
		}
		color.alpha = alpha;
		color.red = 1.0f;
		color.green = 0.75f;
		color.blue = 0.3f;
		if (vote.kind == _network_vote_end_game)
		{
			usprintf(row_string, L"Vote to end the game: %d yes, %d no, %d needed, %d s left%s", vote.votes,
				vote.no_votes, vote.needed, vote.seconds_left, note);
		}
		else
		{
			usprintf(row_string, L"Vote to kick %s: %d yes, %d no, %d needed, %d s left%s", name, vote.votes,
				vote.no_votes, vote.needed, vote.seconds_left, note);
		}
		scoreboard_draw_row(row_string, FALSE, &color, next_row++, top, left, FALSE);
	}
	if (network && (pointer_state >= 0 || picking))
	{
		color.alpha = alpha;
		color.red = color.green = color.blue = 0.6f;
		if (picking && pointer_state <= 0)
			usprintf(row_string, L"Right stick: pick a player   A: vote to kick");
		else if (pointer_state == 0)
			usprintf(row_string, L"Right-click to pick a player");
		else
			usprintf(row_string, L"Pick a player   (right-click to aim)");
		scoreboard_draw_row(row_string, FALSE, &color, next_row++, top, left, FALSE);
	}
	/* port: the picked player's menu, over the rows, its item under the
	pointer lit */
	if (scoreboard_menu.player_index != NONE && menu_item_count > 0)
	{
		rectangle2d rectangle;
		short row;
		long panel_alpha = (long)(255 * PIN(alpha, 0.0f, 1.0f));

		scoreboard_rectangle(&rectangle, bounds.x0, top, line_height, scoreboard_menu.left, SCOREBOARD_MENU_WIDTH,
			menu_first_row, menu_item_count);
		draw_quad(&rectangle, ((pixel32)panel_alpha << 24) | 0x00202830);
		for (row = 0; row < menu_item_count; row++)
		{
			short item = menu_items[row];

			scoreboard_rectangle(&rectangle, bounds.x0, top, line_height, scoreboard_menu.left,
				SCOREBOARD_MENU_WIDTH, menu_first_row + row, 1);
			if (scoreboard_point_in(&rectangle, pointer_x, pointer_y))
				draw_quad(&rectangle, ((pixel32)(long)(90 * PIN(alpha, 0.0f, 1.0f)) << 24) | 0x00FFFFFF);
			color.alpha = alpha;
			color.red = color.green = color.blue = 0.9f;
			if (item == _scoreboard_item_ban)
			{
				color.green = color.blue = 0.45f;
			}
			scoreboard_draw_row(menu_labels[item], FALSE, &color, menu_first_row + row, top,
				(short)(scoreboard_menu.left + 6), FALSE);
		}
	}
	rasterizer_text_set_scale(1.0f, 0.0f, 0.0f);

	return;
}

static void game_engine_rasterize_in_game_score(
	long player_index,
	real alpha)
{
	wchar_t row_string[256];
	wchar_t score_string[256];
	struct statistic_buffer entries[6];
	wchar_t title_string[80];
	/* port: the gametype's display name under the title (a row more) */
	wchar_t gametype_string[40];
	long gametype_rows;
	real_argb_color text_color;
	real_argb_color team_colors[2];
	real_argb_color color;
	boolean has_teams = game_engine_has_teams();
	boolean is_current_player;
	long entry_count;
	long entry_index;
	long string_list_index;
	wchar_t *column_name;
	wchar_t *score_name;

	/* port: a full-screen view's its own, as is the campaign's
	(game_engine_rasterize_scoreboard) */
	if (local_player_count() <= 1 || !game_engine || firefight_active())
	{
		game_engine_rasterize_scoreboard(player_index, alpha);
		return;
	}
	if (ae_scoreboard_on()) { struct statistic_buffer ae_ranked[MULTIPLAYER_MAXIMUM_PLAYERS]; long ae_count; statistic_buffer_in_game_only = scoreboard_in_game_only(); ae_count = populate_statistic_buffer(ae_ranked, _postgame_statistic_ranking, FALSE); statistic_buffer_in_game_only = FALSE; ae_scoreboard_draw_split(player_index, alpha, (const struct ae_scoreboard_stat *)ae_ranked, ae_count); return; } /* AE hook */
	game_engine_generate_title_string(title_string, player_index);
	statistic_buffer_in_game_only = scoreboard_in_game_only();
	entry_count = select_players_to_display(
		_postgame_statistic_ranking,
		player_index,
		entries,
		NUMBEROF(entries));
	statistic_buffer_in_game_only = FALSE;

	color.alpha = alpha;
	color.red = 0.7f;
	color.green = 0.7f;
	color.blue = 0.7f;
	rasterize_in_game_score_draw_line(title_string, FALSE, &color, 0);
	gametype_rows = game_engine_scoreboard_gametype_name(gametype_string, NUMBEROF(gametype_string)) ? 1 : 0;
	gametype_rows = ae_scoreboard_header_rows(gametype_rows); /* AE hook */
	rasterize_in_game_score_untabbed_rows = 1 + gametype_rows;
	if (gametype_rows)
	{
		color.red = color.green = color.blue = 0.55f;
		rasterize_in_game_score_draw_line(gametype_string, FALSE, &color, 1);
	}

	color.red = 0.5f;
	color.green = 0.5f;
	color.blue = 0.5f;
	color.alpha = alpha;

	string_list_index = tag_loaded('ustr', "ui\\multiplayer_game_text");
	if (string_list_index != NONE)
		column_name = unicode_string_list_get_string(string_list_index, 0x43);
	else
		column_name = L"";

	string_list_index = tag_loaded('ustr', "ui\\multiplayer_game_text");
	if (string_list_index != NONE)
		score_name = unicode_string_list_get_string(string_list_index, 0x44);
	else
		score_name = L"";

	game_engine->format_score_name(score_string);
	usnprintf(row_string, NUMBEROF(row_string), L"\t%s\t%s\t%s", column_name, score_name, score_string);
	row_string[NUMBEROF(row_string) - 1] = 0;
	rasterize_in_game_score_draw_line(row_string, FALSE, &color, 1 + gametype_rows);

	for (entry_index = 0; entry_index < entry_count; entry_index++)
	{
		long entry_player_index = entries[entry_index].player_index;
		struct player_datum *player =
			player_try_and_get(entry_player_index);
		wchar_t *status_string;
		wchar_t *place_string;
		real_argb_color *row_color;

		is_current_player = player_index == entry_player_index;
		if (player)
		{
			color = *hud_get_text_color(&text_color);
			player = player_get(entry_player_index);

			team_colors[0].alpha = alpha;
			team_colors[0].red = 0.6f;
			team_colors[0].green = 0.3f;
			team_colors[0].blue = 0.3f;
			team_colors[1].alpha = alpha;
			team_colors[1].red = 0.3f;
			team_colors[1].green = 0.3f;
			team_colors[1].blue = 0.6f;
			color.alpha = alpha;

			game_engine->format_player_score(
				entry_player_index,
				score_string);

			if (game_engine_player_is_out_of_lives(entry_player_index))
			{
				string_list_index =
					tag_loaded('ustr', "ui\\multiplayer_game_text");
				if (string_list_index != NONE)
					status_string =
						unicode_string_list_get_string(string_list_index, 0x8A);
				else
					status_string = L"";
			}
			else if (player->quit_out_of_game)
			{
				string_list_index =
					tag_loaded('ustr', "ui\\multiplayer_game_text");
				if (string_list_index != NONE)
					status_string =
						unicode_string_list_get_string(string_list_index, 0x8B);
				else
					status_string = L"";
			}
			else
				status_string = score_string;

			place_string = get_place_string(&entries[entry_index]);

			usnprintf(
				row_string,
				NUMBEROF(row_string),
				L"\t%s\t%s\t%s",
				place_string,
				player->name,
				status_string);
			row_string[NUMBEROF(row_string) - 1] = 0;

			if (has_teams)
				row_color = &team_colors[PIN(player->team_index, 0, 1)];
			else
				row_color = &color;

			rasterize_in_game_score_draw_line(
				row_string,
				is_current_player,
				row_color,
				entry_index + 2 + gametype_rows);
		}
	}
	rasterize_in_game_score_untabbed_rows = 1;

	return;
}

/* port: the postgame's screens, the report's and after it the XP's
(firefight_hud.c): a match with no XP has only the report. NONE: not asked yet */
enum
{
	_game_engine_postgame_page_report = 0,
	_game_engine_postgame_page_xp
};

static short game_engine_postgame_page = _game_engine_postgame_page_report;
static short game_engine_postgame_xp_wanted = NONE;
static boolean game_engine_postgame_button_held = TRUE;

/* whether A on the report's screen goes on to the XP's */
static boolean game_engine_postgame_xp_next(
	void)
{
	if (game_engine_postgame_page != _game_engine_postgame_page_report)
		return FALSE;
	if (game_engine_postgame_xp_wanted == NONE)
		game_engine_postgame_xp_wanted = firefight_hud_xp_screen_wanted() ? TRUE : FALSE;
	return game_engine_postgame_xp_wanted == TRUE;
}

static void drawline(
	wchar_t const *string,
	long row_index,
	short justification)
{
	rectangle2d bounds = render.camera.window_bounds;
	long line_height = 18;
	long line_spacing = 8;

	offset_rectangle2d(
		&bounds,
		-render.camera.viewport_bounds.x0,
		-render.camera.viewport_bounds.y0);
	bounds.y0 = (short)(row_index * line_height);
	bounds.y1 = (short)((row_index + 1) * line_height + line_spacing);
	draw_string_set_format(NONE, justification, 0);
	rasterizer_draw_unicode_string(&bounds, NULL, NULL, 0, string);

	return;
}

/* port: the carnage report's prompt, kept inside the 4:3 screen. Retail's
start where the Xbox's buttons fit; the keyboard's keys ("[Space] =pick
game") and wider buttons ran past the screen's right edge into a wide
screen's sides. A prompt that would end past POSTGAME_PROMPT_RIGHT starts
that much further left (measured by drawing it unseen first); one that
fits is where retail drew it */
enum
{
	POSTGAME_PROMPT_RIGHT = 610
};

static void postgame_draw_prompt(
	rectangle2d const *bounds,
	wchar_t const *prompt,
	real_argb_color const *color)
{
	rectangle2d drawn = *bounds;
	real_argb_color unseen = *color;

	unseen.alpha = 0.0f;
	draw_string_set_color(&unseen);
	draw_string_and_hack_in_icons(&drawn, NULL, NULL, 0, prompt, FALSE);
	drawn = *bounds;
	if (draw_string_and_hack_in_icons_end_x > POSTGAME_PROMPT_RIGHT)
		drawn.x0 = (short)MAX(0, drawn.x0 - (draw_string_and_hack_in_icons_end_x - POSTGAME_PROMPT_RIGHT));
	draw_string_set_color(color);
	draw_string_and_hack_in_icons(&drawn, NULL, NULL, 0, prompt, FALSE);
}

void game_engine_post_rasterize_post_game(
	void)
{
	/* port: sized like every buffer handed to populate_statistic_buffer */
	struct statistic_buffer entries[MULTIPLAYER_MAXIMUM_PLAYERS];
	wchar_t score_string[256];
	wchar_t row_string[256];
	short tab_stops[7];
	real_argb_color winner_color;
	real_argb_color normal_color;
	real_argb_color hilite_color;
	long font_index;
	long entry_count;
	long entry_index;

	if (!game_engine)
		return;
	if (ae_postgame_draw()) /* AE hook */
		return;

	tab_stops[0] = 45;
	tab_stops[1] = 95;
	tab_stops[2] = 225;
	tab_stops[3] = 315;
	tab_stops[4] = 385;
	tab_stops[5] = 460;
	tab_stops[6] = 530;

	font_index = hud_globals->messaging.single_player_font.index;
	get_postgame_hilite_colors(
		&winner_color,
		&normal_color,
		&hilite_color);
	draw_string_set_draw_mode(
		font_index,
		NONE,
		2,
		8,
		&winner_color);
	draw_string_set_color(&winner_color);
	draw_string_set_format(NONE, 0, 0);

	/* port: the screen after the report, and Firefight's own report: each a
	card as the campaign's, the prompt beneath them the report's */
	if (game_engine_postgame_page == _game_engine_postgame_page_xp)
	{
		firefight_hud_xp_screen_draw();
		goto postgame_prompt;
	}
	if (firefight_active())
	{
		long players[12];

		entry_count = select_players_to_display(_postgame_statistic_ranking, NONE, entries, NUMBEROF(players));
		for (entry_index = 0; entry_index < entry_count; entry_index++)
			players[entry_index] = entries[entry_index].player_index;
		campaign_score_firefight_report_draw(players, (short)entry_count);
		goto postgame_prompt;
	}

	{
		struct hud_globals_definition *hud_definition =
			hud_globals_definition_get(
				interface_get_tag_index(_interface_hud_globals));
		rectangle2d bounds;

		bounds.x0 = 0;
		bounds.y0 = 0;
		bounds.x1 = 640;
		bounds.y1 = 480;
		if (bitmap_group_try_and_get_bitmap(hud_definition->carnage_report_bitmap.index, 0))
		{
			draw_bitmap_in_rect(
				bitmap_group_try_and_get_bitmap(hud_definition->carnage_report_bitmap.index, 0),
				&bounds,
				&bounds,
				NULL,
				NONE,
				NULL,
				TRUE);
		}
	}

	if (global_variant.universal_variant.teams)
	{
		short team_tab_stops[6] = { 50, 200, 300, 350, 410, 500 };
		long team_order[2] = { 0, 1 };
		wchar_t const *team_formats[2];
		long string_list_index;
		long team_row;
		long red_team_won;

		red_team_won = game_engine_did_team_win(0);
		string_list_index = tag_loaded('ustr', "ui\\multiplayer_game_text");
		team_formats[0] =
			string_list_index != NONE ?
				unicode_string_list_get_string(string_list_index, 0x41) :
				L"";
		string_list_index = tag_loaded('ustr', "ui\\multiplayer_game_text");
		team_formats[1] =
			string_list_index != NONE ?
				unicode_string_list_get_string(string_list_index, 0x42) :
				L"";

		if (!red_team_won)
		{
			team_order[0] = 1;
			team_order[1] = 0;
		}

		draw_string_set_tab_stops(team_tab_stops, NUMBEROF(team_tab_stops));
		for (team_row = 0; team_row < 2; team_row++)
		{
			long team_index = team_order[team_row];

			game_engine->format_team_name(
				team_index,
				score_string);
			usnprintf(
				row_string,
				NUMBEROF(row_string),
				ustring_format_checked(team_formats[team_index], "s"),
				score_string);
			row_string[NUMBEROF(row_string) - 1] = 0;
			drawline(row_string, team_row + 4, 0);
		}
	}

	{
		long string_list_index;
		wchar_t const *column_strings[5];

		string_list_index = tag_loaded('ustr', "ui\\multiplayer_game_text");
		column_strings[0] =
			string_list_index != NONE ?
				unicode_string_list_get_string(string_list_index, 0x43) :
				L"";
		string_list_index = tag_loaded('ustr', "ui\\multiplayer_game_text");
		column_strings[1] =
			string_list_index != NONE ?
				unicode_string_list_get_string(string_list_index, 0x44) :
				L"";
		string_list_index = tag_loaded('ustr', "ui\\multiplayer_game_text");
		column_strings[2] =
			string_list_index != NONE ?
				unicode_string_list_get_string(string_list_index, 0x45) :
				L"";
		string_list_index = tag_loaded('ustr', "ui\\multiplayer_game_text");
		column_strings[3] =
			string_list_index != NONE ?
				unicode_string_list_get_string(string_list_index, 0x46) :
				L"";
		string_list_index = tag_loaded('ustr', "ui\\multiplayer_game_text");
		column_strings[4] =
			string_list_index != NONE ?
				unicode_string_list_get_string(string_list_index, 0x47) :
				L"";

		game_engine->format_score_name(score_string);
		usnprintf(
			row_string,
			NUMBEROF(row_string),
			L"\tRank\t%s\t%s\t%s\t%s\t%s\tMedals",
			column_strings[1],
			score_string,
			column_strings[2],
			column_strings[3],
			column_strings[4]);
		row_string[NUMBEROF(row_string) - 1] = 0;
		draw_string_set_tab_stops(tab_stops, NUMBEROF(tab_stops));
		drawline(row_string, 7, 0);
		ae_postgame_number_columns(tab_stops, score_string, column_strings[2], column_strings[3], column_strings[4]); /* AE hook */
	}

	entry_count = select_players_to_display(_postgame_statistic_ranking, NONE, entries, 12);
	for (entry_index = 0; entry_index < entry_count; entry_index++)
	{
		long player_index = entries[entry_index].player_index;
		long draw_row = entry_index + 8;
		struct player_datum *player = player_get(player_index);
		real_argb_color team_colors[2];
		wchar_t const *place_string;
		wchar_t profile_name[SCOREBOARD_PROFILE_NAME_LENGTH];

		if (player->local_player_index != NONE)
			draw_string_set_color(&normal_color);
		else
			draw_string_set_color(&winner_color);
		draw_string_set_tab_stops(tab_stops, NUMBEROF(tab_stops));
		place_string = get_place_string(&entries[entry_index]);
		place_string = ae_postgame_place_string(player_index, place_string); /* AE hook */
		usnprintf(row_string, NUMBEROF(row_string), L" \t%s", place_string);
		row_string[NUMBEROF(row_string) - 1] = 0;
		drawline(row_string, draw_row, 0);
		draw_string_set_color(&winner_color);

		if (global_variant.universal_variant.teams && !firefight_active())
		{
			long team_index = player->team_index;

			team_colors[0].red = 0.8f;
			team_colors[0].green = 0.4f;
			team_colors[0].blue = 0.4f;
			team_colors[0].alpha = 1.0f;
			team_colors[1].red = 0.4f;
			team_colors[1].green = 0.4f;
			team_colors[1].blue = 0.8f;
			team_colors[1].alpha = 1.0f;
			draw_string_set_color(
				&team_colors[PIN(team_index, 0, 1)]);
		}
		usnprintf(row_string, NUMBEROF(row_string), L" \t \t%s",
			scoreboard_player_name(player_index, player, profile_name, SCOREBOARD_PROFILE_NAME_LENGTH));
		row_string[NUMBEROF(row_string) - 1] = 0;
		drawline(row_string, draw_row, 0);
		draw_string_set_color(&winner_color);

		if (!postgame_statistic_get_rating(player_index, _postgame_statistic_score, FALSE))
			draw_string_set_color(&hilite_color);
		game_engine->format_player_score(
			player_index,
			score_string);
		usnprintf(row_string, NUMBEROF(row_string), L" \t \t \t%s", score_string);
		row_string[NUMBEROF(row_string) - 1] = 0;
		ae_postgame_right_align(tab_stops, 2, row_string); /* AE hook */
		drawline(row_string, draw_row, 0);
		draw_string_set_color(&winner_color);

		if (!postgame_statistic_get_rating(player_index, _postgame_statistic_kills, FALSE))
			draw_string_set_color(&hilite_color);
		usnprintf(
			row_string,
			NUMBEROF(row_string),
			L" \t \t \t \t%d",
			/* port: firefight */
			(long)(firefight_active() ? firefight_player_kills(player_index) : player->statistics.kills[0]));
		row_string[NUMBEROF(row_string) - 1] = 0;
		ae_postgame_right_align(tab_stops, 3, row_string); /* AE hook */
		drawline(row_string, draw_row, 0);
		draw_string_set_color(&winner_color);

		if (!postgame_statistic_get_rating(player_index, _postgame_statistic_assists, FALSE))
			draw_string_set_color(&hilite_color);
		usnprintf(
			row_string,
			NUMBEROF(row_string),
			L" \t \t \t \t \t%d",
			/* port: firefight */
			(long)(firefight_active() ? firefight_player_assists(player_index) : player->statistics.assists[0]));
		row_string[NUMBEROF(row_string) - 1] = 0;
		ae_postgame_right_align(tab_stops, 4, row_string); /* AE hook */
		drawline(row_string, draw_row, 0);
		draw_string_set_color(&winner_color);

		if (!postgame_statistic_get_rating(player_index, _postgame_statistic_deaths, FALSE))
			draw_string_set_color(&hilite_color);
		usnprintf(
			row_string,
			NUMBEROF(row_string),
			L" \t \t \t \t \t \t%d",
			(long)player->statistics.deaths);
		row_string[NUMBEROF(row_string) - 1] = 0;
		ae_postgame_right_align(tab_stops, 5, row_string); /* AE hook */
		drawline(row_string, draw_row, 0);

		draw_string_set_color(&winner_color);
		usnprintf(
			row_string,
			NUMBEROF(row_string),
			L" \t \t \t \t \t \t \t%ld",
			firefight_stats_get_session_medals(player_index));
		row_string[NUMBEROF(row_string) - 1] = 0;
		drawline(row_string, draw_row, 0);
		draw_string_set_tab_stops(tab_stops, NUMBEROF(tab_stops));
	}

	firefight_hud_pgcr_shown();

postgame_prompt:
	/* (the cards draw in the HUD's font) */
	draw_string_set_draw_mode(font_index, NONE, 2, 8, &winner_color);
	draw_string_set_format(NONE, 0, 0);
	{
		real_argb_color prompt_color;
		long string_list_index;
		wchar_t const *prompt;
		struct network_game_server *server;
		rectangle2d bounds;

		bounds = render.camera.window_bounds;
		prompt_color = winner_color;
		prompt_color.alpha = game_engine_globals.postgame_progress;
		bounds.y0 = 410;
		bounds.x0 = 70;
		offset_rectangle2d(
			&bounds,
			-render.camera.viewport_bounds.x0,
			-render.camera.viewport_bounds.y0);
		draw_string_set_tab_stops(NULL, 0);
		draw_string_set_color(&prompt_color);
		if (ae_postgame_confirm_draw(&bounds)) /* AE hook */
			return;

		server = global_network_game_server_get();
		/* port: on the touchscreen, buttons for the prompt's A and B
		(port/linux/game/touch_postgame.c) */
		if (touch_postgame_draw(font_index, server != NULL || game_engine_postgame_xp_next(), &prompt_color))
			return;
		/* port: A goes on to the XP screen, on a client too */
		if (game_engine_postgame_xp_next())
		{
			bounds.x0 = 330;
			draw_string_and_hack_in_icons(
				&bounds,
				NULL,
				NULL,
				0,
				L"%b-button =quit   %a-button =rank progress",
				FALSE);
			return;
		}
		/* port: the PC menu prompts replace the whole line, even on maps that spell out keys */
		if (menu_postgame_prompts(server != NULL, bounds.y0, prompt_color.alpha))
			return;
		if (server)
		{
			bounds.x0 = 380;
			string_list_index =
				tag_loaded('ustr', "ui\\multiplayer_game_text");
			if (string_list_index != NONE)
				prompt =
					unicode_string_list_get_string(string_list_index, 0x48);
			else
				prompt = L"";
			postgame_draw_prompt(&bounds, prompt, &prompt_color);
			return;
		}

		bounds.x0 = 520;
		string_list_index = tag_loaded('ustr', "ui\\multiplayer_game_text");
		if (string_list_index != NONE)
			prompt = unicode_string_list_get_string(string_list_index, 0x49);
		else
			prompt = L"";
		postgame_draw_prompt(&bounds, prompt, &prompt_color);
	}

	return;
}

static long find_closest_player_index(
	long player_index)
{
	struct player_datum *player = player_get(player_index);
	long best_object_index = NONE;

	if (player->local_player_index != NONE &&
		player_control_get_autoaim_level(player->local_player_index) > 0.0f)
	{
		best_object_index =
			player_control_get_target_object_index(player->local_player_index);
	}

	if (best_object_index == NONE)
	{
		long object_indices[32];
		real_point3d camera_position;
		real_vector3d facing_direction;
		long object_count;
		long object_index;

		unit_get_camera_position(player->unit_index, &camera_position);
		player_control_get_facing_direction(
			player->local_player_index,
			&facing_direction);
		object_count = find_objects_from_point_vector(
			&camera_position,
			&facing_direction,
			find_closest_player_callback,
			&player_index,
			NUMBEROF(object_indices),
			object_indices);

		for (object_index = 0; object_index < object_count; object_index++)
		{
			long candidate_object_index = object_indices[object_index];
			struct unit_datum *candidate = unit_get(candidate_object_index);
			real distance_squared = distance_squared3d(
				&camera_position,
				&candidate->object.position);
			real_point3d target_position;
			real_vector3d target_direction;
			real target_distance;
			real target_angle;

			if ((candidate->unit.active_camouflage < 1.0f ||
				player->player_display_index == player_index_from_unit_index(candidate_object_index)) &&
				autoaim_compute_target(
					object_indices[object_index],
					&camera_position,
					&facing_direction,
					player->unit_index,
					&target_position,
					&target_direction,
					&target_distance,
					&target_angle) &&
				fabs(target_angle) < 0.13083334267139435 &&
				distance_squared < 400.0f &&
				distance_squared < 900.0f)
			{
				best_object_index = object_indices[object_index];
			}
		}
	}

	if (best_object_index != NONE)
		best_object_index = player_index_from_unit_index(best_object_index);

	return best_object_index;
}

long game_engine_remap_equipment(
	long equipment_definition_index)
{
	struct equipment_definition *equipment;
	long weapon_list_index;
	boolean remap_equipment;

	if (equipment_definition_index == NONE)
		equipment = NULL;
	else
		equipment = equipment_definition_get(equipment_definition_index);

	weapon_list_index =
		weapon_definition_index_to_list_index(equipment_definition_index);
	remap_equipment = weapon_list_index == _weapon_list_frag_grenade ||
		weapon_list_index == _weapon_list_plasma_grenade;
	if (!remap_equipment)
	{
#ifdef HALO_GAME_BROWSER
		/* port: a melee-only Bomb game has no powerups */
		if (equipment && game_engine_bomb_melee_only())
			return NONE;
#endif
		if (equipment && ae_h2_match_powerup_banned(equipment->equipment.powerup_type)) return NONE; /* AE hook */
		if (equipment)
		{
			if (equipment->equipment.powerup_type == _equipment_powerup_overshield)
			{
				if (TEST_FLAG(global_variant.universal_variant.flags, _game_variant_no_shields_bit))
					return NONE;
			}
			else if (equipment->equipment.powerup_type == _equipment_powerup_active_camouflage)
			{
				if (TEST_FLAG(global_variant.universal_variant.flags, _game_variant_always_invisible_bit))
					return NONE;
			}
		}
	}
	else
	{
		switch (global_variant.universal_variant.weapon_set)
		{
		case _game_engine_weapons_plasma_weapons:
			weapon_list_index = _weapon_list_plasma_grenade;
			break;

		case _game_engine_weapons_human:
			weapon_list_index = _weapon_list_frag_grenade;
			break;

		case _game_engine_weapons_no_grenades:
			weapon_list_index = NONE;
			break;
		}

		/* (port: whatever the number of players, as
		game_engine_infinite_grenades_internal) */
		if (game_engine_infinite_grenades_internal())
		{
			weapon_list_index = NONE;
		}

		if (TEST_FLAG(game_engine_globals.flags, _game_engine_9_or_more_players_bit))
		{
			if (real_seed_random(get_global_random_seed_address()) > 0.3f)
				weapon_list_index = NONE;
		}
		else if (TEST_FLAG(game_engine_globals.flags, _game_engine_5_or_more_players_bit))
		{
			if (real_seed_random(get_global_random_seed_address()) > 0.55f)
				weapon_list_index = NONE;
		}

	}

	if (remap_equipment)
		return list_index_to_weapon_definition_index(weapon_list_index);

	return equipment_definition_index;
}

int __cdecl sort_statistic_buffer(
	void const *entry0_pointer,
	void const *entry1_pointer)
{
	struct statistic_buffer const *entry0 = entry0_pointer;
	struct statistic_buffer const *entry1 = entry1_pointer;
	long result = 0;

	if (entry0->score > entry1->score)
		result = -1;
	else if (entry1->score > entry0->score)
		result = 1;

	return result;
}

int __cdecl sort_statistic_buffer_ranking(
	void const *entry0_pointer,
	void const *entry1_pointer)
{
	struct statistic_buffer const *entry0 = entry0_pointer;
	struct statistic_buffer const *entry1 = entry1_pointer;
	long result = 0;

	if (entry0->custom > entry1->custom)
		result = -1;
	else if (entry1->custom > entry0->custom)
		result = 1;
	else if (entry0->kills > entry1->kills)
		result = -1;
	else if (entry1->kills > entry0->kills)
		result = 1;
	else if (entry0->deaths > entry1->deaths)
		result = 1;
	else if (entry1->deaths > entry0->deaths)
		result = -1;
	else if (entry0->assists > entry1->assists)
		result = -1;
	else if (entry1->assists > entry0->assists)
		result = 1;

	return result;
}

static boolean is_place_tied(
	struct statistic_buffer const *entry)
{
	boolean result =
		(entry->place & 0x80000000) > 0;

	return result;
}

static long place_get_position(
	struct statistic_buffer const *entry)
{
	return entry->place & ~FLAG(31);
}

static void get_selected_color(
	real_argb_color *color)
{
	color->red = 0.98f;
	color->green = 0.96f;
	color->blue = 0.96f;
	color->alpha = 1.0f;

	return;
}

static boolean can_delete_item(
	long weapon_index)
{
	boolean result = TRUE;

	if (weapon_try_and_get(weapon_index) &&
		weapon_is_flag(weapon_index))
	{
		result = FALSE;
	}

	return result;
}

static boolean multiplayer_message_internal(
	long player_index,
	long message,
	long message_data,
	wchar_t *buffer,
	long buffer_size)
{
	boolean result = FALSE;

	if (game_engine->format_message)
	{
		result = game_engine->format_message(
			player_index,
			message,
			message_data,
			buffer,
			buffer_size);
	}

	if (!result)
	{
		result = internal_rasterize_score(
			player_index,
			message,
			message_data,
			buffer,
			buffer_size);
	}

	return result;
}


static long game_engine_message_unmedalled(long message);
/* port: whether the player's messages and the announcer's lines for them
are this machine's: one of its local players, or in a replay's playback the
player watched (port/linux/game/network_replay_playback.c) */
static boolean game_engine_player_heard(
	long player_index,
	struct player_datum const *player)
{
	return player->local_player_index != NONE ||
		(player_index != NONE && player_index == network_replay_watched_player());
}

static void multiplayer_message(
	long player_index,
	long message,
	long message_data)
{
	struct player_datum *player = player_get(player_index);

	/* port: the kill feed (ae_killfeed.c) shows the game's kill lines as its rows, for a player who has it on */
	if (player->local_player_index != NONE && ae_killfeed_replaces_message(player->local_player_index, message)) /* AE hook */
		return; /* AE hook */
	if (player->local_player_index != NONE)
	{
		wchar_t buffer[1024];

		boolean shown = multiplayer_message_internal(
			player_index,
			message,
			message_data,
			buffer,
			NUMBEROF(buffer));

		/* port: with the multiplayer medals (port/linux/game/campaign_score.c),
		a multi-kill's or a spree's announcement is theirs: its narrator
		(played as it was formatted, above) is kept, and the kill's own
		line is shown in place of its text */
		if (shown && campaign_score_multiplayer_medals() && game_engine_message_unmedalled(message) != NONE)
		{
			shown = multiplayer_message_internal(
				player_index,
				game_engine_message_unmedalled(message),
				message_data,
				buffer,
				NUMBEROF(buffer));
		}
		if (shown)
		{
			buffer[NUMBEROF(buffer) - 1] = 0;
			/* (a replay's: the playback's view is local player 0's) */
			hud_print_message(player->local_player_index != NONE ? player->local_player_index : 0, buffer);
		}
	}

	return;
}

static void game_show_score_one_player(
	long player_index,
	long message,
	long message_data)
{
	if (message != NONE)
		multiplayer_message(player_index, message, message_data);

	return;
}

void game_show_score_team(
	long team_index,
	long score)
{
	struct data_iterator iterator;
	struct player_datum *player;

	data_iterator_new(&iterator, player_data);
	player = (struct player_datum *)data_iterator_next(&iterator);
	while (player)
	{
		if (player->team_index == team_index)
		{
			game_show_score_one_player(iterator.datum_index, score, NONE);
		}

		player = (struct player_datum *)data_iterator_next(&iterator);
	}

	return;
}

void game_show_score_you_ally_enemy(
	long player_index,
	long you_score,
	long ally_score,
	long enemy_score,
	long other_player_index)
{
	struct player_datum *local_player;
	struct data_iterator iterator;
	struct player_datum *player;
	long score;

	local_player = player_get(player_index);

	match_assert(
		"c:\\halo\\SOURCE\\game\\game_engine.c",
		0xB1A,
		NONE != player_index);

	data_iterator_new(&iterator, player_data);
	player = (struct player_datum *)data_iterator_next(&iterator);
	while (player)
	{
		if (iterator.datum_index == player_index)
		{
			if (you_score != NONE)
			{
				game_show_score_one_player(
					iterator.datum_index,
					you_score,
					other_player_index);
			}
		}
		else
		{
			if (game_team_is_enemy(
				(short)local_player->team_index,
				(short)player->team_index))
			{
				score = enemy_score;
			}
			else
				score = ally_score;

			if (score != NONE)
			{
				game_show_score_one_player(
					iterator.datum_index,
					score,
					other_player_index);
			}
		}

		player = (struct player_datum *)data_iterator_next(&iterator);
	}

	return;
}

void game_show_score_extended(
	long player_index,
	long score,
	long team_index)
{
	if (player_index != NONE)
	{
		game_show_score_one_player(player_index, score, team_index);
	}
	else
	{
		struct data_iterator iterator;

		data_iterator_new(&iterator, player_data);
		while (data_iterator_next(&iterator))
		{
			game_show_score_one_player(
				iterator.datum_index,
				score,
				team_index);
		}
	}

	return;
}

long players_in_game(
	void)
{
	struct data_iterator iterator;
	long player_count = 0;

	data_iterator_new(&iterator, player_data);
	while (data_iterator_next(&iterator))
		player_count++;

	return player_count;
}

static void game_engine_press_start_to_begin(
	void)
{
	return;
}

static boolean goal_matches_player(
	struct player_datum *player,
	long player_index,
	long goal_index)
{
	boolean result = FALSE;

	if (game_engine)
	{
		struct netgame_goal *goal = &global_goal[goal_index];

		if (game_engine->player_can_see_goal)
		{
			if (goal->in_use)
				result = game_engine->player_can_see_goal(player_index, goal_index);
		}
		else if (
			goal->in_use &&
			(goal->player_index == NONE || player_index == goal->player_index) &&
			(goal->team_index == NONE || player->team_index == goal->team_index) &&
			(goal->ignore_player_index == NONE || player_index != goal->ignore_player_index))
		{
			result = TRUE;
		}
	}

	return result;
}

static boolean nearby_vehicle(
	long player_index,
	struct player_starting_location const *starting_location)
{
	struct location location;
	long object_indices[16];
	short object_count;
	short object_index;

	player_get(player_index);
	scenario_location_from_point(&location, &starting_location->position);
	object_count = objects_in_sphere(
		0,
		0x11F,
		&location,
		&starting_location->position,
		0.1f,
		object_indices,
		NUMBEROF(object_indices));

	for (object_index = 0; object_index < object_count; object_index++)
	{
		struct object_datum *object = object_get(object_indices[object_index]);

		match_assert(
			"c:\\halo\\SOURCE\\game\\game_engine.c",
			0xEE9,
			object);

		if (object->object.type == _object_type_vehicle)
		{
			struct vehicle_datum *vehicle =
				(struct vehicle_datum *)object_get_and_verify_type(
					object_indices[object_index],
					_object_mask_vehicle);

			match_assert(
				"c:\\halo\\SOURCE\\game\\game_engine.c",
				0xEEE,
				vehicle);

			if (vehicle)
				return TRUE;

			return FALSE;
		}
	}

	return FALSE;
}

/* port: ignore_unit_index's unit is left out (NONE for none: the stock
rule), for TRAINING's spawn heat (spawn_heat.c), which rates a living
player's spawns as if they were dead */
static real game_engine_get_friendly_bonus_ex(
	long player_index,
	real_point3d const *position,
	long ignore_unit_index)
{
	struct player_datum *player = player_get(player_index);
	struct data_iterator iterator;
	struct player_datum *other_player;
	real rating = 0.0f;

	data_iterator_new(&iterator, player_data);
	other_player = (struct player_datum *)data_iterator_next(&iterator);
	while (other_player)
	{
		if (player->team_index == other_player->team_index &&
			other_player->unit_index != NONE &&
			other_player->unit_index != ignore_unit_index)
		{
			real_point3d origin;
			real distance;

			object_get_origin(other_player->unit_index, &origin);
			distance = distance3d(&origin, position);
			if (distance >= 1.0f && distance <= 6.0f)
			{
				rating += (real)pow(
					(double)(1.0f - (distance - 1.0f) * 0.2f),
					(double)0.6f);
			}
		}

		other_player = (struct player_datum *)data_iterator_next(&iterator);
	}

	if (rating > 3.0f)
		rating = 3.0f;

	return rating * 3.0f + 1.0f;
}

/* port: Teamplay Options' FORCE TEAM SPAWNS (game_variant_options): a team
game other than CTF spawns a red or blue player as CTF does, only at the
map's CTF starting locations, and only at his own team's. Not on a map with
no CTF starting location for one of the teams, where his team would have
nowhere to spawn */
static long game_engine_get_type(
	void);

static boolean game_engine_force_team_spawns(
	long player_index)
{
	struct player_datum *player = player_get(player_index);
	boolean team_has_spawn[2] = { FALSE, FALSE };
	short starting_location_count;
	short starting_location_index;

	if (!game_engine_running() ||
		!game_engine_has_teams() ||
		game_engine_get_type() == game_engine_ctf ||
		!game_variant_options_get()->force_team_spawns ||
		(player->team_index != _team_red && player->team_index != _team_blue))
	{
		return FALSE;
	}

	starting_location_count = player_get_starting_location_count();
	for (starting_location_index = 0;
		starting_location_index < starting_location_count;
		starting_location_index++)
	{
		struct player_starting_location const *starting_location =
			player_get_starting_location(starting_location_index);

		if ((starting_location->team_index == _team_red ||
				starting_location->team_index == _team_blue) &&
			match_game_type(game_engine_ctf, 4, starting_location->game_types))
		{
			team_has_spawn[starting_location->team_index] = TRUE;
		}
	}

	return team_has_spawn[_team_red] && team_has_spawn[_team_blue];
}

/* port: whether the player's team has a starting location of its own for
the game played: a map made for free for all names every one team 0
([H2]_Lockout), and CTF's blue team then never spawned */
static boolean game_engine_team_has_starting_location(
	long player_index)
{
	struct player_datum *player = player_get(player_index);
	long game_type = game_engine_force_team_spawns(player_index) ? game_engine_ctf : game_engine_get_type();
	short starting_location_count = player_get_starting_location_count();
	short starting_location_index;

	for (starting_location_index = 0;
		starting_location_index < starting_location_count;
		starting_location_index++)
	{
		struct player_starting_location const *starting_location =
			player_get_starting_location(starting_location_index);

		if (starting_location->team_index == player->team_index &&
			match_game_type(game_type, 4, starting_location->game_types))
		{
			return TRUE;
		}
	}
	return FALSE;
}

/* port: as game_engine_get_friendly_bonus_ex, and *zero_reason (when not
NULL) set to why the rating is 0 (_spawn_rating_..., spawn_heat.c's) */
static real default_starting_location_rate_function_ex(
	long player_index,
	struct player_starting_location const *starting_location,
	long ignore_unit_index,
	short *zero_reason)
{
	struct player_datum *player = player_get(player_index);
	real rating = 1.0f;

	if (game_engine_running() &&
		(game_engine_test_flag(0) || game_engine_force_team_spawns(player_index)) &&
		player->team_index != starting_location->team_index &&
		game_engine_team_has_starting_location(player_index))
	{
		rating = 0.0f;
		if (zero_reason)
			*zero_reason = _spawn_rating_zero_team;
	}

	if (ae_spawn_modern_allowed()) return rating > 0.0f && game_engine->starting_location_rating ? rating * game_engine->starting_location_rating(player_index, starting_location) : rating; /* AE hook */
	if (rating > 0.0f)
	{
		rating *= game_engine_get_distance_rating_for_spawn_ex(
			player_index,
			&starting_location->position,
			ignore_unit_index,
			zero_reason);
	}

	if (game_engine_running() && rating > 0.0f && game_engine_has_teams())
	{
		rating *= game_engine_get_friendly_bonus_ex(
			player_index,
			&starting_location->position,
			ignore_unit_index);
	}

	if (game_engine_running() && game_engine->starting_location_rating)
	{
		rating *= game_engine->starting_location_rating(
			player_index,
			starting_location);
	}

	if (zero_reason && !(rating > 0.0f) && *zero_reason == _spawn_rating_rated)
		*zero_reason = _spawn_rating_zero_other;

	return rating;
}

static boolean test_any_gamepad_button(
	long button_index)
{
	boolean result = FALSE;
	long gamepad_index;

	for (gamepad_index = 0; gamepad_index < 4; gamepad_index++)
	{
		struct gamepad_state const *gamepad_state =
			input_get_gamepad_state((short)gamepad_index);

		if (gamepad_state && gamepad_state->buttons[button_index])
		{
			result = TRUE;
			break;
		}
	}

	return result;
}

boolean match_game_type(
	long game_type,
	long count,
	short const *game_types)
{
	boolean result;
	long index;

#ifdef HALO_GAME_BROWSER
	/* port: Bomb plays on a map as CTF does: the starting locations and
	equipment marked for CTF are Bomb's too (docs/bomb.md) */
	if (game_type == game_engine_bomb)
		game_type = game_engine_ctf;
#endif
	if (game_engine)
	{
		result = FALSE;
		for (index = 0; index < count; index++)
		{
			short entry = game_types[index];

			result = result | (entry == game_type);
			/* port: firefight */
			if (game_type == game_engine_firefight &&
				(entry == game_engine_slayer || entry == game_engine_ctf || entry == game_engine_king ||
				 entry == game_engine_oddball || entry == game_engine_race || entry == game_engine_none))
			{
				result = TRUE;
			}
			if (entry == _game_engine_all)
			{
				result = result | TRUE;
			}
			else if (entry == _game_engine_all_non_team)
			{
				result = result | (game_type != game_engine_ctf);
			}
			else if (entry == _game_engine_all_normal)
			{
				result = result | (game_type != game_engine_ctf && game_type != game_engine_race);
			}
		}
	}
	else
	{
		result = TRUE;
		for (index = 0; index < count; index++)
			result = result & (game_types[index] == game_engine_none);
	}

	return result;
}

static boolean game_engine_infinite_grenades_internal(
	void)
{
	/* port: whatever the number of players (the Xbox game's had none with
	five or more) */
	return TEST_FLAG(global_variant.universal_variant.flags, _game_variant_infinite_grenades_bit);
}

static boolean find_closest_player_callback(
	long object_index,
	void *custom_data)
{
	long excluded_player = *(long *)custom_data;
	boolean result = FALSE;
	struct object_datum *object = object_get(object_index);

	if (!TEST_FLAG(object->object.flags, _object_invisible_bit) &&
		TEST_FLAG(_object_mask_biped, object->object.type) &&
		!TEST_FLAG(object->object.damage_flags, _object_dead_bit) &&
		player_index_from_unit_index(object_index) != excluded_player)
	{
		result = TRUE;
	}

	return result;
}

void platform_log(char const *format, ...);
static boolean game_engine_item_log_on(void);

static void game_engine_update_purge(
	void)
{
	extern int g_forge_session_enabled; /* AE hook */
	long cutoff_time = game_time_get() - 900;

	/* (a client of the distributed netcode removes items when the host does,
	port/linux/game/network_distributed.c) */
	if (!network_game_distributed_client() && !g_forge_session_enabled) /* AE hook */
	{
		struct object_iterator item_iterator;

		object_iterator_new(&item_iterator, _object_mask_item, 0);
		while (object_iterator_next(&item_iterator))
		{
			struct item_datum *item = item_get(item_iterator.index);

			if (item->item.last_owned_time < cutoff_time &&
				!TEST_FLAG(item->item.flags, _item_attached_to_unit_bit))
			{
				extern int forge_item_kept_placed(long object_index);
				long item_index = item_iterator.index;

				/* port: a Forge map's weapon or powerup at its place stays (its
				RESPAWN makes it again once taken); asked again in 30 seconds */
				if (forge_item_kept_placed(item_index))
					item->item.last_owned_time = game_time_get();
				else if (can_delete_item(item_index))
				{
					/* port: debug.item_log */
					if (game_engine_item_log_on())
					{
						platform_log("items: purged %s (%lx) at tick %ld, owned at tick %ld (%ld ticks before)",
							tag_get_name(item->definition_index), item_index, game_time_get(),
							item->item.last_owned_time, game_time_get() - item->item.last_owned_time);
					}
					object_delete(item_iterator.index);
				}
			}
		}
	}

	{
		struct object_iterator biped_iterator;

		object_iterator_new(&biped_iterator, _object_mask_biped, 0);
		while (object_iterator_next(&biped_iterator))
		{
			struct object_datum *object;

			cutoff_time = 900;
			object = object_get(biped_iterator.index);

			if (object->object.idle_ticks > (short)cutoff_time &&
				TEST_FLAG(object->object.damage_flags, _object_dead_bit))
			{
				object_delete(biped_iterator.index);
			}
		}
	}

	return;
}

void game_engine_flag_reset(
	long weapon_index,
	real_point3d const *position)
{
	if (weapon_index != NONE)
	{
		struct weapon_datum *weapon = weapon_get(weapon_index);

		object_set_position(weapon_index, position, global_forward3d, global_up3d);
		object_reset(weapon_index);
		SET_FLAG(weapon->weapon.flags, _weapon_runtime_game_engine_active_bit, FALSE);
		weapon->item.last_owned_time = game_time_get();
		weapon->item.ignore_object_index = NONE;
	}

	return;
}

void ticks_to_unicode_time_string(
	long ticks,
	unsigned long character_count,
	wchar_t *string)
{
	long total_seconds;
	long minutes;
	long seconds;
	wchar_t minute_string[64];
	wchar_t second_string[64];

	total_seconds = ticks / 30;
	minutes = total_seconds / 60;
	seconds = total_seconds - minutes * 60;

	if (minutes == 0)
		usnprintf(minute_string, NUMBEROF(minute_string), L" ");
	else
		usnprintf(minute_string, NUMBEROF(minute_string), L"%d", minutes);

	if (seconds <= 9)
		usnprintf(second_string, NUMBEROF(second_string), L"0%d", seconds);
	else
		usnprintf(second_string, NUMBEROF(second_string), L"%d", seconds);

	usnprintf(string, character_count, L"%s:%s", minute_string, second_string);

	return;
}

void game_engine_playlist_initialize(
	void)
{
	game_engine_playlist_next(0, 0, 2);

	return;
}

void game_engine_playlist_begin(
	void)
{
	main_set_multiplayer_map_name(global_stage.map_name);
	game_set_game_variant(&global_stage.variant);

	if (!network_game_is_active())
		main_reset_map();

	return;
}

boolean game_engine_get_current_stage(
	struct game_variant *variant,
	char *map_name)
{
	match_assert("c:\\halo\\SOURCE\\game\\game_engine.c", 0x918, variant && map_name);

	csmemcpy(variant, &global_stage.variant, sizeof(*variant));
	csstrncpy(map_name, global_stage.map_name, sizeof(global_stage.map_name)-1);
	map_name[sizeof(global_stage.map_name)-1] = 0;

	return TRUE;
}

long list_index_to_weapon_definition_index(
	long weapon_list_index)
{
	long weapon_definition_index = NONE;

	if (weapon_list_index!=NONE)
	{
		struct game_globals *game_globals = scenario_get_game_globals();

		weapon_definition_index = game_globals_get_weapon(game_globals, weapon_list_index);
	}

	return weapon_definition_index;
}

long weapon_definition_index_to_list_index(
	long weapon_definition_index)
{
	struct game_globals *game_globals = scenario_get_game_globals();
	struct tag_reference *weapons = game_globals->weapon_list.count ?
		TAG_BLOCK_GET_ELEMENT(&game_globals->weapon_list, 0, struct tag_reference) :
		NULL;
	long result = NONE;
	long weapon_list_index;

	for (weapon_list_index = 0;
		weapon_list_index < game_globals->weapon_list.count;
		weapon_list_index++)
	{
		long definition_index = weapons[weapon_list_index].index;

		if (weapon_definition_index == definition_index)
		{
			result = weapon_list_index;
			break;
		}
	}

	return result;
}

void game_engine_state_message(
	long player_index,
	long state_message,
	long state_message_player_index)
{
	struct player_datum *player = player_get(player_index);

	player->state_message = state_message;
	player->state_message_player_index = state_message_player_index;

	return;
}

void game_engine_player_depower_active_camo(
	long player_index)
{
	if (player_index!=NONE)
	{
		struct player_datum *player = player_get(player_index);

		if (player->unit_index!=NONE)
		{
			struct unit_datum *unit = unit_get(player->unit_index);

			if (TEST_FLAG(unit->unit.flags, _unit_active_camouflaged_bit))
				unit->unit.active_camouflage = 0.5f;
		}
	}

	return;
}

real get_blink_alpha(
	void)
{
	long phase = system_milliseconds()%2700;

	return sin(phase * (3.14159265358979/2700.0));
}

/* port: a message in a colour (an enemy's name, ENEMY PLAYER NAME COLOR) */
static void game_engine_rasterize_message_colored(wchar_t const *message, real alpha,
	real_rgb_color const *rgb);

void game_engine_rasterize_message(
	wchar_t const *message,
	real alpha)
{
	game_engine_rasterize_message_colored(message, alpha, NULL);
}

static void game_engine_rasterize_message_colored(
	wchar_t const *message,
	real alpha,
	real_rgb_color const *rgb)
{
	rectangle2d bounds;
	real_argb_color color;
	long font_index;
	long terminal_font_index;

	if (local_player_count())
		font_index = hud_globals->messaging.multi_player_font.index;
	else
		font_index = hud_globals->messaging.single_player_font.index;

	bounds = render.camera.window_bounds;

	terminal_font_index = interface_get_tag_index(_interface_font_terminal);
	draw_string_set_draw_mode(
		terminal_font_index,
		NONE,
		0,
		0,
		global_real_argb_white);

	color.alpha = alpha;
	color.red = 0.45882353f;
	color.green = 0.7294118f;
	color.blue = 1.0f;
	if (rgb)
	{
		color.red = rgb->red;
		color.green = rgb->green;
		color.blue = rgb->blue;
	}

	offset_rectangle2d(
		&bounds,
		-render.camera.viewport_bounds.x0,
		-render.camera.viewport_bounds.y0);

	bounds.y1 = (short)((5 * bounds.y0 + bounds.y1) / 6 + 9);
	bounds.y0 = bounds.y1 - 15;

	draw_string_set_draw_mode(font_index, NONE, 2, 8, &color);
	draw_string_set_color(&color);
	rasterizer_draw_unicode_string(&bounds, NULL, NULL, 0, message);
	draw_string_set_format(NONE, 0, 0);
	draw_string_set_tab_stops(NULL, 0);

	return;
}

/* port: SCOREBOARD FADE (display.scoreboard_fade: "instant", "fast",
"normal" or "slow"), the seconds the in-game scoreboard takes to fade in or
out: 0, a quarter, a half (the original game's 15 ticks) or 1 */
static real game_engine_scoreboard_fade_seconds(
	void)
{
	static unsigned long read_at = (unsigned long)-1;
	static real seconds = 0.5f;

	/* (read again when Settings changes it) */
	if (read_at != ae_config_player_changes()) /* AE hook */
	{
		char const *value = config_string("display.scoreboard_fade");

		read_at = ae_config_player_changes(); /* AE hook */
		if (!csstrcmp(value, "instant"))
			seconds = 0.0f;
		else if (!csstrcmp(value, "fast"))
			seconds = 0.25f;
		else if (!csstrcmp(value, "slow"))
			seconds = 1.0f;
		else
			seconds = 0.5f;
	}

	return seconds;
}

/* port: who is talking in voice chat (network_voice.c), down the view's
left from below its middle: each machine's first player's name after its
speaker (this machine's own too, as it talks), VOICE_SPEAKERS_SCALE times
the HUD's text, in the colours of the names above players' heads (an ally's
or an enemy's: hud_player_name_color; in co-op every player an ally), this
machine's own white; while the scores are hidden */
#define VOICE_SPEAKERS_SCALE 0.8f

static void game_engine_rasterize_voice_speakers(
	void)
{
	enum
	{
		MAXIMUM_SPEAKER_ROWS = 8,
	};
	rectangle2d bounds = render.camera.window_bounds;
	long font_index = hud_get_font_index();
	long machines_listed[MULTIPLAYER_MAXIMUM_PLAYERS];
	short listed_count = 0;
	struct data_iterator iterator;
	struct player_datum *player;
	struct font_header *font;
	short line_height;
	short row = 0;
	short left;
	short top;
	struct player_datum *viewer;

	if (ae_hud_style_voice_speakers()) /* AE hook */
		return;
	if (font_index == NONE || !network_voice_available())
		return;
	offset_rectangle2d(&bounds, -render.camera.viewport_bounds.x0, -render.camera.viewport_bounds.y0);
	font = font_definition_get(font_index);
	line_height = (short)(font->leading_height + font->descending_height + font->ascending_height);
	if (line_height <= 0)
		return;
	/* (laid out at full size, from the list's top left, and drawn scaled
	about it) */
	left = (short)(bounds.x0 + 16);
	top = (short)(bounds.y0 + (bounds.y1 - bounds.y0) * 55 / 100);
	rasterizer_text_set_scale(VOICE_SPEAKERS_SCALE, (real)left, (real)top);
	viewer = local_player_get_next(NONE) != NONE ?
		player_try_and_get(local_player_get_player_index(local_player_get_next(NONE))) : NULL;
	data_iterator_new(&iterator, player_data);
	while ((player = (struct player_datum *)data_iterator_next(&iterator)) != NULL && row < MAXIMUM_SPEAKER_ROWS)
	{
		long machine_index = player->network_player_data.machine_index;
		real_argb_color color;
		rectangle2d icon;
		rectangle2d text;
		short index;

		if (player->quit_out_of_game)
			continue;
		for (index = 0; index < listed_count && machines_listed[index] != machine_index; index++)
			;
		if (index < listed_count || listed_count >= (short)NUMBEROF(machines_listed))
			continue;
		machines_listed[listed_count++] = machine_index;
		if (!network_voice_machine_speaking(machine_index))
			continue;
		/* (the name after the speaker, which is centred on its capitals:
		where they are drawn, scaled) */
		text.x0 = (short)(left + line_height + 4);
		text.x1 = (short)(left + (bounds.x1 - left) / VOICE_SPEAKERS_SCALE);
		text.y0 = (short)(top + row * line_height);
		text.y1 = (short)(text.y0 + line_height);
		/* (allies as the names above heads have them: the same team) */
		if (player->local_player_index != NONE)
		{
			color.alpha = 1.0f;
			color.red = color.green = color.blue = 1.0f;
		}
		else
		{
			hud_player_name_color(!game_engine || (viewer && player->team_index == viewer->team_index), &color);
		}
		draw_string_set_draw_mode(font_index, NONE, 0, 0, &color);
		icon.x0 = left;
		icon.x1 = (short)(left + line_height * VOICE_SPEAKERS_SCALE);
		icon.y0 = (short)(top + (draw_unicode_string_capital_middle(&text, player->name) - top) * VOICE_SPEAKERS_SCALE -
			line_height * VOICE_SPEAKERS_SCALE / 2);
		icon.y1 = (short)(icon.y0 + line_height * VOICE_SPEAKERS_SCALE);
		network_voice_draw_icon(&icon, FALSE, 1.0f);
		rasterizer_draw_unicode_string(&text, NULL, NULL, 0, player->name);
		row++;
	}
	rasterizer_text_set_scale(1.0f, 0.0f, 0.0f);
}

/* port: display.match_timer (off by default, as the Xbox had none): a
timed game's time left, at the top of each player's view, in the color of
the game's messages */
static void game_engine_rasterize_time_left(
	void)
{
	static unsigned long read_at = (unsigned long)-1;
	static boolean shown = FALSE;
	rectangle2d bounds;
	real_argb_color color;
	wchar_t time_string[32];
	long left;

	if (read_at != config_changes())
	{
		read_at = config_changes();
		shown = config_boolean("display.match_timer") != 0;
	}
	if (!shown || !game_engine || game_variant_options_get()->time_limit <= 0 ||
		game_engine_globals.postgame_state != game_engine_mode_active)
	{
		return;
	}

	left = game_variant_options_get()->time_limit * 60L * TICKS_PER_SECOND - game_time_get() + ae_dev_cmd_time_extra(); /* AE hook */
	ticks_to_unicode_time_string(MAX(left, 0), NUMBEROF(time_string), time_string);

	bounds = render.camera.window_bounds;
	offset_rectangle2d(&bounds, -render.camera.viewport_bounds.x0, -render.camera.viewport_bounds.y0);
	bounds.y0 += 8;
	bounds.y1 = bounds.y0 + 15;

	color.alpha = 1.0f;
	color.red = 0.45882353f;
	color.green = 0.7294118f;
	color.blue = 1.0f;
	draw_string_set_draw_mode(hud_globals->messaging.multi_player_font.index, NONE, 2, 0, &color);
	draw_string_set_color(&color);
	rasterizer_draw_unicode_string(&bounds, NULL, NULL, 0, time_string);
	draw_string_set_format(NONE, 0, 0);

	return;
}

static void game_engine_post_rasterize_in_game(
	void)
{
	long local_player_index;
	long player_index;
	struct player_datum *player;
	struct gamepad_state const *gamepad;
	real fade;
	real fade_seconds;

	local_player_index = render.local_player_index;
	player_index = local_player_get_player_index(local_player_index);
	player = player_get(player_index);

	match_assert(
		"c:\\halo\\SOURCE\\game\\game_engine.c",
		0x770,
		NONE != local_player_index);
	match_assert(
		"c:\\halo\\SOURCE\\game\\game_engine.c",
		0x771,
		NULL != game_engine || network_coop_active() || campaign_score_enabled());

	if (game_engine && player)
		internal_rasterize_target_name(player_index);
	game_engine_rasterize_time_left();
#ifdef HALO_GAME_BROWSER
	/* port: a Bomb game type's HUD (game_engine_bomb.c) */
	if (game_engine && player)
		game_engine_bomb_rasterize(player_index);
#endif

	gamepad = input_get_gamepad_state(local_player_index);
	fade = game_engine_globals.hud_message_timers[local_player_index];
	fade_seconds = game_engine_scoreboard_fade_seconds();
	if ((!gamepad ||
		!gamepad->buttons[_gamepad_binary_button_back]) &&
		(!game_engine || game_engine_globals.postgame_state != game_engine_mode_postgame_delay))
	{
		/* a frame is no longer a tick (render_interpolation.c): fade in half
		a second, not in 15 frames. port: in SCOREBOARD FADE's time, at once
		with none */
		if (fade_seconds > 0.0f)
			fade -= 0.06666667f * main_get_seconds_elapsed() * TICKS_PER_SECOND * (0.5f / fade_seconds);
		else
			fade = 0.0f;
	}
	else
	{
		if (fade_seconds > 0.0f)
			fade += 0.06666667f * main_get_seconds_elapsed() * TICKS_PER_SECOND * (0.5f / fade_seconds);
		else
			fade = 1.0f;
	}

	fade = PIN(fade, 0.0f, 1.0f);
	ae_scoreboard_log_view(local_player_index, gamepad && gamepad->buttons[_gamepad_binary_button_back], fade); /* AE hook */
	if (ae_test_scoreboard_shown()) fade = 1.0f; /* AE hook */
	if (ae_pause_scoreboard_shown(local_player_index)) fade = 1.0f; /* AE hook */
	if (fade > 0.0f)
	{
		real alpha = linear_to_non_linear_alpha(fade);

		game_engine_rasterize_in_game_score(player_index, alpha);
	}
	else if (local_player_count() <= 1)
	{
		/* (port: the full-screen scoreboard's scroll forgotten) */
		game_engine_scoreboard_closed();
	}
	/* (port: who is talking, in the first view, while the scores are not
	shown) */
	if (fade <= 0.0f && local_player_index == local_player_get_next(NONE))
		game_engine_rasterize_voice_speakers();

	game_engine_globals.hud_message_timers[local_player_index] = fade;

	return;
}

/* port: how far a local player's view's scoreboard has faded in (0 closed,
1 shown), as game_engine_post_rasterize_in_game last drew it; 0 with no
game */
real game_engine_scoreboard_shown(
	short local_player_index)
{
	if (!game_engine_running() || local_player_index < 0 ||
		local_player_index >= NUMBEROF(game_engine_globals.hud_message_timers))
	{
		return 0.0f;
	}

	return PIN(game_engine_globals.hud_message_timers[local_player_index], 0.0f, 1.0f);
}

/* port: whether a local player's view's scoreboard is opening or open this
frame, as game_engine_post_rasterize_in_game will draw it after the HUD in
the same pass (BACK held, or the postgame's delay): the HUD hides what the
board would meet (the power column, TRAINING's waypoints) from the frame it
appears, not a frame
later as game_engine_scoreboard_shown has it */
boolean game_engine_scoreboard_held(
	short local_player_index)
{
	struct gamepad_state const *gamepad;

	if (!game_engine_running() || local_player_index < 0 ||
		local_player_index >= NUMBEROF(game_engine_globals.hud_message_timers))
	{
		return FALSE;
	}
	gamepad = input_get_gamepad_state(local_player_index);

	return (gamepad && gamepad->buttons[_gamepad_binary_button_back]) ||
		game_engine_globals.postgame_state == game_engine_mode_postgame_delay;
}

/* port: a replay's playback's scores, with Back held: the full-screen
scoreboard, the watched player's row as a player's own
(port/linux/game/network_replay_playback.c) */
void game_engine_port_rasterize_scores(
	long player_index)
{
	if (game_engine || network_coop_active())
		game_engine_rasterize_in_game_score(player_index, 1.0f);
}

long game_engine_player_get_team_index(
	long player_index)
{
	long team_index = 1;

	match_assert("c:\\halo\\SOURCE\\game\\game_engine.c", 0xC11, game_engine);

	if (!game_engine->team_index_override)
		/* port: 0 or 1 (another machine's player has no local player: -1) */
		team_index = PIN(player_get(player_index)->local_player_index % 2, 0, 1);

	return team_index;
}

void game_engine_update_player_always_invis(
	long player_index)
{
	ae_h2_traits_update(player_index); /* AE hook */
	if (game_engine)
	{
		if ((TEST_FLAG(global_variant.universal_variant.flags, _game_variant_always_invisible_bit) ||
			game_engine_test_trait(player_index, 1) || ae_h2_traits_invisible(player_index)) && /* AE hook */
			player_get(player_index)->unit_index!=NONE)
		{
			player_handle_powerup_minor(player_index, 0, 15);
		}
	}

	return;
}

boolean game_engine_player_has_flag(
	long player_index)
{
	boolean has_flag = FALSE;

	if (player_index!=NONE)
	{
		struct player_datum *player = player_get(player_index);

		if (player->unit_index!=NONE)
		{
			struct unit_datum *unit = unit_get(player->unit_index);
			long weapon_index;

			for (weapon_index = 0; weapon_index<MAXIMUM_WEAPONS_PER_UNIT; weapon_index++)
			{
				long weapon_object_index = unit->unit.weapon_object_indices[weapon_index];

				if (weapon_object_index!=NONE && weapon_is_flag(weapon_object_index))
				{
					has_flag = TRUE;
					break;
				}
			}
		}
	}

	return has_flag;
}

void game_show_score(
	long player_index,
	long score)
{
	game_show_score_extended(player_index, score, NONE);

	return;
}

void get_postgame_hilite_colors(
	real_argb_color *winner_color,
	real_argb_color *normal_color,
	real_argb_color *hilite_color)
{
	winner_color->red = 0.45882353f;
	winner_color->green = 0.7294118f;
	winner_color->blue = 1.0f;
	winner_color->alpha = 1.0f;

	normal_color->red = 1.0f;
	normal_color->green = 1.0f;
	normal_color->blue = 0.0f;
	normal_color->alpha = 1.0f;

	get_selected_color(hilite_color);

	return;
}

boolean game_engine_running(
	void)
{
	boolean running = game_engine!=NULL;

	return running;
}

/* port: whether the game is over and its scores are shown (where the
host's button starts the next, game_engine_update) */
boolean game_engine_showing_postgame(
	void)
{
	return game_engine != NULL && game_engine_globals.postgame_state == game_engine_mode_postgame_rasterize;
}

/* port: whether the game is over: from its end (the postgame's delay before
the scores) on, while game_engine_running still holds */
boolean game_engine_game_over(
	void)
{
	return game_engine != NULL && game_engine_globals.postgame_state != game_engine_mode_active;
}

/* port: whether a game is being played: one of no game engine's (the
campaign, co-op), or its game not over (port/linux/game/latency_meter.c) */
boolean game_engine_in_play(
	void)
{
	return game_engine == NULL || game_engine_globals.postgame_state == game_engine_mode_active;
}

void game_variant_options_default(
	struct game_variant const *variant,
	struct game_variant_options *options)
{
	csmemset(options, 0, sizeof(*options));
	options->friendly_fire = _friendly_fire_on;
	options->loadout = _loadout_category;
	options->primary_weapon = _loadout_weapon_assault_rifle;
	options->secondary_weapon = _loadout_weapon_pistol;
	options->radar_players = variant &&
		!TEST_FLAG(variant->universal_variant.flags, _game_variant_draw_object_in_motion_sensor_bit) ?
		_radar_players_none : _radar_players_all;
	options->vehicle_set[0] = options->vehicle_set[1] =
		variant ? (byte)variant->universal_variant.vehicle_set : 0;
	/* port: OpenCE's gametypes' options at their defaults, with no mode */
	game_modes_options_default(options);
#ifdef HALO_GAME_BROWSER
	/* port: a melee-only Bomb game type: no weapons to start with, none on
	the map (game_engine_bomb.c gives the map's sword, if it has one) */
	if (variant && variant->game_engine_index == game_engine_bomb &&
		TEST_FLAG(variant->game_engine_variant.bomb.flags, _bomb_melee_only_bit))
	{
		options->loadout = _loadout_custom;
		options->primary_weapon = _loadout_weapon_none;
		options->secondary_weapon = _loadout_weapon_none;
		options->no_map_weapons = TRUE;
	}
#endif

	return;
}

boolean game_engine_force_single_screen(
	void)
{
	boolean force_single_screen = FALSE;

	if (game_engine &&
		game_engine_globals.postgame_state>=game_engine_mode_postgame_rasterize_delay &&
		game_engine_globals.postgame_state<=game_engine_mode_postgame_rasterize)
	{
		force_single_screen = TRUE;
	}

	return force_single_screen;
}

void game_engine_dispose(
	void)
{
	if (game_engine)
	{
		if (game_engine->dispose)
			game_engine->dispose();

		game_engine = NULL;
	}

	return;
}

static void game_engine_update_player_no_shield(
	long player_index)
{
	struct player_datum *player;

	if (game_engine_has_shield(player_index))
		return;

	player = player_get(player_index);
	if (player->unit_index != NONE)
	{
		struct unit_datum *unit = unit_get(player->unit_index);

		unit->object.shield_vitality = 0.0f;
		unit->object.maximum_shield_vitality = 0.0f;
	}

	return;
}

static void game_engine_build_lighting(
	void)
{
	long player_count = 0;

	{
		struct data_iterator iterator;

		data_iterator_new(&iterator, player_data);
		while (data_iterator_next(&iterator))
			player_count++;
	}

	/* port: the Xbox turned dynamic lights off past 13 players, or past 8
	with two vehicles, and the flashlight off past 4 players or 4 vehicles.
	A match on a map with a few vehicles then had a flashlight, and the next
	one did not. The beam is a dynamic light, so both stay on. */

	if (player_count >= 5)
		SET_FLAG(game_engine_globals.flags, _game_engine_5_or_more_players_bit, TRUE);

	if (player_count >= 9)
		SET_FLAG(game_engine_globals.flags, _game_engine_9_or_more_players_bit, TRUE);

	return;
}

void game_engine_dispose_from_old_map(
	void)
{
	ae_silent_log_counts(); /* AE hook */
	if (game_engine && game_engine->dispose_from_old_map)
		game_engine->dispose_from_old_map();

	return;
}

void game_engine_game_ending(
	void)
{
	if (game_engine && game_engine->game_ending)
		game_engine->game_ending();

	return;
}

void game_engine_game_starting(
	void)
{
	if (game_engine)
	{
		if (game_engine->game_starting)
			game_engine->game_starting();

		game_engine_build_lighting();
	}

	return;
}

void game_engine_statistics_append(
	long statistic)
{
	if (game_engine && game_engine->statistics_append)
		game_engine->statistics_append(statistic);

	return;
}

void game_engine_handle_client_message(
	void *message)
{
	if (game_engine && game_engine->handle_client_message)
		game_engine->handle_client_message(message);

	return;
}

void game_engine_handle_server_message(
	void *message)
{
	if (game_engine && game_engine->handle_server_message)
		game_engine->handle_server_message(message);

	return;
}

void game_engine_post_rasterize_objects(
	void)
{
	if (game_engine && game_engine->post_rasterize_objects)
		game_engine->post_rasterize_objects();

	return;
}

/* port: PRE-GAME COUNTDOWN (game_engine_pregame_countdown) in this local
player's view, over its HUD: the view black, a large 3, 2, 1 in the HUD's
font and colour centred in it, the black fading out over the countdown's
last half second. Drawn from game time (the tick's fraction between), as the
input it holds back (players_update_before_game) */
#define PREGAME_COUNTDOWN_FADE_TICKS 15
#define PREGAME_COUNTDOWN_DIGIT_HEIGHT 0.35f	/* (of the view's height) */

static void game_engine_rasterize_pregame_countdown(
	void)
{
	long ticks_left = game_engine_pregame_countdown_ticks_left();
	real time_left;
	real black;
	short view_width = (short)(render.camera.viewport_bounds.x1 - render.camera.viewport_bounds.x0);
	short view_height = (short)(render.camera.viewport_bounds.y1 - render.camera.viewport_bounds.y0);
	long font_index;

	if (ticks_left <= 0)
		return;
	/* (game_time_get() is the next tick: the frame is between it and the
	one before) */
	time_left = (real)ticks_left - game_time_get_tick_fraction();
	black = PIN(time_left / PREGAME_COUNTDOWN_FADE_TICKS, 0.0f, 1.0f);
	if (black > 0.0f)
	{
		rectangle2d view;

		/* (the view's bounds, relative to itself: where this pass draws) */
		view.x0 = 0;
		view.y0 = 0;
		view.x1 = view_width;
		view.y1 = view_height;
		draw_quad(&view, (pixel32)(long)(black * 255.0f + 0.5f) << 24);
	}

	if (ae_hud_style_countdown(ticks_left, view_width, view_height)) /* AE hook */
		return;
	font_index = hud_globals->messaging.single_player_font.index != NONE ?
		hud_globals->messaging.single_player_font.index : hud_globals->messaging.multi_player_font.index;
	if (font_index != NONE)
	{
		struct font_header *font = font_definition_get(font_index);
		long line_height = MAX(font->ascending_height + font->descending_height, 1);
		real scale = MAX(PREGAME_COUNTDOWN_DIGIT_HEIGHT * view_height / line_height, 1.0f);
		real center_x = view_width / 2.0f;
		real center_y = view_height / 2.0f;
		rectangle2d bounds;
		real_argb_color color = hud_globals->messaging.state_color;
		wchar_t digit[2];

		digit[0] = (wchar_t)(L'0' + (ticks_left + TICKS_PER_SECOND - 1) / TICKS_PER_SECOND);
		digit[1] = 0;
		color.alpha = 1.0f;
		/* (a line centred on the view's centre, scaled about it) */
		bounds.x0 = 0;
		bounds.x1 = view_width;
		bounds.y0 = (short)(center_y - line_height / 2);
		bounds.y1 = (short)(bounds.y0 + line_height);
		draw_string_set_draw_mode(font_index, NONE, _text_justification_center, 0, &color);
		rasterizer_text_set_scale(scale, center_x, center_y);
		rasterizer_draw_unicode_string(&bounds, NULL, NULL, 0, digit);
		rasterizer_text_set_scale(1.0f, 0.0f, 0.0f);
	}

	return;
}

void game_engine_post_rasterize(
	void)
{
	if (game_engine)
	{
		switch (game_engine_globals.postgame_state)
		{
		case game_engine_mode_active:
		case game_engine_mode_postgame_delay:
			game_engine_post_rasterize_in_game();
			game_engine_rasterize_pregame_countdown();
			break;
		case game_engine_mode_postgame_rasterize_delay:
		case game_engine_mode_postgame_rasterize:
			game_engine_post_rasterize_post_game();
			break;
		default:
			match_assert(
				"c:\\halo\\SOURCE\\game\\game_engine.c",
				0x7B7,
				!"unreachable");
			break;
		}
	}
	/* port: network co-op's campaign has the scoreboard too, of names, kills,
	deaths and pings, and with the campaign's score (game.campaign_score) a single
	player's campaign too, of the score (game_engine_rasterize_scoreboard) */
	else if (network_coop_active() || campaign_score_enabled())
	{
		game_engine_post_rasterize_in_game();
	}

	return;
}

void game_engine_nonplayer_post_rasterize(
	void)
{
	if (game_engine)
	{
		switch (game_engine_globals.postgame_state)
		{
		case game_engine_mode_active:
		case game_engine_mode_postgame_delay:
			game_engine_press_start_to_begin();
			break;

		case game_engine_mode_postgame_rasterize_delay:
		case game_engine_mode_postgame_rasterize:
			{
				rectangle2d window_bounds;
				long local_player_index;

				game_engine_post_rasterize_post_game();
				window_bounds.x0 = 0;
				window_bounds.x1 = 640;
				window_bounds.y0 = 0;
				window_bounds.y1 = 480;

				for (local_player_index = 0;
					local_player_index < MAXIMUM_LOCAL_PLAYERS;
					local_player_index++)
				{
					render_ui_widgets_postgame(
						(short)local_player_index,
						&window_bounds);
					rumble_player_clear((short)local_player_index);
				}
			}
			break;

		default:
			match_assert(
				"c:\\halo\\SOURCE\\game\\game_engine.c",
				0xE3B,
				!"unreachable");
			break;
		}
	}

	return;
}

static void game_engine_update_teleporter(
	long player_index)
{
	static int blocked_message_delay = 0;
	static long fade_function = 0;
	static long screen_flash_type = 6;
	static real max_intensity = 1.0f;
	static real alpha = 0.5f;
	static real red = 0.35f;
	static real green = 1.0f;
	static real blue = 0.35f;
	static real duration = 1.0f;
	struct scenario *scenario = global_scenario_get();
	struct player_datum *player = player_get(player_index);
	struct unit_datum *unit;
	struct scenario_netgame_flag *source_flag;
	struct scenario_netgame_flag *destination_flag;
	real_vector3d forward;
	long source_flag_index;
	long destination_flag_index;

	if (player->unit_index == NONE)
		return;

	unit = unit_get(player->unit_index);
	/* port: guard against out-of-range teleporter_index in single player or after live edits */
	if (player->teleporter_index < 0 || player->teleporter_index >= scenario->netgame_flags.count)
		player->teleporter_index = NONE;
	if (player->teleporter_index != NONE)
	{
		struct scenario_netgame_flag *previous_flag = TAG_BLOCK_GET_ELEMENT(
			&scenario->netgame_flags,
			player->teleporter_index,
			struct scenario_netgame_flag);

		if (distance_squared3d(&previous_flag->position, &unit->object.position) > 1.0f)
			player->teleporter_index = NONE;
	}

	source_flag_index = NONE;
	find_netgame_flags(
		&unit->object.position,
		0.5f,
		0.0f,
		_netgame_flag_teleporter_source,
		NONE,
		1,
		&source_flag_index);
	if (source_flag_index == NONE ||
		source_flag_index == player->teleporter_index)
	{
		return;
	}

	source_flag = TAG_BLOCK_GET_ELEMENT(
		&scenario->netgame_flags,
		source_flag_index,
		struct scenario_netgame_flag);
	destination_flag_index = NONE;
	find_netgame_flags(
		NULL,
		0.0f,
		0.0f,
		_netgame_flag_teleporter_target,
		source_flag->team_index,
		1,
		&destination_flag_index);
	if (destination_flag_index != NONE)
	{
		destination_flag = TAG_BLOCK_GET_ELEMENT(
			&scenario->netgame_flags,
			destination_flag_index,
			struct scenario_netgame_flag);

		{
			struct collision_feature_list features;
			struct player_datum *unit_player;
			real_point3d position;
			real height;
			real radius;

			unit = unit_get(player->unit_index);
			forward = unit->object.forward;
			unit_player = player_get(player_index);
			biped_get_physics_pill(
				unit_player->unit_index,
				&position,
				&height,
				&radius);
			position = destination_flag->position;
			{
				struct collision_plane point_test_result;

				if (collision_get_features_in_sphere(
						0x200380,
						&position,
						height + radius * 2.0f,
						height,
						radius,
						NONE,
						&features) &&
					collision_features_test_point(
						&features,
						&position,
						&point_test_result))
				{
					if (point_test_result.object_index != NONE)
					{
						if (TEST_FLAG(
								_object_mask_unit,
								object_get(
									point_test_result.object_index)
									->object.type))
						{
							struct unit_datum *blocking_unit = unit_get(
								point_test_result.object_index);
							if (blocking_unit->unit.player_index != NONE)
							{
								struct player_datum *blocking_player =
									player_get(blocking_unit->unit.player_index);
								blocking_player->is_blocking_teleporter = TRUE;
								blocking_player->telefrag_timeout++;
							}
						}
					}

					if (blocked_message_delay > 0)
					{
						blocked_message_delay--;
						return;
					}

					blocked_message_delay = 120;
					{
						long string_list_index =
							tag_loaded('ustr', "ui\\multiplayer_game_text");
						wchar_t const *message;

						if (string_list_index != NONE)
							message = unicode_string_list_get_string(
								string_list_index,
								0x65);
						else
							message = L"";
						hud_print_message(
							unit_get_local_player_index(unit_player->unit_index),
							message);
					}
					return;
				}
			}
		}

		if (player->local_player_index != NONE)
		{
			game_engine_play_multiplayer_sound(_multiplayer_sound_teleporter_activate);
			if (player->local_player_index != NONE)
			{
				struct screen_flash_definition screen_flash = { 0 };

				screen_flash.fade_function = fade_function;
				screen_flash.type = screen_flash_type;
				screen_flash.duration = duration;
				screen_flash.priority = 2;
				screen_flash.max_intensity = max_intensity;
				screen_flash.zero_scale_factor = 0.0f;
				screen_flash.screen_flash_color.alpha = alpha;
				screen_flash.screen_flash_color.red = red;
				screen_flash.screen_flash_color.green = green;
				screen_flash.screen_flash_color.blue = blue;
				player_effect_screen_flash(
					player_index,
					&screen_flash,
					1.0f);
			}
		}

		{
			real angle =
				arctangent(forward.j, forward.i) +
				destination_flag->facing -
				source_flag->facing;

			forward.i = cosine(angle);
			forward.j = sine(angle);
			normalize3d(&forward);
			object_set_position(
				player->unit_index,
				&destination_flag->position,
				&forward,
				NULL);
			if (player->local_player_index != NONE)
				player_control_set_facing(player->local_player_index, &forward);

			player->teleporter_index = find_netgame_flag(
				&unit->object.position,
				1.0f,
				0.0f,
				_netgame_flag_teleporter_source,
				NONE);
		}
		return;
	}

	console_printf(
		FALSE,
		"failed to teleport %d",
		source_flag->team_index);

	return;
}

/* port: a Forge map's events (port/forge/src/forge_events.c's
forge_events_note, its _forge_event_note_death) */
void forge_events_note(int note, long team_index);
#define FORGE_EVENT_NOTE_DEATH 2
/* (and a vehicle its event makes, which the vehicle respawn leaves be) */
int forge_events_object_bound(long object_index);
/* port: a Forge map's item or vehicle Forge makes again itself (its RESPAWN
set, or waiting on its event): the game's own respawn leaves its place be
(port/forge/src/forge_3d_mode.c) */
int forge_respawn_managed_at(float x, float y, float z, int vehicle);

/* port: the gametype's vehicle respawn time (game_variant_options): the
host puts a vehicle destroyed, or left empty away from where the map put
it, back there after the time (the clients get the host's: the distributed
netcode). Vehicles otherwise stay where they are left (the Xbox game's). */
enum
{
	/* (a map places up to 80 vehicles, a Halo PC map more: those past this
	never came back; 48 bytes each, outside the game state) */
	MAXIMUM_VEHICLE_HOMES = 1024
};

static struct
{
	long object_index;
	long definition_index;
	real_point3d position;
	real_vector3d forward;
	real_vector3d up;
	long idle_since;
	/* (the scenario name the map's scripts teleport; NONE when it had none) */
	short name_index;
} game_engine_vehicle_homes[MAXIMUM_VEHICLE_HOMES];
static short game_engine_vehicle_home_count = NONE;

/* still on the pad the map put it on: further than this, and empty, it can
come back */
#define VEHICLE_HOME_AWAY_SQUARED 4.0f

/* whether nobody rides the vehicle: no driver or gunner, and no rider among
its children (which hold its own weapons too) */
static boolean game_engine_vehicle_empty(
	struct unit_datum *vehicle)
{
	long child_index;

	if (vehicle->unit.driver_object_index != NONE || vehicle->unit.gunner_object_index != NONE)
		return FALSE;
	for (child_index = vehicle->object.first_child_object_index; child_index != NONE;
		child_index = object_get(child_index)->object.next_object_index)
	{
		if (object_get(child_index)->object.type == _object_type_biped)
			return FALSE;
	}
	return TRUE;
}

/* a living vehicle of the home's kind on its pad, but except, that no other
home follows (one a map's script put there in place of the home's: another
home's vehicle parked there is still that home's), else NONE */
static long game_engine_vehicle_home_on_pad(
	short home,
	long except)
{
	struct object_iterator iterator;

	object_iterator_new(&iterator, _object_mask_vehicle, 0);
	while (object_iterator_next(&iterator))
	{
		struct object_datum *object = object_get(iterator.index);
		real dx = object->object.position.x - game_engine_vehicle_homes[home].position.x;
		real dy = object->object.position.y - game_engine_vehicle_homes[home].position.y;
		real dz = object->object.position.z - game_engine_vehicle_homes[home].position.z;
		short other;

		if (iterator.index == except || TEST_FLAG(object->object.damage_flags, _object_dead_bit) ||
			object->definition_index != game_engine_vehicle_homes[home].definition_index ||
			dx * dx + dy * dy + dz * dz > VEHICLE_HOME_AWAY_SQUARED)
		{
			continue;
		}
		for (other = 0; other < game_engine_vehicle_home_count; other++)
		{
			if (other != home && game_engine_vehicle_homes[other].object_index == iterator.index)
				break;
		}
		if (other == game_engine_vehicle_home_count)
			return iterator.index;
	}
	return NONE;
}

/* the home follows this vehicle, which keeps (or takes) the home's name */
static void game_engine_vehicle_home_follow(
	short home,
	long object_index)
{
	game_engine_vehicle_homes[home].object_index = object_index;
	if (game_engine_vehicle_homes[home].name_index == NONE)
		game_engine_vehicle_homes[home].name_index = object_get(object_index)->object.name_index;
	else
		object_claim_scenario_name(object_index, game_engine_vehicle_homes[home].name_index);
}

/* the vehicle this home should follow. The recorded one, if it is still
alive. A map script often destroys that one and creates it again under the
same name, or in its place: that one is this home's vehicle, and a second is
not put on the pad with it. */
static long game_engine_vehicle_home_current(
	short home)
{
	long object_index = game_engine_vehicle_homes[home].object_index;
	struct unit_datum *vehicle = unit_try_and_get(object_index);
	long named_index;

	if (vehicle && !TEST_FLAG(vehicle->object.damage_flags, _object_dead_bit))
		return object_index;

	named_index = game_engine_vehicle_homes[home].name_index == NONE ? NONE :
		object_index_from_name_index(game_engine_vehicle_homes[home].name_index);
	vehicle = unit_try_and_get(named_index);
	if (vehicle && !TEST_FLAG(vehicle->object.damage_flags, _object_dead_bit))
	{
		game_engine_vehicle_homes[home].object_index = named_index;
		return named_index;
	}

	object_index = game_engine_vehicle_home_on_pad(home, NONE);
	if (object_index != NONE)
		game_engine_vehicle_home_follow(home, object_index);
	return object_index;
}

static void game_engine_update_vehicle_respawn(
	void)
{
	extern int g_forge_session_enabled; /* AE hook */
	long respawn_ticks = ae_vehicle_death_respawn_ticks(game_variant_options_get()->vehicle_respawn_time * TICKS_PER_SECOND); /* AE hook */
	long now = game_time_get();
	short index;

	if (respawn_ticks <= 0 || network_game_distributed_client() || g_forge_session_enabled || now % TICKS_PER_SECOND) /* AE hook */
		return;
	if (firefight_active() && global_scenario_get()->type == _scenario_type_multiplayer)
		return;
	/* (where the map put them: the vehicles there at the first look) */
	if (game_engine_vehicle_home_count == NONE)
	{
		struct object_iterator iterator;

		game_engine_vehicle_home_count = 0;
		object_iterator_new(&iterator, _object_mask_vehicle, 0);
		while (object_iterator_next(&iterator) && game_engine_vehicle_home_count < MAXIMUM_VEHICLE_HOMES)
		{
			struct object_datum *object = object_get(iterator.index);
			short home;

			/* port: (a Forge map's vehicle made by its event, forge_events.c, has
			no home: its event makes it again) */
			if (forge_events_object_bound(iterator.index))
				continue;
			home = game_engine_vehicle_home_count++;

			game_engine_vehicle_homes[home].object_index = iterator.index;
			game_engine_vehicle_homes[home].definition_index = object->definition_index;
			game_engine_vehicle_homes[home].position = object->object.position;
			object_get_orientation(iterator.index, &game_engine_vehicle_homes[home].forward,
				&game_engine_vehicle_homes[home].up);
			game_engine_vehicle_homes[home].idle_since = NONE;
			game_engine_vehicle_homes[home].name_index = object->object.name_index;
			ae_vehicle_death_class_log(object->definition_index, iterator.index); /* AE hook */
		}
	}
	for (index = 0; index < game_engine_vehicle_home_count; index++)
	{
		long object_index;
		struct unit_datum *vehicle;
		boolean waiting = TRUE;

		/* port: (Forge's to make again: forge_respawn_managed_at) */
		if (forge_respawn_managed_at(game_engine_vehicle_homes[index].position.x,
				game_engine_vehicle_homes[index].position.y, game_engine_vehicle_homes[index].position.z, 1))
		{
			game_engine_vehicle_homes[index].idle_since = NONE;
			continue;
		}
		object_index = game_engine_vehicle_home_current(index);
		vehicle = unit_try_and_get(object_index);

		if (vehicle && !TEST_FLAG(vehicle->object.damage_flags, _object_dead_bit))
		{
			real dx = vehicle->object.position.x - game_engine_vehicle_homes[index].position.x;
			real dy = vehicle->object.position.y - game_engine_vehicle_homes[index].position.y;
			real dz = vehicle->object.position.z - game_engine_vehicle_homes[index].position.z;

			waiting = dx * dx + dy * dy + dz * dz > VEHICLE_HOME_AWAY_SQUARED && game_engine_vehicle_empty(vehicle) && ae_vehicle_death_intact_returns(); /* AE hook */
		}
		if (!waiting)
			game_engine_vehicle_homes[index].idle_since = NONE;
		else if (game_engine_vehicle_homes[index].idle_since == NONE)
			game_engine_vehicle_homes[index].idle_since = now;
		else if (now - game_engine_vehicle_homes[index].idle_since >= ae_vehicle_death_class_respawn_ticks(game_engine_vehicle_homes[index].definition_index, respawn_ticks)) /* AE hook */
		{
			struct object_placement_data placement_data;
			long stale_index = game_engine_vehicle_homes[index].object_index;
			long named_index = game_engine_vehicle_homes[index].name_index == NONE ? NONE :
				object_index_from_name_index(game_engine_vehicle_homes[index].name_index);
			struct unit_datum *named = unit_try_and_get(named_index);
			long on_pad = game_engine_vehicle_home_on_pad(index, object_index);

			/* (a vehicle under the home's name that someone rides is theirs:
			the home follows it, and waits for it) */
			if (named && named_index != stale_index && !TEST_FLAG(named->object.damage_flags, _object_dead_bit) &&
				!game_engine_vehicle_empty(named))
			{
				game_engine_vehicle_homes[index].object_index = named_index;
				game_engine_vehicle_homes[index].idle_since = NONE;
				continue;
			}
			/* (the home's vehicle, empty or wrecked, goes; and the one under
			its name, but for one on the pad, which it follows instead of a
			new one: as many vehicles as before) */
			if (unit_try_and_get(stale_index))
				object_delete(stale_index);
			if (named && named_index != stale_index && named_index != on_pad)
				object_delete(named_index);
			if (on_pad != NONE)
			{
				game_engine_vehicle_home_follow(index, on_pad);
				game_engine_vehicle_homes[index].idle_since = NONE;
				continue;
			}
			object_placement_data_new(&placement_data, game_engine_vehicle_homes[index].definition_index, NONE);
			placement_data.position = game_engine_vehicle_homes[index].position;
			placement_data.forward = game_engine_vehicle_homes[index].forward;
			placement_data.up = game_engine_vehicle_homes[index].up;
			game_engine_vehicle_homes[index].object_index = object_new(&placement_data);
			object_claim_scenario_name(
				game_engine_vehicle_homes[index].object_index,
				game_engine_vehicle_homes[index].name_index);
			game_engine_vehicle_homes[index].idle_since = NONE;
		}
	}
}

/* port: PRE-GAME COUNTDOWN's beep at each of its 3, 2 and 1, the stock
game's respawn countdown's (game_engine_client_respawn_countdown), on this
machine for its own players: the first at the first tick of it this machine
runs (a client's clock may start a few ticks into the game); and at its end
the respawn countdown's last sound, as the players are let go */
static void game_engine_update_pregame_countdown_sound(
	void)
{
	static long last_beep_tick = NONE;
	static long last_beep_second = NONE; /* AE hook */
	long ticks_left = game_engine_pregame_countdown_ticks_left();
	long now;

	if (ticks_left <= 0)
	{
		/* (only when this machine ran the countdown to its end, not when
		the game was left or ended during it) */
		if (last_beep_tick != NONE && local_player_count() > 0 &&
			game_engine_pregame_countdown() &&
			game_engine_globals.postgame_state == game_engine_mode_active)
		{
			game_engine_play_multiplayer_sound(_multiplayer_sound_respawn);
		}
		last_beep_tick = NONE;
		return;
	}
	now = game_time_get();
	/* (AE: the beep at each change of the digit drawn, so a countdown starting mid-second, a Bomb round's, beeps in
	step with it) */
	if (last_beep_tick == NONE || now < last_beep_tick ||
		(ticks_left + TICKS_PER_SECOND - 1) / TICKS_PER_SECOND != last_beep_second) /* AE hook */
	{
		if (local_player_count() > 0)
			game_engine_play_multiplayer_sound(_multiplayer_sound_countdown_for_respawn);
		last_beep_tick = now;
		last_beep_second = (ticks_left + TICKS_PER_SECOND - 1) / TICKS_PER_SECOND; /* AE hook */
	}

	return;
}

/* port: Halo PC's countdown of a time limit's end, as display.time_remaining
says (on by default; the Xbox game had no time limit). Each local player's
HUD messages get a line when twenty, fifteen and ten minutes are left, at
each whole minute from five down to one, and with thirty seconds left, then at each whole second from
GAME_ENGINE_TIME_REMAINING_SECONDS down to one, " :05 Remaining": the game's
time string and multiplayer_game_text's " Remaining" (189), as the
scoreboard's title has (as Custom Edition and MCC show them). Every machine
counts from the game time it has, so the host sends nothing for it. A game
joined or a setting turned on during the countdown starts at the next line
due */
enum
{
	GAME_ENGINE_TIME_REMAINING_SECONDS = 5
};

static boolean game_engine_time_remaining_shown_at(
	long second)
{
	return (second >= 1 && second <= GAME_ENGINE_TIME_REMAINING_SECONDS) ||
		second == 30 || (second >= 60 && second <= 5 * 60 && second % 60 == 0) ||
		second == 10 * 60 || second == 15 * 60 || second == 20 * 60;
}

static long game_engine_time_remaining_second = NONE;

static void game_engine_update_time_remaining(
	void)
{
	long left = game_engine_time_limit_ticks_left();
	long second;

	if (left == NONE || game_engine_globals.postgame_state != game_engine_mode_active)
	{
		game_engine_time_remaining_second = NONE;
		return;
	}

	/* (the seconds left, rounded up: the line for five is due when five
	seconds are left to the tick) */
	second = (left + TICKS_PER_SECOND - 1) / TICKS_PER_SECOND;
	/* (NONE, the first second seen, below every second: only noted) */
	if (second < game_engine_time_remaining_second &&
		game_engine_time_remaining_shown_at(second) &&
		config_boolean("display.time_remaining"))
	{
		wchar_t time_string[32];
		wchar_t message[64];
		long string_list_index = tag_loaded('ustr', "ui\\multiplayer_game_text");
		wchar_t *remaining_string = string_list_index != NONE ?
			unicode_string_list_get_string(string_list_index, 189) : L"";
		struct data_iterator iterator;
		struct player_datum *player;

		ticks_to_unicode_time_string(second * TICKS_PER_SECOND, NUMBEROF(time_string), time_string);
		usnprintf(message, NUMBEROF(message), L"%s%s", time_string, remaining_string);
		message[NUMBEROF(message) - 1] = 0;

		data_iterator_new(&iterator, player_data);
		while ((player = (struct player_datum *)data_iterator_next(&iterator)) != NULL)
		{
			if (player->local_player_index != NONE)
				hud_print_message(player->local_player_index, message);
		}
	}
	game_engine_time_remaining_second = second;

	return;
}

/* port: the gametype's name, then "Training Mode!" with TRAINING and
"Practice Mode!" with PRACTICE MODE, as HUD messages for each local player
as the game starts (after the pre-game countdown when it has one; not on
NHE's maps, whose scripts show theirs; not for a machine joining later than
a few seconds in). The gametype's display name is the scoreboard's, else the
stored one. */
static void game_engine_update_start_text(
	void)
{
	static long last_tick = NONE;
	static boolean shown = FALSE;
	long now = game_time_get();
	long start = game_engine_pregame_countdown() ? PREGAME_COUNTDOWN_TICKS : 0;

	if (last_tick == NONE || now < last_tick || now < start)
		shown = FALSE;
	last_tick = now;
	if (shown || now < start || now >= start + 4 * TICKS_PER_SECOND ||
		game_engine_globals.postgame_state != game_engine_mode_active ||
		hs_scenario_is_nhe() || local_player_count() <= 0)
	{
		return;
	}
	shown = TRUE;
	ae_test_capture("start", 700); /* AE hook */
	{
		/* (40 wide as the scoreboard's: a display name is longer than the stored one) */
		wchar_t name[40];
		char name_ascii[NUMBEROF(name)];
		wchar_t const *mode = NULL;
		short local_player_index;
		long index;

		if (!game_engine_scoreboard_gametype_name(name, NUMBEROF(name)))
		{
			csmemset(name, 0, sizeof(name));
			csmemcpy(name, global_variant.human_readable_game_description,
				sizeof(global_variant.human_readable_game_description));
			name[NUMBEROF(name) - 1] = 0;
		}
		if (game_engine_practice())
			mode = L"Practice Mode!";
		else if (game_engine_training())
			mode = L"Training Mode!";
		if (ae_mode_guard_message()) mode = ae_mode_guard_message(); /* AE hook */
		for (local_player_index = 0; local_player_index < MAXIMUM_LOCAL_PLAYERS; local_player_index++)
		{
			if (local_player_get_player_index(local_player_index) != NONE)
			{
				/* (the newest message is drawn first: the name on top) */
				if (mode)
					hud_print_message(local_player_index, mode);
				/* (a built-in gametype of the tests has no name) */
				if (name[0])
					hud_print_message(local_player_index, name);
			}
		}
		name_ascii[0] = 0;
		for (index = 0; index < (long)NUMBEROF(name); index++)
		{
			name_ascii[index] = name[index] > 0 && name[index] < 128 ? (char)name[index] : '?';
			if (!name[index])
			{
				name_ascii[index] = 0;
				break;
			}
		}
		name_ascii[NUMBEROF(name_ascii) - 1] = 0;
		error(_error_silent, "game start text: %s%s", name_ascii,
			!mode ? "" : game_engine_practice() ? ", Practice Mode!" : ", Training Mode!");
	}
}

void game_engine_update(
	void)
{
	if (game_engine)
	{
		game_engine_update_multiplayer_sound();
		game_engine_update_pregame_countdown_sound();
		game_engine_update_start_text();
		game_engine_update_purge();
		game_engine_update_weapons();
		game_engine_update_item_spawn();
		game_engine_update_vehicle_respawn();
		ae_vehicle_death_update(); /* AE hook */
		ae_spawn_modern_update(); /* AE hook */
		ae_marks_update(); /* AE hook */
		ae_medals_update(); /* AE hook */
		ae_ghost_tune_update(); /* AE hook */
		ae_smoke_grenade_update(); /* AE hook */
		ae_grenades_update(); /* AE hook */
		ae_fall_damage_update(); /* AE hook */
		ae_h2_match_update(); /* AE hook */
		ae_dev_cmd_tick(); /* AE hook */
		ae_obj_tick(); /* AE hook */

		{
			struct data_iterator player_iterator;

			data_iterator_new(&player_iterator, player_data);
			while (data_iterator_next(&player_iterator))
			{
				game_engine_update_player_no_shield(player_iterator.datum_index);
				game_engine_update_player_always_invis(player_iterator.datum_index);
				game_engine_update_teleporter(player_iterator.datum_index);
				ae_map_volumes_player_update(player_iterator.datum_index); /* AE hook */

				/* (on a client of the distributed netcode each game type
				skips what the host decides, whose scores, flags, balls and
				hills it has: game_engine_read_network_state) */
				if (game_engine->player_update_each_tick)
					game_engine->player_update_each_tick(player_iterator.datum_index);
			}
		}

		if (game_engine->update)
			game_engine->update();
		/* port: the last seconds of a time limit (display.time_remaining) */
		game_engine_update_time_remaining();

		switch (game_engine_globals.postgame_state)
		{
		case game_engine_mode_active:
			/* (a client of the distributed netcode ends the game when the host
			has) */
			if (
				!network_game_distributed_client() &&
				game_engine_should_end_game())
			{
				game_engine_end_game();
			}
			break;

		case game_engine_mode_postgame_delay:
			if (game_engine_globals.postgame_timer <= 2.0f &&
				!TEST_FLAG(game_engine_globals.flags, _game_engine_game_over_sound_disabled_bit))
			{
				sound_class_set_gain("", 0.0f, 30);
				sound_class_set_gain("ambient_nature", 0.2f, 30);
				sound_class_set_gain("ambient_machinery", 0.2f, 30);
				sound_class_set_gain("ambient_computers", 0.2f, 30);
				SET_FLAG(game_engine_globals.flags, _game_engine_game_over_sound_disabled_bit, TRUE);
			}

			game_engine_globals.postgame_timer -= 1.0f / TICKS_PER_SECOND;
			if (game_engine_globals.postgame_timer <= 0.0f)
			{
				struct network_game_server *server;

				game_engine_globals.postgame_progress = 0.0f;
				game_engine_globals.postgame_state = game_engine_mode_postgame_rasterize_delay;
				game_engine_globals.postgame_timer = 5.0f;

				{
					struct data_iterator player_iterator;
					struct player_datum *player;

					data_iterator_new(&player_iterator, player_data);
					player = (struct player_datum *)data_iterator_next(&player_iterator);
					while (player)
					{
						if (player->unit_index != NONE)
							unit_kill(player->unit_index);
						if (player->local_player_index != NONE)
							rumble_player_clear(player->local_player_index);

						player = (struct player_datum *)data_iterator_next(&player_iterator);
					}
				}

				{
					struct object_iterator object_iterator;

					object_iterator_new(
						&object_iterator,
						_object_mask_vehicle,
						0);
					while (object_iterator_next(&object_iterator))
					{
						object_delete(object_iterator.index);
					}
				}

				server = global_network_game_server_get();
				if (server)
					network_game_server_switch_to_postgame(
						global_network_game_server_get());
			}
			break;

		case game_engine_mode_postgame_rasterize_delay:
		case game_engine_mode_postgame_rasterize:
			break;

		default:
			match_assert(
				"c:\\halo\\SOURCE\\game\\game_engine.c",
				0xA03,
				!"unreachable");
			break;
		}

		/* port: the item timers' (item_timers.c) and the callouts'
		(callouts.c), on every machine; and TRAINING's spawn heat
		(spawn_heat.c), display only */
		item_timers_update();
		callouts_update();
		spawn_heat_update();
	}
	/* port: single-player teleporters and queued sounds */
	else if (global_scenario_try_and_get() && !main_menu_is_active())
	{
		struct data_iterator player_iterator;

		game_engine_update_multiplayer_sound();
		data_iterator_new(&player_iterator, player_data);
		while (data_iterator_next(&player_iterator))
			game_engine_update_teleporter(player_iterator.datum_index);
	}

	return;
}


enum game_engine_message
{
	_game_engine_message_welcome = 0,
	_game_engine_message_killed_by_unknown,
	_game_engine_message_killed_by_biped,
	_game_engine_message_killed_by_vehicle,
	_game_engine_message_killed_by_player,
	_game_engine_message_killed_by_friendly_fire,
	_game_engine_message_killed_by_self,
	_game_engine_message_double_kill,
	_game_engine_message_killed_enemy,
	_game_engine_message_triple_kill,
	_game_engine_message_multi_kill,
	_game_engine_message_five_kills_in_row,
	_game_engine_message_ten_kills_in_a_row,
	_game_engine_message_killed_friendly,
	_game_engine_message_multi_kill_with_score,
	_game_engine_message_triple_kill_with_score,
	_game_engine_message_double_kill_with_score,
	_game_engine_message_ten_kills_in_a_row_with_score,
	_game_engine_message_five_kills_in_row_with_score,
	_game_engine_message_killed_enemy_with_score,
	_game_engine_message_winner,
	_game_engine_message_team_winner,
	_game_engine_message_show_score,
	_game_engine_message_odd_man_out,
	_game_engine_message_out_of_lives,
	_game_engine_message_respawn_timer,
	_game_engine_message_waiting_for_space_to_clear,
	_game_engine_message_player_quit_self,
	_game_engine_message_quit,
	_game_engine_message_press_back_for_score,
	_game_engine_message_time_left,
	NUMBER_OF_GAME_ENGINE_MESSAGES,
};
typedef char ae_killfeed_message_ids_match[(_game_engine_message_killed_by_unknown == 1 && _game_engine_message_killed_by_self == 6 && _game_engine_message_killed_enemy == 8 && _game_engine_message_killed_friendly == 13) ? 1 : -1]; /* AE hook */

/* port: a multi-kill's or a spree's message, the kill's own message in its
place (multiplayer_message); NONE for another */
static long game_engine_message_unmedalled(
	long message)
{
	switch (message)
	{
	case _game_engine_message_double_kill:
	case _game_engine_message_triple_kill:
	case _game_engine_message_multi_kill:
	case _game_engine_message_five_kills_in_row:
	case _game_engine_message_ten_kills_in_a_row:
		return _game_engine_message_killed_enemy;
	default:
		return NONE;
	}
}

enum
{
	_equipment_created_at_rest_bit = 0,
};

/* port: each player's friendly fire penalty (game_variant_options), added to
his next respawn: by the player's absolute index */
static short game_engine_betrayal_penalty[HALO_PORT_MAXIMUM_NETWORK_PLAYERS];

/* port: whether this machine's players have the kill feed: their own
display.kill_feed, if the host lets them (network.kill_feed) */
static boolean game_engine_kill_feed_enabled(
	void)
{
	return config_boolean("display.kill_feed_lines") && network_kill_feed_allowed(); /* AE hook: display.kill_feed is the AE HUD's feed */
}

/* port: bystanders see the map's death message. The victim and killer
already get their own lines, including any score the game type adds. */
static void game_engine_kill_feed_show(
	long killing_player_index,
	long dead_player_index,
	long message)
{
	struct data_iterator iterator;
	struct player_datum *player;
	wchar_t buffer[1024];

	if (!game_engine_kill_feed_enabled())
		return;
	/* (the client may not have the actor that dealt the killing blow) */
	if (message == _game_engine_message_killed_by_unknown &&
		network_distributed_player_killed_by_biped(dead_player_index))
	{
		message = _game_engine_message_killed_by_biped;
	}
	if (!multiplayer_message_internal(dead_player_index, message, killing_player_index, buffer, NUMBEROF(buffer)))
		return;
	buffer[NUMBEROF(buffer) - 1] = 0;

	data_iterator_new(&iterator, player_data);
	while ((player = (struct player_datum *)data_iterator_next(&iterator)) != NULL)
	{
		if (player->local_player_index != NONE &&
			iterator.datum_index != dead_player_index &&
			iterator.datum_index != killing_player_index &&
			!ae_killfeed_replaces_message(player->local_player_index, message)) /* AE hook */
		{
			hud_print_kill_feed_message(player->local_player_index, buffer);
		}
	}

	return;
}

void game_engine_player_killed(
	long killing_player_index,
	long killing_object_index,
	long dead_player_index,
	boolean friendly_fire)
{
	struct player_datum *dead_player = player_get(dead_player_index);
	boolean switch_death;
	boolean player_kill;
	boolean same_player;
	boolean valid_players;
	boolean team_change;
	long message = NONE;

	match_assert(
		"c:\\halo\\SOURCE\\game\\game_engine.c",
		0xA31,
		dead_player_index != NONE);

	if (!game_engine)
		return;

	/* port: the host's kill of a player changing teams (team_change.c, as
	Halo PC's CHANGE TEAMS): nobody's kill, nothing counted, no penalty, no
	message; its clients hear a death of no killer */
	team_change = !network_game_distributed_client() && (team_change_death(dead_player_index) || ae_dev_cmd_quiet_death(dead_player_index) || ae_h2_match_quiet_death(dead_player_index)); /* AE hook */
	if (team_change)
	{
		killing_player_index = NONE;
		killing_object_index = NONE;
		friendly_fire = FALSE;
	}

	/* MCC team-change respawns carry neutral attribution to the netcode. */
	{
		extern void mcc_ui_team_respawn_death(long *, long *, long, boolean *);
		mcc_ui_team_respawn_death(&killing_player_index, &killing_object_index, dead_player_index, &friendly_fire);
	}
	/* port: and a dedicated server's !switch's (server_team_switch.c) */
	switch_death = server_team_switch_player_killed(&killing_player_index, &killing_object_index,
		dead_player_index, &friendly_fire);

	/* the distributed netcode: a client's copy of a death has the host's
	killer (port/linux/game/network_distributed.c) */
	network_distributed_player_killed(&killing_player_index, &killing_object_index, dead_player_index,
		&friendly_fire);
	/* port: a killer who has left the game since is no one's kill */
	if (killing_player_index != NONE && !player_try_and_get(killing_player_index))
		killing_player_index = NONE;
#ifdef HALO_GAME_BROWSER
	/* port: a Bomb goal's blast taking the scoring team's own, which counts
	nothing: no message, no statistics, no penalty; back as the countdown
	starts (game_engine_bomb.c) */
	if (game_engine_bomb_silent_death(killing_player_index, dead_player_index, friendly_fire))
	{
		dead_player->death_time = game_time_get();
		dead_player->respawn_timer = game_engine_bomb_silent_respawn_ticks();
		/* (a team change waiting for the death: the player respawns on the
		new team, team_change.c) */
		if (!network_game_distributed_client())
			team_change_player_died(dead_player_index);
		return;
	}
#endif
#ifdef HALO_GAME_BROWSER
	/* the game list's statistics recorder (port/linux/game/game_stats.c):
	who killed whom, as this machine's game has it; it changes nothing */
	if (!team_change)
		game_stats_player_killed(killing_player_index, dead_player_index, friendly_fire);
#endif
	/* the host's kill of a player who quit, ahead of this client's clock
	(game_update_quit_players has not come to its time yet) */
	if (network_game_distributed_client() && dead_player->quit_out_of_game_time != NONE &&
		killing_player_index == dead_player_index)
	{
		dead_player->quit_out_of_game = TRUE;
	}
	dead_player->death_time = game_time_get();
	ae_test_capture_player_killed(dead_player_index, killing_player_index); /* AE hook */
	if (!team_change) ae_bots_player_killed(killing_player_index, dead_player_index); /* AE hook */
	if (!team_change) ae_medals_player_killed(killing_player_index, dead_player_index, friendly_fire); /* AE hook */
	if (!team_change) ae_killfeed_player_killed(killing_player_index, dead_player_index, friendly_fire); /* AE hook */
	if (!team_change) ae_spawn_modern_player_killed(dead_player_index); /* AE hook */
	/* port: a Forge map's events of players dead (port/forge/src/forge_events.c:
	the host's) */
	forge_events_note(FORGE_EVENT_NOTE_DEATH, game_engine_has_teams() ? dead_player->team_index : NONE);
	/* port: the multiplayer medals of this machine's players, with the
	killing blow's style (port/linux/game/campaign_score.c) */
	campaign_score_player_killed(killing_player_index, killing_object_index, dead_player_index, friendly_fire);
	if (game_engine->player_killed_player)
	{
		game_engine->player_killed_player(
			killing_player_index,
			killing_object_index,
			dead_player_index,
			friendly_fire);
	}
	/* port: OpenCE's gametypes' (Hardcore's restore of the killer) */
	game_modes_player_killed(killing_player_index, dead_player_index, friendly_fire);
	if (!team_change) ae_h2_match_player_killed(killing_player_index, dead_player_index, friendly_fire); /* AE hook */

	same_player = killing_player_index == dead_player_index;
	if (killing_player_index != NONE && dead_player_index != NONE)
		valid_players = TRUE;
	else
		valid_players = FALSE;
	player_kill = !friendly_fire && valid_players && !same_player;

	/* port: who killed whom, for the follow camera (port/linux/game/
	follow_camera.c), which follows the killer in a game without teams */
	follow_camera_player_killed(killing_player_index, dead_player_index);

	dead_player->respawn_timer =
		dead_player->respawn_penalty + global_variant.universal_variant.respawn_time;
	if (team_change)
		dead_player->respawn_timer = global_variant.universal_variant.respawn_time;
	else if (global_variant.universal_variant.respawn_time_growth > 0)
	{
		dead_player->respawn_penalty += global_variant.universal_variant.respawn_time_growth;
		dead_player->respawn_penalty =
			MIN(
				dead_player->respawn_penalty,
				global_variant.universal_variant.respawn_time_growth * 5);
		if (player_kill && killing_player_index != NONE)
		{
			struct player_datum *killing_player =
				player_get(killing_player_index);
			killing_player->respawn_penalty -= global_variant.universal_variant.respawn_time_growth;
			killing_player->respawn_penalty =
				MAX(killing_player->respawn_penalty, 0);
		}
	}
	if (ae_bomb_snd_on() && !team_change) dead_player->respawn_timer = AE_BOMB_SND_NO_RESPAWN_TICKS; /* AE hook */

	if (!player_kill && !switch_death && !team_change)
		dead_player->respawn_timer += global_variant.universal_variant.suicide_penalty;

	/* port: a team change waiting for the death (team_change.c): the player
	respawns on the new team (the clients take it from the unit, as below) */
	if (!network_game_distributed_client())
		team_change_player_died(dead_player_index);
	/* port: a dedicated server's !switch moves the dead here, as the auto
	team balance below does, once their unit has dropped what it carried
	(server_team_switch.c) */
	server_team_switch_player_dead(dead_player_index);

	/* port: the gametype's auto team balance (game_variant_options): the host
	moves the dead to the other team when his is two or more bigger (his
	next unit is the other team's, which the clients take it from:
	network_player_attach_unit) */
	/* port: (not Infection's teams, which are its roles: infection.c) */
	if (global_variant.universal_variant.teams && !firefight_active() && game_variant_options_get()->auto_team_balance && !team_change &&
		!infection_enabled() &&
		!network_game_distributed_client() && VALID_INDEX(dead_player->team_index, 2) && !dead_player->quit_out_of_game &&
		ae_party_teams_death_may_move(dead_player_index)) /* AE hook */
	{
		struct data_iterator iterator;
		struct player_datum *player;
		short count[2] = { 0, 0 };

		data_iterator_new(&iterator, player_data);
		while ((player = (struct player_datum *)data_iterator_next(&iterator)) != NULL)
		{
			if (!player->quit_out_of_game && VALID_INDEX(player->team_index, 2))
				count[player->team_index]++;
		}
		if (count[dead_player->team_index] >= count[1 - dead_player->team_index] + 2)
		{
			struct network_game_server *server = global_network_game_server_get();
			struct network_game *game = server ? network_game_server_get_game(server) : NULL;
			long list_index = dead_player->network_player_data.player_list_index;

			dead_player->team_index = 1 - dead_player->team_index;
			dead_player->network_player_data.team_index = (char)dead_player->team_index;
			/* (and the host's game record, which late joins count and the
			lobby shows) */
			if (game && VALID_INDEX(list_index, HALO_PORT_MAXIMUM_NETWORK_PLAYERS))
				game->players[list_index].team_index = (char)dead_player->team_index;
		}
	}

	/* port: Infection's respawn time (infection.c), the betrayal penalty's
	after it */
	if (infection_enabled())
		dead_player->respawn_timer = game_variant_options_get()->infection_respawn_time * TICKS_PER_SECOND;

	/* port: the gametype's friendly fire penalty: the team killer's next
	respawn later (the dead's own, if he has one waiting) */
	{
		long dead_absolute = DATUM_INDEX_TO_ABSOLUTE_INDEX(dead_player_index);

		if (dead_absolute < HALO_PORT_MAXIMUM_NETWORK_PLAYERS)
		{
			dead_player->respawn_timer += game_engine_betrayal_penalty[dead_absolute];
			game_engine_betrayal_penalty[dead_absolute] = 0;
		}
		if (friendly_fire && valid_players && !same_player && global_variant.universal_variant.teams &&
			DATUM_INDEX_TO_ABSOLUTE_INDEX(killing_player_index) < HALO_PORT_MAXIMUM_NETWORK_PLAYERS)
		{
			game_engine_betrayal_penalty[DATUM_INDEX_TO_ABSOLUTE_INDEX(killing_player_index)] =
				(short)(game_variant_options_get()->friendly_fire_penalty * TICKS_PER_SECOND);
		}
	}

	/* port: (Infection's respawn time may be shorter) */
	if (!infection_enabled())
		dead_player->respawn_timer = MAX(dead_player->respawn_timer, 90);
	/* port: firefight */
	if (firefight_active())
		dead_player->respawn_timer = firefight_compute_respawn_timer(dead_player_index);
	dead_player = player_get(dead_player_index);
	if (!team_change) dead_player->respawn_timer = ae_h2_match_respawn_timer(dead_player_index, dead_player->respawn_timer); /* AE hook */

	/* (a team change's death says nothing: team_change.c tells the player) */
	if (!team_change && !dead_player->quit_out_of_game)
	{
		if (killing_player_index == NONE)
		{
			/* port: a grenade can outlive the object that threw it */
			if (killing_object_index == NONE || !object_try_and_get(killing_object_index))
				message = _game_engine_message_killed_by_unknown;
			else
			{
				struct object_datum *object = object_get(killing_object_index);

				unit_try_and_get(killing_object_index);
				switch (object->object.type)
				{
				case _object_type_biped:
					message = _game_engine_message_killed_by_biped;
					break;
				case _object_type_vehicle:
					message = _game_engine_message_killed_by_vehicle;
					break;
				default:
					message = _game_engine_message_killed_by_unknown;
					break;
				}
			}
		}
		else if (killing_player_index == dead_player_index)
			message = _game_engine_message_killed_by_self;
		else
			message =
				_game_engine_message_killed_by_player + (friendly_fire != FALSE);

		game_show_score_extended(
			dead_player_index,
			message,
			killing_player_index);
		/* port: and to the players who took no part in it */
		game_engine_kill_feed_show(killing_player_index, dead_player_index, message);
	}
	/* port: keep the HUD quit message when chat did not show the departure (Arena Evolved: none for a team change) */
	else if (!team_change && !network_chat_shows_player_leave(dead_player)) /* AE hook */
	{
		struct data_iterator iterator;

		data_iterator_new(&iterator, player_data);
		while (data_iterator_next(&iterator))
		{
			multiplayer_message(
				iterator.datum_index,
				_game_engine_message_quit,
				dead_player_index);
		}
	}

	if (message == _game_engine_message_killed_by_friendly_fire)
	{
		if (killing_player_index != NONE)
		{
			multiplayer_message(
				killing_player_index,
				_game_engine_message_killed_friendly,
				dead_player_index);
		}
		else
		{
			struct data_iterator iterator;

			data_iterator_new(&iterator, player_data);
			while (data_iterator_next(&iterator))
			{
				multiplayer_message(
					iterator.datum_index,
					_game_engine_message_killed_friendly,
					dead_player_index);
			}
		}
	}
	else if (message == _game_engine_message_killed_by_player)
	{
		struct player_datum *killing_player =
			player_get(killing_player_index);

		if (killing_player->statistics.multiple_kills >= 4)
		{
			message = _game_engine_message_multi_kill;
		}
		else if (killing_player->statistics.multiple_kills == 3)
			message = _game_engine_message_triple_kill;
		else if (killing_player->statistics.multiple_kills == 2)
			message = _game_engine_message_double_kill;
		else if (killing_player->statistics.kills_in_a_row == 5)
			message = _game_engine_message_five_kills_in_row;
		/* port: none in a row is no spree. A network client's copy of the
		killer's statistics can have this kill credited to no one, or to
		someone else, before the host's statistics come (the Xbox's credited
		the killer here, so never had none): Running Riot was announced */
		else if (killing_player->statistics.kills_in_a_row <= 0)
			message = _game_engine_message_killed_enemy;
		else
		{
			message = (killing_player->statistics.kills_in_a_row % 5)
				? _game_engine_message_killed_enemy
				: _game_engine_message_ten_kills_in_a_row;
		}
		/* port: the host tells everyone's chat a multi-kill or kills in a
		row, as the announcer names them (network_distributed.c) */
		if (message == _game_engine_message_double_kill || message == _game_engine_message_triple_kill ||
			message == _game_engine_message_multi_kill)
		{
			distributed_announce_multiple_kills(killing_player_index,
				killing_player->statistics.multiple_kills);
		}
		else if (message == _game_engine_message_five_kills_in_row ||
			message == _game_engine_message_ten_kills_in_a_row)
		{
			distributed_announce_kills_in_a_row(killing_player_index,
				killing_player->statistics.kills_in_a_row);
		}
		/* port: with the kill feed, whom the killer killed, which the
		multi-kill's or the spree's line would be shown in place of */
		if (message != _game_engine_message_killed_enemy && game_engine_kill_feed_enabled())
		{
			game_show_score_extended(
				killing_player_index,
				_game_engine_message_killed_enemy,
				dead_player_index);
		}

		game_show_score_extended(
			killing_player_index,
			message,
			dead_player_index);
		ae_wheelman_message(killing_player_index, dead_player_index); /* AE hook */
	}

	return;
}

void game_engine_update_non_deterministic(
	real delta_seconds)
{
	/* port: the callouts' clip stops while the game is paused or gone
	(callouts.c) */
	callouts_update_non_deterministic();
	ae_strip_engine_debug_log(); /* AE hook */

	if (game_engine)
	{
		switch (game_engine_globals.postgame_state)
		{
		case game_engine_mode_postgame_rasterize_delay:
			rumble_clear_all_now();
			game_engine_globals.postgame_timer -= delta_seconds;
			if (game_engine_globals.postgame_timer <= 0.0f)
				game_engine_globals.postgame_state = game_engine_mode_postgame_rasterize;
			break;

		case game_engine_mode_postgame_rasterize:
			rumble_clear_all_now();
			game_engine_globals.postgame_progress += delta_seconds;
			if (game_engine_globals.postgame_progress > 1.0f)
				game_engine_globals.postgame_progress = 1.0f;

			if (ae_postgame_buttons()) /* AE hook */
				break;
			/* port: or the touchscreen's buttons for A and B
			(port/linux/game/touch_postgame.c) */
			/* port: each press anew: A goes through the screens (the XP
			screen's first finishes its count), then to the lobby */
			{
				boolean a_down = test_any_gamepad_button(0) || test_any_gamepad_button(12) ||
					touch_postgame_pressed(_gamepad_analog_button_a);
				boolean b_down = test_any_gamepad_button(1) || test_any_gamepad_button(13) ||
					touch_postgame_pressed(_gamepad_analog_button_b);

				if (a_down && !game_engine_postgame_button_held)
				{
					if (game_engine_postgame_xp_next())
					{
						game_engine_postgame_page = _game_engine_postgame_page_xp;
						firefight_hud_xp_screen_begin();
					}
					else if (game_engine_postgame_page != _game_engine_postgame_page_xp ||
						!firefight_hud_xp_screen_finish())
					{
						if (global_network_game_server_get())
						network_game_server_reset_to_pregame(
							global_network_game_server_get());
					}
				}
				else if (b_down && !game_engine_postgame_button_held)
				{
					network_game_abort();
				}
				game_engine_postgame_button_held = a_down || b_down;
			}
			break;
		}
	}

	return;
}

boolean game_engine_display_team_indicators(
	void)
{
	boolean display = FALSE;

	if (game_engine)
		display = TEST_FLAG(global_variant.universal_variant.flags, _game_variant_allow_friendly_navpoints_bit) && global_variant.universal_variant.teams;

	return display;
}

boolean game_engine_can_score(
	void)
{
	boolean can_score = TRUE;

	if (game_engine)
		can_score = game_engine_globals.postgame_state==game_engine_mode_active;

	return can_score;
}

boolean game_engine_infinite_grenades(
	long player_index)
{
	boolean infinite_grenades = FALSE;

	if (game_engine_running() && player_index!=NONE)
		infinite_grenades = game_engine_infinite_grenades_internal();

	return infinite_grenades;
}

/* port: the gametype's NO FALLING DAMAGE (_game_variant_no_falling_damage_bit),
for players */
boolean game_engine_no_falling_damage(
	long player_index)
{
	return game_engine_running() && player_index!=NONE &&
		TEST_FLAG(global_variant.universal_variant.flags, _game_variant_no_falling_damage_bit);
}

/* port: the gametype's TIMERS' strip (TRAINING has it too, but on Halo 1:
NHE's maps, whose TRAINING mode shows its own timers: NHE's TS TRAINING) */
boolean game_engine_item_timers(
	void)
{
	return game_engine_running() &&
		(TEST_FLAG(global_variant.universal_variant.flags, _game_variant_item_timers_bit) ||
		(TEST_FLAG(global_variant.universal_variant.flags, _game_variant_training_bit) && !hs_scenario_is_nhe()));
}

/* port: item_timers.c's spawns followed: any TIMERS level (LINE OF SIGHT
too, which has no strip) or TRAINING */
boolean game_engine_item_timers_active(
	void)
{
	return game_engine_running() &&
		(game_variant_timers_level(global_variant.universal_variant.flags) != _timers_off ||
		TEST_FLAG(global_variant.universal_variant.flags, _game_variant_training_bit));
}

/* port: the gametype's TRAINING */
boolean game_engine_training(
	void)
{
	return game_engine_running() &&
		TEST_FLAG(global_variant.universal_variant.flags, _game_variant_training_bit);
}

/* port: a gametype's TIMERS level from its flags (bits 17 and 26) */
short game_variant_timers_level(
	unsigned long flags)
{
	boolean hud = TEST_FLAG(flags, _game_variant_item_timers_bit);
	boolean waypoints = TEST_FLAG(flags, _game_variant_item_waypoints_bit);

	if (hud)
		return waypoints ? _timers_hud_waypoints : _timers_hud;
	return waypoints ? _timers_line_of_sight : _timers_off;
}

/* port: a gametype's DROP SECONDARY from its flags (bits 29-30; 3 is
EXCEPT POWER, as the editor shows it) */
short game_variant_drop_secondary(
	unsigned long flags)
{
	unsigned long value = (flags & GAME_VARIANT_DROP_SECONDARY_MASK) >> _game_variant_drop_secondary_first_bit;

	return value >= _drop_secondary_always_except_power ? _drop_secondary_always_except_power : (short)value;
}

/* port: a gametype's NHE MODE from its byte (past TRAINING: BY VEHICLES) */
short game_variant_nhe_mode(
	byte nhe_mode)
{
	return nhe_mode < NUMBER_OF_NHE_MODES ? (short)nhe_mode : _nhe_mode_by_vehicles;
}

char const *game_variant_timers_name(
	unsigned long flags)
{
	static char const *const levels[] = { "off", "hud", "hud + waypoints", "line of sight" };
	typedef char verify_timers_level_names[NUMBEROF(levels) == NUMBER_OF_TIMERS_LEVELS ? 1 : -1];

	return levels[game_variant_timers_level(flags)];
}

char const *game_variant_drop_secondary_name(
	unsigned long flags)
{
	static char const *const values[] = { "ce", "always", "except power" };
	typedef char verify_drop_secondary_names[NUMBEROF(values) == NUMBER_OF_DROP_SECONDARY_VALUES ? 1 : -1];

	return values[game_variant_drop_secondary(flags)];
}

char const *game_variant_nhe_mode_name(
	byte nhe_mode)
{
	static char const *const modes[] =
	{
		"by vehicles", "vanilla", "timer only", "nhe & timer", "nhe & powerups", "training"
	};
	typedef char verify_nhe_mode_names[NUMBEROF(modes) == NUMBER_OF_NHE_MODES ? 1 : -1];

	return modes[game_variant_nhe_mode(nhe_mode)];
}

/* port: the running game's TIMERS level (OFF with no game) */
short game_engine_timers_level(
	void)
{
	return game_engine_running() ? game_variant_timers_level(global_variant.universal_variant.flags) : _timers_off;
}

/* port: the host's SPAWN HEAT allowed (bit 25 inverted: clear is ON) */
boolean game_engine_spawn_heat_allowed(
	void)
{
	return game_engine_running() &&
		!TEST_FLAG(global_variant.universal_variant.flags, _game_variant_no_spawn_heat_bit);
}

/* port: the objective's indicator only in line of sight */
boolean game_engine_objective_in_sight(
	void)
{
	return game_engine_running() && global_variant.universal_variant.goal_radar == _radar_nav_point &&
		TEST_FLAG(global_variant.universal_variant.flags, _game_variant_objective_in_sight_bit);
}

/* port: NHE EXTRAS */
boolean game_engine_nhe_extras(
	void)
{
	return game_engine_running() &&
		TEST_FLAG(global_variant.universal_variant.flags, _game_variant_nhe_extras_bit);
}

/* port: the running game's DROP SECONDARY (CE with no game) */
short game_engine_drop_secondary(
	void)
{
	return game_engine_running() ? game_variant_drop_secondary(global_variant.universal_variant.flags) :
		_drop_secondary_ce;
}

/* port: the running game's NHE MODE (BY VEHICLES with no game) */
short game_engine_nhe_mode(
	void)
{
	return game_engine_running() ? game_variant_nhe_mode(global_variant.universal_variant.nhe_mode) :
		_nhe_mode_by_vehicles;
}

/* port: a gametype's WEAPON PACKS from its byte: the mask of their slots (ae_weapon_slots.h: bit 0 the battle
rifle's slot 1, as the byte's 1 always was; past the reserved range, none) */
short game_variant_weapon_pack(
	byte weapon_pack)
{
	return (short)ae_weapon_slots_mask(weapon_pack);
}

/* port (AE 0.7.5): a gametype's whole pack mask: its variant's byte (slots 1-8) and its PC options' second byte
(slots 9-16) */
unsigned int game_variant_weapon_pack_mask(
	struct game_variant const *variant,
	struct game_variant_options const *options)
{
	if (!variant)
		return 0;
	return ae_weapon_slots_mask_wide(variant->universal_variant.weapon_pack, options ? options->weapon_pack_high : 0);
}

/* port (AE 0.7.5): the pack slot a variant's loadout slot starts with: its options' START byte where set, else the
variant's rank fields (game_variant_pack_loadout_weapon_slot), or 0 */
short game_variant_pack_start_slot(
	struct game_variant const *variant,
	struct game_variant_options const *options,
	short slot)
{
	struct universal_variant const *universal;

	if (!variant || slot < 0 || slot >= NUMBER_OF_PACK_LOADOUT_SLOTS)
		return 0;
	universal = &variant->universal_variant;
	return ae_weapon_slots_start(game_variant_weapon_pack_mask(variant, options),
		ae_weapon_slots_rank(universal->pack_loadout, universal->flags, universal->ball_melee, (unsigned int)slot),
		options ? options->pack_start[slot] : 0);
}

/* port: weapon pack: TRUE when the pack_loadout byte (and the flags' later bits) take the loadout slot's weapon
from a pack: its rank among the packs named, 1 to 5 (ae_weapon_slots.h) */
boolean game_variant_pack_loadout_slot(
	byte pack_loadout,
	unsigned long flags,
	byte extra,
	short slot)
{
	return slot >= 0 && slot < NUMBER_OF_PACK_LOADOUT_SLOTS &&
		ae_weapon_slots_rank(pack_loadout, flags, extra, (unsigned int)slot) != 0;
}

/* port: weapon pack: the pack slot (ae_weapon_slots.h) a variant's loadout slot takes its weapon from, or 0 */
short game_variant_pack_loadout_weapon_slot(
	byte weapon_pack,
	byte pack_loadout,
	unsigned long flags,
	byte extra,
	short slot)
{
	return slot >= 0 && slot < NUMBER_OF_PACK_LOADOUT_SLOTS ? ae_weapon_slots_loadout(ae_weapon_slots_mask(weapon_pack),
		ae_weapon_slots_rank(pack_loadout, flags, extra, (unsigned int)slot)) : 0;
}

/* port: weapon pack: BATTLE RIFLE ON MAP from its byte */
boolean game_variant_pack_map_spawns(
	byte pack_loadout)
{
	return (pack_loadout & PACK_MAP_SPAWNS_BIT) != 0;
}

/* port: weapon pack: its name for the rules log ("battle rifle (slot 1)" for the BR alone, as before the mask;
"battle_rifle + smg (slots 1, 2)" for several) */
char const *game_variant_weapon_pack_name(
	byte weapon_pack)
{
	return game_variant_weapon_pack_mask_name((unsigned int)game_variant_weapon_pack(weapon_pack));
}

/* port (AE 0.7.5): the same for a whole mask (slots 1-16) */
char const *game_variant_weapon_pack_mask_name(
	unsigned int mask)
{
	static char name[320];
	char names[220] = "", slots[64] = "";
	short slot;

	if (!mask)
		return "none";
	if (mask == AE_WEAPON_SLOT_BIT(AE_WEAPON_SLOT_BATTLE_RIFLE))
		return "battle rifle (slot 1)";
	for (slot = 1; slot <= AE_WEAPON_SLOT_COUNT; slot++)
	{
		if (!(mask & AE_WEAPON_SLOT_BIT(slot)))
			continue;
		snprintf(names + strlen(names), sizeof(names) - strlen(names), "%s%s", names[0] ? " + " : "",
			ae_weapon_slots_name(slot));
		snprintf(slots + strlen(slots), sizeof(slots) - strlen(slots), "%s%d", slots[0] ? ", " : "", (int)slot);
	}
	snprintf(name, sizeof(name), "%s (slot%s %s)", names, strchr(slots, ',') ? "s" : "", slots);
	return name;
}

/* port: weapon pack: the running game's (none with no game) */
short game_engine_weapon_pack(
	void)
{
	return game_engine_running() ? game_variant_weapon_pack(global_variant.universal_variant.weapon_pack) :
		_weapon_pack_none;
}

/* port (AE 0.7.5): the running game's whole mask, slots 1-16 (0 with no game) */
unsigned int game_engine_weapon_pack_mask(
	void)
{
	return game_engine_running() ? game_variant_weapon_pack_mask(&global_variant, game_variant_options_get()) : 0;
}

/* port: the running game's custom loadout takes slot's weapon from a weapon
pack (with its weapon pack not none) */
boolean game_engine_pack_loadout_slot(
	short slot)
{
	return game_engine_pack_loadout_weapon_slot(slot) != 0;
}

/* port: the pack slot the running game's loadout slot takes its weapon from, or 0 (0.7.5: its START byte too) */
short game_engine_pack_loadout_weapon_slot(
	short slot)
{
	if (ae_weapon_selection_running_start(slot)) /* AE hook */
		return (short)ae_weapon_selection_running_start(slot); /* AE hook */
	return game_engine_running() ? game_variant_pack_start_slot(&global_variant, game_variant_options_get(), slot) : 0;
}

/* port: the running game's weapon pack's BATTLE RIFLE ON MAP (with its weapon
pack not none) */
boolean game_engine_pack_map_spawns(
	void)
{
	return game_engine_weapon_pack_mask() != 0 && game_variant_pack_map_spawns(global_variant.universal_variant.pack_loadout);
}

/* port: the gametype's NO SPREAD level (enum no_spread_level): NHE, the
pistol's and the sniper rifle's shots as Halo 1: NHE's maps have them;
FULL, both always exact (weapons.c weapon_trigger_error_angle_bounds) */
short game_engine_no_spread(
	void)
{
	if (!game_engine_running())
		return _no_spread_off;
	return game_variant_no_spread_level(global_variant.universal_variant.flags);
}

/* port: a gametype's NO SPREAD level from its flags: the FULL bit decides,
else the NHE bit (game_engine.h) */
short game_variant_no_spread_level(
	unsigned long flags)
{
	if (TEST_FLAG(flags, _game_variant_no_spread_full_bit))
		return _no_spread_full;
	return TEST_FLAG(flags, _game_variant_no_spread_bit) ? _no_spread_nhe : _no_spread_off;
}

/* port: the names the logs give a gametype's NO SPREAD level and HEALTH
(game_engine_log_rules, arena_gametypes.c's seed log) */
char const *game_variant_no_spread_name(
	unsigned long flags)
{
	static char const *const no_spread_levels[] = { "off", "first shot", "full" };

	return no_spread_levels[game_variant_no_spread_level(flags)];
}

char const *game_variant_health_style_name(
	unsigned long flags)
{
	static char const *const health_styles[] = { "classic", "reach", "halo 3", "halo 2" };

	return health_styles[(flags & GAME_VARIANT_HEALTH_STYLE_MASK) >> _game_variant_health_style_first_bit];
}

/* port: the gametype's PRACTICE MODE (_game_variant_practice_bit): every
weapon and powerup respawns every 30 seconds (game_engine_item_respawn_period) */
boolean game_engine_practice(
	void)
{
	return game_engine_running() &&
		TEST_FLAG(global_variant.universal_variant.flags, _game_variant_practice_bit);
}

/* port: the gametype's PRE-GAME COUNTDOWN (_game_variant_pregame_countdown_bit):
the game's first PREGAME_COUNTDOWN_TICKS of game time a 3, 2, 1 on a black
view, its players able to turn but not to move, jump, fire or throw (as Halo
1: NHE's maps' countdown, which is their scripts': not on their maps, which
count down themselves) */
boolean game_engine_pregame_countdown(
	void)
{
	return game_engine_running() &&
		TEST_FLAG(global_variant.universal_variant.flags, _game_variant_pregame_countdown_bit) &&
		!hs_scenario_is_nhe();
}

/* the countdown's ticks left at this tick, 0 when there is none: game time,
which every machine has as the host's (a machine joining later than the
countdown has none) */
long game_engine_pregame_countdown_ticks_left(
	void)
{
	long now;

	if (game_engine_globals.postgame_state == game_engine_mode_active && ae_round_countdown_ticks_left() > 0) return ae_round_countdown_ticks_left(); /* AE hook */
	if (!game_engine_pregame_countdown() ||
		game_engine_globals.postgame_state != game_engine_mode_active)
	{
		return 0;
	}
	if (ae_bomb_round_countdown_ticks_left() > 0) return ae_bomb_round_countdown_ticks_left(); /* AE hook */
	now = game_time_get();
	return now >= 0 && now < PREGAME_COUNTDOWN_TICKS ? PREGAME_COUNTDOWN_TICKS - now : 0;
}

/* whether a tick of this game is one of the countdown's: the host refuses a
client's predicted moves and hit reports made at one (network_distributed.c,
network_damage.c), as a client that does not play the countdown (OpenCE's,
ChupathingyCE's, any not of this port) sends them; the host's own copy of its
player stands, its input let go of (players_update_before_game) */
boolean game_engine_pregame_countdown_covers(
	long time)
{
	if (ae_bomb_round_countdown_covers(time)) return TRUE; /* AE hook */
	if (ae_round_countdown_covers(time)) return TRUE; /* AE hook */
	return game_engine_pregame_countdown() && time < PREGAME_COUNTDOWN_TICKS;
}

/* port: MATCH CLOCK (display.match_clock: "off", "down", "up" or "both"), this
machine's own display choice, not the gametype's */
short game_engine_match_clock_setting(
	void)
{
	static unsigned long read_at = (unsigned long)-1;
	static short setting = _match_clock_down;

	/* (read again when Settings changes it) */
	if (read_at != ae_config_player_changes()) /* AE hook */
	{
		char const *value = config_string("display.match_clock");

		read_at = ae_config_player_changes(); /* AE hook */
		if (value && !csstrcmp(value, "off"))
			setting = _match_clock_off;
		else if (value && !csstrcmp(value, "up"))
			setting = _match_clock_up;
		else if (value && !csstrcmp(value, "both"))
			setting = _match_clock_both;
		else
			setting = _match_clock_down;
	}

	/* port: NHE EXTRAS: the clock counts up, as on Halo 1: NHE (COUNT DOWN
	and BOTH read as COUNT UP; OFF stays off) */
	if (setting != _match_clock_off && game_engine_nhe_extras())
		return _match_clock_up;
	return setting;
}

/* the match clock's text (M:SS) in a multiplayer game, FALSE for none: MATCH
CLOCK off, the game over, or PRE-GAME COUNTDOWN counting. COUNT DOWN is the
time left of the gametype's time limit (rounded up, so 0:00 only as it
ends), or with no time limit the game time; COUNT UP is the game time; BOTH
is COUNT DOWN's (the time played over it: game_engine_match_clock_elapsed).
Game time only, which every machine has as the host's */
boolean game_engine_match_clock(
	wchar_t *string,
	long count)
{
	short setting = game_engine_match_clock_setting();
	long time_limit;

	if (!game_engine_running() || setting == _match_clock_off ||
		game_engine_globals.postgame_state != game_engine_mode_active ||
		game_engine_pregame_countdown_ticks_left() > 0 || count <= 0)
	{
		return FALSE;
	}
	time_limit = game_variant_options_get()->time_limit;
	if ((setting == _match_clock_down || setting == _match_clock_both) && time_limit > 0)
		game_engine_format_clock(time_limit * 60L * TICKS_PER_SECOND - game_time_get() + ae_dev_cmd_time_extra(), TRUE, string, count); /* AE hook */
	else
		game_engine_format_clock(game_time_get(), FALSE, string, count);

	return TRUE;
}

boolean game_engine_match_clock_counts_down(
	void)
{
	short setting = game_engine_match_clock_setting();

	return (setting == _match_clock_down || setting == _match_clock_both) && game_variant_options_get()->time_limit > 0;
}

boolean game_engine_match_clock_elapsed(
	wchar_t *string,
	long count)
{
	if (game_engine_match_clock_setting() != _match_clock_both || game_variant_options_get()->time_limit <= 0 ||
		!game_engine_match_clock(string, count))
	{
		return FALSE;
	}
	game_engine_format_clock(game_time_get(), FALSE, string, count);

	return TRUE;
}

/* M:SS (the engine's time string leaves the minute blank under one); a
countdown rounds up, so 0:00 only as it ends, a time played rounds down */
void game_engine_format_clock(
	long ticks,
	boolean round_up,
	wchar_t *string,
	long count)
{
	long seconds = (MAX(ticks, 0) + (round_up ? TICKS_PER_SECOND - 1 : 0)) / TICKS_PER_SECOND;

	if (count <= 0)
		return;
	usnprintf(string, count, L"%d:%02d", (int)(seconds / 60), (int)(seconds % 60));
	string[count - 1] = 0;
}

/* port: the gametype's HEALTH (enum health_style), CLASSIC with no game */
short game_engine_health_style(
	void)
{
	if (!game_engine_running())
		return _health_style_classic;
	return (short)((global_variant.universal_variant.flags & GAME_VARIANT_HEALTH_STYLE_MASK) >>
		_game_variant_health_style_first_bit);
}

boolean game_engine_has_shield(
	long player_index)
{
	boolean has_shield = TRUE;

	if (game_engine && player_index!=NONE)
		has_shield = !TEST_FLAG(global_variant.universal_variant.flags, _game_variant_no_shields_bit);
#ifdef HALO_GAME_BROWSER
	/* port: a Bomb game type's player traits (its carrier's overshield) */
	if (game_engine && player_index != NONE && game_engine_traits_shields(player_index) != NONE)
		has_shield = (boolean)game_engine_traits_shields(player_index);
#endif

	return has_shield;
}

/* port: the local player whose motion sensor is drawn (motion_sensor.c),
for the gametype's FRIENDS radar (game_variant_options) */
static short game_engine_motion_sensor_local_player = NONE;

void game_engine_motion_sensor_viewer(
	short local_player_index)
{
	game_engine_motion_sensor_local_player = local_player_index;
}

boolean game_engine_draw_object_in_motion_sensor(
	long unit_index)
{
	boolean draw_object = TRUE;

	if (game_engine)
		draw_object = TEST_FLAG(global_variant.universal_variant.flags, _game_variant_draw_object_in_motion_sensor_bit);
	/* port: friends only: the viewer's team's */
	if (draw_object && game_engine && global_variant.universal_variant.teams &&
		game_variant_options_get()->radar_players == _radar_players_friends &&
		game_engine_motion_sensor_local_player != NONE)
	{
		long player_index = local_player_get_player_index(game_engine_motion_sensor_local_player);
		struct player_datum *viewer = player_index != NONE ? player_try_and_get(player_index) : NULL;

		draw_object = viewer && object_get(unit_index)->object.owner_team_index == viewer->team_index;
	}
	draw_object = ae_radar_draw_object(draw_object, unit_index, game_engine_motion_sensor_local_player); /* AE hook */

	return draw_object;
}

boolean game_engine_hud_draw_motion_sensor(
	long player_index)
{
	boolean draw_motion_sensor = TRUE;

	/* port: skull: Fog, no motion sensor (port/linux/game/skulls.c) */
	if (skull_active(_skull_fog))
		return FALSE;
	if (game_engine)
	{
		boolean default_draw_motion_sensor;

		draw_motion_sensor =
			TEST_FLAG(global_variant.universal_variant.flags, _game_variant_draw_object_in_motion_sensor_bit);
		default_draw_motion_sensor = global_variant.universal_variant.goal_radar == _radar_motion_tracker;

		if (global_variant.game_engine_index == game_engine_slayer && !global_variant.game_engine_variant.slayer.kill_in_order)
			default_draw_motion_sensor = FALSE;

		draw_motion_sensor |= default_draw_motion_sensor;
		draw_motion_sensor |= ae_h2_traits_motion_sensor(player_index) != 0; /* AE hook */
		/* port: Hardcore has none (port/linux/game/game_modes.c) */
		if (game_modes_motion_sensor_hidden())
			draw_motion_sensor = FALSE;
	}

	return draw_motion_sensor;
}

boolean game_engine_player_has_stealth_weapon(
	long player_index)
{
	boolean has_stealth_weapon = FALSE;

	if (player_index != NONE)
	{
		struct player_datum *player = player_get(player_index);
		if (player->unit_index != NONE)
		{
			struct unit_datum *unit = unit_get(player->unit_index);
			long current_weapon_index = unit->unit.current_weapon_index;

			if (current_weapon_index != NONE)
			{
				long weapon_index =
					unit->unit.weapon_object_indices[current_weapon_index];
				if (weapon_index != NONE)
				{
					struct weapon_datum *weapon = weapon_get(weapon_index);
					if (weapon->definition_index != NONE)
					{
						struct weapon_definition *weapon_definition =
							weapon_definition_get(weapon->definition_index);
						has_stealth_weapon = TEST_FLAG(
							weapon_definition->weapon.flags,
							_weapon_does_not_depower_active_camo_bit);
					}
				}
			}
		}
	}

	return has_stealth_weapon;
}

void game_engine_weapon_fired(
	long player_index)
{
	if (game_engine && player_index != NONE)
	{
		struct player_datum *player = player_get(player_index);
		long unit_index = player->unit_index;

		if (unit_index != NONE)
		{
			struct unit_datum *unit = unit_get(unit_index);
			long weapon_index = unit_inventory_get_weapon(
				unit_index,
				unit_get(unit_index)->unit.current_weapon_index);
			real active_camouflage_decrease = 0.1f;

			if (game_engine_player_has_stealth_weapon(player_index))
			{
				active_camouflage_decrease = 0.0f;
			}
			else if (weapon_index != NONE)
			{
				struct weapon_datum *weapon = weapon_get(weapon_index);
				struct weapon_definition *weapon_definition =
					weapon_definition_get(weapon->definition_index);

				if (0.0f != weapon_definition->weapon.active_camo_ding)
					active_camouflage_decrease =
						weapon_definition->weapon.active_camo_ding;
			}

			if (unit->unit.active_camouflage >= 0.05f)
			{
				unit->unit.active_camouflage -= active_camouflage_decrease;
				unit->unit.cause_for_camo_regrowth = 1;
				unit->unit.active_camouflage =
					MAX(0.05f, unit->unit.active_camouflage);
			}
		}
	}

	return;
}

wchar_t *get_place_name(
	struct game_engine_place place)
{
	long lookup_index;
	long string_list_index;

	/* port: a session can have more places than the string list names */
	match_vassert(
		"c:\\halo\\SOURCE\\game\\game_engine.c",
		0x1316,
		place.place < MULTIPLAYER_MAXIMUM_PLAYERS,
		"place.place < maximum_places");

	if (TEST_FLAG(place.flags, _place_two_groups) && TEST_FLAG(place.flags, _place_tied))
		lookup_index = 35;
	else if (TEST_FLAG(place.flags, _place_two_groups) && place.place == 0)
		lookup_index = 33;
	else if (TEST_FLAG(place.flags, _place_two_groups) && place.place == 1)
		lookup_index = 34;
	else if (TEST_FLAG(place.flags, _place_all_tied))
		lookup_index = 32;
	/* port: places past the 16th are spelled out; a tie is marked like the
	string list's tied places */
	else if (place.place >= NUMBER_OF_PLACE_STRINGS)
		return place_ordinal_string(place.place, TEST_FLAG(place.flags, _place_tied));
	else
	{
		lookup_index = place.place;
		if (TEST_FLAG(place.flags, _place_tied))
			lookup_index += 16;
	}

	match_vassert(
		"c:\\halo\\SOURCE\\game\\game_engine.c",
		0x1331,
		lookup_index != NONE,
		"NONE != lookup_index");

	string_list_index = tag_loaded('ustr', "ui\\multiplayer_game_text");
	if (string_list_index != NONE)
		return unicode_string_list_get_string(
			string_list_index,
			lookup_index + 0x66);

	return L"";
}

long find_netgame_flags(
	real_point3d const *position,
	real radius,
	real height,
	short type,
	short team_index,
	long maximum_count,
	long *flag_indices)
{
	real radius_squared = radius * radius;
	long found_count = 0;
	/* port: a long counter, for a map's long count */
	long flag_index;
	struct scenario *scenario;

	scenario = global_scenario_get();

	for (flag_index = 0; flag_index < scenario->netgame_flags.count; flag_index++)
	{
		struct scenario_netgame_flag *flag = TAG_BLOCK_GET_ELEMENT(
			&scenario->netgame_flags,
			flag_index,
			struct scenario_netgame_flag);

		if (type != NONE && type != flag->type)
			continue;

		if (team_index != NONE && team_index != flag->team_index)
			continue;

		if (position)
		{
			if (radius >= 0.0f &&
				distance_squared3d(&flag->position, position) > radius_squared)
			{
				continue;
			}

			if (height > 0.0f &&
				fabs(flag->position.z - position->z) > height)
			{
				continue;
			}
		}

		if (found_count < maximum_count)
			flag_indices[found_count++] = flag_index;
	}

	return found_count;
}

long find_netgame_flag(
	real_point3d const *position,
	real radius,
	real height,
	short type,
	short team_index)
{
	long flag_index = NONE;

	find_netgame_flags(
		position,
		radius,
		height,
		type,
		team_index,
		1,
		&flag_index);

	return flag_index;
}

/* playlist data: in the Aug-15-2001 build the playlist functions were the only users of these two globals;
   this build no longer reads them. their definition point here, with the playlist code, is inferred (the
   Aug-2001 users and the later builds' layout), not attested */
void *global_autogenerate_list = NULL;
long global_autogenerate_count = 0;

void game_engine_playlist_next(
	long parameter0,
	long parameter1,
	long playlist_type)
{
	char *map_name;
	struct game_variant variant;

	csstrcpy(global_stage.map_name, "levels\\test\\carousel\\carousel");
	/* port: a dedicated server's rotation's next map, not carousel, which it
	may not have (port/linux/game/server_director.c) */
	if (halo_server_mode() && server_director_first_level())
	{
		csstrncpy(global_stage.map_name, server_director_first_level(), sizeof(global_stage.map_name) - 1);
		global_stage.map_name[sizeof(global_stage.map_name) - 1] = 0;
	}
	map_name = main_get_multiplayer_map_name();
	if (map_name && map_name[0])
	{
		csstrncpy(global_stage.map_name, map_name, sizeof(global_stage.map_name) - 1);
		global_stage.map_name[sizeof(global_stage.map_name) - 1] = 0;
	}
	ae_stage_map_check(global_stage.map_name, sizeof(global_stage.map_name)); /* AE hook */

	if (player_ui_game_variant_specified(&variant))
		csmemcpy(&global_stage.variant, &variant, sizeof(global_stage.variant));

	return;
}

/* port: whether any player is still in the game (not quit) */
static boolean game_engine_any_player_in_game(
	void)
{
	struct data_iterator iterator;
	struct player_datum *player;

	data_iterator_new(&iterator, player_data);
	while ((player = (struct player_datum *)data_iterator_next(&iterator)) != NULL)
	{
		if (!player->quit_out_of_game)
			return TRUE;
	}
	return FALSE;
}

/* port: whether a team game ends as soon as only one team's players are in
it, the Xbox game's rule: a dedicated server's server.one_team_ends_game (off
by default), a player's host's network.one_team_ends_game (on) */
static boolean game_engine_one_team_ends_game(
	void)
{
	return halo_server_mode() ?
		config_boolean("server.one_team_ends_game") :
		config_boolean("network.one_team_ends_game");
}

/* port: whether players of more than one team are in the game, living, dead
or out of lives (game_engine_one_team_ends_game) */
static boolean game_engine_multiple_teams_playing(
	void)
{
	struct data_iterator iterator;
	struct player_datum *player;
	long team_index = NONE;

	data_iterator_new(&iterator, player_data);
	while ((player = (struct player_datum *)data_iterator_next(&iterator)) != NULL)
	{
		if (player->quit_out_of_game)
			continue;
		if (team_index != NONE && player->team_index != team_index)
			return TRUE;
		team_index = player->team_index;
	}

	return FALSE;
}

/* (defined below) */
static boolean game_engine_player_is_odd_man_out(long player_index);

/* port: whether any player in the game can still play: living, or waiting
to respawn with lives left (multiple_teams_alive's test) */
static boolean game_engine_any_player_alive(
	void)
{
	struct data_iterator iterator;
	struct player_datum *player;

	data_iterator_new(&iterator, player_data);
	while ((player = (struct player_datum *)data_iterator_next(&iterator)) != NULL)
	{
		if (!player->quit_out_of_game &&
			(player->unit_index != NONE ||
				(!game_engine_player_is_odd_man_out(iterator.datum_index) &&
					!game_engine_player_is_out_of_lives(iterator.datum_index))))
		{
			return TRUE;
		}
	}

	return FALSE;
}

boolean game_engine_should_end_game(
	void)
{
	extern int g_forge_session_enabled; /* AE hook */
	boolean should_end_game = FALSE;

	if (g_forge_session_enabled) /* AE hook */
		return FALSE;

	/* port: firefight */
	if (firefight_active())
		return firefight_should_end_game();

	/* port: Infection's round ends by its own rules (infection.c) */
	if (infection_enabled())
		return FALSE;
	/* port: under PRACTICE MODE players leaving never end the game (one
	team, or one player, left): it runs until the host ends it or its time
	limit, which is also all that advances a dedicated server's playlist;
	but when no player at all is left it ends (a dedicated server does not
	sit in an empty practice game). Without the rule
	(game_engine_one_team_ends_game), a game only one team's players are in
	goes on: the others still loading as it started, or gone. One whose other
	team is out of lives still ends, and so does one where no player can play
	any more (the only team out of lives) */
	if (game_engine && !multiple_teams_alive() &&
		(!game_engine_practice() || !game_engine_any_player_in_game()) &&
		(game_engine_one_team_ends_game() || game_engine_multiple_teams_playing() ||
			!game_engine_any_player_alive()) &&
		!ae_team_wait_holds_end()) /* AE hook */
	{
		should_end_game = TRUE;
	}
	/* port: the gametype's time limit (game_variant_options) */
	if (game_engine && game_variant_options_get()->time_limit > 0 &&
		game_time_get() >= game_variant_options_get()->time_limit * 60L * TICKS_PER_SECOND + ae_dev_cmd_time_extra() &&
		!ae_h2_sudden_death_holds()) /* AE hook */
	{
		should_end_game = TRUE;
	}
	should_end_game = ae_h2_match_filter_end(should_end_game); /* AE hook */

	return should_end_game;
}

void game_engine_clear_goal_position(
	short goal_index)
{
	/* port: a goal of the table only */
	if (!VALID_INDEX(goal_index, NUMBEROF(global_goal)))
		return;
	csmemset(&global_goal[goal_index], 0, sizeof(struct netgame_goal));

	return;
}

/* port: a flag or ball deleted on a client of the distributed netcode, on
the host's word (port/linux/game/network_objects.c): the goals its game
type's objective_weapon_update set at it each tick, which nothing else
clears (ctf: its team's, and its carrier's goal; oddball: its team's) */
void game_engine_objective_weapon_deleted(
	long weapon_index)
{
	short team_index = weapon_get(weapon_index)->object.owner_team_index;

	if (!game_engine || team_index == NONE)
		return;
	if (global_variant.game_engine_index == game_engine_ctf)
	{
		game_engine_clear_goal_position(team_index);
		game_engine_clear_goal_position(team_index + 2);
	}
	else if (global_variant.game_engine_index == game_engine_oddball)
	{
		game_engine_clear_goal_position(team_index);
	}

	return;
}

long get_flag_definition_index(
	void)
{
	struct game_globals *game_globals;
	struct game_globals_multiplayer_information *multiplayer_information;

	global_scenario_get();
	game_globals = scenario_get_game_globals();
	if (!game_globals || game_globals->multiplayer_information.count <= 0)
		return NONE;
	multiplayer_information = TAG_BLOCK_GET_ELEMENT(
		&game_globals->multiplayer_information,
		0,
		struct game_globals_multiplayer_information);

	return multiplayer_information->flag.index;
}

long get_ball_definition_index(
	void)
{
	struct game_globals *game_globals;
	struct game_globals_multiplayer_information *multiplayer_information;

	global_scenario_get();
	game_globals = scenario_get_game_globals();
	if (!game_globals || game_globals->multiplayer_information.count <= 0)
		return NONE;
	multiplayer_information = TAG_BLOCK_GET_ELEMENT(
		&game_globals->multiplayer_information,
		0,
		struct game_globals_multiplayer_information);

	return multiplayer_information->ball.index;
}

void game_engine_override_map_name(
	char const *map_name)
{
	if (map_name && map_name[0])
		csstrncpy(global_stage.map_name, map_name, sizeof(global_stage.map_name)-1);

	return;
}

void game_engine_override_game_variant(
	struct game_variant const *variant)
{
	if (variant)
		csmemcpy(&global_stage.variant, variant, sizeof(global_stage.variant));

	return;
}

void game_engine_switch_to_postgame(
	void)
{
	if (game_engine_globals.postgame_state==game_engine_mode_active)
	{
		ae_test_capture("postgame", global_network_game_server_get() ? 9000 : 2000); /* AE hook */
		if (global_network_game_server_get())
		{
			game_engine_globals.postgame_state = game_engine_mode_postgame_delay;
			game_engine_globals.postgame_timer = 7.0f;
		}
		else
		{
			game_engine_globals.postgame_state = game_engine_mode_postgame_rasterize;
		}
		if (!firefight_active())
			firefight_stats_record_multiplayer_match_end(NULL);
	}

	return;
}

void game_engine_load_stage(
	char const *map_name)
{
	if (!map_name || csstrcmp(global_stage.map_name, map_name))
		main_set_multiplayer_map_name(global_stage.map_name);

	game_set_game_variant(&global_stage.variant);
	if (!network_game_is_active())
		main_reset_map();

	return;
}

#ifdef HALO_GAME_BROWSER
/* the lines of a carnage report: the players in the postgame's order, as
this machine's game has them (the host's own, or a client's copy of the
host's statistics and scores, network_distributed.c), each with what the
game's statistics recorder adds (port/linux/game/game_stats.c: medals,
weapons, sprees); the host also gives each player's machine's address, for
its tag (browser.c). Returns the count. */
long game_engine_report_lines(
	struct browser_report_player *players,
	long maximum)
{
	static struct statistic_buffer ranking[MULTIPLAYER_MAXIMUM_PLAYERS];
	static char extras[MULTIPLAYER_MAXIMUM_PLAYERS][BROWSER_REPORT_EXTRA_SIZE];
	struct network_game_server *server = global_network_game_server_get();
	long count = populate_statistic_buffer(ranking, _postgame_statistic_ranking, FALSE);
	long index;

	if (count > maximum)
		count = maximum;
	for (index = 0; index < count; index++)
	{
		struct player_datum *player = player_get(ranking[index].player_index);
		struct browser_report_player *line = &players[index];

		csmemset(line, 0, sizeof(*line));
		csmemcpy(line->name, player->name, sizeof(line->name));
		line->team = (short)player->team_index;
		line->place = (short)((ranking[index].place & 0x7FFFFFFF) + 1);
		line->score = game_engine->get_player_score
			? game_engine->get_player_score(ranking[index].player_index, FALSE)
			: 0;
		line->kills = player->statistics.kills[0];
		line->assists = player->statistics.assists[0];
		line->deaths = player->statistics.deaths;
		line->betrayals = player->statistics.friendly_fire_kills;
		line->suicides = player->statistics.suicides;
		/* (the game's own count is of the multikill under way, not of all
		of them: the recorder's, from every kill, where it has them) */
		line->multikills = player->statistics.multiple_kills;
		line->shots_fired = player->statistics.shots_fired;
		line->shots_hit = player->statistics.shots_hit;
		line->color = player->network_player_data.primary_color_index;
		line->minimal = !game_stats_line_full(ranking[index].player_index, server != NULL);
		if (server)
		{
			unsigned long network_game_server_machine_ipv4_address(struct network_game_server *server,
				short machine_index);

			line->address = network_game_server_machine_ipv4_address(server,
				player->network_player_data.machine_index);
		}
		/* (the game type's statistics: the union's member for this game) */
		switch (global_variant.game_engine_index)
		{
		case game_engine_ctf:
			line->flag_grabs = player->statistics.multiplayer_statistics.ctf_statistics.flag_grabs;
			line->flag_returns = player->statistics.multiplayer_statistics.ctf_statistics.flag_returns;
			line->flag_scores = player->statistics.multiplayer_statistics.ctf_statistics.flag_scores;
			break;
		case game_engine_oddball:
			line->ball_time = player->statistics.multiplayer_statistics.oddball_statistics.time_with_the_ball;
			line->ball_carrier_kills = player->statistics.multiplayer_statistics.oddball_statistics.ball_carrier_kills;
			break;
		case game_engine_king:
			line->hill_time = player->statistics.multiplayer_statistics.king_statistics.time_on_hill;
			break;
		case game_engine_race:
			line->laps = player->statistics.multiplayer_statistics.race_statistics.laps;
			break;
		}
		{
			short multikills = line->multikills;

			extras[index][0] = 0;
			if (!line->minimal)
				game_stats_player_extra(ranking[index].player_index, extras[index], BROWSER_REPORT_EXTRA_SIZE,
					&multikills);
			line->multikills = multikills;
			/* (a Bomb game's own members: docs/bomb.md, Reports) */
			{
				char bomb[192];
				size_t used = strlen(extras[index]);

				if (game_engine_bomb_report_player(ranking[index].player_index, bomb, sizeof(bomb)) &&
					used + strlen(bomb) + 3 < BROWSER_REPORT_EXTRA_SIZE)
				{
					snprintf(extras[index] + used, BROWSER_REPORT_EXTRA_SIZE - used, "%s%s", used ? ", " : "", bomb);
				}
			}
			line->extra = extras[index];
		}
	}
	return count;
}

/* the carnage report of a game this machine hosts, as it ends, for the game
list (port/linux/src/browser.c, which sends it if the game is listed). A
game that is quit or crashes never gets here, so it is never reported. */
static void game_engine_report_game(
	void)
{
	static struct browser_report_player players[MULTIPLAYER_MAXIMUM_PLAYERS];
	static char extra[BROWSER_REPORT_GAME_EXTRA_SIZE];
	long count = game_engine_report_lines(players, MULTIPLAYER_MAXIMUM_PLAYERS);
	boolean teams = global_variant.universal_variant.teams;

	/* (a game everyone left, the dedicated server's to end: no report) */
	if (count == 0)
		return;
	game_stats_game_extra(TRUE, extra, sizeof(extra));
	browser_report_game(
		teams,
		teams ? game_engine_get_team_score(0) : 0,
		teams ? game_engine_get_team_score(1) : 0,
		game_time_get() / TICKS_PER_SECOND,
		players,
		count,
		extra);
}
#endif

void game_engine_end_game(
	void)
{
	if (game_engine_globals.postgame_state==game_engine_mode_active)
	{
		if (ae_h2_match_end_game()) return; /* AE hook */
#ifdef HALO_GAME_BROWSER
		if (global_network_game_server_get())
			game_engine_report_game();
#endif
#ifdef HALO_XBOX_CONSOLE
		/* (the first online game that ends: the console's signed platform
		claim, port/xbox/src/xbox_claim_run.c) */
		if (game_connection() == _game_connection_network_client ||
			game_connection() == _game_connection_network_server)
		{
			extern void xbox_claim_game_ended(void);

			xbox_claim_game_ended();
		}
#endif
		ae_medals_game_end(); /* AE hook */
		game_engine_globals.postgame_state = game_engine_mode_postgame_delay;
		game_engine_globals.postgame_timer = 7.0f;
		game_engine_play_multiplayer_sound(_multiplayer_sound_game_over);
		ui_widgets_close_all();
		ae_test_capture("postgame", 9000); /* AE hook */
		if (!firefight_active())
			firefight_stats_record_multiplayer_match_end(NULL);
	}

	return;
}

void game_engine_player_damaged_player(
	long damaging_player_index,
	long dead_player_index,
	boolean damage_type)
{
	match_assert("c:\\halo\\SOURCE\\game\\game_engine.c", 0xA20, dead_player_index != NONE);

	/* (a client of the distributed netcode replaying the host's damage has
	the host's game type state, game_engine_read_network_state) */
	if (network_game_distributed_client())
		return;
	if (game_engine && game_engine->player_damaged_player)
		game_engine->player_damaged_player(damaging_player_index, dead_player_index, damage_type);

	return;
}

static boolean game_engine_player_is_odd_man_out(
	long player_index)
{
	struct player_datum *player = player_get(player_index);
	boolean result = FALSE;

	if (global_variant.universal_variant.odd_man_out && player->unit_index==NONE)
	{
		struct data_iterator iterator;
		struct player_datum *other_player;

		result = TRUE;
		data_iterator_new(&iterator, player_data);
		other_player = (struct player_datum *)data_iterator_next(&iterator);
		while (other_player)
		{
			if (other_player->unit_index==NONE &&
				other_player!=player &&
				(other_player->death_time>player->death_time ||
					(other_player->death_time==player->death_time &&
						DATUM_INDEX_TO_ABSOLUTE_INDEX(player_index)<
							DATUM_INDEX_TO_ABSOLUTE_INDEX(iterator.datum_index))))
			{
				result = FALSE;
			}

			other_player = (struct player_datum *)data_iterator_next(&iterator);
		}
	}

	return result;
}

boolean game_engine_player_is_out_of_lives(
	long player_index)
{
	boolean out_of_lives = FALSE;

	/* port: firefight */
	if (firefight_active())
		return firefight_player_is_out_of_lives(player_index);

	if (global_variant.universal_variant.lives>0)
	{
		struct player_datum *player = player_get(player_index);

		if (player->unit_index==NONE && player->statistics.deaths - ae_h2_match_round_deaths_base(player_index) >= global_variant.universal_variant.lives) /* AE hook */
			out_of_lives = TRUE;
	}

	return out_of_lives;
}

short game_engine_player_get_custom_motion_sensor_positions(
	long player_index,
	real_point2d *positions,
	byte *goal_indices,
	short maximum_count)
{
	short count = 0;

	if (game_engine && global_variant.universal_variant.goal_radar == _radar_motion_tracker && player_index != NONE)
	{
		struct player_datum *player = player_get(player_index);
		long goal_index;

		/* port: every goal, one per player in the native builds' sessions */
		for (goal_index = 0; goal_index < (long)NUMBEROF(global_goal); goal_index++)
		{
			struct netgame_goal *goal = &global_goal[goal_index];

			if (goal_matches_player(player, player_index, goal_index) && count < maximum_count)
			{
				goal_indices[count] = goal_index;
				positions[count].x = goal->position.x;
				positions[count].y = goal->position.y;
				count++;
			}
		}
	}

	return count;
}

/* port: the objective's indicator in line of sight
(_game_variant_objective_in_sight_bit): per view and goal, the game tick it
was last seen (NONE: not yet); a goal is drawn while seen within
GOAL_IN_SIGHT_HOLD_TICKS, and the log (debug.waypoint_log) says so each
second */
#define GOAL_IN_SIGHT_HOLD_TICKS ((long)(0.3f * TICKS_PER_SECOND))
static long game_engine_goal_seen_at[MAXIMUM_LOCAL_PLAYERS][NUMBEROF(global_goal)];
/* (whether each was drawn last frame: the log tells when a hold ends) */
static boolean game_engine_goal_drawn[MAXIMUM_LOCAL_PLAYERS][NUMBEROF(global_goal)];
static long game_engine_goal_logged_at[MAXIMUM_LOCAL_PLAYERS];

/* a new map: no goal seen yet */
static void game_engine_goals_in_sight_reset(
	void)
{
	short local;
	short goal;

	for (local = 0; local < MAXIMUM_LOCAL_PLAYERS; local++)
	{
		game_engine_goal_logged_at[local] = NONE;
		for (goal = 0; goal < (short)NUMBEROF(global_goal); goal++)
		{
			game_engine_goal_seen_at[local][goal] = NONE;
			game_engine_goal_drawn[local][goal] = FALSE;
		}
	}
}

/* LINE OF SIGHT: whether the goal counts as seen in this view now. Its one
ray (as the stock render type's): the viewer and its vehicle seen through,
a hit on the goal's carrier (the player it ignores: a flag's or ball's) or
the vehicle the carrier is in counting as seen */
static boolean game_engine_goal_in_sight(
	short local_player_index,
	long goal_index,
	real_point3d const *head_position,
	boolean *ray_seen)
{
	long now = game_time_get();
	long reference = NONE;
	long *seen_at = &game_engine_goal_seen_at[PIN(local_player_index, 0, MAXIMUM_LOCAL_PLAYERS - 1)][goal_index];

	if (global_goal[goal_index].ignore_player_index != NONE)
	{
		struct player_datum *carrier = (struct player_datum *)datum_try_and_get(player_data,
			global_goal[goal_index].ignore_player_index);

		if (carrier)
			reference = carrier->unit_index;
	}
	*ray_seen = hud_nav_point_in_sight(local_player_index, head_position, &global_goal[goal_index].position, reference);
	if (*ray_seen)
		*seen_at = now;
	return *seen_at != NONE && now >= *seen_at && now - *seen_at < GOAL_IN_SIGHT_HOLD_TICKS;
}

void game_engine_render_nav_points(
	short local_player_index)
{
	/* port: Floodfection's last human (port/linux/game/infection.c) */
	if (game_engine)
		infection_render_nav_points(local_player_index);

	/* port: and nav points in view only */
	if (game_engine &&
		(global_variant.universal_variant.goal_radar == _radar_nav_point ||
			global_variant.universal_variant.goal_radar == _radar_nav_point_in_view || ae_h2_territories_on()) && /* AE hook */
		local_player_index != NONE)
	{
		long player_index = local_player_get_player_index(local_player_index);

		if (player_index != NONE)
		{
			struct player_datum *player = player_get(player_index);
			long goal_index;

			if (player->unit_index != NONE)
			{
				real_point3d head_position;

				unit_get_head_position(player->unit_index, &head_position);
		/* port: every goal, one per player in the native builds' sessions */
		for (goal_index = 0; goal_index < (long)NUMBEROF(global_goal); goal_index++)
				{
					/* (a goal not shown in sight this frame: not drawn, for the
					log's hold ends) */
					if (local_player_index < MAXIMUM_LOCAL_PLAYERS &&
						(!goal_matches_player(player, player_index, goal_index) || !game_engine_objective_in_sight()))
					{
						game_engine_goal_drawn[local_player_index][goal_index] = FALSE;
					}
					if (goal_matches_player(player, player_index, goal_index))
					{
						short render_type;

						/* port: LINE OF SIGHT (AE COMP): drawn only while seen,
						held 0.3 s; else the stock nav point, through walls */
						if (game_engine_objective_in_sight())
						{
							boolean ray_seen = FALSE;
							boolean seen = game_engine_goal_in_sight(local_player_index, goal_index, &head_position,
								&ray_seen);

							if (hud_debug_flag(_hud_debug_waypoint_log) && local_player_index < MAXIMUM_LOCAL_PLAYERS &&
								game_engine_goal_logged_at[local_player_index] != game_time_get() / TICKS_PER_SECOND)
							{
								platform_log("objective: view %d goal %ld (carrier %s): ray %s, drawn %s",
									(int)local_player_index, goal_index,
									global_goal[goal_index].ignore_player_index != NONE ? "yes" : "no",
									ray_seen ? "seen" : "blocked", seen ? "yes" : "no");
							}
							/* (the hold's end, in the log: when it was last seen) */
							if (local_player_index < MAXIMUM_LOCAL_PLAYERS)
							{
								boolean *drawn = &game_engine_goal_drawn[local_player_index][goal_index];

								if (*drawn && !seen && hud_debug_flag(_hud_debug_waypoint_log))
								{
									long seen_at = game_engine_goal_seen_at[local_player_index][goal_index];

									platform_log("objective: view %d goal %ld hidden at tick %ld, last seen at tick %ld "
										"(held %ld ticks)", (int)local_player_index, goal_index, game_time_get(), seen_at,
										game_time_get() - seen_at);
								}
								*drawn = seen;
							}
							if (!seen)
								continue;
							render_type = 0;
						}
						else
						{
							render_type = hud_get_nav_point_render_type(
								local_player_index,
								&head_position,
								&global_goal[goal_index].position,
								NONE);
							/* (the log, for the stock path too: what the game
							draws for the goal each second) */
							if (hud_debug_flag(_hud_debug_waypoint_log) && local_player_index < MAXIMUM_LOCAL_PLAYERS &&
								game_engine_goal_logged_at[local_player_index] != game_time_get() / TICKS_PER_SECOND)
							{
								platform_log("objective: view %d goal %ld (carrier %s): stock nav point, render type %d",
									(int)local_player_index, goal_index,
									global_goal[goal_index].ignore_player_index != NONE ? "yes" : "no", (int)render_type);
							}
						}

						ae_h2_territories_nav_begin(goal_index); /* AE hook */
						/* port: a HUD can have a skull for only some views of a hill */
						hud_render_nav_point(local_player_index, &global_goal[goal_index].position,
							global_goal[goal_index].nav_index, render_type,
							global_variant.universal_variant.goal_radar == _radar_nav_point_in_view,
							game_modes_mode() == _game_mode_headhunter ? "crown_blue" : NULL);
						ae_h2_territories_nav_begin(NONE); /* AE hook */
					}
				}
				if (hud_debug_flag(_hud_debug_waypoint_log) && local_player_index < MAXIMUM_LOCAL_PLAYERS)
					game_engine_goal_logged_at[local_player_index] = game_time_get() / TICKS_PER_SECOND;
			}
		}
	}

	return;
}

boolean game_engine_hud_draw_messages(
	long player_index)
{
	boolean draw_messages = TRUE;

	if (game_engine && player_index!=NONE)
	{
		struct player_datum *player = player_get(player_index);

		if (player->local_player_index!=NONE &&
			game_engine_globals.hud_message_timers[player->local_player_index]>0.0f)
		{
			draw_messages = FALSE;
		}
	}

	return draw_messages;
}

boolean game_engine_force_autopickup(
	long unit_index,
	long weapon_index)
{
	boolean force_autopickup = FALSE;

	if (game_engine && global_variant.game_engine_index==game_engine_ctf && weapon_is_flag(weapon_index))
		force_autopickup = TRUE;
#ifdef HALO_GAME_BROWSER
	/* port: Bomb's bomb, picked up as a flag is (running over it) */
	if (game_engine && global_variant.game_engine_index == game_engine_bomb && weapon_is_flag(weapon_index))
		force_autopickup = TRUE;
#endif

	return force_autopickup;
}

boolean game_engine_allow_pick_up(
	long unit_index,
	long weapon_index)
{
	boolean allow_pick_up = TRUE;

	if (game_engine && game_engine->allow_pick_up)
		allow_pick_up = game_engine->allow_pick_up(unit_index, weapon_index);

	return allow_pick_up;
}

boolean game_engine_picking_up(
	long unit_index,
	long weapon_index)
{
	boolean allow_pick_up = TRUE;

	if (game_engine)
	{
		struct weapon_datum *weapon = weapon_try_and_get(weapon_index);

		if (weapon && weapon_is_flag(weapon_index))
		{
			if (TEST_FLAG(weapon->weapon.flags, _weapon_runtime_game_engine_active_bit))
			{
				SET_FLAG(weapon->weapon.flags, _weapon_runtime_game_engine_active_bit, FALSE);

				if (game_engine->weapon_dropped)
					game_engine->weapon_dropped(weapon_index);
			}

			SET_FLAG(weapon->weapon.flags, _weapon_runtime_game_engine_active_bit, TRUE);

			if (game_engine->picking_up)
			{
				long player_index = player_index_from_unit_index(unit_index);

				allow_pick_up = game_engine->picking_up(
					weapon_index,
					player_index);
			}

			match_assert(
				"c:\\halo\\SOURCE\\game\\game_engine.c",
				0xF58,
				!allow_pick_up ||
					!TEST_FLAG(weapon->weapon.flags, _weapon_must_be_readied_bit) ||
					!unit_has_weapon_with_flag(unit_index, _weapon_must_be_readied_bit));
		}
	}

	return allow_pick_up;
}

boolean game_engine_test_flag(
	long flag)
{
	boolean result = FALSE;

	if (game_engine && game_engine->test_flag)
		result = game_engine->test_flag(flag);

	return result;
}

boolean game_engine_test_trait(
	long trait,
	long value)
{
	boolean result = FALSE;

	if (game_engine && game_engine->test_trait)
		result = game_engine->test_trait(trait, value);

	return result;
}

void game_engine_prespawn_player_update(
	long player_index)
{
	if (game_engine)
	{
		if (game_engine->prespawn_player_update)
			game_engine->prespawn_player_update(player_index);
		else
		{
			struct player_datum *player = player_get(player_index);
			/* port: 0 or 1 (another machine's player has no local player: -1) */
			player->team_index = PIN(player->local_player_index % 2, 0, 1);
		}
	}

	return;
}

static struct statistic_buffer game_engine_get_player_place(
	long player_index)
{
	struct statistic_buffer statistic_buffer[MULTIPLAYER_MAXIMUM_PLAYERS];
	long place = 0;

	populate_statistic_buffer(statistic_buffer, _postgame_statistic_ranking, FALSE);
	while (TRUE)
	{
		if (statistic_buffer[place].player_index == player_index)
			break;

		place++;
		match_assert(
			"c:\\halo\\SOURCE\\game\\game_engine.c",
			0x362,
			place<MULTIPLAYER_MAXIMUM_PLAYERS);
	}

	return statistic_buffer[place];
}

struct game_variant *build_game_variant_king(
	struct game_variant *variant)
{
	struct game_variant result = { 0 };

	SET_FLAG(result.universal_variant.flags, _game_variant_draw_object_in_motion_sensor_bit, TRUE);
	SET_FLAG(result.universal_variant.flags, _game_variant_allow_friendly_navpoints_bit, TRUE);
	SET_FLAG(result.universal_variant.flags, _game_variant_infinite_grenades_bit, FALSE);
	SET_FLAG(result.universal_variant.flags, _game_variant_no_shields_bit, FALSE);
	SET_FLAG(result.universal_variant.flags, _game_variant_always_invisible_bit, FALSE);
	SET_FLAG(result.universal_variant.flags, _game_variant_generic_starting_equipment_bit, FALSE);
	result.universal_variant.goal_radar = _radar_nav_point;
	result.universal_variant.respawn_time = 150;
	result.universal_variant.score_to_win = 2;
	result.flags = 1;
	result.universal_variant.suicide_penalty = 150;
	result.universal_variant.vehicle_set = _game_engine_vehicles_warthog;
	result.game_engine_index = game_engine_king;
	result.universal_variant.health = 1.0f;
	result.universal_variant.lives = 0;
	result.universal_variant.odd_man_out = FALSE;
	result.universal_variant.respawn_time_growth = 0;
	result.universal_variant.teams = FALSE;
	result.universal_variant.weapon_set = _game_engine_weapons_normal;
	result.game_engine_variant.king.moving_hill = FALSE;

	*variant = result;

	return variant;
}

struct game_variant *build_game_variant_crazy_king(
	struct game_variant *variant)
{
	struct game_variant result = { 0 };

	SET_FLAG(result.universal_variant.flags, _game_variant_draw_object_in_motion_sensor_bit, TRUE);
	SET_FLAG(result.universal_variant.flags, _game_variant_allow_friendly_navpoints_bit, TRUE);
	SET_FLAG(result.universal_variant.flags, _game_variant_infinite_grenades_bit, FALSE);
	SET_FLAG(result.universal_variant.flags, _game_variant_no_shields_bit, FALSE);
	SET_FLAG(result.universal_variant.flags, _game_variant_always_invisible_bit, FALSE);
	SET_FLAG(result.universal_variant.flags, _game_variant_generic_starting_equipment_bit, FALSE);
	result.universal_variant.goal_radar = _radar_nav_point;
	result.universal_variant.score_to_win = 2;
	result.game_engine_variant.king.moving_hill = TRUE;
	result.universal_variant.vehicle_set = _game_engine_vehicles_warthog;
	result.flags = 1;
	result.game_engine_index = game_engine_king;
	result.universal_variant.health = 1.0f;
	result.universal_variant.lives = 0;
	result.universal_variant.odd_man_out = FALSE;
	result.universal_variant.respawn_time = 0;
	result.universal_variant.respawn_time_growth = 0;
	result.universal_variant.suicide_penalty = 150;
	result.universal_variant.teams = FALSE;
	result.universal_variant.weapon_set = _game_engine_weapons_normal;

	*variant = result;

	return variant;
}

struct game_variant *build_game_variant_slayer(
	struct game_variant *variant)
{
	struct game_variant result = { 0 };

	result.game_engine_index = game_engine_slayer;
	SET_FLAG(result.universal_variant.flags, _game_variant_draw_object_in_motion_sensor_bit, TRUE);
	SET_FLAG(result.universal_variant.flags, _game_variant_allow_friendly_navpoints_bit, TRUE);
	SET_FLAG(result.universal_variant.flags, _game_variant_infinite_grenades_bit, FALSE);
	SET_FLAG(result.universal_variant.flags, _game_variant_no_shields_bit, FALSE);
	SET_FLAG(result.universal_variant.flags, _game_variant_always_invisible_bit, FALSE);
	SET_FLAG(result.universal_variant.flags, _game_variant_generic_starting_equipment_bit, FALSE);
	result.universal_variant.vehicle_set = _game_engine_vehicles_warthog;
	result.universal_variant.goal_radar = _radar_motion_tracker;
	result.universal_variant.health = 1.0f;
	result.universal_variant.lives = 0;
	result.universal_variant.odd_man_out = FALSE;
	result.universal_variant.respawn_time = 0;
	result.universal_variant.respawn_time_growth = 0;
	result.universal_variant.score_to_win = 15;
	result.universal_variant.suicide_penalty = 300;
	result.universal_variant.teams = FALSE;
	result.universal_variant.weapon_set = _game_engine_weapons_normal;
	result.game_engine_variant.slayer.no_death_bonus = FALSE;
	result.game_engine_variant.slayer.no_kill_penalty = FALSE;
	result.game_engine_variant.slayer.kill_in_order = FALSE;
	result.flags = 1;

	*variant = result;

	return variant;
}

struct game_variant *build_game_variant_team_slayer(
	struct game_variant *variant)
{
	struct game_variant result = { 0 };

	SET_FLAG(result.universal_variant.flags, _game_variant_draw_object_in_motion_sensor_bit, TRUE);
	SET_FLAG(result.universal_variant.flags, _game_variant_allow_friendly_navpoints_bit, TRUE);
	SET_FLAG(result.universal_variant.flags, _game_variant_infinite_grenades_bit, FALSE);
	SET_FLAG(result.universal_variant.flags, _game_variant_no_shields_bit, FALSE);
	SET_FLAG(result.universal_variant.flags, _game_variant_always_invisible_bit, FALSE);
	SET_FLAG(result.universal_variant.flags, _game_variant_generic_starting_equipment_bit, FALSE);
	result.universal_variant.respawn_time = 300;
	result.universal_variant.suicide_penalty = 300;
	result.game_engine_index = game_engine_slayer;
	result.universal_variant.teams = TRUE;
	result.universal_variant.vehicle_set = _game_engine_vehicles_warthog;
	result.flags = 1;
	result.universal_variant.goal_radar = _radar_motion_tracker;
	result.universal_variant.health = 1.0f;
	result.universal_variant.lives = 0;
	result.universal_variant.odd_man_out = FALSE;
	result.universal_variant.respawn_time_growth = 0;
	result.universal_variant.score_to_win = 50;
	result.universal_variant.weapon_set = _game_engine_weapons_normal;
	result.game_engine_variant.slayer.no_death_bonus = FALSE;
	result.game_engine_variant.slayer.no_kill_penalty = FALSE;
	result.game_engine_variant.slayer.kill_in_order = FALSE;

	*variant = result;

	return variant;
}

struct game_variant *build_game_variant_elimination(
	struct game_variant *variant)
{
	struct game_variant result = { 0 };

	SET_FLAG(result.universal_variant.flags, _game_variant_draw_object_in_motion_sensor_bit, TRUE);
	SET_FLAG(result.universal_variant.flags, _game_variant_allow_friendly_navpoints_bit, TRUE);
	SET_FLAG(result.universal_variant.flags, _game_variant_infinite_grenades_bit, FALSE);
	SET_FLAG(result.universal_variant.flags, _game_variant_no_shields_bit, FALSE);
	SET_FLAG(result.universal_variant.flags, _game_variant_always_invisible_bit, FALSE);
	SET_FLAG(result.universal_variant.flags, _game_variant_generic_starting_equipment_bit, FALSE);
	result.game_engine_index = game_engine_slayer;
	result.universal_variant.lives = 1;
	result.universal_variant.vehicle_set = _game_engine_vehicles_warthog;
	result.flags = 1;
	result.universal_variant.goal_radar = _radar_motion_tracker;
	result.universal_variant.health = 1.0f;
	result.universal_variant.odd_man_out = FALSE;
	result.universal_variant.respawn_time = 0;
	result.universal_variant.respawn_time_growth = 0;
	result.universal_variant.score_to_win = 25;
	result.universal_variant.suicide_penalty = 300;
	result.universal_variant.teams = FALSE;
	result.universal_variant.weapon_set = _game_engine_weapons_normal;
	result.game_engine_variant.slayer.no_death_bonus = FALSE;
	result.game_engine_variant.slayer.no_kill_penalty = FALSE;
	result.game_engine_variant.slayer.kill_in_order = FALSE;

	*variant = result;

	return variant;
}

struct game_variant *build_game_variant_phantoms(
	struct game_variant *variant)
{
	struct game_variant result = { 0 };

	SET_FLAG(result.universal_variant.flags, _game_variant_draw_object_in_motion_sensor_bit, FALSE);
	SET_FLAG(result.universal_variant.flags, _game_variant_allow_friendly_navpoints_bit, TRUE);
	SET_FLAG(result.universal_variant.flags, _game_variant_infinite_grenades_bit, FALSE);
	SET_FLAG(result.universal_variant.flags, _game_variant_no_shields_bit, FALSE);
	SET_FLAG(result.universal_variant.flags, _game_variant_always_invisible_bit, TRUE);
	SET_FLAG(result.universal_variant.flags, _game_variant_generic_starting_equipment_bit, FALSE);
	result.game_engine_index = game_engine_slayer;
	result.universal_variant.respawn_time = 150;
	result.universal_variant.goal_radar = _radar_nav_point;
	result.universal_variant.vehicle_set = _game_engine_vehicles_warthog;
	result.universal_variant.suicide_penalty = 150;
	result.game_engine_variant.slayer.no_death_bonus = TRUE;
	result.game_engine_variant.slayer.no_kill_penalty = TRUE;
	result.game_engine_variant.slayer.kill_in_order = TRUE;
	result.flags = 1;
	result.universal_variant.health = 1.0f;
	result.universal_variant.lives = 0;
	result.universal_variant.odd_man_out = FALSE;
	result.universal_variant.respawn_time_growth = 0;
	result.universal_variant.score_to_win = 10;
	result.universal_variant.teams = FALSE;
	result.universal_variant.weapon_set = _game_engine_weapons_normal;

	*variant = result;

	return variant;
}

struct game_variant *build_game_variant_endurance(
	struct game_variant *variant)
{
	struct game_variant result = { 0 };

	SET_FLAG(result.universal_variant.flags, _game_variant_draw_object_in_motion_sensor_bit, TRUE);
	SET_FLAG(result.universal_variant.flags, _game_variant_allow_friendly_navpoints_bit, TRUE);
	SET_FLAG(result.universal_variant.flags, _game_variant_infinite_grenades_bit, FALSE);
	SET_FLAG(result.universal_variant.flags, _game_variant_no_shields_bit, FALSE);
	SET_FLAG(result.universal_variant.flags, _game_variant_always_invisible_bit, FALSE);
	SET_FLAG(result.universal_variant.flags, _game_variant_generic_starting_equipment_bit, FALSE);
	result.game_engine_index = game_engine_slayer;
	result.universal_variant.odd_man_out = TRUE;
	result.universal_variant.respawn_time_growth = 300;
	result.universal_variant.vehicle_set = _game_engine_vehicles_warthog;
	result.flags = 1;
	result.universal_variant.suicide_penalty = 300;
	result.universal_variant.goal_radar = _radar_motion_tracker;
	result.universal_variant.health = 1.0f;
	result.universal_variant.lives = 5;
	result.universal_variant.respawn_time = 0;
	result.universal_variant.score_to_win = 10;
	result.universal_variant.teams = FALSE;
	result.universal_variant.weapon_set = _game_engine_weapons_normal;
	result.game_engine_variant.slayer.no_death_bonus = FALSE;
	result.game_engine_variant.slayer.no_kill_penalty = FALSE;
	result.game_engine_variant.slayer.kill_in_order = FALSE;

	*variant = result;

	return variant;
}

struct game_variant *build_game_variant_rockets(
	struct game_variant *variant)
{
	struct game_variant result = { 0 };

	SET_FLAG(result.universal_variant.flags, _game_variant_draw_object_in_motion_sensor_bit, FALSE);
	SET_FLAG(result.universal_variant.flags, _game_variant_allow_friendly_navpoints_bit, TRUE);
	SET_FLAG(result.universal_variant.flags, _game_variant_infinite_grenades_bit, FALSE);
	SET_FLAG(result.universal_variant.flags, _game_variant_no_shields_bit, FALSE);
	SET_FLAG(result.universal_variant.flags, _game_variant_always_invisible_bit, FALSE);
	SET_FLAG(result.universal_variant.flags, _game_variant_generic_starting_equipment_bit, TRUE);
	result.game_engine_index = game_engine_slayer;
	result.universal_variant.goal_radar = _radar_nav_point;
	result.universal_variant.vehicle_set = _game_engine_vehicles_warthog;
	result.flags = 1;
	result.universal_variant.health = 1.0f;
	result.universal_variant.lives = 0;
	result.universal_variant.odd_man_out = FALSE;
	result.universal_variant.respawn_time = 0;
	result.universal_variant.respawn_time_growth = 0;
	result.universal_variant.score_to_win = 25;
	result.universal_variant.suicide_penalty = 300;
	result.universal_variant.teams = FALSE;
	result.universal_variant.weapon_set = _game_engine_weapons_rocket_launchers;
	result.game_engine_variant.slayer.no_death_bonus = FALSE;
	result.game_engine_variant.slayer.no_kill_penalty = FALSE;
	result.game_engine_variant.slayer.kill_in_order = FALSE;

	*variant = result;

	return variant;
}

struct game_variant *build_game_variant_snipers(
	struct game_variant *variant)
{
	struct game_variant result = { 0 };

	SET_FLAG(result.universal_variant.flags, _game_variant_draw_object_in_motion_sensor_bit, FALSE);
	SET_FLAG(result.universal_variant.flags, _game_variant_allow_friendly_navpoints_bit, TRUE);
	SET_FLAG(result.universal_variant.flags, _game_variant_infinite_grenades_bit, FALSE);
	SET_FLAG(result.universal_variant.flags, _game_variant_no_shields_bit, FALSE);
	SET_FLAG(result.universal_variant.flags, _game_variant_always_invisible_bit, FALSE);
	SET_FLAG(result.universal_variant.flags, _game_variant_generic_starting_equipment_bit, TRUE);
	result.game_engine_index = game_engine_slayer;
	result.universal_variant.goal_radar = _radar_nav_point;
	result.universal_variant.vehicle_set = _game_engine_vehicles_warthog;
	result.flags = 1;
	result.universal_variant.health = 1.0f;
	result.universal_variant.lives = 0;
	result.universal_variant.odd_man_out = FALSE;
	result.universal_variant.respawn_time = 0;
	result.universal_variant.respawn_time_growth = 150;
	result.universal_variant.score_to_win = 15;
	result.universal_variant.suicide_penalty = 300;
	result.universal_variant.teams = FALSE;
	result.universal_variant.weapon_set = _game_engine_weapons_sniping;
	result.game_engine_variant.slayer.no_death_bonus = FALSE;
	result.game_engine_variant.slayer.no_kill_penalty = FALSE;
	result.game_engine_variant.slayer.kill_in_order = FALSE;

	*variant = result;

	return variant;
}

struct game_variant *build_game_variant_oddball(
	struct game_variant *variant)
{
	struct game_variant result = { 0 };

	SET_FLAG(result.universal_variant.flags, _game_variant_draw_object_in_motion_sensor_bit, TRUE);
	SET_FLAG(result.universal_variant.flags, _game_variant_allow_friendly_navpoints_bit, TRUE);
	SET_FLAG(result.universal_variant.flags, _game_variant_infinite_grenades_bit, FALSE);
	SET_FLAG(result.universal_variant.flags, _game_variant_no_shields_bit, FALSE);
	SET_FLAG(result.universal_variant.flags, _game_variant_always_invisible_bit, FALSE);
	SET_FLAG(result.universal_variant.flags, _game_variant_generic_starting_equipment_bit, FALSE);
	result.universal_variant.respawn_time = 150;
	result.universal_variant.goal_radar = _radar_nav_point;
	result.universal_variant.suicide_penalty = 150;
	result.universal_variant.vehicle_set = _game_engine_vehicles_none;
	result.game_engine_variant.oddball.ball_spawn_count = 1;
	result.game_engine_variant.oddball.ball_spawn_delay = TRUE;
	result.flags = 1;
	result.game_engine_index = game_engine_oddball;
	result.universal_variant.health = 1.0f;
	result.universal_variant.lives = 0;
	result.universal_variant.odd_man_out = FALSE;
	result.universal_variant.respawn_time_growth = 0;
	result.universal_variant.score_to_win = 2;
	result.universal_variant.teams = FALSE;
	result.universal_variant.weapon_set = _game_engine_weapons_normal;
	result.game_engine_variant.oddball.random_start = FALSE;
	result.game_engine_variant.oddball.oddball_ball_type = 0;
	result.game_engine_variant.oddball.trait_with_ball = 0;
	result.game_engine_variant.oddball.trait_without_ball = 0;
	result.game_engine_variant.oddball.speed_with_ball = 0;

	*variant = result;

	return variant;
}

struct game_variant *build_game_variant_team_oddball(
	struct game_variant *variant)
{
	/* port: cleared, as every other builder's is: only some of its fields
	are set below, and the rest were the stack's */
	struct game_variant result = { 0 };

	SET_FLAG(result.universal_variant.flags, _game_variant_draw_object_in_motion_sensor_bit, TRUE);
	SET_FLAG(result.universal_variant.flags, _game_variant_allow_friendly_navpoints_bit, TRUE);
	SET_FLAG(result.universal_variant.flags, _game_variant_infinite_grenades_bit, FALSE);
	SET_FLAG(result.universal_variant.flags, _game_variant_no_shields_bit, FALSE);
	SET_FLAG(result.universal_variant.flags, _game_variant_always_invisible_bit, FALSE);
	SET_FLAG(result.universal_variant.flags, _game_variant_generic_starting_equipment_bit, TRUE);
	result.universal_variant.goal_radar = _radar_nav_point;
	result.universal_variant.lives = 0;
	result.universal_variant.teams = TRUE;
	result.universal_variant.odd_man_out = FALSE;
	result.universal_variant.vehicle_set = _game_engine_vehicles_none;
	result.universal_variant.respawn_time_growth = 0;
	result.game_engine_variant.oddball.ball_spawn_count = 1;
	result.universal_variant.weapon_set = _game_engine_weapons_normal;
	result.flags = 1;
	result.game_engine_variant.oddball.ball_spawn_delay = FALSE;
	result.game_engine_variant.oddball.random_start = FALSE;
	result.game_engine_variant.oddball.oddball_ball_type = 0;
	result.game_engine_variant.oddball.trait_with_ball = 0;
	result.game_engine_variant.oddball.trait_without_ball = 0;
	result.game_engine_variant.oddball.speed_with_ball = 0;
	result.game_engine_index = game_engine_oddball;
	result.universal_variant.health = 1.0f;
	result.universal_variant.respawn_time = 300;
	result.universal_variant.score_to_win = 2;
	result.universal_variant.suicide_penalty = 150;

	*variant = result;

	return variant;
}

struct game_variant *build_game_variant_reverse_tag(
	struct game_variant *variant)
{
	struct game_variant result = { 0 };

	SET_FLAG(result.universal_variant.flags, _game_variant_draw_object_in_motion_sensor_bit, FALSE);
	SET_FLAG(result.universal_variant.flags, _game_variant_allow_friendly_navpoints_bit, TRUE);
	SET_FLAG(result.universal_variant.flags, _game_variant_infinite_grenades_bit, FALSE);
	SET_FLAG(result.universal_variant.flags, _game_variant_no_shields_bit, FALSE);
	SET_FLAG(result.universal_variant.flags, _game_variant_always_invisible_bit, FALSE);
	SET_FLAG(result.universal_variant.flags, _game_variant_generic_starting_equipment_bit, FALSE);
	result.universal_variant.respawn_time = 150;
	result.universal_variant.goal_radar = _radar_nav_point;
	result.universal_variant.suicide_penalty = 150;
	result.universal_variant.vehicle_set = _game_engine_vehicles_none;
	result.game_engine_variant.oddball.ball_spawn_count = 1;
	result.game_engine_variant.oddball.ball_spawn_delay = TRUE;
	result.game_engine_variant.oddball.oddball_ball_type = 1;
	result.flags = 1;
	result.game_engine_index = game_engine_oddball;
	result.universal_variant.health = 1.0f;
	result.universal_variant.lives = 0;
	result.universal_variant.odd_man_out = FALSE;
	result.universal_variant.respawn_time_growth = 0;
	result.universal_variant.score_to_win = 2;
	result.universal_variant.teams = FALSE;
	result.universal_variant.weapon_set = _game_engine_weapons_normal;
	result.game_engine_variant.oddball.random_start = FALSE;
	result.game_engine_variant.oddball.trait_with_ball = 0;
	result.game_engine_variant.oddball.trait_without_ball = 0;
	result.game_engine_variant.oddball.speed_with_ball = 0;

	*variant = result;

	return variant;
}

struct game_variant *build_game_variant_accumulation(
	struct game_variant *variant)
{
	struct game_variant result = { 0 };

	SET_FLAG(result.universal_variant.flags, _game_variant_draw_object_in_motion_sensor_bit, FALSE);
	SET_FLAG(result.universal_variant.flags, _game_variant_allow_friendly_navpoints_bit, TRUE);
	SET_FLAG(result.universal_variant.flags, _game_variant_infinite_grenades_bit, FALSE);
	SET_FLAG(result.universal_variant.flags, _game_variant_no_shields_bit, FALSE);
	SET_FLAG(result.universal_variant.flags, _game_variant_always_invisible_bit, FALSE);
	SET_FLAG(result.universal_variant.flags, _game_variant_generic_starting_equipment_bit, FALSE);
	result.universal_variant.respawn_time = 150;
	result.universal_variant.suicide_penalty = 150;
	result.universal_variant.vehicle_set = _game_engine_vehicles_none;
	result.game_engine_variant.oddball.oddball_ball_type = 1;
	result.flags = 1;
	result.game_engine_index = game_engine_oddball;
	result.universal_variant.goal_radar = _radar_none;
	result.universal_variant.health = 1.0f;
	result.universal_variant.lives = 0;
	result.universal_variant.odd_man_out = FALSE;
	result.universal_variant.respawn_time_growth = 0;
	result.universal_variant.score_to_win = 5;
	result.universal_variant.teams = FALSE;
	result.universal_variant.weapon_set = _game_engine_weapons_normal;
	result.game_engine_variant.oddball.ball_spawn_count = 16;
	result.game_engine_variant.oddball.ball_spawn_delay = FALSE;
	result.game_engine_variant.oddball.random_start = FALSE;
	result.game_engine_variant.oddball.trait_with_ball = 0;
	result.game_engine_variant.oddball.trait_without_ball = 0;

	*variant = result;

	return variant;
}

struct game_variant *build_game_variant_juggernaut(
	struct game_variant *variant)
{
	struct game_variant result = { 0 };

	SET_FLAG(result.universal_variant.flags, _game_variant_draw_object_in_motion_sensor_bit, TRUE);
	SET_FLAG(result.universal_variant.flags, _game_variant_allow_friendly_navpoints_bit, TRUE);
	SET_FLAG(result.universal_variant.flags, _game_variant_infinite_grenades_bit, FALSE);
	SET_FLAG(result.universal_variant.flags, _game_variant_no_shields_bit, FALSE);
	SET_FLAG(result.universal_variant.flags, _game_variant_always_invisible_bit, FALSE);
	SET_FLAG(result.universal_variant.flags, _game_variant_generic_starting_equipment_bit, FALSE);
	result.universal_variant.respawn_time = 150;
	result.universal_variant.suicide_penalty = 150;
	result.universal_variant.goal_radar = _radar_nav_point;
	result.universal_variant.vehicle_set = _game_engine_vehicles_warthog;
	result.game_engine_variant.oddball.ball_spawn_count = 1;
	result.game_engine_variant.oddball.trait_with_ball = 2;
	result.flags = 1;
	result.game_engine_variant.oddball.oddball_ball_type = 2;
	result.game_engine_index = game_engine_oddball;
	result.universal_variant.health = 1.0f;
	result.universal_variant.lives = 0;
	result.universal_variant.odd_man_out = FALSE;
	result.universal_variant.respawn_time_growth = 0;
	result.universal_variant.score_to_win = 10;
	result.universal_variant.teams = FALSE;
	result.universal_variant.weapon_set = _game_engine_weapons_normal;
	result.game_engine_variant.oddball.ball_spawn_delay = FALSE;
	result.game_engine_variant.oddball.random_start = FALSE;
	result.game_engine_variant.oddball.trait_without_ball = 0;

	*variant = result;

	return variant;
}

struct game_variant *build_game_variant_stalker(
	struct game_variant *variant)
{
	struct game_variant result = { 0 };

	SET_FLAG(result.universal_variant.flags, _game_variant_draw_object_in_motion_sensor_bit, FALSE);
	SET_FLAG(result.universal_variant.flags, _game_variant_allow_friendly_navpoints_bit, TRUE);
	SET_FLAG(result.universal_variant.flags, _game_variant_infinite_grenades_bit, FALSE);
	SET_FLAG(result.universal_variant.flags, _game_variant_no_shields_bit, FALSE);
	SET_FLAG(result.universal_variant.flags, _game_variant_always_invisible_bit, FALSE);
	SET_FLAG(result.universal_variant.flags, _game_variant_generic_starting_equipment_bit, FALSE);
	result.universal_variant.respawn_time = 150;
	result.universal_variant.suicide_penalty = 150;
	result.game_engine_variant.oddball.ball_spawn_count = 1;
	result.game_engine_index = game_engine_oddball;
	result.game_engine_variant.oddball.trait_with_ball = 1;
	result.game_engine_variant.oddball.trait_without_ball = 3;
	result.flags = 1;
	result.universal_variant.vehicle_set = _game_engine_vehicles_warthog;
	result.game_engine_variant.oddball.oddball_ball_type = 2;
	result.game_engine_variant.oddball.speed_with_ball = 2;
	result.universal_variant.goal_radar = _radar_motion_tracker;
	result.universal_variant.health = 1.0f;
	result.universal_variant.lives = 0;
	result.universal_variant.odd_man_out = FALSE;
	result.universal_variant.respawn_time_growth = 0;
	result.universal_variant.score_to_win = 10;
	result.universal_variant.teams = FALSE;
	result.universal_variant.weapon_set = _game_engine_weapons_normal;
	result.game_engine_variant.oddball.ball_spawn_delay = FALSE;
	result.game_engine_variant.oddball.random_start = FALSE;

	*variant = result;

	return variant;
}

struct game_variant *build_game_variant_king_pro(
	struct game_variant *variant)
{
	struct game_variant result = { 0 };

	SET_FLAG(result.universal_variant.flags, _game_variant_draw_object_in_motion_sensor_bit, TRUE);
	SET_FLAG(result.universal_variant.flags, _game_variant_allow_friendly_navpoints_bit, TRUE);
	SET_FLAG(result.universal_variant.flags, _game_variant_infinite_grenades_bit, FALSE);
	SET_FLAG(result.universal_variant.flags, _game_variant_no_shields_bit, FALSE);
	SET_FLAG(result.universal_variant.flags, _game_variant_always_invisible_bit, FALSE);
	SET_FLAG(result.universal_variant.flags, _game_variant_generic_starting_equipment_bit, TRUE);
	result.universal_variant.goal_radar = _radar_nav_point;
	result.universal_variant.score_to_win = 2;
	result.flags = 1;
	result.universal_variant.vehicle_set = _game_engine_vehicles_warthog;
	result.game_engine_index = game_engine_king;
	result.universal_variant.health = 1.0f;
	result.universal_variant.lives = 0;
	result.universal_variant.odd_man_out = FALSE;
	result.universal_variant.respawn_time = 300;
	result.universal_variant.respawn_time_growth = 0;
	result.universal_variant.suicide_penalty = 450;
	result.universal_variant.teams = FALSE;
	result.universal_variant.weapon_set = _game_engine_weapons_normal;
	result.game_engine_variant.king.moving_hill = FALSE;

	*variant = result;

	return variant;
}

struct game_variant *build_game_variant_team_king(
	struct game_variant *variant)
{
	struct game_variant result = { 0 };

	SET_FLAG(result.universal_variant.flags, _game_variant_draw_object_in_motion_sensor_bit, TRUE);
	SET_FLAG(result.universal_variant.flags, _game_variant_allow_friendly_navpoints_bit, TRUE);
	SET_FLAG(result.universal_variant.flags, _game_variant_infinite_grenades_bit, FALSE);
	SET_FLAG(result.universal_variant.flags, _game_variant_no_shields_bit, FALSE);
	SET_FLAG(result.universal_variant.flags, _game_variant_always_invisible_bit, FALSE);
	SET_FLAG(result.universal_variant.flags, _game_variant_generic_starting_equipment_bit, FALSE);
	result.universal_variant.score_to_win = 2;
	result.universal_variant.goal_radar = _radar_nav_point;
	result.universal_variant.vehicle_set = _game_engine_vehicles_warthog;
	result.universal_variant.teams = TRUE;
	result.game_engine_variant.king.moving_hill = TRUE;
	result.flags = 1;
	result.game_engine_index = game_engine_king;
	result.universal_variant.health = 1.0f;
	result.universal_variant.lives = 0;
	result.universal_variant.odd_man_out = FALSE;
	result.universal_variant.respawn_time = 300;
	result.universal_variant.respawn_time_growth = 0;
	result.universal_variant.suicide_penalty = 150;
	result.universal_variant.weapon_set = _game_engine_weapons_normal;

	*variant = result;

	return variant;
}

#ifdef HALO_GAME_BROWSER
/* port: Bomb (game_engine_bomb.c): CTF's settings, with the bomb */
struct game_variant *build_game_variant_bomb(
	struct game_variant *variant)
{
	struct game_variant result = { 0 };

	ustrncpy(result.human_readable_game_description, L"Bomb", NUMBEROF(result.human_readable_game_description) - 1);
	result.game_engine_index = game_engine_bomb;
	SET_FLAG(result.universal_variant.flags, _game_variant_draw_object_in_motion_sensor_bit, TRUE);
	SET_FLAG(result.universal_variant.flags, _game_variant_allow_friendly_navpoints_bit, TRUE);
	result.universal_variant.goal_radar = _radar_nav_point;
	result.universal_variant.teams = TRUE;
	result.flags = 1;
	result.universal_variant.health = 1.0f;
	result.universal_variant.respawn_time = 150;
	result.universal_variant.suicide_penalty = 150;
	result.universal_variant.score_to_win = 3;
	result.universal_variant.weapon_set = _game_engine_weapons_normal;
	result.universal_variant.vehicle_set = _game_engine_vehicles_none;
	result.game_engine_variant.bomb.arm_time = 3;
	result.game_engine_variant.bomb.reset_time = 30;
	result.game_engine_variant.bomb.round_time = 0;
	result.game_engine_variant.bomb.flags = FLAG(_bomb_new_round_on_score_bit);
	result.game_engine_variant.bomb.traits = _bomb_traits_none;

	*variant = result;

	return variant;
}

/* port: Grifball, Bomb as the official rules have it, in Halo CE: one hit
kills (its traits: game_engine_traits_default), melee only, no shields,
rounds of three minutes that a goal ends, first to three rounds; respawns
in 3 seconds at your own goal; friendly fire and the motion tracker on
(game_variant_options_default) */
struct game_variant *build_game_variant_grifball(
	struct game_variant *variant)
{
	struct game_variant result = { 0 };

	ustrncpy(result.human_readable_game_description, L"Grifball",
		NUMBEROF(result.human_readable_game_description) - 1);
	result.game_engine_index = game_engine_bomb;
	SET_FLAG(result.universal_variant.flags, _game_variant_draw_object_in_motion_sensor_bit, TRUE);
	SET_FLAG(result.universal_variant.flags, _game_variant_allow_friendly_navpoints_bit, TRUE);
	SET_FLAG(result.universal_variant.flags, _game_variant_no_shields_bit, TRUE);
	result.universal_variant.goal_radar = _radar_nav_point;
	result.universal_variant.teams = TRUE;
	result.flags = 1;
	result.universal_variant.health = 1.0f;
	result.universal_variant.respawn_time = 3 * TICKS_PER_SECOND;
	result.universal_variant.suicide_penalty = 0;
	result.universal_variant.score_to_win = 3;
	result.universal_variant.weapon_set = _game_engine_weapons_no_grenades;
	result.universal_variant.vehicle_set = _game_engine_vehicles_none;
	result.game_engine_variant.bomb.arm_time = 0;
	result.game_engine_variant.bomb.reset_time = 30;
	result.game_engine_variant.bomb.round_time = 180;
	result.game_engine_variant.bomb.flags = FLAG(_bomb_new_round_on_score_bit) | FLAG(_bomb_melee_only_bit);
	result.game_engine_variant.bomb.traits = _bomb_traits_grifball;

	*variant = result;

	return variant;
}

/* port: Open Pitch, Grifball for a big map (Blood Gulch): everyone 175%
fast and the carrier 200%, rounds of five minutes */
struct game_variant *build_game_variant_grifball_open_pitch(
	struct game_variant *variant)
{
	struct game_variant result;

	build_game_variant_grifball(&result);
	csmemset(result.human_readable_game_description, 0, sizeof(result.human_readable_game_description));
	ustrncpy(result.human_readable_game_description, L"Open Pitch",
		NUMBEROF(result.human_readable_game_description) - 1);
	result.game_engine_variant.bomb.round_time = 300;
	result.game_engine_variant.bomb.traits = _bomb_traits_open_pitch;

	*variant = result;

	return variant;
}
#endif

struct game_variant *build_game_variant_slayer_pro(
	struct game_variant *variant)
{
	struct game_variant result = { 0 };

	result.game_engine_index = game_engine_slayer;
	SET_FLAG(result.universal_variant.flags, _game_variant_draw_object_in_motion_sensor_bit, TRUE);
	SET_FLAG(result.universal_variant.flags, _game_variant_allow_friendly_navpoints_bit, TRUE);
	SET_FLAG(result.universal_variant.flags, _game_variant_infinite_grenades_bit, FALSE);
	SET_FLAG(result.universal_variant.flags, _game_variant_no_shields_bit, FALSE);
	SET_FLAG(result.universal_variant.flags, _game_variant_always_invisible_bit, FALSE);
	SET_FLAG(result.universal_variant.flags, _game_variant_generic_starting_equipment_bit, TRUE);
	result.universal_variant.vehicle_set = _game_engine_vehicles_warthog;
	result.game_engine_variant.slayer.no_death_bonus = TRUE;
	result.game_engine_variant.slayer.no_kill_penalty = TRUE;
	result.flags = 1;
	result.universal_variant.goal_radar = _radar_motion_tracker;
	result.universal_variant.health = 1.0f;
	result.universal_variant.lives = 0;
	result.universal_variant.odd_man_out = FALSE;
	result.universal_variant.respawn_time = 0;
	result.universal_variant.respawn_time_growth = 0;
	result.universal_variant.score_to_win = 25;
	result.universal_variant.suicide_penalty = 450;
	result.universal_variant.teams = FALSE;
	result.universal_variant.weapon_set = _game_engine_weapons_normal;
	result.game_engine_variant.slayer.kill_in_order = FALSE;

	*variant = result;

	return variant;
}

struct game_variant *build_game_variant_ctf(
	struct game_variant *variant)
{
	struct game_variant result = { 0 };

	result.game_engine_index = game_engine_ctf;
	SET_FLAG(result.universal_variant.flags, _game_variant_draw_object_in_motion_sensor_bit, TRUE);
	SET_FLAG(result.universal_variant.flags, _game_variant_allow_friendly_navpoints_bit, TRUE);
	SET_FLAG(result.universal_variant.flags, _game_variant_infinite_grenades_bit, FALSE);
	SET_FLAG(result.universal_variant.flags, _game_variant_no_shields_bit, FALSE);
	SET_FLAG(result.universal_variant.flags, _game_variant_always_invisible_bit, FALSE);
	SET_FLAG(result.universal_variant.flags, _game_variant_generic_starting_equipment_bit, FALSE);
	result.universal_variant.goal_radar = _radar_nav_point;
	result.universal_variant.teams = TRUE;
	result.flags = 1;
	result.universal_variant.health = 1.0f;
	result.universal_variant.lives = 0;
	result.universal_variant.odd_man_out = FALSE;
	result.universal_variant.respawn_time = 300;
	result.universal_variant.respawn_time_growth = 0;
	result.universal_variant.score_to_win = 3;
	result.universal_variant.suicide_penalty = 150;
	result.universal_variant.weapon_set = _game_engine_weapons_normal;
	result.universal_variant.vehicle_set = _game_engine_vehicles_warthog;
	result.game_engine_variant.ctf.assault = FALSE;
	result.game_engine_variant.ctf.flag_at_home_to_score = FALSE;
	result.game_engine_variant.ctf.flag_must_reset = FALSE;
	result.game_engine_variant.ctf.reset_on_capture = FALSE;
	result.game_engine_variant.ctf.single_flag_time = 0;

	*variant = result;

	return variant;
}

struct game_variant *build_game_variant_ctf_pro(
	struct game_variant *variant)
{
	struct game_variant result = { 0 };

	result.game_engine_index = game_engine_ctf;
	SET_FLAG(result.universal_variant.flags, _game_variant_draw_object_in_motion_sensor_bit, TRUE);
	SET_FLAG(result.universal_variant.flags, _game_variant_allow_friendly_navpoints_bit, TRUE);
	SET_FLAG(result.universal_variant.flags, _game_variant_infinite_grenades_bit, FALSE);
	SET_FLAG(result.universal_variant.flags, _game_variant_no_shields_bit, FALSE);
	SET_FLAG(result.universal_variant.flags, _game_variant_always_invisible_bit, FALSE);
	SET_FLAG(result.universal_variant.flags, _game_variant_generic_starting_equipment_bit, TRUE);
	result.universal_variant.goal_radar = _radar_nav_point;
	result.universal_variant.teams = TRUE;
	result.game_engine_variant.ctf.flag_at_home_to_score = TRUE;
	result.flags = 1;
	result.universal_variant.health = 1.0f;
	result.universal_variant.lives = 0;
	result.universal_variant.odd_man_out = FALSE;
	result.universal_variant.respawn_time = 300;
	result.universal_variant.respawn_time_growth = 0;
	result.universal_variant.score_to_win = 3;
	result.universal_variant.suicide_penalty = 450;
	result.universal_variant.weapon_set = _game_engine_weapons_normal;
	result.universal_variant.vehicle_set = _game_engine_vehicles_warthog;
	result.game_engine_variant.ctf.assault = FALSE;
	result.game_engine_variant.ctf.flag_must_reset = FALSE;
	result.game_engine_variant.ctf.reset_on_capture = FALSE;
	result.game_engine_variant.ctf.single_flag_time = 0;

	*variant = result;

	return variant;
}

struct game_variant *build_game_variant_invasion(
	struct game_variant *variant)
{
	struct game_variant result = { 0 };

	result.game_engine_index = game_engine_ctf;
	SET_FLAG(result.universal_variant.flags, _game_variant_draw_object_in_motion_sensor_bit, TRUE);
	SET_FLAG(result.universal_variant.flags, _game_variant_allow_friendly_navpoints_bit, TRUE);
	SET_FLAG(result.universal_variant.flags, _game_variant_infinite_grenades_bit, FALSE);
	SET_FLAG(result.universal_variant.flags, _game_variant_no_shields_bit, FALSE);
	SET_FLAG(result.universal_variant.flags, _game_variant_always_invisible_bit, FALSE);
	SET_FLAG(result.universal_variant.flags, _game_variant_generic_starting_equipment_bit, FALSE);
	result.universal_variant.goal_radar = _radar_nav_point;
	result.universal_variant.teams = TRUE;
	result.game_engine_variant.ctf.assault = TRUE;
	result.flags = 1;
	result.universal_variant.health = 1.0f;
	result.universal_variant.lives = 5;
	result.universal_variant.odd_man_out = FALSE;
	result.universal_variant.respawn_time = 0;
	result.universal_variant.respawn_time_growth = 0;
	result.universal_variant.score_to_win = 3;
	result.universal_variant.suicide_penalty = 150;
	result.universal_variant.weapon_set = _game_engine_weapons_normal;
	result.universal_variant.vehicle_set = _game_engine_vehicles_warthog;
	result.game_engine_variant.ctf.flag_at_home_to_score = FALSE;
	result.game_engine_variant.ctf.flag_must_reset = FALSE;
	result.game_engine_variant.ctf.reset_on_capture = FALSE;
	result.game_engine_variant.ctf.single_flag_time = 0;

	*variant = result;

	return variant;
}

struct game_variant *build_game_variant_iron_ctf(
	struct game_variant *variant)
{
	struct game_variant result = { 0 };

	result.game_engine_index = game_engine_ctf;
	SET_FLAG(result.universal_variant.flags, _game_variant_draw_object_in_motion_sensor_bit, TRUE);
	SET_FLAG(result.universal_variant.flags, _game_variant_allow_friendly_navpoints_bit, TRUE);
	SET_FLAG(result.universal_variant.flags, _game_variant_infinite_grenades_bit, FALSE);
	SET_FLAG(result.universal_variant.flags, _game_variant_no_shields_bit, FALSE);
	SET_FLAG(result.universal_variant.flags, _game_variant_always_invisible_bit, FALSE);
	SET_FLAG(result.universal_variant.flags, _game_variant_generic_starting_equipment_bit, FALSE);
	result.universal_variant.goal_radar = _radar_nav_point;
	result.universal_variant.teams = TRUE;
	result.game_engine_variant.ctf.flag_must_reset = TRUE;
	result.flags = 1;
	result.universal_variant.health = 2.0f;
	result.universal_variant.lives = 0;
	result.universal_variant.odd_man_out = FALSE;
	result.universal_variant.respawn_time = 450;
	result.universal_variant.respawn_time_growth = 0;
	result.universal_variant.score_to_win = 3;
	result.universal_variant.suicide_penalty = 150;
	result.universal_variant.weapon_set = _game_engine_weapons_normal;
	result.universal_variant.vehicle_set = _game_engine_vehicles_tank;
	result.game_engine_variant.ctf.assault = FALSE;
	result.game_engine_variant.ctf.flag_at_home_to_score = FALSE;
	result.game_engine_variant.ctf.reset_on_capture = FALSE;
	result.game_engine_variant.ctf.single_flag_time = 0;

	*variant = result;

	return variant;
}

struct game_variant *build_game_variant_race(
	struct game_variant *variant)
{
	struct game_variant result = { 0 };

	SET_FLAG(result.universal_variant.flags, _game_variant_draw_object_in_motion_sensor_bit, TRUE);
	SET_FLAG(result.universal_variant.flags, _game_variant_allow_friendly_navpoints_bit, TRUE);
	SET_FLAG(result.universal_variant.flags, _game_variant_infinite_grenades_bit, FALSE);
	SET_FLAG(result.universal_variant.flags, _game_variant_no_shields_bit, FALSE);
	SET_FLAG(result.universal_variant.flags, _game_variant_always_invisible_bit, FALSE);
	SET_FLAG(result.universal_variant.flags, _game_variant_generic_starting_equipment_bit, FALSE);
	result.universal_variant.goal_radar = _radar_nav_point;
	result.flags = 1;
	result.game_engine_index = game_engine_race;
	result.universal_variant.health = 1.0f;
	result.universal_variant.lives = 0;
	result.universal_variant.odd_man_out = FALSE;
	result.universal_variant.respawn_time = 0;
	result.universal_variant.respawn_time_growth = 0;
	result.universal_variant.score_to_win = 3;
	result.universal_variant.suicide_penalty = 300;
	result.universal_variant.teams = FALSE;
	result.universal_variant.weapon_set = _game_engine_weapons_normal;
	result.universal_variant.vehicle_set = _game_engine_vehicles_warthog;
	result.game_engine_variant.race.race_type = 0;
	result.game_engine_variant.race.team_scoring = 0;

	*variant = result;

	return variant;
}

struct game_variant *build_game_variant_rally(
	struct game_variant *variant)
{
	struct game_variant result = { 0 };

	SET_FLAG(result.universal_variant.flags, _game_variant_draw_object_in_motion_sensor_bit, TRUE);
	SET_FLAG(result.universal_variant.flags, _game_variant_allow_friendly_navpoints_bit, TRUE);
	SET_FLAG(result.universal_variant.flags, _game_variant_infinite_grenades_bit, FALSE);
	SET_FLAG(result.universal_variant.flags, _game_variant_no_shields_bit, FALSE);
	SET_FLAG(result.universal_variant.flags, _game_variant_always_invisible_bit, FALSE);
	SET_FLAG(result.universal_variant.flags, _game_variant_generic_starting_equipment_bit, FALSE);
	result.universal_variant.goal_radar = _radar_nav_point;
	result.universal_variant.vehicle_set = _game_engine_vehicles_warthog;
	result.game_engine_variant.race.race_type = 2;
	result.flags = 1;
	result.game_engine_index = game_engine_race;
	result.universal_variant.health = 1.0f;
	result.universal_variant.lives = 0;
	result.universal_variant.odd_man_out = FALSE;
	result.universal_variant.respawn_time = 0;
	result.universal_variant.respawn_time_growth = 0;
	result.universal_variant.score_to_win = 15;
	result.universal_variant.suicide_penalty = 300;
	result.universal_variant.teams = FALSE;
	result.universal_variant.weapon_set = _game_engine_weapons_normal;
	result.game_engine_variant.race.team_scoring = 0;

	*variant = result;

	return variant;
}

struct game_variant *build_game_variant_team_race(
	struct game_variant *variant)
{
	struct game_variant result = { 0 };

	SET_FLAG(result.universal_variant.flags, _game_variant_draw_object_in_motion_sensor_bit, TRUE);
	SET_FLAG(result.universal_variant.flags, _game_variant_allow_friendly_navpoints_bit, TRUE);
	SET_FLAG(result.universal_variant.flags, _game_variant_infinite_grenades_bit, FALSE);
	SET_FLAG(result.universal_variant.flags, _game_variant_no_shields_bit, FALSE);
	SET_FLAG(result.universal_variant.flags, _game_variant_always_invisible_bit, FALSE);
	SET_FLAG(result.universal_variant.flags, _game_variant_generic_starting_equipment_bit, FALSE);
	result.universal_variant.goal_radar = _radar_nav_point;
	result.universal_variant.teams = TRUE;
	result.flags = 1;
	result.game_engine_index = game_engine_race;
	result.universal_variant.health = 1.0f;
	result.universal_variant.lives = 0;
	result.universal_variant.odd_man_out = FALSE;
	result.universal_variant.respawn_time = 0;
	result.universal_variant.respawn_time_growth = 0;
	result.universal_variant.score_to_win = 3;
	result.universal_variant.suicide_penalty = 300;
	result.universal_variant.weapon_set = _game_engine_weapons_normal;
	result.universal_variant.vehicle_set = _game_engine_vehicles_warthog;
	result.game_engine_variant.race.race_type = 0;
	result.game_engine_variant.race.team_scoring = 0;

	*variant = result;

	return variant;
}

struct game_variant *build_game_variant_team_rally(
	struct game_variant *variant)
{
	struct game_variant result = { 0 };

	result.game_engine_index = game_engine_race;
	SET_FLAG(result.universal_variant.flags, _game_variant_draw_object_in_motion_sensor_bit, TRUE);
	SET_FLAG(result.universal_variant.flags, _game_variant_allow_friendly_navpoints_bit, TRUE);
	SET_FLAG(result.universal_variant.flags, _game_variant_infinite_grenades_bit, FALSE);
	SET_FLAG(result.universal_variant.flags, _game_variant_no_shields_bit, FALSE);
	SET_FLAG(result.universal_variant.flags, _game_variant_always_invisible_bit, FALSE);
	SET_FLAG(result.universal_variant.flags, _game_variant_generic_starting_equipment_bit, FALSE);
	result.universal_variant.goal_radar = _radar_nav_point;
	result.universal_variant.score_to_win = 5;
	result.universal_variant.teams = TRUE;
	result.universal_variant.vehicle_set = _game_engine_vehicles_warthog;
	result.flags = 1;
	result.game_engine_variant.race.race_type = 2;
	result.universal_variant.health = 1.0f;
	result.universal_variant.lives = 0;
	result.universal_variant.odd_man_out = FALSE;
	result.universal_variant.respawn_time = 0;
	result.universal_variant.respawn_time_growth = 0;
	result.universal_variant.suicide_penalty = 300;
	result.universal_variant.weapon_set = _game_engine_weapons_normal;
	result.game_engine_variant.race.team_scoring = 0;

	*variant = result;

	return variant;
}

long postgame_statistic_get_rating(
	long player_index,
	enum postgame_statistic statistic,
	boolean inverse)
{
	struct statistic_buffer statistic_buffer[MULTIPLAYER_MAXIMUM_PLAYERS];
	long player_count = 0;
	long rating;
	long statistic_index;

	player_count = populate_statistic_buffer(statistic_buffer, statistic, inverse);
	rating = 0;
	if (statistic_buffer[0].player_index != player_index)
	{
		for (statistic_index = 1; statistic_index < player_count; statistic_index++)
		{
			if (statistic_buffer[statistic_index - 1].score != statistic_buffer[statistic_index].score)
				rating++;

			if (statistic_buffer[statistic_index].player_index == player_index)
				break;
		}
	}

	return rating;
}

long game_engine_did_player_win(
	long player_index)
{
	long result = 0;

	if (game_engine)
	{
		if (game_engine->did_player_win)
			result = game_engine->did_player_win(player_index);
		else
			result = game_engine_did_player_win_default(player_index);
	}

	return result;
}

boolean multiple_teams_alive(
	void)
{
	extern int g_forge_session_enabled; /* AE hook */
	boolean result = FALSE;

	if (g_forge_session_enabled || players_in_game() <= 1) /* AE hook */
		return TRUE;
	else
	{
		struct data_iterator iterator;
		struct player_datum *player;
		long team_index = NONE;

		data_iterator_new(&iterator, player_data);
		player = (struct player_datum *)data_iterator_next(&iterator);
		while (player)
		{
			if ((!player->quit_out_of_game || ae_lan_bots_left_player(iterator.datum_index)) && /* AE hook */
				(player->unit_index != NONE ||
					(!game_engine_player_is_odd_man_out(iterator.datum_index) &&
						!game_engine_player_is_out_of_lives(
							iterator.datum_index))))
			{
				match_assert(
					"c:\\halo\\SOURCE\\game\\game_engine.c",
					0x1BE,
					player->team_index != NONE);

				if (player->team_index != team_index)
				{
					if (team_index != NONE)
					{
						result = TRUE;
						break;
					}

					team_index = player->team_index;
				}
			}

			player = (struct player_datum *)data_iterator_next(&iterator);
		}
	}

	return result;
}

boolean team_has_players(
	long team_index)
{
	boolean result = FALSE;

	if (players_in_game() <= 1)
	{
		result = TRUE;
		goto done;
	}
	else
	{
		struct data_iterator iterator;
		struct player_datum *player;

		data_iterator_new(&iterator, player_data);
		player = (struct player_datum *)data_iterator_next(&iterator);
		while (player)
		{
			if ((!player->quit_out_of_game || ae_lan_bots_left_player(iterator.datum_index)) && /* AE hook */
				(player->unit_index != NONE ||
					(!game_engine_player_is_odd_man_out(iterator.datum_index) &&
						!game_engine_player_is_out_of_lives(
							iterator.datum_index))))
			{
				match_assert(
					"c:\\halo\\SOURCE\\game\\game_engine.c",
					0x1F7,
					player->team_index != NONE);

				/* Preserve the retail first-eligible-player behavior. */
				if (player->team_index == team_index)
					result = TRUE;

				break;
			}

			player = (struct player_datum *)data_iterator_next(&iterator);
		}
	}

done:
	return result;
}

long game_engine_did_player_win_default(
	long player_index)
{
	long result = 0;

	/* port: firefight has no winning team */
	if (!firefight_active() && global_variant.universal_variant.teams)
	{
		long team0_score = game_engine_get_team_score(0);
		long team1_score = game_engine_get_team_score(1);
		long winning_team_index;
		struct player_datum *player = player_get(player_index);

		if (multiple_teams_alive())
			winning_team_index = team0_score == team1_score ? NONE : (team0_score > team1_score ? 0 : 1);
		else
			winning_team_index = team_has_players(0) ? 0 : 1;

		if (winning_team_index == NONE)
			result = NONE;
		else if (player->team_index == winning_team_index)
			result = TRUE;
		else
			result = FALSE;
	}
	else
	{
		struct statistic_buffer entry;

		entry = game_engine_get_player_place(player_index);
		if (is_place_tied(&entry) &&
			!place_get_position(&entry))
			result = NONE;
		else if (!place_get_position(&entry))
			result = TRUE;
		else
			result = FALSE;
	}

	return result;
}

static long game_engine_get_type(
	void)
{
	long game_engine_type = NONE;

	if (game_engine)
		game_engine_type = game_engine->type;

	return game_engine_type;
}

/* port: whether a scenario entry's four game types include this game's
(as the item spawns and starting locations test them) */
boolean game_engine_matches_game_type(
	short const *game_types)
{
	return match_game_type(game_engine_get_type(), 4, game_types);
}

struct game_variant *game_engine_get_variant(
	void)
{
	return &global_variant;
}

struct game_variant *game_engine_get_variant_by_name(
	struct game_variant *variant,
	char const *name)
{
	struct game_variant temporary;
	struct game_variant result;

	csmemset(&result, 0, sizeof(result));

	if (csstrcmp(name, "race") == 0)
		result = *build_game_variant_race(&temporary);
	else if (csstrcmp(name, "team_race") == 0)
		result = *build_game_variant_team_race(&temporary);
	else if (csstrcmp(name, "rally") == 0)
		result = *build_game_variant_rally(&temporary);
	else if (csstrcmp(name, "slayer") == 0)
		result = *build_game_variant_slayer(&temporary);
	else if (csstrcmp(name, "team_slayer") == 0)
		result = *build_game_variant_team_slayer(&temporary);
	else if (csstrcmp(name, "elimination") == 0)
		result = *build_game_variant_elimination(&temporary);
	else if (csstrcmp(name, "stalker") == 0)
		result = *build_game_variant_stalker(&temporary);
	else if (csstrcmp(name, "team_oddball") == 0)
		result = *build_game_variant_team_oddball(&temporary);
	else if (csstrcmp(name, "accumulation") == 0)
		result = *build_game_variant_accumulation(&temporary);
	else if (csstrcmp(name, "oddball") == 0)
		result = *build_game_variant_oddball(&temporary);
	else if (csstrcmp(name, "ctf") == 0)
		result = *build_game_variant_ctf(&temporary);
	else if (csstrcmp(name, "ironctf") == 0)
		result = *build_game_variant_iron_ctf(&temporary);
	/* port: firefight */
	else if (firefight_get_variant_by_name(&temporary, name))
		result = temporary;
	else if (csstrcmp(name, "king") == 0)
		result = *build_game_variant_king(&temporary);
	else if (csstrcmp(name, "team_king") == 0)
		result = *build_game_variant_team_king(&temporary);
#ifdef HALO_GAME_BROWSER
	else if (csstrcmp(name, "bomb") == 0)
		result = *build_game_variant_bomb(&temporary);
	else if (csstrcmp(name, "grifball") == 0)
		result = *build_game_variant_grifball(&temporary);
	else if (csstrcmp(name, "grifball_open_pitch") == 0)
		result = *build_game_variant_grifball_open_pitch(&temporary);
#endif

	*variant = result;

	return variant;
}

boolean game_engine_get_goal_in_use(
	short goal_index)
{
	return global_goal[goal_index].in_use;
}

real_point3d *game_engine_get_goal_position(
	real_point3d *position,
	short index)
{
	match_assert(
		"c:\\halo\\SOURCE\\game\\game_engine.c",
		0xFE2,
		global_goal[index].in_use);
	*position = global_goal[index].position;

	return position;
}

void game_engine_set_goal_position(
	short goal_index,
	real_point3d const *position,
	real height,
	char const *name,
	long player_index,
	short team_index,
	long ignore_player_index)
{
	/* port: a goal of the table only */
	if (!VALID_INDEX(goal_index, NUMBEROF(global_goal)))
		return;
	global_goal[goal_index].ignore_player_index = ignore_player_index;
	global_goal[goal_index].nav_index = find_nav_point(name);
	global_goal[goal_index].in_use = TRUE;
	global_goal[goal_index].position = *position;
	global_goal[goal_index].team_index = team_index;
	global_goal[goal_index].position.z += height + 0.63f;
	global_goal[goal_index].player_index = player_index;

	return;
}

boolean game_engine_man_out(
	long player_index)
{
	struct player_datum *player = player_get(player_index);
	boolean man_out = player->quit_out_of_game ||
		game_engine_player_is_out_of_lives(player_index) ||
		game_engine_player_is_odd_man_out(player_index);

	return man_out;
}

/* port: whether units wear their team's color. Not in a campaign, which has
no engine, and where global_variant is still the last multiplayer game's: its
teams painted the Chief red or blue (2026-12-13). Nor in Firefight, which uses
each player's profile armor color */
static boolean game_engine_team_colors(
	void)
{
	return game_engine_running() && !firefight_active() && global_variant.universal_variant.teams;
}

/* port: the armor color index a player's unit wears outside team games: its
profile's for a local player (firefight and campaign too), else the one the
network gave it; NONE (a new or default profile's: no color chosen) or any
index past the table when there is none */
static long game_engine_player_color_index(
	struct player_datum *player)
{
	long color_index = player->network_player_data.primary_color_index;
	struct player_profile profile;

	if (player->local_player_index != NONE &&
		player->local_player_index < MAXIMUM_NUMBER_OF_LOCAL_PLAYERS &&
		(game_connection() == _game_connection_local || color_index < 0 || color_index >= (long)player_profile_number_of_available_primary_colors()))
	{
		long prof_idx = player_ui_get_active_player_profile_index(player->local_player_index);
		if (prof_idx == NONE && player->local_player_index == 0)
			prof_idx = player_ui_get_player1_last_used_profile_index();
		if (prof_idx != NONE && player_profile_get(prof_idx, &profile))
			color_index = profile.primary_color_index;
	}

	if (debug_player_color != NONE)
		color_index = debug_player_color;
	return color_index;
}

/* port: whether the player has a color of its own for its unit (a team's, a
chosen armor color, Floodfection's green); with none, a campaign's or
Firefight's unit keeps its tag's color: the Chief green, not the color table's
first, white (a new or default profile on Android, 2026-12-08) */
boolean game_engine_player_has_change_color(
	long player_index)
{
	struct player_datum *player = player_get(player_index);
	long color_index;
	real_rgb_color probe;

	if (game_engine_team_colors())
		return TRUE;
	/* (Video Setup's CAMPAIGN ARMOR at STOCK: the Chief's green, in a campaign
	of this machine's own; a network co-op game's tells its players apart) */
	if (!game_engine_running() && game_connection() == _game_connection_local &&
		!config_boolean("game.campaign_armor_color"))
		return FALSE;
	color_index = game_engine_player_color_index(player);
	if (color_index >= 0 && color_index < (long)player_profile_number_of_available_primary_colors())
		return TRUE;
	probe.red = probe.green = probe.blue = -1.0f;
	infection_change_color(player_index, &probe);
	return probe.red != -1.0f || probe.green != -1.0f || probe.blue != -1.0f;
}

real_rgb_color *game_engine_player_get_change_color(
	real_rgb_color *change_color,
	long player_index)
{
	struct player_datum *player = player_get(player_index);
	real_rgb_color result;

	if (game_engine_team_colors())
	{
		if (player->team_index == 0)
			result = *global_real_rgb_red;
		else
			result = *global_real_rgb_blue;
	}
	else
	{
		result = player_profile_get_rgb_color(game_engine_player_color_index(player));
	}
	/* port: Floodfection's zombies are green (port/linux/game/infection.c) */
	infection_change_color(player_index, &result);

	*change_color = result;

	return change_color;
}

boolean game_engine_has_teams(
	void)
{
	boolean has_teams = FALSE;

	if (game_engine)
		has_teams = global_variant.universal_variant.teams;

	return has_teams;
}

boolean game_engine_allow_pause(
	void)
{
	return game_engine_globals.postgame_state==game_engine_mode_active;
}

boolean game_engine_allow_dynamic_lighting(
	void)
{
	boolean allow_dynamic_lighting = TRUE;

	if (game_engine)
		allow_dynamic_lighting = !TEST_FLAG(game_engine_globals.flags, _game_engine_disable_dynamic_light_bit);

	return allow_dynamic_lighting;
}

boolean game_engine_allow_integrated_lights(
	long object_index)
{
	boolean allow_integrated_lights = TRUE;

	if (game_engine)
		allow_integrated_lights = !TEST_FLAG(game_engine_globals.flags, _game_engine_disable_integrated_lights_bit);

	return allow_integrated_lights;
}

void game_engine_variant_cleanup(
	struct game_variant *variant)
{
	struct game_variant original = *variant;

	variant->human_readable_game_description[NUMBEROF(variant->human_readable_game_description) - 1] = 0;
	/* port: the CTF/Slayer game type of an earlier build (10) is capture the
	flag with Kills Score on (game_engine_ctf.c) */
	if (variant->game_engine_index == 10)
	{
		variant->game_engine_index = game_engine_ctf;
		variant->game_engine_variant.ctf.kills_score = TRUE;
	}
#ifdef HALO_GAME_BROWSER
	/* port: and Bomb (game_engine_bomb.c), which only the builds with Delta
	Peer have */
	variant->game_engine_index = PIN(variant->game_engine_index, 1, game_engine_firefight);
#else
	variant->game_engine_index = PIN(variant->game_engine_index, 1, 5);
#endif
	variant->game_engine_index = firefight_engine_index_kept(variant->game_engine_index); /* AE hook */
	variant->universal_variant.teams = !!variant->universal_variant.teams;
	variant->universal_variant.odd_man_out = !!variant->universal_variant.odd_man_out;
	variant->universal_variant.respawn_time_growth = MAX(variant->universal_variant.respawn_time_growth, 0);
	variant->universal_variant.respawn_time = MAX(variant->universal_variant.respawn_time, 0);
	variant->universal_variant.suicide_penalty = MAX(variant->universal_variant.suicide_penalty, 0);
	variant->universal_variant.lives = MAX(variant->universal_variant.lives, 0);
	/* port: a NaN passes no comparison, so PIN keeps it */
	if (!(variant->universal_variant.health == variant->universal_variant.health))
		variant->universal_variant.health = 1.0f;
	variant->universal_variant.health = PIN(variant->universal_variant.health, 0.25f, 4.0f);
	variant->universal_variant.weapon_set = PIN(variant->universal_variant.weapon_set, 0, NUMBER_OF_GAME_ENGINE_WEAPON_SETS - 1);
	variant->universal_variant.vehicle_set = PIN(variant->universal_variant.vehicle_set, 0, NUMBER_OF_GAME_ENGINE_VEHICLE_SETS - 1);

	switch (variant->game_engine_index)
	{
	case game_engine_ctf:
		variant->game_engine_variant.ctf.assault = !!variant->game_engine_variant.ctf.assault;
		variant->game_engine_variant.ctf.reset_on_capture = !!variant->game_engine_variant.ctf.reset_on_capture;
		variant->game_engine_variant.ctf.flag_must_reset = !!variant->game_engine_variant.ctf.flag_must_reset;
		variant->universal_variant.teams = TRUE;
		variant->game_engine_variant.ctf.flag_at_home_to_score = !!variant->game_engine_variant.ctf.flag_at_home_to_score;
		variant->game_engine_variant.ctf.single_flag_time = FLOOR(variant->game_engine_variant.ctf.single_flag_time, 0);
		/* port: Kills Score, and a capture's points (25 where none are kept:
		a gametype of a build without them) */
		variant->game_engine_variant.ctf.kills_score = !!variant->game_engine_variant.ctf.kills_score;
		if (variant->game_engine_variant.ctf.points_per_capture <= 0)
			variant->game_engine_variant.ctf.points_per_capture = 25;
		variant->game_engine_variant.ctf.points_per_capture =
			PIN(variant->game_engine_variant.ctf.points_per_capture, 1, 100);
		break;

	case game_engine_slayer:
		variant->game_engine_variant.slayer.no_death_bonus = !!variant->game_engine_variant.slayer.no_death_bonus;
		variant->game_engine_variant.slayer.no_kill_penalty = !!variant->game_engine_variant.slayer.no_kill_penalty;
		variant->game_engine_variant.slayer.kill_in_order = !!variant->game_engine_variant.slayer.kill_in_order;
		break;

	case game_engine_king:
		/* port: Multi-Hill's hills at once: 2 to 5, else none */
		if (variant->game_engine_variant.king.multi_hill < 2 || variant->game_engine_variant.king.multi_hill > 5)
			variant->game_engine_variant.king.multi_hill = 0;
		break;

	case game_engine_oddball:
		/* port: the balls' arrays and goals hold no more */
		variant->game_engine_variant.oddball.ball_spawn_count =
			PIN(variant->game_engine_variant.oddball.ball_spawn_count, 0, MAXIMUM_ODDBALLS);
		break;

	case game_engine_firefight:
		firefight_variant_cleanup(variant);
		break;

#ifdef HALO_GAME_BROWSER
	case game_engine_bomb:
		/* (a team game: its goals are the teams') */
		variant->universal_variant.teams = TRUE;
		variant->game_engine_variant.bomb.arm_time = PIN(variant->game_engine_variant.bomb.arm_time, 0, 60);
		variant->game_engine_variant.bomb.reset_time = PIN(variant->game_engine_variant.bomb.reset_time, 0, 600);
		variant->game_engine_variant.bomb.round_time = PIN(variant->game_engine_variant.bomb.round_time, 0, 3600);
		variant->game_engine_variant.bomb.flags &= FLAG(_bomb_new_round_on_score_bit) | FLAG(_bomb_melee_only_bit) | AE_BOMB_SND_FLAG | AE_BOMB_SND_DROP_FLAG; /* AE hook */
		if (variant->game_engine_variant.bomb.traits >= NUMBER_OF_BOMB_TRAITS)
			variant->game_engine_variant.bomb.traits = _bomb_traits_none;
		csmemset(variant->game_engine_variant.bomb.pad, 0, sizeof(variant->game_engine_variant.bomb.pad));
		break;
#endif
	}

	if (csmemcmp(&original, variant, sizeof(original)) != 0)
	{
		struct game_variant cleaned;

		csmemcpy(&cleaned, &original, sizeof(cleaned));
		csmemcpy(&cleaned, variant, sizeof(cleaned));
		error(
			_error_silent,
			"NETGAME CODE FAILURE: game_engine_variant_cleanup changed the variant");
	}

	return;
}

/* port: NHE MODE's vehicle set this map (game_engine_apply_nhe_mode): on
Halo 1: NHE's map with a mode other than BY VEHICLES, the mode's set, both
teams'; NONE: the gametype's own sets. Each machine works it out the same
from the variant and the map: nothing saved or sent changes */
static long game_engine_nhe_vehicle_set = NONE;

/* port: the vehicle set a mode is on NHE's maps (NHE's README: the set
picks the mode) */
static long game_engine_nhe_mode_vehicle_set(
	short mode)
{
	switch (mode)
	{
	case _nhe_mode_vanilla: return _game_engine_vehicles_none;
	case _nhe_mode_timer_only: return _game_engine_vehicles_ghost;
	case _nhe_mode_nhe_and_timer: return _game_engine_vehicles_warthog;
	case _nhe_mode_nhe_and_powerups: return _game_engine_vehicles_tank;
	case _nhe_mode_training: return _game_engine_vehicles_default;
	}
	return NONE;
}

/* port: the vehicle set the game plays by: NHE MODE's on NHE's maps, else
the variant's */
long game_engine_effective_vehicle_set(
	void)
{
	return game_engine_nhe_vehicle_set != NONE ? game_engine_nhe_vehicle_set :
		global_variant.universal_variant.vehicle_set;
}

/* port: a team's vehicle set the game plays by (red 0, blue 1): NHE MODE's
on NHE's maps, else the PC options' */
byte game_engine_effective_team_vehicle_set(
	short side)
{
	return game_engine_nhe_vehicle_set != NONE ? (byte)game_engine_nhe_vehicle_set :
		game_variant_options_get()->vehicle_set[side ? 1 : 0];
}

/* port: NHE MODE applied for this map, once its scripts are known
(hs_scenario_is_nhe: game.c, before the map's objects are placed) */
void game_engine_apply_nhe_mode(
	void)
{
	short mode;

	game_engine_nhe_vehicle_set = NONE;
	if (!game_engine)
		return;
	mode = game_engine_nhe_mode();
	if (hs_scenario_is_nhe() && mode != _nhe_mode_by_vehicles)
	{
		game_engine_nhe_vehicle_set = game_engine_nhe_mode_vehicle_set(mode);
		error(_error_silent, "vehicle set %ld (NHE MODE %s)", game_engine_nhe_vehicle_set,
			game_variant_nhe_mode_name((byte)mode));
	}
	else
	{
		error(_error_silent, "vehicle set %ld (the gametype's%s)", global_variant.universal_variant.vehicle_set,
			hs_scenario_is_nhe() ? ", NHE MODE by vehicles" : mode != _nhe_mode_by_vehicles ?
				"; NHE MODE only on Halo 1: NHE's maps" : "");
	}
}

/* port: the vehicles the map placed, in the log (after objects_place) */
void game_engine_log_vehicles_placed(
	void)
{
	struct object_iterator iterator;
	long count = 0;

	if (!game_engine)
		return;
	object_iterator_new(&iterator, _object_mask_vehicle, 0);
	while (object_iterator_next(&iterator))
		count++;
	error(_error_silent, "vehicles placed: %ld", count);
	ae_vehicle_sides_log_placed(); /* AE hook */
}

/* port: one of the globals' three multiplayer vehicles (0 warthog, 1 ghost,
2 scorpion), or NONE for one the map's globals lack: a Custom Edition map's
may have fewer, which the original read past the end of */
static long game_engine_multiplayer_vehicle(
	long index)
{
	struct game_globals *game_globals = scenario_get_game_globals();
	struct game_globals_multiplayer_information *information;

	if (game_globals->multiplayer_information.count <= 0)
		return NONE;
	information = TAG_BLOCK_GET_ELEMENT(
		&game_globals->multiplayer_information,
		0,
		struct game_globals_multiplayer_information);
	if (index >= information->vehicles.count)
		return NONE;
	return TAG_BLOCK_GET_ELEMENT(&information->vehicles, index, struct game_globals_vehicle)->vehicle.index;
}

static void game_engine_predict_multiplayer_vehicle(
	long index)
{
	long definition_index = game_engine_multiplayer_vehicle(index);

	if (definition_index != NONE)
		object_definition_predict(definition_index);
}

static void game_engine_predict_resources(
	void)
{
	long weapon_indices[10];
	long weapon_index;

	/* port: the vehicle set the game plays by (NHE MODE's on NHE's maps); a
	vehicle the map's globals lack is not predicted
	(game_engine_multiplayer_vehicle) */
	switch (game_engine_effective_vehicle_set())
	{
	case _game_engine_vehicles_warthog:
		game_engine_predict_multiplayer_vehicle(0);
		break;

	case _game_engine_vehicles_ghost:
		game_engine_predict_multiplayer_vehicle(1);
		break;

	case _game_engine_vehicles_tank:
		game_engine_predict_multiplayer_vehicle(2);
		break;

	default:
		game_engine_predict_multiplayer_vehicle(0);
		game_engine_predict_multiplayer_vehicle(1);
		game_engine_predict_multiplayer_vehicle(2);
		break;
	}

	object_definition_predict(list_index_to_weapon_definition_index(_weapon_list_frag_grenade));
	object_definition_predict(list_index_to_weapon_definition_index(_weapon_list_plasma_grenade));

	/* port: (and Infection's zombies' skull, and Headhunter's skulls) */
	if (global_variant.game_engine_index == game_engine_oddball ||
		game_modes_variant_mode(&global_variant, game_variant_options_get()) == _game_mode_infection ||
		game_modes_variant_mode(&global_variant, game_variant_options_get()) == _game_mode_headhunter)
	{
		object_definition_predict(list_index_to_weapon_definition_index(_weapon_list_ball));
	}
#ifdef HALO_GAME_BROWSER
	/* port: Bomb's bomb is the ball */
	if (global_variant.game_engine_index == game_engine_bomb)
		object_definition_predict(list_index_to_weapon_definition_index(_weapon_list_ball));
#endif

	if (global_variant.game_engine_index == game_engine_ctf)
		object_definition_predict(list_index_to_weapon_definition_index(_weapon_list_flag));

	/* port: weapon pack: each named weapon (by its cache id), as the map's weapons below, where the gametype names it and
	it was added to this map (no definition otherwise: nothing predicted) */
	ae_weapon_ids_predict_named(); /* AE hook */

	weapon_indices[0] = list_index_to_weapon_definition_index(0);
	weapon_indices[1] = list_index_to_weapon_definition_index(1);
	weapon_indices[2] = list_index_to_weapon_definition_index(2);
	weapon_indices[3] = list_index_to_weapon_definition_index(3);
	weapon_indices[4] = list_index_to_weapon_definition_index(4);
	weapon_indices[5] = list_index_to_weapon_definition_index(5);
	weapon_indices[6] = list_index_to_weapon_definition_index(6);
	weapon_indices[7] = list_index_to_weapon_definition_index(7);
	weapon_indices[8] = list_index_to_weapon_definition_index(8);
	weapon_indices[9] = list_index_to_weapon_definition_index(9);

	for (weapon_index = 0; weapon_index < 10; weapon_index++)
	{
		object_definition_predict(
			game_engine_remap_weapon(weapon_indices[weapon_index]));
	}

	return;
}

void game_engine_initialize(
	struct game_variant *variant)
{
	csmemset(&game_engine_globals, 0, sizeof(game_engine_globals));
	/* port: back to the report's screen, a press from before it not counted */
	game_engine_postgame_page = _game_engine_postgame_page_report;
	game_engine_postgame_xp_wanted = NONE;
	game_engine_postgame_button_held = TRUE;
	game_engine_globals.postgame_state = game_engine_mode_active;

	if (variant && variant->game_engine_index)
	{
		global_variant = *variant;
		game_engine_variant_cleanup(&global_variant);
		/* port: the cleaned variant's (the one given may be any number) */
		game_engine = game_engines[global_variant.game_engine_index];
		/* port: an OpenCE gametype's mode's (port/linux/game/game_modes.c) */
		game_engine = game_modes_engine(game_engine);
	}
	/* port: a game of no engine (campaign, co-op) plays no variant: the last
	match's stayed here, and what asks game_engine_get_variant outside the
	engine (Forge's forge_level_is_session) took a campaign level after a
	Forge game for a Forge one. As at startup, then */
	else
	{
		csmemset(&global_variant, 0, sizeof(global_variant));
	}

	return;
}

void game_engine_initialize_for_new_map(
	void)
{
	if (game_engine)
	{
		if (ae_mode_guard_new_map(&global_variant)) game_engine = game_engines[global_variant.game_engine_index]; /* AE hook */
		game_engine_verify_current_map();
		game_engine_intialize_queued_sounds();
		csmemset(global_goal, 0, sizeof(global_goal));
		game_engine_globals.next_team_index = 0;
		csmemset(game_engine_betrayal_penalty, 0, sizeof(game_engine_betrayal_penalty));
		game_engine_vehicle_home_count = NONE;
		/* port: (NHE MODE's set is applied once the map's scripts are known) */
		game_engine_nhe_vehicle_set = NONE;
		/* port: (LINE OF SIGHT's objective: nothing seen yet) */
		game_engine_goals_in_sight_reset();
		timeout_for_endgame_sound = 0;
		game_engine_network_state_read = FALSE;

		if (game_engine->initialize_for_new_map &&
			!game_engine->initialize_for_new_map())
		{
			error(
				_error_silent,
				"failed to initialize custome game engine for new map, reverting to default game engine");

			if (game_engine)
			{
				if (game_engine->dispose)
					game_engine->dispose();

				game_engine = NULL;
			}
		}

		game_engine_predict_resources();
	}

	/* port: the netgame equipment's spawns for the item timers, now that
	the map and the game variant are known, and the callouts' voice */
	item_timers_map_begin();
	callouts_map_begin();
	ae_medals_new_map(); /* AE hook */
	ae_killfeed_new_map(); /* AE hook */
	ae_spawn_modern_new_map(); /* AE hook */
	ae_shield_fx_new_map(); /* AE hook */
	ae_dev_cmd_new_game(); /* AE hook */
	/* port: TRAINING's spawn heat starts over (spawn_heat.c) */
	spawn_heat_initialize_for_new_map();

	return;
}

/* port: appends to a log line, cut short when it is full */
static void game_engine_log_append(
	char *line,
	size_t size,
	char const *format,
	...)
{
	size_t length = strlen(line);
	va_list arguments;

	if (length + 1 >= size)
		return;
	va_start(arguments, format);
	vsnprintf(line + length, size - length, format, arguments);
	va_end(arguments);
	line[size - 1] = 0;

	return;
}

/* port: "N ticks (S s)", so 225 ticks shows as 7.5 s */
static char const *game_engine_log_ticks(
	char *string,
	size_t size,
	long ticks)
{
	_snprintf(string, size - 1, "%ld ticks (%g s)", ticks, (double)ticks / TICKS_PER_SECOND);
	string[size - 1] = 0;

	return string;
}

/* port: a vehicle set's name (universal_variant's, a team's PC option's) */
static char const *game_engine_log_vehicle_set(
	long vehicle_set)
{
	static char const *const vehicle_sets[] = { "default", "none", "warthogs", "ghosts", "scorpions" };

	if (vehicle_set == VARIANT_VEHICLE_SET_CUSTOM)
		return "custom";
	if (vehicle_set == VARIANT_VEHICLE_SET_PC)
		return "pc";
	return vehicle_set >= 0 && vehicle_set < (long)NUMBEROF(vehicle_sets) ? vehicle_sets[vehicle_set] : "?";
}

/* port: a custom loadout's weapon's name (game_engine.h's _loadout_weapon_*) */
static char const *game_engine_log_loadout_weapon(
	byte weapon)
{
	static char const *const weapons[] =
	{
		"none", "random", "assault rifle", "pistol", "shotgun", "sniper rifle", "rocket launcher",
		"plasma pistol", "plasma rifle", "needler"
	};

	return weapon < NUMBEROF(weapons) ? weapons[weapon] : ae_map_loadout_weapon_name(weapon); /* AE hook */
}

/* port: whether this game's first spawned player's weapons and grenades
are in the log (game_engine_postspawn_player_update); a new map's game logs
them again */
static boolean game_engine_first_spawn_logged = FALSE;

/* port: the rules this game plays by, in the log (the gametype's port
options and starting equipment, its time limit, its vehicle set: Halo 1:
NHE's mode; and the variant's own rules: score, respawn, the weapon set,
the PC options, the game engine's options). After the scripts are set up
for the new map (game.c), so that hs_scenario_is_nhe is this map's */
void game_engine_log_rules(
	void)
{
	game_engine_first_spawn_logged = FALSE;
	ae_player_settings_game_start(); /* AE hook */
	ae_mouse_log_settings(); /* AE hook */
	ae_zoom_log_settings(); /* AE hook */
	ae_silent_log_rules(); /* AE hook */
	ae_hit_feedback_log_rules(); /* AE hook */
	if (game_engine)
	{
		static char const *const engines[] = { "none", "ctf", "slayer", "oddball", "king", "race", "bomb", "firefight", "stub" };
		static char const *const friendly_fire[] = { "on", "off", "shields only", "explosives only" };
		static char const *const radar_players[] = { "all", "friends", "none", "enemies" }; /* AE hook */
		static char const *const goal_radar[] = { "motion tracker", "nav points", "none" };
		static char const *const weapon_sets[] =
		{
			"normal", "pistols", "assault rifles", "plasma", "sniping", "no sniping", "rocket launchers",
			"shotguns", "short range", "human", "no grenades", "covenant", "classic", "heavy"
		};
		static char const *const speeds[] = { "slow", "normal", "faster" };
		static char const *const traits[] = { "none", "invisible", "extra damage", "damage resistant" };
		static char const *const ball_types[] = { "normal", "magic", "terminator" };
		static char const *const race_types[] = { "normal", "any order", "rally" };
		static char const *const team_scoring[] = { "minimum", "maximum", "sum" };
		struct universal_variant const *universal = &global_variant.universal_variant;
		union game_engine_variant const *engine_variant = &global_variant.game_engine_variant;
		struct game_variant_options const *options = game_variant_options_get();
		unsigned long flags = universal->flags;
		long time_limit = options->time_limit;
		long engine = global_variant.game_engine_index;
		char time_limit_string[32];
		char respawn[48];
		char suicide[48];
		char line[896]; /* (under error()'s 1024, with room for its time stamp) */

		if (time_limit > 0)
			_snprintf(time_limit_string, sizeof(time_limit_string) - 1, "%ld min", time_limit);
		else
			_snprintf(time_limit_string, sizeof(time_limit_string) - 1, "none");
		time_limit_string[sizeof(time_limit_string) - 1] = 0;
		line[0] = 0;
		game_engine_log_append(line, sizeof(line), "game rules: health %s, fall damage %s, starting equipment %s, "
			"vehicle set %ld, time limit %s, timers %s, training %s, no spread %s, pre-game countdown %s, practice %s",
			game_variant_health_style_name(flags),
			TEST_FLAG(flags, _game_variant_no_falling_damage_bit) ? "off" : "on",
			TEST_FLAG(flags, _game_variant_generic_starting_equipment_bit) ? "generic" : "the map's",
			universal->vehicle_set,
			time_limit_string,
			game_variant_timers_name(flags),
			TEST_FLAG(flags, _game_variant_training_bit) ? "on" : "off",
			game_variant_no_spread_name(flags),
			!TEST_FLAG(flags, _game_variant_pregame_countdown_bit) ? "off" :
				hs_scenario_is_nhe() ? "on (Halo 1: NHE's map: its scripts')" : "on",
			TEST_FLAG(flags, _game_variant_practice_bit) ? "on" : "off");
		game_engine_log_append(line, sizeof(line), "; %s%s, score to win %ld, respawn %s, suicide penalty %s, "
			"friendly fire %s, radar players %s, goal radar %s, shields %s, invisible %s, infinite grenades %s, "
			"weapon set %s",
			engine >= 0 && engine < (long)NUMBEROF(engines) ? engines[engine] : "?",
			universal->teams ? " (teams)" : "",
			universal->score_to_win,
			game_engine_log_ticks(respawn, sizeof(respawn), universal->respawn_time),
			game_engine_log_ticks(suicide, sizeof(suicide), universal->suicide_penalty),
			options->friendly_fire >= 0 && options->friendly_fire < (short)NUMBEROF(friendly_fire) ?
				friendly_fire[options->friendly_fire] : "?",
			options->radar_players < NUMBEROF(radar_players) ? radar_players[options->radar_players] : "?",
			universal->goal_radar >= 0 && universal->goal_radar < (long)NUMBEROF(goal_radar) ?
				goal_radar[universal->goal_radar] : "?",
			TEST_FLAG(flags, _game_variant_no_shields_bit) ? "off" : "on",
			TEST_FLAG(flags, _game_variant_always_invisible_bit) ? "on" : "off",
			TEST_FLAG(flags, _game_variant_infinite_grenades_bit) ? "on" : "off",
			universal->weapon_set >= 0 && universal->weapon_set < (long)NUMBEROF(weapon_sets) ?
				weapon_sets[universal->weapon_set] : "?");
		if (options->loadout == _loadout_custom)
			game_engine_log_append(line, sizeof(line), ", loadout %s + %s",
				game_engine_log_loadout_weapon(options->primary_weapon),
				game_engine_log_loadout_weapon(options->secondary_weapon));
		else
			game_engine_log_append(line, sizeof(line), ", loadout category");
		game_engine_log_append(line, sizeof(line), ", no map weapons %s, vehicle sets %s (red %s, blue %s)",
			options->no_map_weapons ? "on" : "off",
			game_engine_log_vehicle_set(universal->vehicle_set),
			game_engine_log_vehicle_set(options->vehicle_set[0]),
			game_engine_log_vehicle_set(options->vehicle_set[1]));
		switch (engine)
		{
		case game_engine_slayer:
			game_engine_log_append(line, sizeof(line), ", death bonus %s, kill penalty %s, kill in order %s",
				engine_variant->slayer.no_death_bonus ? "off" : "on",
				engine_variant->slayer.no_kill_penalty ? "off" : "on",
				engine_variant->slayer.kill_in_order ? "on" : "off");
			break;
		case game_engine_ctf:
		{
			char single_flag[48];

			game_engine_log_append(line, sizeof(line), ", flag at home to score %s, assault %s, single flag %s",
				engine_variant->ctf.flag_at_home_to_score ? "on" : "off",
				engine_variant->ctf.assault ? "on" : "off",
				engine_variant->ctf.single_flag_time > 0 ?
					game_engine_log_ticks(single_flag, sizeof(single_flag), engine_variant->ctf.single_flag_time) : "off");
			break;
		}
		case game_engine_king:
			game_engine_log_append(line, sizeof(line), ", moving hill %s",
				engine_variant->king.moving_hill ? "on" : "off");
			break;
		case game_engine_oddball:
		{
			struct oddball_variant const *oddball = &engine_variant->oddball;

			game_engine_log_append(line, sizeof(line), ", ball %s, balls %ld, speed with ball %s, "
				"with ball %s, without ball %s, random start %s",
				oddball->oddball_ball_type >= 0 && oddball->oddball_ball_type < (long)NUMBEROF(ball_types) ?
					ball_types[oddball->oddball_ball_type] : "?",
				oddball->ball_spawn_count,
				oddball->speed_with_ball >= 0 && oddball->speed_with_ball < (long)NUMBEROF(speeds) ?
					speeds[oddball->speed_with_ball] : "?",
				oddball->trait_with_ball >= 0 && oddball->trait_with_ball < (long)NUMBEROF(traits) ?
					traits[oddball->trait_with_ball] : "?",
				oddball->trait_without_ball >= 0 && oddball->trait_without_ball < (long)NUMBEROF(traits) ?
					traits[oddball->trait_without_ball] : "?",
				oddball->random_start ? "on" : "off");
			game_engine_log_append(line, sizeof(line), ", juggernaut rules %s", ae_juggernaut_log_name()); /* AE hook */
			break;
		}
		case game_engine_race:
			game_engine_log_append(line, sizeof(line), ", race %s, team scoring %s",
				engine_variant->race.race_type >= 0 && engine_variant->race.race_type < (long)NUMBEROF(race_types) ?
					race_types[engine_variant->race.race_type] : "?",
				engine_variant->race.team_scoring >= 0 &&
					engine_variant->race.team_scoring < (long)NUMBEROF(team_scoring) ?
					team_scoring[engine_variant->race.team_scoring] : "?");
			break;
		}
		error(_error_silent, "%s", line);
		if (config_boolean("debug.display_name_log"))
		{
			wchar_t shown[40];

			error(_error_silent, "game type name: %s", game_engine_scoreboard_gametype_name(shown, NUMBEROF(shown)) ?
				"shown by its display name" : "shown by its stored name");
		}
		/* (the AE gametype options, a line of their own so that the first
		line's length never cuts them off: game_engine.h, bits 25-30,
		nhe_mode, starting_frags, ball_melee and the weapon pack's fields) */
		{
		/* (port: the weapon pack's loadout and on-map fields read stock / off
		while the gametype's weapon pack is none) */
		unsigned int pack_mask = game_variant_weapon_pack_mask(&global_variant, options);
		boolean pack = pack_mask != 0;

		error(_error_silent, "AE rules: timers level %s, spawn heat %s, objective %s, nhe extras %s, "
			"drop secondary %s, nhe mode %s, starting frags %s, ball melee %s, "
			"weapon pack: %s, pack loadout: primary %s, secondary %s, battle rifle on map: %s",
			game_variant_timers_name(flags),
			TEST_FLAG(flags, _game_variant_no_spawn_heat_bit) ? "off" : "on",
			TEST_FLAG(flags, _game_variant_objective_in_sight_bit) && universal->goal_radar == _radar_nav_point ?
				"line of sight" : "normal",
			TEST_FLAG(flags, _game_variant_nhe_extras_bit) ? "on" : "off",
			game_variant_drop_secondary_name(flags),
			game_variant_nhe_mode_name(universal->nhe_mode),
			universal->starting_frags == STARTING_GRENADES_NONE ? "none" :
				universal->starting_frags == 1 ? "1" : universal->starting_frags == 2 ? "2" :
				universal->starting_frags == 3 ? "3" : universal->starting_frags == 4 ? "4" : "0",
			ae_ball_melee_of(universal->ball_melee) == 1 ? "lethal" : "stock", /* AE hook */
			game_variant_weapon_pack_mask_name(pack_mask),
			pack && game_variant_pack_start_slot(&global_variant, options, _pack_loadout_primary) ? "pack" : "stock",
			pack && game_variant_pack_start_slot(&global_variant, options, _pack_loadout_secondary) ? "pack" : "stock",
			pack && game_variant_pack_map_spawns(universal->pack_loadout) ? "on" : "off");
		ae_gametype_ammo_log_rules(universal->pack_loadout); /* AE hook */
		ae_controller_crouch_log_rules(flags); /* AE hook */
		ae_melee_unzoom_log_rules(flags); /* AE hook */
		ae_mouse_aim_assist_log_rules(flags); /* AE hook */
		ae_vehicle_death_log_rules(flags); /* AE hook */
		ae_spawn_modern_log_rules(universal->ball_melee); /* AE hook */
		/* port: weapon pack: the fallback said on every machine (decision 10): a gametype that uses the pack on
		a map that did not get it (refused there: a Custom Edition map without the stock tags it borrows; no pack
		here) plays the stock weapons (the loadout's assault rifle or pistol; BATTLE RIFLE ON MAP replaces
		nothing), and the console says why */
		if (pack)
			ae_weapon_ids_unavailable_lines(); /* AE hook */
		}
		/* (and the players' rules the lines above leave out) */
		error(_error_silent, "player rules: lives %ld, health %g%%, respawn growth %ld ticks, odd man out %s, "
			"friend indicators %s, auto team balance %s, friendly fire penalty %d s",
			universal->lives,
			(double)universal->health * 100.0,
			universal->respawn_time_growth,
			universal->odd_man_out ? "on" : "off",
			TEST_FLAG(flags, _game_variant_allow_friendly_navpoints_bit) ? "on" : "off",
			options->auto_team_balance ? "on" : "off",
			(int)options->friendly_fire_penalty);
	}

	return;
}

/* port: this game's first spawned player's weapons and grenades, in the log
(once a game: game_engine_log_rules starts it over), with the player count's
grenade rule (game_engine_postspawn_player_update) */
static void game_engine_log_first_spawn(
	long unit_index,
	long most_fragmentation_grenades,
	long most_plasma_grenades)
{
	struct unit_datum *unit;
	char line[512];
	short index;
	boolean any = FALSE;

	if (game_engine_first_spawn_logged || unit_index == NONE)
		return;
	game_engine_first_spawn_logged = TRUE;
	unit = object_get_and_verify_type(unit_index, _object_mask_unit);
	line[0] = 0;
	game_engine_log_append(line, sizeof(line), "first spawn: ");
	for (index = 0; index < MAXIMUM_WEAPONS_PER_UNIT; index++)
	{
		long weapon_index = unit->unit.weapon_object_indices[index];
		char const *name;
		char const *last;

		if (weapon_index == NONE)
			continue;
		name = tag_get_name(object_get(weapon_index)->definition_index);
		last = name ? strrchr(name, '\\') : NULL;
		game_engine_log_append(line, sizeof(line), "%s%s", any ? " + " : "", last ? last + 1 : name ? name : "?");
		any = TRUE;
	}
	game_engine_log_append(line, sizeof(line), "%s, %d frag, %d plasma (%s players; the most %ld frag, %ld plasma)",
		any ? "" : "no weapons",
		(int)unit->unit.grenade_counts[_unit_grenade_human_fragmentation],
		(int)unit->unit.grenade_counts[_unit_grenade_covenant_plasma],
		TEST_FLAG(game_engine_globals.flags, _game_engine_9_or_more_players_bit) ? "9 or more" :
			TEST_FLAG(game_engine_globals.flags, _game_engine_5_or_more_players_bit) ? "5 to 8" : "under 5",
		most_fragmentation_grenades,
		most_plasma_grenades);
	error(_error_silent, "%s", line);

	return;
}

void game_engine_player_added(
	long player_index)
{
	initialize_player_multiplayer_data(player_index);
	/* port: not the friendly fire penalty of the slot's last player */
	if (DATUM_INDEX_TO_ABSOLUTE_INDEX(player_index) < HALO_PORT_MAXIMUM_NETWORK_PLAYERS)
		game_engine_betrayal_penalty[DATUM_INDEX_TO_ABSOLUTE_INDEX(player_index)] = 0;

	if (game_engine)
	{
		struct player_datum *player = player_get(player_index);
		long *next_team_index = &game_engine_globals.next_team_index;

		if (global_variant.universal_variant.teams)
		{
			/* port: firefight */
			if (firefight_active())
			{
				player->network_player_data.team_index = 0;
				player->team_index = 0;
			}
			else if (global_network_game_client_get())
			{
				player->team_index =
					PIN((signed char)player->network_player_data.team_index % 2, 0, 1);
			}
			else
			{
				player->network_player_data.team_index =
					(char)*next_team_index;
				player->team_index =
					(signed char)*next_team_index;
				*next_team_index = (*next_team_index + 1) % 2;
			}
		}
		else
		{
			/* port: a free-for-all team is the player's own slot, which stays
			below the player limit and is the same on every machine */
			long team_index = DATUM_INDEX_TO_ABSOLUTE_INDEX(player_index);

			player->network_player_data.team_index =
				(char)team_index;
			player->team_index =
				(signed char)team_index;
		}

		if (player_index != NONE)
		{
			multiplayer_message(player_index, 0, NONE);
		}
		else
		{
			struct data_iterator iterator;

			data_iterator_new(&iterator, player_data);
			while (data_iterator_next(&iterator))
				multiplayer_message(iterator.datum_index, 0, NONE);
		}

		if (game_engine->player_added)
			game_engine->player_added(player_index);
	}

	ae_fireteam_roster_changed(); /* AE hook */
	return;
}

/* port: a player who changed team starts their game score again: the game type's own
per-player reset (slayer's and oddball's score, king's hill state, race's laps) without
game_engine_player_added's team assignment */
void game_engine_player_reset_score(
	long player_index)
{
	struct player_datum *player = player_get(player_index);

	csmemset(&player->statistics.multiplayer_statistics, 0, sizeof(player->statistics.multiplayer_statistics));
	if (game_engine && game_engine->player_added)
		game_engine->player_added(player_index);

	return;
}

real game_engine_get_distance_rating_for_spawn(
	long player_index,
	real_point3d const *position)
{
	return game_engine_get_distance_rating_for_spawn_ex(player_index, position, NONE, NULL);
}

/* port: ignore_unit_index's unit is left out (NONE for none: the stock
rule), and *zero_reason (when not NULL) set to why the rating is 0: an
enemy within 2 world units, a teammate within 0.25 (spawn_heat.c) */
real game_engine_get_distance_rating_for_spawn_ex(
	long player_index,
	real_point3d const *position,
	long ignore_unit_index,
	short *zero_reason)
{
	boolean has_teams = game_engine ? global_variant.universal_variant.teams : FALSE;
	struct player_datum *player;
	struct data_iterator iterator;
	struct player_datum *other_player;
	real rating;

	player = player_get(player_index);
	rating = 1.0f;
	data_iterator_new(&iterator, player_data);
	other_player = (struct player_datum *)data_iterator_next(&iterator);
	while (other_player)
	{
		if (other_player->unit_index!=NONE &&
			other_player->unit_index!=ignore_unit_index)
		{
			real_point3d origin;
			real distance;

			object_get_origin(other_player->unit_index, &origin);
			distance = distance3d(&origin, position);

			if (!has_teams ||
				other_player->team_index!=player->team_index ||
				!(distance>0.25f))
			{
				if (distance<0.25f)
				{
					rating = 0.0f;
					if (zero_reason && *zero_reason == _spawn_rating_rated)
					{
						*zero_reason = other_player->team_index != player->team_index ?
							_spawn_rating_zero_enemy : _spawn_rating_zero_teammate;
					}
				}
				else if (distance<1.0f)
					rating *= 0.1f;

				if (other_player->team_index!=player->team_index)
				{
					if (distance<2.0f)
					{
						rating = 0.0f;
						if (zero_reason && *zero_reason == _spawn_rating_rated)
							*zero_reason = _spawn_rating_zero_enemy;
					}
					else if (!(distance>5.0f))
					{
						rating = (distance-2.0f)*rating*0.33333334f;
						if (zero_reason && !(rating>0.0f) && *zero_reason == _spawn_rating_rated)
							*zero_reason = _spawn_rating_zero_enemy;
					}
				}
			}
		}

		other_player = (struct player_datum *)data_iterator_next(&iterator);
	}

	return rating;
}


real game_engine_get_starting_location_rating(
	long player_index,
	struct player_starting_location const *starting_location)
{
	return game_engine_get_starting_location_rating_ex(player_index, starting_location, NONE, NULL);
}

/* port: game_engine_get_starting_location_rating with ignore_unit_index's
unit left out (NONE for none) and why a spawn rates 0 in *zero_reason
(when not NULL; _spawn_rating_rated when it does not): TRAINING's spawn
heat (spawn_heat.c), which rates spawns for a living player as if dead.
The same rules, one copy */
real game_engine_get_starting_location_rating_ex(
	long player_index,
	struct player_starting_location const *starting_location,
	long ignore_unit_index,
	short *zero_reason)
{
	if (zero_reason)
		*zero_reason = _spawn_rating_rated;

	/* port: (or CTF's: game_engine_force_team_spawns) */
	if (!match_game_type(game_engine_force_team_spawns(player_index) ? game_engine_ctf : game_engine_get_type(), 4, starting_location->game_types) && !ae_mode_guard_any_spawns()) /* AE hook */
	{
		if (zero_reason)
			*zero_reason = _spawn_rating_zero_game_type;
		return 0.0f;
	}

	if (nearby_vehicle(player_index, starting_location))
	{
		if (zero_reason)
			*zero_reason = _spawn_rating_zero_vehicle;
		return 0.0f;
	}

	return default_starting_location_rate_function_ex(player_index, starting_location, ignore_unit_index,
		zero_reason);
}

/* port: the gametype's vehicles of each team (game_variant_options) */
static byte game_engine_vehicles_placed[2][NUMBER_OF_VARIANT_VEHICLES];
/* port: a custom set's vehicles the map has too few spots of (game_engine_vehicle_placement_fill) */
static short game_engine_vehicle_spare[2][NUMBER_OF_VARIANT_VEHICLES];
static boolean game_engine_vehicle_spare_known;

void game_engine_vehicle_placement_begin(
	void)
{
	csmemset(game_engine_vehicles_placed, 0, sizeof(game_engine_vehicles_placed));
	game_engine_vehicle_spare_known = FALSE; /* AE hook */
}

/* a vehicle definition's type: the globals' multiplayer vehicles (warthog,
ghost, scorpion), else by its tag's name; NONE for none of them */
static short game_engine_variant_vehicle_type(
	long definition_index)
{
	struct game_globals *game_globals = scenario_get_game_globals();
	struct game_globals_multiplayer_information *information;
	char const *name;
	short index;

	if (definition_index == NONE)
		return NONE;
	if (game_globals->multiplayer_information.count > 0)
	{
		information = TAG_BLOCK_GET_ELEMENT(&game_globals->multiplayer_information, 0,
			struct game_globals_multiplayer_information);
		for (index = 0; index < 3 && index < information->vehicles.count; index++)
		{
			if (TAG_BLOCK_GET_ELEMENT(&information->vehicles, index, struct game_globals_vehicle)->vehicle.index ==
				definition_index)
			{
				return index == 0 ? _variant_vehicle_warthog : index == 1 ? _variant_vehicle_ghost :
					_variant_vehicle_scorpion;
			}
		}
	}
	name = tag_get_name(definition_index);
	if (!name)
		return NONE;
	if (strstr(name, "rwarthog") || strstr(name, "rocket"))
		return _variant_vehicle_rocket_warthog;
	if (strstr(name, "banshee"))
		return _variant_vehicle_banshee;
	if (strstr(name, "turret"))
		return _variant_vehicle_gun_turret;
	if (strstr(name, "warthog"))
		return _variant_vehicle_warthog;
	if (strstr(name, "ghost"))
		return _variant_vehicle_ghost;
	if (strstr(name, "scorpion"))
		return _variant_vehicle_scorpion;
	return NONE;
}

/* the team whose spawn points are nearest the point (red's if none) */
static short game_engine_nearest_team(
	real_point3d const *point)
{
	struct scenario *scenario = global_scenario_get();
	real best = -1.0f;
	short team = 0;
	long index;

	for (index = 0; index < scenario->players.count; index++)
	{
		struct player_starting_location *location =
			TAG_BLOCK_GET_ELEMENT(&scenario->players, index, struct player_starting_location);
		real dx = location->position.x - point->x;
		real dy = location->position.y - point->y;
		real dz = location->position.z - point->z;
		real distance = dx * dx + dy * dy + dz * dz;

		if (VALID_INDEX(location->team_index, 2) && (best < 0.0f || distance < best))
		{
			best = distance;
			team = location->team_index;
		}
	}
	return team;
}

#ifdef HALO_CUSTOM_EDITION
/* port: a Halo PC map's multiplayer vehicles are chosen by their
placements, as retail Halo's are and as the maps were made for: a vehicle
placement (0x78 bytes of the scenario tag) has its multiplayer spawn flags
at 0x5a, whose low four bits place it by default in slayer, ctf, king and
oddball. In those game types, unless the variant has no vehicles, only the
placements whose bit names the game type are placed (and then as the
variant's vehicle set allows: game_engine_vehicle_placement_allowed), and a
script may make any vehicle (game_engine_remap_vehicle). Race has no bit,
and keeps this build's rule. OpenCE's build-145 plays Custom Edition maps
so, and a game of one must place the same vehicles on every machine. */
enum
{
	CE_VEHICLE_SPAWN_FLAGS_OFFSET = 0x5a,
};

static short game_engine_ce_vehicle_default_bit(
	void)
{
	switch (global_variant.game_engine_index)
	{
	case game_engine_slayer: return 0;
	case game_engine_ctf: return 1;
	case game_engine_king: return 2;
	case game_engine_oddball: return 3;
	default: return NONE;
	}
}

boolean game_engine_ce_vehicles_by_placement(
	void)
{
	extern boolean cache_file_tags_are_ce(void);

	return game_engine && cache_file_tags_are_ce() &&
		/* (port: the vehicle set the game plays by,
		game_engine_effective_vehicle_set) */
		game_engine_effective_vehicle_set() != _game_engine_vehicles_none &&
		game_engine_ce_vehicle_default_bit() != NONE;
}

boolean game_engine_ce_vehicle_placement_allowed(
	struct scenario_object_datum const *placement)
{
	word spawn_flags;

	if (!game_engine_ce_vehicles_by_placement())
		return TRUE;
	if (ae_vehicle_sides_counted(placement)) return TRUE; /* AE hook */
	csmemcpy(&spawn_flags, (byte const *)placement + CE_VEHICLE_SPAWN_FLAGS_OFFSET, sizeof(spawn_flags));
	return TEST_FLAG(spawn_flags, game_engine_ce_vehicle_default_bit());
}
#endif

boolean game_engine_vehicle_placement_allowed(
	struct scenario_object_datum const *placement,
	struct tag_block *palette)
{
	struct game_variant_options const *options = game_variant_options_get();
	short side, type;
	byte set;

	if (!game_engine || placement->palette_entry_index == NONE)
		return TRUE;
	if (firefight_active() && global_scenario_get()->type == _scenario_type_multiplayer)
		return FALSE;
	side = global_variant.universal_variant.teams ? game_engine_nearest_team(&placement->position) : 0;
	if (global_variant.universal_variant.teams) side = ae_vehicle_sides_team(&placement->position, side); /* AE hook */
	if (global_variant.universal_variant.teams) side = ae_layout_vehicle_side(placement, side); /* AE hook */
	/* (port: NHE MODE's set on NHE's maps, else the options': the PC set
	keeps every vehicle the map places) */
	set = game_engine_effective_team_vehicle_set(side);
	if (set == VARIANT_VEHICLE_SET_PC)
		return TRUE;
	type = game_engine_variant_vehicle_type(TAG_BLOCK_GET_ELEMENT(palette, placement->palette_entry_index,
		struct scenario_object_palette_entry)->reference.index);
	/* (the map's own: the multiplayer ones of the globals, as the Xbox
	game's remap allows) */
	if (set == _game_engine_vehicles_default)
		return type == NONE || type <= _variant_vehicle_scorpion;
	if (type == NONE)
		return set != _game_engine_vehicles_none;
	if (set == VARIANT_VEHICLE_SET_CUSTOM)
	{
		if (game_engine_vehicles_placed[side][type] >= options->vehicle_counts[side][type])
			return FALSE;
		game_engine_vehicles_placed[side][type]++;
		return TRUE;
	}
	/* (the sets: none, then each type alone, in the options' order) */
	return set != _game_engine_vehicles_none && set - _game_engine_vehicles_warthog == type;
}

/* port: a custom set asks for more of a vehicle than the map has spots of it (Blood Gulch has one warthog a team, and 3 asked placed 1
with no word why): the spots of the vehicles it wants fewer of take them, in the map's order. The palette entry to place at this
placement, its own when it is not one of those. Every machine works the same out. */
short game_engine_vehicle_placement_fill(
	struct scenario_object_datum const *placement,
	struct tag_block *palette)
{
	struct game_variant_options const *options = game_variant_options_get();
	short side, type, wanted;
	long entry;

	if (!game_engine || !global_variant.universal_variant.teams || placement->palette_entry_index == NONE)
		return placement->palette_entry_index;
	if (!game_engine_vehicle_spare_known)
	{
		long element_size, index;
		struct tag_block *placements = scenario_get_object_type_scenario_datums(global_scenario_get(), _object_type_vehicle, &element_size);

		game_engine_vehicle_spare_known = TRUE;
		for (side = 0; side < 2; side++)
		{
			for (type = 0; type < NUMBER_OF_VARIANT_VEHICLES; type++)
				game_engine_vehicle_spare[side][type] = options->vehicle_counts[side][type];
		}
		for (index = 0; index < placements->count; index++)
		{
			struct scenario_object_datum const *other = (struct scenario_object_datum const *)tag_block_get_element_with_size(placements, (short)index, element_size);

			if (other->palette_entry_index == NONE)
				continue;
			side = game_engine_nearest_team(&other->position);
			side = ae_vehicle_sides_team(&other->position, side);
			side = ae_layout_vehicle_side(other, side);
			type = game_engine_variant_vehicle_type(TAG_BLOCK_GET_ELEMENT(palette, other->palette_entry_index,
				struct scenario_object_palette_entry)->reference.index);
			if (type != NONE && game_engine_vehicle_spare[side][type] > 0)
				game_engine_vehicle_spare[side][type]--;
		}
	}
	side = game_engine_nearest_team(&placement->position);
	side = ae_vehicle_sides_team(&placement->position, side);
	side = ae_layout_vehicle_side(placement, side);
	if (game_engine_effective_team_vehicle_set(side) != VARIANT_VEHICLE_SET_CUSTOM)
		return placement->palette_entry_index;
	type = game_engine_variant_vehicle_type(TAG_BLOCK_GET_ELEMENT(palette, placement->palette_entry_index,
		struct scenario_object_palette_entry)->reference.index);
	if (type != NONE && game_engine_vehicles_placed[side][type] < options->vehicle_counts[side][type])
		return placement->palette_entry_index;
	for (wanted = 0; wanted < NUMBER_OF_VARIANT_VEHICLES; wanted++)
	{
		if (game_engine_vehicle_spare[side][wanted] <= 0)
			continue;
		for (entry = 0; entry < palette->count; entry++)
		{
			if (game_engine_variant_vehicle_type(TAG_BLOCK_GET_ELEMENT(palette, entry,
				struct scenario_object_palette_entry)->reference.index) == wanted)
			{
				game_engine_vehicle_spare[side][wanted]--;
				return (short)entry;
			}
		}
	}
	return placement->palette_entry_index;
}

/* port: the gametype's friendly fire (game_variant_options) on a teammate's
hit of the object (its damage marked friendly: object_cause_damage): all of
it, none, its shields only, or explosives' only. A player's own hit of
himself, or of what is not a player's teammate's, is the game's own. */
short game_engine_friendly_damage(
	long attacker_player_index,
	long object_index,
	boolean explosive)
{
	struct game_variant_options const *options = game_variant_options_get();
	struct player_datum *attacker;
	short friendly_fire;

	/* port: network co-op's friendly fire is Server Setup's FRIENDLY FIRE,
	in the host's game settings (only the host deals damage), between its
	players. Each player also has a choice of their own
	(network_coop_players_friendly_fire). Their AI allies they hurt as in the
	campaign, or not at all with Server Setup's ALLY FRIENDLY FIRE off
	(network_coop_ally_friendly_fire), so that no player can kill the allies
	a level needs; the AI's own hits of its allies are the game's own */
	if (network_coop_active())
	{
		struct network_game *game = network_game_get_game();
		struct unit_datum *unit = (struct unit_datum *)object_try_and_get_and_verify_type(object_index,
			_object_mask_unit);

		if (!game || !unit)
			return _friendly_damage_all;
		if (unit->unit.player_index == NONE)
		{
			return attacker_player_index != NONE && !network_coop_ally_friendly_fire() ?
				_friendly_damage_none : _friendly_damage_all;
		}
		if (!network_coop_players_friendly_fire(attacker_player_index, unit->unit.player_index))
			return _friendly_damage_none;
		friendly_fire = game->variant_options.friendly_fire;
	}
	/* (Firefight: its variant's FRIENDLY FIRE, TEAM OPTIONS' row, whether
	or not the variant has teams: the players share one side, their allied
	AI with them) */
	else if (firefight_active())
		friendly_fire = options->friendly_fire;
	else if (!game_engine || !global_variant.universal_variant.teams)
		return _friendly_damage_all;
	else
		friendly_fire = options->friendly_fire;
	if (attacker_player_index == NONE || friendly_fire == _friendly_fire_on)
		return _friendly_damage_all;
	attacker = (struct player_datum *)datum_try_and_get(player_data, attacker_player_index);
	if (!attacker || attacker->unit_index == object_index)
		return _friendly_damage_all;
	switch (friendly_fire)
	{
	case _friendly_fire_off: return _friendly_damage_none;
	case _friendly_fire_shields_only: return _friendly_damage_shields;
	case _friendly_fire_explosives_only: return explosive ? _friendly_damage_all : _friendly_damage_none;
	}
	return _friendly_damage_all;
}

real game_engine_get_damage_multiplier(
	long damaging_player_index,
	long damaged_player_index)
{
	real result = 1.0f;

	if (game_engine)
		result /= PIN(global_variant.universal_variant.health, 0.25f, 4.0f);

	if (damaging_player_index != NONE &&
		damaged_player_index != NONE)
	{
		if (game_engine_test_trait(damaging_player_index, 2))
		{
			result *= 1.5f;
		}

		if (game_engine_test_trait(damaged_player_index, 3))
		{
			result *= 0.5f;
		}
	}
#ifdef HALO_GAME_BROWSER
	/* port: a Bomb game type's player traits (game_engine_bomb.c) */
	result *= game_engine_traits_damage_multiplier(damaging_player_index, damaged_player_index);
#endif
	result *= ae_h2_traits_damage_multiplier(damaging_player_index, damaged_player_index); /* AE hook */

	return result;
}

/* port: set by Firefight: every vehicle the map places spawns (firefight.c) */
boolean game_engine_vehicle_always_spawn = FALSE;

long game_engine_remap_vehicle(
	long vehicle_definition_index)
{
	long result = vehicle_definition_index;

	if (game_engine_vehicle_always_spawn)
		return result;

	if (mcc_vehicle_placement_rules())
		return result;

#ifdef HALO_CUSTOM_EDITION
	/* port: a Halo PC map's placements were chosen by their spawn flags,
	and its scripts may make any vehicle (game_engine_ce_vehicles_by_placement) */
	if (game_engine_ce_vehicles_by_placement())
		return result;
#endif
	/* port: and the PC vehicle set's are every one the map places
	(game_engine_vehicle_placement_allowed; NHE MODE's set wins on NHE's
	maps) */
	if (game_engine && (game_engine_effective_team_vehicle_set(0) == VARIANT_VEHICLE_SET_PC ||
		game_engine_effective_team_vehicle_set(1) == VARIANT_VEHICLE_SET_PC))
	{
		return result;
	}
	if (game_engine)
	{
		/* (port: NONE for one the map's globals lack) */
		long vehicle0 = game_engine_multiplayer_vehicle(0);
		long vehicle1 = game_engine_multiplayer_vehicle(1);
		long vehicle2 = game_engine_multiplayer_vehicle(2);

		/* (port: and the other types a gametype's sets name, which a map may
		have: game_engine_variant_vehicle_type) */
		if (result != vehicle0 &&
			result != vehicle1 &&
			result != vehicle2 &&
			((game_engine_effective_team_vehicle_set(0) == _game_engine_vehicles_default &&
				game_engine_effective_team_vehicle_set(1) == _game_engine_vehicles_default) ||
				game_engine_variant_vehicle_type(result) == NONE))
		{
			result = NONE;
		}

		/* port: the per-team sets decide at placement
		(game_engine_vehicle_placement_allowed) */
		switch (game_engine_effective_team_vehicle_set(0) == game_engine_effective_team_vehicle_set(1) ?
			game_engine_effective_vehicle_set() : _game_engine_vehicles_default)
		{
		case _game_engine_vehicles_none:
			result = NONE;
			break;

		case _game_engine_vehicles_warthog:
			if (vehicle0 != result)
				result = NONE;
			break;

		case _game_engine_vehicles_ghost:
			if (vehicle1 != result)
				result = NONE;
			break;

		case _game_engine_vehicles_tank:
			if (vehicle2 != result)
				result = NONE;
			break;
		}
	}

	return result;
}

/* port: while game_engine_give_loadout makes a custom loadout's weapons,
which stay as chosen (in AE's gametypes the weapon set is the map's) */
static boolean game_engine_giving_loadout = FALSE;

long game_engine_remap_weapon(
	long weapon_definition_index)
{
	long weapon_list_index =
		weapon_definition_index_to_list_index(weapon_definition_index);

	if (ae_dev_wheel_giving()) return weapon_definition_index; /* AE hook */
	if (weapon_list_index == _weapon_list_ball ||
		weapon_list_index == _weapon_list_flag ||
		weapon_list_index == NONE)
	{
		return weapon_definition_index;
	}

	/* port: Custom Edition and MCC maps can reuse these unfinished Xbox
	slots. Keep the map's choice unless the weapon set restricts it.
	Classic and Covenant, among others, expect the Xbox replacement below.
	(AE: the map's choice is ae_map_weapons.c's) */
	if (weapon_list_index == _weapon_list_flamethrower || weapon_list_index == _weapon_list_gravity_rifle)
	{
		long weapon_set = global_variant.universal_variant.weapon_set;
		boolean set_keeps = weapon_set == _game_engine_weapons_normal || weapon_set == _game_engine_weapons_no_grenades ||
			game_variant_options_get()->loadout == _loadout_custom;

		if (set_keeps && (weapon_list_index == _weapon_list_flamethrower ? ae_map_keeps_flamethrower() : ae_map_keeps_gravity_rifle())) /* AE hook */
			return weapon_definition_index;
		weapon_list_index = _weapon_list_rocket_launcher;
	}

	/* port: a custom loadout (game_variant_options) has no weapon set; but
	in AE's gametypes (arena_gametype_has_ae_rules, by the variant's stored
	name: its special modes, a sniper rifle and a pistol each with the
	sniping set's weapons on the map) only the loadout's own weapons are as
	chosen, and the map's follow the weapon set */
	if (game_variant_options_get()->loadout == _loadout_custom &&
		(game_engine_giving_loadout ||
		!arena_gametype_has_ae_rules(global_variant.human_readable_game_description)))
	{
		return list_index_to_weapon_definition_index(weapon_list_index);
	}

	switch (global_variant.universal_variant.weapon_set)
	{
	case _game_engine_weapons_pistols:
		switch (weapon_list_index)
		{
		case _weapon_list_needler:
		case _weapon_list_pistol:
		case _weapon_list_plasma_rifle:
		case _weapon_list_rocket_launcher:
			weapon_list_index = _weapon_list_plasma_pistol;
			break;

		case _weapon_list_plasma_pistol:
		default:
			weapon_list_index = _weapon_list_pistol;
			break;
		}
		break;

	case _game_engine_weapons_assault_rifles:
		switch (weapon_list_index)
		{
		case _weapon_list_needler:
		case _weapon_list_pistol:
		case _weapon_list_plasma_rifle:
		case _weapon_list_rocket_launcher:
			weapon_list_index = _weapon_list_plasma_rifle;
			break;

		case _weapon_list_plasma_pistol:
		default:
			weapon_list_index = _weapon_list_assault_rifle;
			break;
		}
		break;

	case _game_engine_weapons_plasma_weapons:
		if (weapon_list_index >= _weapon_list_needler && weapon_list_index <= _weapon_list_plasma_pistol)
			weapon_list_index = _weapon_list_plasma_pistol;
		else
			weapon_list_index = _weapon_list_plasma_rifle;
		break;

	case _game_engine_weapons_sniping:
		if (weapon_list_index != _weapon_list_pistol && weapon_list_index != _weapon_list_sniper_rifle)
			weapon_list_index = _weapon_list_sniper_rifle;
		break;

	case _game_engine_weapons_no_sniping:
		switch (weapon_list_index)
		{
		case _weapon_list_pistol:
			weapon_list_index = _weapon_list_assault_rifle;
			break;

		case _weapon_list_sniper_rifle:
			weapon_list_index = _weapon_list_shotgun;
			break;
		}
		break;

	case _game_engine_weapons_rocket_launchers:
		weapon_list_index = _weapon_list_rocket_launcher;
		break;

	case _game_engine_weapons_shotguns:
		weapon_list_index = _weapon_list_shotgun;
		break;

	case _game_engine_weapons_short_range:
		switch (weapon_list_index)
		{
		case _weapon_list_assault_rifle:
		case _weapon_list_needler:
		case _weapon_list_pistol:
		case _weapon_list_sniper_rifle:
			weapon_list_index = _weapon_list_shotgun;
			break;
		}
		break;

	case _game_engine_weapons_human:
		switch (weapon_list_index)
		{
		case _weapon_list_needler:
		case _weapon_list_plasma_rifle:
			weapon_list_index = _weapon_list_assault_rifle;
			break;

		case _weapon_list_plasma_pistol:
			weapon_list_index = _weapon_list_pistol;
			break;
		}
		break;

	/* port: the PC version's sets. Covenant: the Covenant's weapons (the
	needler for the rocket launcher: the Xbox's maps have no fuel rod) */
	case _game_engine_weapons_covenant:
		switch (weapon_list_index)
		{
		case _weapon_list_assault_rifle:
			weapon_list_index = _weapon_list_plasma_rifle;
			break;

		case _weapon_list_pistol:
			weapon_list_index = _weapon_list_plasma_pistol;
			break;

		case _weapon_list_shotgun:
		case _weapon_list_sniper_rifle:
			weapon_list_index = _weapon_list_needler;
			break;

		case _weapon_list_flamethrower:
		case _weapon_list_rocket_launcher:
			weapon_list_index = _weapon_list_needler;
			break;
		}
		break;

	/* classic: the Xbox game's weapons (the gravity rifle, and an Xbox map's
	flamethrower, are already rocket launchers), and a Halo Custom Edition
	map's flamethrower and fuel rod, among Gearbox's own maps' classic weapons */
	case _game_engine_weapons_classic:
		break;

	/* heavy weapons: rocket launchers */
	case _game_engine_weapons_heavy:
		weapon_list_index = _weapon_list_rocket_launcher;
		break;
	}

	return list_index_to_weapon_definition_index(weapon_list_index);
}

long game_engine_remap_object_definition(
	long definition_index)
{
	short object_type;

	if (!game_engine_running() || definition_index==NONE)
	{
		return definition_index;
	}
	if (ae_dev_cmd_making()) return definition_index; /* AE hook */

	object_type = object_definition_get(definition_index)->object.type;
	if (object_type==_object_type_vehicle)
	{
		return ae_spike_ghost_remap(game_engine_remap_vehicle(definition_index)); /* AE hook */
	}
	if (object_type==_object_type_weapon)
	{
		return game_engine_remap_weapon(definition_index);
	}
	if (object_type==_object_type_equipment)
	{
		return game_engine_remap_equipment(definition_index);
	}

	return definition_index;
}

/* port: an item's definition as game_engine_remap_object_definition makes
it when the item spawns, for the item timers (item_timers.c), without that
spawn's random draws: the global random seed is left as it was, and the
grenades a game of 5 or more players drops at random count as spawning */
long game_engine_remap_item_definition(
	long definition_index)
{
	unsigned long *seed = get_global_random_seed_address();
	unsigned long saved_seed = *seed;
	unsigned long saved_flags = game_engine_globals.flags;
	long result;

	SET_FLAG(game_engine_globals.flags, _game_engine_5_or_more_players_bit, FALSE);
	SET_FLAG(game_engine_globals.flags, _game_engine_9_or_more_players_bit, FALSE);
	result = game_engine_remap_object_definition(definition_index);
	game_engine_globals.flags = saved_flags;
	*seed = saved_seed;

	return result;
}

/* port: debug.item_log, read again only when the settings change */
static boolean game_engine_item_log_on(
	void)
{
	static unsigned long read_at = (unsigned long)-1;
	static boolean on = FALSE;

	if (read_at != config_changes())
	{
		read_at = config_changes();
		on = config_boolean("debug.item_log") != 0;
	}
	return on;
}

/* port: DROP SECONDARY's power weapons, which EXCEPT POWER leaves
to CE's rule: the rocket launcher, the sniper rifle and the shotgun. A
host's gameplay rule, so a fixed set every machine agrees on: not
item_timers_shotgun_is_power(), which follows display.shotgun_power, each
player's own display setting (owner, 2026-10-07: the shotgun counts).
Only the globals' weapons match: a weapon outside that list (a custom map's
own sniper rifle or rocket launcher, say) counts as a normal weapon and
gets ALWAYS's rule */
static boolean game_engine_drop_secondary_power_weapon(
	long definition_index)
{
	return game_engine_weapon_is_rocket_launcher(definition_index) ||
		game_engine_weapon_is_sniper_rifle(definition_index) ||
		game_engine_weapon_is_shotgun(definition_index);
}

/* port: DROP SECONDARY (items.c's item_in_unit_inventory, an item leaving a
unit's inventory): its owned time from now on, which game_engine_update_purge
counts 30 seconds from. The host's (it alone purges); never the CTF flag's
or the oddball's (can_delete_item's flag weapons: their return timers count
from their owned time, as stock). CE: as it is (stock: a holstered weapon
is updated only once it has been put away after a swap, so a spawn's
second weapon that was never in hand vanishes at once, one put away from
hand lies 30 seconds); ALWAYS: now, every drop lies 30 seconds; EXCEPT POWER
(a stored 3 too): now, but a power weapon a dying unit had holstered is
made 30 seconds old, so the next purge takes it (the one in hand lies 30
seconds) */
long game_engine_drop_owned_time(
	long item_index,
	long owned_time)
{
	struct object_datum *item;

	if (!game_engine_running() || network_game_distributed_client())
		return owned_time;
	if (weapon_try_and_get(item_index) && weapon_is_flag(item_index))
		return owned_time;
	switch (game_engine_drop_secondary())
	{
	case _drop_secondary_always:
		return game_time_get();
	case _drop_secondary_always_except_power:
		item = object_get(item_index);
		if (item->object.type == _object_type_weapon &&
			game_engine_drop_secondary_power_weapon(item->definition_index) &&
			unit_dropping_holstered_weapons_at_death())
		{
			return game_time_get() - 30 * TICKS_PER_SECOND - 1;
		}
		return game_time_get();
	}
	return owned_time;
}

/* port: debug.item_log: an item a unit dropped */
void game_engine_log_item_dropped(
	long item_index,
	long owned_before,
	long owned_now)
{
	if (!game_engine_item_log_on() || !game_engine_running() || network_game_distributed_client())
		return;
	platform_log("items: dropped %s (%lx) at tick %ld, owned at tick %ld%s (drop secondary %s)",
		tag_get_name(object_get(item_index)->definition_index), item_index, game_time_get(), owned_before,
		owned_now >= game_time_get() ? ", now" : owned_now != owned_before ? ", gone" : "",
		game_variant_drop_secondary_name(global_variant.universal_variant.flags));
}

/* port: whether a weapon definition is the globals' rocket launcher,
sniper rifle (item_timers.c) or pistol (weapons.c's NO SPREAD) */
boolean game_engine_weapon_is_rocket_launcher(
	long definition_index)
{
	return weapon_definition_index_to_list_index(definition_index) == _weapon_list_rocket_launcher;
}

boolean game_engine_weapon_is_sniper_rifle(
	long definition_index)
{
	return weapon_definition_index_to_list_index(definition_index) == _weapon_list_sniper_rifle;
}

boolean game_engine_weapon_is_pistol(
	long definition_index)
{
	return weapon_definition_index_to_list_index(definition_index) == _weapon_list_pistol;
}

/* port: weapon packs' map spawns and layouts' fallbacks (ae_pack_spawns.c, ae_layout.c) */
boolean game_engine_weapon_is_assault_rifle(
	long definition_index)
{
	return weapon_definition_index_to_list_index(definition_index) == _weapon_list_assault_rifle;
}

/* port: the item timers' shotgun (item_timers.c) */
boolean game_engine_weapon_is_shotgun(
	long definition_index)
{
	return weapon_definition_index_to_list_index(definition_index) == _weapon_list_shotgun;
}

/* ---------- private code */

static void netgame_flag_verify_no_team_duplicates(
	short flag_type,
	char const *error_message)
{
	struct scenario *scenario = global_scenario_get();
	/* port: long counters, for a map's long count */
	long flag_index;

	for (flag_index = 0;
		flag_index < scenario->netgame_flags.count;
		flag_index++)
	{
		struct scenario_netgame_flag *flag = TAG_BLOCK_GET_ELEMENT(
			&scenario->netgame_flags,
			flag_index,
			struct scenario_netgame_flag);
		long duplicate_index;

		if (flag_type != flag->type)
			continue;

		for (duplicate_index = flag_index + 1;
			duplicate_index < scenario->netgame_flags.count;
			duplicate_index++)
		{
			struct scenario_netgame_flag *duplicate = TAG_BLOCK_GET_ELEMENT(
				&scenario->netgame_flags,
				duplicate_index,
				struct scenario_netgame_flag);

			if (flag_type == duplicate->type &&
				duplicate->team_index == flag->team_index)
			{
				error(
					_error_silent,
					error_message,
					duplicate->team_index);
			}
		}
	}

	return;
}

static void update_weapon_inventory(
	long weapon_index)
{
	struct weapon_datum *weapon;

	match_assert(
		"c:\\halo\\SOURCE\\game\\game_engine.c",
		0x80A,
		weapon_index != NONE);
	match_assert(
		"c:\\halo\\SOURCE\\game\\game_engine.c",
		0x80B,
		weapon_is_flag(weapon_index));

	weapon = weapon_get(weapon_index);
	if (weapon->object.parent_object_index == NONE &&
		!TEST_FLAG(weapon->item.flags, _item_attached_to_unit_bit) &&
		TEST_FLAG(
			weapon->weapon.flags,
			_weapon_runtime_game_engine_active_bit))
	{
		weapon->weapon.flags &=
			~FLAG(_weapon_runtime_game_engine_active_bit);

		if (game_engine->weapon_dropped)
			game_engine->weapon_dropped(weapon_index);
	}

	return;
}

static void game_engine_update_weapons(
	void)
{
	struct object_iterator iterator;

	match_assert(
		"c:\\halo\\SOURCE\\game\\game_engine.c",
		0x828,
		NULL != game_engine);

	object_iterator_new(
		&iterator,
		_object_mask_item,
		0);
	while (object_iterator_next(&iterator))
	{
		struct item_datum *item = item_get(iterator.index);

		if (TEST_FLAG(item->item.flags, _item_attached_to_unit_bit))
		{
			item->object.scale = 1.f;
		}
		else
		{
			struct item_definition *definition =
				item_definition_get(item->definition_index);

			item->object.scale =
				definition->item.scale != 0.f
					? definition->item.scale
					: 1.f;

			/* port: a Custom Edition map's item may have any scale, which
			Halo PC's engine drew it at (grifball's gravity hammer has
			0.001, so it all but vanishes on the ground) */
			match_assert(
				"c:\\halo\\SOURCE\\game\\game_engine.c",
				0x83E,
				CACHE_FILE_TAGS_ARE_CE() ||
					((item->object.scale >= 0.5f) &&
					(item->object.scale <= 3.f)) ||
				/* port: MCC-authored miniature items retain their tag scale. */
				mcc_item_small_scale(item->object.scale) ||
				/* port: and a Custom Edition or Halo PC map's items theirs, which
				Halo PC took whatever they were (HaloMD's dragonball_1: asserted
				every tick, ten thousand times a minute) */
				(custom_edition_cache_tags_loaded() && item->object.scale > 0.f));
		}

		/*
		 * Slot 0x38 is populated by the CTF and oddball engines. It receives
		 * each objective weapon during the per-tick item scan.
		 */
		if (game_engine->objective_weapon_update)
		{
			struct weapon_datum *weapon = weapon_try_and_get(iterator.index);

			if (weapon && weapon_is_flag(iterator.index))
			{
				update_weapon_inventory(iterator.index);
				game_engine->objective_weapon_update(
					iterator.index,
					weapon);
			}
		}
	}

	return;
}

static void netgame_flag_verify_team_range(
	short flag_type,
	short minimum_index,
	short maximum_index,
	char const *error_message)
{
	struct scenario *scenario = global_scenario_get();
	/* port: a long counter, for a map's long count */
	long flag_index;

	for (flag_index = 0;
		flag_index < scenario->netgame_flags.count;
		flag_index++)
	{
		struct scenario_netgame_flag *flag = TAG_BLOCK_GET_ELEMENT(
			&scenario->netgame_flags,
			flag_index,
			struct scenario_netgame_flag);

		if (flag_type == flag->type &&
			(flag->team_index < minimum_index ||
				flag->team_index > maximum_index))
		{
			error(
				_error_silent,
				error_message,
				flag->team_index);
		}
	}

	return;
}

static void netgame_verify_equipment(
	short game_type,
	char const *error_message)
{
	long matching_count = 0;
	struct scenario *scenario = global_scenario_get();
	/* port: a long counter, for a map's long count */
	long equipment_index;

	for (equipment_index = 0;
		equipment_index < scenario->netgame_equipment.count;
		equipment_index++)
	{
		struct scenario_netgame_equipment *equipment =
			TAG_BLOCK_GET_ELEMENT(
				&scenario->netgame_equipment,
				equipment_index,
				struct scenario_netgame_equipment);

		if (match_game_type(
			game_type,
			4,
			equipment->game_type))
		{
			matching_count++;
		}
	}

	if (matching_count == 0)
		error(_error_silent, error_message);

	return;
}

static void netgame_flag_verify_team_exists(
	short flag_type,
	short flag_index,
	char const *error_message)
{
	if (find_netgame_flag(
		NULL,
		0.f,
		0.f,
		flag_type,
		flag_index) == NONE)
	{
		error(
			_error_silent,
			error_message,
			flag_index);
	}

	return;
}

static void game_engine_verify_current_map(
	void)
{
	/* port: firefight */
	if (firefight_active())
		return;
	netgame_flag_verify_team_exists(
		_netgame_flag_ctf_flag,
		0,
		"NETGAME MAP FAILURE: missing ctf flag [team %d]");
	netgame_flag_verify_team_exists(
		_netgame_flag_ctf_flag,
		1,
		"NETGAME MAP FAILURE: missing ctf flag [team %d]");

	netgame_flag_verify_no_team_duplicates(
		_netgame_flag_ctf_flag,
		"NETGAME MAP FAILURE: duplicate ctf flag [team %d]");
	netgame_flag_verify_team_range(
		_netgame_flag_ctf_flag,
		0,
		1,
		"NETGAME MAP FAILURE: ctf flag out of range [team %d]");

	netgame_flag_verify_team_exists(
		_netgame_flag_hill,
		0,
		"NETGAME MAP FAILURE: missing hill flag [team %d]");
	netgame_flag_verify_team_exists(
		_netgame_flag_hill,
		1,
		"NETGAME MAP FAILURE: missing hill flag [team %d]");
	netgame_flag_verify_team_exists(
		_netgame_flag_oddball_ball_spawn,
		0,
		"NETGAME MAP FAILURE: missing oddball flag [team %d]");
	netgame_flag_verify_team_exists(
		_netgame_flag_oddball_ball_spawn,
		1,
		"NETGAME MAP FAILURE: missing oddball flag [team %d]");
	netgame_flag_verify_team_exists(
		_netgame_flag_race_track,
		0,
		"NETGAME MAP FAILURE: missing race flag [team %d]");
	netgame_flag_verify_team_exists(
		_netgame_flag_race_track,
		1,
		"NETGAME MAP FAILURE: missing race flag [team %d]");

	netgame_flag_verify_no_team_duplicates(
		_netgame_flag_race_track,
		"NETGAME MAP FAILURE: duplicate race track flag [team %d]");

	/* (the team index is not read: both checks count every ctf spawn) */
	netgame_verify_spawn_points(
		game_engine_ctf,
		0,
		4,
		"NETGAME MAP FAILURE: failed to find enough spawn points for ctf team 0 (%d/%d)");
	netgame_verify_spawn_points(
		game_engine_ctf,
		0,
		4,
		"NETGAME MAP FAILURE: failed to find enough spawn points for ctf team 1 (%d/%d)");
	netgame_verify_spawn_points(
		game_engine_slayer,
		0,
		4,
		"NETGAME MAP FAILURE: failed to find enough spawn points for slayer %d/%d");
	netgame_verify_spawn_points(
		game_engine_oddball,
		0,
		4,
		"NETGAME MAP FAILURE: failed to find enough spawn points for oddball %d/%d");
	netgame_verify_spawn_points(
		game_engine_king,
		0,
		4,
		"NETGAME MAP FAILURE: failed to find enough spawn points for king %d/%d");
	netgame_verify_spawn_points(
		game_engine_race,
		0,
		4,
		"NETGAME MAP FAILURE: failed to find enough spawn points for race %d/%d");

	netgame_verify_equipment(
		game_engine_ctf,
		"NETGAME MAP FAILURE: failed to find any equipment for ctf");
	netgame_verify_equipment(
		game_engine_slayer,
		"NETGAME MAP FAILURE: failed to find any equipment for slayer");
	netgame_verify_equipment(
		game_engine_oddball,
		"NETGAME MAP FAILURE: failed to find any equipment for oddball");
	netgame_verify_equipment(
		game_engine_king,
		"NETGAME MAP FAILURE: failed to find any equipment for king");
	netgame_verify_equipment(
		game_engine_race,
		"NETGAME MAP FAILURE: failed to find any equipment for race");

	return;
}

/* port: ENEMY PLAYER NAME COLOR (display.enemy_name_color): "red" or
"classic"; the name under the reticle and the names over heads (hud.c) */
boolean game_engine_enemy_name_red(
	void)
{
	static unsigned long read_at = (unsigned long)-1;
	static boolean red = FALSE;

	/* (read again when Settings changes it) */
	if (read_at != ae_config_player_changes()) /* AE hook */
	{
		read_at = ae_config_player_changes(); /* AE hook */
		red = !csstrcmp(config_string("display.enemy_name_color"), "red");
	}

	return red;
}

static void internal_rasterize_target_name(
	long player_index)
{
	struct player_datum *player;
	long target_player_index;

	player = player_get(player_index);
	target_player_index = NONE;
	if (ae_hud_style_is_ae()) return; /* AE hook */
	if (player->local_player_index != NONE && player->unit_index != NONE)
	{
		target_player_index = find_closest_player_index(player_index);
		if (target_player_index == player_index)
			target_player_index = NONE;
	}

	/* This is drawn once a frame, several frames per tick
	(render_interpolation.c): the hold time counts ticks, as it did on the
	Xbox. */
	{
		static long last_game_times[MAXIMUM_NUMBER_OF_LOCAL_PLAYERS];
		long *last_game_time = NULL;

		if (player->local_player_index >= 0 &&
			player->local_player_index < MAXIMUM_NUMBER_OF_LOCAL_PLAYERS)
		{
			last_game_time = &last_game_times[player->local_player_index];
		}
		if (!last_game_time || *last_game_time != game_time_get())
		{
			if (last_game_time)
				*last_game_time = game_time_get();
	if (player->player_display_index != target_player_index)
	{
		if (player->player_display_count > 0)
			player->player_display_count--;
		if (player->player_display_count == 0)
			player->player_display_index = target_player_index;
	}
	else if (player->player_display_count < 15)
	{
		player->player_display_count++;
	}
		}
	}

	/* port: the name stays on screen for a few ticks after the player
	under the crosshair is gone, and in that time they can leave the game:
	their index then names no player, and reading their name crashed (crash
	reports from 0.8.0b to 0.8.0h, all platforms). The name is dropped. */
	if (player->player_display_index != NONE &&
		!player_try_and_get(player->player_display_index))
	{
		player->player_display_index = NONE;
		player->player_display_count = 0;
	}

	if (player->player_display_index != NONE)
	{
		struct player_datum *target_player = player_get(player->player_display_index);
		wchar_t target_name[12] = { 0 };
		long hold_time = player->player_display_count;
		real alpha;

		if (hold_time >= 10)
			hold_time = 10;
		ustrncpy(target_name, target_player->name, NUMBEROF(target_name) - 1);
		target_name[NUMBEROF(target_name) - 1] = 0;
		alpha = linear_to_non_linear_alpha(hold_time * 0.1f) * 0.5f;
		/* port: ENEMY PLAYER NAME COLOR (display.enemy_name_color) RED,
		the Master Chief Collection's: an enemy's name in red (as the
		over-head names', hud.c); CLASSIC as the game drew it */
		if (game_engine_enemy_name_red() &&
			(!game_engine_has_teams() || target_player->team_index != player->team_index))
		{
			static real_rgb_color const enemy_red = { 1.0f, 0.3f, 0.25f };

			game_engine_rasterize_message_colored(target_name, alpha, &enemy_red);
		}
		else
		{
			game_engine_rasterize_message(target_name, alpha);
		}
	}

	return;
}

static boolean internal_rasterize_score(
	long player_index,
	long message,
	long message_data,
	wchar_t *buffer,
	long buffer_size)
{
	struct player_datum *player;
	struct player_datum *other_player;
	long score;
	long string_list_index;
	wchar_t const *format;
	boolean result;

	result = TRUE;
	player = player_get(player_index);
	score = 0;

	if (game_engine_test_flag(1))
	{
		switch (message)
		{
		case _game_engine_message_multi_kill:
			message = _game_engine_message_multi_kill_with_score;
			break;
		case _game_engine_message_triple_kill:
			message = _game_engine_message_triple_kill_with_score;
			break;
		case _game_engine_message_double_kill:
			message = _game_engine_message_double_kill_with_score;
			break;
		case _game_engine_message_ten_kills_in_a_row:
			message = _game_engine_message_ten_kills_in_a_row_with_score;
			break;
		case _game_engine_message_five_kills_in_row:
			message = _game_engine_message_five_kills_in_row_with_score;
			break;
		case _game_engine_message_killed_enemy:
			message = _game_engine_message_killed_enemy_with_score;
			break;
		default:
			break;
		}

		if (message >= _game_engine_message_multi_kill_with_score &&
			message <= _game_engine_message_killed_enemy_with_score)
		{
			/* port: a client of the distributed netcode replaying the host's
			killing blow: the score the host's game type gave its killer
			(its own has it only once the game type's state comes) */
			if (!network_damage_killer_score(player_index, &score))
				score = game_engine->get_player_score(player_index, TRUE);
		}
	}

	switch (message)
	{
	case _game_engine_message_welcome:
		string_list_index = tag_loaded('ustr', "ui\\multiplayer_game_text");
		if (string_list_index != NONE)
			format = unicode_string_list_get_string(string_list_index, 0x4A);
		else
			format = L"";
		usnprintf(
			buffer,
			buffer_size,
			ustring_format_checked(format, "s"),
			player->name);
		break;
	case _game_engine_message_killed_by_unknown:
		string_list_index = tag_loaded('ustr', "ui\\multiplayer_game_text");
		if (string_list_index != NONE)
			format = unicode_string_list_get_string(string_list_index, 0x4B);
		else
			format = L"";
		usnprintf(
			buffer,
			buffer_size,
			ustring_format_checked(format, "s"),
			player->name);
		break;
	case _game_engine_message_killed_by_biped:
		string_list_index = tag_loaded('ustr', "ui\\multiplayer_game_text");
		if (string_list_index != NONE)
			format = unicode_string_list_get_string(string_list_index, 0x4C);
		else
			format = L"";
		usnprintf(
			buffer,
			buffer_size,
			ustring_format_checked(format, "s"),
			player->name);
		break;
	case _game_engine_message_killed_by_vehicle:
		string_list_index = tag_loaded('ustr', "ui\\multiplayer_game_text");
		if (string_list_index != NONE)
			format = unicode_string_list_get_string(string_list_index, 0x4D);
		else
			format = L"";
		usnprintf(
			buffer,
			buffer_size,
			ustring_format_checked(format, "s"),
			player->name);
		break;
	case _game_engine_message_killed_by_player:
		other_player = player_get(message_data);
		string_list_index = tag_loaded('ustr', "ui\\multiplayer_game_text");
		if (string_list_index != NONE)
			format = unicode_string_list_get_string(string_list_index, 0x4E);
		else
			format = L"";
		usnprintf(
			buffer,
			buffer_size,
			ustring_format_checked(format, "ss"),
			player->name,
			other_player->name);
		break;
	case _game_engine_message_killed_by_friendly_fire:
		other_player = player_get(message_data);
		string_list_index = tag_loaded('ustr', "ui\\multiplayer_game_text");
		if (string_list_index != NONE)
			format = unicode_string_list_get_string(string_list_index, 0x4F);
		else
			format = L"";
		usnprintf(
			buffer,
			buffer_size,
			ustring_format_checked(format, "ss"),
			player->name,
			other_player->name);
		break;
	case _game_engine_message_quit:
		other_player = player_get(message_data);
		string_list_index = tag_loaded('ustr', "ui\\multiplayer_game_text");
		if (string_list_index != NONE)
			format = unicode_string_list_get_string(string_list_index, 0x50);
		else
			format = L"";
		usnprintf(
			buffer,
			buffer_size,
			ustring_format_checked(format, "s"),
			other_player->name);
		break;
	case _game_engine_message_killed_by_self:
		string_list_index = tag_loaded('ustr', "ui\\multiplayer_game_text");
		if (string_list_index != NONE)
			format = unicode_string_list_get_string(string_list_index, 0x51);
		else
			format = L"";
		usnprintf(
			buffer,
			buffer_size,
			ustring_format_checked(format, "s"),
			player->name);
		break;
	case _game_engine_message_killed_friendly:
		other_player = player_get(message_data);
		string_list_index = tag_loaded('ustr', "ui\\multiplayer_game_text");
		if (string_list_index != NONE)
			format = unicode_string_list_get_string(string_list_index, 0x52);
		else
			format = L"";
		usnprintf(
			buffer,
			buffer_size,
			ustring_format_checked(format, "s"),
			other_player->name);
		break;
	case _game_engine_message_multi_kill:
		string_list_index = tag_loaded('ustr', "ui\\multiplayer_game_text");
		if (string_list_index != NONE)
			format = unicode_string_list_get_string(string_list_index, 0x53);
		else
			format = L"";
		ustrncpy(
			buffer,
			format,
			buffer_size);
		game_engine_play_multiplayer_sound(_multiplayer_sound_killtacular_kill);
		break;
	case _game_engine_message_triple_kill:
		string_list_index = tag_loaded('ustr', "ui\\multiplayer_game_text");
		if (string_list_index != NONE)
			format = unicode_string_list_get_string(string_list_index, 0x54);
		else
			format = L"";
		ustrncpy(
			buffer,
			format,
			buffer_size);
		game_engine_play_multiplayer_sound(_multiplayer_sound_triple_kill);
		break;
	case _game_engine_message_double_kill:
		string_list_index = tag_loaded('ustr', "ui\\multiplayer_game_text");
		if (string_list_index != NONE)
			format = unicode_string_list_get_string(string_list_index, 0x55);
		else
			format = L"";
		ustrncpy(
			buffer,
			format,
			buffer_size);
		game_engine_play_multiplayer_sound(_multiplayer_sound_double_kill);
		break;
	case _game_engine_message_ten_kills_in_a_row:
		string_list_index = tag_loaded('ustr', "ui\\multiplayer_game_text");
		if (string_list_index != NONE)
			format = unicode_string_list_get_string(string_list_index, 0x56);
		else
			format = L"";
		ustrncpy(
			buffer,
			format,
			buffer_size);
		game_engine_play_multiplayer_sound(_multiplayer_sound_running_riot);
		break;
	case _game_engine_message_five_kills_in_row:
		string_list_index = tag_loaded('ustr', "ui\\multiplayer_game_text");
		if (string_list_index != NONE)
			format = unicode_string_list_get_string(string_list_index, 0x57);
		else
			format = L"";
		ustrncpy(
			buffer,
			format,
			buffer_size);
		game_engine_play_multiplayer_sound(_multiplayer_sound_killing_spree);
		break;
	case _game_engine_message_killed_enemy:
		other_player = player_get(message_data);
		string_list_index = tag_loaded('ustr', "ui\\multiplayer_game_text");
		if (string_list_index != NONE)
			format = unicode_string_list_get_string(string_list_index, 0x58);
		else
			format = L"";
		usnprintf(
			buffer,
			buffer_size,
			ustring_format_checked(format, "s"),
			other_player->name);
		break;
	case _game_engine_message_multi_kill_with_score:
		string_list_index = tag_loaded('ustr', "ui\\multiplayer_game_text");
		if (string_list_index != NONE)
			format = unicode_string_list_get_string(string_list_index, 0x59);
		else
			format = L"";
		usnprintf(
			buffer,
			buffer_size,
			ustring_format_checked(format, "d"),
			score);
		game_engine_play_multiplayer_sound(_multiplayer_sound_killtacular_kill);
		break;
	case _game_engine_message_triple_kill_with_score:
		string_list_index = tag_loaded('ustr', "ui\\multiplayer_game_text");
		if (string_list_index != NONE)
			format = unicode_string_list_get_string(string_list_index, 0x5A);
		else
			format = L"";
		usnprintf(
			buffer,
			buffer_size,
			ustring_format_checked(format, "d"),
			score);
		game_engine_play_multiplayer_sound(_multiplayer_sound_triple_kill);
		break;
	case _game_engine_message_double_kill_with_score:
		string_list_index = tag_loaded('ustr', "ui\\multiplayer_game_text");
		if (string_list_index != NONE)
			format = unicode_string_list_get_string(string_list_index, 0x5B);
		else
			format = L"";
		usnprintf(
			buffer,
			buffer_size,
			ustring_format_checked(format, "d"),
			score);
		game_engine_play_multiplayer_sound(_multiplayer_sound_double_kill);
		break;
	case _game_engine_message_ten_kills_in_a_row_with_score:
		string_list_index = tag_loaded('ustr', "ui\\multiplayer_game_text");
		if (string_list_index != NONE)
			format = unicode_string_list_get_string(string_list_index, 0x5C);
		else
			format = L"";
		usnprintf(
			buffer,
			buffer_size,
			ustring_format_checked(format, "d"),
			score);
		game_engine_play_multiplayer_sound(_multiplayer_sound_running_riot);
		break;
	case _game_engine_message_five_kills_in_row_with_score:
		string_list_index = tag_loaded('ustr', "ui\\multiplayer_game_text");
		if (string_list_index != NONE)
			format = unicode_string_list_get_string(string_list_index, 0x5D);
		else
			format = L"";
		usnprintf(
			buffer,
			buffer_size,
			ustring_format_checked(format, "d"),
			score);
		game_engine_play_multiplayer_sound(_multiplayer_sound_killing_spree);
		break;
	case _game_engine_message_killed_enemy_with_score:
		other_player = player_get(message_data);
		string_list_index = tag_loaded('ustr', "ui\\multiplayer_game_text");
		if (string_list_index != NONE)
			format = unicode_string_list_get_string(string_list_index, 0x5E);
		else
			format = L"";
		usnprintf(
			buffer,
			buffer_size,
			ustring_format_checked(format, "sd"),
			other_player->name,
			score);
		break;
	case _game_engine_message_odd_man_out:
		string_list_index = tag_loaded('ustr', "ui\\multiplayer_game_text");
		if (string_list_index != NONE)
			format = unicode_string_list_get_string(string_list_index, 0x5F);
		else
			format = L"";
		ustrncpy(
			buffer,
			format,
			buffer_size);
		break;
	case _game_engine_message_out_of_lives:
		string_list_index = tag_loaded('ustr', "ui\\multiplayer_game_text");
		if (string_list_index != NONE)
			format = unicode_string_list_get_string(string_list_index, 0x60);
		else
			format = L"";
		ustrncpy(
			buffer,
			format,
			buffer_size);
		break;
	case _game_engine_message_respawn_timer:
		string_list_index = tag_loaded('ustr', "ui\\multiplayer_game_text");
		if (string_list_index != NONE)
			format = unicode_string_list_get_string(string_list_index, 0x61);
		else
			format = L"";
		usnprintf(
			buffer,
			buffer_size,
			ustring_format_checked(format, "d"),
			message_data);
		break;
	case _game_engine_message_waiting_for_space_to_clear:
		string_list_index = tag_loaded('ustr', "ui\\multiplayer_game_text");
		if (string_list_index != NONE)
			format = unicode_string_list_get_string(string_list_index, 0x62);
		else
			format = L"";
		ustrncpy(
			buffer,
			format,
			buffer_size);
		break;
	case _game_engine_message_player_quit_self:
		string_list_index = tag_loaded('ustr', "ui\\multiplayer_game_text");
		if (string_list_index != NONE)
			format = unicode_string_list_get_string(string_list_index, 0x63);
		else
			format = L"";
		ustrncpy(
			buffer,
			format,
			buffer_size);
		break;
	case _game_engine_message_press_back_for_score:
		string_list_index = tag_loaded('ustr', "ui\\multiplayer_game_text");
		if (string_list_index != NONE)
			format = unicode_string_list_get_string(string_list_index, 0x64);
		else
			format = L"";
		ustrncpy(
			buffer,
			format,
			buffer_size);
		ae_key_prompts_score_text(player_index, buffer, buffer_size); /* AE hook */
		break;
	default:
		result = FALSE;
		break;
	}

	buffer[buffer_size - 1] = 0;
	return result;
}

static long adjust_score_for_ranking(
	long score,
	long player_index)
{
	struct player_datum *player;
	long result = 0;

	match_assert(
		"c:\\halo\\SOURCE\\game\\game_engine.c",
		0x29D,
		player_index!=NONE);

	player = player_get(player_index);
	if (score < -1000)
		score = -1000;
	score += 1000;
	if (player->statistics.deaths <
		global_variant.universal_variant.lives)
	{
		result = 0x40000000;
	}
	if (!player->quit_out_of_game)
		result |= 0x20000000;

	return result | score;
}

static long item_collection_get_total(
	struct tag_block const *permutations)
{
	struct item_permutation_definition const *permutation =
		(struct item_permutation_definition const *)xbox_pointer(permutations->address);
	long permutation_count = permutations->count;
	long result = 0;
	long permutation_index;

	for (permutation_index = 0;
		permutation_index < permutation_count;
		permutation_index++)
	{
		result = (long)(
			(real)result + permutation[permutation_index].weight);
	}

	return result;
}

static long random_item(
	long item_collection_index)
{
	struct item_collection_definition *definition =
		item_collection_definition_get(item_collection_index);
	struct tag_block *permutations = &definition->permutations;
	long permutation_count = permutations->count;
	long remaining_weight = seed_random_range(
		get_global_random_seed_address(),
		0,
		(short)item_collection_get_total(permutations));
	struct item_permutation_definition const *permutation =
		xbox_pointer(permutations->address);
	long permutation_index = 0;

	while (permutation_index < permutation_count)
	{
		remaining_weight =
			(long)((real)remaining_weight -
				permutation[permutation_index].weight);
		if (remaining_weight < 0)
			return permutation[permutation_index].item.index;

		permutation_index++;
	}

	return NONE;
}


/* port: how often a netgame equipment entry respawns, in ticks: its own
spawn time, else its item collection's, else 30 seconds; every 30 seconds
while the gametype's PRACTICE MODE is on (_game_variant_practice_bit, as
Halo 1: NHE's Practice Mode). Shared by game_engine_update_item_spawn and the
item timers (item_timers.c) so the timers stay exact. Game time and gametype
state only, so every machine agrees */
long game_engine_item_respawn_period(
	struct scenario_netgame_equipment const *equipment)
{
	long respawn_period = 30 * TICKS_PER_SECOND;

	if (game_engine_practice())
		return respawn_period;

	if (equipment->spawn_time != 0)
	{
		respawn_period = equipment->spawn_time * TICKS_PER_SECOND;
	}
	else if (equipment->item_collection.index != NONE)
	{
		struct item_collection_definition *item_collection =
			item_collection_definition_get(equipment->item_collection.index);

		if (item_collection->spawn_time != 0)
			respawn_period = item_collection->spawn_time * TICKS_PER_SECOND;
	}

	return ae_h2_match_item_respawn_period(respawn_period); /* AE hook */
}

/* port: the item each of the level's places made last. A Forge session keeps
the items lying about (game_engine_update_purge), so a place makes no other
while its last one still lies there: each made one more every respawn, until a
map of many places ran out of objects in minutes */
static long forge_session_items[1024];

static boolean forge_session_item_waits(
	long equipment_index)
{
	extern int g_forge_session_enabled;
	struct item_datum *item;

	if (!g_forge_session_enabled || !game_time_get())
		return FALSE;
	/* (past those kept: the ones made as the level began are all there are) */
	if (equipment_index >= NUMBEROF(forge_session_items))
		return TRUE;
	/* (0: it has made none yet) */
	if (!forge_session_items[equipment_index])
		return FALSE;
	item = (struct item_datum *)object_try_and_get_and_verify_type(forge_session_items[equipment_index],
		_object_mask_item);

	return item && !TEST_FLAG(item->item.flags, _item_attached_to_unit_bit);
}

static void game_engine_update_item_spawn(
	void)
{
	struct scenario *scenario = global_scenario_get();
	/* port: a long counter, for a map's long count */
	long equipment_index;

	/* a client of the distributed netcode has the host's items
	(port/linux/game/network_distributed.c) */
	if (network_game_distributed_client())
		return;
	if (firefight_active() && scenario->type == _scenario_type_multiplayer)
		return;
	ae_spawners_tick(); /* AE hook */

	for (equipment_index = 0;
		equipment_index < scenario->netgame_equipment.count;
		equipment_index++)
	{
		struct scenario_netgame_equipment *equipment =
			TAG_BLOCK_GET_ELEMENT(
				&scenario->netgame_equipment,
				equipment_index,
				struct scenario_netgame_equipment);
		if (match_game_type(
			game_engine_get_type(),
			NUMBEROF(equipment->game_type),
			equipment->game_type) &&
			/* port: (Forge's to make again: forge_respawn_managed_at) */
			!forge_respawn_managed_at(equipment->position.x, equipment->position.y, equipment->position.z, 0))
		{
			long respawn_period = game_engine_item_respawn_period(equipment);

			if (ae_spawners_update_entry(equipment_index, equipment)) continue; /* AE hook */

			if (((game_time_get() + item_timers_equipment_phase(equipment_index)) % respawn_period == 0 || ae_h2_match_items_reset_now()) && !forge_session_item_waits(equipment_index)) /* AE hook */
			{
				long definition_index =
					random_item(equipment->item_collection.index);
				struct object_placement_data placement_data;
				long object_index;

				/* port: the map's weapons swapped for the host's Tag
				Injector multiplayer profile's (tag_multiplayer.c) */
				definition_index = tag_multiplayer_netgame_item(equipment_index, definition_index);

				/* port: the gametype's no weapons on the map */
				if (definition_index != NONE && game_variant_options_get()->no_map_weapons &&
					object_definition_get(definition_index)->object.type == _object_type_weapon)
				{
					continue;
				}
				if (ae_gametype_skips_map_item(definition_index)) continue; /* AE hook */
				definition_index = ae_pack_spawn_definition(equipment_index, definition_index); /* AE hook */
				object_placement_data_new(
					&placement_data,
					definition_index,
					NONE);
				placement_data.position = equipment->position;
				if (mcc_cache_tags_loaded())
					vector3d_from_angle(&placement_data.forward, equipment->facing);
				/* port: Halo PC faces a Custom Edition map's items the way
				their placements do, where the Xbox copied only the position */
#ifdef HALO_CUSTOM_EDITION
				if (cache_file_tags_are_ce() || ae_layout_equipment_faces(equipment->flags)) /* AE hook */
					vector3d_from_angle(&placement_data.forward, equipment->facing);
#endif
				object_index = object_new(&placement_data);
				if (object_index != NONE)
				{
					struct item_datum *item = item_get(object_index);

					if (equipment_index < NUMBEROF(forge_session_items))
						forge_session_items[equipment_index] = object_index;
					object_set_garbage(object_index, FALSE);
					if (TEST_FLAG(
						equipment->flags,
						_equipment_created_at_rest_bit))
					{
						SET_FLAG(item->object.flags, _object_at_rest_bit, TRUE);
					}
					item->item.last_owned_time +=
						respawn_period - 30 * TICKS_PER_SECOND;
					ae_medals_item_spawned(object_index); /* AE hook */
					ae_grenade_shot_item_spawned(object_index); /* AE hook */
				}
			}
		}
	}

	return;
}

static void handle_custom_starting_equipment(
	long unit_index,
	long *fragmentation_grenade_count,
	long *plasma_grenade_count)
{
	struct scenario *scenario = global_scenario_get();
	long starting_equipment_index;

	for (starting_equipment_index = 0;
		starting_equipment_index < scenario->scenario_starting_equipment.count;
		starting_equipment_index++)
	{
		struct scenario_starting_equipment *starting_equipment = TAG_BLOCK_GET_ELEMENT(
			&scenario->scenario_starting_equipment,
			starting_equipment_index,
			struct scenario_starting_equipment);

		if (match_game_type(
			game_engine_get_type(),
			4,
			starting_equipment->game_type))
		{
			boolean first_weapon = TRUE;
			long item_collection_index;

			/* January visits the first five of the six item collections */
			for (item_collection_index = 0;
				item_collection_index < 5;
				item_collection_index++)
			{
				if (starting_equipment->item_collection[item_collection_index].index != NONE)
				{
					long definition_index = random_item(
						starting_equipment->item_collection[item_collection_index].index);
					long weapon_index;
					struct object_placement_data placement_data;

					object_placement_data_new(
						&placement_data,
						definition_index,
						NONE);
					weapon_index = object_new(&placement_data);
					if (weapon_index != NONE)
					{
						struct object_datum *weapon = object_get_and_verify_type(
							weapon_index,
							_object_mask_item);

						if (!first_weapon &&
							unit_has_weapon_definition_index(
								unit_index,
								weapon->definition_index))
						{
							object_delete(weapon_index);
						}
						else
						{
							unit_add_weapon_to_inventory(
								unit_index,
								weapon_index,
								first_weapon ? 2 : 0);
							first_weapon = FALSE;
						}
					}
				}
			}

			if (TEST_FLAG(starting_equipment->flags, _netgame_starting_equipment_flag_no_grenades_bit))
			{
				*fragmentation_grenade_count = 0;
				*plasma_grenade_count = 0;
			}

			if (TEST_FLAG(starting_equipment->flags, _netgame_starting_equipment_flag_plasma_greandes_bit))
			{
				*plasma_grenade_count += *fragmentation_grenade_count;
				*fragmentation_grenade_count = 0;
			}

			break;
		}
	}

	return;
}

/* port: a custom loadout's weapon's place in the globals' weapon list
(game_engine_h's _loadout_weapon_*, from the assault rifle); random: one
of those the map has (and port/linux/game/gun_game.c's weapons) */
long game_engine_loadout_weapon_definition(
	byte weapon)
{
	static short const list_indices[] =
	{
		_weapon_list_assault_rifle, _weapon_list_pistol, _weapon_list_shotgun, _weapon_list_sniper_rifle,
		_weapon_list_rocket_launcher, _weapon_list_plasma_pistol, _weapon_list_plasma_rifle, _weapon_list_needler
	};
	short index;

	if (weapon >= NUMBER_OF_LOADOUT_WEAPONS) /* AE hook */
		return ae_map_loadout_weapon(weapon, list_index_to_weapon_definition_index(_weapon_list_flamethrower), list_index_to_weapon_definition_index(_weapon_list_rocket_launcher)); /* AE hook */
	if (weapon == _loadout_weapon_random)
	{
		long available[NUMBEROF(list_indices)];
		short count = 0;

		for (index = 0; index < NUMBEROF(list_indices); index++)
		{
			long definition_index = list_index_to_weapon_definition_index(list_indices[index]);

			if (definition_index != NONE)
				available[count++] = definition_index;
		}
		return count ? available[local_random_range(0, count)] : NONE;
	}
	index = (short)(weapon - _loadout_weapon_assault_rifle);
	return index >= 0 && index < NUMBEROF(list_indices) ? list_index_to_weapon_definition_index(list_indices[index]) :
		NONE;
}

/* port: the unit's weapons the loadout's (its others gone): the primary,
then the secondary */
static void game_engine_give_loadout(
	long unit_index)
{
	struct game_variant_options const *options = game_variant_options_get();
	byte const weapons[2] = { options->primary_weapon, options->secondary_weapon };
	boolean first = TRUE;
	/* port: weapon pack: the pack's weapon this unit was given, if any (debug.weapon_pack_ground) */
	long pack_definition_given = NONE;
	short index;

	unit_delete_all_weapons(unit_index);
	for (index = 0; index < 2; index++)
	{
		long definition_index = game_engine_loadout_weapon_definition(weapons[index]);
		struct object_placement_data placement_data;
		long weapon_index;
		/* port: weapon pack: a slot the gametype gives to the pack (pack_loadout) gets the pack's weapon 0
		where the pack was added to this map; anywhere else its definition is NONE and the stock value above
		stays: the fallback (an assault rifle, a pistol) */
		short pack_slot = game_engine_pack_loadout_slot(index) ? game_engine_pack_loadout_weapon_slot(index) : 0;
		long pack_definition_index = pack_slot ? ae_weapon_ids_give_definition((unsigned int)pack_slot, "a loadout give") : NONE; /* AE hook */

		if (pack_definition_index != NONE)
			definition_index = pack_definition_index;
		if (definition_index == NONE)
			continue;
		object_placement_data_new(&placement_data, definition_index, NONE);
		/* (not the weapon set's: game_engine_remap_weapon) */
		game_engine_giving_loadout = TRUE;
		weapon_index = object_new(&placement_data);
		game_engine_giving_loadout = FALSE;
		if (weapon_index == NONE)
			continue;
		if (!first && unit_has_weapon_definition_index(unit_index, definition_index))
			object_delete(weapon_index);
		else if (unit_add_weapon_to_inventory(unit_index, weapon_index, first ? 2 : 0))
		{
			first = FALSE;
			/* port: weapon pack: (the first of each slot on a map is logged) */
			if (pack_definition_index != NONE)
			{
				ae_weapon_pack_loadout_given(index, definition_index);
				pack_definition_given = definition_index;
			}
		}
		else
			object_delete(weapon_index);
	}
	/* port: weapon pack: debug.weapon_pack_ground (a test aid, for pictures): one more of the pack's weapon
	lies two steps ahead of each local player given one, and of each given none in a game asking for the pack
	without giving it (BATTLE RIFLE ON MAP): a few steps onto it show the swap prompt (two weapons held) or pick it
	up (one). Only where this machine makes the game's objects (a host, or no network game): ignored on a client */
	if (config_boolean("debug.weapon_pack_ground") && game_connection() != _game_connection_network_client)
	{
		struct unit_datum const *unit = unit_get(unit_index);
		long ground_definition_index = pack_definition_given != NONE ? pack_definition_given :
			ae_weapon_ids_give_definition((unsigned int)ae_weapon_slots_first(ae_weapon_pack_played_mask()), "a ground test aid"); /* AE hook */

		if (ground_definition_index != NONE && unit->unit.player_index != NONE &&
			player_get(unit->unit.player_index)->local_player_index != NONE)
		{
			struct object_placement_data placement_data;

			object_placement_data_new(&placement_data, ground_definition_index, NONE);
			placement_data.position = unit->object.position;
			placement_data.position.x += 1.6f * unit->object.forward.i;
			placement_data.position.y += 1.6f * unit->object.forward.j;
			placement_data.position.z += 0.4f;
			object_new(&placement_data);
		}
	}
}

/* port: the grenades of a kind a player spawns with: the gametype's own
(game_variant_options' starting grenades), up to what a player carries,
else the count the game gave */
static long game_engine_starting_grenade_count(
	byte starting_grenades,
	long count,
	struct game_globals_grenade const *grenade)
{
	if (starting_grenades == _starting_grenades_game || starting_grenades >= NUMBER_OF_STARTING_GRENADES_VALUES)
		return count;
	/* port: a map with no entry for this grenade: under the fallback's
	maximum (game_engine_postspawn_player_update's 4) */
	return MIN(starting_grenades - 1, grenade ? grenade->maximum_count : 4);
}

void game_engine_postspawn_player_update(
	long player_index)
{
	struct player_datum *player;
	long unit_index;
	struct game_globals_grenade *fragmentation_grenade;
	struct game_globals_grenade *plasma_grenade;
	long fragmentation_grenade_count;
	long plasma_grenade_count;

	if (!game_engine)
		return;

	ae_fireteam_player_spawned(player_index); /* AE hook */
	if (game_engine->player_update)
	{
		game_engine->player_update(player_index);
		return;
	}

	player = player_get(player_index);
	unit_index = player->unit_index;
	fragmentation_grenade = NULL;
	plasma_grenade = NULL;
	if (scenario_get_game_globals()->grenades.count > _unit_grenade_covenant_plasma)
	{
		fragmentation_grenade = TAG_BLOCK_GET_ELEMENT(
			&scenario_get_game_globals()->grenades,
			_unit_grenade_human_fragmentation,
			struct game_globals_grenade);
		plasma_grenade = TAG_BLOCK_GET_ELEMENT(
			&scenario_get_game_globals()->grenades,
			_unit_grenade_covenant_plasma,
			struct game_globals_grenade);
		plasma_grenade_count = plasma_grenade->maximum_count;
		fragmentation_grenade_count = fragmentation_grenade->maximum_count;
	}
	else
	{
		plasma_grenade_count = 4;
		fragmentation_grenade_count = 4;
	}

	if (TEST_FLAG(game_engine_globals.flags, _game_engine_9_or_more_players_bit))
	{
		fragmentation_grenade_count = 1;
		plasma_grenade_count = 1;
	}
	else if (TEST_FLAG(game_engine_globals.flags, _game_engine_5_or_more_players_bit))
	{
		fragmentation_grenade_count = 2;
		plasma_grenade_count = 2;
	}

	{
		long starting_fragmentation_grenade_count =
			fragmentation_grenade_count;
		long starting_plasma_grenade_count = 0;

#ifdef HALO_CUSTOM_EDITION
		/* port: Halo PC spawns a player with each grenade's multiplayer
		spawn default from the globals (mp_spawn_default: 2 fragmentation
		and 0 plasma grenades in its maps), at most the counts above, where
		the Xbox gives every fragmentation grenade a player can carry. A
		Custom Edition map plays as Halo PC's */
		if (cache_file_tags_are_ce())
		{
			starting_fragmentation_grenade_count = fragmentation_grenade->mp_spawn_default;
			starting_plasma_grenade_count = plasma_grenade->mp_spawn_default;
		}
#endif

		/* port: the host's Tag Injector multiplayer profile's loadout
		(tag_multiplayer.c), else a custom loadout's weapons
		(game_variant_options) */
		if (tag_multiplayer_give_loadout(unit_index))
		{
		}
		else if (game_variant_options_get()->loadout == _loadout_custom)
		{
			game_engine_give_loadout(unit_index);
#ifdef HALO_GAME_BROWSER
			/* port: a melee-only Bomb game's sword, if the map has one */
			game_engine_bomb_give_sword(unit_index);
#endif
		}
		else if (!TEST_FLAG(global_variant.universal_variant.flags, _game_variant_generic_starting_equipment_bit))
		{
			handle_custom_starting_equipment(
				unit_index,
				&starting_fragmentation_grenade_count,
				&starting_plasma_grenade_count);
		}

		/* port: the gametype's starting grenades (universal_variant.
		starting_frags: 1-4 frags, the MIN below keeping the player count's
		rule; none at all; other values the game's rule) */
		if (global_variant.universal_variant.starting_frags == STARTING_GRENADES_NONE)
		{
			starting_fragmentation_grenade_count = 0;
			starting_plasma_grenade_count = 0;
		}
		else if (global_variant.universal_variant.starting_frags >= 1 &&
			global_variant.universal_variant.starting_frags <= 4)
		{
			starting_fragmentation_grenade_count = global_variant.universal_variant.starting_frags;
		}

		if (game_engine_infinite_grenades_internal())
		{
			starting_plasma_grenade_count =
				plasma_grenade_count;
			starting_fragmentation_grenade_count =
				fragmentation_grenade_count;
		}

		if (unit_index != NONE)
		{
			struct unit_datum *unit = object_get_and_verify_type(
				unit_index,
				_object_mask_unit);
			unsigned char ae_starting_frags, ae_starting_plasmas; /* AE hook */

			ae_ext_starting_grenades(ae_variant_ext_game(), global_variant.universal_variant.starting_frags, &ae_starting_frags, &ae_starting_plasmas); /* AE hook: STARTING FRAGS and STARTING PLASMAS */
			switch (global_variant.universal_variant.weapon_set)
			{
			case _game_engine_weapons_plasma_weapons:
				starting_plasma_grenade_count +=
					starting_fragmentation_grenade_count;
				starting_fragmentation_grenade_count = 0;
				break;
			case _game_engine_weapons_human:
				starting_fragmentation_grenade_count +=
					starting_plasma_grenade_count;
				starting_plasma_grenade_count = 0;
				break;
			case _game_engine_weapons_no_grenades:
				if (!game_engine_infinite_grenades_internal())
				{
					starting_fragmentation_grenade_count = 0;
					starting_plasma_grenade_count = 0;
				}
				break;
			}

			if (global_variant.universal_variant.starting_frags >= 1 && global_variant.universal_variant.starting_frags <= 4) { fragmentation_grenade_count = MAX(fragmentation_grenade_count, MIN(starting_fragmentation_grenade_count, fragmentation_grenade->maximum_count)); plasma_grenade_count = MAX(plasma_grenade_count, MIN(starting_plasma_grenade_count, plasma_grenade->maximum_count)); } /* AE hook */
			starting_fragmentation_grenade_count = MIN(
				starting_fragmentation_grenade_count,
				fragmentation_grenade_count);
			starting_plasma_grenade_count = MIN(
				starting_plasma_grenade_count,
				plasma_grenade_count);
			/* port: a gametype's FRAG GRENADES and PLASMA GRENADES, over the
			player count's, the weapon set's and the map's (infinite grenades
			then keep them from running out) */
			starting_fragmentation_grenade_count = game_engine_starting_grenade_count(
				ae_starting_frags, /* AE hook */
				starting_fragmentation_grenade_count,
				fragmentation_grenade);
			starting_plasma_grenade_count = game_engine_starting_grenade_count(
				ae_starting_plasmas, /* AE hook */
				starting_plasma_grenade_count,
				plasma_grenade);
			unit->unit.grenade_counts[
				_unit_grenade_human_fragmentation] =
				(char)starting_fragmentation_grenade_count;
			unit->unit.grenade_counts[
				_unit_grenade_covenant_plasma] =
				(char)starting_plasma_grenade_count;
			/* port: and MCC's expanded grenade types (mcc_player.c) */
			mcc_player_postspawn_grenades(unit_index,
				global_variant.universal_variant.weapon_set == _game_engine_weapons_no_grenades &&
				!game_engine_infinite_grenades_internal());
		}
		/* port: the game's first spawn's weapons and grenades, in the log */
		game_engine_log_first_spawn(unit_index, fragmentation_grenade_count, plasma_grenade_count);
	}
	/* port: an OpenCE gametype's mode's equipment (Gun Game's weapon,
	Infection's skull: port/linux/game/game_modes.c) */
	game_modes_postspawn(player_index);

	/* port: firefight */
	if (firefight_active())
		firefight_postspawn_player_update(player_index);

	return;
}




boolean game_engine_get_state_message(
	long player_index,
	wchar_t *message,
	long message_character_count)
{
	struct player_datum *player;
	long state_message_parameter;
	long state_message;
	long respawn_timer;
	boolean result = FALSE;

	if (game_engine)
	{
		player = player_get(player_index);

		if (player->state_message >= _game_engine_message_odd_man_out &&
			player->state_message <=
				_game_engine_message_waiting_for_space_to_clear)
		{
			player->state_message = NONE;
		}

		if (player->unit_index == NONE)
		{
			boolean ae_downed_result;

			if (ae_revive_hud_state_message(player_index, message, message_character_count, &ae_downed_result)) return ae_downed_result; /* AE hook */
			state_message_parameter = 0;
			if (player->quit_out_of_game == TRUE)
				state_message = _game_engine_message_player_quit_self;
			else if (game_engine_player_is_out_of_lives(player_index))
				state_message = _game_engine_message_out_of_lives;
			else if (game_engine_player_is_odd_man_out(player_index))
				state_message = _game_engine_message_odd_man_out;
			else if (player->respawn_timer > AE_BOMB_SND_NO_RESPAWN_TICKS / 2 || ae_round_player_out(player_index)) /* AE hook */
				state_message = _game_engine_message_out_of_lives; /* AE hook */
			else
			{
				respawn_timer = player->respawn_timer;
				if (respawn_timer > 0)
				{
					state_message = _game_engine_message_respawn_timer;
					state_message_parameter = respawn_timer / TICKS_PER_SECOND;
				}
				else
					state_message =
						_game_engine_message_waiting_for_space_to_clear;
			}

			result = multiplayer_message_internal(
				player_index,
				state_message,
				state_message_parameter,
				message,
				message_character_count);
		}
		else if (game_time_get() < 15 * TICKS_PER_SECOND)
		{
			result = multiplayer_message_internal(
				player_index,
				_game_engine_message_press_back_for_score,
				NONE,
				message,
				message_character_count);
		}
		else if (player->state_message != NONE)
		{
			result = multiplayer_message_internal(
				player_index,
				player->state_message,
				player->state_message_player_index,
				message,
				message_character_count);
		}
	}

	return result;
}

/* port: a distributed client's players spawn when the host spawns them
(network_player_attach_unit), but their respawn countdown runs here as it
does on the host (game_engine_should_spawn_player), for the hud's count and
its sounds: it stops a tick short, where the host's unit ends it */
void game_engine_client_respawn_countdown(
	long player_index)
{
	struct player_datum *player;

	if (!game_engine)
		return;
	player = player_get(player_index);
	if (player->quit_out_of_game == TRUE ||
		(player->statistics.deaths == 0 && player->dead_unit_index == NONE) ||
		player->respawn_timer <= 1 ||
		game_engine_player_is_out_of_lives(player_index) ||
		game_engine_player_is_odd_man_out(player_index) ||
		game_engine_globals.postgame_state == game_engine_mode_postgame_rasterize ||
		game_engine_globals.postgame_state == game_engine_mode_postgame_rasterize_delay)
	{
		return;
	}
	if (game_engine_player_heard(player_index, player) &&
		(player->respawn_timer == 90 || player->respawn_timer == 60 || player->respawn_timer == 30))
	{
		game_engine_play_multiplayer_sound(_multiplayer_sound_countdown_for_respawn);
	}
	player->respawn_timer--;
	if (game_engine_player_heard(player_index, player) && player->respawn_timer == 1)
		game_engine_play_multiplayer_sound(_multiplayer_sound_respawn);

	return;
}

boolean game_engine_should_spawn_player(
	long player_index)
{
	boolean should_spawn = FALSE;

	if (game_engine)
	{
		struct player_datum *player = player_get(player_index);

		if (player->quit_out_of_game == TRUE)
		{
			should_spawn = FALSE;
		}
#ifdef HALO_GAME_BROWSER
		/* port: none during a Bomb goal's blast (game_engine_bomb.c): the
		dead come back as its countdown starts, at their own end */
		else if (game_engine_bomb_holds_spawns())
		{
			should_spawn = FALSE;
		}
#endif
		else if (ae_h2_match_holds_spawn(player_index)) should_spawn = FALSE; /* AE hook */
		/* port: a team switch can leave a dead unit without adding a death to the player's score */
		else if (player->statistics.deaths == 0 && player->dead_unit_index == NONE)
		{
			should_spawn = TRUE;
		}
		else if (game_engine_player_is_out_of_lives(player_index))
		{
			should_spawn = FALSE;
		}
		else if (game_engine_player_is_odd_man_out(player_index))
		{
			should_spawn = FALSE;
		}
		else if (game_engine_globals.postgame_state ==
				game_engine_mode_postgame_rasterize ||
			game_engine_globals.postgame_state ==
				game_engine_mode_postgame_rasterize_delay)
		{
			should_spawn = FALSE;
		}
		else
		{
			long respawn_timer = player->respawn_timer;

			if (respawn_timer > 0)
			{
				if (player->local_player_index != NONE)
				{
					if (respawn_timer == 90)
					{
						game_engine_play_multiplayer_sound(
							_multiplayer_sound_countdown_for_respawn);
					}
					else if (respawn_timer == 60)
					{
						game_engine_play_multiplayer_sound(
							_multiplayer_sound_countdown_for_respawn);
					}
					else if (respawn_timer == 30)
					{
						game_engine_play_multiplayer_sound(
							_multiplayer_sound_countdown_for_respawn);
					}
					else if (respawn_timer == 1)
					{
						game_engine_play_multiplayer_sound(
							_multiplayer_sound_respawn);
					}
				}

				player->respawn_timer--;
				should_spawn = player->respawn_timer == 0;
			}
			else
			{
				should_spawn = TRUE;
			}
		}

		if (should_spawn &&
			game_time_get() > 3 &&
			game_time_get() % 32 !=
				DATUM_INDEX_TO_ABSOLUTE_INDEX(player_index) % 32)
		{
			should_spawn = FALSE;
		}
	}

	return should_spawn;
}

struct game_engine_place game_engine_get_place(
	long player_index,
	enum get_score_type score_type)
{
	struct player_datum *player;
	long group_count;
	boolean tied;
	boolean all_tied;
	struct game_engine_place result;

	player = player_get(player_index);
	all_tied = TRUE;
	tied = FALSE;
	group_count = 1;
	result.place = 0;

	if (game_engine->get_player_score)
	{
		struct data_iterator iterator;
		struct player_datum *other_player;
		/* port: free-for-all team indices run up to the player limit */
		unsigned long team_mask[BIT_VECTOR_SIZE_IN_LONGS(MULTIPLAYER_MAXIMUM_PLAYERS)] = { 0 };
		long score = game_engine->get_player_score(player_index, score_type);

		data_iterator_new(&iterator, player_data);
		other_player = (struct player_datum *)data_iterator_next(&iterator);
		while (other_player)
		{
			boolean different_player;

			if (score_type == _get_score_team)
			{
				different_player =
					other_player->team_index != player->team_index;
			}
			else
				different_player = iterator.datum_index != player_index;

			if (different_player &&
				score_type == _get_score_team)
			{
				/* a team outside the mask (none yet) counts on its own */
				if (VALID_INDEX(other_player->team_index, MULTIPLAYER_MAXIMUM_PLAYERS))
				{
					if (BIT_VECTOR_TEST_FLAG(team_mask, other_player->team_index))
						different_player = FALSE;
					else
						BIT_VECTOR_SET_FLAG(team_mask, other_player->team_index, TRUE);
				}
			}

			if (different_player)
			{
				long other_score = game_engine->get_player_score(
					iterator.datum_index,
					score_type);

				group_count++;
				if (other_score != score)
					all_tied = FALSE;

				if (other_score > score)
					result.place++;
				else if (other_score == score)
					tied = TRUE;
			}

			other_player =
				(struct player_datum *)data_iterator_next(&iterator);
		}

		match_vassert(
			"c:\\halo\\SOURCE\\game\\game_engine.c",
			0x1377,
			!all_tied || tied || group_count == 1,
			"(!all_tied || (tied)) || (1 == group_count)");
	}

	all_tied &= tied;
	result.flags = score_type != _get_score_team
		? 0
		: FLAG(_place_team);
	SET_FLAG(result.flags, _place_tied, tied);
	SET_FLAG(
		result.flags,
		_place_all_tied,
		all_tied);
	SET_FLAG(
		result.flags,
		_place_two_groups,
		group_count == 2);

	return result;
}

static void netgame_verify_spawn_points(
	short game_type,
	short unused_team_index,
	short minimum_count,
	char const *error_message)
{
	short starting_location_count;
	long matching_count;
	short starting_location_index;

	starting_location_count = player_get_starting_location_count();
	matching_count = 0;
	for (starting_location_index = 0;
		starting_location_index < starting_location_count;
		starting_location_index++)
	{
		struct player_starting_location *starting_location =
			player_get_starting_location(starting_location_index);

		if (match_game_type(
			game_type,
			4,
			starting_location->game_types))
		{
			matching_count++;
		}
	}

	if (matching_count < minimum_count)
	{
		error(
			_error_silent,
			error_message,
			matching_count,
			minimum_count);
	}

	return;
}

long game_engine_slayer_write_network_state(byte *buffer, long size);
boolean game_engine_slayer_read_network_state(byte const *buffer, long size, boolean first);
long game_engine_ctf_write_network_state(byte *buffer, long size);
boolean game_engine_ctf_read_network_state(byte const *buffer, long size, boolean first);
long game_engine_oddball_write_network_state(byte *buffer, long size);
boolean game_engine_oddball_read_network_state(byte const *buffer, long size, boolean first);
long game_engine_king_write_network_state(byte *buffer, long size);
boolean game_engine_king_read_network_state(byte const *buffer, long size, boolean first);
long game_engine_race_write_network_state(byte *buffer, long size);
boolean game_engine_race_read_network_state(byte const *buffer, long size, boolean first);
#ifdef HALO_GAME_BROWSER
long game_engine_bomb_write_network_state(byte *buffer, long size);
boolean game_engine_bomb_read_network_state(byte const *buffer, long size, boolean first);
#endif

/* the distributed netcode (port/linux/game/network_damage.c): a player's
score as the game type has it (with its killing blows' messages), 0 for
none */
long game_engine_network_player_score(
	long player_index)
{
	if (!game_engine || !game_engine->get_player_score)
		return 0;
	return game_engine->get_player_score(player_index, TRUE);
}

/* port: the multiplayer score's HUD panel (port/linux/game/campaign_score.c):
the game's kind ("KING OF THE HILL", OpenCE's "INFECTION"), the player's
score as the game type has it ("1:05" on the hill), their place, their
team's standing and the game's time; FALSE with no game engine */
boolean game_engine_hud_score_get(
	long player_index,
	struct game_engine_hud_score *hud_score)
{
	struct player_datum *player = player_try_and_get(player_index);
	struct statistic_buffer entry;
	wchar_t score_string[256];
	wchar_t const *name;
	long ticks;

	csmemset(hud_score, 0, sizeof(*hud_score));
	if (!game_engine || !player)
		return FALSE;
	name = game_modes_variant_kind_name(game_engine_get_variant(), game_variant_options_get(), ae_variant_ext_game());
	if (!name)
	{
		switch (game_engine_get_type())
		{
		case game_engine_ctf: name = L"CAPTURE THE FLAG"; break;
		case game_engine_slayer: name = L"SLAYER"; break;
		case game_engine_oddball: name = L"ODDBALL"; break;
		case game_engine_king: name = L"KING OF THE HILL"; break;
		case game_engine_race: name = L"RACE"; break;
		case game_engine_firefight: name = L"FIREFIGHT"; break;
		default: name = L""; break;
		}
	}
	ustrncpy_terminated(hud_score->kind, name, NUMBEROF(hud_score->kind));
	score_string[0] = 0;
	if (game_engine->format_player_score)
		game_engine->format_player_score(player_index, score_string);
	score_string[NUMBEROF(score_string) - 1] = 0;
	ustrncpy_terminated(hud_score->score, score_string, NUMBEROF(hud_score->score));
	/* (the scoreboard's ranking: 1st, a tie marked) */
	entry = game_engine_get_player_place(player_index);
	hud_score->place = place_get_position(&entry) + 1;
	hud_score->place_tied = is_place_tied(&entry);
	/* (a team game's: the player's team's score against the other's) */
	hud_score->team_standing = _game_engine_hud_no_team;
	if (game_engine_has_teams() && VALID_INDEX(player->team_index, 2))
	{
		long own = game_engine_get_team_score(player->team_index);
		long other = game_engine_get_team_score(1 - player->team_index);

		hud_score->team_standing = own > other ? _game_engine_hud_winning :
			own < other ? _game_engine_hud_losing : _game_engine_hud_tied;
	}
	/* (the time limit's time left, as the title's; else the game's time) */
	hud_score->time_left = game_variant_options_get()->time_limit > 0;
	if (hud_score->time_left)
	{
		ticks = infection_enabled() ? infection_remaining_ticks() :
			game_variant_options_get()->time_limit * 60L * TICKS_PER_SECOND - game_time_get();
	}
	else
	{
		ticks = game_time_get();
	}
	ticks_to_unicode_time_string(MAX(ticks, 0), NUMBEROF(hud_score->time), hud_score->time);
	hud_score->time[NUMBEROF(hud_score->time) - 1] = 0;
	return TRUE;
}

/* the distributed netcode (port/linux/game/network_distributed.c): the
current game type's state (scores, and what else every machine must agree
on), which the host sends its clients; the size written, 0 for none */
long game_engine_write_network_state(
	byte *buffer,
	long size)
{
	long postgame_state;
	long written;

	if (!game_engine || size < (long)sizeof(postgame_state))
		return 0;
	/* whether the game is over, then the game type's */
	postgame_state = game_engine_globals.postgame_state;
	csmemcpy(buffer, &postgame_state, sizeof(postgame_state));
	buffer += sizeof(postgame_state);
	size -= sizeof(postgame_state);
	switch (game_engine_get_type())
	{
	case game_engine_ctf: written = game_engine_ctf_write_network_state(buffer, size); break;
	/* port: (Infection's own state: infection.c) */
	case game_engine_slayer: written = infection_enabled() ? infection_write_network_state(buffer, size) :
		game_engine_slayer_write_network_state(buffer, size); break;
	case game_engine_oddball: written = game_engine_oddball_write_network_state(buffer, size); break;
	case game_engine_king: written = game_engine_king_write_network_state(buffer, size); break;
	case game_engine_race: written = game_engine_race_write_network_state(buffer, size); break;
	case game_engine_firefight: written = firefight_write_network_state(buffer, size); break; /* port: firefight */
#ifdef HALO_GAME_BROWSER
	case game_engine_bomb: written = game_engine_bomb_write_network_state(buffer, size); break;
#endif
	default: written = 0; break;
	}
	return sizeof(postgame_state) + written;
}

/* a client: the host's */
void game_engine_read_network_state(
	byte const *buffer,
	long size)
{
	long postgame_state;
	boolean first;
	boolean read;

	if (!game_engine || size < (long)sizeof(postgame_state))
		return;
	csmemcpy(&postgame_state, buffer, sizeof(postgame_state));
	buffer += sizeof(postgame_state);
	size -= sizeof(postgame_state);
	first = !game_engine_network_state_read;
	switch (game_engine_get_type())
	{
	case game_engine_ctf: read = game_engine_ctf_read_network_state(buffer, size, first); break;
	case game_engine_slayer: read = infection_enabled() ? infection_read_network_state(buffer, size, first) :
		game_engine_slayer_read_network_state(buffer, size, first); break;
	case game_engine_oddball: read = game_engine_oddball_read_network_state(buffer, size, first); break;
	case game_engine_king: read = game_engine_king_read_network_state(buffer, size, first); break;
	case game_engine_race: read = game_engine_race_read_network_state(buffer, size, first); break;
	case game_engine_firefight: read = firefight_read_network_state(buffer, size, first); break; /* port: firefight */
#ifdef HALO_GAME_BROWSER
	case game_engine_bomb: read = game_engine_bomb_read_network_state(buffer, size, first); break;
#endif
	default: read = TRUE; break;
	}
	/* (a state the game type refused is not had: the first it takes is,
	whose events it only takes) */
	if (!read)
	{
#ifdef HALO_PORT_CONSOLE_LIMITS
		/* port: the console's limits (halo_port_limits.h): slayer's and
		ctf's states from a PC host are read; the others' are the PCs' 128
		slots, which this build does not yet fold, so their scores stay this
		machine's own (told once a game type) */
		static long told_types = 0;
		long type = game_engine_get_type();

		if (type >= 0 && type < 32 && !(told_types & (1L << type)))
		{
			told_types |= 1L << type;
			error(3, "cross-play: the host's state of game type %ld (%ld bytes) is not one this build reads",
				type, size);
		}
#endif
		return;
	}
	game_engine_network_state_read = TRUE;
	/* the game ended on the host (after what ended it is shown, as the host
	shows it) */
	if (postgame_state != 0 && game_engine_globals.postgame_state == 0)
		game_engine_end_game();
}

#ifdef HALO_BIG_ENDIAN
/* port: (port/linux/game/network_distributed.h) the state the host sends,
between this machine's byte order and the wire's: whether the game is over,
then the game type's */
void game_engine_network_state_byte_swap(
	byte *buffer,
	long size)
{
	if (!game_engine || size < (long)sizeof(long))
		return;
	distributed_wire_swap(buffer, 1, sizeof(long));
	buffer += sizeof(long);
	size -= sizeof(long);
	switch (game_engine_get_type())
	{
	case game_engine_ctf: game_engine_ctf_network_state_byte_swap(buffer, size); break;
	case game_engine_slayer: game_engine_slayer_network_state_byte_swap(buffer, size); break;
	case game_engine_oddball: game_engine_oddball_network_state_byte_swap(buffer, size); break;
	case game_engine_king: game_engine_king_network_state_byte_swap(buffer, size); break;
	case game_engine_race: game_engine_race_network_state_byte_swap(buffer, size); break;
#ifdef HALO_GAME_BROWSER
	case game_engine_bomb: game_engine_bomb_network_state_byte_swap(buffer, size); break;
#endif
	}
}
#endif
