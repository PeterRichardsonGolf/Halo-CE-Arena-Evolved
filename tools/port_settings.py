"""The port's settings screens, which tools/ce_menus.py writes in place of the
PC version's (port/assets/menus/ce): laid out as its are (rows of a label and
a spinner over its row backgrounds, a line of help for the row chosen,
Defaults, OK and Cancel), with what this port has to set instead of what the
PC version had (no connection speed or texture quality: a window or the full
screen, the frame rate, the keyboard's own controls).

A row's spinner sets one of config.toml's settings (setting=, values=), or of
the profile being edited ("profile.<field>": the controller's settings), by
port/linux/game/menu_functions.c: "port setting load" shows its value,
"port settings save" (OK) writes those changed and applies them, "port
settings defaults" shows the defaults. Controls Setup binds the keyboard and
mouse's controls, by the functions the PC version names for it.
"""

import re
import sys
from pathlib import Path
from xml.sax.saxutils import quoteattr

# (Content Extended's menus, beside this: multiplayer_files)
sys.path.insert(0, str(Path(__file__).resolve().parent))
import content_extended_menus  # noqa: E402

PE = "main_menu/settings_select/player_setup/player_profile_edit"
# the mods' screen, and its rows (_mods); the main menu's items
# (ce/main_menu.xml), MAIN_MENU_ITEM_SPACING apart, in its left column (the
# social column on its right: SOCIAL_HOME), centred in it with the news' and
# Social's hints under them: PLAY (Campaign and Multiplayer, _play), FORGE
# (not yet: a picture alone, greyed, out of the list), THEATER (_theater),
# the PC version's Profiles and Settings, MODS in Credits' place (Credits is
# left out: tools/ce_menus.py's LEFT_OUT), and Quit (their CHILD_OFFSETS);
# the list's order is its up and down's
MODS = "main_menu/mods"
MOD_ROWS = 11
MAIN_MENU_ITEM_LEFT = 30
MAIN_MENU_ITEM_TOP = 176
MAIN_MENU_ITEM_SPACING = 32
MAIN_MENU_ITEMS = ["play", "forge", "theater", "profile", "settings", "mods", "quit_game"]


def main_menu_item_place(item: str) -> tuple:
    """where the main menu's item is, in its left column"""
    return (MAIN_MENU_ITEM_LEFT, MAIN_MENU_ITEM_TOP + MAIN_MENU_ITEM_SPACING * MAIN_MENU_ITEMS.index(item))


PLAY_ITEM_PLACE = main_menu_item_place("play")
MODS_ITEM_PLACE = main_menu_item_place("mods")
THEATER_ITEM_PLACE = main_menu_item_place("theater")
QUIT_ITEM_PLACE = main_menu_item_place("quit_game")
FORGE_ITEM_PLACE = main_menu_item_place("forge")
FORGE_ITEM = "main_menu/main_menu_item_forge"
# PLAY's FIREFIGHT (Content Extended's, after Multiplayer: _play)
FIREFIGHT_ITEM = "main_menu/play/menu_item_firefight"
# PLAY's screen (_play): Campaign's and Multiplayer's items, and Back, where
# the main menu's were
PLAY = "main_menu/play"
# the main menu's social column, right of its items (menu_functions.c's
# "social_home" and "social_home_chat" text boxes, drawn by social_menu.c
# and social_chat.c): your totals and your friends (left, top, width,
# height), and the fork's chat box under them, tall for five lines; Right
# goes into it, Left back. The Halo logo is raised for them (its letters
# from 94 to 167 of its bitmap), on PLAY's screen too, and the build number
# and renderer sit between it and them (ce_menus.py's CHILD_OFFSETS)
SOCIAL_HOME = (316, 160, 304, 110)
SOCIAL_HOME_CHAT = (316, 276, 304, 170)
# the lobby (_lobby): two columns, the game at the top left (LOBBY_PANEL:
# left, top, width, height: its map's picture and name, the gametype and the
# players), the players' rows under it (LOBBY_ROWS: left, top, width, row
# height, row step), and the fork's chat box docked the whole height at the
# right (LOBBY_CHAT; menu_functions.c's lobby_chat_drawn, as the main menu's)
LOBBY_PANEL = (20, 75, 310, 92)
LOBBY_ROWS = (20, 172, 310, 20, 21)
LOBBY_CHAT = (342, 75, 278, 330)
MAIN_MENU_LOGO_TOP = -44
# the Theater (port/linux/REPLAY.md): the replays a host records, its rows
# (_theater)
THEATER = "main_menu/theater"
# the Map Manager (_map_manager): its screens, the map lists' MANAGE MAP
# (in their button bars, left of OK: a text button straight in a list draws
# its words from its middle) and their X and Y, which open it as MANAGE MAP
# does
MAPS = "main_menu/map_manager"
MAP_MANAGE_BUTTON = f"{MAPS}/map_manage_button"
MAP_MANAGE_BUTTON_X = 154
# (the map lists' X and Y open it, as MANAGE MAP does)
MAP_MANAGE_HANDLERS = ['<on event="x" run="port map manage"/>', '<on event="y" run="port map manage"/>']
# the Social screen (_social): the main menu's Y opens it, as its hint says
# (over the news' hint), and Settings' Chat's BLOCKED & MUTED
SOCIAL = "main_menu/social"
SOCIAL_ROWS = 11
# (under the main menu's items, the news' first, about their middle)
NEWS_HINT_PLACE = (MAIN_MENU_ITEM_LEFT + 50, QUIT_ITEM_PLACE[1] + 44)
SOCIAL_HINT_PLACE = (MAIN_MENU_ITEM_LEFT + 137, QUIT_ITEM_PLACE[1] + 44)
# the daily challenge's screens, and PLAY's DAILY CHALLENGE (_daily, _play),
# above Back (wider than the other items, about the same middle;
# menu_functions.c's play_menu_initialize takes it away, and Back up in its
# place, with game.daily_challenge off). Campaign's Back is where the PC
# version has it, the row DAILY CHALLENGE once took
DAILY = "main_menu/daily"
DAILY_ITEM = "main_menu/campaign_select/menu_item_daily"
# (the map lists' DAILY CHALLENGES: a challenge's skulls' icons over its
# level's picture, two rows of five at most, at its top: _daily)
DAILY_LEVEL_SKULL = "main_menu/daily/level_skull_icon"
DAILY_LEVEL_SKULLS = 10
DAILY_LEVEL_SKULL_CHILDREN = [f'<child widget="{DAILY_LEVEL_SKULL}" x="{421 + (index % 5) * 27}" y="{89 + (index // 5) * 26}"/>'
                              for index in range(DAILY_LEVEL_SKULLS)]
CAMPAIGN_BACK_ITEM_PLACE = (192, 391)
# the profile settings' rows, in order: the PC version's nine, ARENA EVOLVED after Network Setup, Gameplay before
# About, then Credits after it (the Steam Workshop is Mods' now: _mods_hub), 78 to 372 (the nine's room,
# to About's top at 342, grown by a row's pitch for the eleventh) so the
# last one's 32-unit highlight stays beside the description panel (its foot,
# 440) and left of the button bar's buttons. Each is
# moved from its tag's top (the second number; Gameplay's is ours) by its
# list's child offset (tools/ce_menus.py's CHILD_OFFSETS)
PROFILE_ROWS = [("name_profile_item", 78), ("controller_setup_profile_item", 111),
                ("gamepads_profile_item", 144), ("mouse_settings_profile_item", 177),
                ("audio_settings_profile_item", 210), ("video_settings_profile_item", 243),
                ("network_settings_profile_item", 277), ("ae_profile_item", None), ("color_profile_item", 277),
                ("gameplay_profile_item", None), ("credits_item", None)]
PROFILE_ROWS_TOP = 78
# (eleven rows: the last's top 33 below the tenth's, the pitch the other rows keep; its 32-unit highlight ends at 437)
PROFILE_ROWS_LAST_TOP = 405


def profile_row_top(row: str) -> int:
    """where a profile settings row is: the rows evenly spaced"""
    index = [name for name, _ in PROFILE_ROWS].index(row)
    return PROFILE_ROWS_TOP + round(index * (PROFILE_ROWS_LAST_TOP - PROFILE_ROWS_TOP) / (len(PROFILE_ROWS) - 1))


def profile_row_offset(row: str) -> int:
    """a PC row's child offset in the list, to its place"""
    return profile_row_top(row) - dict(PROFILE_ROWS)[row]


YES_NO = [("YES", "true"), ("NO", "false")]
ON_OFF = [("ON", "true"), ("OFF", "false")]
# the multiplayer armor colors, in the profile's order (player_profile.c)
SHIELD_COLORS = ["white", "black", "red", "blue", "gray", "yellow", "green", "pink", "purple", "cyan", "cobalt",
                 "orange", "teal", "sage", "brown", "tan", "maroon", "salmon"]
XBOX_BUTTON_STYLES = [("XBOX CLASSIC", "classic"), ("XBOX CLASSIC GEMS", "gems"),
                      ("XBOX CLASSIC FLAT", "xbox_modern"), ("XBOX DUKE", "xbox_duke"),
                      ("XBOX SLIM", "xbox_slim"), ("XBOX 360", "xbox_360"), ("XBOX ONE", "xbox_one")]
PS_BUTTON_STYLES = [("PS DEFAULT", "ps_classic"), ("PS MODERN", "ps_modern"),
                    ("PS GEMS", "ps_gems"), ("PS DARK GEMS", "ps_dark_gems")]
SWITCH_BUTTON_STYLES = [("SWITCH DEFAULT", "switch_classic"), ("SWITCH MODERN", "switch_modern"),
                        ("SWITCH GEMS", "switch_gems")]
SENSITIVITIES = [(f"{value:g}", f"{value:g}") for value in (0.1, 0.15, 0.25, 0.4, 0.5, 0.75, 1, 1.25, 1.5, 1.75, 2, 2.5, 3, 4)]
VOLUMES = [(str(step), f"{step / 10:g}") for step in range(11)]

# Gamepads' BUTTON LAYOUT's values (profile.button_preset)
BUTTON_LAYOUTS = [("DEFAULT", "0"), ("SWAP TRIGGERS", "1"), ("SWAP A, L TRIGGER", "2"), ("SWAP B, L TRIGGER", "3"),
                  ("SWAP B, R STICK", "4"),
                  # (player_profile.h's numbers: Arena Evolved's 16 in their order, then Content Evolved's four,
                  # source/interface/player_ui.c)
                  ("BUMPER JUMPER", "5"), ("FISHSTICKS", "6"), ("HERO", "7"), ("RECON", "8"), ("THE DUKE", "9"),
                  ("ANNIVERSARY", "10"), ("RECLAIMER", "11"), ("ZOOM & SHOOT", "12"), ("BUMP & JUMP", "13"),
                  ("GREEN FINGERS", "14"), ("CUSTOM", "15"), ("BOXER", "16"), ("GREEN THUMB", "17"),
                  ("BUMPER JUMPER (CE)", "18"), ("RECLAIMER (CE)", "19")]

# each screen: its folder below PE, its screen's widget (the name the profile
# menu opens), its header (widget, bitmap), the row spacing, and its rows:
# (label, setting, [(shown, value)], help, platform[, key]): platform is None
# for every platform, else the platforms the row is for, separated by spaces
# ("desktop", "android" (the Android app), "switch", "ps5", "web": the menus'
# platform attribute, port/linux/src/menu_files.c); key names the row's widgets where
# two rows set one setting (one for each platform), else the setting's name does
SCREENS = {
    "video_settings": {
        "screen": "video_settings_screen",
        "header": ("header_profile_video_settings", f"{PE}/video_settings/header_profile_video_settings"),
        "spacing": 30,
        "back_only": True,
        # (sorted into Display, Graphics, User Interface and Extra Effects
        # below: every platform's rows here, the screens' own settings there)
        "rows": [
            ("DISPLAY MODE:", "display.mode",
             [("FULLSCREEN", "fullscreen"), ("BORDERLESS", "borderless"), ("WINDOWED", "windowed")],
             "Fullscreen takes the display; borderless covers it\nwith a window. F11 switches to the window.",
             "desktop"),
            # (read by the Android app as the game starts, which loads the game
            # image built with that renderer: port/android/host/host_main.c)
            ("GRAPHICS BACKEND:", "display.renderer", [("VULKAN", "vulkan"), ("OPENGL", "gl")],
             "How the game draws: Vulkan, or OpenGL ES. Takes\neffect the next time the game starts.",
             "android"),
            # (port/linux/game/menu_tags.c adds the display's resolutions)
            ("RESOLUTION:", "display.resolution", [("NATIVE", "native")],
             "What fullscreen and borderless draw at. Fullscreen\nsets the display to it; borderless scales it.",
             "desktop"),
            # (port/linux/game/menu_tags.c puts the sizes that fit the desktop
            # in place of this one)
            ("WINDOW SIZE:", "display.window_size", [("1280 x 960", "1280x960")],
             "The window's size: 4:3, then 16:10, 16:9 and 21:9\n(its edges can also be dragged).", "desktop"),
            # (port/linux/game/menu_functions.c shows it while the backend
            # shown is Vulkan, and lists the archives in freedreno_drivers
            # after STOCK, as source/interface/ui_widget.c's extra items: the
            # Turnip build the launcher downloads among them; an archive's
            # name left there by hand is kept unless another is chosen:
            # port/android/host/host_vk_driver.c)
            ("VULKAN DRIVER:", "display.vk_driver", [("STOCK", "")],
             "The phone's own driver, or a zip IMPORT DRIVER\nadds. Takes effect the next time the game starts.",
             "android"),
            # (the phone's own is MAXIMUM RESOLUTION below: Android keeps
            # display.resolution_scaling "original", whose lines it sets)
            ("RESOLUTION SCALING:", "display.resolution_scaling",
             [("NATIVE", "native"), ("75%", "75%"), ("50%", "50%"), ("25%", "25%"), ("ORIGINAL", "original")],
             "Native draws at the resolution, 75% to 25% that\npart each way; Original, the Xbox's 480 lines.", "desktop web"),
            # (the PS5's own, first: what the game draws at, no more than the
            # display's mode, port/ps5/host/host_main.c; the Switch's row
            # below has the same setting with its own values)
            ("MAXIMUM RESOLUTION:", "display.resolution_limit",
             [("2160P (4K)", "2160"), ("1440P (2K)", "1440"), ("1080P (FHD)", "1080")],
             "The most lines the game draws at, no more than\nthe display shows. Changes at once.", "ps5",
             "resolution_limit_ps5"),
            # (the phone's: sdl_platform.c's platform_resolution_scale)
            ("MAXIMUM RESOLUTION:", "display.resolution_limit",
             [("NATIVE", "native"), ("2160P (4K)", "2160"), ("1440P (2K)", "1440"), ("1080P (FHD)", "1080"),
              ("720P", "720"), ("480P", "480")],
             "The most lines the game draws at, no more than\nthe screen has. More are sharper, and slower.", "android",
             "resolution_limit_android"),
            ("V-SYNC:", "display.vsync", ON_OFF,
             "Wait for the display between frames, so that the\npicture never tears.", None),
            ("FRAME RATE LIMIT:", "display.max_fps",
             [("AUTO", "0"), ("30", "30"), ("60", "60"), ("120", "120"), ("144", "144"), ("165", "165"),
              ("240", "240"), ("NONE", "-1")],
             "With V-Sync off, the most frames a second. Auto:\ntwice the display's refresh rate.", "desktop web"),
            ("FRAME RATE LIMIT:", "display.max_fps",
             [("AUTO", "0"), ("30", "30"), ("60", "60"), ("120", "120"), ("NONE", "-1")],
             "With V-Sync off, the most frames a second. Auto:\ntwice the display's refresh rate.", "android",
             "max_fps_android"),
            ("SMOOTH MOTION:", "display.interpolation", ON_OFF,
             "Draw a frame for every display refresh, blending\nbetween the game's 30 ticks a second.", None),
            # (the deko3d renderer's screen scale: port/switch/guest/d3d8_dk.c)
            ("RESOLUTION LIMIT:", "display.resolution_limit",
             [("480P", "480"), ("720P", "720"), ("900P", "900"), ("1080P", "1080")],
             "What the game draws at. Shown at 720p in handheld\nand 1080p docked; handheld draws 720p at most.", "switch"),
            # (port/switch/guest/d3d8_dk.c's dynamic_resolution)
            ("DYNAMIC RESOLUTION:", "display.dynamic_resolution", ON_OFF,
             "Draw one step lower while the frame rate would\nfall under 55, and back up once it fits again.", "switch"),
            # (Graphics', with the HUD's rows: Video Setup's own has no room
            # left above its help on the desktop. The game's own counter, main.c's main_framerate_render, which
            # display.show_fps turns on: port/linux/game/frame_rate_display.c)
            ("SHOW FRAMES:", "display.show_fps", ON_OFF,
             "Draw the frame rate at the bottom right of a game,\ncounted over half a second.", None),
            ("HIGH-RES HUD:", "display.high_res_hud", ON_OFF,
             "Draw the HUD from the high-res redraws; off\ndraws the game's own pictures.", None),
            ("HIGH-RES TEXT:", "display.high_res_text", ON_OFF,
             "Draw text and titles with high-res fonts; off\ndraws the game's own.", None),
            ("WIDESCREEN LOADING:", "display.widescreen_loading", ON_OFF,
             "Widen the original loading screen, keeping its\nstock sweep and glow trails.", None),
            ("ANTI-ALIASING:", "display.anti_aliasing",
             [("OFF", "off"), ("FXAA", "fxaa"), ("SMAA", "smaa"), ("SSAA 2X", "ssaa2x"), ("MSAA 2X", "msaa2x"),
              ("MSAA 4X", "msaa4x"), ("MSAA 8X", "msaa8x")],
             "Smooth jagged edges, which the Xbox did not. FXAA\nand SMAA are cheap; SSAA and MSAA are sharper.",
             "desktop"),
            ("ANTI-ALIASING:", "display.anti_aliasing",
             [("OFF", "off"), ("FXAA", "fxaa"), ("MSAA 2X", "msaa2x"), ("MSAA 4X", "msaa4x")],
             "Smooth jagged edges, which the Xbox did not. FXAA\nis cheap; MSAA is sharper.",
             "android web ps5", "anti_aliasing_android"),
            ("TEXTURE FILTERING:", "display.anisotropic_filtering",
             [("OFF", "0"), ("2X", "2"), ("4X", "4"), ("8X", "8"), ("16X", "16")],
             "Keep floors and walls sharp at a grazing angle,\nwhich the Xbox did not. Off: as the Xbox.",
             "desktop android web"),
            # (not the Switch's: its deko3d renderer lights each vertex,
            # port/switch/guest/d3d8_dk.c)
            ("PER-PIXEL LIGHTING:", "display.per_pixel_lighting", ON_OFF,
             "Light models for each pixel, without the facets\nof the Xbox's lighting for each vertex.",
             "desktop android web ps5"),
            # (the OpenGL renderer's: the deko3d and Vulkan ones do not draw
            # its fade up the body, d3d8_gl_set_height_fade)
            ("OVERSHIELD:", "display.overshield_effect", ON_OFF,
             "The overshield rises up the body and stays lit,\nin its own color. Online: the host's choice.",
             "desktop android web"),
            ("MODEL DETAIL:", "display.model_detail", [("STOCK", "stock"), ("NATIVE", "native"), ("HIGHEST", "highest")],
             "Stock picks models' detail by the Xbox's 480 lines;\nnative by this display's; highest, always the best.", None),
            # (the camera's far clip distance, in world units: port/linux/game/draw_distance.c)
            ("DRAW DISTANCE:", "display.draw_distance",
             [("DEFAULT", "1024"), ("MEDIUM", "2048"), ("HIGH", "4096")],
             "How far the level is drawn, in world units:\nDefault 1024 as stock, Medium 2048, High 4096.", None),
            ("SHIELD GLOW:", "display.shield_glow", ON_OFF,
             "Shields light their surroundings as they flare.\nOnline: the host's choice.", None),
            # (Dynamic Lighting's first row: STOCK turns every added light off
            # and hides the other rows, menu_functions.c's
            # dynamic_lighting_rows_show; a help for each value, in turn)
            ("LIGHTING:", "display.shield_glow_intensity",
             [("STOCK", "stock"), ("1X", "default"), ("1.5X", "1.5x"), ("2X", "2x"), ("3X", "light_show")],
             ["Same lighting as original XBOX.", "Enhanced lighting for glowing objects.",
              "I don't even know why this setting's here.", "You know there's flashlights, right?",
              "Look at mr. rave lover over here!"], None),
        ],
    },
    "mouse_settings": {
        "screen": "mouse_settings_screen",
        "header": ("header_profile_mouse_settings", f"{PE}/mouse_settings/header_profile_mouse_settings"),
        "spacing": 30,
        "rows": [
            ("HORIZONTAL SENSITIVITY:", "input.mouse_sensitivity", SENSITIVITIES,
             "How fast the view turns side to side for the\nmouse's movement.", None),
            ("VERTICAL SENSITIVITY:", "input.mouse_vertical_sensitivity", [("SAME", "0")] + SENSITIVITIES,
             "How fast the view turns up and down; Same\nturns it as fast as side to side.", None),
            ("INVERT VERTICAL AXIS:", "input.invert_mouse", YES_NO,
             "Moving the mouse forward looks down.", None),
            ("AIM ASSIST:", "input.mouse_aim_assist", ON_OFF,
             "Slow and drag the view along with a target while\naiming with the mouse, as with a controller.", None),
            ("INSTANT AIM:", "display.direct_camera", ON_OFF,
             "In first person, turn the view the moment the\nmouse moves, not up to two ticks later.", "desktop web"),
            # (port/linux/src/sdl_platform.c's menu_cursor_size; last, as the
            # other platforms have no row in its place)
            ("MENU CURSOR:", "display.menu_cursor",
             [("OFF", "off"), ("SMALL", "small"), ("MEDIUM", "medium"), ("LARGE", "large"),
              ("EXTRA LARGE", "extra_large")],
             "The menus' blue arrow for the mouse, and its size;\nOff shows the system's pointer.", "desktop"),
        ],
    },
    "audio_settings": {
        "screen": "audio_settings_screen",
        "header": ("header_profile_audio_settings", f"{PE}/audio_settings/header_profile_audio_settings"),
        "spacing": 30,
        # (the devices, desktop only, first: Android's rows from the top)
        "platform_places": True,
        "rows": [
            # (port/linux/game/menu_tags.c adds the devices SDL finds)
            ("OUTPUT DEVICE:", "audio.output_device", [("SYSTEM DEFAULT", "default")],
             "Where the game's sound and the voices play.", "desktop"),
            ("INPUT DEVICE:", "audio.input_device", [("SYSTEM DEFAULT", "default")],
             "The microphone voice chat listens to.", "desktop"),
            ("MASTER VOLUME:", "audio.volume", VOLUMES, "The volume of everything.", None),
            ("MUSIC VOLUME:", "audio.music_volume", VOLUMES, "The music's volume.", None),
            ("EFFECTS VOLUME:", "audio.effects_volume", VOLUMES,
             "The volume of every other sound: effects and\nspeech.", None),
            ("REVERB:", "audio.reverb", ON_OFF,
             "Echo sounds as the place you are in does, and\nmuffle those behind walls, as the Xbox did.", None),
            ("SOUND:", "audio.enabled", ON_OFF,
             "Play sound at all; from the next time the game\nstarts.", None),
            # voice chat: this machine's own (port/linux/game/network_voice.c)
            ("VOICE CHAT:", "audio.voice_chat",
             [("PUSH TO TALK", "push_to_talk"), ("OPEN MIC", "open_mic"), ("OFF", "off")],
             "Talk in network games: while PUSH TO TALK is held\n(Controls), whenever you speak, or never.", None),
            ("VOICE VOLUME:", "audio.voice_volume", VOLUMES, "The other players' voices.", None),
        ],
    },
    "network_setup": {
        "screen": "network_settings_screen",
        "header": ("header_profile_network_settings", f"{PE}/network_setup/header_profile_network_settings"),
        # (27: ten places, Android's and the desktop's, the last clear of the
        # help at 350, as Controller Setup's; at 30 the tenth was on it)
        "spacing": 27,
        # (the router, the clipboard and the updates, which the web build
        # has not: the other rows from the top there)
        "platform_places": True,
        "rows": [
            ("INTERNET PLAY:", "network.online", ON_OFF,
             "Host and join games over the internet by invite\nlinks; off keeps to the local network.",
             "desktop android switch web ps5"),
            ("UPNP PORT FORWARDING:", "network.allow_upnp", ON_OFF,
             "Let internet play ask the router to forward its\nport, for networks that stop connections.",
             "desktop android switch ps5"),
            # (neither of these two is the PS5's: nothing outside a title
            # can put text on its clipboard, and a title is updated by
            # installing it again, port/ps5/host/host_update_none.c)
            ("JOIN FROM CLIPBOARD:", "network.join_from_clipboard", ON_OFF,
             "Join the game of an invite link copied before\nswitching to the game.", "desktop android switch"),
            ("CHECK FOR UPDATES:", "update.auto", ON_OFF,
             "Look for a new version when the game starts.", "desktop android switch"),
            # (Discord's status, p2p_discord.c: the desktop's alone)
            ("SHOW SERVER IN DISCORD:", "discord.show_server", ON_OFF,
             "Show the server you play on, its players and its\ninvite in your Discord status. OFF hides them.",
             "desktop"),
        ],
    },
    "gamepad_setup": {
        "screen": "gamepad_setup_screen",
        "header": ("header_profile_controller_setting", f"{PE}/controller_edit/header_profile_controller_setting"),
        # (27: ten rows, the last clear of the help at 350)
        "spacing": 27,
        "rows": [
            # (1 to 15: 1 to 10 the Xbox's, 11 to 15 on in its steps, player_ui.c's tables)
            ("LOOK SENSITIVITY:", "profile.look_sensitivity", [(str(step), str(step)) for step in range(1, 16)],
             "How fast the right stick turns the view left\nand right.", None),
            # (the profile's own settings.toml's, as Gyro Aim's: SAME is the
            # game's, half of Look Sensitivity's; 1 to 10 are 40 to 260
            # degrees a second, and 11 to 15 on in the same steps,
            # xinput_sdl.c's halo_stick_pitch_rate)
            ("VERTICAL SENSITIVITY:", "input.stick_vertical_sensitivity",
             [("SAME", "0")] + [(str(step), str(step)) for step in range(1, 16)],
             "How fast the right stick turns the view up\nand down. SAME: half of Look Sensitivity's.", None),
            ("INVERT LOOK:", "profile.invert_look", YES_NO, "Pushing the right stick up looks down.", None),
            ("INVERT FLIGHT:", "profile.flight_inversion", YES_NO,
             "Flying vehicles pitch as aircraft do: pushing up\nflies down.", None),
            ("AUTO-CENTER LOOK:", "profile.autocenter", YES_NO,
             "Level the view while walking.", None),
            ("BUTTON LAYOUT:", "profile.button_preset", BUTTON_LAYOUTS,
             "Which of the controller's buttons does what (not\nthe keyboard's: Controls Setup sets those).",
             "desktop android web"),
            # (the Switch and the PS5 have no keyboard, nor Controls Setup:
            # menu_tags.c's platform_hidden_profile_items)
            ("BUTTON LAYOUT:", "profile.button_preset", BUTTON_LAYOUTS,
             "Which of the controller's buttons does what.", "switch ps5", "button_preset_console"),
            ("STICK LAYOUT:", "profile.joystick_preset",
             [("DEFAULT", "0"), ("SOUTHPAW", "1"), ("LEGACY", "2"), ("LEGACY SOUTHPAW", "3")],
             "Which stick moves and which looks.", None),
            ("VIBRATION:", "profile.vibration", ON_OFF, "Rumble the controller.", None),
            ("IN-GAME HELP:", "profile.ingame_help", ON_OFF, "Show the game's hints about its controls.", None),
        ],
        "categories": [("BUTTON REMAPPING", "controller_remapping",
                        "Custom button layouts for P1-P4.\nUse / Reload stays combined."),
                       ("BUTTON APPEARANCE", "controller_appearance",
                        "Keyboard/controller glyphs and PC-menu legends.\nGameplay controller art needs High-Res HUD.")],
    },
    "controller_appearance": {
        "screen": "controller_appearance_screen", "spacing": 30, "help_top": 358, "help_height": 54,
        "long_labels": ["adaptive_triggers", "trigger_strength", "lightbar"],
        "header": ("header_profile_controller_setting", f"{PE}/controller_edit/header_profile_controller_setting"),
        "same_place": ["hud_button_style_xbox", "hud_button_style_ps", "hud_button_style_switch", "detected_button_style",
                       "hud_bumper_style_duke", "hud_bumper_style_slim", "hud_start_back_style_slim",
                       "hud_bumper_style_360", "hud_start_back_style_360"],
        "rows": [
            ("AUTO BUTTON DETECTION:", "input.auto_button_detection", ON_OFF,
             "Use controller prompts while a pad is connected.\nUnplug it to return to keyboard prompts.", None),
            ("KEYBOARD GLYPHS:", "display.keyboard_glyphs", ON_OFF,
             "Show keycaps when using a keyboard or mouse.\nRequires Auto Button Detection.", None),
            ("MENU GLYPHS:", "display.menu_button_glyphs", ON_OFF,
             "Show controller buttons or keyboard keycaps\nin PC menus.", None),
            ("MENU GLYPH STYLE:", "display.menu_glyph_style",
             [("XBOX DEFAULT", "xbox_default"), ("XBOX DUKE", "xbox_duke"), ("XBOX SLIM", "xbox_slim"),
              ("XBOX 360", "xbox_360"), ("XBOX ONE", "xbox_one")],
             "Choose Xbox A/B/X/Y prompts in PC menus.\nDefault uses Dark Gems. Slim and 360 match.", None),
            ("CONTROLLER NAVIGATION:", "input.controller_navigation", ON_OFF,
             "Use controller shortcuts in PC menus. With Menu\nGlyphs off, prompts use Xbox buttons.", None),
            ("BUTTON STYLE:", "display.hud_button_style", XBOX_BUTTON_STYLES + PS_BUTTON_STYLES + SWITCH_BUTTON_STYLES + [("KEYBOARD", "keyboard")],
             "Manual style when auto detection is off. Keyboard\nuses current bindings; controllers need High-Res HUD.", None),
            ("BUTTON STYLE:", "display.hud_button_style_xbox", XBOX_BUTTON_STYLES,
             "Preferred Xbox artwork for automatic detection.\nRequires High-Res HUD in User Interface.", None),
            ("BUTTON STYLE:", "display.hud_button_style_ps", PS_BUTTON_STYLES,
             "Preferred PlayStation artwork for auto detection.\nRequires High-Res HUD in User Interface.", None),
            ("BUTTON STYLE:", "display.hud_button_style_switch", SWITCH_BUTTON_STYLES,
             "Preferred Switch artwork for automatic detection.\nRequires High-Res HUD in User Interface.", None),
            ("BUTTON STYLE:", "display.detected_button_style", None,
             "Keyboard/mouse is active. Prompts use your current\nbindings. Turn detection off to choose a fixed style.", None),
            ("BUMPER STYLE:", "display.hud_bumper_style",
             [("ORIGINAL XBOX", "original"), ("MODERN XBOX", "modern"), ("OG XBOX SLIM", "slim")],
             "Original and Slim show black and white buttons.\nModern shows LB and RB.", None),
            *(row for preset in ("duke", "slim", "360") for row in (
                ("BUMPER STYLE:", f"display.hud_bumper_style_{preset}",
                 [("ORIGINAL XBOX", "original"), ("OG XBOX SLIM", "slim"), ("XBOX 360", "modern")],
                 "Original and Slim show black and white buttons.\nXbox 360 shows LB and RB.", None),
                ("START/BACK STYLE:", f"display.hud_start_back_style_{preset}",
                 [("ORIGINAL XBOX", "original"), ("OG XBOX SLIM", "slim"), ("XBOX 360", "xbox_360")],
                 "Original shows labels. Slim uses dark buttons\nwith arrows. Xbox 360 uses silver buttons.", None))),
            ("DUALSENSE ADAPTIVE TRIGGERS:", "input.adaptive_triggers", ON_OFF,
             "Feel weapon, grenade and zoom effects on the\nDualSense triggers.", "desktop"),
            ("DUALSENSE TRIGGER STRENGTH:", "input.trigger_strength",
             [("LIGHT", "light"), ("NORMAL", "normal"), ("STRONG", "strong")],
             "Choose how much resistance you feel when\nadaptive triggers are on.", "desktop"),
            ("DUALSENSE LIGHTBAR STYLE:", "input.lightbar", [("OFF", "off"), ("PLAYER COLOR", "player_color")],
             "Use your team or armor color for the lightbar\nand your player number for the player lights.", "desktop"),
        ],
    },
    "controller_remapping": {
        "screen": "controller_remapping_screen", "spacing": 30,
        "dynamic_help": True, "help_top": 320, "help_height": 90,
        "header": ("header_profile_controller_setting", f"{PE}/controller_edit/header_profile_controller_setting"),
        "rows": [],
    },
}

# Gyro Aim is its own screen, opened from Gamepads: the controller's gyroscope
# on the Switch and the PS5, the phone's on Android, and on every platform a
# controller's that has one (xinput_sdl.c's pad_gyro). It takes the place
# after the last row.
_gamepads = SCREENS["gamepad_setup"]
_gamepads["categories"].append(
    ("GYRO AIM:", "gamepad_setup/gyro",
     "Turn the view with the gyroscope (a phone's,\nor a controller's that has one), with the stick.",
     None))
SCREENS["gamepad_setup/gyro"] = {
    "screen": "gyro_aim_screen", "header": _gamepads["header"], "spacing": 30,
    "rows": [
        ("GYRO AIM:", "input.gyro_aim", ON_OFF,
         "Turn the view with the gyroscope.", None),
        ("ONLY ON ZOOM:", "input.gyro_zoom_only", YES_NO,
         "The gyroscope turns the view only while\nzoomed in.", None),
        ("HORIZONTAL SENSITIVITY:", "input.gyro_sensitivity_horizontal",
         [(f"{value:g}", f"{value:g}") for value in
          (0.25, 0.5, 0.75, 1, 1.25, 1.5, 2, 2.5, 3, 4, 5, 6, 7, 8, 9, 10)],
         "How far the view turns left and right.\n1 is the sensor's own turn.", None),
        ("VERTICAL SENSITIVITY:", "input.gyro_sensitivity_vertical",
         [(f"{value:g}", f"{value:g}") for value in
          (0.25, 0.5, 0.75, 1, 1.25, 1.5, 2, 2.5, 3, 4, 5, 6, 7, 8, 9, 10)],
         "How far the view turns up and down.\n1 is the sensor's own turn.", None),
        ("INVERT HORIZONTAL:", "input.gyro_invert_horizontal", YES_NO,
         "Turning it right looks left.", None),
        ("INVERT VERTICAL:", "input.gyro_invert_vertical", YES_NO,
         "Tilting it up looks down.", None),
    ],
    # The other controller rows are profile fields, written when the profile
    # is saved. These are the profile's own settings.toml (config.toml's where
    # it has none: port/linux/src/port_config.h), written at once, and B (and
    # Cancel) only went back, so a change was kept for this run and gone after
    # quitting.
    "save_on_leave": True,
}

# BUTTON LAYOUT is its own screen, opened from Gamepads: the button and stick
# layouts, and below them the overlay of the layout shown, a picture of the
# controller with what the layout puts by each button (_layout_overlays)
LAYOUT = f"{PE}/gamepad_setup/layout"
_layout_rows = {"profile.button_preset", "profile.joystick_preset"}
_gamepads["categories"].insert(0, (
    "BUTTON LAYOUT:", "gamepad_setup/layout", "See what each button does in each layout,\nand choose one."))
SCREENS["gamepad_setup/layout"] = {
    "screen": "button_layout_screen", "header": _gamepads["header"], "spacing": 30, "help_top": 133,
    "rows": [row for row in _gamepads["rows"] if row[1] in _layout_rows],
    # (the consoles' BUTTON LAYOUT in the other's place)
    "same_place": ["button_preset_console"],
}
_gamepads["rows"] = [row for row in _gamepads["rows"] if row[1] not in _layout_rows]

# the overlay's controllers: AL2009man's Gamepad Asset Pack's
# (port/assets/menus/controllers, MIT), the platform's, and where each of its
# buttons is (a fraction of the picture's width and height), by the Xbox's
# names (the others' by place, as xinput_sdl.c reads them: the PS5's cross is
# a, the Switch's B is a); a trigger and a bumper where they show, above the
# controller. Back and Start in the middle are labelled above it (top), not
# across the buttons by them
CONTROLLERS = {
    "xbox_series": {"platform": "desktop android web", "aspect": 1.6087, "top": ("back", "start"), "buttons": {
        "a": (0.767, 0.538), "b": (0.838, 0.426), "x": (0.697, 0.437), "y": (0.770, 0.326),
        "trigger_left": (0.198, 0.04), "trigger_right": (0.792, 0.04), "white": (0.19, 0.15), "black": (0.81, 0.15),
        "back": (0.422, 0.440), "start": (0.576, 0.440), "stick_left": (0.229, 0.464),
        "stick_right": (0.636, 0.703), "dpad": (0.363, 0.686)}},
    "dualsense": {"platform": "ps5", "aspect": 1.7981, "buttons": {
        "a": (0.820, 0.636), "b": (0.897, 0.522), "x": (0.746, 0.527), "y": (0.824, 0.411),
        "trigger_left": (0.184, 0.05), "trigger_right": (0.815, 0.05), "white": (0.178, 0.17), "black": (0.822, 0.17),
        "back": (0.256, 0.335), "start": (0.744, 0.335), "stick_left": (0.335, 0.776),
        "stick_right": (0.665, 0.777), "dpad": (0.178, 0.524)}},
    "switch_pro": {"platform": "switch", "aspect": 1.3762, "top": ("back", "start"), "buttons": {
        "a": (0.762, 0.413), "b": (0.841, 0.319), "x": (0.685, 0.319), "y": (0.762, 0.224),
        "trigger_left": (0.23, 0.03), "trigger_right": (0.77, 0.03), "white": (0.20, 0.11), "black": (0.80, 0.11),
        "back": (0.377, 0.215), "start": (0.621, 0.215), "stick_left": (0.224, 0.318),
        "stick_right": (0.630, 0.510), "dpad": (0.347, 0.510)}},
}
# the labels each side of the controller, ordered top to bottom by their
# buttons, and the lines each has room for (a stick's: what it does, and
# its button's; the D-pad's: its directions' a layout gives a control)
LAYOUT_LABELS = {"left": {"trigger_left": 1, "white": 1, "back": 1, "stick_left": 2, "dpad": 2},
                 "right": {"trigger_right": 1, "black": 1, "y": 1, "b": 1, "x": 1, "a": 1, "start": 1,
                           "stick_right": 2}}
# the overlays: Gamepad Setup's BUTTON LAYOUT's, below its rows and their
# help, and the profile settings' picture's (its 279 by 202, where Gamepad
# Setup's row shows it: menu_functions.c's profile_gamepad_layout), which is
# the controller alone, no labels. The area (left, top, width, height), the
# controller's width and how far right of the middle it is, the labels'
# widths (each side's) and font, a line's height and the text's top in it.
# large_ui takes about 10.5 units a letter and its lines are 21 apart (a
# Switch's screenshots): the left's longest is a stick's PRESS: SWITCH
# GRENADE (Reclaimer's), the right's ACTION / RELOAD (its stick's button is
# only ever zoom or melee)
LAYOUT_OVERLAYS = {
    "overlay": {"area": (0, 172, 640, 236), "width": 200, "shift": 34,
                "label_width": {"left": 240, "right": 172}, "font": "ui\\large_ui", "line": 21, "text_y": 2},
    "overlay_small": {"area": (288, 85, 279, 202), "width": 250, "labels": False},
}
# their words: the game's controls (input_abstraction.c's), what a stick
# does, and the start of a line of a stick's button or a D-pad direction
# (menu_functions.c's _layout_word_*)
LAYOUT_WORDS = ["JUMP", "SWITCH GRENADE", "ACTION / RELOAD", "SWITCH WEAPON", "MELEE", "FLASHLIGHT",
                "THROW GRENADE", "FIRE", "PAUSE", "SCORES", "CROUCH", "ZOOM",
                "MOVE", "LOOK", "MOVE / TURN", "STRAFE / LOOK", "PRESS:", "UP:", "DOWN:", "LEFT:", "RIGHT:"]
# the controller tinted as the Xbox's pictures of its controller are: its
# lightness from the dark blue to the light
LAYOUT_TINT = ((0.02, 0.09, 0.20), (0.62, 0.84, 1.0))
LAYOUT_LINE_COLOR = "#2896FF"
# (BUTTON LAYOUT's, each platform's controller)
SCREENS["gamepad_setup/layout"]["screen_children"] = [
    f'<child widget="{LAYOUT}/{controller}/overlay" platform="{spec["platform"]}"/>'
    for controller, spec in CONTROLLERS.items()]

# the controller's sticks' dead zones (port/linux/src/xinput_sdl.c's
# halo_stick_dead_range): config.toml's, for every profile, a screen of their
# own (a category, as Video Setup's), after the controller's screen's others
# (the game's own, about 27%, first, then 0% to 50% in steps of 5)
DEAD_ZONES = [("DEFAULT", "-1")] + [(f"{percent}%", str(percent)) for percent in range(0, 51, 5)]
# (after Gyro Aim, which every platform here shows; the touch screen's sticks
# have none: xinput_sdl.c)
SCREENS["gamepad_setup"]["categories"] = SCREENS["gamepad_setup"].get("categories", []) + [
    ("STICK DEAD ZONES:", "gamepad_setup/dead_zones",
     "How far each stick moves before it does\nanything."),
]
# (twelve places: a 23px step puts the last at 326, so that the help's two
# lines go below it as Video Setup's do, clear of the buttons, 414; at 27 the
# last would be in the help)
SCREENS["gamepad_setup"].update({"spacing": 23, "help_top": 358, "help_height": 54})
SCREENS["gamepad_setup/dead_zones"] = {
    "screen": "dead_zone_settings_screen", "header": SCREENS["gamepad_setup"]["header"], "spacing": 30,
    "rows": [
        ("LEFT STICK:", "input.left_stick_dead_zone", DEAD_ZONES,
         "How far the left stick moves before you move.\nDefault: the game's own, 27%.", None),
        ("RIGHT STICK:", "input.right_stick_dead_zone", DEAD_ZONES,
         "How far the right stick moves before the view\nturns. Default: the game's own, 27%.", None),
    ],
}

# Video Setup's categories open ordinary settings screens. Each has the same
# pending edits, Defaults, OK and Cancel as the other settings screens.
_video = SCREENS["video_settings"]
_video_header = _video["header"]
_graphics = {"display.show_fps", "display.anti_aliasing", "display.anisotropic_filtering",
             "display.per_pixel_lighting", "display.model_detail", "display.draw_distance"}
_user_interface = {"display.high_res_hud", "display.high_res_text", "display.widescreen_loading"}
# (Dynamic Lighting's last rows: LIGHTING's STOCK hides the others,
# menu_functions.c's dynamic_lighting_rows_show)
_shield_lighting = {"display.shield_glow", "display.shield_glow_intensity"}
_shield_rows = [row for row in _video["rows"] if row[1] in _shield_lighting]
# (the OpenGL renderer's fade up the body: Extra Effects')
_extra_effects = {"display.overshield_effect"}
# Display: the mode, resolution and frame rate (each platform's rows
# packed: Android's backend and Vulkan driver, the consoles' resolution
# limits, take places of their own)
SCREENS["video_settings/display"] = {
    "screen": "display_settings_screen", "header": _video_header, "spacing": 24, "compact": True,
    "platform_places": True, "help_top": 366, "help_height": 46,
    # (Window Size in Resolution's place, menu_functions.c showing the one
    # the display mode chosen uses)
    "same_place": ["display.window_size"],
    # (buttons of the bar's own, between DEFAULTS and OK: (key, words, menu
    # function, platform, x). Android's IMPORT DRIVER, the app's file picker
    # for a driver archive copied into freedreno_drivers: menu_functions.c,
    # HaloActivity.importVkDrivers)
    "bar_buttons": [("button_vk_driver_import", "IMPORT DRIVER", "port vk driver import", "android", 130)],
    "rows": [row for row in _video["rows"]
             if row[1] not in _graphics | _user_interface | _shield_lighting | _extra_effects] + [
        # (last: port/linux/game/menu_functions.c's color_depth_row_show
        # hides it unless config.toml already asks for 10 bits)
        ("COLOR DEPTH:", "display.color_depth", [("8-BIT", "8"), ("10-BIT", "10")],
         "10-bit draws smoother skies, fog and glows on a\n10-bit display. From the next start.", "desktop"),
    ],
}
SCREENS["video_settings/user_interface"] = {
    "screen": "user_interface_settings_screen", "header": _video_header, "spacing": 30,
    "rows": [
        ("MENU STYLE:", "display.map_selection_layout", [("DEFAULT", "original"), ("MODERN", "filmstrip"), ("XBOX", "xbox")],
         "Default lists names. Modern adds thumbnails.\nXbox shows three cards side by side.", None),
        ("THUMBNAIL STYLE:", "display.map_thumbnail_style", [("DEFAULT", "default"), ("ORIGINAL", "original")],
         "Default fills the panel. Original centres a smaller\npicture with a border.", None),
        *[row for row in _video["rows"] if row[1] in _user_interface],
    ],
}
# What multiplayer adds to the screen: the players' names, the scoreboard, the
# kill feed, the text chat (port/linux/game/network_chat.c) and the clocks.
# (twelve places: Display's 24 and its help, so that the last is clear of it)
SCREENS["video_settings/multiplayer_hud"] = {
    "screen": "multiplayer_hud_settings_screen", "header": _video_header, "spacing": 24, "compact": True,
    "help_top": 366, "help_height": 46,
    "rows": [
        ("PLAYER NAMES:", "display.player_names",
         [("ALL", "all"), ("ALLIES", "allies"), ("ENEMIES", "enemies"), ("NONE", "none")],
         "In multiplayer, whose names are drawn above their\nheads.", None),
        ("PLAYER NAME SIZE:", "display.player_name_scale",
         [(f"{value:g}x", f"{value:g}") for value in (0.5, 0.75, 1, 1.25, 1.5, 2)],
         "How large the players' names are drawn.", None),
        ("SCOREBOARD LAYOUT:", "display.scoreboard_team_layout", [("TEAMS", "teams"), ("BY SCORE", "score")],
         "A team game's scoreboard: a column for each team,\nor every player in order of score.", None),
        ("KILLS AND DEATHS:", "display.scoreboard_stats", ON_OFF,
         "Show kills and deaths on the full-screen\nmultiplayer scoreboard.", None),
        ("SCOREBOARD PANEL:", "display.scoreboard_background", ON_OFF,
         "Draw a panel behind the scoreboard, for clearer\ntext.", None),
        # (Halo PC's: game_engine.c's game_engine_kill_feed_show)
        ("KILL FEED:", "display.kill_feed_lines", ON_OFF,
         "Show who killed whom in the HUD's messages, as\nHalo PC does. OFF: your own kills and deaths.", None),
        ("TEXT CHAT:", "display.text_chat", [("SHOW", "true"), ("HIDE", "false")],
         "SHOW the text chat, or HIDE it: no lines, and\nits keys and D-pad Up open nothing.", None),
        ("CHAT TEXT:", "display.chat_style", [("COLORS", "colors"), ("WHITE", "white")],
         "The text chat's colors: COLORS, names in their\nteam's color; WHITE, as Custom Edition.", None),
        ("MATCH TIMER:", "display.match_timer", ON_OFF,
         "Draw a clock at the bottom right in multiplayer,\ncounting up from the start of the game.", None),
        # (Halo PC's countdown: game_engine.c's
        # game_engine_update_time_remaining)
        ("TIME REMAINING:", "display.time_remaining", ON_OFF,
         "Count down a time limit's end in the HUD's\nmessages, as Halo PC does.", None),
        ("TALKING TIMER:", "audio.talking_timer", ON_OFF,
         "Call the game clock aloud in multiplayer: the\nseconds left, a countdown, and each new minute.", None),
        ("TIMER VOLUME:", "audio.timer_volume", VOLUMES,
         "The talking timer's voice: 8 plays it as\nrecorded, 10 is 25% louder.", None),
    ],
}
# (each platform's rows packed: the Switch has none of the renderer's rows
# between the frame counter and the model detail; the two anti-aliasing rows
# land in the same place, each its platforms' next)
SCREENS["video_settings/graphics"] = {
    "screen": "graphics_settings_screen", "header": _video_header, "spacing": 30,
    "platform_places": True, "help_top": 358, "help_height": 54,
    "rows": [row for row in _video["rows"] if row[1] in _graphics],
    "categories": [
        ("DYNAMIC LIGHTING:", "video_settings/dynamic_lighting",
         "Light from weapons, projectiles, vehicles\nand shields."),
        ("SHADOWS:", "video_settings/shadows", "Choose the shadow system and shadow map size."),
        ("SCREEN EFFECTS:", "video_settings/screen_effects", "Adjust the glow around bright highlights\nand sunlit sand.",
         "desktop android web"),
    ],
}
SCREENS["video_settings/extra_effects"] = {
    "screen": "extra_effects_settings_screen", "header": _video_header, "spacing": 30,
    "platform_places": True,
    "rows": [row for row in _video["rows"] if row[1] in _extra_effects] + [
        ("ARM SHIELDS:", "display.viewmodel_shield", ON_OFF,
         "The energy shield's flare on your first-person\narms too, as on your body.", None),
        ("SHIELD LOOK:", "display.shield_look", [("CLASSIC", "classic"), ("ENHANCED", "classic_with_sprinkles")],
         "Enhanced adds arcs and a recharge flare to\nstock shields. Custom shields keep their look.", None),
        ("LEGS:", "display.first_person_legs", ON_OFF,
         "Your legs in first person, seen looking down,\nmoving as you run. Your body as others see it.", None),
    ],
}
_video["rows"] = []
_video["categories"] = [
    ("DISPLAY:", "video_settings/display",
     "Resolution, V-Sync, frame rate and Smooth Motion."),
    ("GRAPHICS:", "video_settings/graphics",
     "Model detail, draw distance, anti-aliasing,\ndynamic lighting and shadows."),
    ("USER INTERFACE:", "video_settings/user_interface",
     "Main menu, HUD, text and loading screens."),
    ("MULTIPLAYER HUD:", "video_settings/multiplayer_hud",
     "Players' names, scoreboard, kill feed, text chat,\nmatch clock and talking timer."),
    ("FOV AND VIEW:", "video_settings/fov_viewmodels",
     "Field of view, reticle, first-person weapon\nand passenger camera."),
    ("EXTRA EFFECTS:", "video_settings/extra_effects",
     "Shield effects and first-person legs."),
    ("PERFORMANCE:", "video_settings/performance",
     "How fast the console runs the game: a steadier\nframe rate, or a cooler console.", "switch"),
]
SCREENS["video_settings/shadows"] = {
    "screen": "shadow_settings_screen", "header": _video_header, "title": "SHADOWS", "spacing": 29,
    "inputs": ["port shadow rows"], "help_font": "ui\\small_ui", "help_top": 368, "help_height": 42,
    "rows": [
        ("SHADOW MODE:", "display.modern_shadows",
         [("CLASSIC", "off"), ("MODERN HARD", "hard"), ("MODERN SOFT", "soft")],
         "Choose a shadow mode supported by your GPU.\nApplies on next map load.", None),
        ("SHADOW RESOLUTION:", "display.shadow_resolution",
         [(str(size), str(size)) for size in (128, 256, 512, 1024, 2048)],
         "Shadow map size. For Modern shadows, use 2048 on\nmid-range or faster GPUs and 1024 on lower-end GPUs.", None),
        ("SOFT SHADOW FILTER:", "display.soft_shadow_filter", [("FAST", "fast"), ("PCSS", "pcss")],
         "Fast uses fewer samples. PCSS gives wider, softer\nshadow edges. Applies on next map load.", "desktop"),
        ("SUN SHADOWS:", "display.environment_sun", ON_OFF,
         "Use the outdoor sky light to cast shadows\nwith the selected Modern shadow mode.", "desktop"),
        ("DISTANT SUN SHADOWS:", "display.environment_distant_sun", ON_OFF,
         "Extend Sun Shadows into the distance and\ntoward scoped targets. Applies on next map load.", "desktop"),
        ("SUN COLOUR TINT:", "display.sun_colour_tint", ON_OFF,
         "On adds the sky's sunlight colour. Off keeps\nthe map's baked lighting and casts sun shadows.", "desktop"),
        ("SUN SHADOW DETAIL RANGE:", "display.sun_shadow_detail_range",
         [(str(radius), str(radius)) for radius in (4, 8, 12, 16, 20)],
         "Near sun shadow range in world units. Distant Sun\nShadows extend coverage. Applies on next map load.", "desktop"),
        ("NEAR SHADOW FILTER:", "display.near_shadow_filter",
         [("DEFAULT", "default"), ("CHEAPER", "cheaper")],
         "Default blends detail. Cheaper saves GPU memory\nwith a sharper transition. Applies on next map load.", "desktop"),
        ("FIXTURE SHADOWS:", "lighting.fixture_shadows", ON_OFF,
         "Cast shadows from light fixtures, emissive\nsurfaces and the flashlight beam.", "desktop"),
        ("FLASHLIGHT BUDGET:", "display.flashlight_extra_slot",
         [("SHARED", "false"), ("EXTRA SLOT", "true")],
         "Shared uses one of eight slots while lit.\nExtra allows eight other shadowed lights.", "desktop"),
    ],
}
SCREENS["video_settings/dynamic_lighting"] = {
    "screen": "dynamic_lighting_settings_screen", "header": _video_header, "spacing": 28,
    "help_top": 360, "help_height": 46,
    "rows": [
        ("PROJECTILE LIGHTS:", "display.plasma_lighting", ON_OFF,
         "Plasma, grenades, rockets and flame streams cast\nsoft light on nearby surfaces and models.", None),
        ("MUZZLE FLASH LIGHTS:", "display.muzzle_lighting", ON_OFF,
         "Weapon flashes light nearby surfaces, including\nWarthog and Scorpion guns. Stock effects remain.", None),
        ("WEAPON GLOW:", "lighting.weapon_glow", ON_OFF,
         "Swords, plasma charge, fuel rods, Needler and AR\nscreens cast light on nearby surfaces.", None),
        ("SHIELD EMITTERS:", "lighting.shield_emitters", ON_OFF,
         "Jackal and stationary shields cast light\non nearby surfaces.", None),
        ("VEHICLE LIGHTS:", "display.vehicle_lighting", ON_OFF,
         "Engine glow and directional headlights illuminate\nvehicles and nearby surfaces.", None),
        ("WORLD EMITTERS:", "display.world_lighting", ON_OFF,
         "Visible powerups and teleporters cast soft light.\nStock effects and gameplay remain unchanged.", None),
        ("LIGHT OCCLUSION:", "display.plasma_occlusion", ON_OFF,
         "Block projectile and emitter light behind walls.\nMuzzle and vehicle lights always use blocking.", None),
    ] + _shield_rows,
}
SCREENS["video_settings/dynamic_lighting"]["platform_places"] = True
# (the OpenGL renderer's: the Switch and the PS5 have no such screen, and
# Vulkan's hides its row on Graphics, menu_functions.c's
# graphics_category_rows_show)
SCREENS["video_settings/screen_effects"] = {
    "screen": "screen_effects_settings_screen", "header": _video_header, "spacing": 30,
    "platform_places": True,
    "rows": [
        ("BLOOM:", "display.bloom", [("OFF", "off"), ("DEFAULT", "default"), ("STRONG", "strong"), ("STRONGER", "stronger")],
         "Adds a soft glow around bright highlights.\nDefault is the recommended choice for Bloom.", "desktop android web"),
        ("SURFACE BLOOM:", "display.surface_bloom", ON_OFF,
         "Give sunlit sand a soft glow at the selected\nBloom strength. Requires Bloom.", "desktop android web"),
        ("DITHERING:", "display.dithering", ON_OFF,
         "Hides the steps in skies, fog and glows in a\nfine grain. For any display.", "desktop"),
    ],
}
# the Switch's clocks (port/switch/host/host_sdl2.c)
SCREENS["video_settings/performance"] = {
    "screen": "performance_settings_screen", "header": _video_header, "spacing": 30,
    "rows": [
        ("CPU CLOCK:", "performance.cpu_clock", [("STOCK", "stock"), ("1 GHZ", "1020"), ("1.7 GHZ", "1785")],
         "1.7 GHz is the fastest Nintendo's games use.\n1 GHz and stock run cooler, and the battery lasts.", None),
    ],
}
SCREENS["video_settings/fov_viewmodels"] = {
    "screen": "fov_viewmodel_settings_screen", "header": _video_header, "spacing": 30,
    "rows": [
        ("FOV:", "display.fov", [("DEFAULT", "0")] + [(str(n), str(n)) for n in range(80, 151, 5)],
         "On foot, horizontal at 16:9, in degrees.\nDefault keeps the stock view.", None),
        ("RETICLE:", "display.reticle_scale",
         [("MATCH FOV", "0")] + [(f"{n}%", f"{n / 100:g}") for n in range(50, 201, 10)],
         "The reticle's size, in percent of the stock\nreticle. Match FOV: it follows the view.", None),
        ("VIEWMODEL FOV:", "display.viewmodel_fov", [("DEFAULT", "0")] + [(str(n), str(n)) for n in range(80, 151, 5)],
         "The weapon and hands, horizontal at 16:9.\nDefault keeps the weapon's stock view.", None),
        ("VIEWMODELS:", "display.viewmodel_visible", ON_OFF,
         "Draw first-person weapons, hands and attached\nvisuals. Gameplay and sound continue when off.", None),
        ("PASSENGER THIRD PERSON:", "display.passenger_third_person", ON_OFF,
         "Third-person Warthog and Scorpion passengers in\nthe campaign and co-op. Weapon zoom is disabled.", None),
        # (players.c, game_engine.c's game_engine_player_has_change_color)
        ("CAMPAIGN ARMOR:", "game.campaign_armor_color", [("YOUR COLOR", "true"), ("STOCK", "false")],
         "Your armor color in the campaign too, or the\nMaster Chief's own green. Co-op uses your color.", None),
    ],
}

# Audio Setup's sound processing (port/linux/src/dsound_sdl.c): reverb,
# HRTF and the resampler, a screen of their own (a category, as Video Setup's);
# the devices and the volumes stay on Audio Setup
_audio = SCREENS["audio_settings"]
_processing = {"audio.reverb"}
SCREENS["audio_settings/sound_processing"] = {
    "screen": "sound_processing_settings_screen", "header": _audio["header"], "spacing": 30,
    "rows": [row for row in _audio["rows"] if row[1] in _processing] + [
        ("3D HRTF:", "audio.hrtf", ON_OFF,
         "Xbox-style directional sound for headphones\nand speakers. On by default.", None),
        ("RESAMPLER:", "audio.resampler", [("XBOX", "xbox"), ("SINC", "sinc"), ("LINEAR", "linear")],
         "Xbox models the original sound. Sinc reduces\naliasing; linear gives a brighter sound.",
         None),
        # (AAudio's low latency path, which screen recorders cannot hear on a phone where it
        # goes straight to the hardware: dsound_sdl.c's audio_realtime_read)
        ("REALTIME AUDIO:", "audio.realtime", ON_OFF,
         "Uses realtime audio to reduce latency.\nMay affect screen recordings.", "android"),
        ("STEREO DOPPLER:", "audio.stereo_doppler", ON_OFF,
         "Shift stereo sounds' pitch as they come and go,\nas 3D sounds' is. The Xbox played them flat.", None),
    ],
}
_audio["rows"] = [row for row in _audio["rows"] if row[1] not in _processing]

# (voice chat stays on Audio Setup; the text chat's rows are the multiplayer
# HUD's, on Network Setup)
_audio["categories"] = [
    ("SOUND PROCESSING:", "audio_settings/sound_processing",
     "Directional sound, reverb and how sounds are\nconverted to the output's rate."),
]

# Network Setup's map sharing (port/linux/game/map_share.c): this machine's
# part in another's game, a screen of its own (a category, as Video Setup's)
# (up to 250 MB/s, the file connection's top: docs/file_share_tcp_plan.md)
SEED_UPLOADS = (64, 128, 256, 512, 1024, 2048, 4096, 8192, 10240, 16384, 32768, 65536, 131072, 256000)
_network = SCREENS["network_setup"]
# (and streamer mode, a screen of its own: Network Setup has room for ten
# places, at its spacing of 27)
_network["categories"] = [
    ("MAP SHARING:", "network_setup/map_sharing",
     "Download CE maps or MCC Workshop maps.\nManage sharing and downloaded MCC copies."),
    ("STREAMER MODE:", "network_setup/streamer_mode",
     "Hide offensive words in names and text from\nother players, maps and mods, as stars."),
    ("SERVER BROWSER:", "network_setup/server_browser",
     "What the Server Browser lists and its order: the\nsame settings as its Filters screen."),
    ("DISCORD ACCOUNT:", "network_setup/discord_account",
     "Link a Discord account, which lets you join\nservers that block VPNs while you use one."),
]
SCREENS["network_setup/map_sharing"] = {
    "screen": "map_sharing_settings_screen", "header": _network["header"], "spacing": 30,
    "categories": [("MCC PACKAGES:", "network_setup/mcc_packages",
                    "Installed MCC maps, campaign mission order and\noptional Workshop collection folders."),
                   ("MCC DOWNLOADS:", "network_setup/mcc_downloads",
                    "Storage and removal of copies received from hosts.\nOriginal packages and saves are kept.")],
    "rows": [
        ("DOWNLOAD MAPS:", "network.map_download", ON_OFF,
         "Allow shared map downloads. CE uses players; MCC\nuses the host and asks before downloading.",
         None),
        ("MAP ARCHIVE FIRST:", "network.map_archive", ON_OFF,
         "Get a missing CE map from FractumSeraph's map\narchive before asking the host's players.",
         "desktop android switch ps5"),
        ("HELP SEND MAPS:", "network.map_seed", ON_OFF,
         "In another's game, send its map to players who\njoin without it, as a torrent's peers do.", None),
        ("UPLOAD LIMIT:", "network.map_seed_upload",
         [(f"{kb} KB/S" if kb < 1024 else f"{kb // 1024} MB/S", str(kb)) for kb in SEED_UPLOADS],
         "The most you send of maps to other players, so\nthat the game keeps the rest of your upload.", None),
        ("COMPRESS TRANSFERS:", "network.map_share_compress", ON_OFF,
         "Compress shared CE and MCC map transfers to\nreduce download size and transfer time.", None),
    ],
}
SCREENS["network_setup/mcc_downloads"] = {
    "screen": "screen", "header": _network["header"], "title": "MCC DOWNLOADS", "rows": [],
}

SCREENS["network_setup/mcc_packages"] = {
    "screen": "mcc_packages_screen", "header": _network["header"], "title": "MCC PACKAGES", "spacing": 30,
    "rows": [
        ("STEAM DISCOVERY:", "game.workshop_maps", ON_OFF,
         "Find installed Halo CE Workshop maps on this PC.\nLocal MCC packages take precedence.", "desktop"),
        ("CAMPAIGN MISSIONS:", "game.mcc_campaigns", ON_OFF,
         "Use campaign metadata for mission order and\nprogression. Online, the host chooses the next map.", None),
        ("COLLECTION FOLDERS:", "game.mcc_collections", ON_OFF,
         "Group installed MCC packages using the bundled\ncollection list. Works without Steam.", None),
    ],
}

# Gameplay, a screen of its own from Settings (a row of the profile menu):
# its own rows, then its categories, each a screen of its own
_GAMEPLAY_HEADER = ("header_gameplay", f"{PE}/gameplay/header_gameplay")
SCREENS["gameplay"] = {
    "screen": "gameplay_settings_screen",
    "header": _GAMEPLAY_HEADER,
    # (27, as Graphics': ten rows, the Android's folder last, above the help)
    "spacing": 27,
    "rows": [
        ("TERMINAL OUTPUT:", "game.terminal_output",
         [("NONE", "none"), ("MENUS ONLY", "menus"), ("ALWAYS", "always")],
         "The game's messages at the bottom left: never,\nin the menus only, or in games too.",
         None),
        ("CAMPAIGN PROGRESSION:", "game.campaign_progression",
         [("DEFAULT", "default"), ("ALL UNLOCKED", "all_unlocked")],
         "Default: finish a level to unlock the next.\nAll unlocked: every campaign level can be played.",
         None),
        # (port/android/host/host_packed_maps.c)
        ("PACK MAPS:", "game.pack_maps",
         [("OFF", "off"), ("WHEN LOADED", "loaded"), ("ALL MAPS", "all")],
         "Keep maps packed with zstd: they load faster\nand take about half the room.",
         None),
    ],
    # (the phone's: game.custom_maps.path, a folder chosen with Android's
    # folder picker and shown in the row, written with OK:
    # menu_functions.c's "port custom maps" functions)
    "fields": [
        ("CUSTOM MAPS FOLDER:", "port custom maps pick", "custom_maps_folder",
         "Where Custom Edition maps are read from and\ndownloaded to. A chooses another folder.", "android"),
    ],
    "field_label_width": 290,
    "inputs": ["port custom maps update"],
    "handlers": ['<on event="created" run="port custom maps init"/>'],
    "categories": [
        ("RAGDOLLS", "gameplay/ragdolls", "How the bodies of players and the AI fall."),
        ("THIRD PERSON", "gameplay/third_person",
         "The view over your shoulder on foot, which\nsides and how far back."),
        ("RANDOMIZER", "gameplay/randomizer",
         "The randomizer: a campaign level's enemies\nand weapons swapped."),
        ("SKULLS", "gameplay/skulls", "The Master Chief Collection's skulls, and\nhow they are found."),
        ("SCORING", "gameplay/scoring", "The campaign's score, its time and par times,\nand medals, in multiplayer too."),
        ("COMMUNITY", "gameplay/community",
         "Online leaderboards, the daily challenge, and\nthe community server."),
    ],
}
SCREENS["gameplay/ragdolls"] = {
    "screen": "ragdolls_settings_screen", "header": _GAMEPLAY_HEADER, "spacing": 30,
    "rows": [
        ("PLAYER RAGDOLLS:", "game.ragdoll_players",
         [("NONE", "none"), ("WOODY", "woody"), ("HALO 2", "halo2")],
         "How a player's body falls:\nthe animation, a loose ragdoll, or Halo 2's.",
         None),
        ("AI RAGDOLLS:", "game.ragdoll_ai",
         [("NONE", "none"), ("WOODY", "woody"), ("HALO 2", "halo2")],
         "How an AI's body falls:\nthe animation, a loose ragdoll, or Halo 2's.",
         None),
    ],
}
# (the view over the shoulder on foot: port/linux/game/third_person.c; where
# the game leaves it to the player, the campaign and co-op, or a mode such as
# Floodfection's CAMERA)
SCREENS["gameplay/third_person"] = {
    "screen": "third_person_settings_screen", "header": _GAMEPLAY_HEADER, "spacing": 30,
    "rows": [
        ("THIRD PERSON:", "game.third_person", ON_OFF,
         "On foot, the view over your shoulder: the\ncampaign, co-op, and modes that allow it.",
         None),
        ("SHOULDER:", "game.third_person_shoulder", [("RIGHT", "right"), ("LEFT", "left"), ("CENTER", "center")],
         "Over which shoulder the view looks, or from\nabove your head. Shots go from your eye.",
         None),
        ("DISTANCE:", "game.third_person_distance", [("NEAR", "near"), ("NORMAL", "normal"), ("FAR", "far")],
         "How far behind you the view is. A scope's\nzoom is first person.",
         None),
    ],
}
# (the campaign's scoring: port/linux/game/campaign_score.c, the score and
# time at the bottom right, the skulls' icons above them, and the
# scoreboard's scores; campaign_medals.c, with it, medals worth points)
SCREENS["gameplay/scoring"] = {
    "screen": "scoring_settings_screen", "header": _GAMEPLAY_HEADER, "spacing": 30,
    "rows": [
        ("SCORING:", "game.campaign_score", ON_OFF,
         "Score each kill in the campaign: your score and\ntime at the bottom right, everyone's on tab.",
         None),
        ("CO-OP SCORING:", "network.coop_score_type", [("INDIVIDUAL", "competitive"), ("TEAM", "cooperative")],
         "Co-op, split screen or online: each player's own\nscore, or the team's together. The host's counts.",
         None),
        ("MEDAL POPUPS:", "game.campaign_medals", ON_OFF,
         "Show the medals you win at the center left as\nyou win them. Medals always count with scoring.",
         None),
        # (campaign_score.c's campaign_score_palette_set; CUSTOM COLOR shown
        # with HUD COLOR's CUSTOM, the rows below it closing its gap:
        # menu_functions.c's gameplay_screen_update)
        ("HUD COLOR:", "game.score_hud_color",
         [("DEFAULT", "default"), ("SPARTAN", "spartan"), ("CUSTOM", "custom")],
         "The score panel's color: its own blue, your\nSpartan's (or team's), or one you choose.",
         None),
        ("CUSTOM COLOR:", "game.score_hud_custom_color", [(c.upper(), c) for c in SHIELD_COLORS],
         "The score panel's color with HUD COLOR's\nCUSTOM, whatever your Spartan's is.",
         None),
        # (campaign_score.c's campaign_score_hud_inset: the panel, its
        # medals and the skulls over it in from the corner, for a screen
        # that cuts the game's edges off; 7.5% the stock HUD's safe frame)
        ("HUD EDGE MARGIN:", "game.score_hud_margin",
         [("NONE", "0")] + [(f"{value:g}%", f"{value:g}") for value in (1, 2, 3, 4, 5, 6)] +
         [("7.5% SAFE", "7.5"), ("10%", "10")],
         "Move the score panel, medals and skulls in from\nthe corner, if your screen cuts them off.",
         None),
        # (multiplayer's: campaign_score.c's multiplayer panel and medals,
        # this machine's alone; MEDALS and SCORE HUD shown with MULTIPLAYER
        # on: menu_functions.c's gameplay_screen_update)
        ("MULTIPLAYER:", "game.multiplayer_scoring", ON_OFF,
         "Medals and a score panel in multiplayer games,\nyours alone. Nothing is sent to other players.",
         None),
        ("MEDALS:", "game.multiplayer_medals", ON_OFF,
         "Multiplayer: the campaign's medals for your\nkills, as you win them and the last few.",
         None),
        ("SCORE HUD:", "game.multiplayer_score_hud", ON_OFF,
         "Multiplayer: your kills and deaths, and the\ngame's score, at the bottom right.",
         None),
    ],
    "inputs": ["gameplay screen update"],
}
# (Community: the daily challenge and the online leaderboards, port/linux/
# game/community.c; SERVER ADDRESS shown with SERVER CUSTOM, typed in its row
# and written with OK: menu_functions.c's "port daily settings" functions)
SCREENS["gameplay/community"] = {
    "screen": "community_settings_screen", "header": _GAMEPLAY_HEADER, "spacing": 30,
    "rows": [
        ("DAILY CHALLENGE:", "game.daily_challenge", ON_OFF,
         "Campaign's DAILY CHALLENGE: a level a day, its\nenemies and skulls the same for everyone.",
         None),
        ("ONLINE:", "community.enabled", ON_OFF,
         "Enable online features like campaign mission and\ndaily challenge global leaderboards.",
         None),
        ("SHARE LEVEL SCORES:", "community.upload_scores", ON_OFF,
         "Online: each campaign level you win with scoring\non goes to its online leaderboard.",
         None),
        ("SERVER:", "community.server_mode", [("DEFAULT", "default"), ("CUSTOM", "custom")],
         "Default: the OpenCE server. Custom: another\ncommunity server, at the address below.",
         None),
    ],
    # (the social settings are opened directly by the Social screen's SETTINGS:
    # _social; Chat's CHAT IDENTITY opens the account name and colour screen)
    "fields": [
        ("SERVER ADDRESS:", "port daily server edit", "server_address",
         "The custom server's address, https://... A types\nit, Enter keeps it; OK writes it."),
    ],
    "inputs": ["port daily settings update"],
    "handlers": ['<on event="created" run="port daily settings init"/>'],
}
# (the social side, port/linux/game/social.c: the account, its records, and
# its Chat and Friends screens, opened by the Social screen's SETTINGS (the
# main menu's Y, _social; menu_functions.c's social_screen_choose), with its
# header; in the profile settings' folder still, as they were)
_SOCIAL_HEADER = ("header_social", f"{SOCIAL}/header_social")
SCREENS["gameplay/community/social"] = {
    "screen": "social_settings_screen", "header": _SOCIAL_HEADER, "spacing": 30,
    "rows": [
        ("SOCIAL:", "social.enabled", ON_OFF,
         "Your account on the community server, with no\nsign-up: friends, the fork's chat, your records.",
         None),
        ("RECORD MATCHES:", "social.record_matches", ON_OFF,
         "Your matches and campaign levels won go to your\nrecords: totals, medals, and your latest games.",
         None),
    ],
    "categories": [
        ("CHAT", "gameplay/community/social/chat",
         "The fork's chat: world and private lines, the\nreported players, the muted and blocked."),
        ("FRIENDS", "gameplay/community/social/friends",
         "Your friend list: requests, what friends see\nof you, and joining the games you host."),
    ],
}
SCREENS["gameplay/community/social/chat"] = {
    "screen": "social_chat_settings_screen", "header": _SOCIAL_HEADER, "spacing": 30,
    "rows": [
        ("FORK CHAT:", "social.chat", ON_OFF,
         "The fork's chat box, in games and the menus\n(T, Y; L + R + D-pad Up). Off: the game's own.",
         None),
        ("WORLD CHAT:", "social.global_chat", ON_OFF,
         "Hear the GLOBAL channel: every player of the\nfork who is online.",
         None),
        ("SHOW WORLD CHAT:", "social.global_everywhere", [("ALWAYS", "true"), ("GLOBAL TAB", "false")],
         "Always: world lines show with the others, in a\nmatch too. Global tab: in a match, only there.",
         None),
        ("PRIVATE CHATS:", "social.private_chat", ON_OFF,
         "Private lines reach you, and you can send them.\nOff: no one's private line reaches you.",
         None),
        ("PRIVATE FROM:", "social.private_anyone", [("EVERYONE", "true"), ("FRIENDS", "false")],
         "Private lines with any player, or with your\nfriends alone (both ways).",
         None),
        ("REPORTED PLAYERS:", "social.show_reported", [("HIDE", "false"), ("SHOW", "true")],
         "The lines of players many others reported:\nhidden, or shown marked REPORTED.",
         None),
    ],
    "actions": [
        ("CHAT IDENTITY:", "port social identity", "chat_identity",
         "Set the name and colour other players see in chat.", []),
    ],
}
SCREENS["gameplay/community/social/friends"] = {
    "screen": "social_friends_settings_screen", "header": _SOCIAL_HEADER, "spacing": 30,
    "rows": [
        ("FRIEND LIST:", "social.friends", ON_OFF,
         "Your friend list. Off: your friends see you\noffline, and no one can ask to be your friend.",
         None),
        ("FRIEND INVITES:", "social.friend_requests", [("ANYONE", "true"), ("CODE ONLY", "false")],
         "Anyone: players can ask from the chat or your\npage. Code only: by your code (Social hides it).",
         None),
        ("ACTIVITY:", "social.show_activity", [("SHOW", "true"), ("HIDE", "false")],
         "Your friends see what you play and your latest\nmatches. Hide: only that you are online.",
         None),
        ("INSTANT JOIN:", "social.instant_join", [("ALLOW", "true"), ("BLOCK", "false")],
         "Friends join your private or password game\nfrom their friend list. Public ones always can.",
         None),
    ],
}
SCREENS["gameplay/randomizer"] = {
    "screen": "randomizer_settings_screen", "header": _GAMEPLAY_HEADER, "spacing": 30,
    "rows": [
        ("RANDOMIZER:", "game.randomizer",
         [("OFF", "false"), ("ON", "true")],
         "On: after a campaign level's difficulty, a screen\nsets how that level's enemies and weapons change.",
         None),
        ("GO CRAZY:", "game.randomizer_crazy", [("OFF", "false"), ("ON", "true")],
         "On: the choices below. Off: none of them, and\none flood infection pod in three is swapped.",
         None),
        # (Go Crazy's parts, shown with it on: menu_functions.c's
        # gameplay_screen_update)
        ("ANY NPC, ANY WEAPON:", "game.randomizer_crazy_weapons", [("OFF", "false"), ("ON", "true")],
         "Any NPC can hold any weapon, but may not\nknow how to use it.",
         None),
        ("ENGINEERS & SENTINELS:", "game.randomizer_crazy_enemies", [("OFF", "false"), ("ON", "true")],
         "The unused NPCs join the enemy pools.",
         None),
        ("FLAMETHROWER:", "game.randomizer_crazy_flamethrower", [("OFF", "false"), ("ON", "true")],
         "The multiplayer flamethrower can be chosen as\na weapon type and joins the mixed pools.",
         None, "randomizer_crazy_flame"),
        ("FLOOD PODS SWAPPED:", "game.randomizer_crazy_pods",
         [(f"{percent}%", str(percent)) for percent in range(10, 101, 10)],
         "How many flood infection pods become other\nenemies. The rest are left out.",
         None),
    ],
    "inputs": ["gameplay screen update"],
}
SCREENS["gameplay/skulls"] = {
    "screen": "skulls_settings_screen", "header": _GAMEPLAY_HEADER, "spacing": 30,
    "rows": [
        ("SKULLS:", "game.skulls",
         [("OFF", "false"), ("ON", "true")],
         "On: after a campaign level's difficulty, a screen\nturns the Master Chief Collection's skulls on.",
         None),
        # (shown with SKULLS on, once UNLOCK BY PLAYING was chosen:
        # menu_functions.c's gameplay_screen_update)
        ("ALL SKULLS:", "game.skulls_all_unlocked",
         [("OFF", "false"), ("ON", "true")],
         "On: every skull can be picked, and none drop.\nOff: enemies drop the skulls you haven't found.",
         None),
        # (shown with ALL SKULLS off: menu_functions.c's gameplay_screen_update)
        ("INSTANT UNLOCK:", "game.skulls_instant_unlock",
         [("OFF", "false"), ("ON", "true")],
         "On: a skull you pick up is unlocked at once.\nOff: finish the level to unlock it.",
         None),
        # (shown with INSTANT UNLOCK off too: menu_functions.c's
        # gameplay_screen_update)
        ("LOSE ON DEATH:", "game.skulls_lose_on_death",
         [("OFF", "false"), ("ON", "true")],
         "On: dying loses the skulls you picked up and\nhave not unlocked yet. Off: you keep them.",
         None),
        # (shown with ALL SKULLS off: menu_functions.c's gameplay_screen_update.
        # The host's in co-op, whose enemies drop its locked skulls)
        ("SKULLS PER LEVEL:", "game.skulls_drop_count",
         [("BY DIFFICULTY", "0")] + [(str(count), str(count)) for count in range(1, 9)],
         "How many locked skulls a level's enemies drop.\nBy difficulty: 1 on Easy to 4 on Legendary.",
         None),
        ("DROP CHANCE:", "game.skulls_drop_chance",
         [("1/4X", "25"), ("1/2X", "50"), ("1X", "100"), ("2X", "200"), ("4X", "400")],
         "How likely a kill drops a skull. The first\nskull of a level drops at the first kill.",
         None),
    ],
    # (a row that runs a function: A once asks, A again resets. Its help's
    # next two strings are the question and the done, which
    # menu_functions.c's gameplay_screen_update shows; it is the last row)
    "actions": [
        ("RESET SKULL PROGRESS", "skulls reset progress", "reset_progress",
         "Forget every skull found, and ask again how\nthe skulls are had.",
         ["Press A again to forget every skull found.\nThis cannot be undone.",
          "Skull progress reset. Every skull is to be\nfound again."]),
    ],
    "inputs": ["gameplay screen update"],
}
# Network Setup's server browser (menu_functions.c's lobby_browser_update): where
# its games come from (network.listings, master_list.c), the Filters screen's
# settings and its order; the master servers that answered, shown, not set
# (a row with no values: its value's text, menu_functions.c's
# master_servers_show)
SCREENS["network_setup/server_browser"] = {
    "screen": "server_browser_settings_screen", "header": _network["header"], "spacing": 30,
    "rows": [
        ("LISTS:", "network.listings",
         [("ALL GAMES", "both"), ("DEDICATED", "masters"), ("P2P GAMES", "brokers")],
         "The master servers' dedicated servers, the games\nplayers host (through the brokers), or all of them.", None),
        ("SHOW EMPTY SERVERS:", "network.browser_show_empty", YES_NO, "List games no one is playing yet.", None),
        ("SHOW FULL SERVERS:", "network.browser_show_full", YES_NO, "List games with no room left.", None),
        ("SHOW MISSING MAPS:", "network.browser_maps",
         [("NO", "no"), ("YES", "yes"), ("IF DOWNLOADABLE", "downloadable")],
         "List games on maps you do not have: IF\nDOWNLOADABLE, those Map Sharing can download.", None),
        # (a column title chosen again writes the order reversed, "-players": the row shows its order's word,
        # menu_functions.c's setting_value_index, and writes it again only if another is chosen)
        ("SORT BY:", "network.browser_sort",
         [("PLAYERS", "players"), ("DEDICATED FIRST", "dedicated"), ("NAME", "name"), ("MAP", "map"),
          ("GAME TYPE", "type"), ("LOCKED FIRST", "locked"), ("PING", "ping")],
         "The list's order. Its column titles sort it too;\nchoosing one again reverses it.", None),
        ("MASTER SERVERS:", "network.masters_file", None,
         "The master servers (masters.txt) that answered\nwhen the Server Browser last asked.", None,
         "master_servers"),
    ],
}
# (the read-only row's words, its screen's words: menu_functions.c's
# master_servers_show)
SCREENS["network_setup/server_browser"]["words"] = ["OF", "NONE LISTED", "NOT ASKED YET", "OFF"]

# Network Setup's Discord account (port/linux/src/player_link.c): the account
# linked at the master servers (masters.txt's, up to 4), which a dedicated
# server that blocks VPNs lets in from one when it is listed by the master the
# account is linked with. A row a master: its state; LINK WITH MASTER n opens
# that master's page in the browser (on OK; the master a refusing server needs
# is chosen already), UNLINK ALL forgets the account (link.action is no
# setting of config.toml's: menu_functions.c's setting_write does it). The
# rows' text: menu_functions.c's discord_account_show, its words
SCREENS["network_setup/discord_account"] = {
    "screen": "discord_account_settings_screen", "header": _network["header"], "spacing": 30,
    "wide_values": ["link_master_1", "link_master_2", "link_master_3", "link_master_4"],
    "rows": [
        ("DISCORD ACCOUNT:", "network.link_share", None,
         "The Discord account linked to this game, and with\nhow many of the master servers.", None,
         "discord_account"),
        *[(f"MASTER {n}:", "network.masters_file", None,
           "A master server (masters.txt) and the account\nlinked with it: a server it lists lets it in.", None,
           f"link_master_{n}") for n in range(1, 5)],
        ("LINK:", "link.action",
         [("NO CHANGE", "none")] + [(f"WITH MASTER {n}", f"link_{n}") for n in range(1, 5)] +
         [("UNLINK ALL", "unlink")],
         "WITH MASTER n opens that master's page in the\nbrowser (on OK). UNLINK ALL forgets the account.", None,
         "link_action"),
        ("SHOW TO SERVERS:", "network.link_share",
         [("WHEN ASKED", "when_needed"), ("ALWAYS", "always"), ("NEVER", "never")],
         "Which servers see your Discord account: WHEN\nASKED, those that block VPNs, joined from one.", None),
    ],
    "words": ["NOT LINKED", "LINKED AS", "WAITING: CODE", "REVOKED", "EXPIRED:", "OF", "A SERVER NEEDS IT", "NONE"],
}

# Network Setup's streamer mode (port/linux/game/text_filter.c): words hidden
# in what other players, maps and mods show, each group from a severity of
# Surge AI's on (port/assets/text_filter)
STREAMER_LEVELS = [("OFF", "off"), ("SEVERE", "severe"), ("STRONG AND WORSE", "strong"), ("MILD AND WORSE", "mild")]
SCREENS["network_setup/streamer_mode"] = {
    "screen": "streamer_mode_settings_screen", "header": _network["header"], "spacing": 30,
    "rows": [
        ("STREAMER MODE:", "streamer.enabled", ON_OFF,
         "Hide offensive words in names and text from\nother players, maps and mods, as stars.", None),
        ("CENSOR SLURS:", "streamer.slurs", STREAMER_LEVELS,
         "Slurs about race, sexuality, gender and\ndisability.", None),
        ("CENSOR SWEARING:", "streamer.swearing", STREAMER_LEVELS,
         "Swearing and sexual words (STRONG AND WORSE\nleaves the mildest showing).", None),
        ("CENSOR INSULTS:", "streamer.insults", STREAMER_LEVELS,
         "Name-calling and insults that are not slurs.", None),
    ],
}

# Network Setup in a game (the pause menu's SETTINGS: port/linux/game/
# menu_tags.c's pause_network_patch): its pages alone, without the rows that
# would drop the game (internet play) or are for the main menu (the router,
# the clipboard, the updates)
SCREENS["network_setup/in_game"] = {
    "screen": "in_game_network_settings_screen", "header": _network["header"], "spacing": 30,
    "platform_places": True, "rows": [],
    "categories": [category for category in _network["categories"]
                   if category[1] not in ("network_setup/server_browser", "network_setup/steam_workshop")],
}

# Controls Setup: the keyboard and mouse's actions, in groups (the order of
# port/linux/game/menu_functions.c's table of them)
CONTROL_GROUPS = ["MOVEMENT", "WEAPONS", "ACTIONS", "COMMUNICATION",
                  # (Content Extended's Forge editor's, keyboard and pad:
                  # port/forge's forge_hooks.c fills their rows; a build
                  # without Forge shows them empty)
                  "FORGE", "FORGE PAD"]
# (the rows a group shows: menu_functions.c's CONTROL_ROWS of the game's own
# groups, Forge's more)
CONTROL_ROWS = 11

# the settings whose rows have the wider spinner (a device's name)
WIDE_SETTINGS = {"audio.output_device", "audio.input_device", "streamer.slurs", "streamer.swearing",
                 "streamer.insults", "network.listings", "network.browser_maps", "network.browser_sort",
                 "profile.button_preset"}

# Teamplay Options' rows of the port's (_teamplay_options_extras): the
# gametype's FORCE TEAM SPAWNS, then the host's voice chat and vote kicks;
# each row's key, its label, its choices' words (menu_functions.c's
# gametype_options give their values) and their helps
TEAMPLAY_EDIT = "main_menu/settings_select/multiplayer_setup/teamplay_options_edit"
VOICE_QUALITIES = (8, 12, 16, 24, 32, 48, 64)
# (the rows' step: closer than the PC's 30px, so that all of Server Setup's
# fit above the help text, which moves down to TEAMPLAY_HELP_TOP)
TEAMPLAY_STEP = 26
TEAMPLAY_HELP_TOP = 351
# (game_engine.c's game_engine_force_team_spawns: the gametype's own, so
# shown in Edit Gametypes' copy too, and not on Server Setup's VOICE OPTIONS)
TEAMPLAY_GAMETYPE_ROWS = [
    ("force_team_spawns", "FORCE TEAM SPAWNS:", ["OFF", "ON"], [
        "Players will spawn at any spawn point the\\ngametype allows.",
        "Players will only spawn at their own team's\\nCapture the Flag spawn points.",
    ]),
]
TEAMPLAY_ROWS = [
    ("voice_mode", "VOICE CHAT:", ["OFF", "TEAM NEAR", "ANYONE NEAR", "TEAM", "TEAM, ENEMIES NEAR"], [
        "No voice chat during the game.",
        "Players hear their teammates who are near them.",
        "Players hear everyone who is near them.",
        "Players hear all their teammates, wherever they\\nare.",
        "Players hear all their teammates, and the enemies\\nwho are near them.",
    ]),
    ("voice_lobby", "LOBBY VOICE CHAT:", ["ON", "OFF"], [
        "Everyone hears everyone in the lobby, before and\\nafter the game.",
        "No voice chat in the lobby.",
    ]),
    ("voice_kbps", "VOICE QUALITY:", [f"{kbps} KBPS" for kbps in VOICE_QUALITIES],
     [f"Voices at {kbps} kilobits a second, in the lobby\\nand in the game." for kbps in VOICE_QUALITIES]),
    ("voice_proximity", "VOICE NEAR DISTANCE:", ["15 M", "30 M", "45 M", "60 M", "90 M", "150 M"],
     [f"Players {metres} metres apart or less are near\\nfor voice chat." for metres in (15, 30, 45, 60, 90, 150)]),
    # (network_votekick.c)
    ("votekick", "VOTE KICK:", ["ON", "OFF"], [
        "Players can vote to kick a player, from the\\nscoreboard.",
        "Players cannot vote to kick anyone.",
    ]),
    # (network_chat.c: one row for the chat and its links, as Teamplay
    # Options has room for one more)
    ("text_chat", "TEXT CHAT:", ["ON", "WITH LINKS", "OFF"], [
        "Players can type to each other; lines with links\\nare refused.",
        "Players can type to each other, links too.",
        "No text chat in the game.",
    ]),
]
# (Teamplay Options' rows of the port's, in order)
TEAMPLAY_EXTRA_ROWS = TEAMPLAY_GAMETYPE_ROWS + TEAMPLAY_ROWS

# the profile menu's words for what its items now open
STRING_OVERRIDES = {
    f"{PE}/profile_edit_descriptions": [
        "Rename this profile.\\n\\n\\nProfile:",
        "Choose the keys and mouse\\nbuttons for each action.\\n\\nProfile:",
        "Set this profile's controller\\nsensitivity and layouts.\\n\\nProfile:",
        "Adjust the mouse's sensitivity\\nand aiming.\\n\\nProfile:",
        "Adjust the volume of the music\\nand of everything else.\\n\\nProfile:",
        "Choose a window or the full\\nscreen, the frame rate and more.\\n\\nProfile:",
        "Internet play, updates and the\\nmultiplayer HUD.\\n\\nProfile:",
        "Arena Evolved's own settings:\\ncontrols, HUD, video and more.\\n\\nProfile:",
        "Change the current profile's\\nfree-for-all multiplayer color.\\n\\nProfile:",
        "How players and the AI fall:\\nthe animation, or a ragdoll.\\n\\nProfile:",
        "The people behind the game, and\\nthe licenses of what it uses.\\n\\nProfile:",
    ],
}


def attributes(pairs: list) -> str:
    return "".join(f" {key}={quoteattr(str(value))}" for key, value in pairs if value is not None)


def _widget(name: str, pairs: list, inner: list) -> list:
    return [f"\t<widget{attributes([('name', name)] + pairs)}>", *[f"\t\t{line}" for line in inner], "\t</widget>"]


def _strings(name: str, texts: list) -> list:
    return [f"\t<strings{attributes([('name', name)])}>",
            *[f"\t\t<string{attributes([('text', text)])}/>" for text in texts], "\t</strings>"]


def _button(name: str, caption: int, handlers: list) -> list:
    pairs = [("type", "text"), ("width", 128), ("height", 24), ("bitmap", "bitmaps/text_button_background"),
             ("string_list", "strings/common_button_captions"), ("string_index", caption), ("font", "ui\\small_ui"),
             ("color", "#FFFFFFFF"), ("align", "center"), ("text_y", 2)]
    return _widget(name, pairs, handlers + ['<on event="left_mouse" run="mouse emit accept event"/>'])


def _screen(folder: str, spec: dict, rows: list, list_inputs: list, list_handlers: list, extra: list,
            screen_children=()) -> list:
    """a screen: its header, the list of rows (with the help line as its
    description), and the buttons"""
    base = folder if folder.startswith("main_menu/") else f"{PE}/{folder}"
    header, header_bitmap = spec["header"]
    lines = []
    # (save_on_leave: B and Cancel write the screen, as OK does, then go back)
    leave = ['<on event="b" run="port settings save" back="true"/>',
             '<on event="back" run="port settings save" back="true"/>'] if spec.get("save_on_leave") else \
        ['<on event="b" back="true"/>', '<on event="back" back="true"/>']
    lines += _widget(f"{base}/{spec['screen']}",
                     [("width", 640), ("height", 480), ("flags", "pass_unhandled_to_focused_child pause_game"),
                      ("bitmap", "bitmaps/gradient")],
                     [*leave,
                      f'<child{attributes([("widget", f"{base}/{header}")])}/>',
                      f'<child{attributes([("widget", f"{base}/options_menu")])}/>',
                      *[f'<child{attributes([("widget", f"{base}/note_{index}"), ("x", 54), ("y", 73 + place * spec["spacing"]), ("platform", platform)])}/>'
                        for index, (_, platform, place) in enumerate(spec.get("notes", []))],
                      *spec.get("screen_children", []), *screen_children])
    header_pairs = [("controller", 1), ("left", 35), ("top", 11), ("width", 605), ("height", 59)]
    # (a screen with no title picture: its title in text, header_text)
    header_pairs += ([("type", "text"), ("text", spec["header_text"]), ("font", "ui\\large_ui"), ("color", "#FFFFFFFF"),
                      ("text_x", 30), ("text_y", 20)] if spec.get("header_text") else [("bitmap", header_bitmap)])
    lines += _widget(f"{base}/{header}", header_pairs, [])
    # (a note is text alone, which the focus never lands on)
    for index, (text, platform, _) in enumerate(spec.get("notes", [])):
        lines += _widget(f"{base}/note_{index}", [("type", "text"), ("width", 512), ("height", 24), ("text", text),
                                                  ("font", "ui\\small_ui"), ("color", "#FF2896FF"), ("text_x", 13),
                                                  ("text_y", 5), ("text_flags", "no_focus_test"),
                                                  ("platform", platform)], [])
    lines += _widget(f"{base}/help", [("type", "text"), ("controller", 1), ("left", 68),
                                      ("top", spec.get("help_top", 350)), ("width", 482),
                                      ("height", spec.get("help_height", 60)), ("string_list", None if spec.get("dynamic_help") else f"{base}/help_strings"),
                                      ("font", spec.get("help_font", "ui\\large_ui")), ("color", "#FFFFFFFF")], [])
    children = [f'<data input="{name}"/>' for name in list_inputs] + list_handlers
    # (each row: its widget, platform, and the place it is in, else the next)
    for index, (row, platform, *place) in enumerate(rows):
        y = 73 + (place[0] if place else index) * spec["spacing"]
        children.append(f'<child{attributes([("widget", row), ("x", 54), ("y", y), ("platform", platform)])}/>')
    children.append(f'<child{attributes([("widget", f"{base}/button_bar"), ("y", 414)])}/>')
    lines += _widget(f"{base}/options_menu",
                     [("type", "column_list"), ("width", 640), ("height", 480),
                      ("flags", "pass_unhandled_to_focused_child up_down_tabs_children"),
                      ("description", f"{base}/help")], children)
    lines += _widget(f"{base}/button_bar",
                     [("type", "column_list"), ("width", 640), ("height", 28),
                      ("flags", "pass_unhandled_to_focused_child left_right_tabs_items")],
                     ['<child widget="common_button_back" x="510" y="1"/>'] if spec.get("back_only") else
                     [f'<child{attributes([("widget", f"{base}/button_defaults"), ("y", 1)])}/>',
                      *[f'<child{attributes([("widget", f"{base}/{key}"), ("x", x), ("y", 1), ("platform", platform)])}/>'
                        for key, _, _, platform, x in spec.get("bar_buttons", [])],
                      f'<child{attributes([("widget", f"{base}/button_ok"), ("x", 380), ("y", 1)])}/>',
                      '<child widget="common_button_cancel" x="510" y="1"/>'])
    for key, words, function, _, _ in spec.get("bar_buttons", []):
        lines += _text_button(f"{base}/{key}", words, [f'<on event="a" run="{function}"/>',
                                                       f'<on event="start" run="{function}"/>'])
    lines += extra
    return lines


def _placed(row: str, platform, members: list, places: dict) -> list:
    """a row's children (row, platform, place): one for its platforms where
    they have it in the same place, else one for each place, with the
    platforms whose place it is"""
    groups = {}
    for name in members:
        groups.setdefault(places[name], []).append(name)
    if len(groups) == 1:
        return [(row, platform, places[members[0]])]
    return [(row, " ".join(names) if len(names) < len(places) else None, place) for place, names in groups.items()]


def _setting_screen(folder: str, spec: dict) -> list:
    base = f"{PE}/{folder}"
    rows, extra = [], []
    background = "bitmaps/option_bkds"
    inset = 2 if spec.get("compact") else 0
    row_height = 28 - 2 * inset
    if inset:
        # Scale both frames together so the focus outline fits between neighbouring rows.
        background = f"{base}/row_background"
        extra += [f'<bitmap name="{background}">',
                  *(f'<frame png="ce/shell/bitmaps/option_bkds__{frame}.png" width="512" height="27"/>'
                    for frame in range(2)), '</bitmap>']
    place = -1
    # (the spinners' place in their rows and width: the arrows just past
    # their ends)
    spinner_x, spinner_width = spec.get("spinner", (320, 147))
    # (platform_places: each platform's rows in places of their own, with
    # no gap where the others' are; a row in one place for all its
    # platforms, else a child for each place. The Switch's are its own: a row
    # for "android" is the Android app's, port/linux/src/menu_files.c)
    places = {"desktop": -1, "android": -1, "switch": -1, "ps5": -1, "web": -1}
    for index, (label, setting, choices, _, platform, *named) in enumerate(spec["rows"]):
        key = named[0] if named else setting.split(".", 1)[1]
        row = f"{base}/op_{key}"
        shares = setting in spec.get("same_place", ()) or key in spec.get("same_place", ())
        if spec.get("platform_places"):
            members = platform.split() if platform else list(places)
            for name in members:
                if not shares:
                    places[name] += 1
            rows += _placed(row, platform, members, places)
        else:
            if setting not in spec.get("same_place", ()) and key not in spec.get("same_place", ()):
                place += 1
            rows.append((row, platform, place))
        # (a row with no values shows its value, set by the game: its text; a
        # wide one, a short label and a long value in the small font)
        if choices is None:
            wide_value = key in spec.get("wide_values", ())
            label_width, value_x, value_width = (130, 130, 382) if wide_value else (300, 286, 212)
            extra += _widget(row, [("width", 512), ("height", row_height), ("flags", "pass_unhandled_to_focused_child"),
                                   ("bitmap", background), ("color", "#FF2896FF"), ("platform", platform)],
                             [f'<child{attributes([("widget", f"{base}/{key}_label")])}/>',
                              f'<child{attributes([("widget", f"{base}/{key}_value"), ("x", value_x), ("y", 1 - inset)])}/>'])
            extra += _widget(f"{base}/{key}_label",
                             [("type", "text"), ("controller", 1), ("width", label_width), ("height", 22),
                              ("string_list", f"{base}/labels"), ("string_index", index), ("font", "ui\\large_ui"),
                              ("color", "#FF2896FF"), ("text_x", 13), ("text_y", 4 - inset)], [])
            extra += _widget(f"{base}/{key}_value",
                             [("type", "text"), ("controller", 1), ("width", value_width), ("height", 22),
                              ("text", "KEYBOARD" if key == "detected_button_style" else None),
                              ("font", "ui\\small_ui" if wide_value else "ui\\large_ui"), ("color", "#FF2896FF"),
                              ("align", "left" if wide_value else "center"), ("text_y", 5 if wide_value else 1),
                              ("text_flags", "no_focus_test")], [])
            continue
        # (a device's name wants the wider spinner Server Setup's co-op rows
        # have: WIDE_SETTINGS)
        wide = setting in WIDE_SETTINGS
        bumper_style = setting.startswith("display.hud_bumper_style")
        controller_style = setting.startswith(("display.hud_button_style", "display.hud_start_back_style"))
        label_width = 300
        if key in spec.get("long_labels", ()):
            label_width, spinner_x = 346, 350
        # Dynamic captions retain their help index without a string list that
        # would overwrite the player number during the engine's text update.
        extra += _widget(row, [("width", 512), ("height", row_height), ("flags", "pass_unhandled_to_focused_child"),
                               ("bitmap", background), ("color", "#FF2896FF"), ("platform", platform)],
                         [f'<child{attributes([("widget", f"{base}/{key}_label")])}/>',
                          f'<child{attributes([("widget", f"{base}/{key}_spinner"), ("x", 240 if controller_style or bumper_style else 286 if wide else spinner_x), ("y", 1 - inset)])}/>'])
        extra += _widget(f"{base}/{key}_label",
                         [("type", "text"), ("controller", 1), ("width", label_width), ("height", 22),
                          ("string_list", None if setting.startswith("display.hud_button_style") else f"{base}/labels"),
                          ("string_index", index), ("font", "ui\\large_ui"),
                          ("color", "#FF2896FF"), ("text_x", 13), ("text_y", 4 - inset)], [])
        extra += _widget(f"{base}/{key}_spinner",
                         [("type", "spinner"), ("left", None if wide else 3), ("top", 2), ("width", 252 if controller_style or bumper_style else 206 if wide else spinner_width),
                          ("height", 20), ("flags", "pass_unhandled_to_focused_child left_right_tabs_items"),
                          ("strings", "|".join(shown for shown, _ in choices)), ("setting", setting),
                          ("values", "|".join(value for _, value in choices)), ("font", "ui\\large_ui"),
                          ("color", "#FF2896FF"), ("align", "center"), ("text_y", 4 if wide else 1),
                          ("header_bitmap", "bitmaps/arrow_sm_left"), ("footer_bitmap", "bitmaps/arrow_sm_right"),
                          ("header_bounds", "7 -13 19 -7" if wide else "7 -6 19 0"),
                          ("footer_bounds", "7 254 19 260" if controller_style or bumper_style else "7 208 19 214" if wide
                           else f"7 {spinner_width + 3} 19 {spinner_width + 9}")],
                         ['<on event="created" run="port setting load"/>'] +
                         (['<on event="deleted" run="port setting save"/>'] if spec.get("save_on_leave") else []))
    # (each category's row: its label, the screen it opens, its help, and the
    # platforms it is for, as a row's: every one's when it names none)
    # (categories_after_fields: their rows below the actions' and fields',
    # not above)
    after = len(spec.get("actions", ())) + len(spec.get("fields", ())) if spec.get("categories_after_fields") else 0
    for index, (label, category_folder, _, *category_platform) in enumerate(spec.get("categories", ())):
        key = category_folder.rsplit("/", 1)[-1]
        row = f"{base}/op_{key}"
        target = f"{PE}/{category_folder}/{(SCREENS.get(category_folder) or CUSTOM_SCREENS[category_folder])['screen']}"
        platform = category_platform[0] if category_platform else None
        if spec.get("platform_places"):
            members = platform.split() if platform else list(places)
            for name in members:
                places[name] += 1
            rows += _placed(row, platform, members, places)
        else:
            rows.append((row, platform, place + 1 + after + index))
        extra += _widget(row, [("width", 512), ("height", row_height), ("flags", "pass_unhandled_to_focused_child"),
                               ("bitmap", background), ("color", "#FF2896FF"), ("platform", platform)],
                         [f'<on event="a" run="port settings keep" open="{target}"/>',
                          f'<on event="start" run="port settings keep" open="{target}"/>',
                          '<on event="left_mouse" run="mouse emit accept event"/>',
                          f'<child widget="{base}/{key}_label"/>'])
        extra += _widget(f"{base}/{key}_label",
                         [("type", "text"), ("controller", 1), ("width", 512), ("height", 22),
                          ("string_list", f"{base}/labels"), ("string_index", len(spec["rows"]) + index),
                          ("font", "ui\\large_ui"), ("color", "#FF2896FF"), ("text_x", 13), ("text_y", 4 - inset)], [])
    # (each action's row: its label, the function A runs, and its help, then
    # the helps that function shows)
    categories = len(spec.get("categories", ()))
    # (the places above the actions' and fields': none when the categories
    # are below them)
    above = 0 if spec.get("categories_after_fields") else categories
    for index, (label, function, key, _, _) in enumerate(spec.get("actions", ())):
        row = f"{base}/op_{key}"
        rows.append((row, None, place + 1 + above + index))
        extra += _widget(row, [("width", 512), ("height", 28), ("flags", "pass_unhandled_to_focused_child"),
                               ("bitmap", "bitmaps/option_bkds"), ("color", "#FF2896FF")],
                         [f'<on event="a" run="{function}"/>', f'<on event="start" run="{function}"/>',
                          '<on event="left_mouse" run="mouse emit accept event"/>',
                          f'<child widget="{base}/{key}_label"/>'])
        extra += _widget(f"{base}/{key}_label",
                         [("type", "text"), ("controller", 1), ("width", 512), ("height", 22),
                          ("string_list", f"{base}/labels"), ("string_index", len(spec["rows"]) + categories + index),
                          ("font", "ui\\large_ui"), ("color", "#FF2896FF"), ("text_x", 13), ("text_y", 4)], [])
    # (each field's row: its label, the function A runs (the typing begins,
    # or ends), its key (its value's widget is <key>_value, which the screen's
    # inputs show), its help and the platforms it is for, as a row's; its
    # label as wide as the screen's field_label_width, its value the rest)
    actions = len(spec.get("actions", ()))
    label_width = spec.get("field_label_width", 200)
    for index, (label, function, key, _, *field_platform) in enumerate(spec.get("fields", ())):
        row = f"{base}/op_{key}"
        platform = field_platform[0] if field_platform else None
        rows.append((row, platform, place + 1 + above + actions + index))
        extra += _widget(row, [("width", 512), ("height", 28), ("flags", "pass_unhandled_to_focused_child"),
                               ("bitmap", "bitmaps/option_bkds"), ("color", "#FF2896FF"), ("platform", platform)],
                         [f'<on event="a" run="{function}"/>', f'<on event="start" run="{function}"/>',
                          # (B ends the typing, else leaves as Cancel does)
                          '<on event="b" run="port field back"/>', '<on event="back" run="port field back"/>',
                          '<on event="left_mouse" run="mouse emit accept event"/>',
                          f'<child widget="{base}/{key}_label"/>',
                          f'<child widget="{base}/{key}_value" x="{label_width}" y="1"/>'])
        extra += _widget(f"{base}/{key}_label",
                         [("type", "text"), ("controller", 1), ("width", label_width), ("height", 22),
                          ("string_list", f"{base}/labels"),
                          ("string_index", len(spec["rows"]) + categories + actions + index),
                          ("font", "ui\\large_ui"), ("color", "#FF2896FF"), ("text_x", 13), ("text_y", 4)], [])
        extra += _widget(f"{base}/{key}_value",
                         [("type", "text"), ("controller", 1), ("width", 506 - label_width), ("height", 22),
                          ("font", "ui\\small_ui"),
                          ("color", "#FF2896FF"), ("align", "center"), ("text_y", 5), ("text_flags", "no_focus_test")],
                         [])
    # (a line of text the game fills each frame, under the rows: its game data input's)
    status = spec.get("status")
    if status:
        extra += _widget(f"{base}/{status['name']}",
                         [("type", "text"), ("controller", 1), ("left", status["left"]), ("top", status["top"]),
                          ("width", status["width"]), ("height", status["height"]), ("font", "ui\\large_ui"),
                          ("color", "#FFFFFFFF"), ("text_flags", "no_focus_test")],
                         [f'<data input="{status["input"]}"/>'])
        spec = dict(spec, screen_children=[*spec.get("screen_children", []),
                                           f'<child widget="{base}/{status["name"]}"/>'])
    extra += _button(f"{base}/button_defaults", 3, ['<on event="a" run="port settings defaults"/>',
                                                    '<on event="start" run="port settings defaults"/>'])
    extra += _button(f"{base}/button_ok", 1, ['<on event="a" run="port settings save" back="true"/>',
                                              '<on event="start" run="port settings save" back="true"/>'])
    extra += _strings(f"{base}/labels", [label for label, *_ in spec["rows"]] +
                      [label for label, *_ in spec.get("categories", ())] +
                      [label for label, *_ in spec.get("actions", ())] +
                      [label for label, *_ in spec.get("fields", ())])
    if spec.get("words"):
        extra += _strings(f"{base}/words", spec["words"])
    # (the help of the row whose label is string n is n + 1: the buttons' is 0.
    # A row whose help is a list has one for each value: its first in the
    # row's place, the others last, in turn: menu_functions.c's
    # settings_value_help, one such row a screen)
    value_helps = [help_text for _, _, _, help_text, *_ in spec["rows"] if isinstance(help_text, list)]
    if spec.get("at_helps"):
        # (the section's pages: any number of rows with a help for each value; such a row has "@first" in its place,
        # the string its first value's is, the values' helps after the rows', categories' and actions')
        after_rows = 1 + len(spec["rows"]) + len(spec.get("categories", ())) + sum(
            1 + len(more) for *_, more in spec.get("actions", ()))
        helps, listed = [""], []
        for _, _, choices, help_text, *_ in spec["rows"]:
            if isinstance(help_text, list):
                assert len(help_text) == len(choices)
                helps.append(f"@{after_rows + len(listed)}")
                listed += help_text
            else:
                helps.append(help_text)
        helps += [help_text for _, _, help_text, *_ in spec.get("categories", ())]
        helps += [text for *_, help_text, more in spec.get("actions", ()) for text in [help_text, *more]]
        extra += _strings(f"{base}/help_strings", [text.replace("\n", "\\n") for text in helps + listed])
    else:
        assert len(value_helps) <= 1, f"{folder}: one row with a help for each value at most"
        extra += _strings(f"{base}/help_strings",
                          [""] + [(help_text[0] if isinstance(help_text, list) else help_text).replace("\n", "\\n")
                                  for _, _, _, help_text, *_ in spec["rows"]] +
                          [help_text.replace("\n", "\\n") for _, _, help_text, *_ in spec.get("categories", ())] +
                          [text.replace("\n", "\\n") for *_, help_text, more in spec.get("actions", ())
                           for text in [help_text, *more]] +
                          [help_text.replace("\n", "\\n") for _, _, _, help_text, *_ in spec.get("fields", ())] +
                          [text.replace("\n", "\\n") for helps in value_helps for text in helps[1:]])
    # (the rows in the order of their places, which up and down follow)
    if spec.get("categories_after_fields"):
        rows.sort(key=lambda row: row[2])
    # (a note's place None: the one after its platform's last row)
    if spec.get("notes"):
        spec = dict(spec, notes=[(text, platform, places[platform] + 1 if place is None else place)
                                 for text, platform, place in spec["notes"]])
    return _screen(folder, spec, rows, ["port settings help", *spec.get("inputs", ())], spec.get("handlers", []),
                   extra)


def _controls_screen() -> list:
    folder = "controls_setup"
    base = f"{PE}/{folder}"
    # (the rows' places in pixels: SHOW: at the top, the commands under it
    # 24 apart, for the eleven a group may have; the help lower, under them)
    spec = {"screen": "controls_settings_screen", "spacing": 1, "help_top": 368, "help_height": 44,
            "header": ("header_profile_controls_settings", f"{base}/header_profile_controls_settings")}
    rows, extra = [(f"{base}/op_group", None, 0)], []
    extra += _widget(f"{base}/op_group", [("width", 512), ("height", 28), ("flags", "pass_unhandled_to_focused_child"),
                                          ("bitmap", "bitmaps/option_bkds"), ("color", "#FF2896FF")],
                     [f'<child{attributes([("widget", f"{base}/group_label")])}/>',
                      f'<child{attributes([("widget", f"{base}/group_spinner"), ("x", 200), ("y", 1)])}/>'])
    extra += _widget(f"{base}/group_label",
                     [("type", "text"), ("controller", 1), ("width", 200), ("height", 22), ("text", "SHOW:"),
                      ("font", "ui\\large_ui"), ("color", "#FF2896FF"), ("text_x", 13), ("text_y", 4)], [])
    extra += _widget(f"{base}/group_spinner",
                     [("type", "spinner"), ("left", 3), ("top", 2), ("width", 297), ("height", 20),
                      ("flags", "pass_unhandled_to_focused_child left_right_tabs_items"),
                      ("strings", "|".join(CONTROL_GROUPS)), ("font", "ui\\large_ui"), ("color", "#FF2896FF"),
                      ("align", "center"), ("text_y", 1), ("header_bitmap", "bitmaps/arrow_sm_left"),
                      ("footer_bitmap", "bitmaps/arrow_sm_right"), ("header_bounds", "7 -6 19 0"),
                      ("footer_bounds", "7 300 19 306")], [])
    for index in range(CONTROL_ROWS):
        row = f"{base}/op_command_{index + 1}"
        rows.append((row, None, 26 + 24 * index))
        extra += _widget(row, [("width", 512), ("height", 28), ("flags", "pass_unhandled_to_focused_child"),
                               ("bitmap", "bitmaps/option_bkds"), ("color", "#FF2896FF")],
                         ['<on event="a" run="controls begin binding"/>',
                          '<on event="start" run="controls begin binding"/>',
                          '<on event="left right" run="controls binding slot"/>',
                          f'<child{attributes([("widget", f"{base}/command_label")])}/>',
                          f'<child{attributes([("widget", f"{base}/command_binding"), ("x", 200)])}/>',
                          f'<child{attributes([("widget", f"{base}/command_binding"), ("x", 356)])}/>'])
    extra += _widget(f"{base}/command_label",
                     [("type", "text"), ("controller", 1), ("width", 200), ("height", 22), ("font", "ui\\large_ui"),
                      ("color", "#FF2896FF"), ("text_x", 13), ("text_y", 4)], [])
    extra += _widget(f"{base}/command_binding",
                     [("type", "text"), ("controller", 1), ("width", 152), ("height", 22), ("font", "ui\\small_ui"),
                      ("color", "#FF2896FF"), ("align", "center"), ("text_y", 5), ("text_flags", "no_focus_test")],
                     [])
    extra += _button(f"{base}/button_defaults", 3, ['<on event="a" run="controls screen defaults"/>',
                                                    '<on event="start" run="controls screen defaults"/>'])
    extra += _button(f"{base}/button_ok", 1, ['<on event="a" run="controls screen change set" back="true"/>',
                                              '<on event="start" run="controls screen change set" back="true"/>'])
    extra += _strings(f"{base}/help_strings", [
        "Choose what to show, with left and right.",
        "Enter sets the key chosen; left and right choose\\nwhich of two. Then press the new key or button.",
        "Press a key, a mouse button or turn the wheel...\\nEscape or a controller's B cancels, Delete clears it.",
    ])
    lines = _screen(folder, spec, rows, ["controls update menu"], ['<on event="created" run="controls screen init"/>'],
                    extra)
    # (B cancels a key's setting first)
    return [line.replace('<on event="b" back="true"/>', '<on event="b" run="controls back handler"/>')
            .replace('<on event="back" back="true"/>', '<on event="back" run="controls back handler"/>')
            for line in lines]


def _controller_screen() -> list:
    folder = "controller_remapping"
    base = f"{PE}/{folder}"
    rows, extra = [], []
    for key, label, choices in [("player", "PLAYER:", "P1|P2|P3|P4"),
                                ("group", "SHOW:", "MOVEMENT|COMBAT|GENERAL|COMMUNICATION|DEBUG")]:
        row = f"{base}/op_{key}"
        rows.append((row, None))
        extra += _widget(row, [("width", 512), ("height", 28), ("flags", "pass_unhandled_to_focused_child"),
                               ("bitmap", "bitmaps/option_bkds"), ("color", "#FF2896FF")],
                         [f'<child widget="{base}/{key}_label"/>', f'<child widget="{base}/pad_{key}" x="200" y="1"/>'])
        extra += _widget(f"{base}/{key}_label", [("type", "text"), ("controller", 1), ("width", 200),
                         ("height", 22), ("text", label), ("font", "ui\\large_ui"),
                         ("color", "#FF2896FF"), ("text_x", 13), ("text_y", 4)], [])
        extra += _widget(f"{base}/pad_{key}", [("type", "spinner"), ("left", 3), ("top", 2),
                         ("width", 297), ("height", 20), ("strings", choices),
                         ("flags", "pass_unhandled_to_focused_child left_right_tabs_items"),
                         ("font", "ui\\large_ui"), ("color", "#FF2896FF"), ("align", "center"), ("text_y", 1),
                         ("header_bitmap", "bitmaps/arrow_sm_left"), ("footer_bitmap", "bitmaps/arrow_sm_right"),
                         ("header_bounds", "7 -6 19 0"), ("footer_bounds", "7 300 19 306")], [])
    for index in range(6):
        row = f"{base}/op_pad_{index + 1}"
        rows.append((row, None))
        extra += _widget(row, [("width", 512), ("height", 28), ("flags", "pass_unhandled_to_focused_child"),
                               ("bitmap", "bitmaps/option_bkds"), ("color", "#FF2896FF")],
                         ['<on event="a start" run="port controller bind"/>',
                          '<on event="x" run="port controller clear"/>',
                          '<on event="left_mouse" run="mouse emit accept event"/>',
                          '<on event="left" run="port controller left"/>',
                          '<on event="right" run="port controller right"/>',
                          f'<child widget="{base}/pad_action"/>',
                          f'<child widget="{base}/pad_binding" x="220"/>'])
    extra += _widget(f"{base}/pad_action", [("type", "text"), ("controller", 1), ("width", 220),
                     ("height", 22), ("font", "ui\\small_ui"), ("color", "#FF2896FF"),
                     ("text_x", 13), ("text_y", 4)], [])
    extra += _widget(f"{base}/pad_binding", [("type", "text"), ("controller", 1), ("width", 280),
                     ("height", 22), ("font", "ui\\large_ui"), ("color", "#FF2896FF"),
                     ("align", "center"), ("text_y", 4), ("text_flags", "no_focus_test")], [])
    extra += _button(f"{base}/button_defaults", 3, ['<on event="a start" run="port controller defaults"/>'])
    extra += _button(f"{base}/button_ok", 1, ['<on event="a start" run="port controller save" back="true"/>'])
    lines = _screen(folder, SCREENS[folder], rows, ["port controller update"],
                   ['<on event="created" run="port controller init"/>',
                    '<on event="deleted" run="port controller close"/>'], extra)

    return [line.replace('<on event="b" back="true"/>', '<on event="b" run="port controller cancel" back="true"/>')
            .replace('<on event="back" back="true"/>', '<on event="back" run="port controller cancel" back="true"/>')
            for line in lines]


def _gameplay_profile_item() -> list:
    """Settings' Gameplay row, before About: the screen is this folder's"""
    name = f"{PE}/gameplay_profile_item"
    return _widget(name, [("type", "text"), ("left", 51), ("top", profile_row_top("gameplay_profile_item")), ("width", 232), ("height", 32),
                          ("bitmap", "bitmaps/list_item_bkd"), ("text", "GAMEPLAY"), ("font", "ui\\large_ui"),
                          ("color", "#FF2896FF"), ("text_x", 13), ("text_y", 5)],
                   [f'<on event="a" open="{PE}/gameplay/gameplay_settings_screen"/>',
                    f'<on event="start" open="{PE}/gameplay/gameplay_settings_screen"/>',
                    '<on event="left_mouse" run="mouse emit accept event"/>'])


def _ae_item() -> list:
    """the profile menu's ARENA EVOLVED, after NETWORK SETUP (WIDGET_PATCHES), opening its list of pages"""
    screen = f"{PE}/ae_settings/ae_settings_screen"
    return _widget(f"{PE}/ae_profile_item",
                   [("type", "text"), ("left", 51), ("top", profile_row_top("ae_profile_item")), ("width", 232),
                    ("height", 32), ("bitmap", "bitmaps/list_item_bkd"), ("string_list", f"{PE}/profile_edit_options"),
                    ("string_index", 13), ("font", "ui\\large_ui"), ("color", "#FF2896FF"), ("text_x", 13),
                    ("text_y", 5), ("platform", "desktop")],
                   [f'<on event="a" open="{screen}"/>', f'<on event="start" open="{screen}"/>',
                    '<on event="left_mouse" run="mouse emit accept event"/>'])


def _randomizer_spinner(base: str, key: str, index: int, setting: str, choices: list,
                        labels: str = "labels", label_width: int = 300) -> list:
    """one row of the randomizer screen: its label and the setting it shows.
    Every row's spinner is as wide as the widest choice needs, so the arrows
    of all of them line up, OFF/ON's too"""
    width, x, text_y = 236, 256, 4
    bounds = ("7 -13 19 -7", f"7 {width + 2} 19 {width + 8}")
    return _widget(f"{base}/op_{key}", [("width", 512), ("height", 28), ("flags", "pass_unhandled_to_focused_child"),
                                        ("bitmap", "bitmaps/option_bkds"), ("color", "#FF2896FF")],
                   [f'<child widget="{base}/{key}_label"/>',
                    f'<child{attributes([("widget", f"{base}/{key}_spinner"), ("x", x), ("y", 1)])}/>']) + \
        _widget(f"{base}/{key}_label",
                [("type", "text"), ("controller", 1), ("width", label_width), ("height", 22),
                 ("string_list", f"{base}/{labels}"), ("string_index", index), ("font", "ui\\large_ui"),
                 ("color", "#FF2896FF"), ("text_x", 13), ("text_y", 4)], []) + \
        _widget(f"{base}/{key}_spinner",
                [("type", "spinner"), ("left", 3), ("top", 2), ("width", width), ("height", 20),
                 ("flags", "pass_unhandled_to_focused_child left_right_tabs_items"),
                 ("strings", "|".join(shown for shown, _ in choices)), ("setting", setting),
                 ("values", "|".join(value for _, value in choices)), ("font", "ui\\large_ui"),
                 ("color", "#FF2896FF"), ("align", "center"), ("text_y", text_y),
                 ("header_bitmap", "bitmaps/arrow_sm_left"), ("footer_bitmap", "bitmaps/arrow_sm_right"),
                 ("header_bounds", bounds[0]), ("footer_bounds", bounds[1])],
                ['<on event="created" run="port setting load"/>'])


OFF_ON = [("OFF", "false"), ("ON", "true")]
RANDOMIZER_WEAPONS = [("PISTOL", "pistol"), ("ASSAULT RIFLE", "assault_rifle"), ("SHOTGUN", "shotgun"),
                      ("SNIPER RIFLE", "sniper_rifle"), ("ROCKETS", "rocket_launcher"),
                      ("FLAMETHROWER", "flamethrower"), ("PLASMA PISTOL", "plasma_pistol"),
                      ("PLASMA RIFLE", "plasma_rifle"), ("NEEDLER", "needler")]
# (the choices of the Tag Injector's profile: menu_functions.c's
# randomizer_screen_update passes over them unless a profile is played, and
# one of its tags of their kind is on)
TAG_INJECTOR_CHOICE = ("TAG INJECTOR", "tag_injector")
RANDOMIZER_WEAPON_POOLS = [("ANY", "any"), ("COVENANT", "covenant"), ("HUMAN", "human"),
                           ("PRECISION", "precision"), ("AUTOMATIC", "automatic"), ("POWER", "power"),
                           ("ONE TYPE", "one"), TAG_INJECTOR_CHOICE]
# EXTRA ENEMIES' multipliers, as co-op's STATIC MULTIPLIER has them
# (COOP_ENEMIES_MULTIPLIERS)
RANDOMIZER_EXTRA_ENEMIES = [2, 4, 8, 16, 32]


def _randomizer_actor_rows(prefix: str, who: str, pool_choices: list, pool_help: str) -> list:
    """a pool of actors' rows: the pool, its one type, and that type's custom
    type or rank. The enemies' (prefix "") and the allies' ("ally_") are the
    same rows, each of its own settings"""
    def row(key: str, label: str, choices, help_text: str) -> tuple:
        return (f"{prefix}{key}", label, f"game.randomizer_{prefix}{key}", choices, help_text)

    return [
        row("pool", f"{who} POOL:", pool_choices, pool_help),
        row("type", f"{who} TYPE:",
            [("GRUNT", "grunt"), ("ELITE", "elite"), ("JACKAL", "jackal"), ("HUNTER", "hunter"),
             ("COMBAT FORM", "flood_combat"), ("CARRIER FORM", "flood_carrier"), ("MARINE", "marine"),
             ("ENGINEER", "engineer"), ("SENTINEL", "sentinel"), TAG_INJECTOR_CHOICE],
            "The only actor a squad may become."),
        row("custom_type", "CUSTOM TYPE:", None,
            "The Tag Injector profile's AI of this type alone.\\nLeft and right choose another."),
        row("grunt_rank", "RANK:", [("ANY", "any"), ("MINOR", "minor"), ("MAJOR", "major"), ("SPEC OPS", "specops")],
            "Which grunts."),
        row("elite_rank", "RANK:",
            [("ANY", "any"), ("MINOR", "minor"), ("MAJOR", "major"), ("SPEC OPS", "specops"), ("ZEALOT", "zealot"),
             ("STEALTH", "stealth")],
            "Which elites. Zealots are the gold commanders."),
        row("jackal_rank", "RANK:", [("ANY", "any"), ("MINOR", "minor"), ("MAJOR", "major")], "Which jackals."),
        row("hunter_rank", "RANK:", [("ANY", "any"), ("MINOR", "minor"), ("MAJOR", "major")], "Which hunters."),
        row("flood_combat_rank", "FORM OF:", [("ANY", "any"), ("HUMAN", "human"), ("ELITE", "elite")],
            "Which combat forms."),
    ]


RANDOMIZER_ACTOR_POOLS = [("ANY", "any"), ("COVENANT", "covenant"), ("FLOOD", "flood"), ("HUMAN", "human"),
                          ("ONE TYPE", "one"), TAG_INJECTOR_CHOICE]
# the randomizer's pages, each a screen the randomizer's opens: its key, its
# title, the help of its row there, and its rows, top to bottom.
# menu_functions.c's randomizer_screen_update shows a row only while what it
# depends on is chosen (a pool's type with ONE TYPE, a rank with its type, a
# custom type with TAG INJECTOR) and closes the gaps. A row of no choices
# (None) is a custom type's: the Tag Injector profile's, which
# menu_functions.c shows and steps through (_randomizer_value_row)
RANDOMIZER_PAGES = [
    ("ai", "AI REPLACEMENT", "Which actors the enemies and your allies become.", [
        # (co-op's STATIC MULTIPLIER, for the randomizer's level: coop_enemies.c)
        ("extra_enemies", "EXTRA ENEMIES:", "game.randomizer_extra_enemies",
         [("OFF", "1"), *[(f"{value}X", str(value)) for value in RANDOMIZER_EXTRA_ENEMIES]],
         "Each squad of enemies that many times as large,\nwith co-op's extra enemies on top of it."),
        ("enemies", "ENEMIES:", "game.randomizer_enemies", OFF_ON,
         "On: a squad's actors are taken from the pool."),
        *_randomizer_actor_rows("", "ENEMY", RANDOMIZER_ACTOR_POOLS,
                                "Which actors a squad may become. Tag Injector:\\nthe profile's AI alone."),
        ("allies", "ALLIES:", "game.randomizer_allies", OFF_ON,
         "On: the marines beside you are swapped too,\\nonce out of any vehicle. Off: they stay."),
        *_randomizer_actor_rows("ally_", "ALLY", [("AS ENEMIES", "as_enemies"), *RANDOMIZER_ACTOR_POOLS],
                                "Which actors your allies may become. As enemies:\\nthe enemy pool's, ENEMIES on or off."),
    ]),
    ("weapons", "AI WEAPONS", "The weapons the AI is given.", [
        ("enemy_weapons", "AI WEAPONS:", "game.randomizer_enemy_weapons", OFF_ON,
         "On: an actor's weapon is swapped for one it\\ncan hold; one that can hold none keeps its own."),
        ("weapon_pool", "WEAPON POOL:", "game.randomizer_weapon_pool", RANDOMIZER_WEAPON_POOLS,
         "Which weapons an actor may be given. An actor\\nthat can hold none of them keeps its own."),
        ("weapon_type", "WEAPON TYPE:", "game.randomizer_weapon_type",
         RANDOMIZER_WEAPONS + [("FUEL ROD", "fuel_rod"), ("ENERGY SWORD", "energy_sword"), TAG_INJECTOR_CHOICE],
         "Only enemies that can hold it get it; others\\nkeep theirs (Go Crazy lends them the hands)."),
        ("weapon_custom", "CUSTOM TYPE:", "game.randomizer_weapon_custom", None,
         "The Tag Injector profile's weapons of this type\\nalone, for those that can hold them."),
    ]),
    ("pickups", "WEAPON PICKUPS", "The weapons lying in the level.", [
        ("pickups", "WEAPON PICKUPS:", "game.randomizer_pickups", OFF_ON,
         "On: a weapon lying in the level is swapped.\\nOne a script names stays."),
        ("pickup_pool", "PICKUP POOL:", "game.randomizer_pickup_pool", RANDOMIZER_WEAPON_POOLS,
         "Which weapons a pickup may become. A weapon\\nthe level lacks comes from another level."),
        ("pickup_type", "PICKUP TYPE:", "game.randomizer_pickup_type", RANDOMIZER_WEAPONS + [TAG_INJECTOR_CHOICE],
         "The only weapon a pickup may become."),
        ("pickup_custom", "CUSTOM TYPE:", "game.randomizer_pickup_custom", None,
         "The Tag Injector profile's weapons of this type\\nalone. Left and right choose another."),
    ]),
]
RANDOMIZER_ROWS = [row for *_, rows in RANDOMIZER_PAGES for row in rows]
# the pages' rows: where the first is, and how far apart (menu_functions.c's
# RANDOMIZER_PAGE_TOP and _PITCH, which move them up past those hidden)
RANDOMIZER_PAGE_TOP = 104
RANDOMIZER_PAGE_PITCH = 26
RANDOMIZER_PAGE_HELP = "OK keeps what this page shows. Cancel goes back\\nwithout it."


def _randomizer_value_row(base: str, key: str, index: int, labels: str = "labels",
                          left: str = "randomizer custom left", right: str = "randomizer custom right") -> list:
    """a custom type's row of the randomizer screen: its label, and the value
    menu_functions.c shows (the Tag Injector profile's custom types, which no
    spinner's choices could be: they are the profile's), where a spinner's
    is; left, right and A step through them ("randomizer custom left" and
    "right")"""
    return _widget(f"{base}/op_{key}", [("width", 512), ("height", 28), ("flags", "pass_unhandled_to_focused_child"),
                                        ("bitmap", "bitmaps/option_bkds"), ("color", "#FF2896FF")],
                   [f'<on event="left" run="{left}"/>',
                    f'<on event="stick_left" run="{left}"/>',
                    f'<on event="right" run="{right}"/>',
                    f'<on event="stick_right" run="{right}"/>',
                    f'<on event="a" run="{right}"/>',
                    '<on event="left_mouse" run="mouse emit accept event"/>',
                    f'<child widget="{base}/{key}_label"/>',
                    f'<child{attributes([("widget", f"{base}/{key}_value"), ("x", 259), ("y", 3)])}/>']) + \
        _widget(f"{base}/{key}_label",
                [("type", "text"), ("controller", 1), ("width", 300), ("height", 22),
                 ("string_list", f"{base}/{labels}"), ("string_index", index), ("font", "ui\\large_ui"),
                 ("color", "#FF2896FF"), ("text_x", 13), ("text_y", 4)], []) + \
        _widget(f"{base}/{key}_value",
                # (as tall as the label: the large font's line is drawn only
                # when its baseline is above the box's bottom, and 20 less
                # text_y's 4 is too short for it)
                [("type", "text"), ("controller", 1), ("width", 236), ("height", 22), ("font", "ui\\large_ui"),
                 ("color", "#FF2896FF"), ("align", "center"), ("text_y", 4), ("text_flags", "no_focus_test")], [])


def _randomizer_page(base: str, key: str, title: str, update: str, row_keys: list, row_lines: list,
                     labels: list, helps: list) -> list:
    """a page of the randomizer's: its title, its rows (those of row_lines,
    labelled from f"{key}_labels"), and OK ("randomizer page ok": what it shows
    written, then back to the randomizer's screen) and Cancel"""
    lines = _widget(f"{base}/{key}_screen",
                    [("width", 640), ("height", 480), ("flags", "pass_unhandled_to_focused_child"),
                     ("bitmap", "bitmaps/gradient")],
                    ['<on event="b" back="true"/>', '<on event="back" back="true"/>',
                     f'<child widget="{base}/header_randomizer"/>',
                     f'<child widget="{base}/{key}_title"/>',
                     f'<child widget="{base}/{key}_menu"/>'])
    lines += _widget(f"{base}/{key}_title",
                     [("type", "text"), ("controller", 1), ("left", 68), ("top", 74), ("width", 504), ("height", 22),
                      ("text", title), ("font", "ui\\large_ui"), ("color", "#FFFFFFFF")], [])
    lines += _widget(f"{base}/{key}_help",
                     [("type", "text"), ("controller", 1), ("left", 68), ("top", 388), ("width", 482), ("height", 24),
                      ("string_list", f"{base}/{key}_help_strings"), ("font", "ui\\small_ui"),
                      ("color", "#FFFFFFFF")], [])
    children = ['<data input="port settings help"/>', f'<data input="{update}"/>']
    for index, row in enumerate(row_keys):
        # (each where it is with every row shown; the screen moves them up)
        y = RANDOMIZER_PAGE_TOP + index * RANDOMIZER_PAGE_PITCH
        children.append(f'<child{attributes([("widget", f"{base}/op_{row}"), ("x", 54), ("y", y)])}/>')
    children.append(f'<child{attributes([("widget", f"{base}/button_{key}_bar"), ("y", 414)])}/>')
    lines += _widget(f"{base}/{key}_menu",
                     [("type", "column_list"), ("width", 640), ("height", 480),
                      ("flags", "pass_unhandled_to_focused_child up_down_tabs_children"),
                      ("description", f"{base}/{key}_help")], children)
    lines += _widget(f"{base}/button_{key}_bar",
                     [("type", "column_list"), ("width", 640), ("height", 28),
                      ("flags", "pass_unhandled_to_focused_child left_right_tabs_items")],
                     [f'<child{attributes([("widget", f"{base}/{key}_button_ok"), ("x", 380), ("y", 1)])}/>',
                      '<child widget="common_button_cancel" x="510" y="1"/>'])
    lines += row_lines
    lines += _button(f"{base}/{key}_button_ok", 1, ['<on event="a" run="randomizer page ok"/>',
                                                    '<on event="start" run="randomizer page ok"/>'])
    lines += _strings(f"{base}/{key}_labels", labels)
    lines += _strings(f"{base}/{key}_help_strings", [RANDOMIZER_PAGE_HELP] + helps)
    return lines


def _randomizer_rows_page(base: str, key: str, title: str, rows: list) -> list:
    """a page of RANDOMIZER_PAGES: its rows, shown as what they depend on is
    chosen ("randomizer screen update", which every such page shares)"""
    labels = f"{key}_labels"
    row_lines = []
    for index, (row, _, setting, choices, _) in enumerate(rows):
        if choices is None:
            row_lines += _randomizer_value_row(base, row, index, labels)
        else:
            row_lines += _randomizer_spinner(base, row, index, setting, choices, labels)
    return _randomizer_page(base, key, title, "randomizer screen update", [row[0] for row in rows], row_lines,
                            [label for _, label, *_ in rows], [help_text for *_, help_text in rows])


def _randomizer_hub_row(base: str, key: str, index: int) -> list:
    """a row of the randomizer's screen: its page's name, opened by A, and what
    menu_functions.c's "randomizer hub update" says of it"""
    screen = f'open="{base}/{key}_screen"'
    return _widget(f"{base}/op_hub_{key}", [("width", 512), ("height", 28), ("flags", "pass_unhandled_to_focused_child"),
                                            ("bitmap", "bitmaps/option_bkds"), ("color", "#FF2896FF")],
                   [f'<on event="a" {screen}/>',
                    f'<on event="start" {screen}/>',
                    '<on event="left_mouse" run="mouse emit accept event"/>',
                    f'<child widget="{base}/hub_{key}_label"/>',
                    f'<child{attributes([("widget", f"{base}/hub_{key}_value"), ("x", 259), ("y", 3)])}/>']) + \
        _widget(f"{base}/hub_{key}_label",
                [("type", "text"), ("controller", 1), ("width", 300), ("height", 22),
                 ("string_list", f"{base}/labels"), ("string_index", index), ("font", "ui\\large_ui"),
                 ("color", "#FF2896FF"), ("text_x", 13), ("text_y", 4)], []) + \
        _widget(f"{base}/hub_{key}_value",
                [("type", "text"), ("controller", 1), ("width", 236), ("height", 22), ("font", "ui\\large_ui"),
                 ("color", "#FF2896FF"), ("align", "center"), ("text_y", 4), ("text_flags", "no_focus_test")], [])


# the randomizer's screen's rows: each page's, and PLAYER LOADOUT's, a page of
# its own (_randomizer_loadout_screen)
RANDOMIZER_HUB_ROWS = [(key, title, help_text) for key, title, help_text, _ in RANDOMIZER_PAGES] + [
    ("loadout", "PLAYER LOADOUT", "The weapons you start each level with."),
    ("vehicles", "VEHICLES", "Warthogs and Scorpions replaced by the Tag\\nInjector profile's vehicles.")]
RANDOMIZER_HUB_TOP = 100
RANDOMIZER_HUB_PITCH = 32


def _randomizer_screen() -> list:
    """the screen difficulty opens when the randomizer is on: a row for each
    of its pages, saying what each is set to, and the buttons: Save (a setup,
    every page's, under a name), Load (the profiles' screen), OK, which starts
    the level"""
    base = "main_menu/difficulty_select/randomizer"
    lines = _widget(f"{base}/randomizer_screen",
                    [("width", 640), ("height", 480), ("flags", "pass_unhandled_to_focused_child"),
                     ("bitmap", "bitmaps/gradient")],
                    ['<on event="b" back="true"/>', '<on event="back" back="true"/>',
                     f'<child widget="{base}/header_randomizer"/>',
                     f'<child widget="{base}/options_menu"/>'])
    lines += _widget(f"{base}/header_randomizer",
                     [("controller", 1), ("left", 35), ("top", 11), ("width", 605), ("height", 59),
                      ("bitmap", f"{base}/header_randomizer")], [])
    lines += _widget(f"{base}/help",
                     [("type", "text"), ("controller", 1), ("left", 68), ("top", 384), ("width", 482), ("height", 28),
                      ("string_list", f"{base}/help_strings"), ("font", "ui\\small_ui"), ("color", "#FFFFFFFF")], [])
    children = ['<data input="port settings help"/>', '<data input="randomizer hub update"/>']
    extra = []
    for index, (key, _, _) in enumerate(RANDOMIZER_HUB_ROWS):
        y = RANDOMIZER_HUB_TOP + index * RANDOMIZER_HUB_PITCH
        children.append(f'<child{attributes([("widget", f"{base}/op_hub_{key}"), ("x", 54), ("y", y)])}/>')
        extra += _randomizer_hub_row(base, key, index)
    children.append(f'<child{attributes([("widget", f"{base}/button_bar"), ("y", 414)])}/>')
    lines += _widget(f"{base}/options_menu",
                     [("type", "column_list"), ("width", 640), ("height", 480),
                      ("flags", "pass_unhandled_to_focused_child up_down_tabs_children"),
                      ("description", f"{base}/help")], children)
    lines += _widget(f"{base}/button_bar",
                     [("type", "column_list"), ("width", 640), ("height", 28),
                      ("flags", "pass_unhandled_to_focused_child left_right_tabs_items")],
                     [f'<child{attributes([("widget", f"{base}/button_save"), ("y", 1)])}/>',
                      f'<child{attributes([("widget", f"{base}/button_load"), ("x", 130), ("y", 1)])}/>',
                      f'<child{attributes([("widget", f"{base}/button_ok"), ("x", 380), ("y", 1)])}/>',
                      '<child widget="common_button_cancel" x="510" y="1"/>'])
    lines += extra
    lines += _widget(f"{base}/button_save",
                     [("type", "text"), ("width", 128), ("height", 24), ("bitmap", "bitmaps/text_button_background"),
                      ("text", "SAVE"), ("font", "ui\\small_ui"), ("color", "#FFFFFFFF"), ("align", "center"),
                      ("text_y", 2)],
                     ['<on event="a" run="randomizer profile save"/>',
                      '<on event="start" run="randomizer profile save"/>',
                      '<on event="left_mouse" run="mouse emit accept event"/>'])
    lines += _widget(f"{base}/button_load",
                     [("type", "text"), ("width", 128), ("height", 24), ("bitmap", "bitmaps/text_button_background"),
                      ("text", "LOAD"), ("font", "ui\\small_ui"), ("color", "#FFFFFFFF"), ("align", "center"),
                      ("text_y", 2)],
                     [f'<on event="a" open="{base}/profiles_screen"/>',
                      f'<on event="start" open="{base}/profiles_screen"/>',
                      '<on event="left_mouse" run="mouse emit accept event"/>'])
    lines += _button(f"{base}/button_ok", 1, ['<on event="a" run="randomizer start"/>',
                                              '<on event="start" run="randomizer start"/>'])
    lines += _strings(f"{base}/labels", [title for _, title, _ in RANDOMIZER_HUB_ROWS])
    lines += _strings(f"{base}/help_strings",
                      ["Save keeps every page's setup under a name.\\nLoad chooses one saved before."] +
                      [help_text for *_, help_text in RANDOMIZER_HUB_ROWS])
    for key, title, _, rows in RANDOMIZER_PAGES:
        lines += _randomizer_rows_page(base, key, title, rows)
    lines += _randomizer_profiles_screen(base)
    lines += _randomizer_tag_profiles_screen(base)
    lines += _randomizer_loadout_screen(base)
    lines += _randomizer_vehicles_screen(base)
    return lines


# the skulls, in port/linux/game/skulls.c's order (halo_skulls.h's enum
# skull): each one's key in game.skulls_active and its name on the screen.
# Their helps are skulls.c's, which the screen shows
SKULLS = [
    ("anger", "ANGER"), ("armistice", "ARMISTICE"), ("assassins", "ASSASSINS"), ("bandanna", "BANDANNA"),
    ("black_eye", "BLACK EYE"), ("blind", "BLIND"), ("boom", "BOOM"), ("catch", "CATCH"),
    ("confetti_party", "CONFETTI PARTY"), ("efficient", "EFFICIENT"), ("envy", "ENVY"), ("eye_patch", "EYE PATCH"),
    ("famine", "FAMINE"), ("floor_is_lava", "FLOOR IS LAVA"), ("fog", "FOG"), ("foreign", "FOREIGN"),
    ("ghost", "GHOST"), ("give_and_take", "GIVE & TAKE"), ("grunt_birthday_party", "GRUNT BIRTHDAY"),
    ("grunt_funeral", "GRUNT FUNERAL"), ("iron", "IRON"), ("johnny_ammo", "JOHNNY AMMO"), ("leadhead", "LEADHEAD"),
    ("m_rating", "M RATING"), ("malfunction", "MALFUNCTION"), ("mythic", "MYTHIC"),
    ("need_glasses", "NEED GLASSES?"), ("outbreak", "OUTBREAK"), ("pinata", "PINATA"), ("protected", "PROTECTED"),
    ("recession", "RECESSION"), ("rip_and_tear", "RIP & TEAR"), ("scarab", "SCARAB"), ("sputnik", "SPUTNIK"),
    ("streaking", "STREAKING"), ("swarm", "SWARM"), ("thats_just_wrong", "JUST... WRONG"),
    ("thunderstorm", "THUNDERSTORM"), ("tough_luck", "TOUGH LUCK"), ("woe_is_me", "WOE IS ME"),
]
SKULL_COLUMNS = 4
# a skull's place in the grid: its bar (port/assets/skulls/option, as
# option_bkds_sm is, four to a row across the whole screen, end to end)
# and the rows' pitch
SKULL_LEFT = 0
SKULL_WIDTH = 160
SKULL_PITCH_X = 160
SKULL_PITCH_Y = 29
SKULL_TOP = 74
# the grid's moves, which menu_functions.c's "skulls up" (and so on) make:
# the screen's list steps none itself
SKULL_MOVES = [('up', 'skulls up'), ('stick_up', 'skulls up'), ('down', 'skulls down'),
               ('stick_down', 'skulls down'), ('left', 'skulls left'), ('stick_left', 'skulls left'),
               ('right', 'skulls right'), ('stick_right', 'skulls right')]


def _skulls_screen() -> list:
    """the screen difficulty opens (after the randomizer's) when the skulls
    are on: the skulls in two columns, A one to turn it on or off
    (menu_functions.c's "skull toggle", which "skulls screen update" ticks,
    with the chosen one's help), and the buttons: Toggle All, Random (the
    screen of how many to turn on at random), OK, which starts the level, and
    Cancel. One list of them all, the skulls row by row and
    then the buttons, which menu_functions.c moves the focus through as a
    grid: a list of a row each would keep each row's item lit"""
    base = "main_menu/difficulty_select/skulls"
    moves = [f'<on event="{event}" run="{function}"/>' for event, function in SKULL_MOVES]
    lines = _widget(f"{base}/skulls_screen",
                    [("width", 640), ("height", 480), ("flags", "pass_unhandled_to_focused_child"),
                     ("bitmap", "bitmaps/gradient")],
                    ['<on event="b" back="true"/>', '<on event="back" back="true"/>',
                     f'<child widget="{base}/header_skulls"/>',
                     f'<child widget="{base}/options_menu"/>'])
    lines += _widget(f"{base}/header_skulls",
                     [("controller", 1), ("left", 35), ("top", 11), ("width", 605), ("height", 59),
                      ("bitmap", f"{base}/header_skulls")], [])
    lines += _widget(f"{base}/help",
                     [("type", "text"), ("controller", 1), ("left", 68), ("top", 372), ("width", 504), ("height", 36),
                      ("font", "ui\\small_ui"), ("color", "#FFFFFFFF")], [])
    children = ['<data input="skulls screen update"/>']
    extra = []
    # (no text of their own: menu_functions.c sets each its name, ticked or
    # not, which a string list's text would overwrite)
    for index, (key, _) in enumerate(SKULLS):
        row, column = divmod(index, SKULL_COLUMNS)
        children.append(f'<child{attributes([("widget", f"{base}/skull_{key}"), ("x", SKULL_LEFT + column * SKULL_PITCH_X), ("y", SKULL_TOP + row * SKULL_PITCH_Y)])}/>')
        extra += _widget(f"{base}/skull_{key}",
                         [("type", "text"), ("width", SKULL_WIDTH), ("height", 28), ("bitmap", "skulls/option"),
                          ("font", "ui\\small_ui"), ("color", "#FF2896FF"), ("text_x", 6), ("text_y", 7)],
                         ['<on event="a" run="skull toggle"/>', '<on event="start" run="skull toggle"/>',
                          '<on event="left_mouse" run="mouse emit accept event"/>', *moves])
    for name, x in (("button_toggle_all", 0), ("button_random", 130), ("button_ok", 380), ("button_cancel", 510)):
        children.append(f'<child{attributes([("widget", f"{base}/{name}"), ("x", x), ("y", 415)])}/>')
    lines += _widget(f"{base}/options_menu",
                     [("type", "column_list"), ("width", 640), ("height", 480),
                      ("flags", "pass_unhandled_to_focused_child"), ("description", f"{base}/help")], children)
    lines += extra
    lines += _widget(f"{base}/button_toggle_all",
                     [("type", "text"), ("width", 128), ("height", 24), ("bitmap", "bitmaps/text_button_background"),
                      ("text", "TOGGLE ALL"), ("font", "ui\\small_ui"), ("color", "#FFFFFFFF"), ("align", "center"),
                      ("text_y", 2)],
                     ['<on event="a" run="skulls toggle all"/>',
                      '<on event="start" run="skulls toggle all"/>',
                      '<on event="left_mouse" run="mouse emit accept event"/>', *moves])
    lines += _text_button(f"{base}/button_random", "RANDOM", [f'<on event="a" open="{base}/random_screen"/>',
                                                              f'<on event="start" open="{base}/random_screen"/>',
                                                              *moves])
    lines += _button(f"{base}/button_ok", 1, ['<on event="a" run="skulls start"/>',
                                              '<on event="start" run="skulls start"/>', *moves])
    lines += _skulls_unlock_screen(base)
    lines += _skulls_random_screen(base)
    # (Cancel as shell.xml's common_button_cancel, with the grid's moves)
    lines += _widget(f"{base}/button_cancel",
                     [("type", "text"), ("width", 128), ("height", 24), ("bitmap", "bitmaps/text_button_background"),
                      ("string_list", "strings/common_button_captions"), ("string_index", 2),
                      ("font", "ui\\small_ui"), ("color", "#FFFFFFFF"), ("align", "center"), ("text_y", 2)],
                     ['<on event="a" run="mouse emit back event"/>',
                      '<on event="start" run="mouse emit back event"/>',
                      '<on event="left_mouse" run="mouse emit back event"/>', *moves])
    return lines


# the question the skulls screen asks before it opens the first time
# (menu_functions.c's "skulls unlock all", "skulls unlock play" and
# "skulls unlock pickup")
SKULLS_UNLOCK_TEXT = [
    "How should the skulls be unlocked?",
    "",
    "ALL UNLOCKED: every skull can be turned on right away.",
    "",
    "UNLOCK VIA GAMEPLAY: enemies carry the skulls. Pick one",
    "up to enable its effect, then finish the level to",
    "unlock it.",
    "",
    "UNLOCK ON PICKUP: enemies carry the skulls. Pick one up",
    "to unlock it.",
]
SKULLS_UNLOCK_CHOICES = [("unlock_all", "ALL UNLOCKED", "skulls unlock all"),
                         ("unlock_play", "UNLOCK VIA GAMEPLAY", "skulls unlock play"),
                         ("unlock_pickup", "UNLOCK ON PICKUP", "skulls unlock pickup")]
# ... and UNLOCK VIA GAMEPLAY's, after it ("skulls death lose", "skulls
# death keep"; B back to the first: "skulls death back")
SKULLS_DEATH_TEXT = [
    "Should dying lose the skulls you picked up?",
    "",
    "LOSE THEM ON DEATH: a skull you picked up is lost if",
    "you die or return to a checkpoint before you finish",
    "the level. It drops again in another level.",
    "",
    "KEEP THEM: a skull you picked up stays with you until",
    "you finish the level, however often you die.",
]
SKULLS_DEATH_CHOICES = [("death_lose", "LOSE THEM ON DEATH", "skulls death lose"),
                        ("death_keep", "KEEP THEM", "skulls death keep")]


def _skulls_question_screen(base: str, name: str, text: list, choices: list, back: str = None) -> list:
    """a question of how the skulls are had: its text and a row of each
    answer, which menu_functions.c runs (the last opening the skulls
    screen); B and Cancel back, or run the function back"""
    leave = [f'<on event="b" run="{back}"/>', f'<on event="back" run="{back}"/>'] if back else \
        ['<on event="b" back="true"/>', '<on event="back" back="true"/>']
    lines = _widget(f"{base}/{name}_screen",
                    [("width", 640), ("height", 480), ("flags", "pass_unhandled_to_focused_child"),
                     ("bitmap", "bitmaps/gradient")],
                    [*leave,
                     f'<child widget="{base}/header_skulls"/>',
                     f'<child widget="{base}/{name}_text"/>',
                     f'<child widget="{base}/{name}_menu"/>'])
    lines += _widget(f"{base}/{name}_text",
                     [("type", "text"), ("controller", 1), ("left", 40), ("top", 84), ("width", 560), ("height", 196),
                      ("text", "\\n".join(text)), ("font", "ui\\small_ui"), ("color", "#FFFFFFFF")], [])
    children = []
    for index, (row, _, _) in enumerate(choices):
        children.append(f'<child{attributes([("widget", f"{base}/{row}"), ("x", 64), ("y", 290 + index * 32)])}/>')
    children.append('<child widget="common_button_cancel" x="510" y="415"/>')
    lines += _widget(f"{base}/{name}_menu",
                     [("type", "column_list"), ("width", 640), ("height", 480),
                      ("flags", "pass_unhandled_to_focused_child up_down_tabs_children")], children)
    for row, label, function in choices:
        lines += _widget(f"{base}/{row}",
                         [("type", "text"), ("width", 512), ("height", 28), ("bitmap", "bitmaps/option_bkds"),
                          *([("text", label)] if label else []), ("font", "ui\\large_ui"), ("color", "#FF2896FF"),
                          ("text_x", 13), ("text_y", 4)],
                         [f'<on event="a" run="{function}"/>', f'<on event="start" run="{function}"/>',
                          '<on event="left_mouse" run="mouse emit accept event"/>'])
    return lines


# the skulls screen's RANDOM: the fewest and the most skulls it turns on
# (menu_functions.c's "skulls random roll": a number between them of the
# skulls had, at random, and the rest off)
SKULLS_RANDOM_ROWS = [("random_min", "FEWEST SKULLS:", "game.skulls_random_min"),
                      ("random_max", "MOST SKULLS:", "game.skulls_random_max")]


def _skulls_random_screen(base: str) -> list:
    """RANDOM's screen, over the skulls screen: what it does, a spinner each
    of the fewest and the most skulls, and the buttons: Roll, which turns the
    skulls on and goes back to the skulls screen, and Cancel"""
    lines = _widget(f"{base}/random_screen",
                    [("width", 640), ("height", 480), ("flags", "pass_unhandled_to_focused_child"),
                     ("bitmap", "bitmaps/gradient")],
                    ['<on event="b" back="true"/>', '<on event="back" back="true"/>',
                     f'<child widget="{base}/header_skulls"/>',
                     f'<child widget="{base}/random_text"/>',
                     f'<child widget="{base}/random_menu"/>'])
    lines += _widget(f"{base}/random_text",
                     [("type", "text"), ("controller", 1), ("left", 68), ("top", 84), ("width", 504), ("height", 80),
                      ("text", "How many skulls should RANDOM turn on?\\n\\nROLL turns on a number between these two, "
                               "each skull\\nat random among those you have, and the rest off."),
                      ("font", "ui\\small_ui"), ("color", "#FFFFFFFF")], [])
    choices = [(str(count), str(count)) for count in range(len(SKULLS) + 1)]
    children = []
    extra = []
    for index, (key, _, setting) in enumerate(SKULLS_RANDOM_ROWS):
        children.append(f'<child{attributes([("widget", f"{base}/op_{key}"), ("x", 64), ("y", 190 + index * 32)])}/>')
        # (the labels short of the spinners, which start at 256)
        extra += _randomizer_spinner(base, key, index, setting, choices, label_width=250)
    children.append(f'<child{attributes([("widget", f"{base}/random_button_bar"), ("y", 414)])}/>')
    lines += _widget(f"{base}/random_menu",
                     [("type", "column_list"), ("width", 640), ("height", 480),
                      ("flags", "pass_unhandled_to_focused_child up_down_tabs_children")], children)
    lines += _widget(f"{base}/random_button_bar",
                     [("type", "column_list"), ("width", 640), ("height", 28),
                      ("flags", "pass_unhandled_to_focused_child left_right_tabs_items")],
                     [f'<child{attributes([("widget", f"{base}/button_roll"), ("x", 380), ("y", 1)])}/>',
                      '<child widget="common_button_cancel" x="510" y="1"/>'])
    lines += extra
    lines += _text_button(f"{base}/button_roll", "ROLL", ['<on event="a" run="skulls random roll"/>',
                                                         '<on event="start" run="skulls random roll"/>'])
    lines += _strings(f"{base}/labels", [label for _, label, _ in SKULLS_RANDOM_ROWS])
    return lines


def _skulls_unlock_screen(base: str) -> list:
    """the questions of how the skulls are had: every one now, or those found
    playing, and then whether a death loses those picked up; menu_functions.c
    then opens the skulls screen"""
    return _skulls_question_screen(base, "unlock", SKULLS_UNLOCK_TEXT, SKULLS_UNLOCK_CHOICES) + \
        _skulls_question_screen(base, "death", SKULLS_DEATH_TEXT, SKULLS_DEATH_CHOICES, back="skulls death back")


def _randomizer_profiles_screen(base: str) -> list:
    """Load's screen: the setups saved, A one to use it (and back: the code
    goes back itself, which it does not while DELETE is on), and the buttons:
    DELETE (the code's words: DELETE, or DONE while it is on, A on a setup
    then marking it and A again deleting it, as X twice does), and Cancel"""
    lines = _widget(f"{base}/profiles_screen",
                    [("width", 640), ("height", 480), ("flags", "pass_unhandled_to_focused_child"),
                     ("bitmap", "bitmaps/gradient")],
                    ['<on event="b" back="true"/>', '<on event="back" back="true"/>',
                     f'<child widget="{base}/header_randomizer"/>',
                     f'<child widget="{base}/profiles_menu"/>'])
    lines += _widget(f"{base}/profiles_help",
                     [("type", "text"), ("controller", 1), ("left", 68), ("top", 384), ("width", 482), ("height", 28),
                      ("font", "ui\\small_ui"), ("color", "#FFFFFFFF")], [])
    children = ['<data input="randomizer profiles update"/>', '<on event="created" run="randomizer profiles init"/>']
    extra = []
    for index in range(8):
        children.append(f'<child{attributes([("widget", f"{base}/profile_{index}"), ("x", 54), ("y", 80 + index * 32)])}/>')
        extra += _widget(f"{base}/profile_{index}",
                         [("type", "text"), ("width", 512), ("height", 28), ("bitmap", "bitmaps/option_bkds"),
                          ("font", "ui\\large_ui"), ("color", "#FF2896FF"), ("text_x", 13), ("text_y", 4)],
                         ['<on event="a" run="randomizer profile load"/>',
                          '<on event="start" run="randomizer profile load"/>',
                          '<on event="x" run="randomizer profile delete"/>',
                          '<on event="left_mouse" run="mouse emit accept event"/>'])
    children.append(f'<child{attributes([("widget", f"{base}/profiles_button_bar"), ("y", 414)])}/>')
    lines += _widget(f"{base}/profiles_menu",
                     [("type", "column_list"), ("width", 640), ("height", 480),
                      ("flags", "pass_unhandled_to_focused_child up_down_tabs_children"),
                      ("description", f"{base}/profiles_help")], children)
    lines += _widget(f"{base}/profiles_button_bar",
                     [("type", "column_list"), ("width", 640), ("height", 28),
                      ("flags", "pass_unhandled_to_focused_child left_right_tabs_items")],
                     [f'<child widget="{base}/profiles_button_delete" y="1"/>',
                      '<child widget="common_button_cancel" x="510" y="1"/>'])
    lines += extra
    lines += _text_button(f"{base}/profiles_button_delete", None,
                          ['<on event="a" run="randomizer profiles delete mode"/>',
                           '<on event="start" run="randomizer profiles delete mode"/>'])
    return lines


# the screen before the randomizer's (menu_functions.c's difficulty_start),
# with the Tag Injector on and a profile: which profile's tags
# the randomizer plays, or none (game.randomizer_tag_profile). Its rows a
# list at a time ("randomizer tag profiles update" moves it on at its ends)
RANDOMIZER_TAG_PROFILE_ROWS = 9


def _randomizer_loadout_screen(base: str) -> list:
    """PLAYER LOADOUT's page: the weapons a player starts with. PRIMARY and
    SECONDARY show with SET alone, their choices (the campaign's, the Tag
    Injector profile's) menu_functions.c's"""
    labels = "loadout_labels"
    row_lines = _randomizer_spinner(base, "loadout", 0, "game.randomizer_loadout",
                                    [("DEFAULT", "default"), ("RANDOM", "random"), ("SET", "set")], labels)
    for index, key in enumerate(("primary", "secondary")):
        row_lines += _randomizer_value_row(base, f"loadout_{key}", index + 1, labels,
                                           "randomizer loadout left", "randomizer loadout right")
    return _randomizer_page(base, "loadout", "PLAYER LOADOUT", "randomizer loadout update",
                            ["loadout", "loadout_primary", "loadout_secondary"], row_lines,
                            ["WEAPONS:", "PRIMARY:", "SECONDARY:"],
                            ["Default: the level's. Random: two for each player,\\nthe pickups' pool's. Set: the two below.",
                             "The weapon you start with in hand. Left and\\nright choose another.",
                             "The weapon on your back. A weapon a co-op\\nlevel lacks is left out."])


def _randomizer_vehicles_screen(base: str) -> list:
    """VEHICLES's page: what each Warthog and Scorpion of a level becomes,
    KEEP, RANDOM or one of the Tag Injector profile's vehicles, the choices
    menu_functions.c's ("randomizer vehicle left" and "right")"""
    labels = "vehicles_labels"
    row_lines = []
    for index, key in enumerate(("warthog", "scorpion")):
        row_lines += _randomizer_value_row(base, f"vehicle_{key}", index, labels,
                                           "randomizer vehicle left", "randomizer vehicle right")
    return _randomizer_page(base, "vehicles", "VEHICLES", "randomizer vehicles update",
                            ["vehicle_warthog", "vehicle_scorpion"], row_lines,
                            ["WARTHOG:", "SCORPION:"],
                            ["What each Warthog becomes: Keep, Random (one of\\nthe profile's vehicles each) or one of them.",
                             "What each Scorpion becomes. A script's own\\nvehicles too, as its Pelican drops."])


def _randomizer_tag_profiles_screen(base: str) -> list:
    """the profiles of tags, NONE first: A one to play it, then the
    randomizer's screen ("randomizer tag profile choose"); B back to the
    difficulty"""
    lines = _widget(f"{base}/tag_profile_screen",
                    [("width", 640), ("height", 480), ("flags", "pass_unhandled_to_focused_child"),
                     ("bitmap", "bitmaps/gradient")],
                    ['<on event="b" back="true"/>', '<on event="back" back="true"/>',
                     f'<child widget="{base}/header_randomizer"/>',
                     f'<child widget="{base}/tag_profile_title"/>',
                     f'<child widget="{base}/tag_profile_menu"/>'])
    lines += _widget(f"{base}/tag_profile_title",
                     [("type", "text"), ("controller", 1), ("left", 68), ("top", 74), ("width", 504), ("height", 22),
                      ("text", "TAG INJECTOR PROFILE"), ("font", "ui\\large_ui"), ("color", "#FFFFFFFF")], [])
    lines += _widget(f"{base}/tag_profile_help",
                     [("type", "text"), ("controller", 1), ("left", 68), ("top", 388), ("width", 482), ("height", 24),
                      ("font", "ui\\small_ui"), ("color", "#FFFFFFFF")], [])
    children = ['<data input="randomizer tag profiles update"/>']
    extra = []
    for index in range(RANDOMIZER_TAG_PROFILE_ROWS):
        children.append(f'<child{attributes([("widget", f"{base}/tag_profile_{index}"), ("x", 54), ("y", 100 + index * 31)])}/>')
        extra += _widget(f"{base}/tag_profile_{index}",
                         [("type", "text"), ("width", 512), ("height", 28), ("bitmap", "bitmaps/option_bkds"),
                          ("font", "ui\\large_ui"), ("color", "#FF2896FF"), ("text_x", 13), ("text_y", 4)],
                         ['<on event="a" run="randomizer tag profile choose"/>',
                          '<on event="start" run="randomizer tag profile choose"/>',
                          '<on event="left_mouse" run="mouse emit accept event"/>'])
    children.append(f'<child{attributes([("widget", f"{base}/tag_profile_button_bar"), ("y", 414)])}/>')
    lines += _widget(f"{base}/tag_profile_menu",
                     [("type", "column_list"), ("width", 640), ("height", 480),
                      ("flags", "pass_unhandled_to_focused_child up_down_tabs_children"),
                      ("description", f"{base}/tag_profile_help")], children)
    lines += _widget(f"{base}/tag_profile_button_bar",
                     [("type", "column_list"), ("width", 640), ("height", 28),
                      ("flags", "pass_unhandled_to_focused_child left_right_tabs_items")],
                     ['<child widget="common_button_cancel" x="510" y="1"/>'])
    lines += extra
    return lines


# the Tag Injector (port/linux/game/tag_injector.c, docs/tag_injector.md):
# Forge's TAG INJECTOR, a screen laid out as the mods' is (_mods), its rows
# a list at a time. The first: TAG INJECTION (on or off), TAG PROFILES and
# MAPS. TAG PROFILES lists the profiles, each with its size; A on one lists
# its tags (where each came from, and its size), left and right turning one
# on or off, A opening its settings (on, faction, type or class, custom type,
# taking it out). MAPS: the profile tags are added to, then CUSTOM
# SINGLEPLAYER and CUSTOM MULTIPLAYER, each its folders of custom_maps (and
# its loose maps), a folder its maps; a map's kinds of tags; a kind's tags,
# each added to the profile or taken out by A. B (and BACK) goes back up a
# list; the button bar has nothing in the first list, NEW PROFILE (a name
# asked for) in TAG PROFILES, DUPLICATE (a name asked for the copy), DELETE
# (twice), PUBLISH (its list) and FIRING RANGE (at the top right) in a
# profile's lists, and NEW PROFILE and VIEW
# <name> PROFILE (the profile MAPS adds to shown; B goes back) in MAPS' lists
# (menu_functions.c's "port tags" functions)
TAG_INJECTOR = f"{PE}/gameplay/tag_injector"
TAG_INJECTOR_ROWS = MOD_ROWS
# the details beside the Tag Injector's, Mods' and Social's lists: their left
# and width (clear of the list's scroll bar)
DETAILS_LEFT, DETAILS_WIDTH = 422, 194
# the preview of a tag's model under its details (port/linux/game/tag_preview.c,
# whose picture is of its shape), and under it, at the frame's foot, what the
# tag needs to work: left, top, width and height
TAG_PREVIEW_BOUNDS = (DETAILS_LEFT, 256, DETAILS_WIDTH, 80)
TAG_NEEDS_BOUNDS = (DETAILS_LEFT, 338, DETAILS_WIDTH, 64)
# the screens of a category that are no settings screen (_setting_screen),
# made by a function of their own
CUSTOM_SCREENS = {"gameplay/tag_injector": {"screen": "tag_injector_screen"},
                  "network_setup/steam_workshop": {"screen": "steam_workshop_screen"}}


def _tag_injector_screen() -> list:
    """Forge's TAG INJECTOR: on the left two thirds the rows of the list
    shown, a row each with its name and state (ON, a profile's size, a tag's,
    a setting's value, a folder's maps, a kind's tags, ADDED); on the right
    third, in the lobby's frame, the row chosen's details, the word of the
    last thing done above them"""
    base = TAG_INJECTOR
    back = ['<on event="b" run="port tags back"/>', '<on event="back" run="port tags back"/>']
    lines = _widget(f"{base}/tag_injector_screen", [("width", 640), ("height", 480),
                                                   ("flags", "pass_unhandled_to_focused_child pause_game"),
                                                   ("bitmap", "bitmaps/gradient")],
                    [*back, '<child widget="main_menu/new_select/sel_list_desc_bkd"/>',
                     f'<child widget="{base}/tags_list"/>', f'<child widget="{base}/header_gameplay"/>'])
    lines += _widget(f"{base}/header_gameplay", [("controller", 1), ("left", 35), ("top", 11), ("width", 605),
                                                ("height", 59), ("bitmap", _GAMEPLAY_HEADER[1])], [])
    rows = [f'<child widget="{base}/op_tag_{index + 1}" x="20" y="{73 + 30 * index}"/>'
            for index in range(TAG_INJECTOR_ROWS)]
    lines += _widget(f"{base}/tags_list", [("type", "column_list"), ("width", 640), ("height", 480),
                                           ("flags", "pass_unhandled_to_focused_child up_down_tabs_children"),
                                           ("description", f"{base}/tag_details")],
                     ['<data input="port tags update"/>', '<on event="created" run="port tags init"/>',
                      '<on event="deleted" run="port tags close"/>', *rows,
                      f'<child widget="{base}/button_bar" y="414"/>'])
    for index in range(TAG_INJECTOR_ROWS):
        lines += _widget(f"{base}/op_tag_{index + 1}",
                         [("width", 390), ("height", 28), ("flags", "pass_unhandled_to_focused_child"),
                          ("bitmap", "bitmaps/sel_list_item_bkd_top" if index == 0 else "bitmaps/sel_list_item_bkd"),
                          ("color", "#FF2896FF")],
                         ['<on event="a" run="port tags choose"/>', '<on event="start" run="port tags choose"/>',
                          '<on event="left" run="port tags left"/>', '<on event="right" run="port tags right"/>',
                          '<on event="left_mouse" run="mouse emit accept event"/>',
                          f'<child widget="{base}/tag_name" x="12"/>',
                          f'<child widget="{base}/tag_state" x="250"/>'])
    lines += _widget(f"{base}/tag_name",
                     [("type", "text"), ("controller", 1), ("width", 238), ("height", 22), ("font", "ui\\large_ui"),
                      ("color", "#FF2896FF"), ("text_y", 4)], [])
    lines += _widget(f"{base}/tag_state",
                     [("type", "text"), ("controller", 1), ("width", 134), ("height", 22), ("font", "ui\\small_ui"),
                      ("color", "#FF2896FF"), ("align", "center"), ("text_y", 6), ("text_flags", "no_focus_test")],
                     [])
    # (in the lobby's frame, sel_list_desc_bkd's: the row chosen's name, the
    # rest, and under it a map's or a profile's tag's model, turning (blank,
    # its picture the code's), and what the tag needs to work)
    lines += _widget(f"{base}/tag_details", [("width", 640), ("height", 480)],
                     [f'<child widget="{base}/tag_details_name"/>', f'<child widget="{base}/tag_details_text"/>',
                      f'<child widget="{base}/tag_preview"/>', f'<child widget="{base}/tag_needs"/>'])
    lines += _widget(f"{base}/tag_details_name",
                     [("type", "text"), ("controller", 1), ("left", DETAILS_LEFT), ("top", 84), ("width", DETAILS_WIDTH),
                      ("height", 44),
                      ("font", "ui\\large_ui"), ("color", "#FFFFFFFF")], [])
    lines += _widget(f"{base}/tag_details_text",
                     [("type", "text"), ("controller", 1), ("left", DETAILS_LEFT), ("top", 130), ("width", DETAILS_WIDTH),
                      ("height", 272), ("font", "ui\\small_ui"), ("color", "#FF2896FF")], [])
    left, top, width, height = TAG_PREVIEW_BOUNDS
    lines += _widget(f"{base}/tag_preview", [("controller", 1), ("left", left), ("top", top), ("width", width),
                                            ("height", height), ("bitmap", "blank")], [])
    left, top, width, height = TAG_NEEDS_BOUNDS
    lines += _widget(f"{base}/tag_needs",
                     [("type", "text"), ("controller", 1), ("left", left), ("top", top), ("width", width),
                      ("height", height), ("font", "ui\\small_ui"), ("color", "#FFFFFFFF")], [])
    lines += _widget(f"{base}/button_bar",
                     [("type", "column_list"), ("width", 640), ("height", 28),
                      ("flags", "pass_unhandled_to_focused_child left_right_tabs_items")],
                     [f'<child widget="{base}/button_new" x="20" y="1"/>',
                      f'<child widget="{base}/button_profile" x="154" y="1"/>',
                      f'<child widget="{base}/button_delete" x="154" y="1"/>',
                      f'<child widget="{base}/button_publish" x="288" y="1"/>',
                      f'<child widget="{base}/button_back" x="510" y="1"/>',
                      # (FIRING RANGE at the top right, beside the title,
                      # though the bar's: the focus goes to it with the others)
                      f'<child widget="{base}/button_range" x="452" y="-374"/>'])
    # (their words, and whether they are there, the code's: NEW PROFILE,
    # DUPLICATE or MAKE A COPY; a multiplayer or campaign profile's DELETE
    # PROFILE or MAPS' VIEW <name> PROFILE; a tag profile's DELETE, PUBLISH
    # (UPDATE, BOOST) and FIRING RANGE)
    lines += _text_button(f"{base}/button_new", None, ['<on event="a" run="port tags new profile"/>',
                                                       '<on event="start" run="port tags new profile"/>'])
    lines += _text_button(f"{base}/button_profile", None,
                          ['<on event="a" run="port tags profile button"/>',
                           '<on event="start" run="port tags profile button"/>'], width=250)
    lines += _text_button(f"{base}/button_delete", None,
                          ['<on event="a" run="port tags profile button"/>',
                           '<on event="start" run="port tags profile button"/>'])
    lines += _text_button(f"{base}/button_publish", None,
                          ['<on event="a" run="port tags publish button"/>',
                           '<on event="start" run="port tags publish button"/>'])
    lines += _text_button(f"{base}/button_range", None,
                          ['<on event="a" run="port tags firing range"/>',
                           '<on event="start" run="port tags firing range"/>'], width=150)
    lines += _text_button(f"{base}/button_back", "BACK", ['<on event="a" run="port tags back"/>',
                                                         '<on event="start" run="port tags back"/>'])
    return lines


def layout_overlay_places(controller: str, size: str) -> tuple:
    """where an overlay's picture of the controller is (left, top, width,
    height), its picture (the controller and the labels' lines: the same
    for every layout) and each label's line's middle: {button: (x, y)},
    all in the menu's units"""
    spec, overlay = CONTROLLERS[controller], LAYOUT_OVERLAYS[size]
    left, top, width, height = overlay["area"]
    picture_width = overlay["width"]
    picture_height = picture_width / spec["aspect"]
    x0 = left + (width - picture_width) / 2 + overlay.get("shift", 0)
    y0 = top + (height - picture_height) / 2
    anchors = {button: (x0 + x * picture_width, y0 + y * picture_height) for button, (x, y) in spec["buttons"].items()}
    # (the controller alone: no labels, so no lines)
    if not overlay.get("labels", True):
        return (x0 - 8, top, picture_width + 16, height), anchors, {}
    line = overlay["line"]
    # (those above it, just above it: Back's ending left of its middle,
    # Start's from right of it)
    middle = x0 + picture_width / 2
    tops = spec.get("top", ())
    middles = {button: (middle - 4 if index == 0 else middle + 4, max(top + line / 2, y0 - line))
               for index, button in enumerate(tops)}
    for side, labels in LAYOUT_LABELS.items():
        labels = {button: count for button, count in labels.items() if button not in tops}
        order = sorted(labels, key=lambda button: anchors[button][1])
        # (each as near its button's height as the ones above leave it,
        # then those that would go past the bottom moved up)
        ys = []
        for index, button in enumerate(order):
            least = top + line / 2 if not index else ys[-1] + labels[order[index - 1]] * line + 2
            ys.append(max(anchors[button][1], least))
        for index in reversed(range(len(order))):
            most = top + height - (labels[order[index]] - 0.5) * line if index == len(order) - 1 else \
                ys[index + 1] - labels[order[index]] * line - 2
            ys[index] = min(ys[index], most)
        edge = x0 - 6 if side == "left" else x0 + picture_width + 6
        middles.update({button: (edge, y) for button, y in zip(order, ys)})
    return (x0 - 8, top, picture_width + 16, height), anchors, middles


def layout_overlay_svg(controller: str, size: str) -> str:
    """an overlay's picture: the controller (port_svg/controllers' copy),
    tinted, and from each label's place a line to its button"""
    (left, top, width, height), anchors, middles = layout_overlay_places(controller, size)
    overlay = LAYOUT_OVERLAYS[size]
    picture_width = overlay["width"]
    picture_height = picture_width / CONTROLLERS[controller]["aspect"]
    dark, light = LAYOUT_TINT
    matrix = " ".join(" ".join(f"{(high - low) * weight:.4f}" for weight in (0.2126, 0.7152, 0.0722)) + f" 0 {low:.4f}"
                      for low, high in zip(dark, light)) + " 0 0 0 1 0"
    lines = [f'<svg xmlns="http://www.w3.org/2000/svg" xmlns:xlink="http://www.w3.org/1999/xlink" '
             f'width="{width:g}" height="{height:g}" viewBox="{left:g} {top:g} {width:g} {height:g}">',
             '  <defs><filter id="tint" color-interpolation-filters="sRGB">'
             f'<feColorMatrix type="matrix" values="{matrix}"/></filter></defs>',
             f'  <image xlink:href="{controller}.svg" href="{controller}.svg" x="{left + 8:.2f}" '
             f'y="{top + (height - picture_height) / 2:.2f}" width="{picture_width:g}" height="{picture_height:.2f}" '
             'preserveAspectRatio="none" filter="url(#tint)"/>']
    for button, (x, y) in sorted(middles.items()):
        ax, ay = anchors[button]
        # (from below a label above the controller)
        if button in CONTROLLERS[controller].get("top", ()):
            y += overlay["line"] / 2
        lines.append(f'  <line x1="{x:.2f}" y1="{y:.2f}" x2="{ax:.2f}" y2="{ay:.2f}" stroke="{LAYOUT_LINE_COLOR}" '
                     'stroke-width="0.75" stroke-linecap="round"/>')
        lines.append(f'  <circle cx="{ax:.2f}" cy="{ay:.2f}" r="1.75" fill="#FFFFFF" stroke="{LAYOUT_LINE_COLOR}" '
                     'stroke-width="0.75"/>')
    lines.append("</svg>")
    return "\n".join(lines) + "\n"


def browser_hint_pictures() -> list:
    """the server browser's shoulder pictures (BROWSER_HINT_PICTURES):
    Kenney's, as large as a hint's: (name, frames), as layout_overlay_pictures"""
    sources = {"hints/switch_l": "switch/kenney/switch_button_l", "hints/switch_r": "switch/kenney/switch_button_r",
               "hints/ps5_l1": "ps5/kenney/playstation_trigger_l1", "hints/ps5_r1": "ps5/kenney/playstation_trigger_r1",
               "hints/switch_dpad": "switch/kenney/switch_dpad_all", "hints/ps5_dpad": "ps5/kenney/playstation_dpad_all",
               # (START: the Switch's +, the PS5's OPTIONS, which the menus'
               # text has no picture of: Host Server's hints, _host_hints)
               "hints/switch_plus": "switch/kenney/switch_button_plus",
               "hints/ps5_options": "ps5/kenney/playstation5_button_options"}
    pictures = []
    for name, source in sources.items():
        text = (Path(__file__).resolve().parents[1] / "port/assets/buttons/platforms" / f"{source}.svg").read_text()
        text = text.replace('<svg width="64" height="64"', '<svg width="14" height="14" viewBox="0 0 64 64"', 1)
        pictures.append((name, [(text, 14, 14)]))
    return pictures


def layout_overlay_pictures() -> list:
    """the overlays' bitmaps (tools/ce_menus.py draws them): (name, frames)"""
    pictures = []
    for controller in CONTROLLERS:
        for size in LAYOUT_OVERLAYS:
            (_, _, width, height), _, _ = layout_overlay_places(controller, size)
            pictures.append((f"controllers/{controller}_{size}",
                             [(layout_overlay_svg(controller, size), round(width), round(height))]))
    return pictures


def _layout_overlays() -> list:
    """the overlays, a picture of each platform's controller and its labels,
    which menu_functions.c's gamepad_layout_overlay fills in: BUTTON
    LAYOUT's, and the profile settings' controller alone (Edit Profile
    Settings' picture's children: WIDGET_PATCHES)"""
    lines = []
    for controller, spec in CONTROLLERS.items():
        for size, overlay in LAYOUT_OVERLAYS.items():
            name = f"{LAYOUT}/{controller}/{size}"
            (left, top, width, height), _, middles = layout_overlay_places(controller, size)
            labels = {button: count for side in LAYOUT_LABELS.values() for button, count in side.items()}
            # (the controller alone needs nothing filled in)
            children = ['<data input="port gamepad layout overlay"/>'] if middles else []
            for button, (x, y) in sorted(middles.items()):
                right = x < left + width / 2
                label_width = overlay["label_width"]["left" if right else "right"]
                label_x = x - 2 - label_width if right else x + 2
                label_y = y - overlay["line"] / 2 - overlay["text_y"]
                children.append(f'<child{attributes([("widget", f"{name}/label_{button}"), ("x", round(label_x)), ("y", round(label_y))])}/>')
                lines += _widget(f"{name}/label_{button}",
                                 [("type", "text"), ("width", label_width),
                                  # (a label of two lines a line taller: the
                                  # font's lines are further apart than the
                                  # labels' places, and the second was cut)
                                  ("height", (2 * labels[button] - 1) * overlay["line"] + 2 * overlay["text_y"]),
                                  ("font", overlay["font"]), ("color", "#FF2896FF"),
                                  ("align", "right" if right else "left"), ("text_y", overlay["text_y"]),
                                  ("text_flags", "no_focus_test")], [])
            lines += _widget(name, [("left", round(left)), ("top", round(top)), ("width", round(width)),
                                    ("height", round(height)), ("bitmap", f"controllers/{controller}_{size}"),
                                    ("platform", spec["platform"])], children)
    lines += _strings(f"{LAYOUT}/words", LAYOUT_WORDS)
    return lines


# Arena Evolved's own settings (tools/port_settings_ae.py): ARENA EVOLVED on the profile menu opens a list of
# groups, each a page of rows or a list of pages
from port_settings_ae import AE_GROUPS, MENUS_SELECT, main_menu_files  # noqa: E402

_ae_header = ("header_hud", None)
_ae_spinner = (300, 187)


def _ae_page(title: str, rows: list, extra: dict = None) -> dict:
    """a page of the section: its rows are (label, key, values, help[, platform[, name]]); a row with values None is
    read-only, shown by the function its name picks (menu_functions.c's master_servers_show, discord_account_show); extra: the page's own spec
    entries (spacing, help_top, actions, status). A row's help may be a list, one for each value: the help text
    box reads them by '@first' (menu_functions.c settings_help)"""
    return {"screen": "ae_settings_page_screen", "header": _ae_header, "header_text": title, "spacing": 30,
            "spinner": _ae_spinner, "at_helps": True,
            "rows": [(label, key, values, help_text, platform[0] if platform else None, *named)
                     for label, key, values, help_text, *platform_and_name in rows
                     for platform, named in [(platform_and_name[:1], platform_and_name[1:2])]], **(extra or {})}


def _ae_screens() -> dict:
    screens = {"ae_settings": {
        "screen": "ae_settings_screen", "header": _ae_header, "header_text": "ARENA EVOLVED", "spacing": 30, "rows": [],
        # (MENUS: the section's first row, the way back to Arena Evolved's menus; its categories below it)
        "actions": [("MENUS", "ae menus open", "menus", "Choose the menus: Arena Evolved's, the PC\nversion's or the Xbox's. The game\nstarts again for Arena Evolved's.", [])],
        "categories_after_fields": True,
        "categories": [(title, f"ae_settings/{folder}", help_text) for folder, title, help_text, _ in AE_GROUPS]}}
    for folder, title, help_text, pages in AE_GROUPS:
        if len(pages) == 1:
            screens[f"ae_settings/{folder}"] = _ae_page(title, pages[0][3])
            continue
        screens[f"ae_settings/{folder}"] = {
            "screen": "ae_settings_group_screen", "header": _ae_header, "header_text": title, "spacing": 30, "rows": [],
            "categories": [(page_title, f"ae_settings/{folder}/{page}", page_help)
                           for page, page_title, page_help, *_ in pages]}
        for page, page_title, _, rows, *extra in pages:
            screens[f"ae_settings/{folder}/{page}"] = _ae_page(page_title, rows, *extra)
    return screens


SCREENS.update(_ae_screens())


def _ae_menus_activation(lines: list) -> list:
    """the section's MENUS row opens the styles' screen through the custom activation ("ae menus open" refuses quietly
    away from the plain main menu: ae_menus_swap.c)"""
    screen = f"{MENUS_SELECT}/menus_screen"
    marker = '<on event="start" run="ae menus open"/>'
    assert sum(marker in line for line in lines) == 1
    out = []
    for line in lines:
        out.append(line)
        if marker in line:
            out.append(line.replace(marker, f'<on event="custom_activation" open="{screen}"/>'))
    return out


def _list_screen(folder: str, spec: dict) -> list:
    """a setting screen; one that is only a list of pages has no DEFAULTS (it has no rows to reset)"""
    lines = _setting_screen(folder, spec)
    if spec["rows"] or not spec.get("categories"):
        return lines
    base = f"{PE}/{folder}"
    return [line for line in lines if f'<child widget="{base}/button_defaults" y="1"/>' not in line]


def settings_files() -> dict:
    """the files of the port's screens, by their names in ce/"""
    files = {}
    for folder, spec in SCREENS.items():
        lines = (_mcc_downloads() if folder == "network_setup/mcc_downloads" else
                 _controller_screen() if folder == "controller_remapping" else
                 _list_screen(folder, spec) if folder.startswith("ae_settings") else _setting_screen(folder, spec))
        if folder == "gameplay":
            lines += _gameplay_profile_item()
        if folder == "ae_settings":
            lines = _ae_menus_activation(lines)
            lines += _ae_item()
        if folder == "gamepad_setup/layout":
            lines += _layout_overlays()
        files[f"{PE}/{folder}".replace("/", ".") + ".xml"] = lines
    files[TAG_INJECTOR.replace("/", ".") + ".xml"] = _tag_injector_screen()
    files[f"{PE}/network_setup/mcc_download".replace("/", ".") + ".xml"] = _mcc_download()
    files[f"{PE}/network_setup/mcc_import".replace("/", ".") + ".xml"] = _mcc_import()
    files[f"{PE}/network_setup/map_import_page".replace("/", ".") + ".xml"] = _map_import_page()
    files[STEAM_WORKSHOP.replace("/", ".") + ".xml"] = _steam_workshop()
    files[f"{PE}/controls_setup".replace("/", ".") + ".xml"] = _controls_screen()
    files["main_menu.difficulty_select.randomizer.xml"] = _randomizer_screen()
    files["main_menu.difficulty_select.skulls.xml"] = _skulls_screen()
    files["main_menu.settings_select.player_setup.xml"] = _widget(
        "main_menu/settings_select/player_setup/profile_to_edit_screen",
        [("width", 640), ("height", 480), ("flags", "pass_unhandled_to_focused_child"), ("bitmap", "bitmaps/gradient")],
        ['<on event="x" run="request del player profile" open="error/confirm_delete_profile_modal_fullscreen"/>',
         '<on event="y" run="new campaign chosen" open="main_menu/profile_manager/pm_empty_creating_profile"/>',
         '<child widget="main_menu/settings_select/player_setup/profile_to_edit_list"/>',
         '<child widget="main_menu/player_profiles_select/header_select_profile"/>']) + _widget(
        "main_menu/settings_select/player_setup/profile_to_edit_list",
        [("type", "column_list"), ("width", 640), ("height", 480),
         ("flags", "pass_unhandled_to_focused_child up_down_tabs_children"),
         ("description", "main_menu/profile_manager/player_profile_extended_desc")],
        ['<data input="3wide player profile list update"/>',
         '<on event="created" run="player profile list initialize"/>',
         '<on event="deleted" run="player profile list dispose"/>',
         f'<on event="custom_activation" run="profile manager select" open="{PE}/player_profile_edit_screen" branch="true"/>',
         '<conditional widget="main_menu/profile_manager/pm_empty_selected" if_failed="true"/>',
         *[f'<child widget="main_menu/new_select/list_item_{i}" x="20" y="{73 + i * 30}"/>' for i in range(11)],
         '<child widget="main_menu/profile_manager/profile_manager_button_bar" y="414"/>'])
    return {name: ['<?xml version="1.0" encoding="UTF-8"?>',
                   "<!-- The port's settings screen, in the PC version's style (tools/port_settings.py) -->",
                   "<menus>", *lines, "</menus>", ""] for name, lines in files.items()}


def replaced(folder: str) -> bool:
    """whether the PC version's folder of widgets is replaced by ours (and
    those below it: the controls' advanced screen, the video test)"""
    return any(folder == path or folder.startswith(f"{path}/")
               for path in [*(f"{PE}/{name}" for name in [*SCREENS, "controls_setup"]), *REPLACED_FOLDERS])


# ---------- multiplayer (PLAN.md section 11)

MT = "main_menu/multiplayer_type_select"
# the gametype editor's list of gametypes
GAMETYPE_SELECT = "main_menu/settings_select/multiplayer_setup/playlist_edit/game_type_select"

# Multiplayer's rows, in order: the PC version's, Create Game's LOCAL
# (_create_local) and CO-OP CAMPAIGN (_coop), 29 apart (not the PC version's
# 33) so that CO-OP still ends above the divider and Edit Gametypes
# (tools/ce_menus.py's CHILD_OFFSETS), as the profile settings' ten rows fit
# in the nine's room. JOIN GAME and CREATE GAME are labels, 32 to the left
MULTIPLAYER_ROWS = ["multiplayer_type_join_item", "multiplayer_type_join_internet_item",
                    "multiplayer_type_join_lan_item", "multiplayer_type_join_direct_item",
                    "multiplayer_type_create_item", "multiplayer_type_create_internet_item",
                    "multiplayer_type_create_lan_item", "multiplayer_type_create_local_item",
                    "multiplayer_type_coop_item"]
MULTIPLAYER_LABEL_ROWS = {"multiplayer_type_join_item", "multiplayer_type_create_item"}


def multiplayer_row_place(row: str) -> tuple:
    """a Multiplayer row's place in its list (x, y)"""
    return (-32 if row in MULTIPLAYER_LABEL_ROWS else 0, 78 + 29 * MULTIPLAYER_ROWS.index(row))


# strings added to the PC version's lists: (at, strings) of each list. Slayer's
# kills to win goes up to 500, for big games (the Xbox editor's are
# source/interface/ui_widget.c's kills_to_win_extra_strings): the values,
# and their helps after the five of its own (its helps are the rows' values'
# in turn: menu_functions.c's gametype_option_help)
SLAYER_EDIT = "main_menu/settings_select/multiplayer_setup/playlist_edit/slayer_edit"
PLAYER_EDIT = "main_menu/settings_select/multiplayer_setup/player_options_edit"
# (its rows, the PC version's, in order: ce_menus.py moves them 27 apart)
PLAYER_OPTIONS_ROWS = ['number_of_lives', 'maximum_health', 'shields', 'respawn_time', 'respawn_time_growth', 'odd_man_out', 'invisible_players', 'suicide_penalty']
# (and the host's own below them: _player_options_extras)
PLAYER_OPTIONS_HOST_ROWS = ['aim_assist', 'shield_effects', 'third_person']
PLAYER_OPTIONS_SPACING = 25


def player_options_row_top(index: int) -> int:
    """where Player Options' row is (ce_menus.py's CHILD_OFFSETS, and the
    host's rows after them)"""
    return 73 + PLAYER_OPTIONS_SPACING * index


# the vehicle sets' PC set (game_engine.h's VARIANT_VEHICLE_SET_PC), between
# GUN TURRETS and CUSTOM (menu_functions.c's VEHICLE_PRESET_PC), and its help
# among the sets' (its rows' values' in turn: gametype_option_help)
VEHICLE_EDIT = "main_menu/settings_select/multiplayer_setup/vehicle_options_edit"
VEHICLE_OPTION_ROW_Y = {row: 73 + 25 * index for index, row in enumerate((
    "vehicles_respawn", "vehicle_riding", "enemy_vehicle_entry", "team", "vehicle_presets",
    "warthog", "ghost", "scorpion", "rwarthog", "banshee", "cgturret",
))}
VEHICLE_RIDING_HELP = "Players standing on a vehicle are carried by it.\\nOff: as the original game, riders slide off."
ENEMY_VEHICLE_ENTRY_HELP = [
    "Enter empty seats in vehicles occupied by\\nopponents.",
    "You cannot board a vehicle occupied by an\\nopponent.",
]
AIM_ASSIST_HELP = [
    "Players keep their current mouse aim assist setting.",
    "Disable mouse aim assist for mouse/keyboard players.\\nController and touch aim assist are unchanged.",
]
# the host's shield effects, for every player of a network game
# (network_host_policy.c): their words, then their helps
SHIELD_EFFECTS = ['STOCK', 'GLOW', 'LIGHT SHOW', 'OVERSHIELD', 'GLOW+OVERSHIELD', 'SHOW+OVERSHIELD',
                  "PLAYERS' OWN"]
# whether the host lets each player see over their shoulder
# (network_third_person.c): its words, then their helps
THIRD_PERSON_WORDS = ["OFF", "ALLOWED"]
THIRD_PERSON_HELP = [
    "Everyone plays in first person.",
    "Each player may see over their shoulder (their\\nThird Person setting). Older builds: first person.",
]
SHIELD_EFFECTS_HELP = [
    "Everyone uses the original glow and\\novershield settings.",
    "Everyone's shields light their surroundings as\\nthey flare.",
    "Everyone's shields light their surroundings as\\nthey flare, three times as far (Light Show).",
    "For everyone, the overshield rises up the body\\nand stays lit, in its own color.",
    "For everyone, shields light their surroundings,\\nand the overshield rises and stays lit.",
    "For everyone, Light Show's shield glow, and the\\novershield rising and staying lit.",
    "Each player chooses their own shield glow\\nand overshield effects.",
]

# OpenCE's gametypes' options (port/linux/game/game_modes.c), a screen of the
# gametype editor's (menu_functions.c's "mp profile init opence options"): the
# mode and Hardcore, then the mode's own rows, which menu_functions.c's
# gametype_option_help shows (op_inf_ for Infection and Floodfection, op_gg_
# for Gun Game and Tag Gun Game) below them; a row's values are menu_functions.c's gametype_options'
PLAYLIST_EDIT = "main_menu/settings_select/multiplayer_setup/playlist_edit"
KOTH_EDIT = f"{PLAYLIST_EDIT}/koth_edit"
INDICATOR_EDIT = "main_menu/settings_select/multiplayer_setup/indicator_options_edit"
SKULL_TARGETS = [1, 2, 5, 10, 15, 20, 25, 30, 40, 50, 75, 100]
SKULL_CHOICES = ["NO LIMIT", *map(str, SKULL_TARGETS), "UNCHANGED"]
SKULL_HELP = ["There is no skull limit.",
              *[f"Deliver {n} skull{'s' if n != 1 else ''} to a hill to win." for n in SKULL_TARGETS],
              "Keep the current skull limit."]
HILL_HELP = ["There will be only one Hill at a time.",
             *[f"There will be {n} Hills at once." for n in ("two", "three", "four", "five")]]
KOTH_ROWS = [
    ("skulls_to_win", "SKULLS TO WIN:", SKULL_CHOICES, SKULL_HELP),
    ("koth_multi_hill", "MULTI-HILL:", ["OFF", "2", "3", "4", "5"], HILL_HELP),
]
OPENCE_EDIT = "main_menu/settings_select/multiplayer_setup/opence_options_edit"
OPENCE_ROWS = [
    ("oce_mode", "MODE:", ["NONE", "SWAT", "INFECTION", "GUN GAME", "FLOODFECTION", "TAG GUN GAME", "HEADHUNTER"], [
        "The game type's own rules.",
        "No shields, and a shot to the head kills. Slayer only.",
        "Humans killed join the zombies, who win when\\nno human is left. Team Slayer only.",
        "Each kill gives the next weapon; a kill with the\\nlast wins. Free for all Slayer only.",
        "Infection with green zombies, every map under\\nthe Flood's fog. Team Slayer only.",
        "Gun Game with weapons drawn each game, a Tag\\nInjector profile's too. Free for all Slayer only.",
        "The dead drop skulls; bring them to a hill to\\nscore. King of the Hill only."]),
    ("oce_hardcore", "HARDCORE:", ["OFF", "ON"], [
        "The motion sensor and aim assist as the game\\ntype has them.",
        "No motion sensor, no aim assist, and a kill\\nrestores the killer's health and shields."]),
    ("inf_zombies", "FIRST ZOMBIES:", ["1", "2", "3", "4", "8", "16"],
     ["The zombies chosen when the round starts\\n(a human is always left)."] * 6),
    ("inf_speed", "ZOMBIE SPEED:", ["100%", "110%", "125%", "150%", "175%", "200%"],
     ["How fast zombies move, of a human's speed."] * 6),
    ("inf_damage", "SKULL DAMAGE:", ["100%", "150%", "200%", "250%"],
     ["The damage of a zombie's skull's melee."] * 4),
    ("inf_respawn", "ZOMBIE RESPAWN:", ["1 SECOND", "3 SECONDS", "5 SECONDS", "10 SECONDS", "15 SECONDS",
                                        "30 SECONDS"],
     ["How long a dead zombie waits to respawn."] * 6),
    ("inf_countdown", "COUNTDOWN:", ["NONE", "5 SECONDS", "10 SECONDS", "15 SECONDS", "30 SECONDS"],
     ["How long the round waits, once two players are\\nalive, before the first zombies are chosen."] * 5),
    ("inf_shields", "ZOMBIE SHIELDS:", ["OFF", "ON"],
     ["Zombies have no shields.", "Zombies have shields, as humans do."]),
    ("gg_order", "WEAPON ORDER:", ["STRONGEST FIRST", "WEAKEST FIRST", "RANDOM"], [
        "From the rocket launcher to the pistol.", "From the pistol to the rocket launcher.",
        "In an order the host draws for each game."]),
    ("gg_melee", "MELEE DEMOTES:", ["OFF", "ON"], [
        "A melee kill takes nothing from the victim.",
        "A melee kill takes the victim back a weapon."]),
]
OPENCE_ITEM = f"{PLAYLIST_EDIT}/playlist_edit_opence_item"

# the gametype editor's GAME OPTIONS for a gametype that is not Firefight's
# (menu_functions.c's game_options_*): BASE GAMEMODE, which opens the
# gametype list hosting a game opens (its tabs STANDARD, OPENCE, CUSTOM and
# CONTENT EVOLVED) to take a gametype as this one's base, then the rows of
# the gametype it is, OPENCE OPTIONS' (HARDCORE, Infection's, Gun Game's) and
# the game engine's rules screen's (the PC version's). The engines' rows are
# their screens' own, each screen's rows all, in their order, so that its
# helps follow on ("game settings lists text update" counts every row's
# values, shown or not; BASE GAMEMODE, a row of no spinner, one)
GAME_OPTIONS_EDIT = f"{PLAYLIST_EDIT}/game_options_edit"
GAME_OPTIONS_BASE_HELP = "The gametype this one is built on. A opens the\\ngametype lists to pick another."
# the engines' rules screens (their folders and lists), in the order of
# their rows on GAME OPTIONS
GAME_OPTIONS_ENGINES = [("ctf_edit", "ctf_options_menu"), ("koth_edit", "koth_options_menu"),
                        ("slayer_edit", "slayer_options_menu"), ("oddball_edit", "oddball_options_menu"),
                        ("race_edit", "race_options_menu")]

# Floodfection's settings (port/linux/game/infection.c's
# _floodfection_setting_*, packed in the gametype's options; the loadout the
# gametype's own), a screen of three (FLOOD_SCREENS) that Server Setup's
# FLOODFECTION SETTINGS opens in ITEM OPTIONS' place, and the gametype
# editor's FLOODFECTION SETTINGS (both a Floodfection gametype's alone:
# menu_functions.c). A row's values are menu_functions.c's gametype_options'
FLOOD_EDIT = "main_menu/settings_select/multiplayer_setup/floodfection_options_edit"
FLOOD_ITEM = f"{PLAYLIST_EDIT}/playlist_edit_floodfection_item"
FLOOD_HEALTHS = ["100%", "125%", "150%", "175%", "200%", "250%", "300%"]
FLOOD_SCREENS = [
    ("fl_loadout", "SPARTAN LOADOUT", "The weapons every Spartan spawns with, and\\nwhether the map's weapons can be picked up.", [
        # (their values a custom loadout's weapons, LOADOUT_WEAPONS: _floodfection_options)
        ("primary_weapon", "PRIMARY WEAPON:", None, None),
        ("secondary_weapon", "SECONDARY WEAPON:", None, None),
        ("map_weapons", "WEAPON PICKUPS:", ["ON", "OFF"], [
            "The map's own weapons lie about to be picked up.",
            "No weapons on the map: the Spartans keep what\\nthey spawn with (grenades and powerups stay)."]),
    ]),
    ("fl_last_stand", "LAST STANDS", "The last Spartans' buffs, the last one's, and\\nthe Flood's music.", [
        ("fl_last_stand", "LAST STAND AT:", ["OFF", "5%", "10%", "15%", "20%", "25%", "33%", "50%"],
         ["No last stand: no Spartan is buffed until the\\nlast one."] +
         ["Once this share of the players or fewer are\\nSpartans: health, overshields, ammo, a grenade."] * 7),
        ("fl_last_buff", "LAST SPARTAN BUFF:", ["ON", "OFF"], [
            "The last Spartan: overshields again, full ammo\\nand two grenades.",
            "The last Spartan gets nothing more."]),
        ("fl_last_shown", "LAST SPARTAN SHOWN:", ["ON", "OFF"], [
            "Every infected sees where the last Spartan is.",
            "The last Spartan can hide."]),
        ("fl_music", "FLOOD MUSIC:", ["ON", "OFF"], [
            "Two Betrayals' music through the round, and its\\nfiercest from the last stand on.",
            "No music."]),
    ]),
    ("fl_infected", "INFECTED", "How the infected move, how much they take, and\\nwhich are elites.", [
        ("fl_human_health", "HUMAN FORM HEALTH:", FLOOD_HEALTHS, ["A human form's health, of a Spartan's."] * 7),
        ("fl_human_speed", "HUMAN FORM SPEED:", ["100%", "110%", "125%", "150%", "175%", "200%", "250%"],
         ["How fast a human form moves, of a Spartan's\\nspeed."] * 7),
        ("fl_human_shields", "HUMAN FORM SHIELDS:", ["OFF", "ON"], [
            "Human forms have no shields.", "Human forms have shields, as Spartans do."]),
        ("fl_elites", "ELITE FORMS:", ["OFF", "FIRST INFECTED", "RANDOM"], [
            "Every infected is a human form.",
            "The round's first infected are elites, the rest\\nhuman forms.",
            "Each infected's spawn is an elite at a chance."]),
        ("fl_elite_chance", "ELITE CHANCE:", ["10%", "15%", "20%", "25%", "35%", "50%", "75%", "100%"],
         ["The chance an infected spawns as an elite."] * 8),
        ("fl_elite_health", "ELITE HEALTH:", FLOOD_HEALTHS, ["An elite's health, of a Spartan's."] * 7),
        ("fl_elite_speed", "ELITE SPEED:", ["100%", "125%", "150%", "175%", "200%", "225%", "250%"],
         ["How fast an elite moves, of a Spartan's speed."] * 7),
        ("fl_elite_shields", "ELITE SHIELDS:", ["OFF", "ON"], [
            "Elites have no shields.", "Elites have shields, as Spartans do."]),
    ]),
    # (infection.c's _floodfection_camera_*: third_person.c's view)
    ("fl_camera", "CAMERA", "Whose view is over the shoulder: the Flood's,\\neveryone's, or each player's choice.", [
        ("fl_camera", "THIRD PERSON:", ["FLOOD", "EVERYONE", "PLAYERS' CHOICE", "OFF"], [
            "The infected see over their shoulder, the\\nSpartans in first person.",
            "Everyone sees over their shoulder (a scope's\\nzoom is first person).",
            "Each player's own Third Person setting\\n(Settings > Gameplay), Spartan or infected.",
            "Everyone in first person."]),
    ]),
]

# the server browser's Filters' rows: the PC version's four (ce_menus.py's
# CHILD_OFFSETS places them), then the port's (BROWSER_FILTER_ROWS), each
# BROWSER_FILTER_STEP below the last, their help under them
# (BROWSER_FILTER_HELP_TOP)
BROWSER_FILTER_PC_ROWS = ["empty_servers", "full_servers", "game_type", "installed_maps"]
BROWSER_FILTER_TOP = 73
BROWSER_FILTER_STEP = 28
# (each: its key, its label, its values' words, its setting and values, and
# its help for each value, cap_filter_options' after the PC version's and
# SHOW MISSING MAPS' third: menu_functions.c's filters_help)
BROWSER_FILTER_ROWS = [
    ("vanilla_maps", "VANILLA MAPS", "OFF|ON", "network.browser_vanilla_maps", "false|true", [
        "Do not show games on the game's own maps.", "Show games on the game's own maps."]),
    ("custom_edition_maps", "CUSTOM EDITION MAPS", "OFF|ON", "network.browser_custom_edition_maps", "false|true", [
        "Do not show games on Custom Edition maps.", "Show games on Custom Edition maps."]),
    ("mcc_maps", "MCC MAPS", "OFF|ON", "network.browser_mcc_maps", "false|true", [
        "Do not show games on MCC maps.", "Show games on MCC maps."]),
    ("game_mode", "GAME MODE", "ALL|MULTIPLAYER|CAMPAIGN", "network.browser_mode", "all|multiplayer|campaign", [
        "Show both multiplayer and campaign co-op\\ngames.", "Show only multiplayer games.",
        "Show only campaign co-op games."]),
    # (whose network a game's host is on: menu_functions.c's
    # lobby_browser_more_filters; the source tab above the rows is upstream's)
    ("network", "NETWORK", "ALL|OPENCE|CHUPATHINGY", "network.browser_network", "all|opence|chupathingy", [
        "Show the games of OpenCE's and Chupathingy's\nplayers.", "Show only OpenCE's games, this build's\namong them.",
        "Show only Chupathingy's games."]),
]
BROWSER_FILTER_HELP_TOP = BROWSER_FILTER_TOP + BROWSER_FILTER_STEP * (
    len(BROWSER_FILTER_PC_ROWS) + len(BROWSER_FILTER_ROWS)) + 5

# Indicator Options' row of the port's: whether the host lets the players have
# the kill feed (network.kill_feed: network_host_policy.c), in Server Setup's
# copy only, as AIM ASSIST's
KILL_FEED_ROWS = [
    ("kill_feed", "KILL FEED:", ["PLAYER'S CHOICE", "FORCED OFF"], [
        "Players choose whether to see who killed whom,\\nunder Video Setup > Multiplayer HUD.",
        "No kill feed for anyone. Players see only their\\nown kills and deaths."]),
]

# the helps of Indicator Options' TIMERS, TRAINING and SPAWN HEAT, a value's each
INDICATOR_EXTRA_HELP = [
    "No timers: learn the spawns the hard way.",
    "When the power items (rockets, sniper, shotgun,\\novershield, camo) spawn, in a list for\\neveryone.",
    "The power items' list, and waypoints over\\ntheir spots from 10 seconds before they\\nspawn, seen through walls.",
    "Waypoints over the power items' spots only\\nwhile you can see them, from 10 seconds before\\nthey spawn. No list, no item calls.",
    "No training aids.",
    "Waypoints over the power items as they come up,\\nand the player spawns. For learning a map.",
    "Spawn markers show where players are likely\\nto spawn next (with TRAINING). Each player picks\\nMINE or ENEMY in Settings.",
    "Plain spawn markers for everyone.",
]

STRING_INSERTS = {
    f"{INDICATOR_EDIT}/var_radar display": [(3, ["IN VIEW"])],
    # (the port's labels after FRIEND INDICATORS ON SCREEN: _indicator_options_extras)
    f"{INDICATOR_EDIT}/indicator_options_labels": [(4, ["TIMERS:", "TRAINING:", "SPAWN HEAT:"])],
    # (OTHER PLAYERS ON RADAR's ENEMIES, between FRIENDS and NO: the row's values in menu_functions.c)
    f"{INDICATOR_EDIT}/var_others_on_radar": [(2, ["ENEMIES"])],
    # (the helps, in the rows' order: the AE rows' and then the kill feed's at the end, ENEMIES' after FRIENDS', IN
    # VIEW's after NONE's; from the last place to the first, so that each counts the PC version's list)
    f"{INDICATOR_EDIT}/cap_indicator_options": [
        (8, INDICATOR_EXTRA_HELP + KILL_FEED_ROWS[0][3]),
        (5, ["Only enemies will show up on your Motion Tracker\\nwhen mobile, never your teammates. In a free for\\nall, every other player."]),
        (3, ["Show objective markers only while they are in view."])],
    # gametype_option_help counts both score rows, whichever one is visible.
    f"{KOTH_EDIT}/cap_koth": [(9, HILL_HELP), (7, SKULL_HELP)],
    # (the profile menu's ARENA EVOLVED, the fourteenth word: _ae_item; ten to twelve are held places that keep its
    # number, which the AE menus count by)
    f"{PE}/profile_edit_options": [(10, ["GAME OPTIONS", "MAP FILES", "HUD", "ARENA EVOLVED"])],
    # (Filters' SHOW MISSING MAPS' third value's help, after the PC version's:
    # menu_functions.c's filters_help)
    f"{MT}/join_game/filters/cap_filter_options": [(11, [
        "Show servers on maps you do not have if their\\nhost shares them: they download as you join."]),
        # (the port's rows' helps: BROWSER_FILTER_ROWS)
        (12, [text for *_, helps in BROWSER_FILTER_ROWS for text in helps])],
    # (the gametype editor's TAG PROFILE's words, after the PC version's:
    # menu_functions.c's playlist_edit_description, which adds the profile)
    f"{PLAYLIST_EDIT}/playlist_edit_list_extended_dsc_text": [(8, [
        "The Tag Injector profile this\\ngametype plays: hosting it\\nskips the TAG PROFILE screen.\\nThis gametype's:",
        # (and its FLOODFECTION's, a Floodfection gametype's: FLOOD_ITEM)
        "The Spartans' loadout and last\\nstands, and the infected's\\nforms.\\nThis gametype:"])],
        f"{PLAYER_EDIT}/cap_player_options": [(28, AIM_ASSIST_HELP + [
        "Choose glow, overshield and shield look options."] + THIRD_PERSON_HELP)],
    # (Teamplay Options' voice chat and vote kick rows, after its own:
    # TEAMPLAY_ROWS)
    f"{TEAMPLAY_EDIT}/teamplay_options_labels": [(3, [label for _, label, *_ in TEAMPLAY_EXTRA_ROWS])],
    f"{TEAMPLAY_EDIT}/cap_teamplay_options": [(10, [text for *_, helps in TEAMPLAY_EXTRA_ROWS for text in helps])],
    f"{SLAYER_EDIT}/var_kills_to_win": [(5, ["75", "100", "150", "200", "250", "500"])],
    f"{VEHICLE_EDIT}/var_vehicle_set": [(8, ["PC"])],
    f"{VEHICLE_EDIT}/vehicle_options_labels": [(9, ["VEHICLE RIDING:", "ENEMY VEHICLE ENTRY:"])],
    f"{VEHICLE_EDIT}/cap_vehicle_options": [(17, [
        "Every vehicle the map places will spawn, as in\\nHalo PC.",
    ]), (7, [VEHICLE_RIDING_HELP] * 2 + ENEMY_VEHICLE_ENTRY_HELP)],
    f"{SLAYER_EDIT}/cap_slayer": [(11, [
        "Seventy-five kills to win. Settle in for a long\\nfight.",
        "A hundred kills to win. Made for big games.",
        "A hundred and fifty kills to win. Only a crowded\\nserver gets there.",
        "Two hundred kills to win. Bring friends. Lots of\\nthem.",
        "Two hundred and fifty kills to win.",
        "Five hundred kills to win. You'll be here a while.",
    ])],
    # (Content Extended's Firefight gametype: its engine's name after the PC
    # version's, and the gametype editor's row, its words and its picture's,
    # after RACE's: _content_extended_gametypes)
    "multiplayer_game_text": [(191, ["Firefight"])],
    f"{GAMETYPE_SELECT}/gametype_select_list_options": [(6, ["FIREFIGHT"])],
    f"{GAMETYPE_SELECT}/gametype_select_list_extended_dsc_text": [(5, [
        "Hold out against wave after\\nwave of Covenant and Flood\\nforces in Halo: Reach style.\\nCurrent Rules:"])],
}


# a custom loadout's weapons (game_engine.h's _loadout_weapon_*)
LOADOUT_WEAPONS = ["NONE", "RANDOM", "ASSAULT RIFLE", "PISTOL", "SHOTGUN", "SNIPER RIFLE", "ROCKET LAUNCHER",
                   "PLASMA PISTOL", "PLASMA RIFLE", "NEEDLER"]
# (after game_engine.h's own: the weapon pack's rifle, a choice the rows' spinners show last; ae_rifle_menu.c stores
# it as the slot's pack bit over an assault rifle, the weapon played where the pack is not)
LOADOUT_PACK_WEAPON = "BATTLE RIFLE"


# the grenades of a kind each player spawns with (game_engine.h's
# _starting_grenades_game, then the counts from none to
# MAXIMUM_STARTING_GRENADES)
STARTING_GRENADES = ["DEFAULT", "0", "1", "2", "3", "4"]


def STARTING_GRENADES_HELPS(kind: str, default: str) -> list:
    """the helps of a kind's starting grenades' values"""
    counts = ["no", "one", "two", "three", "four"]
    return [default] + [f"Players spawn with {count} {kind} grenade{'' if count == 'one' else 's'}."
                        for count in counts]


def LOADOUT_HELPS(slot: str) -> list:
    """the helps of a custom loadout's weapon's values"""
    helps = [f"No {slot} weapon.", f"A random {slot} weapon, of those the map has,\\neach time you spawn."]
    for weapon in LOADOUT_WEAPONS[2:]:
        helps.append(f"Everyone spawns with a {weapon.lower()} as their {slot}\\nweapon (where the map has one).")
    return helps


STRING_OVERRIDES.update({
    f"{MT}/multiplayer_options": ["JOIN GAME", "CREATE GAME", "INTERNET", "LAN", "DIRECT LINK", "EDIT GAMETYPES",
                                  "SERVER BROWSER", "CO-OP CAMPAIGN", "LOCAL"],
    f"{MT}/multiplayer_option_descriptions": [
        "Browse the games on the\\nInternet.",
        "Join a multiplayer game on\\nyour LAN.",
        "Join a game by its invite link,\\nor one a Discord invite\\nreached.",
        "Host a game on the Internet:\\nplayers join by its invite\\nlink or Discord.",
        "Host a game on your LAN\\nonly.",
        "Play on this computer alone:\\nsplit screen, and bots in\\nSlayer games.",
        "Play the campaign with a\\nfriend in split screen:\\nplayer 2 on a gamepad.",
        "Set all the attributes for your \\nmultiplayer gametypes and\\nkeep them for future use.",
    ],
    # (and the port's OPENCE: OpenCE's gametypes, port/linux/game/game_modes.c;
    # and CONTENT EVOLVED: this fork's takes on them, Floodfection and Tag Gun
    # Game; GAMETYPE_BANK_TAG_INJECTION)
    # (and Content Extended's banks: menu_functions.c's GAMETYPE_BANK_FIREFIGHT
    # and GAMETYPE_BANK_FORGE)
    "main_menu/gametype_select/var_gametype_banks": ["STANDARD", "OPENCE", "CUSTOM", "CONTENT EVOLVED", "FIREFIGHT",
                                                     "FORGE"],
    # (the PC's weapon sets, then the Xbox's NO GRENADES: menu_functions.c's
    # gametype_options maps them to the engine's)
    "main_menu/settings_select/multiplayer_setup/item_options_edit/item_options_labels": ["INFINITE GRENADES:", "WEAPON SET:", "VEHICLE SET:", "STARTING EQUIPMENT:",
                                  "VEHICLE RESPAWN TIME:", "LOADOUT:", "PRIMARY WEAPON:", "SECONDARY WEAPON:",
                                  "MAP WEAPONS:"],
    # (the helps of each option's values in turn: menu_functions.c's
    # gametype_option_help)
    "main_menu/settings_select/multiplayer_setup/item_options_edit/cap_item_options": [
        "Everyone has a limitless supply of grenades, which\\nmakes for loud, explosive and occasionally messy fun.",
        "Each player can only carry up to 4 grenades of each\\ntype at any given time.",
        "The map will contain whatever weapons the designers\\nplaced on it.",
        "All the weapons on the map will be replaced by\\npistols.",
        "All the weapons on the map will be replaced by\\nassault rifles and plasma rifles.",
        "All the weapons on the map will be replaced by\\nplasma weapons.",
        "The guns on the map will be replaced by weapons\\nwith sniper scopes.",
        "Sniper rifles and pistols will not appear on the map.",
        "All the weapons on the map will be replaced by\\nrocket launchers.",
        "All the weapons on the map will be replaced by\\nshotguns.",
        "All the weapons on the map are only effective at\\nshort ranges.",
        "There are no weapons on the map that were made in\\nCovenant sweat shops.",
        "Only weapons made by the Covenant will appear\\nin the map.",
        "The map will contain whatever weapons the designers\\nplaced on it.",
        "Only the most devastating and dangerous of weapons\\nwill appear in the map.",
        "The map's weapons, without any grenades.",
        "You will start the game with the weapon set that the \\nmap designers custom tailored for it.",
        "Use the generic starting weapons across all maps.",
        "The map's weapons appear where its designers\\nplaced them.",
        "No weapons appear on the map: with a loadout of\\nNONE and NONE, melee and grenades only.",
        "The weapons follow the weapon set above.",
        "Everyone starts with the primary and secondary\\nweapons below; the map's weapons are its own.",
        *LOADOUT_HELPS("primary"),
        *LOADOUT_HELPS("secondary"),
    ],
    "main_menu/settings_select/multiplayer_setup/item_options_edit/var_weapon_set": [
        "NORMAL", "PISTOLS", "RIFLES", "PLASMA WEAPONS", "SNIPER", "NO SNIPING", "ROCKET LAUNCHERS", "SHOTGUNS",
        "SHORT RANGE", "HUMAN", "COVENANT", "CLASSIC", "HEAVY WEAPONS", "NO GRENADES"],
})

# which of STRING_OVERRIDES' strings say what one of the PC version's own
# says: its index in the PC version's list, or None (the port's own). A map
# in another language than English has those in its language (map=,
# menu_tags.c's map_strings); the inserted strings (STRING_INSERTS) are the
# port's own, the rest of their lists the PC version's
OVERRIDE_ORIGINALS = {
    f"{PE}/profile_edit_descriptions": [0, None, None, None, None, None, None, None, 7, None, None],
    f"{MT}/multiplayer_options": [0, 1, 2, 3, None, 5, None, None, None],
    f"{MT}/multiplayer_option_descriptions": [0, 1, None, None, 4, None, None, 5],
    "main_menu/gametype_select/var_gametype_banks": [0, None, 2, None, None, None],
    "main_menu/settings_select/multiplayer_setup/item_options_edit/item_options_labels": [0, 1, 2, 3, 4] + [None] * 4,
    # (the first's note that infinite grenades work only with 4 players or
    # fewer is left out: not so here)
    "main_menu/settings_select/multiplayer_setup/item_options_edit/cap_item_options":
        [None] + list(range(1, 15)) + [None, 15, 16] + [None] * 36,
    "main_menu/settings_select/multiplayer_setup/item_options_edit/var_weapon_set": list(range(13)) + [None],
}

# New Game's level details' lines of the level's records, the profile's best
# score and time (menu_functions.c's level_description, campaign_score.c's
# records), under the level's words, where the difficulties' large icons were;
# and those icons, the difficulties the level was won on (Normal, Heroic,
# Legendary), small badges over the picture's top right corner instead
LEVEL_RECORD = "main_menu/solo_level_select/replay_level_right_record"
# (the level's words, at this percentage of their font, so that the
# records' three lines fit beneath them: four lines of words end at 326)
LEVEL_DATA_TEXT_SCALE = 85
LEVEL_BADGE = "main_menu/solo_level_select/difficulty_badge"
LEVEL_BADGE_SIZE = (22, 24)
# (along the picture's bottom, centred: it is 140 wide from 419, 114 high
# from 87)
LEVEL_BADGE_LEFTS = (454, 478, 502)
# (the icons' art has a few units of room at its foot: the badges' boxes
# reach past the picture's, their icons 3 units from its bottom)
LEVEL_BADGE_TOP = 180
# (the difficulties' icons, ui.map's difficulty_options_small, easy to
# legendary, scaled to the badges' size: a widget draws its picture texel for
# texel, so its own size would only crop the large icons; tools/ce_menus.py
# writes the bitmap)
LEVEL_BADGE_BITMAP = "main_menu/solo_level_select/difficulty_badges"
LEVEL_BADGE_SOURCE = "ui\\shell\\main_menu\\difficulty_select\\difficulty_options_small"
LEVEL_BADGE_FRAMES = 4
# (and behind them, shown with any, a gradient up from the picture's bottom,
# a little higher than they are, so that they stand out of it: the menus'
# panel blue, port/assets/records/badge_gradient_blue.png)
LEVEL_BADGE_PLATE = "main_menu/solo_level_select/difficulty_badges_plate"
LEVEL_BADGE_PLATE_BITMAP = "records/badge_gradient"
LEVEL_BADGE_PLATE_PNG = "badge_gradient_blue.png"
LEVEL_BADGE_PLATE_PLACE = (419, 161, 140, 40)
# New Game's LEADERBOARD (its button bar's, at the left, with the campaign's
# levels shown): the level shown's records, every profile's of this machine,
# best score first (menu_functions.c's leaderboard_*, campaign_score.c's
# records)
LEADERBOARD = "main_menu/solo_level_select/leaderboard"
LEADERBOARD_BUTTON = "main_menu/solo_level_select/button_leaderboard"
LEADERBOARD_ROWS = 10
# (its columns: the widgets' name, heading, left, width, alignment, and
# whether in the large font; each the profile's best of its own, whichever
# run's: the most skulls on, the most medals, the most points, the
# shortest time)
LEADERBOARD_COLUMNS = [
    ("name", "PROFILE", 40, 190, None, True),
    ("skulls", "SKULLS", 236, 80, "right", True),
    ("medals", "MEDALS", 322, 84, "right", True),
    ("score", "SCORE", 412, 96, "right", True),
    ("time", "TIME", 514, 86, "right", True),
]

# the map lists' first row: SINGLEPLAYER, MULTIPLAYER, CUSTOM SINGLEPLAYER or
# CUSTOM MULTIPLAYER maps (_map_kind)
MAP_KIND_CHOOSER = "main_menu/new_select/list_item_0_map_kind"
# the map lists' IMPORT (Android's: New Game's and the Map screen's button
# bars, left of OK; the lists' north face button on every platform): on
# Android the app's file picker, which copies the files chosen into the import
# inbox (HaloActivity.importMaps); on the consoles the upload page's screen
# (_map_import_page). The game takes the inbox's files in
# (port/android/host/host_mcc_import.c: menu_functions.c's map_import_start)
MAP_IMPORT = "main_menu/new_select/button_map_import"
# the map lists' DELETE (Android's, left of IMPORT; the west face button on the
# list too, which the other platforms pass over): the custom map or the folder
# of maps chosen, at a second press (menu_functions.c's map_delete_press),
# which MAP_DELETE_STATUS asks for in the place of the map's words, and says
# what was deleted
MAP_DELETE = "main_menu/new_select/button_map_delete"
MAP_DELETE_STATUS = "main_menu/new_select/map_delete_status"

# the main menu's news: this fork's releases' notes, from GitHub (community.c),
# in a window the main menu's X opens once they came (WIDGET_PATCHES), its
# lines filled, scrolled and turned by menu_functions.c's news screen ("port
# news ...")
NEWS = "main_menu/news"
NEWS_ROWS = 12
# the news window's sections row (640x480 units, centred on 320; text 18 high): each name's widget name, left, width
# and text; the keys' lefts (LB left of the first name, RB right of the second); the row's top
NEWS_SECTION_NAMES = [("ce", 171, 154, "CONTENT EVOLVED"), ("ae", 333, 135, "ARENA EVOLVED")]
NEWS_SECTION_KEYS = (147, 469)
NEWS_SECTION_ROW_Y = 23
# the lines under the footer saying where the section's news comes from (their tops)
NEWS_SOURCE_ROWS_Y = (410, 424)
# the window's panel (bitmaps/controller_border, drawn a texel a unit from
# its widget's corner: the panel is its texels 49 to 556 across and 104 to
# 349 down), placed in the middle of the screen
NEWS_PANEL = (17, 14)
# the settings' Credits: the news's window (its panel, rows and buttons), the
# text narrower, on the left, and the logo on the right (made from ContentEvolved.png:
# CREDITS_PICTURE, its artwork CREDITS_LOGO units across in the middle of its
# 256), both filled and scrolled by menu_functions.c ("port credits ...")
CREDITS = f"{PE}/credits"
CREDITS_LINE_WIDTH = 310
CREDITS_LOGO = 160


# the Switch's and the PS5's server browser buttons as hints, a widget each
# (_join_game_extras), and where they are in the button bar's place; the
# mode's own shown (menu_functions.c's browser_list_show: LAN's and Direct
# Link's join and go back alone)
BROWSER_HINTS = [("browser_hint_join", "%a-button JOIN GAME"), ("browser_hint_refresh", "%y-button REFRESH"),
                 ("browser_hint_filters", "%x-button FILTERS"), ("browser_hint_mode", "MODE"),
                 ("browser_hint_sort", "SORT"), ("browser_hint_back", "%b-button BACK")]
# (the shoulders' pictures before MODE, Kenney's: the menus' text has the
# Xbox's black and white alone; port/assets/menus/ce/port/hints)
BROWSER_HINT_PICTURES = [("browser_hint_l_switch", "hints/switch_l"), ("browser_hint_r_switch", "hints/switch_r"),
                         ("browser_hint_l_ps5", "hints/ps5_l1"), ("browser_hint_r_ps5", "hints/ps5_r1"),
                         # (the d-pad: left and right the column, up and
                         # down its order)
                         ("browser_hint_dpad_switch", "hints/switch_dpad"),
                         ("browser_hint_dpad_ps5", "hints/ps5_dpad")]
# (the first four together at the left, BACK at the right, as the buttons were)
BROWSER_HINT_PLACES = [("browser_hint_join", 24, 452, "switch ps5"), ("browser_hint_refresh", 135, 452, "switch ps5"),
                       ("browser_hint_filters", 229, 452, "switch ps5"),
                       ("browser_hint_l_switch", 327, 455, "switch"), ("browser_hint_r_switch", 343, 455, "switch"),
                       ("browser_hint_l_ps5", 327, 455, "ps5"), ("browser_hint_r_ps5", 343, 455, "ps5"),
                       ("browser_hint_mode", 361, 452, "switch ps5"),
                       ("browser_hint_dpad_switch", 417, 455, "switch"), ("browser_hint_dpad_ps5", 417, 455, "ps5"),
                       ("browser_hint_sort", 435, 452, "switch ps5"), ("browser_hint_back", 540, 452, "switch ps5")]

# Select Profile's (main_menu.profile_manager.xml: A chooses the
# profile, its own Y and X create one and delete it, B goes back)
PROFILE = "main_menu/profile_manager"
PROFILE_HINTS = [("profile_hint_select", "%a-button SELECT"), ("profile_hint_new", "%y-button CREATE NEW"),
                 ("profile_hint_delete", "%x-button DELETE"), ("profile_hint_back", "%b-button BACK")]
PROFILE_HINT_PLACES = [("profile_hint_select", 8, 415, "switch ps5"), ("profile_hint_new", 92, 415, "switch ps5"),
                       ("profile_hint_delete", 214, 415, "switch ps5"), ("profile_hint_back", 510, 415, "switch ps5")]


def _hint_widgets(base: str, hints: list, pictures: list = ()) -> list:
    """the consoles' hints of a screen's buttons: each a text, its button's
    picture first, and the shoulders' pictures (Kenney's: hints/)"""
    lines = []
    for key, text in hints:
        lines += _widget(f"{base}/{key}", [("type", "text"), ("controller", 1), ("width", 160), ("height", 24),
                                          ("text", text), ("font", "ui\\small_ui"), ("color", "#FFFFFFFF"),
                                          ("text_y", 2), ("text_flags", "no_focus_test")], [])
    for key, bitmap in pictures:
        lines += _widget(f"{base}/{key}", [("width", 14), ("height", 14), ("bitmap", bitmap)], [])
    return lines


# Content Extended's menu pictures (Firefight's and Forge's), PNGs kept in
# port/assets/menus/content_extended at the path they take under ce/port/
# (ce_menus.py copies them: Art.port_frames)
CONTENT_EXTENDED_ART = "content_extended"
# frames of the PC version's bitmaps (by our names) that the port replaces or
# adds: {index: (png, width, height)}, png a frame's path under
# port/assets/menus (ce/port/...: CONTENT_EXTENDED_ART's)
BITMAP_FRAME_PATCHES = {
    # (Firefight's gametype picture, and its rules' picture in place of
    # the PC version's sixth)
    "bitmaps/game_type_grafix": {6: ("ce/port/bitmaps/game_type_grafix__6.png", 256, 128)},
    "main_menu/settings_select/multiplayer_setup/playlist_edit/game_type_select/rules_options":
        {5: ("ce/port/gamemode/firefight_logo__0.png", 256, 256)},
}
# the port's bitmaps made of PNGs (frames as BITMAP_FRAME_PATCHES'): Forge's
# name box
PORT_BITMAPS = {
    "main_menu/multiplayer_type_select/gamemode/forge_name_input_box": [
        # (its PNGs' own size: drawn at one pixel each)
        ("ce/port/gamemode/name_input_box__0.png", 184, 28),
        ("ce/port/gamemode/name_input_box__1.png", 184, 28)],
}


# changes to the PC version's widgets (by our names): attributes set, all
# their handlers replaced, children added or removed, game data inputs added
WIDGET_PATCHES = {
    # (GAME OPTIONS: a Firefight variant has no type to choose, and goes
    # straight to its rules: menu_functions.c's gametype_game_options_open)
    f"{PLAYLIST_EDIT}/playlist_edit_game_type_item": {"handlers": [
        f'<on event="{event}" run="mp edit game options" '
        f'open="{PLAYLIST_EDIT}/game_type_select/gametype_select_screen"/>' for event in ("a", "start")] +
        ['<on event="left_mouse" run="mouse emit accept event"/>']},
    # The host returns here after a round with no menu history. Back must
    # reopen the main menu when it closes the last screen, as the lobby does.
    f"{MT}/connected/connected_map_select_wrapper": {"set": {
        "flags": "pass_unhandled_to_focused_child pause_game main_menu_if_no_history tag_controller_index force_handle_mouse",
    }, "handlers": [
        '<on event="b" run="port mcc host folder back"/>',
        '<on event="back" run="port mcc host folder back"/>',
    ]},
    # (the main menu's THEATER, after Multiplayer, and MODS, before Quit:
    # _theater, _mods)
    # (Campaign and Multiplayer moved into PLAY: _play)
    # (the Halo logo over the main menu, PLAY and the campaign/Forge choosers:
    # Content Evolved's, ce_menus.py's main_menu/halo_logo, not the Xbox map's)
    "main_menu/halo_logo": {"set": {"bitmap": "main_menu/halo_logo"}},
    "main_menu/main_menu_select_list": {
        "remove": ["main_menu/main_menu_item_load_camp", "main_menu/main_menu_item_multiplayer"],
        "insert_before": {
        "main_menu/main_menu_item_profile": [
            f'<child widget="main_menu/main_menu_item_play" x="{PLAY_ITEM_PLACE[0]}" y="{PLAY_ITEM_PLACE[1]}"/>',
            # (Content Extended's FORGE, among them: _play)
            f'<child widget="{FORGE_ITEM}" x="{FORGE_ITEM_PLACE[0]}" y="{FORGE_ITEM_PLACE[1]}"/>',
            f'<child widget="main_menu/main_menu_item_theater" x="{THEATER_ITEM_PLACE[0]}" y="{THEATER_ITEM_PLACE[1]}"/>'],
        "main_menu/main_menu_item_quit_game": [
            f'<child widget="main_menu/main_menu_item_mods" x="{MODS_ITEM_PLACE[0]}" y="{MODS_ITEM_PLACE[1]}"/>']},
        # (the main menu's X - the west face button: Y on a Switch, Square on
        # a PS5 - opens the news, the releases' notes: _news_screen; on the
        # main menu alone, once they came, and its hint shown only then)
        # (and its Y - the north face button - opens Social: _social)
        "inputs": ["port news hint update"],
        "handlers": ['<on event="down"/>', '<on event="x" run="port news open"/>',
                     '<on event="y" run="port social open"/>']},
    # (and the hint that X opens it, over the build number: a tap or a click
    # on it presses X, its picture a key's icon to the pointer, x_butn_news)
    # (and the social column: _social's social_home and social_home_chat)
    "main_menu/main_menu": {"insert_before": {"main_menu/build_number": [
        f'<child widget="{SOCIAL}/social_home"/>',
        f'<child widget="{SOCIAL}/social_home_chat"/>',
        f'<child widget="{SOCIAL}/y_butn_social" x="{SOCIAL_HINT_PLACE[0]}" y="{SOCIAL_HINT_PLACE[1]}"/>',
        f'<child widget="{SOCIAL}/social_hint" x="{SOCIAL_HINT_PLACE[0]}" y="{SOCIAL_HINT_PLACE[1]}"/>',
        f'<child widget="{NEWS}/x_butn_news" x="{NEWS_HINT_PLACE[0]}" y="{NEWS_HINT_PLACE[1]}"/>',
        f'<child widget="{NEWS}/news_hint" x="{NEWS_HINT_PLACE[0]}" y="{NEWS_HINT_PLACE[1]}"/>']}},
    # The selected row and the preview share screen-space plasma, even when
    # focus moves to the buttons. The row's plain fill covers the filtered
    # edge one unit past the ends of its horizontal strokes.
    "main_menu/new_select/sel_list_desc_bkd": {"set": {"flags": "nifty_fx"}},
    **{f"main_menu/new_select/list_item_{index}": {"set": {"width": 383, "flags": "nifty_fx"}}
       for index in range(11)},
    f"{VEHICLE_EDIT}/vehicle_options_menu": {"insert_before": {
        f"{VEHICLE_EDIT}/op_team": [
            f'<child widget="{VEHICLE_EDIT}/op_{row}" x="54" y="{VEHICLE_OPTION_ROW_Y[row]}"/>'
            for row in ("vehicle_riding", "enemy_vehicle_entry")]}},
    f"{VEHICLE_EDIT}/vehicle_options_help": {"set": {"top": 355, "height": 59}},
    f"{INDICATOR_EDIT}/indicator_options_menu": {"insert_before": {
        f"{INDICATOR_EDIT}/indicator_button_bar": [
            f'<child widget="{INDICATOR_EDIT}/op_item_timers" x="54" y="163"/>',
            f'<child widget="{INDICATOR_EDIT}/op_training" x="54" y="193"/>',
            f'<child widget="{INDICATOR_EDIT}/op_spawn_heat" x="54" y="223"/>',
            # (last: Server Setup's alone, so that Edit Gametypes has no gap where it hides it)
            f'<child widget="{INDICATOR_EDIT}/op_kill_feed" x="54" y="253"/>']}},
    f"{PLAYER_EDIT}/player_options_menu": {"insert_before": {
        f"{PLAYER_EDIT}/player_button_bar": [
            f'<child widget="{PLAYER_EDIT}/op_{row}" x="54" y="{player_options_row_top(index)}"/>'
            for index, row in enumerate(PLAYER_OPTIONS_HOST_ROWS, len(PLAYER_OPTIONS_ROWS))]}},
    # (its rows PLAYER_OPTIONS_SPACING apart, not 30, so that eleven fit above
    # the help, which keeps the three lines some have: ce_menus.py's
    # CHILD_OFFSETS)
    f"{PLAYER_EDIT}/player_options_help": {"set": {"top": 352, "height": 60}},
    # (the gametype editor's OPENCE OPTIONS, after its own rows: _opence_options)
    f"{PLAYLIST_EDIT}/edit_playlist_select_list": {
        "insert_before": {f"{PLAYLIST_EDIT}/playlist_edit_button_bar": [f'<child widget="{OPENCE_ITEM}"/>',
                                                                        f'<child widget="{FLOOD_ITEM}"/>']},
        "inputs": ["port playlist edit desc"]},
    # (the profile settings' picture: on Gamepad Setup's row, the overlay's
    # controller alone in its place, _layout_overlays;
    # menu_functions.c's profile_gamepad_layout)
    f"{PE}/profile_edit_extended_desc_pic": {"inputs": ["port gamepad layout preview"]},
    f"{PE}/profile_edit_extended_description": {"children": [
        f'<child widget="{LAYOUT}/{controller}/overlay_small" x="4" platform="{spec["platform"]}"/>'
        for controller, spec in CONTROLLERS.items()]},
    # (Gameplay and Credits, in About's place: Gameplay's screen is the gameplay file's; the rows' places,
    # PROFILE_ROWS; the Steam Workshop is Mods' now, _mods_hub)
    f"{PE}/profile_edit_select_list": {"remove": [f"{PE}/about_item"], "insert_before": {
        f"{PE}/color_profile_item": [f'<child widget="{PE}/ae_profile_item"/>'],
        f"{PE}/profile_edit_button_bar": [f'<child widget="{PE}/gameplay_profile_item"/>',
                                          f'<child widget="{PE}/credits_item"/>'],
    }},
    # (straight to their screens: no "checking for updates" dialog, which
    # asked the PC version's servers)
    f"{MT}/multiplayer_type_join_internet_item": {"set": {"string_index": 6}, "handlers": [
        f'<on event="a" run="mp type set mode" open="{MT}/join_game/internet/server_browser_screen"/>',
        f'<on event="start" run="mp type set mode" open="{MT}/join_game/internet/server_browser_screen"/>',
        '<on event="left_mouse" run="mouse emit accept event"/>',
    ]},
    f"{MT}/multiplayer_type_create_internet_item": {"handlers": [
        '<on event="a" run="join controller to mp game"/>',
        f'<on event="a" run="mp type set mode" open="{MT}/connected/connected_map_select_wrapper"/>',
        '<on event="left_mouse" run="mouse emit accept event"/>',
    ]},
    f"{MT}/multiplayer_type_join_direct_item": {"handlers": [
        f'<on event="a" run="mp type set mode" open="{MT}/join_game/join_game_screen"/>',
        f'<on event="start" run="mp type set mode" open="{MT}/join_game/join_game_screen"/>',
        '<on event="left_mouse" run="mouse emit accept event"/>',
    ]},
    # (Create Game's LOCAL, then Co-op, after Create Game's: _create_local,
    # _coop)
    f"{MT}/multiplayer_type_select_list": {"insert_before": {
        f"{MT}/multiplayer_type_gametypes_item": [
            f'<child widget="{MT}/{row}" y="{multiplayer_row_place(row)[1]}"/>'
            for row in ["multiplayer_type_create_local_item", "multiplayer_type_coop_item"]],
    },
        # (Content Extended's: the screen as the mode chosen on PLAY or Forge's
        # menu has it, its header and rows: menu_functions.c)
        "inputs": ["mp type screen update"]},
    # (and B goes back from it; its header the mode's: STANDARD, FIREFIGHT
    # or FORGE, TITLES)
    f"{MT}/multiplayer_type_select_screen": {
        "handlers": ['<on event="created" run="mp type menu initialize"/>', '<on event="b" back="true"/>',
                     '<on event="back" back="true"/>'],
        "insert_before": {f"{MT}/multiplayer_type_select_list": [
            f'<child widget="{MT}/header_{mode}"/>' for mode in ("standard", "firefight", "forge")]}},
    # (the gametype editor's FIREFIGHT, Content Extended's, after RACE:
    # _content_extended_gametypes; its rules' words wider)
    f"{GAMETYPE_SELECT}/gametype_select_list": {"insert_before": {f"{GAMETYPE_SELECT}/gametype_select_button_bar": [
        f'<child widget="{GAMETYPE_SELECT}/gametype_select_firefight_item"/>']}},
    f"{GAMETYPE_SELECT}/rules_label": {"set": {"width": 305}},
    # (the gametype editor's Oddball and vehicle options' help clear of the
    # button bar, as the port's own screens' are: _setup_option_screen)
    "main_menu/settings_select/multiplayer_setup/playlist_edit/oddball_edit/oddball_options_help":
        {"set": {"height": 71}},
    "main_menu/settings_select/multiplayer_setup/vehicle_options_edit/vehicle_options_help": {"set": {"height": 71}},
    # (the Map screen's and New Game's lists: SINGLEPLAYER or MULTIPLAYER
    # maps, the first row's chooser's (_map_kind); B on the Map screen goes
    # from a co-op level's difficulties back to the level, else out of the
    # screen: menu_functions.c's map list)
    f"{MT}/mp_map_select/mp_map_select_list_2": {"swap": {"main_menu/new_select/list_item_0": MAP_KIND_CHOOSER},
                                                 "handlers": [
        '<on event="created" run="mp level list initialize"/>',
        '<on event="deleted" run="mp level list dispose"/>',
        f'<on event="custom_activation" run="mp level select" open="{MT}/connected/gametype_select_screen_wrapper"/>',
        '<on event="b" run="port map list back"/>',
        '<on event="back" run="port map list back"/>',
        *MAP_MANAGE_HANDLERS,
    ]},
    "main_menu/solo_level_select/solo_level_select_list": {"swap": {"main_menu/new_select/list_item_0": MAP_KIND_CHOOSER},
                                                           "handlers": [
        '<on event="created" run="initialize sp level list solo"/>',
        '<on event="deleted" run="dispose sp level list"/>',
        '<on event="custom_activation" run="solo level set map" open="main_menu/difficulty_select/difficulty_select_list_screen"/>',
        *MAP_MANAGE_HANDLERS,
        '<on event="b" run="port mcc solo folder back"/>',
        '<on event="back" run="port mcc solo folder back"/>',
    ]},
    # (B on the screens: an MCC list's folders and difficulties, a custom
    # list's folders, before the screen goes: menu_functions.c's
    # mcc_solo_back and mcc_host_back)
    "main_menu/solo_level_select/solo_level_select_screen": {"handlers": [
        '<on event="b" run="port mcc solo folder back"/>',
        '<on event="back" run="port mcc solo folder back"/>',
    ]},
    f"{MT}/mp_map_select/mp_map_select_screen": {"handlers": [
        '<on event="created" run="net server defer start"/>',
        '<on event="b" run="port mcc host folder back"/>',
        '<on event="back" run="port mcc host folder back"/>',
    ]},
    # (each description shows the other kind's maps too: a campaign level's
    # picture, name and words on the Map screen, a multiplayer map's on New
    # Game's)
    f"{MT}/mp_map_select/mp_map_right_item": {"children": [
        '<child widget="main_menu/new_select/mcc_folder_name"/>',
        '<child widget="main_menu/new_select/mcc_folder_help"/>',
        '<child widget="main_menu/solo_level_select/replay_level_right_name"/>',
        '<child widget="main_menu/solo_level_select/replay_level_right_pic"/>',
        '<child widget="main_menu/solo_level_select/replay_level_right_data"/>',
        # (a daily challenge's difficulty badge and skulls over its picture,
        # as New Game's: _daily)
        f'<child widget="{LEVEL_BADGE_PLATE}" x="{LEVEL_BADGE_PLATE_PLACE[0]}" y="{LEVEL_BADGE_PLATE_PLACE[1]}"/>',
        *[f'<child widget="{LEVEL_BADGE}" x="{x}" y="{LEVEL_BADGE_TOP}"/>' for x in LEVEL_BADGE_LEFTS],
        *DAILY_LEVEL_SKULL_CHILDREN,
    ]},
    # (and the level's records, its best score and time, where the large
    # difficulty icons were, which are small badges over the picture's
    # corner instead: _level_records)
    "main_menu/solo_level_select/replay_level_right_item": {"remove": ["main_menu/solo_level_select/difficulty_indicator"],
                                                            "children": [
        '<child widget="main_menu/new_select/mcc_folder_name"/>',
        '<child widget="main_menu/new_select/mcc_folder_help"/>',
        f'<child widget="{MT}/mp_map_select/mp_map_right_name"/>',
        f'<child widget="{MT}/mp_map_select/mp_map_right_pic"/>',
        f'<child widget="{MT}/mp_map_select/mp_map_right_data"/>',
        f'<child widget="{LEVEL_BADGE_PLATE}" x="{LEVEL_BADGE_PLATE_PLACE[0]}" y="{LEVEL_BADGE_PLATE_PLACE[1]}"/>',
        *[f'<child widget="{LEVEL_BADGE}" x="{x}" y="{LEVEL_BADGE_TOP}"/>' for x in LEVEL_BADGE_LEFTS],
        f'<child widget="{LEVEL_RECORD}"/>',
        *DAILY_LEVEL_SKULL_CHILDREN,
    ]},
    # (the level's words a little smaller, for the records' three lines
    # beneath them: _level_records)
    "main_menu/solo_level_select/replay_level_right_data": {"set": {"text_scale": LEVEL_DATA_TEXT_SCALE}},
    # (their IMPORT MAP, Android's, at the top right of the screen though the
    # bar's, as the Daily Challenges' RANDOM RUN: MAP_IMPORT)
    "main_menu/solo_level_select/solo_level_select_button_bar": {"children": [
        f'<child widget="{LEADERBOARD_BUTTON}" x="24" y="1"/>',
        f'<child widget="{MAP_MANAGE_BUTTON}" x="{MAP_MANAGE_BUTTON_X}" y="1"/>',
        f'<child widget="{MAP_IMPORT}" x="488" y="-374" platform="android"/>',
    ]},
    f"{MT}/mp_map_select/mp_map_select_button_bar": {"children": [
        f'<child widget="{MAP_MANAGE_BUTTON}" x="{MAP_MANAGE_BUTTON_X}" y="1"/>',
        f'<child widget="{MAP_IMPORT}" x="488" y="-374" platform="android"/>',
    ]},
    f"{MT}/join_game/header_join_game": {"children": [
        f'<child widget="{MT}/join_game/header_server_browser"/>',
        f'<child widget="{MT}/join_game/header_direct_link"/>',
    ]},
    # (the small font's line does not fit below their 4 units of offset)
    f"{MT}/join_game/ticker_player_info": {"set": {"text_y": 1}},
    # (the server browser's top-left tab: whose network's games it lists,
    # OpenCE's, Chupathingy's or both; not Internet or LAN, which are menu
    # items of their own here, nor dedicated or P2P, Filters' HOSTS. Wider for
    # its words, in the small font of the counts beside it, and moved left to
    # stay centred in its tab: ce_menus.py's CHILD_OFFSETS)
    # (the tab behind it without CE's rounded box: the screen's border
    # picture already outlines the tab, and the two outlines clashed)
    f"{MT}/join_game/op_browser_mode": {"set": {"bitmap": None}},
    f"{MT}/join_game/browser_mode_spinner": {"set": {
        "string_list": None, "strings": "ALL GAMES|OPENCE|CHUPATHINGY", "setting": "network.browser_network",
        "values": "all|opence|chupathingy", "width": 117, "footer_bounds": "7 120 19 126", "font": "ui\\small_ui",
        "text_y": 3}},
    # (the server browser's error panel: its words in a box of their own in
    # the error box's place, under its title and button; menu_functions.c's
    # lobby_browser_error hides the error box)
    f"{MT}/join_game/gamespy_error_fullscreen": {"insert_before": {"error/error_modal": [
        f'<child widget="{MT}/join_game/error_words" x="192" y="176"/>']}},
    # (wider to the left, for "SERVERS: 8 (5 dedicated)": ce_menus.py's
    # CHILD_OFFSETS keeps its right edge)
    f"{MT}/join_game/server_count_label": {"set": {"width": 210}},
    # (the page, when there is more than one: centred in the counts' panel,
    # between the players and the servers, whatever their numbers' widths;
    # menu_functions.c's lobby_browser_update places it)
    f"{MT}/join_game/page_count_label": {"set": {"align": "center"}},
    # (Filters' rows set the network.browser_* settings, as Network Setup's
    # SERVER BROWSER does: menu_functions.c's filters_show and
    # "gamespy update filter settings". SHOW MISSING MAPS has a third value,
    # those a host shares: Map Sharing downloads them)
    f"{MT}/join_game/filters/empty_servers_spinner": {"set": {
        "string_list": None, "strings": "NO|YES", "setting": "network.browser_show_empty", "values": "false|true"}},
    f"{MT}/join_game/filters/full_servers_spinner": {"set": {
        "string_list": None, "strings": "NO|YES", "setting": "network.browser_show_full", "values": "false|true"}},
    f"{MT}/join_game/filters/game_type_spinner": {"set": {
        "string_list": None, "strings": "ANY|CTF|SLAYER|ODDBALL|KING|RACE", "setting": "network.browser_gametype",
        "values": "any|ctf|slayer|oddball|king|race"}},
    f"{MT}/join_game/filters/installed_maps_spinner": {"set": {
        "string_list": None, "strings": "NO|YES|IF DOWNLOADABLE", "setting": "network.browser_maps",
        "values": "no|yes|downloadable"}},
    # (the port's rows after them: the map kinds, the game mode, the hosts -
    # the source tab's setting - and favorites, BROWSER_FILTER_ROWS; the help
    # under them all)
    f"{MT}/join_game/filters/filters_options_menu": {"insert_before": {f"{MT}/join_game/filters/filters_button_bar": [
        f'<child widget="{MT}/join_game/filters/op_{key}" x="64" '
        f'y="{BROWSER_FILTER_TOP + BROWSER_FILTER_STEP * (len(BROWSER_FILTER_PC_ROWS) + index)}"/>'
        for index, (key, *_) in enumerate(BROWSER_FILTER_ROWS)]}},
    f"{MT}/join_game/filters/filters_help": {"set": {"top": BROWSER_FILTER_HELP_TOP,
                                                     "height": 414 - BROWSER_FILTER_HELP_TOP}},
    f"{MT}/join_game/ticker_rules_info": {"set": {"text_y": 1}},
    # (Item Options' loadout and starting grenade rows, over its buttons:
    # menu_functions.c's gametype_option_help lays out those shown)
    "main_menu/settings_select/multiplayer_setup/item_options_edit/item_options_menu": {"insert_before": {
        "main_menu/settings_select/multiplayer_setup/item_options_edit/item_button_bar": [
            f'<child widget="main_menu/settings_select/multiplayer_setup/item_options_edit/op_map_weapons" x="54" y="163"/>',
            f'<child widget="main_menu/settings_select/multiplayer_setup/item_options_edit/op_loadout" x="54" y="193"/>',
            f'<child widget="main_menu/settings_select/multiplayer_setup/item_options_edit/op_primary_weapon" x="54" y="223"/>',
            f'<child widget="main_menu/settings_select/multiplayer_setup/item_options_edit/op_secondary_weapon" x="54" y="253"/>',
        ]}},
    # (Teamplay Options' voice chat and vote kick rows, over its buttons:
    # Server Setup's only, _teamplay_options_extras)
    f"{TEAMPLAY_EDIT}/teamplay_options_menu": {"insert_before": {
        f"{TEAMPLAY_EDIT}/teamplay_button_bar": [
            f'<child widget="{TEAMPLAY_EDIT}/op_{key}" x="54" y="{163 + TEAMPLAY_STEP * index}"/>'
            for index, (key, *_) in enumerate(TEAMPLAY_EXTRA_ROWS)]}},
    f"{TEAMPLAY_EDIT}/teamplay_options_help": {"set": {"top": TEAMPLAY_HELP_TOP,
                                                       "height": 414 - TEAMPLAY_HELP_TOP}},
    # (the PC's Vehicles row's Start opened Item Options)
    "main_menu/settings_select/multiplayer_setup/playlist_edit/playlist_edit_vehicles_list_item": {"handlers": [
        '<on event="a" open="main_menu/settings_select/multiplayer_setup/vehicle_options_edit/vehicle_options_screen"/>',
        '<on event="start" open="main_menu/settings_select/multiplayer_setup/vehicle_options_edit/vehicle_options_screen"/>',
        '<on event="left_mouse" run="mouse emit accept event"/>',
    ]},
    f"{MT}/join_game/join_game_screen": {"swap": {
        f"{MT}/join_game/join_game_items_list": f"{MT}/join_game/internet/join_game_items_list",
    }},
    # (Direct Link's clipboard button in the place of the PC version's
    # Refresh, and Refresh in Get List's: the Server Browser's only, which
    # asks the public games' hosts again; "swap" puts another widget in a
    # child's place)
    f"{MT}/join_game/join_game_button_bar": {"swap": {
        f"{MT}/join_game/join_game_button_refresh": f"{MT}/join_game/button_clipboard",
        f"{MT}/join_game/join_game_button_update": f"{MT}/join_game/join_game_button_refresh",
    },
        # (the Switch's and the PS5's: hints of the buttons in their place,
        # browser_hints; a touchscreen keeps the buttons. Not even the
        # clipboard's, which they hide (their link comes from the link page):
        # a bar with a button left in it keeps the focus from the rows, and A
        # pasted a link instead of joining the game chosen)
        "child_platforms": {f"{MT}/join_game/{button}": "desktop android web"
                            for button in ("join_game_button_refresh", "button_clipboard", "join_game_button_filters",
                                           "join_game_button_join")} | {"common_button_back": "desktop android web"}},
    # (Select Profile's buttons as hints on the Switch and the PS5,
    # PROFILE_HINTS; a touchscreen keeps them)
    f"{PROFILE}/profile_manager_button_bar": {"child_platforms": {
        f"{PROFILE}/{button}": "desktop android web"
        for button in ("profile_manager_button_new", "profile_manager_button_delete", "profile_manager_button_ok")}
        | {"common_button_back": "desktop android web"}},
    f"{PROFILE}/player_profile_manager_screen": {"children": [
        f'<child widget="{PROFILE}/{key}" x="{x}" y="{y}" platform="{platform}"/>'
        for key, x, y, platform in PROFILE_HINT_PLACES]},
}

# (AE) the COMMUNITY SERVICES screen, the first-run opt-in (_community_services)
COMMUNITY = "main_menu/community_services"
COMMUNITY_HEADER = f"{COMMUNITY}/header_community_services"

# The outer panel supplies the plasma behind these pictures and labels.
# The inset's translucent bitmap would dim a second rectangle inside it.
PREVIEW_CONTENT_WIDGETS = (
    "main_menu/campaign_select/load_level_right_item",
    "main_menu/gametype_select/gametype_right_item",
    f"{MT}/mp_map_select/mp_map_right_item",
    "main_menu/player_profiles_select/player_profile_right_item",
    f"{PE}/color_edit/color_right_item",
    "main_menu/solo_level_select/replay_level_right_item",
)
for preview in PREVIEW_CONTENT_WIDGETS:
    WIDGET_PATCHES.setdefault(preview, {}).setdefault("set", {})["bitmap"] = None

# the titles this port has that the PC version has not, set as its headers
# are (port/assets/menus/port_svg): bitmap name, text
TITLES = {
    # (Content Extended's Multiplayer screen, which says which of its modes
    # it hosts: menu_functions.c's "mp type screen update")
    "main_menu/multiplayer_type_select/header_standard": "STANDARD",
    "main_menu/multiplayer_type_select/header_firefight": "FIREFIGHT",
    "main_menu/multiplayer_type_select/header_forge": "FORGE",
    "main_menu/header_enter_name": "ENTER NAME",
    "main_menu/mods/header_mods": "MODS",
    # (the community services' first-run opt-in: _community_services)
    COMMUNITY_HEADER: "COMMUNITY SERVICES",
    "main_menu/map_manager/header_maps": "MAPS",
    "main_menu/social/header_social": "SOCIAL",
    "main_menu/theater/header_theater": "THEATER",
    f"{MT}/join_game/header_server_browser": "SERVER BROWSER",
    f"{MT}/join_game/header_direct_link": "DIRECT LINK",
    f"{MT}/join_game/header_password": "PASSWORD",
    f"{MT}/lobby/header_lobby": "GAME LOBBY",
    f"{MT}/coop/header_player_2": "PLAYER 2 PROFILE",
    f"{MT}/lobby/header_add_player": "ADD PLAYER",
    f"{PE}/gameplay/header_gameplay": "GAMEPLAY",
    "main_menu/difficulty_select/randomizer/header_randomizer": "RANDOMIZER",
    "main_menu/difficulty_select/skulls/header_skulls": "SKULLS",
}


def title_backdrop(width: float) -> str:
    """a header's dark backdrop, as the PC headers' redraws have it, for text
    width units wide (the text is set over it in OpenCE: ce_menus.py)"""
    return "\n".join([
        '<svg xmlns="http://www.w3.org/2000/svg" width="512" height="64" viewBox="0 0 512 64">',
        "  <defs>",
        # Blurring this dark blue in 8-bit linear RGB leaves visible bands around the title.
        '    <filter id="soft" color-interpolation-filters="sRGB" filterUnits="userSpaceOnUse" '
        'x="-60" y="-60" width="632" height="184">',
        '      <feGaussianBlur stdDeviation="14.23 13.06"/>', "    </filter>",
        '    <mask id="cut" maskUnits="userSpaceOnUse" x="0" y="0" width="512" height="64">',
        '      <rect width="512" height="59" fill="#fff"/>', "    </mask>", "  </defs>",
        '  <g mask="url(#cut)">',
        f'    <rect x="29.08" y="28.05" width="{width + 28:.2f}" height="40.95" fill="#021931" fill-opacity="0.893" '
        'filter="url(#soft)"/>',
        "  </g>", "</svg>", ""])


# the in-game pause menu's box, taller for the buttons this port adds
# (menu_tags.c's pause_patch: SETTINGS, and the host's END GAME): the
# pausebox5 redraw's rounded box (ui-svg-handmade/shell/bitmaps), drawn to
# hold each number of buttons, one frame each (the Xbox's 2-button box is
# 159 units high, and each button 35 more)
PAUSE_BOX_BUTTONS = [3, 4]
# the campaign pause box, tall enough for five rows (SETTINGS added) or six
# (network co-op's FRIENDLY FIRE too) at the PC version's pause menu's pitch
# (30) with the prompts still under the last row: the stock box is 159, and
# those rows need 36 and 66 more (menu_tags.c's pause_campaign_patch); the
# mission objectives' box beside it grows with it
PAUSE_BOX_EXTRA_HEIGHTS = [195, 225]


# the in-game join box's width (the pause box's: menu_tags.c's PAUSE_BOX_WIDTH)
INGAME_JOIN_WIDTH = 226


def pause_box_height(buttons: int) -> int:
    return 159 + (buttons - 2) * 35


def pause_box_svg(piece: str, height: int, header: bool = False) -> str:
    """a piece of the pause box (left cap, centre strip, right cap; 9-slice:
    the strip tiles across), height units high in its 256-high texture"""
    width = 4 if piece == "center" else 16
    lines = [f'<svg xmlns="http://www.w3.org/2000/svg" width="{width}" height="256" viewBox="0 0 {width} 256">']
    fill = "#0a2649"
    body_clip = ""
    if not header:
        # Keep the translucent footer clear of the body: blending two
        # 75%-opaque fills would make it nearly opaque and tint it blue.
        lines += [f'  <defs><clipPath id="body-area"><rect x="-16" y="0" width="48" height="{height - 28}"/></clipPath></defs>']
        body_clip = ' clip-path="url(#body-area)"'
    if height in PAUSE_BOX_EXTRA_HEIGHTS or height in map(pause_box_height, PAUSE_BOX_BUTTONS):
        # The stock campaign body fades from blue to dark navy at 75% opacity.
        # Scale it within the body, excluding the objective header or key footer.
        top, bottom = (29, height - 2) if header else (2, height - 28)
        lines += [f'  <defs><linearGradient id="body" gradientUnits="userSpaceOnUse" x1="0" y1="{top}" x2="0" y2="{bottom}">',
                  '    <stop offset="0" stop-color="#0a2649"/>',
                  '    <stop offset="1" stop-color="#050d1c"/>',
                  '  </linearGradient></defs>']
        fill = "url(#body)"
    if piece == "center":
        lines += [f'  <rect x="0" y="2" width="4" height="{height - 4}" fill="{fill}" fill-opacity="0.75"{body_clip}/>',
                  '  <rect x="0" y="0" width="4" height="2" fill="#2896ff"/>',
                  f'  <rect x="0" y="{height - 2}" width="4" height="2" fill="#2896ff"/>']
    else:
        bottom, corner = height - 1, height - 9.5
        cap = [f'    <path d="M9.5,1 H17 V{bottom} H9.5 A8.5,8.5 0 0 1 1,{corner} V9.5 A8.5,8.5 0 0 1 9.5,1 Z" '
               f'fill="{fill}" fill-opacity="0.75" fill-rule="evenodd"{body_clip}/>',
               f'    <path d="M17,1 H9.5 A8.5,8.5 0 0 0 1,9.5 V{corner} A8.5,8.5 0 0 0 9.5,{bottom} H17" fill="none" '
               'stroke="#2896ff" stroke-width="2"/>']
        lines += (['  <g transform="matrix(-1 0 0 1 16 0)">'] + cap + ['  </g>']) if piece == "right" else \
            [line[2:] for line in cap]
    # The stock objectives have a 28-unit header; the button key has a
    # 28-unit footer. Clip the black fill to the rounded panel interior.
    top = 2 if header else height - 28
    divider = 28 if header else height - 28
    if piece == "left":
        lines += [f'  <defs><clipPath id="strip"><rect x="2" y="2" width="{width + 16}" height="{height - 4}" rx="7.5"/></clipPath></defs>']
    if piece == "right":
        lines += [f'  <defs><clipPath id="strip"><rect x="-16" y="2" width="{width + 14}" height="{height - 4}" rx="7.5"/></clipPath></defs>']
    clip = ' clip-path="url(#strip)"' if piece != "center" else ""
    opacity = ' fill-opacity="0.75"' if not header else ""
    lines += [f'  <g{clip}>',
              f'    <rect x="0" y="{top}" width="{width}" height="26" fill="black"{opacity}/>',
              f'    <rect x="0" y="{divider}" width="{width}" height="0.75" fill="#2896ff"/>',
              '  </g>']
    lines += ["</svg>", ""]
    return "\n".join(lines)


# where the PC headers' text is (units of their 512x64), and its colour
TITLE_LEFT, TITLE_TOP, TITLE_CAP = 30.68, 33.5, 21.5
TITLE_COLOR = (0x29, 0x95, 0xFD, 255)


def _header(name: str, bitmap: str, platform=None, *, title=None) -> list:
    fields = [("controller", 1), ("left", 35), ("top", 11), ("width", 363), ("height", 59)]
    if title is None:
        fields.append(("bitmap", bitmap))
    else:
        fields += [("type", "text"), ("text", title), ("font", "ui\\large_ui"), ("color", "#FFFFFFFF"),
                   ("text_x", 13), ("text_y", 16)]
    return _widget(name, fields + [("platform", platform)], [])


# a text field's B and Back do nothing of their own (the engine would go
# back from the field): its screen's (SCREEN_BACK) cancel the edit, else
# leave
FIELD_BACK = ['<on event="b"/>', '<on event="back"/>']
SCREEN_BACK = ['<on event="b" run="gamespy back handler"/>', '<on event="back" run="gamespy back handler"/>']


def _value_row(base: str, key: str, label_index: int, run: str) -> list:
    """a row of a label and a value the player sets (A edits it)"""
    lines = _widget(f"{base}/op_{key}", [("width", 512), ("height", 28), ("flags", "pass_unhandled_to_focused_child"),
                                         ("bitmap", "bitmaps/option_bkds"), ("color", "#FF2896FF")],
                    [f'<on event="a" run="{run}"/>', f'<on event="start" run="{run}"/>', *FIELD_BACK,
                     '<on event="left_mouse" run="mouse emit accept event"/>',
                     f'<child widget="{base}/{key}_label"/>', f'<child widget="{base}/{key}_value" x="230" y="1"/>'])
    lines += _widget(f"{base}/{key}_label", [("type", "text"), ("controller", 1), ("width", 230), ("height", 22),
                                             ("string_list", f"{base}/labels"), ("string_index", label_index or None),
                                             ("font", "ui\\large_ui"), ("color", "#FF2896FF"), ("text_x", 13),
                                             ("text_y", 4)], [])
    lines += _widget(f"{base}/{key}_value", [("type", "text"), ("controller", 1), ("width", 280), ("height", 22),
                                             ("font", "ui\\small_ui"), ("color", "#FF2896FF"), ("align", "center"),
                                             ("text_y", 5), ("text_flags", "no_focus_test")], [])
    return lines


# the server browser's messages in menu_functions.c's _browser_word_* order
BROWSER_WORDS = [
    # (a join, as it goes: p2p_join_progress)
    "Asking the brokers for the host...", "The host answered: connecting (UDP hole punching)...",
    "Connected: joining the game...",
    "The host did not answer (offline, or its listing is stale)",
    "No route to the host: a forwarded port on either side helps",
    "The host refused: full", "The host refused: closed", "The host refused: banned",
    "The host refused: wrong password", "The host refused: another version", "The host refused: its invite changed",
    "Strict NAT: turn on UPnP, or forward a port",
    # (the list's state)
    "Internet play is off (Settings)", "The server browser is off (network.public_lobby)",
    "Looking for public games...", "Games on a newer version (update the game to join them):",
    "No public games found", "No games match the filters",
    "No master server answered: showing player-hosted games only",
    "JOINING", "NEWER", "OLDER", "FAILED", "LIVE", "CLOSED",
    # (the error panel: nothing can be listed)
    "Internet play is off:\\nSettings > Network Setup",
    "Neither the master servers\\nnor the brokers answer:\\ncheck the connection",
    # (a refusal added later, last so that the others keep their places)
    "The host refused: your player name",
    # (and a dedicated server's VPN policy's: port/linux/game/network_link.c)
    "The host blocks VPNs: link Discord in Settings > Network Setup",
    "The host refused: it allows no VPNs",
    "The host refused your Discord link: link it again",
    "The host refused: your Discord account is too new",
    "The host refused: your Discord account is in the game",
    "The host blocks VPNs: link Discord with its master (Settings > Network Setup)",
    "The host refused: too many players from your address",
    # (the line while Refresh's pings come in)
    "Refreshing...",
    # (a Chupathingy game's line: whose host it is, or why it cannot be
    # joined: their hosts announce what their signed table gives them)
    "Chupathingy dedicated server", "Chupathingy game, hosted by a player",
    "Chupathingy game on an older network version: it cannot be joined from this build",
    "Chupathingy game on a newer network version: update to join it",
]


def _internet_browser() -> list:
    """The list shares its event handlers and dialogs with Direct Link and LAN.
    menu_lobby.c draws the rows. Their hit areas follow the screen width."""
    join = f"{MT}/join_game"
    base = f"{join}/internet"
    vertical = "pass_unhandled_to_focused_child up_down_tabs_children"
    horizontal = "pass_unhandled_to_focused_child left_right_tabs_items"
    lines = _widget(f"{base}/server_browser_screen", [
        ("width", 640), ("height", 480), ("flags", "pass_unhandled_to_focused_child"),
        ("bitmap", "bitmaps/gradient_big")], [
        '<on event="created" run="gamespy screen init"/>',
        '<on event="deleted" run="gamespy screen dispose"/>',
        '<on event="b" run="gamespy back handler"/>',
        '<on event="back" run="gamespy back handler"/>',
        f'<child widget="{join}/header_join_game" y="-21"/>',
        f'<child widget="{base}/join_game_items_list"/>',
        f'<child widget="{join}/gamespy_error_fullscreen"/>',
        f'<child widget="{join}/filters/filters_screen"/>'])
    lines += _widget(f"{base}/join_game_items_list", [
        ("type", "column_list"), ("width", 640), ("height", 480), ("flags", vertical)], [
        '<data input="gamespy screen update"/>',
        # (the west face button - X, a Switch's Y, a PS5's Square - opens
        # the filters, the shoulders change the source tab, whatever has the
        # focus: menu_functions.c's browser_shortcut)
        '<on event="x" run="port browser filters"/>',
        '<on event="white" run="port browser mode previous"/>', '<on event="black" run="port browser mode next"/>',
        f'<child widget="{base}/browser_surface"/>',
        f'<child widget="{base}/join_game_header" y="65"/>',
        *[f'<child widget="{base}/server_item_{row + 1}" y="{92 + 251 * row // 15}"/>' for row in range(15)],
        f'<child widget="{base}/browser_navigation" y="343"/>',
        f'<child widget="{base}/join_game_button_bar" y="450"/>'])
    lines += _widget(f"{base}/browser_surface", [("type", "text"), ("controller", 1), ("width", 640),
                                                ("height", 480), ("font", "ui\\small_ui"),
                                                ("text_flags", "no_focus_test")], [])
    mouse = '<on event="left_mouse" run="mouse emit accept event"/>'
    for row in range(15):
        height = 251 * (row + 1) // 15 - 251 * row // 15
        lines += _widget(f"{base}/server_item_{row + 1}", [("width", 596), ("height", height)], [
            '<on event="a" run="gamespy select item"/>', '<on event="start" run="gamespy select item"/>',
            mouse, '<on event="double_click" run="gamespy select item"/>',
            '<on event="y" run="port browser favourite"/>',
            '<on event="left right stick_left stick_right" run="port browser page"/>'])
    headers = ("server_name", "map", "type", "players", "bots", "ping")
    navigation = ("source_prev", "source_next", "page_prev", "page_next")
    for bar, height, children in (("join_game_header", 27, headers), ("browser_navigation", 28, navigation)):
        lines += _widget(f"{base}/{bar}", [("type", "column_list"), ("width", 640), ("height", height),
                                         ("flags", horizontal)],
                         [f'<child widget="{base}/browser_{name}"/>' for name in children])
        for name in children:
            run = "gamespy select header" if children == headers else "port browser page"
            lines += _widget(f"{base}/browser_{name}", [("width", 32), ("height", height)],
                             [f'<on event="a" run="{run}"/>', f'<on event="start" run="{run}"/>', mouse])
    buttons = ("refresh", "filters", "join", "back")
    lines += _widget(f"{base}/join_game_button_bar", [("type", "column_list"), ("width", 640),
                                                    ("height", 28), ("flags", horizontal)],
                     [f'<child widget="{join}/button_clipboard" y="2"/>',
                      *[f'<child widget="{base}/button_{key}" y="2"/>' for key in buttons]])
    for key, label in zip(buttons, ("REFRESH", "FILTERS", "JOIN GAME", "BACK")):
        run = "mouse emit back event" if key == "back" else "gamespy select button"
        lines += _widget(f"{base}/button_{key}", [("type", "text"), ("width", 128), ("height", 24),
                                                  ("flags", "nifty_fx"), ("bitmap", "bitmaps/text_button_background"),
                                                  ("text", label), ("font", "ui\\small_ui"), ("color", "#FFFFFFFF"),
                                                  ("align", "center"), ("text_y", 2)],
                         [f'<on event="a" run="{run}"/>', f'<on event="start" run="{run}"/>', mouse])
    return lines


def _join_game_extras() -> list:
    """the browser's added titles, Direct Link's clipboard button, the
    password screen, and the browser's words"""
    base = f"{MT}/join_game"
    lines = _password_screen() + _lan_direct_screen() + _internet_browser()
    lines += _strings(f"{base}/browser_words", BROWSER_WORDS)
    # (the error panel's words, in a box as the error box: its own text is
    # the game's error messages')
    lines += _widget(f"{base}/error_words", [("type", "text"), ("controller", 1), ("width", 280), ("height", 159),
                                             ("bitmap", "bitmaps/alert_bkd"), ("font", "ui\\large_ui"),
                                             ("color", "#FF2896FF"), ("text_x", 9),
                                             ("text_y", 35), ("text_flags", "no_focus_test")], [])
    # (the Switch's and the PS5's button bar: what each button does, the
    # server browser's or LAN's and Direct Link's, browser_initialize showing
    # the mode's)
    # (a hint a widget, its picture first: the menus' text draws a picture
    # amid centred words out of its place. The shoulders by name, the
    # menus' pictures of them the Xbox's black and white)
    for key, text in BROWSER_HINTS:
        lines += _widget(f"{base}/{key}", [("type", "text"), ("controller", 1), ("width", 128), ("height", 22),
                                          ("text", text), ("font", "ui\\small_ui"), ("color", "#FFFFFFFF"),
                                          ("text_flags", "no_focus_test")], [])
    for key, bitmap in BROWSER_HINT_PICTURES:
        lines += _widget(f"{base}/{key}", [("width", 14), ("height", 14), ("bitmap", bitmap)], [])
    lines += _header(f"{base}/header_server_browser", f"{base}/header_server_browser")
    lines += _header(f"{base}/header_direct_link", f"{base}/header_direct_link")
    lines += _strings(f"{base}/direct_button_words", ["PASTE LINK", "CONNECT BY IP"])
    lines += _widget(f"{base}/button_clipboard", [("type", "text"), ("width", 128), ("height", 24),
                                                  ("flags", "nifty_fx"), ("bitmap", "bitmaps/text_button_background"),
                                                  ("string_list", f"{base}/direct_button_words"), ("font", "ui\\small_ui"),
                                                  ("color", "#FFFFFFFF"), ("align", "center"), ("text_y", 2)],
                     ['<on event="a" run="direct ip connect go"/>', '<on event="start" run="direct ip connect go"/>',
                      '<on event="left_mouse" run="mouse emit accept event"/>'])
    # (the Filters' rows of the port's, as the PC version's are: a label,
    # then a spinner of the setting, BROWSER_FILTER_ROWS)
    for key, label, strings, setting, values, _ in BROWSER_FILTER_ROWS:
        row = f"{base}/filters/op_{key}"
        lines += _widget(row, [("width", 512), ("height", 28), ("flags", "pass_unhandled_to_focused_child"),
                               ("bitmap", "bitmaps/option_bkds"), ("color", "#FF2896FF")],
                         [f'<child widget="{row}_label"/>', f'<child widget="{row}_spinner" x="300" y="1"/>'])
        lines += _widget(f"{row}_label", [("type", "text"), ("width", 300), ("height", 22), ("text", label),
                                          ("font", "ui\\large_ui"), ("color", "#FF2896FF"), ("text_x", 13),
                                          ("text_y", 4)], [])
        lines += _widget(f"{row}_spinner", [("type", "spinner"), ("left", 3), ("top", 2), ("width", 187),
                                            ("height", 20),
                                            ("flags", "pass_unhandled_to_focused_child left_right_tabs_items"),
                                            ("font", "ui\\large_ui"), ("color", "#FF2896FF"), ("align", "center"),
                                            ("list_flags", "items_from_strings"),
                                            ("header_bitmap", "bitmaps/arrow_sm_left"),
                                            ("footer_bitmap", "bitmaps/arrow_sm_right"),
                                            ("header_bounds", "7 -6 19 0"), ("footer_bounds", "7 190 19 196"),
                                            ("strings", strings), ("setting", setting), ("values", values)],
                         ['<on event="left_mouse" run="mouse spinner 1wide click"/>'])
    return lines


LAN_DIRECT_BACKGROUND = "join_game/lan_direct_background"
LAN_DIRECT_PANEL_WIDTH = 300
LAN_DIRECT_PANEL_HEIGHT = 160


def lan_direct_background_svg() -> str:
    """The alert box's frame, drawn wide enough for the two stock buttons."""
    w, h = LAN_DIRECT_PANEL_WIDTH, LAN_DIRECT_PANEL_HEIGHT
    return f'''<svg xmlns="http://www.w3.org/2000/svg" width="{w}" height="{h}" viewBox="0 0 {w} {h}">
  <defs>
    <linearGradient id="panel" gradientUnits="userSpaceOnUse" x1="0" y1="29" x2="0" y2="131">
      <stop stop-color="#000"/>
      <stop stop-color="#0a2446"/>
      <stop offset="1" stop-color="#050d1c"/>
      <stop offset="1" stop-color="#000"/>
    </linearGradient>
  </defs>
  <rect x="1" y="1" width="{w - 2}" height="{h - 2}" rx="9"
        fill="url(#panel)" fill-opacity="0.75" stroke="#2896ff" stroke-width="2"/>
  <path d="M2 28.5H{w - 2}M2 131.5H{w - 2}" stroke="#2896ff" stroke-opacity="0.75"/>
</svg>
'''


def _lan_direct_screen() -> list:
    base = f"{MT}/join_game"
    width, height = LAN_DIRECT_PANEL_WIDTH, LAN_DIRECT_PANEL_HEIGHT
    lines = [f'<bitmap name="{LAN_DIRECT_BACKGROUND}">',
             f'<frame png="ce/port/{LAN_DIRECT_BACKGROUND}__0.png" width="{width}" height="{height}"/>', '</bitmap>']
    lines += _widget(f"{base}/lan_direct_screen", [
        ("width", 640), ("height", 480), ("flags", "pass_unhandled_to_focused_child"),
        ("bitmap", "bitmaps/gradient_big"),
    ], ['<on event="created" run="port lan direct init"/>',
        '<on event="deleted" run="port lan direct dispose"/>',
        '<on event="b" back="true"/>', '<on event="back" back="true"/>',
        f'<child widget="{base}/lan_direct_panel" x="{(640 - width) // 2}" y="{(480 - height) // 2}"/>'])
    lines += _widget(f"{base}/lan_direct_panel", [
        ("type", "column_list"), ("width", width), ("height", height),
        ("flags", "pass_unhandled_to_focused_child up_down_tabs_children"), ("bitmap", LAN_DIRECT_BACKGROUND),
    ], [f'<child widget="{base}/lan_direct_ip" x="22" y="40"/>',
        f'<child widget="{base}/lan_direct_buttons" x="14" y="101"/>',
        f'<child widget="{base}/lan_direct_title" x="22" y="9"/>',
        f'<child widget="{base}/lan_direct_status" x="22" y="73"/>'])
    for key, width, height, font, text in (("ip", 256, 28, "large_ui", None),
                                           ("title", 256, 24, "large_ui", "CONNECT BY IP"),
                                           ("status", 256, 24, "small_ui", None),
                                           ("connect", 128, 24, "small_ui", "CONNECT"),
                                           ("cancel", 128, 24, "small_ui", "CANCEL")):
        attrs = [("type", "text"), ("width", width), ("height", height), ("font", f"ui\\{font}"),
                 ("text", text)]
        # Left-align the address so adding and removing the caret does not move it.
        attrs += [("text_x", 12)] if key == "ip" else [("align", "center")]
        events = []
        if key in ("ip", "connect", "cancel"):
            action = 'back="true"' if key == "cancel" else 'run="port lan direct submit"'
            events = [f'<on event="a" {action}/>', f'<on event="start" {action}/>']
            if key != "ip":
                events += ['<on event="left_mouse" run="mouse emit accept event"/>']
            attrs += [("bitmap", "bitmaps/text_button_background" if key != "ip" else "bitmaps/option_bkds_sm"),
                      ("color", "#FFFFFFFF"), ("text_y", 3)]
        else:
            attrs += [("color", "#FF2896FF"), ("text_flags", "no_focus_test")]
        lines += _widget(f"{base}/lan_direct_{key}", attrs, events)
    lines += _widget(f"{base}/lan_direct_buttons", [
        ("type", "column_list"), ("width", 272), ("height", 24),
        ("flags", "pass_unhandled_to_focused_child left_right_tabs_items"),
    ], [f'<child widget="{base}/lan_direct_connect"/>', f'<child widget="{base}/lan_direct_cancel" x="144"/>'])
    return lines


def _password_screen() -> list:
    """the server browser's password screen: a game with a password chosen
    (menu_functions.c's lobby_browser_select), its password typed (shown as
    stars), JOIN GAME joins it if it is the game's; else its help says so"""
    base = f"{MT}/join_game/password"
    spec = {"screen": "password_screen", "spacing": 28, "help_top": 120,
            "header": ("header_password", f"{MT}/join_game/header_password")}
    extra = _value_row(base, "password", 0, "port password edit")
    extra += _button(f"{base}/button_defaults", 3, [])
    extra += _widget(f"{base}/button_ok", [("type", "text"), ("width", 128), ("height", 24),
                                           ("bitmap", "bitmaps/text_button_background"), ("text", "JOIN GAME"),
                                           ("font", "ui\\small_ui"), ("color", "#FFFFFFFF"), ("align", "center"),
                                           ("text_y", 2)],
                     ['<on event="a" run="port password join"/>', '<on event="start" run="port password join"/>',
                      '<on event="left_mouse" run="mouse emit accept event"/>'])
    extra += _strings(f"{base}/labels", ["PASSWORD:"])
    # (by its state: menu_functions.c's password_screen_update)
    extra += _strings(f"{base}/help_strings", [
        "",
        "This game has a password. Type it, then press\\nEnter to join.",
        "That is not the game's password. Try again.",
        "Could not join the game.",
    ])
    lines = _screen(base, spec, [(f"{base}/op_password", None)], ["port password update"],
                    ['<on event="created" run="port password init"/>'], extra)
    # (no Defaults: the bar is JOIN GAME and CANCEL; B goes back at once,
    # even while typing, which the screen starts with)
    lines = [line.replace(f'<child widget="{base}/button_defaults" y="1"/>', "") for line in lines]
    lines = [line.replace('<on event="b" back="true"/>', '<on event="b" run="port password back"/>')
             .replace('<on event="back" back="true"/>', '<on event="back" run="port password back"/>')
             for line in lines]
    return lines


def _server_settings() -> list:
    """Create Game's server settings (in the PC version's place): the game's
    name, the most players (up to the port's 128), its invite link, and
    whether the server browser lists it (PUBLIC or PRIVATE: an internet
    game's)"""
    base = f"{MT}/server_settings"
    # (the hub's few rows, and its sections' (eight at most), well apart, the
    # help lower: menu_functions.c's SERVER_SETTINGS_ROW_SPACING packs them)
    spec = {"screen": "server_settings_screen", "spacing": SERVER_SETTINGS_ROW_SPACING, "help_top": 366,
            "header": ("header_server_settings", f"{base}/header_server_settings")}
    rows, extra = [], []
    extra += _value_row(base, "server_name", 0, "ss edit server name")
    rows.append((f"{base}/op_server_name", None))
    extra += _widget(f"{base}/op_max_players", [("width", 512), ("height", 28),
                                                ("flags", "pass_unhandled_to_focused_child"),
                                                ("bitmap", "bitmaps/option_bkds"), ("color", "#FF2896FF")],
                     [f'<child widget="{base}/max_players_label"/>',
                      f'<child widget="{base}/max_players_spinner" x="320" y="1"/>'])
    extra += _widget(f"{base}/max_players_label", [("type", "text"), ("controller", 1), ("width", 300),
                                                   ("height", 22), ("string_list", f"{base}/labels"),
                                                   ("string_index", 1), ("font", "ui\\large_ui"),
                                                   ("color", "#FF2896FF"), ("text_x", 13), ("text_y", 4)], [])
    extra += _widget(f"{base}/max_players_spinner",
                     [("type", "spinner"), ("left", 3), ("top", 2), ("width", 147), ("height", 20),
                      ("flags", "pass_unhandled_to_focused_child left_right_tabs_items"),
                      ("strings", "|".join(str(count) for count in MAXIMUM_PLAYERS)), ("font", "ui\\large_ui"),
                      ("color", "#FF2896FF"), ("align", "center"), ("text_y", 1),
                      ("header_bitmap", "bitmaps/arrow_sm_left"), ("footer_bitmap", "bitmaps/arrow_sm_right"),
                      ("header_bounds", "7 -6 19 0"), ("footer_bounds", "7 150 19 156")], [])
    rows.append((f"{base}/op_max_players", None))
    extra += _value_row(base, "invite", 2, "ss copy invite")
    rows.append((f"{base}/op_invite", None))
    # (PUBLIC or PRIVATE: menu_functions.c's server_settings_update)
    extra += _widget(f"{base}/op_listing", [("width", 512), ("height", 28),
                                            ("flags", "pass_unhandled_to_focused_child"),
                                            ("bitmap", "bitmaps/option_bkds"), ("color", "#FF2896FF")],
                     [f'<child widget="{base}/listing_label"/>',
                      f'<child widget="{base}/listing_spinner" x="320" y="1"/>'])
    extra += _widget(f"{base}/listing_label", [("type", "text"), ("controller", 1), ("width", 300),
                                               ("height", 22), ("string_list", f"{base}/labels"),
                                               ("string_index", 9), ("font", "ui\\large_ui"),
                                               ("color", "#FF2896FF"), ("text_x", 13), ("text_y", 4)], [])
    extra += _widget(f"{base}/listing_spinner",
                     [("type", "spinner"), ("left", 3), ("top", 2), ("width", 147), ("height", 20),
                      ("flags", "pass_unhandled_to_focused_child left_right_tabs_items"),
                      ("strings", "PUBLIC|PRIVATE"), ("font", "ui\\large_ui"),
                      ("color", "#FF2896FF"), ("align", "center"), ("text_y", 1),
                      ("header_bitmap", "bitmaps/arrow_sm_left"), ("footer_bitmap", "bitmaps/arrow_sm_right"),
                      ("header_bounds", "7 -6 19 0"), ("footer_bounds", "7 150 19 156")],
                     ['<on event="left_mouse" run="mouse spinner 1wide click"/>'])
    rows.append((f"{base}/op_listing", None))
    # PASSWORD (a public internet game's: menu_functions.c's server_settings_update),
    # which players from the server browser must type
    extra += _value_row(base, "password", 10 + len(COOP_SETUP_SCREENS), "ss edit server password")
    rows.append((f"{base}/op_password", None))
    # MAP SHARING (map_share.c), a screen of its own as co-op's options are,
    # for any game: SETUP_OPTIONS_PLACE below it
    key, _, _, _ = MAP_SHARE_SETUP
    target = f"{base}/{key}/{key}_screen"
    extra += _widget(f"{base}/op_{key}", [("width", 512), ("height", 28),
                                         ("flags", "pass_unhandled_to_focused_child"),
                                         ("bitmap", "bitmaps/option_bkds"), ("color", "#FF2896FF")],
                     [f'<on event="a" open="{target}"/>', f'<on event="start" open="{target}"/>',
                      '<on event="left_mouse" run="mouse emit accept event"/>',
                      f'<child widget="{base}/{key}_label"/>'])
    extra += _widget(f"{base}/{key}_label", [("type", "text"), ("controller", 1), ("width", 300), ("height", 22),
                                             ("string_list", f"{base}/labels"),
                                             ("string_index", 11 + len(COOP_SETUP_SCREENS)),
                                             ("font", "ui\\large_ui"), ("color", "#FF2896FF"), ("text_x", 13),
                                             ("text_y", 4)], [])
    rows.append((f"{base}/op_{key}", None, SETUP_OPTIONS_PLACE - 1))
    # BOTS (any hosted game's: bots.c), in MAP SHARING's place (BOTS_SETUP)
    # in a LOCAL game, under it otherwise (the rows packed); its value what
    # the screen chose: "4, DISTRIBUTED, EVEN", or OFF
    # (menu_functions.c's server_settings_update), as the gametype's rows'
    key = BOTS_SETUP[0]
    target = f"{base}/{key}/{key}_screen"
    extra += _widget(f"{base}/op_{key}", [("width", 512), ("height", 28),
                                         ("flags", "pass_unhandled_to_focused_child"),
                                         ("bitmap", "bitmaps/option_bkds"), ("color", "#FF2896FF")],
                     [f'<on event="a" open="{target}"/>', f'<on event="start" open="{target}"/>',
                      '<on event="left_mouse" run="mouse emit accept event"/>',
                      f'<child widget="{base}/{key}_label"/>', f'<child widget="{base}/{key}_value" x="230" y="1"/>'])
    extra += _widget(f"{base}/{key}_value", [("type", "text"), ("controller", 1), ("width", 280), ("height", 22),
                                             ("font", "ui\\small_ui"), ("color", "#FF2896FF"), ("align", "center"),
                                             ("text_y", 5), ("text_flags", "no_focus_test")], [])
    extra += _widget(f"{base}/{key}_label", [("type", "text"), ("controller", 1), ("width", 230), ("height", 22),
                                             ("string_list", f"{base}/labels"),
                                             ("string_index", 12 + len(COOP_SETUP_SCREENS) +
                                              len(CAMPAIGN_SETUP_SCREENS)),
                                             ("font", "ui\\large_ui"), ("color", "#FF2896FF"), ("text_x", 13),
                                             ("text_y", 4)], [])
    rows.append((f"{base}/op_{key}", None, SETUP_OPTIONS_PLACE - 1))
    # (BOTS' row above; TAG PROFILE's, after the gametype's rows, is below)
    # co-op's options, in the place of the gametype's rows, which co-op hides
    # as multiplayer hides co-op's (menu_functions.c's server_settings_update):
    # rows opening their screens, as the gametype's options' do
    # (_setup_option_screen; COOP_SETUP_SCREENS)
    for index, (key, title, _, _) in enumerate(COOP_SETUP_SCREENS):
        target = f"{base}/{key}/{key}_screen"
        extra += _widget(f"{base}/op_{key}", [("width", 512), ("height", 28),
                                             ("flags", "pass_unhandled_to_focused_child"),
                                             ("bitmap", "bitmaps/option_bkds"), ("color", "#FF2896FF")],
                         [f'<on event="a" open="{target}"/>', f'<on event="start" open="{target}"/>',
                          '<on event="left_mouse" run="mouse emit accept event"/>',
                          f'<child widget="{base}/{key}_label"/>'])
        extra += _widget(f"{base}/{key}_label", [("type", "text"), ("controller", 1), ("width", 300), ("height", 22),
                                                 ("string_list", f"{base}/labels"), ("string_index", 10 + index),
                                                 ("font", "ui\\large_ui"), ("color", "#FF2896FF"), ("text_x", 13),
                                                 ("text_y", 4)], [])
        rows.append((f"{base}/op_{key}", None, SETUP_OPTIONS_PLACE + index))
    # the campaign's own screens, after co-op's options (shown with the
    # randomizer or the skulls on, for a campaign map: menu_functions.c's
    # server_settings_update): rows that open the screens a level's
    # difficulty opens, whose OK comes back here (CAMPAIGN_SETUP_SCREENS)
    for index, (key, _, _) in enumerate(CAMPAIGN_SETUP_SCREENS):
        extra += _widget(f"{base}/op_{key}", [("width", 512), ("height", 28),
                                             ("flags", "pass_unhandled_to_focused_child"),
                                             ("bitmap", "bitmaps/option_bkds"), ("color", "#FF2896FF")],
                         [f'<on event="a" run="ss {key}"/>', f'<on event="start" run="ss {key}"/>',
                          '<on event="left_mouse" run="mouse emit accept event"/>',
                          f'<child widget="{base}/{key}_label"/>'])
        extra += _widget(f"{base}/{key}_label", [("type", "text"), ("controller", 1), ("width", 300), ("height", 22),
                                                 ("string_list", f"{base}/labels"),
                                                 ("string_index", 12 + len(COOP_SETUP_SCREENS) + index),
                                                 ("font", "ui\\large_ui"), ("color", "#FF2896FF"), ("text_x", 13),
                                                 ("text_y", 4)], [])
        rows.append((f"{base}/op_{key}", None, SETUP_OPTIONS_PLACE + len(COOP_SETUP_SCREENS) + index))
    # the gametype's options for this game (the gametype editor's screens,
    # editing a copy of the gametype chosen: "port setup edit")
    for index, (key, screen) in enumerate(SETUP_OPTION_SCREENS):
        target = f"main_menu/settings_select/multiplayer_setup/{screen}"
        extra += _widget(f"{base}/op_{key}", [("width", 512), ("height", 28),
                                             ("flags", "pass_unhandled_to_focused_child"),
                                             ("bitmap", "bitmaps/option_bkds"), ("color", "#FF2896FF")],
                         [f'<on event="a" run="port setup edit" open="{target}"/>',
                          f'<on event="start" run="port setup edit" open="{target}"/>',
                          '<on event="left_mouse" run="mouse emit accept event"/>',
                          f'<child widget="{base}/{key}_label"/>', f'<child widget="{base}/{key}_value" x="230" y="1"/>'])
        extra += _widget(f"{base}/{key}_label", [("type", "text"), ("controller", 1), ("width", 230), ("height", 22),
                                                 ("string_list", f"{base}/labels"), ("string_index", 3 + index),
                                                 ("font", "ui\\large_ui"), ("color", "#FF2896FF"), ("text_x", 13),
                                                 ("text_y", 4)], [])
        extra += _widget(f"{base}/{key}_value", [("type", "text"), ("controller", 1), ("width", 280), ("height", 22),
                                                 ("font", "ui\\small_ui"), ("color", "#FF2896FF"), ("align", "center"),
                                                 ("text_y", 5), ("text_flags", "no_focus_test")], [])
        rows.append((f"{base}/op_{key}", None, SETUP_OPTIONS_PLACE + index))
    # FLOODFECTION SETTINGS, a Floodfection game's, in ITEM OPTIONS' place
    # (its loadout is the Spartans'): menu_functions.c's server_settings_update
    # shows the one or the other
    target = f"{FLOOD_EDIT}/floodfection_screen"
    extra += _widget(f"{base}/op_floodfection_options", [("width", 512), ("height", 28),
                                                        ("flags", "pass_unhandled_to_focused_child"),
                                                        ("bitmap", "bitmaps/option_bkds"), ("color", "#FF2896FF")],
                     [f'<on event="a" run="port setup edit" open="{target}"/>',
                      f'<on event="start" run="port setup edit" open="{target}"/>',
                      '<on event="left_mouse" run="mouse emit accept event"/>',
                      f'<child widget="{base}/floodfection_options_label"/>'])
    extra += _widget(f"{base}/floodfection_options_label",
                     [("type", "text"), ("controller", 1), ("width", 300), ("height", 22),
                      ("string_list", f"{base}/labels"),
                      ("string_index", 14 + len(COOP_SETUP_SCREENS) + len(CAMPAIGN_SETUP_SCREENS)),
                      ("font", "ui\\large_ui"), ("color", "#FF2896FF"), ("text_x", 13), ("text_y", 4)], [])
    # (after ITEM OPTIONS in the list, for up and down)
    rows.insert(rows.index((f"{base}/op_item_options", None, SETUP_OPTIONS_PLACE + 2)) + 1,
                (f"{base}/op_floodfection_options", None, SETUP_OPTIONS_PLACE + 2))
    # TAG PROFILE (a multiplayer game's on the game's own maps, after its
    # TAG PROFILE screen: _tag_profile_screen), last: the Tag Injector's
    # multiplayer profile the game plays, or NONE, which the game keeps (who
    # sees it is chosen there, not changed under its players); A goes back
    # to the screen. menu_functions.c's server_settings_update shows it and
    # packs the rows shown (TAG_PROFILE_SETUP)
    key = TAG_PROFILE_SETUP[0]
    extra += _widget(f"{base}/op_{key}", [("width", 512), ("height", 28),
                                         ("flags", "pass_unhandled_to_focused_child"),
                                         ("bitmap", "bitmaps/option_bkds"), ("color", "#FF2896FF")],
                     ['<on event="a" run="ss tag profile change"/>', '<on event="start" run="ss tag profile change"/>',
                      '<on event="left_mouse" run="mouse emit accept event"/>',
                      f'<child widget="{base}/{key}_label"/>', f'<child widget="{base}/{key}_value" x="230" y="1"/>'])
    extra += _widget(f"{base}/{key}_value", [("type", "text"), ("controller", 1), ("width", 280), ("height", 22),
                                             ("font", "ui\\small_ui"), ("color", "#FF2896FF"), ("align", "center"),
                                             ("text_y", 5), ("text_flags", "no_focus_test")], [])
    extra += _widget(f"{base}/{key}_label", [("type", "text"), ("controller", 1), ("width", 230), ("height", 22),
                                             ("string_list", f"{base}/labels"),
                                             ("string_index", 13 + len(COOP_SETUP_SCREENS) +
                                              len(CAMPAIGN_SETUP_SCREENS)),
                                             ("font", "ui\\large_ui"), ("color", "#FF2896FF"), ("text_x", 13),
                                             ("text_y", 4)], [])
    rows.append((f"{base}/op_{key}", None, SETUP_OPTIONS_PLACE + len(SETUP_OPTION_SCREENS)))
    # Firefight's SCALE WITH PLAYERS and SCORING (GAME SETTINGS', a Firefight
    # game's: menu_functions.c's server_settings_update, FF_PLAYER_SCALE_HELP
    # and SERVER_SCORING_HELP), their labels after the sections' (FLOODFECTION
    # SETTINGS' the last of the rows' own, then SERVER_SETUP_SECTIONS')
    firefight_label = 15 + len(COOP_SETUP_SCREENS) + len(CAMPAIGN_SETUP_SCREENS) + len(SERVER_SETUP_SECTIONS)
    for index, (key, _, choices, _) in enumerate(FIREFIGHT_SETUP_ROWS):
        if choices is None:
            run, target = FIREFIGHT_SETUP_RUNS[key]
            opening = f' open="{target}"' if target else ""
            extra += _widget(f"{base}/op_{key}", [("width", 512), ("height", 28),
                                                 ("flags", "pass_unhandled_to_focused_child"),
                                                 ("bitmap", "bitmaps/option_bkds"), ("color", "#FF2896FF")],
                             [f'<on event="a" run="{run}"{opening}/>', f'<on event="start" run="{run}"{opening}/>',
                              '<on event="left_mouse" run="mouse emit accept event"/>',
                              f'<child widget="{base}/{key}_label"/>',
                              f'<child widget="{base}/{key}_value" x="230" y="1"/>'])
            extra += _widget(f"{base}/{key}_value", [("type", "text"), ("controller", 1), ("width", 280), ("height", 22),
                                                     ("font", "ui\\small_ui"), ("color", "#FF2896FF"), ("align", "center"),
                                                     ("text_y", 5), ("text_flags", "no_focus_test")], [])
            extra += _widget(f"{base}/{key}_label", [("type", "text"), ("controller", 1), ("width", 230),
                                                     ("height", 22), ("string_list", f"{base}/labels"),
                                                     ("string_index", firefight_label + index), ("font", "ui\\large_ui"),
                                                     ("color", "#FF2896FF"), ("text_x", 13), ("text_y", 4)], [])
            rows.append((f"{base}/op_{key}", None))
            continue
        wide = key in FIREFIGHT_WIDE_SPINNERS
        spinner_width = 206 if wide else 147
        extra += _widget(f"{base}/op_{key}", [("width", 512), ("height", 28),
                                             ("flags", "pass_unhandled_to_focused_child"),
                                             ("bitmap", "bitmaps/option_bkds"), ("color", "#FF2896FF")],
                         [f'<child widget="{base}/{key}_label"/>',
                          f'<child widget="{base}/{key}_spinner" x="{300 if wide else 320}" y="1"/>'])
        extra += _widget(f"{base}/{key}_label", [("type", "text"), ("controller", 1), ("width", 300),
                                                 ("height", 22), ("string_list", f"{base}/labels"),
                                                 ("string_index", firefight_label + index), ("font", "ui\\large_ui"),
                                                 ("color", "#FF2896FF"), ("text_x", 13), ("text_y", 4)], [])
        extra += _widget(f"{base}/{key}_spinner",
                         [("type", "spinner"), ("left", 3), ("top", 2), ("width", spinner_width), ("height", 20),
                          ("flags", "pass_unhandled_to_focused_child left_right_tabs_items"),
                          ("strings", "|".join(choices)), ("font", "ui\\large_ui"),
                          ("color", "#FF2896FF"), ("align", "center"), ("text_y", 1),
                          ("header_bitmap", "bitmaps/arrow_sm_left"), ("footer_bitmap", "bitmaps/arrow_sm_right"),
                          ("header_bounds", "7 -6 19 0"),
                          ("footer_bounds", f"7 {spinner_width + 3} 19 {spinner_width + 9}")],
                         ['<on event="left_mouse" run="mouse spinner 1wide click"/>'])
        rows.append((f"{base}/op_{key}", None))
    extra += _button(f"{base}/button_defaults", 3, [])
    extra += _widget(f"{base}/button_ok", [("type", "text"), ("width", 128), ("height", 24),
                                           ("bitmap", "bitmaps/text_button_background"), ("text", "START GAME"),
                                           ("font", "ui\\small_ui"), ("color", "#FFFFFFFF"), ("align", "center"),
                                           ("text_y", 2)],
                     [f'<on event="a" run="ss start game" open="{MT}/lobby/lobby_screen"/>',
                      f'<on event="start" run="ss start game" open="{MT}/lobby/lobby_screen"/>',
                      '<on event="left_mouse" run="mouse emit accept event"/>'])
    labels = ["GAME NAME:", "MAXIMUM PLAYERS:", "INVITE LINK:", "GAME TYPE:",
              "PLAYER OPTIONS:", "ITEM OPTIONS:", "VEHICLE OPTIONS:", "INDICATOR OPTIONS:",
              "TEAMPLAY OPTIONS:", "LISTING:",
              *(f"{title}:" for _, title, _, _ in COOP_SETUP_SCREENS), "PASSWORD:",
              f"{MAP_SHARE_SETUP[1]}:",
              *(f"{title}:" for _, title, _ in CAMPAIGN_SETUP_SCREENS),
              f"{BOTS_SETUP[1]}:", f"{TAG_PROFILE_SETUP[1]}:", "FLOODFECTION SETTINGS:"]
    # (the sections' rows on the hub, after the rows' own: SERVER_SETUP_SECTIONS)
    section_label = len(labels)
    labels += [f"{title}:" for _, title, _, _ in SERVER_SETUP_SECTIONS]
    # (Firefight's rows', after them: FIREFIGHT_SETUP_ROWS)
    assert len(labels) == firefight_label
    labels += [f"{title}:" for _, title, _, _ in FIREFIGHT_SETUP_ROWS]
    # (OBJECTIVE SETTINGS', the last: OBJECTIVE_SETUP_SECTION)
    objective_label = len(labels)
    labels.append(f"{OBJECTIVE_SETUP_SECTION[1]}:")
    extra += _strings(f"{base}/labels", labels)
    help_strings = [
        "",
        "The name the game shows in the lists of games.\\nEnter changes it.",
        "The most players the game takes (up to 128).",
        "Players join this game by its invite link, or your\\nDiscord invite. Enter copies the link again.",
        "The gametype and its rules, for this game.",
        "Lives, health, shields and respawning, for this game.",
        "Weapons, grenades and starting equipment, for\\nthis game.",
        "Each team's vehicles and their respawn time, for\\nthis game.",
        "The motion tracker and nav points, for this game.",
        "Friendly fire and team balance, for this game.",
        # (LISTING's, by its choice; PUBLIC's with a publisher key is below)
        "Anyone can see and join your game: it is listed\\nfor everyone through the brokers.",
        "Only players with your invite link can join.",
        # (co-op's options' rows: COOP_SETUP_SCREENS)
        *(help_text for _, _, help_text, _ in COOP_SETUP_SCREENS),
        # (PASSWORD's)
        "Players from the Server Browser must type it to\\njoin (an invite link needs none). Enter sets it.",
        # (MAP SHARING's)
        MAP_SHARE_SETUP[2],
        # (the campaign's screens' rows: CAMPAIGN_SETUP_SCREENS)
        *(help_text for _, _, help_text in CAMPAIGN_SETUP_SCREENS),
        # (BOTS': BOTS_SETUP)
        BOTS_SETUP[2],
        # (LISTING's PUBLIC, on a machine with a publisher key: menu_functions.c's
        # server_settings_update)
        "Listed for everyone through the brokers, and on\\nthe master servers with your publisher key.",
        # (TAG PROFILE's: TAG_PROFILE_SETUP)
        TAG_PROFILE_SETUP[2],
        # (FLOODFECTION SETTINGS': menu_functions.c's FLOODFECTION_SETUP_HELP)
        "The Spartans' loadout and last stands, and the\\ninfected's forms, for this game.",
        # (the sections' rows on the hub: menu_functions.c's SERVER_SETUP_SECTION_HELP)
        *(help_text for _, _, help_text, _ in SERVER_SETUP_SECTIONS),
        # (Firefight's rows': menu_functions.c's FF_PLAYER_SCALE_HELP and
        # SERVER_SCORING_HELP)
        *(help_text for _, _, _, help_text in FIREFIGHT_SETUP_ROWS),
        # (OBJECTIVE SETTINGS': menu_functions.c's OBJECTIVE_SETTINGS_HELP)
        OBJECTIVE_SETUP_SECTION[2],
    ]
    extra += _strings(f"{base}/help_strings", help_strings)
    # the sections (SERVER_SETUP_SECTIONS): Server Setup itself is a hub of
    # GAME NAME, the sections' rows and BOTS, each section a screen of its
    # own with its rows, run by the same "server settings update" (which
    # packs the rows each screen shows: menu_functions.c's
    # server_settings_pack_rows), each its value a summary of it
    by_key = {row[0].rsplit("/", 1)[1][3:]: row for row in rows}
    hub_rows = [(f"{base}/op_server_name", None, 0)]
    section_lines = []
    for index, (key, title, _, members) in enumerate([*SERVER_SETUP_SECTIONS, OBJECTIVE_SETUP_SECTION]):
        target = f"{base}/{key}/{key}_screen"
        extra += _widget(f"{base}/op_{key}", [("width", 512), ("height", 28),
                                             ("flags", "pass_unhandled_to_focused_child"),
                                             ("bitmap", "bitmaps/option_bkds"), ("color", "#FF2896FF")],
                         [f'<on event="a" open="{target}"/>', f'<on event="start" open="{target}"/>',
                          '<on event="left_mouse" run="mouse emit accept event"/>',
                          f'<child widget="{base}/{key}_label"/>', f'<child widget="{base}/{key}_value" x="230" y="1"/>'])
        extra += _widget(f"{base}/{key}_label", [("type", "text"), ("controller", 1), ("width", 230), ("height", 22),
                                                 ("string_list", f"{base}/labels"),
                                                 ("string_index", objective_label if key == OBJECTIVE_SETUP_SECTION[0]
                                                  else section_label + index),
                                                 ("font", "ui\\large_ui"), ("color", "#FF2896FF"), ("text_x", 13),
                                                 ("text_y", 4)], [])
        extra += _widget(f"{base}/{key}_value", [("type", "text"), ("controller", 1), ("width", 280), ("height", 22),
                                                 ("font", "ui\\small_ui"), ("color", "#FF2896FF"), ("align", "center"),
                                                 ("text_y", 5), ("text_flags", "no_focus_test")], [])
        # (OBJECTIVE SETTINGS' place on the hub: after GAME SETTINGS, with
        # VEHICLES, HUB_FIREFIGHT_ROWS)
        if key != OBJECTIVE_SETUP_SECTION[0]:
            hub_rows.append((f"{base}/op_{key}", None, len(hub_rows)))
        # (BOTS after LOBBY SETTINGS, its own screen as before)
        if key == "lobby_settings":
            hub_rows.append((f"{base}/op_{BOTS_SETUP[0]}", None, len(hub_rows)))
        if key == "game_settings":
            for hub_key in HUB_FIREFIGHT_ROWS:
                hub_rows.append((f"{base}/op_{hub_key}", None, len(hub_rows)))
        section = f"{base}/{key}"
        section_spec = {"screen": f"{key}_screen", "spacing": SERVER_SETTINGS_ROW_SPACING, "help_top": 366,
                        "header": (f"header_{key}", f"{section}/header_{key}")}
        section_rows = [(by_key[member][0], by_key[member][1], place)
                        for place, member in enumerate(members)]
        section_extra = _strings(f"{section}/help_strings", help_strings)
        section_extra += _button(f"{section}/button_defaults", 3, [])
        section_extra += _text_button(f"{section}/button_ok", "OK", ['<on event="a" back="true"/>',
                                                                    '<on event="start" back="true"/>'])
        screen = _screen(section, section_spec, section_rows, ["server settings update"],
                         ['<on event="created" run="server settings init"/>'], section_extra)
        section_lines += [line.replace(f'<child widget="{section}/button_defaults" y="1"/>', "") for line in screen]
    lines = _screen(base, spec, hub_rows, ["server settings update"],
                    ['<on event="created" run="server settings init"/>'], extra)
    # (co-op's options' screens, map sharing's and the bots')
    for key, title, _, screen_rows in [*COOP_SETUP_SCREENS, MAP_SHARE_SETUP, BOTS_SETUP]:
        lines += _setup_option_screen(f"{base}/{key}", key, screen_rows, fit=True)
    # (Firefight's objectives': the set screen's helps end with the rows'
    # NOT ON THIS MAP, FF_OBJECTIVES_UNAVAILABLE)
    for key, title, _, screen_rows in FF_OBJECTIVES_SETUP_SCREENS:
        lines += _setup_option_screen(f"{base}/{key}", key, screen_rows, fit=True,
                                      extra_helps=FF_OBJECTIVES_UNAVAILABLE if key == "ff_set_objectives" else ())
    # (no Defaults: the bar is START and CANCEL; B cancels the name's edit
    # first)
    lines = [line.replace(f'<child widget="{base}/button_defaults" y="1"/>', "") for line in lines]
    lines = [line.replace('<on event="b" back="true"/>', SCREEN_BACK[0])
             .replace('<on event="back" back="true"/>', SCREEN_BACK[1]) for line in lines]
    return lines + section_lines


MAXIMUM_PLAYERS = [2, 4, 8, 12, 16, 24, 32, 48, 64, 96, 128]
# Server Setup's rows' spacing, its hub's and its sections' (menu_functions.c's
# SERVER_SETTINGS_ROW_SPACING, which packs those shown)
SERVER_SETTINGS_ROW_SPACING = 34
# CO-OP OPTIONS' amounts of PER PLAYER (network.coop_enemies, percentages)
# and STATIC MULTIPLIER (network.coop_enemies_multiplier), as menu_functions.c's
# gametype_options have their values
COOP_ENEMIES_PERCENTAGES = [25, 50, 100, 150, 200]
COOP_ENEMIES_MULTIPLIERS = [2, 4, 8, 16, 32]
# co-op's Server Setup options, in screens of their own as the gametype's
# are (its rows: _server_settings), each its key, its title, its row's help
# and its rows (as TEAMPLAY_ROWS: each spinner's key, label, words and the
# help of each of them; menu_functions.c's gametype_options give their
# settings' values)
COOP_SETUP_SCREENS = [
    ("coop_options", "CO-OP OPTIONS", "Team wipes, friendly fire, enemies, collisions and\\nthe campaign's scoring, for this game.", [
        ("coop_friendly_fire", "FRIENDLY FIRE:", ["OFF", "ON", "SHIELD ONLY", "EXPLOSIVES ONLY"], [
            "Players can not be hurt by weapons and explosives\\nfired by the other players.",
            "Players can be hurt by weapons or explosives\\nfired by the other players.",
            "Damage from the other players will only reduce\\nshields. Health will be unaffected.",
            "Players can be hurt by damage from explosives\\nfired by the other players.",
        ]),
        ("coop_extra_enemies", "EXTRA ENEMIES:", ["PER PLAYER", "STATIC MULTIPLIER", "NONE"], [
            "Enemy squads grow with the players: by the value of\\n'Per Player' for each player past the first.",
            "Enemy squads use 'Multiplier', however many players\\nthere are.",
            "Enemy squads are as the campaign has them.",
        ]),
        ("coop_extra_pickups", "EXTRA PICKUPS:", ["PER PLAYER", "STATIC MULTIPLIER", "NONE"], [
            "Pickups grow with the players: by the value of\\n'Per Player' for each player past the first.",
            "Pickups use 'Multiplier', up to eight times as many,\\nhowever many players there are.",
            "Pickups are as the campaign has them.",
        ]),
        ("coop_extra_vehicles", "EXTRA VEHICLES:", ["PER PLAYER", "STATIC MULTIPLIER", "NONE"], [
            "Vehicles respawn after a short drive. Each player past the first\\nadds two thirds of the 'Per Player' amount in extra vehicles.",
            "After a short drive, vehicles respawn with ('Multiplier' - 1) * 2/3\\nextra copies, rounded down, regardless of player count.",
            "Vehicles are as the campaign has them.",
        ]),
        ("coop_enemies_multiplier", "MULTIPLIER:", [f"{value}X" for value in COOP_ENEMIES_MULTIPLIERS],
         ["Static amounts for the options set to this mode.\\nPickups are capped at eight times as many."] * len(COOP_ENEMIES_MULTIPLIERS)),
        ("coop_enemies_per_player", "PER PLAYER:", [f"{value}%" for value in COOP_ENEMIES_PERCENTAGES],
         ["For each player past the first, options set to Per\\nPlayer get this much more (100%: as many again)."] *
         len(COOP_ENEMIES_PERCENTAGES)),
        ("coop_player_collisions", "PLAYER COLLISIONS:", ["ON", "OFF"], [
            "Players bump into each other, as in the campaign.",
            "Players walk through each other, so that no one\\nblocks a doorway. The AI's characters still block.",
        ]),
        # (the campaign's scoring: game.campaign_score, as Settings > Gameplay has it, and how it is kept)
        ("coop_campaign_score", "CAMPAIGN SCORING:", ["ON", "OFF"], [
            "Scores each kill: the score and time at the bottom\\nright, and a summary at the end of each level.",
            "No score, time or summary.",
        ]),
        ("coop_score_type", "SCORING TYPE:", ["INDIVIDUAL", "TEAM"], [
            "Each player has a score of their own, from the\\nenemies they kill.",
            "The players' scores are added together: every player\\nsees the team's score.",
        ]),
        # (network.coop_ally_friendly_fire: game_engine.c's
        # game_engine_friendly_damage)
        ("coop_ally_friendly_fire", "ALLY FRIENDLY FIRE:", ["ON", "OFF"], [
            "Players can hurt and kill their AI allies, as in\\nthe campaign.",
            "Players can not hurt their AI allies, so that no\\none can kill Keyes or the Marines a level needs.",
        ]),
        ("coop_team_wipe", "TEAM WIPE:", ["AUTO", "REVERT CHECKPOINT", "RESPAWN ONLY"], [
            "Private games revert the checkpoint; public games only respawn.\\nA changed team or missing save always uses respawn only.",
            "Revert the checkpoint after everyone dies. A changed\\nteam or missing save uses respawn only.",
            "Respawn at checkpoint positions after everyone dies.\\nThe world keeps its progress.",
        ]),
        ("coop_vehicle_riding", "VEHICLE RIDING:", ["ON", "OFF"], [VEHICLE_RIDING_HELP] * 2),
    ]),
    ("voice_options", "VOICE AND VOTING", "Voice chat, text chat and votes to kick a player,\\nfor this game.",
     TEAMPLAY_ROWS),
]
# Server Setup's rows for a co-op game's campaign screens: the randomizer's
# and the skulls', as a level's difficulty opens them (its key, which its
# row runs as "ss <key>", its title and its row's help)
CAMPAIGN_SETUP_SCREENS = [
    ("randomizer", "RANDOMIZER", "How this level's enemies and weapons are swapped,\nfor every player."),
    ("skulls", "SKULLS", "The skulls every player plays this level with."),
]
# Server Setup's map sharing (port/linux/game/map_share.c), for any game,
# laid out as co-op's options are (its key, its title, its row's help and
# its rows: menu_functions.c's gametype_options give their settings' values)
MAP_SHARE_UPLOADS = (256, 512, 1024, 2048, 4096, 8192, 16384, 20480, 32768, 65536, 131072, 256000)
MAP_SHARE_SETUP = ("map_share_options", "MAP SHARING",
                   "Sharing Custom Edition maps and MCC packages\\nwith joining players, and how fast.", [
    ("map_share", "SHARE MAPS:", ["ON", "OFF"], [
        "Share CE maps and MCC packages automatically.\\nMCC base resources must be installed locally.",
        "Players who join without the map cannot play.",
    ]),
    ("map_share_upload", "UPLOAD LIMIT:", [f"{kb} KB/S" if kb < 1024 else f"{kb // 1024} MB/S"
                                           for kb in MAP_SHARE_UPLOADS],
     ["The most you send of maps, so that the game\\nkeeps the rest of your upload."] * len(MAP_SHARE_UPLOADS)),
])
# Server Setup's bots (port/linux/game/bots.c, the settings' bots.enabled,
# bots.count, bots.skill, bots.teams and bots.keep_min), any multiplayer game
# hosted here: in MAP SHARING's place in a LOCAL game, which hides it, under
# it in an online or LAN one (menu_functions.c's server_settings_update);
# laid out as co-op's options are. The bots join
# the lobby as the screen's OK sets them, in a Slayer game (and SWAT,
# Infection and Gun Game, Slayer's)
# (none up to the player cap but the host: bots.h's BOTS_MAXIMUM, 127)
BOTS_COUNTS = list(range(128))
BOTS_SKILLS = ["recruit", "easy", "normal", "heroic", "veteran", "legendary"]
# (SKILL's choices: DISTRIBUTED, bots.skill's default, a curve of the
# levels, then each level: bots_combat.c's bots_combat_distributed_skill)
BOTS_SKILL_CHOICES = ["distributed", *BOTS_SKILLS]
BOTS_SETUP = ("bots_options", "BOTS",
              "Computer players in this game: how many, how well\\nthey play. Slayer, CTF, KOTH and Firefight.", [
    ("bots_enabled", "BOTS:", ["ON", "OFF"], [
        "Bots join this game, as many as COUNT says.",
        "No bots join this game; COUNT is kept for later.",
    ]),
    ("bots_count", "COUNT:", [str(count) if count else "NONE" for count in BOTS_COUNTS],
     ["No bots: only the players on this computer."] +
     ["Bots join the lobby with you, as far as the game\\nhas room: Slayer, CTF, King of the Hill."] *
     (len(BOTS_COUNTS) - 1)),
    ("bots_skill", "SKILL:", [skill.upper() for skill in BOTS_SKILL_CHOICES], [
        "Each bot its own level, on a curve: most NORMAL\\nand HEROIC, a few RECRUIT and LEGENDARY.",
        "For new players: they react late, aim loosely\\nand never throw grenades.",
        "They react slowly, and their aim trails a target\\nthat turns back.",
        "They aim for the head once your shields are down,\\nand back off when they are losing.",
        "They lead their grenades and run in to finish a\\nfight they have won.",
        "They throw where they last saw you, back off as\\ntheir shields pop, and take high ground.",
        "The best: the fastest reactions, and no aim error\\neven at long range.",
    ]),
    ("bots_teams", "TEAMS:", ["EVEN", "AGAINST YOU"], [
        "In a team game, the bots join both teams, evening\\nthem with the players.",
        "In a team game, every bot is on the team the\\nplayers are not on.",
    ]),
    ("bots_keep_min", "KEEP PLAYER COUNT:", ["ON", "OFF"], [
        "A player who joins takes a bot's place, and a bot\\ntakes theirs again when they leave.",
        "The bots stay as many as COUNT, as far as the\\ngame has room.",
    ]),
])
# Firefight's objectives (port/linux/game/firefight_objectives.c), Server
# Setup's WAVE OBJECTIVES and ROUND OBJECTIVES (FIREFIGHT_SETUP_ROWS'): screens
# of config.toml's settings laid out as BOTS' are (_setup_option_screen), the
# same for every map. Their key, title, row help and rows (each spinner's key,
# label, words and the help of each); the set screen's help strings end with
# FF_OBJECTIVES_UNAVAILABLE's, one for each set objective, shown for a row the
# map Server Setup plays cannot play (menu_functions.c's
# ff_objectives_unavailable_help)
OBJECTIVE_SWITCH = ["ON", "OFF"]
FF_ROUND_CHANCES = list(range(10, 101, 10))
FF_SET_CHANCES = list(range(10, 101, 10))
FF_OBJECTIVES_SETUP_SCREENS = [
    ("ff_round_objectives", "WAVE OBJECTIVES",
     "Optional challenges for a wave, beside the fight.\\nKept for every map.", [
        ("ffo_round_enabled", "WAVE OBJECTIVES:", OBJECTIVE_SWITCH, [
            "A wave can have an objective of those on below,\\ndone before it is cleared.",
            "No wave objectives: Firefight as it is.",
        ]),
        ("ffo_round_chance", "CHANCE:", [f"{chance}%" for chance in FF_ROUND_CHANCES],
         ["How likely each wave is to have an objective."] * len(FF_ROUND_CHANCES)),
        ("ffo_kills", "KILLS:", OBJECTIVE_SWITCH, [
            "So many kills of a kind: headshots, melee,\\ngrenades, splatters or a weapon class.",
            "Never this objective.",
        ]),
        ("ffo_no_deaths", "NO DEATHS:", OBJECTIVE_SWITCH, [
            "The wave finished with no player dying. Anyone's\\ndeath fails it for everyone.",
            "Never this objective.",
        ]),
        ("ffo_shields", "SHIELDS INTACT:", OBJECTIVE_SWITCH, [
            "No more than half the players' shields broken: a\\nfall, your own blast, friendly fire count.",
            "Never this objective.",
        ]),
        ("ffo_kill_first", "KILL MARKED FIRST:", OBJECTIVE_SWITCH, [
            "An enemy of the wave is marked: kill it before\\nany other.",
            "Never this objective.",
        ]),
        ("ffo_dont_use", "DON'T USE:", OBJECTIVE_SWITCH, [
            "A weapon class or grenade most of you carry: one\\nshot or throw fails it for everyone.",
            "Never this objective.",
        ]),
        ("ffo_vehicle_kills", "VEHICLE KILLS:", OBJECTIVE_SWITCH, [
            "So many kills from a vehicle of a kind, one given\\nyou if the map has none of it there.",
            "Never this objective.",
        ]),
        ("ffo_travel", "TRAVEL:", OBJECTIVE_SWITCH, [
            "Reach a marked point of the map, far from you,\\nbefore the wave is cleared.",
            "Never this objective.",
        ]),
        ("ffo_weapon_only", "USE ONLY:", OBJECTIVE_SWITCH, [
            "A weapon is dropped to each of you: once it lands,\\nfiring any other fails it.",
            "Never this objective.",
        ]),
    ]),
    ("ff_set_objectives", "ROUND OBJECTIVES",
     "Optional set pieces on the map for a round: a\\ncamp, a hill, a flag. Kept for every map.", [
        ("ffo_set_enabled", "ROUND OBJECTIVES:", OBJECTIVE_SWITCH, [
            "A round can have an objective of those on below,\\nfrom its 1st or 2nd wave to its end.",
            "No round objectives: Firefight as it is.",
        ]),
        ("ffo_set_chance", "CHANCE:", [f"{chance}%" for chance in FF_SET_CHANCES],
         ["How likely each round is to have an objective."] * len(FF_SET_CHANCES)),
        ("ffo_target", "HIGH VALUE TARGET:", OBJECTIVE_SWITCH, [
            "An enemy camp round a map objective: kill its VIP\\nbefore they teleport out.",
            "Never this objective.",
        ]),
        ("ffo_generator", "ENEMY GENERATOR:", OBJECTIVE_SWITCH, [
            "An enemy camp round a map objective: destroy its\\ngenerator before time runs out.",
            "Never this objective.",
        ]),
        ("ffo_purge", "CLEAR ENEMY BASE:", OBJECTIVE_SWITCH, [
            "An enemy camp round a map objective: kill every\\none of them before the round ends.",
            "Never this objective.",
        ]),
        ("ffo_data_link", "DATA LINK:", OBJECTIVE_SWITCH, [
            "A hill turns on: hold it with no enemy in it.\\nNeeds King of the Hill hills.",
            "Never this objective.",
        ]),
        ("ffo_flag", "FLAG:", OBJECTIVE_SWITCH, [
            "A flag turns on: carry it to the other base. Every\\nenemy hunts its carrier. Needs 2 flags.",
            "Never this objective.",
        ]),
        ("ffo_rescue", "RESCUE:", OBJECTIVE_SWITCH, [
            "Marines under attack: reach them in time, clear\\nthe attackers, and they follow you.",
            "Never this objective.",
        ]),
        ("ffo_oddball", "ODDBALL:", OBJECTIVE_SWITCH, [
            "A boss drops a skull: hold it while every enemy\\nhunts you. Needs an oddball spawn.",
            "Never this objective.",
        ]),
        ("ffo_collect", "COLLECT:", OBJECTIVE_SWITCH, [
            "Kills drop skulls: carry them to a hill or a flag\\nbase. Die and you drop all you carry.",
            "Never this objective.",
        ]),
        ("ffo_bomb", "BOMB:", OBJECTIVE_SWITCH, [
            "Carry the bomb to a far target and plant it, then\\ndefend it so it isn't disarmed.",
            "Never this objective.",
        ]),
    ]),
]
# (the set screen's extra helps: a row's objective the map cannot play, in
# enum firefight_set_objective's order, HIGH VALUE TARGET first)
FF_OBJECTIVES_UNAVAILABLE = [
    "NOT ON THIS MAP: it has no flag, hill or oddball\\nspawn for a camp. Kept on for other maps.",
    "NOT ON THIS MAP: it has no flag, hill or oddball\\nspawn for a camp. Kept on for other maps.",
    "NOT ON THIS MAP: it has no flag, hill or oddball\\nspawn for a camp. Kept on for other maps.",
    "NOT ON THIS MAP: it has no King of the Hill hills.\\nKept on for other maps.",
    "NOT ON THIS MAP: it has fewer than 2 flags. Kept\\non for other maps.",
    "NOT ON THIS MAP: no marines or no spot for them.\\nKept on for other maps.",
    "NOT ON THIS MAP: it has no oddball spawn. Kept on\\nfor other maps.",
    "NOT ON THIS MAP: it has no hill or flag base to\\nbank at. Kept on for other maps.",
    "NOT ON THIS MAP: it needs 2 objective points and\\nan oddball. Kept on for other maps.",
]
# Server Setup's sections (_server_settings): the hub's rows, each opening a
# screen of the rows named (row keys, op_<key>); BOTS is a row of the hub's
# too, after LOBBY SETTINGS (its own screen: BOTS_SETUP). Their key, title,
# help on the hub, and rows (those a game does not show are hidden there, as
# they were on the one screen: menu_functions.c's server_settings_update)
SERVER_SETUP_SECTIONS = [
    ("lobby_settings", "LOBBY SETTINGS", "How many play, who can find and join the game,\\nand map sharing.",
     ["max_players", "invite", "listing", "password", "map_share_options"]),
    ("game_settings", "GAME SETTINGS", "The gametype and its rules for this game (co-op's\\noptions, for a co-op game).",
     ["game_type", "player_options", "item_options", "vehicle_options", "indicator_options", "team_options",
      "coop_options", "voice_options", "ff_player_scale", "ff_start_skulls", "scoring"]),
    # (a Firefight game's on a Custom Edition map with enemies, weapons or
    # vehicles of its own: menu_functions.c's server_settings_map_content_update)
    ("map_content", "MAP CONTENT", "Play the map's own enemies, weapons and vehicles\\nin this game, beside the game's or alone.",
     ["ff_map_content", "ff_mc_enemies", "ff_mc_enemies_list", "ff_mc_weapons", "ff_mc_weapons_list",
      "ff_mc_vehicles", "ff_mc_vehicles_list", "ff_mc_loadout", "ff_mc_shields", "ff_mc_shield_regen",
      "ff_mc_health_regen"]),
    ("fork_settings", "FORK SETTINGS", "This fork's own: game modes' settings, the tag\\nprofile, the randomizer and skulls.",
     ["floodfection_options", "tag_profile", "randomizer", "skulls"]),
]
# Server Setup's OBJECTIVE SETTINGS, a Firefight game's, on the hub after its
# VEHICLES (a map with vehicles for the players), both after GAME SETTINGS: a
# section of the objectives' two rows, each opening its screen
# (FF_OBJECTIVES_SETUP_SCREENS). Its label and help the lists' last, so no
# other's moves (menu_functions.c's OBJECTIVE_SETTINGS_HELP)
OBJECTIVE_SETUP_SECTION = ("objective_settings", "OBJECTIVE SETTINGS",
                           "Optional challenges beside the waves: a wave's, and\\na round's set pieces.",
                           ["ff_round_objectives", "ff_set_objectives"])
# (the hub's rows after GAME SETTINGS', a Firefight game's: VEHICLES, then
# OBJECTIVE SETTINGS)
HUB_FIREFIGHT_ROWS = ["ff_vehicles", OBJECTIVE_SETUP_SECTION[0]]
# MAP CONTENT's kinds' choices (ADVANCED's rows, the map's own of a kind)
MAP_CONTENT_KIND_CHOICES = ["ALL ON", "CUSTOM", "OFF"]
# CUSTOM's list of the map's own of a kind: its rows shown at once (the Tag
# Injector's list's: 30 apart from 73)
MAP_CONTENT_TAG_ROWS = 11
# GAME SETTINGS' rows of a Firefight game's (Content Extended's: firefight.c's
# player scale, the setting game.campaign_score): key, title, spinner
# choices (menu_functions.c's ff_player_scale_percents; ON first), help
FIREFIGHT_SETUP_ROWS = [
    ("ff_player_scale", "SCALE WITH PLAYERS", ["0%", "5%", "10%", "20%", "50%"],
     "Extra enemies added per player from the 2nd player\\nonwards (non-compounding from the base count)."),
    ("scoring", "SCORING", ["ON", "OFF"], "Turn Campaign and Firefight scoring on or off for\\nthis game."),
    # (no choices: a row that opens the skulls screen, with the variant's own
    # locked on: menu_functions.c's "ss firefight skulls")
    ("ff_start_skulls", "STARTING SKULLS", None,
     "Add skulls for this game. Those the variant starts\\nwith stay on."),
    # MAP CONTENT's (its section's): the mode, then ADVANCED's kinds, each
    # shown when the map has some of its own (ALL ON first; CUSTOM shows its
    # CHOOSE row, below: menu_functions.c's server_settings_map_content_update)
    ("ff_map_content", "USE CONTENT", ["VANILLA ONLY", "INCLUDE MAP", "ONLY MAP"],
     "VANILLA ONLY: the game's own. INCLUDE MAP: the map's\\nbeside them. ONLY MAP: the map's in their place."),
    ("ff_mc_enemies", "MAP ENEMY AI", MAP_CONTENT_KIND_CHOICES,
     "The map's own enemy AI in the waves: all of them,\\nthose you choose (CUSTOM), or none."),
    ("ff_mc_weapons", "MAP WEAPONS", MAP_CONTENT_KIND_CHOICES,
     "The map's own weapons in the drop pods and the\\nenemies' hands: all, those you choose, or none."),
    ("ff_mc_vehicles", "MAP VEHICLES", MAP_CONTENT_KIND_CHOICES,
     "The map's own vehicles, the players' and the\\nenemies': all, those you choose, or none."),
    # (no choices: CUSTOM's rows, each opening the list of the map's of its
    # kind: menu_functions.c's "ss map content <kind>"; their helps after the
    # rows' before them, FF_MAP_CONTENT_HELP + 4 + the kind)
    ("ff_mc_enemies_list", "CHOOSE ENEMY AI", None,
     "Turn each of the map's enemy AI on or off. Kept for\\nthis map for the next games."),
    ("ff_mc_weapons_list", "CHOOSE WEAPONS", None,
     "Turn each of the map's weapons on or off. Kept for\\nthis map for the next games."),
    ("ff_mc_vehicles_list", "CHOOSE VEHICLES", None,
     "Turn each of the map's vehicles on or off. Kept for\\nthis map for the next games."),
    # (no choices: the map's weapons the players spawn with, in place of the
    # game's loadout, whatever USE CONTENT is; the same list, A choosing
    # PRIMARY or SECONDARY: menu_functions.c's "ss map content loadout",
    # FF_MAP_CONTENT_HELP + 7)
    ("ff_mc_loadout", "PLAYER LOADOUT", None,
     "Spawn with the map's own weapons in place of the\\ngame's loadout. Kept for this map."),
    # HEALTH RULES (a map whose player has no shields, or shields that never
    # come back: firefight_spawner.c's firefight_map_health_detect): the
    # players' SHIELDS and SHIELD REGEN (MAP'S first) and HEALTH REGEN (Halo
    # has none: OFF first), kept for the map; FF_MAP_CONTENT_HELP + 8..10
    ("ff_mc_shields", "SHIELDS", ["MAP'S", "ON", "OFF"],
     "This map's players have their own shield rules. ON\\ngives shields, OFF takes them. Kept for this map."),
    ("ff_mc_shield_regen", "SHIELD REGEN", ["MAP'S", "ON", "OFF"],
     "ON: shields come back as in Halo. OFF: never (only\\nthe map's pickups). Kept for this map."),
    ("ff_mc_health_regen", "HEALTH REGEN", ["OFF", "ON"],
     "ON: health comes back after 5 seconds unhurt, as a\\nshield does. Kept for this map."),
    # GAME SETTINGS' VEHICLES (a map with vehicles placed for the players:
    # menu_functions.c's server_settings_vehicles_update, FF_VEHICLES_HELP;
    # firefight_spawner.c's players' vehicles), last so no other's help moves;
    # its spinner wide (FIREFIGHT_WIDE_SPINNERS)
    ("ff_vehicles", "VEHICLES", ["ALL AT SPAWN", "ORDNANCE REWARDS", "NONE"],
     "The map's vehicles for the players: none, all from\\nthe start, or one with each ordnance drop."),
    # (no choices: the objectives' screens, FF_OBJECTIVES_SETUP_SCREENS; their
    # value what each chose: menu_functions.c's FF_ROUND_OBJECTIVES_HELP and
    # after it, server_settings_objectives_update)
    ("ff_round_objectives", "WAVE OBJECTIVES", None,
     "Optional challenges for a wave, beside the fight.\\nKept for every map."),
    ("ff_set_objectives", "ROUND OBJECTIVES", None,
     "Optional set pieces on the map for a round: a\\ncamp, a hill, a flag. Kept for every map."),
]
# (the rows whose spinners are wider, for their words: nearer their labels)
FIREFIGHT_WIDE_SPINNERS = {"ff_vehicles"}
# (the rows of no choices: what A runs, and the screen it opens, if any)
FIREFIGHT_SETUP_RUNS = {
    "ff_start_skulls": ("ss firefight skulls", None),
    **{f"ff_mc_{kind}_list": (f"ss map content {kind}", f"{MT}/server_settings/map_content/map_content_tags_screen")
       for kind in ("enemies", "weapons", "vehicles")},
    "ff_mc_loadout": ("ss map content loadout", f"{MT}/server_settings/map_content/map_content_tags_screen"),
    **{key: ("ss firefight objectives", f"{MT}/server_settings/{key}/{key}_screen")
       for key in ("ff_round_objectives", "ff_set_objectives")},
}
# Server Setup's TAG PROFILE (port/linux/game/tag_multiplayer.c, the setting
# game.multiplayer_tag_profile), a multiplayer game's on one of the game's own
# maps: the Tag Injector's multiplayer profile it plays (its key, its title
# and its row's help)
TAG_PROFILE_SETUP = ("tag_profile", "TAG PROFILE",
                     "Chosen for the whole game before Server Setup:\\nwho can see it. Go back to change it.")
# the game's TAG PROFILE screen (menu_functions.c's tag_profile_asked: the
# Tag Injector on, a multiplayer profile made, one of the game's own
# multiplayer maps), between the gametype and Server Setup: its rows
TAG_PROFILE_ROWS = 9
# (Server Setup's place of its options' rows, co-op's or the gametype's: after
# MAP SHARING's)
SETUP_OPTIONS_PLACE = 6
# (their screens' titles)
TITLES.update({f"{MT}/server_settings/{key}/header_{key}": title
               for key, title, _, _ in [*COOP_SETUP_SCREENS, MAP_SHARE_SETUP, BOTS_SETUP, *SERVER_SETUP_SECTIONS,
                                        OBJECTIVE_SETUP_SECTION, *FF_OBJECTIVES_SETUP_SCREENS]})
# (the rows of a co-op options screen in one place, the one shown: PER
# PLAYER's and MULTIPLIER's, by EXTRA ENEMIES')
SETUP_OPTION_SAME_PLACE = set()


def _tag_profile_screen() -> list:
    """the game's TAG PROFILE screen, which the gametype opens before Server
    Setup when the game can play a Tag Injector multiplayer profile: NONE
    (listed for every build) first, then the profiles (listed for builds
    with the mod alone); A one for the game, then Server Setup ("mp tag
    profile choose"), whose B comes back here; B back to the gametype"""
    base = f"{MT}/server_settings/tag_profile"
    lines = _widget(f"{base}/tag_profile_screen",
                    [("width", 640), ("height", 480), ("flags", "pass_unhandled_to_focused_child"),
                     ("bitmap", "bitmaps/gradient")],
                    ['<on event="b" back="true"/>', '<on event="back" back="true"/>',
                     f'<child widget="{MT}/server_settings/header_server_settings"/>',
                     f'<child widget="{base}/tag_profile_title"/>',
                     f'<child widget="{base}/tag_profile_menu"/>'])
    lines += _widget(f"{base}/tag_profile_title",
                     [("type", "text"), ("controller", 1), ("left", 68), ("top", 74), ("width", 504), ("height", 22),
                      ("text", "TAG INJECTOR PROFILE"), ("font", "ui\\large_ui"), ("color", "#FFFFFFFF")], [])
    lines += _widget(f"{base}/tag_profile_help",
                     [("type", "text"), ("controller", 1), ("left", 68), ("top", 388), ("width", 482), ("height", 24),
                      ("font", "ui\\small_ui"), ("color", "#FFFFFFFF")], [])
    children = ['<data input="mp tag profiles update"/>', '<on event="created" run="mp tag profiles init"/>']
    extra = []
    for index in range(TAG_PROFILE_ROWS):
        children.append(f'<child{attributes([("widget", f"{base}/tag_profile_{index}"), ("x", 54), ("y", 100 + index * 31)])}/>')
        extra += _widget(f"{base}/tag_profile_{index}",
                         [("type", "text"), ("width", 512), ("height", 28), ("bitmap", "bitmaps/option_bkds"),
                          ("font", "ui\\large_ui"), ("color", "#FF2896FF"), ("text_x", 13), ("text_y", 4)],
                         ['<on event="a" run="mp tag profile choose"/>',
                          '<on event="start" run="mp tag profile choose"/>',
                          '<on event="left_mouse" run="mouse emit accept event"/>'])
    children.append(f'<child{attributes([("widget", f"{base}/tag_profile_button_bar"), ("y", 414)])}/>')
    lines += _widget(f"{base}/tag_profile_menu",
                     [("type", "column_list"), ("width", 640), ("height", 480),
                      ("flags", "pass_unhandled_to_focused_child up_down_tabs_children"),
                      ("description", f"{base}/tag_profile_help")], children)
    lines += _widget(f"{base}/tag_profile_button_bar",
                     [("type", "column_list"), ("width", 640), ("height", 28),
                      ("flags", "pass_unhandled_to_focused_child left_right_tabs_items")],
                     ['<child widget="common_button_cancel" x="510" y="1"/>'])
    lines += extra
    return lines


def _map_content_tags_screen() -> list:
    """MAP CONTENT's CUSTOM list (a kind's CHOOSE row opens it), laid out as
    the Tag Injector's is: on the left the map's own of the kind, a row each
    with its name and ON or OFF, A turning it over (the host's choice for the
    map, kept: menu_functions.c's "map content tags update" and "map content
    tag toggle"); on the right, in the lobby's frame, the kind and how many
    are on, the tag's path, and its model turning (tag_preview.c's, the map
    opened as the Tag Injector opens one); ALL ON, ALL OFF and OK"""
    base = f"{MT}/server_settings/map_content"
    lines = _widget(f"{base}/map_content_tags_screen",
                    [("width", 640), ("height", 480), ("flags", "pass_unhandled_to_focused_child"),
                     ("bitmap", "bitmaps/gradient")],
                    ['<on event="b" back="true"/>', '<on event="back" back="true"/>',
                     '<child widget="main_menu/new_select/sel_list_desc_bkd"/>',
                     f'<child widget="{base}/header_map_content"/>',
                     f'<child widget="{base}/mc_tags_menu"/>'])
    children = ['<data input="map content tags update"/>', '<on event="created" run="map content tags init"/>',
                '<on event="deleted" run="map content tags close"/>']
    extra = []
    for index in range(MAP_CONTENT_TAG_ROWS):
        row = f"{base}/mc_tag_{index}"
        children.append(f'<child{attributes([("widget", row), ("x", 20), ("y", 73 + 30 * index)])}/>')
        extra += _widget(row, [("width", 390), ("height", 28), ("flags", "pass_unhandled_to_focused_child"),
                               ("bitmap", "bitmaps/sel_list_item_bkd_top" if index == 0 else "bitmaps/sel_list_item_bkd"),
                               ("color", "#FF2896FF")],
                         ['<on event="a" run="map content tag toggle"/>',
                          '<on event="start" run="map content tag toggle"/>',
                          '<on event="left_mouse" run="mouse emit accept event"/>',
                          f'<child widget="{row}_name" x="12"/>', f'<child widget="{row}_value" x="250"/>'])
        extra += _widget(f"{row}_name", [("type", "text"), ("controller", 1), ("width", 238), ("height", 22),
                                         ("font", "ui\\large_ui"), ("color", "#FF2896FF"), ("text_y", 4),
                                         ("text_flags", "no_focus_test")], [])
        extra += _widget(f"{row}_value", [("type", "text"), ("controller", 1), ("width", 134), ("height", 22),
                                          ("font", "ui\\small_ui"), ("color", "#FF2896FF"), ("align", "center"),
                                          ("text_y", 6), ("text_flags", "no_focus_test")], [])
    children.append(f'<child{attributes([("widget", f"{base}/mc_tags_button_bar"), ("y", 414)])}/>')
    lines += _widget(f"{base}/mc_tags_menu",
                     [("type", "column_list"), ("width", 640), ("height", 480),
                      ("flags", "pass_unhandled_to_focused_child up_down_tabs_children"),
                      ("description", f"{base}/mc_tags_help")], children)
    # (in the lobby's frame: the kind and its count, the code's; the tag's
    # path and what A does, the list's description; its model, turning
    # (blank, its picture the code's: ui_widget.c draws a tag_preview's))
    lines += _widget(f"{base}/mc_tags_help", [("width", 640), ("height", 480)],
                     [f'<child widget="{base}/mc_tags_title"/>', f'<child widget="{base}/mc_tags_text"/>',
                      f'<child widget="{base}/tag_preview"/>'])
    lines += _widget(f"{base}/mc_tags_title",
                     [("type", "text"), ("controller", 1), ("left", DETAILS_LEFT), ("top", 84), ("width", DETAILS_WIDTH),
                      ("height", 44), ("font", "ui\\large_ui"), ("color", "#FFFFFFFF")], [])
    lines += _widget(f"{base}/mc_tags_text",
                     [("type", "text"), ("controller", 1), ("left", DETAILS_LEFT), ("top", 130), ("width", DETAILS_WIDTH),
                      ("height", 120), ("font", "ui\\small_ui"), ("color", "#FF2896FF")], [])
    left, top, width, height = TAG_PREVIEW_BOUNDS
    lines += _widget(f"{base}/tag_preview", [("controller", 1), ("left", left), ("top", top), ("width", width),
                                            ("height", height), ("bitmap", "blank")], [])
    lines += _widget(f"{base}/mc_tags_button_bar",
                     [("type", "column_list"), ("width", 640), ("height", 28),
                      ("flags", "pass_unhandled_to_focused_child left_right_tabs_items")],
                     [f'<child widget="{base}/mc_tags_all_on" x="250" y="1"/>',
                      f'<child widget="{base}/mc_tags_all_off" x="380" y="1"/>',
                      f'<child widget="{base}/mc_tags_ok" x="510" y="1"/>'])
    lines += _text_button(f"{base}/mc_tags_all_on", "ALL ON", ['<on event="a" run="map content tags all on"/>',
                                                             '<on event="start" run="map content tags all on"/>'])
    lines += _text_button(f"{base}/mc_tags_all_off", "ALL OFF", ['<on event="a" run="map content tags all off"/>',
                                                               '<on event="start" run="map content tags all off"/>'])
    lines += _text_button(f"{base}/mc_tags_ok", "OK", ['<on event="a" back="true"/>', '<on event="start" back="true"/>'])
    lines += extra
    return lines


def _setup_option_screen(base: str, key: str, rows: list, fit: bool = False, extra_helps=(), title=None) -> list:
    """a screen of options laid out as the gametype's are (Teamplay
    Options'), its spinners setting config.toml's settings (menu_functions.c's
    "port setup options init" and "port setup options save", OK), each
    choice's help shown as the gametype's are ("game settings lists text
    update": the help strings, each spinner's choices' in turn)"""
    # Ten co-op rows can be visible together. Leave the full 28-unit frame on each
    # row and fit two lines of help above the button bar.
    coop = key == "coop_options"
    help_top = 356 if coop else 341
    lines = _widget(f"{base}/{key}_screen", [("width", 640), ("height", 480),
                                            ("flags", "pass_unhandled_to_focused_child"),
                                            ("bitmap", "bitmaps/gradient")],
                    [f'<child widget="{base}/header_{key}"/>', f'<child widget="{base}/{key}_menu"/>'])
    lines += _header(f"{base}/header_{key}", f"{base}/header_{key}", title=title)
    lines += _widget(f"{base}/{key}_help", [("type", "text"), ("controller", 1), ("left", 68), ("top", help_top),
                                           ("width", 482), ("height", 414 - help_top if coop else 71), ("string_list", f"{base}/cap_{key}"),
                                           ("font", "ui\\small_ui" if coop else "ui\\large_ui"), ("color", "#FFFFFFFF")], [])
    children = ['<data input="game settings lists text update"/>',
                '<on event="created" run="port setup options init"/>']
    # (30 apart; with fit, closer for longer lists, the last clear of the help
    # and the rows no taller than their spacing: Server Setup's, whose rows are all shown, as
    # OpenCE Options' are not)
    places = len([row_key for row_key, *_ in rows if row_key not in SETUP_OPTION_SAME_PLACE])
    # (without fit, more than nine rows are closer, to stay above the help
    # text)
    spacing = (min(30, (help_top - 1 - 73 - 28) // max(1, places - 1)) if fit else
               30 if len(rows) <= 9 else 25)
    place = -1
    for row_key, *_ in rows:
        if row_key not in SETUP_OPTION_SAME_PLACE:
            place += 1
        children.append(f'<child widget="{base}/op_{row_key}" x="54" y="{73 + spacing * place}"/>')
    children.append(f'<child widget="{base}/{key}_button_bar" y="414"/>')
    lines += _widget(f"{base}/{key}_menu", [("type", "column_list"), ("width", 640), ("height", 480),
                                           ("flags", "pass_unhandled_to_focused_child up_down_tabs_children"),
                                           ("description", f"{base}/{key}_help")], children)
    lines += _widget(f"{base}/{key}_button_bar", [("type", "column_list"), ("width", 640), ("height", 28),
                                                 ("flags", "pass_unhandled_to_focused_child left_right_tabs_items")],
                     ['<data input="common button bar update"/>', f'<child widget="{base}/{key}_button_ok" x="380" y="1"/>',
                      '<child widget="common_button_cancel" x="510" y="1"/>'])
    lines += _button(f"{base}/{key}_button_ok", 1, ['<on event="a" run="port setup options save" back="true"/>',
                                                     '<on event="start" run="port setup options save" back="true"/>'])
    lines += _setup_option_rows(base, key, rows, spacing)
    lines += _strings(f"{base}/cap_{key}", [text for *_, helps in rows for text in helps] + list(extra_helps))
    return lines


def _indicator_options_row(key: str, label: int, width: int = 46) -> list:
    """an Indicator Options row of the port's: its label (the labels' string
    label) and its spinner (strings var_KEY), 46 wide for OFF or ON, wider
    for longer values (centred where the narrow ones are)"""
    lines = _widget(f"{INDICATOR_EDIT}/op_{key}",
                    [("width", 512), ("height", 28), ("flags", "pass_unhandled_to_focused_child"),
                     ("bitmap", "bitmaps/option_bkds"), ("color", "#FF2896FF")],
                    [f'<child widget="{INDICATOR_EDIT}/{key}_label"/>',
                     f'<child widget="{INDICATOR_EDIT}/{key}_spinner" x="{366 - (width - 46) // 2}" y="1"/>'])
    lines += _widget(f"{INDICATOR_EDIT}/{key}_label",
                     [("type", "text"), ("controller", 1), ("width", 320), ("height", 22),
                      ("string_list", f"{INDICATOR_EDIT}/indicator_options_labels"), ("string_index", label),
                      ("font", "ui\\large_ui"), ("color", "#FF2896FF"), ("text_x", 13), ("text_y", 4)], [])
    lines += _widget(f"{INDICATOR_EDIT}/{key}_spinner",
                     [("type", "spinner"), ("left", 2), ("top", 2), ("width", width), ("height", 20),
                      ("flags", "pass_unhandled_to_focused_child left_right_tabs_items"),
                      ("string_list", f"{INDICATOR_EDIT}/var_{key}"), ("font", "ui\\large_ui"),
                      ("color", "#FF2896FF"), ("align", "center"), ("text_y", 4), ("list_flags", "items_from_strings"),
                      ("header_bitmap", "bitmaps/arrow_sm_left"), ("footer_bitmap", "bitmaps/arrow_sm_right"),
                      ("header_bounds", "7 -6 19 0"), ("footer_bounds", f"7 {width + 2} 19 {width + 8}")],
                     ['<on event="left_mouse" run="mouse spinner 1wide click"/>'])
    return lines


def _indicator_options_extras() -> list:
    """Indicator Options' rows of the port's: TIMERS, OFF / HUD / HUD +
    WAYPOINTS / LINE OF SIGHT (the gametype's bits 17 and 26), TRAINING, OFF
    or ON (_game_variant_training_bit), and
    SPAWN HEAT, ON or OFF (_game_variant_no_spawn_heat_bit, inverted: clear
    is ON)"""
    lines = _indicator_options_row("item_timers", 4, 176)
    lines += _strings(f"{INDICATOR_EDIT}/var_item_timers", ["OFF", "HUD", "HUD + WAYPOINTS", "LINE OF SIGHT"])
    lines += _indicator_options_row("training", 5)
    lines += _strings(f"{INDICATOR_EDIT}/var_training", ["OFF", "ON"])
    lines += _indicator_options_row("spawn_heat", 6)
    lines += _strings(f"{INDICATOR_EDIT}/var_spawn_heat", ["ON", "OFF"])
    return lines


def _setup_option_rows(base: str, key: str, rows: list, spacing: int) -> list:
    # King's arrows line up with its existing score and team play rows.
    king = base == KOTH_EDIT
    x, width = (320, 146) if king else (286, 206)
    left_arrow, right_arrow = ("7 -6 19 0", "7 150 19 156") if king else ("7 -13 19 -7", "7 208 19 214")
    lines = []
    for index, (row_key, label, strings, _) in enumerate(rows):
        lines += _widget(f"{base}/op_{row_key}", [("width", 512), ("height", min(28, spacing)),
                                                 ("flags", "pass_unhandled_to_focused_child"),
                                                 ("bitmap", "bitmaps/option_bkds"), ("color", "#FF2896FF")],
                         [f'<child widget="{base}/{row_key}_label"/>',
                          f'<child widget="{base}/{row_key}_spinner" x="{x}" y="1"/>'])
        lines += _widget(f"{base}/{row_key}_label", [("type", "text"), ("controller", 1), ("width", 300),
                                                     ("height", 22), ("string_list", f"{base}/{key}_labels"),
                                                     ("string_index", index), ("font", "ui\\large_ui"),
                                                     ("color", "#FF2896FF"), ("text_x", 13), ("text_y", 4)], [])
        lines += _widget(f"{base}/{row_key}_spinner",
                         [("type", "spinner"), ("left", 4 if king else None), ("top", 2), ("width", width), ("height", 20),
                          ("flags", "pass_unhandled_to_focused_child left_right_tabs_items"),
                          ("string_list", f"{base}/var_{row_key}"), ("font", "ui\\large_ui"),
                          ("color", "#FF2896FF"), ("align", "center"), ("text_y", None if king else 4),
                          ("list_flags", "items_from_strings"),
                          ("header_bitmap", "bitmaps/arrow_sm_left"), ("footer_bitmap", "bitmaps/arrow_sm_right"),
                          ("header_bounds", left_arrow), ("footer_bounds", right_arrow)],
                         ['<on event="left_mouse" run="mouse spinner 1wide click"/>'])
        lines += _strings(f"{base}/var_{row_key}", strings)
    lines += _strings(f"{base}/{key}_labels", [label for _, label, *_ in rows])
    return lines


# Server Setup's rows of the gametype's options: the gametype editor's
# screens
SETUP_OPTION_SCREENS = [
    ("game_type", "playlist_edit/game_type_select/gametype_select_screen"),
    ("player_options", "player_options_edit/player_options_screen"),
    ("item_options", "item_options_edit/item_options_screen"),
    ("vehicle_options", "vehicle_options_edit/vehicle_options_screen"),
    ("indicator_options", "indicator_options_edit/indicator_options_screen"),
    ("team_options", "teamplay_options_edit/teamplay_options_screen"),
]


def _community_download() -> list:
    """The join dialog draws its choices and progress like the Community Maps tab."""
    return _widget(f"{MT}/lobby/community_download", [("width", 640), ("height", 480)],
                   ['<on event="a" run="port community download"/>',
                    '<on event="start" run="port community download"/>',
                    '<on event="x" run="port community host"/>',
                    '<on event="b" run="port community cancel"/>',
                    '<on event="back" run="port community cancel"/>',
                    '<on event="deleted" run="port community closed"/>'])


def _lobby() -> list:
    """the lobby the host's and the joining players wait in (the Xbox's
    pregame's functions, which need no widget of theirs): up to the port's
    128 players, scrolling; the game's map and gametype; the countdown"""
    base = f"{MT}/lobby"
    # (split screen: another controller's START joins it, its B leaves alone:
    # menu_functions.c's lobby_join. After a game it is the only screen,
    # network_game_reset_to_pregame_ui opening it in place of the Xbox's
    # pregame: leaving it goes to the main menu, as the PC version's postgame
    # screens do)
    lines = _widget(f"{base}/lobby_screen", [("width", 640), ("height", 480),
                                             ("flags", "pass_unhandled_to_focused_child main_menu_if_no_history"),
                                             ("bitmap", "bitmaps/gradient")],
                    ['<on event="created" run="port lobby open"/>',
                     '<on event="deleted" run="port lobby dispose"/>',
                     '<on event="created" run="net server accept conx"/>',
                     '<on event="created" run="net server allow start"/>',
                     '<on event="b" run="port lobby leave" back="true"/>',
                     '<on event="back" run="port lobby leave" back="true"/>',
                     # (another controller's START joins, its ADD PLAYER too: both
                     # ask player 1's Y, which opens the 4-way screen as player 1's)
                     '<on event="start" run="port lobby join"/>',
                     f'<on event="y" run="port lobby add player" open="{base}/join4_screen"/>',
                     # (a dedicated server's map vote: its screen, opened as
                     # the vote begins by a posted X, and again with X while
                     # it runs: menu_functions.c's map_vote_lobby_check. Y is
                     # the 4-way join screen's)
                     f'<on event="x" run="port map vote open" open="{base}/map_vote/map_vote_screen" branch="true"/>',
                     f'<child widget="{base}/lobby_surface"/>',
                     f'<child widget="{base}/lobby_list"/>',
                     f'<child widget="{base}/header_lobby"/>'])
    lines += _header(f"{base}/header_lobby", f"{base}/header_lobby")
    lines += _widget(f"{base}/lobby_surface", [("type", "text"), ("controller", 1), ("width", 640),
                                               ("height", 480), ("font", "ui\\small_ui"),
                                               ("text_flags", "no_focus_test")],
                     ['<data input="port lobby update"/>'])
    lines += _widget(f"{base}/lobby_join_help", [("type", "text"), ("controller", 1), ("left", 355), ("top", 446),
                                                 ("width", 275), ("height", 24), ("font", "ui\\small_ui"),
                                                 ("color", "#FF2896FF"), ("align", "right"), ("text_y", 5),
                                                 ("text_flags", "no_focus_test")], [])
    rows = [f'<child widget="{base}/list_item_{index}" x="{22 if index < 8 else 204}" '
            f'y="{118 + (61 * (index % 8) + 1) // 2}"/>' for index in range(16)]
    lines += _widget(f"{base}/lobby_list", [("type", "column_list"), ("width", 640), ("height", 480),
                                            ("flags", "pass_unhandled_to_focused_child up_down_tabs_children")],
                     ['<data input="net splitscreen prejoin players"/>', *rows,
                      f'<child widget="{base}/lobby_pages" x="22" y="363"/>',
                      f'<child widget="{base}/lobby_button_team" x="410" y="335"/>',
                      f'<child widget="{base}/lobby_button_vote" x="410" y="335"/>',
                      f'<child widget="{base}/lobby_client_bar" x="242" y="414"/>',
                      f'<child widget="{base}/lobby_button_bar" x="360" y="414"/>',
                      f'<child widget="{base}/lobby_host_bar" x="360" y="445"/>'])
    for index in range(16):
        # (port: A or a click on a player opens their menu, the chat's:
        # menu_functions.c's "port lobby player menu")
        lines += _widget(f"{base}/list_item_{index}", [("width", 181), ("height", 31 - index % 2)],
                         ['<on event="left right stick_left stick_right" run="port lobby column"/>',
                          '<on event="a" run="port lobby player menu"/>',
                          '<on event="left_mouse" run="port lobby player menu"/>'])
    def lobby_bar(width, height):
        return [("type", "column_list"), ("width", width), ("height", height),
                ("flags", "pass_unhandled_to_focused_child left_right_tabs_items")]

    lines += _widget(f"{base}/lobby_pages", lobby_bar(363, 32),
                     [f'<child widget="{base}/lobby_{direction}" x="{x}"/>'
                      for x, direction in ((6, "previous"), (127, "next"), (188, "previous"), (309, "next"))])
    for direction in ("previous", "next"):
        lines += _widget(f"{base}/lobby_{direction}", [("width", 48), ("height", 32)],
                         ['<on event="a" run="port lobby page"/>',
                          '<on event="left_mouse" run="mouse emit accept event"/>'])
    for key, run in (("team", "swap player team"), ("vote", "mouse emit x event")):
        lines += _widget(f"{base}/lobby_button_{key}", [("width", 200), ("height", 34)],
                         [f'<on event="a" run="{run}"/>', f'<on event="start" run="{run}"/>',
                          '<on event="left_mouse" run="mouse emit accept event"/>'])
    lines += _widget(f"{base}/lobby_client_bar", lobby_bar(396, 26),
                     [f'<child widget="{base}/lobby_button_add" x="0" y="1"/>',
                      f'<child widget="{base}/lobby_button_start" x="134" y="1"/>',
                      f'<child widget="{base}/lobby_button_leave" x="268" y="1"/>'])
    lines += _widget(f"{base}/lobby_button_bar", lobby_bar(262, 26),
                     [f'<child widget="{base}/lobby_button_add" x="0" y="1"/>',
                      f'<child widget="{base}/lobby_button_leave" x="134" y="1"/>'])
    lines += _widget(f"{base}/lobby_host_bar", lobby_bar(262, 26),
                     [f'<child widget="{base}/lobby_button_setup" x="0" y="1"/>',
                      f'<child widget="{base}/lobby_button_host_start" x="134" y="1"/>'])
    start_game = ['<on event="a" run="net game speed start"/>',
                  '<on event="start" run="net game speed start"/>']
    for key, caption, handlers in (
        ("add", "ADD PLAYER", [f'<on event="a" run="port lobby add player" open="{base}/join4_screen"/>',
                               f'<on event="start" run="port lobby add player" open="{base}/join4_screen"/>']),
        ("setup", "GAME SETUP", ['<on event="a" run="port lobby setup"/>',
                                 '<on event="start" run="port lobby setup"/>']),
        ("start", "START NOW", start_game),
        ("host_start", "START GAME", start_game),
        ("leave", "LEAVE", ['<on event="a" run="mouse emit back event"/>',
                            '<on event="start" run="mouse emit back event"/>'])):
        lines += _widget(f"{base}/lobby_button_{key}", [("type", "text"), ("width", 128), ("height", 24),
                                                       ("flags", "nifty_fx"), ("bitmap", "bitmaps/text_button_background"),
                                                       ("text", caption), ("font", "ui\\small_ui"),
                                                       ("color", "#FFFFFFFF"), ("align", "center"), ("text_y", 2)],
                         handlers + ['<on event="left_mouse" run="mouse emit accept event"/>'])
    # Each ballot choice has its own bounds, set by the vote's data input
    # for a list or grid. Older servers can still offer all eight choices.
    vote = f"{base}/map_vote"
    lines += _widget(f"{vote}/map_vote_screen", [("width", 640), ("height", 480),
                                                 ("flags", "pass_unhandled_to_focused_child"),
                                                 ("bitmap", "bitmaps/gradient")],
                     ['<on event="b" back="true"/>', '<on event="back" back="true"/>',
                      '<on event="deleted" run="port map vote dispose"/>',
                      f'<child widget="{vote}/map_vote_list"/>',
                      f'<child widget="{vote}/map_vote_right_item"/>',
                      f'<child widget="{vote}/map_vote_title"/>'])
    lines += _widget(f"{vote}/map_vote_title", [("type", "text"), ("controller", 1), ("left", 30), ("top", 30),
                                                ("width", 580), ("height", 36), ("text", "VOTE FOR THE NEXT GAME"),
                                                ("font", "ui\\large_ui"), ("color", "#FFFFFFFF"),
                                                ("text_flags", "no_focus_test")], [])
    vote_rows = [f'<child widget="{vote}/list_item_{index}"/>' for index in range(8)]
    moves = [f'<on event="{stick}{direction}" run="port map vote move"/>'
             for stick in ("", "stick_") for direction in ("up", "down", "left", "right")]
    lines += _widget(f"{vote}/map_vote_list", [("type", "column_list"), ("width", 640), ("height", 480),
                                               ("flags", "pass_unhandled_to_focused_child")],
                     ['<data input="port map vote update"/>', *moves, *vote_rows,
                      f'<child widget="{vote}/map_vote_button_lobby" x="510" y="415"/>'])
    for index in range(8):
        lines += _widget(f"{vote}/list_item_{index}",
                         [("type", "text"), ("width", 367), ("height", 70), ("font", "ui\\large_ui")],
                         ['<on event="a" run="port map vote choose"/>',
                          '<on event="start" run="port map vote choose"/>',
                          '<on event="left_mouse" run="mouse emit accept event"/>'])
    lines += _widget(f"{vote}/map_vote_right_item", [("type", "text"), ("left", 400), ("top", 83),
                                                     ("width", 220), ("height", 313), ("font", "ui\\small_ui"),
                                                     ("text_flags", "no_focus_test")], [])
    lines += _widget(f"{vote}/map_vote_button_lobby", [("type", "text"), ("width", 128), ("height", 24),
                                                       ("flags", "nifty_fx"), ("bitmap", "bitmaps/text_button_background"),
                                                       ("text", "LOBBY"), ("font", "ui\\small_ui"),
                                                       ("color", "#FFFFFFFF"), ("align", "center"), ("text_y", 2)],
                     ['<on event="a" run="mouse emit back event"/>', '<on event="start" run="mouse emit back event"/>',
                      '<on event="left_mouse" run="mouse emit accept event"/>'])
    # a split screen player's profile, chosen as they join the lobby (any
    # controller's presses: Co-op's rows; the host's countdown waits)
    lines += _widget(f"{base}/player_profile_screen", [("width", 640), ("height", 480),
                                                       ("flags", "pass_unhandled_to_focused_child"),
                                                       ("bitmap", "bitmaps/gradient")],
                     ['<on event="created" run="net server defer start"/>',
                      '<on event="deleted" run="net server allow start"/>',
                      '<child widget="main_menu/new_select/sel_list_desc_bkd"/>',
                      f'<child widget="{base}/player_profile_list"/>',
                      f'<child widget="{base}/header_add_player"/>',
                      f'<child widget="{base}/player_profile_help" x="20" y="416"/>'])
    lines += _header(f"{base}/header_add_player", f"{base}/header_add_player")
    lines += _widget(f"{base}/player_profile_list",
                     [("type", "column_list"), ("width", 640), ("height", 480),
                      ("flags", "pass_unhandled_to_focused_child up_down_tabs_children"),
                      ("description", "main_menu/profile_manager/player_profile_extended_desc")],
                     ['<data input="3wide player profile list update"/>',
                      '<on event="created" run="port lobby player list initialize"/>',
                      '<on event="deleted" run="player profile list dispose"/>',
                      '<on event="custom_activation" run="port lobby player choose" back="true" branch="true"/>',
                      *[f'<child widget="{MT}/coop/list_item_{index}" x="20" y="{73 + 30 * index}"/>'
                        for index in range(11)],
                      f'<child widget="{MT}/coop/player_2_button_bar" y="414"/>'])
    lines += _widget(f"{base}/player_profile_help", [("type", "text"), ("width", 350), ("height", 24),
                                                     ("text", "The new player's profile."),
                                                     ("font", "ui\\small_ui"), ("color", "#FF2896FF"), ("text_y", 5),
                                                     ("text_flags", "no_focus_test")], [])
    # a game under way's lobby, before joining it (the browser's rows of
    # games in progress): what its advertisement tells, JOIN GAME. Split
    # screen players join here, as in the lobby, before JOIN GAME: the game
    # starts at once for the machine, with the players it brings
    lines += _widget(f"{base}/preview_screen", [("width", 640), ("height", 480),
                                                ("flags", "pass_unhandled_to_focused_child"),
                                                ("bitmap", "bitmaps/gradient")],
                     ['<on event="created" run="port lobby open"/>',
                      '<on event="deleted" run="port lobby dispose"/>',
                      '<on event="b" run="port lobby preview leave" back="true"/>',
                      '<on event="back" run="port lobby preview leave" back="true"/>',
                      '<on event="start" run="port lobby preview add"/>',
                      f'<on event="y" run="port lobby add player" open="{base}/join4_screen"/>',
                      f'<child widget="{base}/preview_surface"/>',
                      f'<child widget="{base}/preview_list"/>',
                      f'<child widget="{base}/header_lobby"/>',
                      f'<child widget="{base}/lobby_join_help"/>'])
    lines += _widget(f"{base}/preview_surface", [("type", "text"), ("controller", 1), ("width", 640),
                                                 ("height", 480), ("font", "ui\\small_ui"),
                                                 ("text_flags", "no_focus_test")],
                     ['<data input="port lobby preview update"/>'])
    lines += _widget(f"{base}/preview_list", [("type", "column_list"), ("width", 640), ("height", 480),
                                              ("flags", "pass_unhandled_to_focused_child up_down_tabs_children")],
                     [f'<child widget="{base}/preview_button_bar" y="414"/>',
                      f'<child widget="{base}/lobby_pages" x="22" y="363"/>',
                      f'<child widget="{base}/preview_status" x="30" y="75"/>'])
    lines += _widget(f"{base}/preview_status", [("type", "text"), ("controller", 1), ("width", 360), ("height", 300),
                                                ("text", "The game is gone."), ("text_flags", "no_focus_test"),
                                                ("font", "ui\\large_ui"), ("color", "#FF2896FF")], [])
    lines += _widget(f"{base}/preview_button_bar", [("type", "column_list"), ("width", 640), ("height", 28),
                                                    ("flags", "pass_unhandled_to_focused_child left_right_tabs_items")],
                     [f'<child widget="{base}/preview_button_add" x="250" y="1"/>',
                      f'<child widget="{base}/preview_button_join" x="380" y="1"/>',
                      f'<child widget="{base}/preview_button_back" x="510" y="1"/>'])
    for key, caption, run in (("join", "JOIN GAME", "port lobby preview join"),
                              ("add", "ADD PLAYER", "port lobby add player"),
                              ("back", "BACK", "mouse emit back event")):
        opened = f' open="{base}/join4_screen"' if key == "add" else ""
        lines += _widget(f"{base}/preview_button_{key}", [("type", "text"), ("width", 128), ("height", 24),
                                                         ("flags", "nifty_fx"), ("bitmap", "bitmaps/text_button_background"),
                                                         ("text", caption), ("font", "ui\\small_ui"),
                                                         ("color", "#FFFFFFFF"), ("align", "center"), ("text_y", 2)],
                         [f'<on event="a" run="{run}"{opened}/>', f'<on event="start" run="{run}"{opened}/>',
                          '<on event="left_mouse" run="mouse emit accept event"/>'])
    lines += _join4(base)
    lines += _ingame_join(base)
    return lines
def _ingame_join(base: str) -> list:
    """joining a network game in progress: a controller with no player
    presses START in the game, and this box of its own (in its quarter of
    the screen: menu_functions.c's ingame_join_open) shows a profile, left
    and right choosing another; A joins with it, B goes back to watching.
    It looks as the pause menu does (the port's box, the key in its footer
    band, the controller's own button icons), but of the port's own widgets
    alone: a multiplayer map has none of ui.map's"""
    height = pause_box_height(3)
    lines = _widget(f"{base}/ingame_join_screen", [("width", 640), ("height", 480)],
                    ['<on event="created" run="port ingame join open"/>',
                     '<on event="a" run="port ingame join select" close="current"/>',
                     '<on event="start" run="port ingame join select" close="current"/>',
                     '<on event="b" close="current"/>', '<on event="back" close="current"/>',
                     '<on event="left" run="port ingame join previous"/>',
                     '<on event="right" run="port ingame join next"/>',
                     '<data input="port ingame join update"/>',
                     f'<child widget="{base}/ingame_join_box"/>'])
    # (the box: the pause box's three pieces, its 3-button frame; the strip
    # tiles across)
    lines += _widget(f"{base}/ingame_join_box", [("width", INGAME_JOIN_WIDTH), ("height", height)],
                     [f'<child widget="{base}/ingame_join_box_left" x="0" y="0"/>',
                      f'<child widget="{base}/ingame_join_box_center" x="16" y="0"/>',
                      f'<child widget="{base}/ingame_join_box_right" x="{INGAME_JOIN_WIDTH - 16}" y="0"/>',
                      f'<child widget="{base}/ingame_join_title" x="0" y="34"/>',
                      f'<child widget="{base}/ingame_join_name" x="0" y="82"/>',
                      f'<child widget="{base}/ingame_join_hint" x="0" y="{height - 26}"/>'])
    for piece, width in (("left", 16), ("center", INGAME_JOIN_WIDTH - 32), ("right", 16)):
        lines += _widget(f"{base}/ingame_join_box_{piece}", [("width", width), ("height", height),
                                                            ("bitmap", f"pause/joinbox_{piece}")], [])
    lines += _widget(f"{base}/ingame_join_title", [("type", "text"), ("width", INGAME_JOIN_WIDTH), ("height", 30),
                                                   ("font", "ui\\large_ui"), ("color", "#FFFFFFFF"),
                                                   ("align", "center"), ("text_flags", "no_focus_test")], [])
    lines += _widget(f"{base}/ingame_join_name", [("type", "text"), ("width", INGAME_JOIN_WIDTH), ("height", 30),
                                                  ("font", "ui\\large_ui"), ("color", "#FF2896FF"),
                                                  ("align", "center"), ("text_flags", "no_focus_test")], [])
    # (the key: menu_tags.c puts the pause screens' own in its place, B=CANCEL
    # A=SELECT; these words are for a map whose pause screens have none)
    lines += _widget(f"{base}/ingame_join_hint", [("type", "text"), ("width", INGAME_JOIN_WIDTH), ("height", 24),
                                                  ("text", "B=CANCEL    A=JOIN"),
                                                  ("font", "ui\\small_ui"), ("color", "#FF2896FF"),
                                                  ("align", "center"), ("text_y", 3),
                                                  ("text_flags", "no_focus_test")], [])
    return lines


def _join4(base: str) -> list:
    """ADD PLAYER's screen: the Xbox's split screen profile select (its own
    widgets and bitmaps, ui\\shell\\...\\4way_profile_select), a quarter for
    each controller. A controller not playing presses A to join, chooses its
    profile on the Xbox's spinner ("player profile list initialize": one no
    other player has) and presses A to select it; B goes back a step. A
    selected or playing quarter's A (or Enter) brings the players who
    selected theirs into the lobby, player 1's B goes back without them. The
    keyboard's SPACE makes the keyboard player 1 alone, freeing the gamepad
    it shared to join (menu_functions.c's join4). Each quarter takes its own
    controller's presses (pc_menu_screen_routes_by_controller)"""
    xbox = "ui\\shell\\main_menu\\multiplayer_type_select\\split_screen\\4way_profile_select\\"
    connected = "ui\\shell\\main_menu\\multiplayer_type_select\\connected\\4way_profile_select\\"
    quarters = [(70, 76), (328, 76), (70, 242), (328, 242)]
    lines = _widget(f"{base}/join4_screen",
                    [("width", 640), ("height", 480), ("bitmap", "ui\\shell\\bitmaps\\gradient"),
                     ("flags", "pass_unhandled_to_focused_child no_focused_child pass_unhandled_to_all_children "
                               "pass_handled_to_all_children")],
                    ['<on event="created" run="port join4 open"/>',
                     '<on event="created" run="net server defer start"/>',
                     # (player 1's B, Escape: back without them; a screen
                     # with no B of its own goes back at any controller's,
                     # before its quarters see it)
                     '<on event="b" run="port join4 back" back="true"/>',
                     '<on event="back" run="port join4 back" back="true"/>',
                     '<data input="port join4 update"/>',
                     f'<child widget="{xbox}header_select_profile"/>',
                     *[f'<child widget="{base}/join4_qtr_join" controller="{index + 1}" x="{x}" y="{y}"/>'
                       for index, (x, y) in enumerate(quarters)],
                     '<child widget="ui\\shell\\main_menu\\button_key"/>',
                     f'<child widget="{base}/join4_hint" x="30" y="419"/>'])
    # (a quarter for a controller not playing: "Press A to Join"; the screen
    # sends a player's quarter "black" (their profile) and the quarter of the
    # controller whose START opened it "white" (its spinner): join4_open. Each
    # quarter has the Xbox's plasma behind it, nifty_fx, as its own do)
    lines += _widget(f"{base}/join4_qtr_join",
                     [("width", 255), ("height", 165), ("bitmap", "ui\\shell\\bitmaps\\split_screen_bkd"),
                      ("flags", "pass_unhandled_to_focused_child nifty_fx")],
                     [f'<on event="black" run="port join4 playing" replace="{base}/join4_qtr_playing"/>',
                      f'<on event="white" run="port join4 opener" replace="{base}/join4_qtr_select"/>',
                      f'<on event="a" run="port join4 join" replace="{base}/join4_qtr_select"/>',
                      f'<on event="start" run="port join4 join" replace="{base}/join4_qtr_select"/>',
                      # (a widget with no B of its own goes back at it)
                      '<on event="b"/>', '<on event="back"/>',
                      f'<child widget="{connected}press_start_to_join" x="54" y="20"/>',
                      f'<child widget="{connected}press_start_to_join_controller"/>'])
    lines += _widget(f"{base}/join4_qtr_select",
                     [("width", 254), ("height", 164), ("bitmap", f"{xbox}4way_profile_border"),
                      ("flags", "pass_unhandled_to_focused_child nifty_fx")],
                     ['<on event="created" run="port join4 choosing"/>',
                      f'<on event="a" run="port join4 select" replace="{base}/join4_qtr_ready"/>',
                      f'<on event="start" run="port join4 select" replace="{base}/join4_qtr_ready"/>',
                      f'<on event="b" run="port join4 leave" replace="{base}/join4_qtr_join"/>',
                      '<on event="back"/>',
                      f'<child widget="{xbox}qtr_screen_profile_color_pic"/>',
                      f'<child widget="{xbox}qtr_screen_profile_desc"/>',
                      f'<child widget="{xbox}qtr_screen_profile_spinner"/>'])
    selected = [f'<child widget="{xbox}qtr_screen_profile_color_pic_selected"/>',
                f'<child widget="{xbox}qtr_screen_profile_selected_text"/>',
                f'<child widget="{xbox}qtr_screen_profile_selected_name"/>']
    lines += _widget(f"{base}/join4_qtr_ready",
                     [("width", 254), ("height", 164), ("bitmap", f"{xbox}4way_profile_border"),
                      ("flags", "nifty_fx")],
                     ['<on event="created" run="port join4 ready"/>',
                      '<on event="a" run="port join4 done"/>',
                      '<on event="start" run="port join4 done"/>',
                      f'<on event="b" run="port join4 unready" replace="{base}/join4_qtr_select"/>',
                      '<on event="back"/>',
                      *selected])
    # (a player in the game already)
    lines += _widget(f"{base}/join4_qtr_playing",
                     [("width", 254), ("height", 164), ("bitmap", f"{xbox}4way_profile_border"),
                      ("flags", "nifty_fx")],
                     ['<on event="a" run="port join4 done"/>',
                      '<on event="start" run="port join4 done"/>',
                      '<on event="b"/>', '<on event="back"/>',
                      *selected])
    lines += _widget(f"{base}/join4_hint", [("type", "text"), ("width", 345), ("height", 24),
                                            ("font", "ui\\small_ui"), ("color", "#FF2896FF"),
                                            ("text_flags", "no_focus_test")], [])
    return lines


def _create_local() -> list:
    """Create Game's LOCAL, after LAN: a multiplayer game of this machine
    alone, as the Xbox's Split Screen is (no other machine joins it, so the
    bots can play it: port/linux/game/bots.c), made as LAN's is, then the
    Map screen's multiplayer maps (menu_functions.c's multiplayer_host)"""
    return _widget(f"{MT}/multiplayer_type_create_local_item",
                   [("type", "text"), ("left", 51), ("width", 232), ("height", 32), ("bitmap", "bitmaps/list_item_bkd"),
                    ("string_list", f"{MT}/multiplayer_options"), ("string_index", 8), ("font", "ui\\large_ui"),
                    ("color", "#FF2896FF"), ("text_x", 13), ("text_y", 5)],
                   ['<on event="a" run="join controller to mp game"/>',
                    f'<on event="a" run="mp type set mode" open="{MT}/connected/connected_map_select_wrapper"/>',
                    '<on event="left_mouse" run="mouse emit accept event"/>'])


def _coop() -> list:
    """Co-op, the campaign for two players on this machine in split screen
    (the Xbox's Cooperative Play): Multiplayer's CO-OP CAMPAIGN, then player
    2's profile, chosen with player 2's controller (its rows take any
    controller's presses, as the shared rows do only controller 1's), then
    New Game's levels and difficulty, which either player's controller uses
    (ui_widget.c's widget_takes_events_of_controller; menu_functions.c's
    coop_begin)"""
    base = f"{MT}/coop"
    lines = _widget(f"{MT}/multiplayer_type_coop_item",
                    [("type", "text"), ("left", 51), ("width", 232), ("height", 32), ("bitmap", "bitmaps/list_item_bkd"),
                     ("string_list", f"{MT}/multiplayer_options"), ("string_index", 7), ("font", "ui\\large_ui"),
                     ("color", "#FF2896FF"), ("text_x", 13), ("text_y", 5)],
                    [f'<on event="a" run="port coop begin" open="{base}/player_2_profile_screen" branch="true"/>',
                     f'<on event="start" run="port coop begin" open="{base}/player_2_profile_screen" branch="true"/>',
                     '<on event="left_mouse" run="mouse emit accept event"/>'])
    lines += _widget(f"{base}/player_2_profile_screen", [("width", 640), ("height", 480),
                                                         ("flags", "pass_unhandled_to_focused_child"),
                                                         ("bitmap", "bitmaps/gradient")],
                     ['<child widget="main_menu/new_select/sel_list_desc_bkd"/>',
                      f'<child widget="{base}/player_2_profile_list"/>',
                      f'<child widget="{base}/header_player_2"/>',
                      f'<child widget="{base}/player_2_help" x="20" y="416"/>'])
    lines += _header(f"{base}/header_player_2", f"{base}/header_player_2")
    rows = [f'<child widget="{base}/list_item_{index}" x="20" y="{73 + 30 * index}"/>' for index in range(11)]
    lines += _widget(f"{base}/player_2_profile_list",
                     [("type", "column_list"), ("width", 640), ("height", 480),
                      ("flags", "pass_unhandled_to_focused_child up_down_tabs_children"),
                      ("description", "main_menu/profile_manager/player_profile_extended_desc")],
                     ['<data input="3wide player profile list update"/>',
                      '<on event="created" run="port coop player 2 list initialize"/>',
                      '<on event="deleted" run="player profile list dispose"/>',
                      '<on event="custom_activation" run="port coop player 2" '
                      'open="main_menu/solo_level_select/solo_level_select_screen" branch="true"/>',
                      *rows, f'<child widget="{base}/player_2_button_bar" y="414"/>'])
    for index in range(11):
        lines += _widget(f"{base}/list_item_{index}",
                         [("width", 390), ("height", 28),
                          ("bitmap", "bitmaps/sel_list_item_bkd_top" if index == 0 else "bitmaps/sel_list_item_bkd"),
                          ("font", "ui\\large_ui"), ("color", "#FF2896FF"), ("align", "center"), ("text_y", 3)],
                         ['<on event="a" run="single prev cl item activated"/>',
                          '<on event="start" run="single prev cl item activated"/>',
                          '<on event="left_mouse" run="mouse emit accept event"/>',
                          '<child widget="main_menu/new_select/list_item_text" x="25"/>',
                          '<child widget="main_menu/new_select/list_item_arrows"/>'])
    lines += _widget(f"{base}/player_2_help", [("type", "text"), ("width", 350), ("height", 24),
                                               ("text", "Player 2: choose with your controller."),
                                               ("font", "ui\\small_ui"), ("color", "#FF2896FF"), ("text_y", 5),
                                               ("text_flags", "no_focus_test")], [])
    lines += _widget(f"{base}/player_2_button_bar", [("type", "column_list"), ("width", 640), ("height", 28),
                                                     ("flags", "pass_unhandled_to_focused_child left_right_tabs_items")],
                     ['<data input="common button bar update"/>',
                      '<child widget="main_menu/profile_manager/profile_manager_button_ok" x="380" y="1"/>',
                      '<child widget="common_button_back" x="510" y="1"/>'])
    return lines


# ---------- hosting from the menus (port/linux/game/host_dashboard.c,
# server_director.c): Multiplayer's HOST SERVER, the app a dedicated server
# with no player of its own. Its screens (menu_functions.c's "port host"
# functions): the Host Hub, its playlists (each a rotation of rounds, a map
# and a gametype, kept in d:\playlists.txt) on the left and the one chosen's
# rounds on the right, A launching it (a "+ NEW PLAYLIST" row first opening
# the builder), X editing it, Y deleting it (at a second press), START the
# server's settings; the Playlist Builder, its maps on the left and the
# playlist's rounds on the right, left and right going from one to the
# other, a map's A choosing its gametype (Select Gametype) and adding the
# round; and Server Settings, config.toml's server.* that hosting reads

HOST = f"{MT}/host"
HOST_ROWS = 10
HOST_MAP_ROWS = 8
HOST_ENTRY_ROWS = 5
HOST_GAMETYPE_ROWS = 10
# their look, the Host Server mockup's (the PC menus' blue outlines, dark
# panels and tabs): its pictures (host_pictures) and their places
HOST_BLUE, HOST_DARK, HOST_DEEP = "#2896ff", "#0a2649", "#050d1c"
HOST_TEXT, HOST_WHITE = "#FF8CA8E8", "#FFFFFFFF"
HOST_COLUMN_WIDTH, HOST_LEFT_X, HOST_RIGHT_X = 260, 40, 340
# (inside the menus' band, bitmaps/gradient's lines at 70 and 409, as the
# other screens keep theirs; the title above it, the buttons below)
HOST_TAB_Y, HOST_PANEL_Y, HOST_PANEL_BOTTOM = 76, 108, 400
HOST_ROW_WIDTH, HOST_ROW_HEIGHT, HOST_ENTRY_HEIGHT = 240, 26, 36
HOST_PILL_WIDTHS = (116, 76)


def _host_svg(width: int, height: int, body: list) -> str:
    return "\n".join([f'<svg xmlns="http://www.w3.org/2000/svg" width="{width}" height="{height}" '
                      f'viewBox="0 0 {width} {height}">', *body, "</svg>", ""])


def _host_box(width: int, height: int, radius: float, fill_opacity: float = 0.82, glow: bool = True) -> list:
    """a rounded box, its blue outline over a dark gradient, a faint lighter
    rim inside it as the PC menus' boxes have"""
    return [f'  <defs><linearGradient id="body" x1="0" y1="0" x2="0" y2="1">',
            f'    <stop offset="0" stop-color="{HOST_DARK}"/>', f'    <stop offset="1" stop-color="{HOST_DEEP}"/>',
            "  </linearGradient></defs>",
            f'  <rect x="1" y="1" width="{width - 2}" height="{height - 2}" rx="{radius}" fill="url(#body)" '
            f'fill-opacity="{fill_opacity}"/>',
            *([f'  <rect x="3" y="3" width="{width - 6}" height="{height - 6}" rx="{max(radius - 2, 1)}" fill="none" '
               f'stroke="#9fd0ff" stroke-opacity="0.18" stroke-width="1"/>'] if glow else []),
            f'  <rect x="1" y="1" width="{width - 2}" height="{height - 2}" rx="{radius}" fill="none" '
            f'stroke="{HOST_BLUE}" stroke-width="2"/>']


def _host_arrow(x: float, y: float, size: float, direction: str, color: str = HOST_BLUE) -> str:
    """a small solid triangle pointing left, right, up or down, its middle at x, y"""
    points = {"right": [(x - size / 2, y - size), (x + size / 2, y), (x - size / 2, y + size)],
              "left": [(x + size / 2, y - size), (x - size / 2, y), (x + size / 2, y + size)],
              "up": [(x - size, y + size / 2), (x, y - size / 2), (x + size, y + size / 2)],
              "down": [(x - size, y - size / 2), (x, y + size / 2), (x + size, y - size / 2)]}[direction]
    return f'  <polygon points="{" ".join(f"{px:.2f},{py:.2f}" for px, py in points)}" fill="{color}"/>'


def _host_band(width: int, height: int, frame: int) -> str:
    """a row's background: nothing (0), the row chosen's band with its arrow
    (1), a round picked up to be moved, with its up and down arrows (2)"""
    if frame == 0:
        return _host_svg(width, height, [])
    body = [f'  <rect x="1" y="1" width="{width - 2}" height="{height - 2}" rx="4" '
            f'fill="{HOST_BLUE}" fill-opacity="{0.22 if frame == 1 else 0.42}"/>',
            f'  <rect x="1" y="1" width="{width - 2}" height="{height - 2}" rx="4" fill="none" stroke="{HOST_BLUE}" '
            f'stroke-opacity="0.6" stroke-width="1"/>',
            _host_arrow(8, height / 2, 5, "right", "#5fb4ff")]
    if frame == 2:
        body += [_host_arrow(width - 12, height / 2 - 6, 4, "up", "#ffffff"),
                 _host_arrow(width - 12, height / 2 + 6, 4, "down", "#ffffff")]
    return _host_svg(width, height, body)


def host_pictures() -> list:
    """the Host Server screens' pictures (ce_menus.py draws them): the tabs,
    the chooser, the panels, the rows' bands and the pill buttons"""
    # (a tab: its column's, lit (1) while the focus is in it)
    tabs = []
    for lit in (False, True):
        body = _host_box(HOST_COLUMN_WIDTH, 28, 10, 0.9)
        if lit:
            body.append(f'  <rect x="2" y="2" width="{HOST_COLUMN_WIDTH - 4}" height="24" rx="9" fill="{HOST_BLUE}" '
                        'fill-opacity="0.5"/>')
        tabs.append((_host_svg(HOST_COLUMN_WIDTH, 28, body), HOST_COLUMN_WIDTH, 28))
    pictures = [(f"{HOST}/tab", tabs)]
    height = HOST_PANEL_BOTTOM - HOST_PANEL_Y
    pictures.append((f"{HOST}/panel", [(_host_svg(HOST_COLUMN_WIDTH, height,
                                                  _host_box(HOST_COLUMN_WIDTH, height, 12, 0.72)),
                                        HOST_COLUMN_WIDTH, height)]))
    # (the bands and the pills have three frames, so that the game's lists
    # leave them be: menu_functions.c's host_list_update lights the one
    # chosen only in the list the focus is in)
    pictures.append((f"{HOST}/row", [(_host_band(HOST_ROW_WIDTH, HOST_ROW_HEIGHT, frame), HOST_ROW_WIDTH,
                                      HOST_ROW_HEIGHT) for frame in range(3)]))
    pictures.append((f"{HOST}/entry_row", [(_host_band(HOST_ROW_WIDTH, HOST_ENTRY_HEIGHT, frame), HOST_ROW_WIDTH,
                                            HOST_ENTRY_HEIGHT) for frame in range(3)]))
    for width in HOST_PILL_WIDTHS:
        frames = []
        for focused in (False, True, True):
            body = _host_box(width, 24, 11, 0.9, glow=False)
            if focused:
                body.append(f'  <rect x="2" y="2" width="{width - 4}" height="20" rx="10" fill="{HOST_BLUE}" '
                            'fill-opacity="0.45"/>')
            frames.append((_host_svg(width, 24, body), width, 24))
        pictures.append((f"{HOST}/pill_{width}", frames))
    return pictures
# Server Settings' rows: a label, the setting, its choices (shown, written),
# and its help; None for a value typed (A: its keyboard, the function)
HOST_SETTINGS = [
    ("SERVER NAME:", "server.name", None, "The server's name in the lists of games (15\\ncharacters), needed to host. Enter sets it.",
     "port host edit server name", "server_name"),
    ("PASSWORD:", "server.password", None, "Players must type it to join; NONE for an open\\nserver. Enter sets it.",
     "port host edit server password", "password"),
    ("LISTING:", "server.public", [("PUBLIC", "true"), ("PRIVATE", "false")],
     "PUBLIC: listed in everyone's server browser.\\nPRIVATE: joined on the LAN or by its invite.", None, None),
    ("MAXIMUM PLAYERS:", "server.max_players", [(str(count), str(count)) for count in (2, 4, 8, 12, 16, 24, 32, 48, 64)],
     "The most players the server takes.", None, None),
    ("PLAYERS TO START:", "server.min_players", [(str(count), str(count)) for count in (1, 2, 4, 6, 8)],
     "Players in the lobby before it counts down to the\\nnext round.", None, None),
    ("LOBBY COUNTDOWN:", "server.lobby_seconds", [(f"{seconds} S", str(seconds)) for seconds in (5, 10, 15, 30, 60)],
     "Seconds the lobby counts down once enough players\\nare in.", None, None),
    ("MAP SHARING:", "network.map_share", [("ON", "true"), ("OFF", "false")],
     "Players who join without a Custom Edition map\\ndownload it from the server.", None, None),
    ("UPLOAD LIMIT:", "network.map_share_upload",
     [(f"{kb} KB/S" if kb < 1024 else f"{kb // 1024} MB/S", str(kb)) for kb in MAP_SHARE_UPLOADS],
     "The most the server sends of maps, so that the\\ngame keeps the rest of the upload.", None, None),
    ("VOTE KICKING:", "network.votekick", [("ON", "true"), ("OFF", "false")],
     "Players can vote to kick a player from the server.", None, None),
    ("MESSAGE OF THE DAY:", "server.motd", None, "A notice each player is shown on joining; NONE\\nfor none. Enter sets it.",
     "port host edit motd", "motd"),
]
# B on a screen with a text field: the typing cancelled, else back
# Round Options' rows: the gametype editor's screens, as Server Setup's
# (SETUP_OPTION_SCREENS) but its gametype's row
HOST_ROUND_OPTIONS = [
    ("player_options", "PLAYER OPTIONS", "player_options_edit/player_options_screen"),
    ("item_options", "ITEM OPTIONS", "item_options_edit/item_options_screen"),
    ("vehicle_options", "VEHICLE OPTIONS", "vehicle_options_edit/vehicle_options_screen"),
    ("indicator_options", "INDICATOR OPTIONS", "indicator_options_edit/indicator_options_screen"),
    ("team_options", "TEAMPLAY OPTIONS", "teamplay_options_edit/teamplay_options_screen"),
]

HOST_BACK = ['<on event="b" run="port host back" back="true"/>', '<on event="back" run="port host back" back="true"/>']


def _host_text(name: str, x: int, y: int, width: int, height: int, text, font: str = "large",
               color: str = HOST_TEXT, align=None, text_y: int = 0, text_x: int = 0) -> list:
    """a text of the Host screens (its own words, or None: the game's)"""
    return _widget(name, [("type", "text"), ("controller", 1), ("left", x), ("top", y), ("width", width),
                          ("height", height), ("text", text), ("font", f"ui\\{font}_ui"), ("color", color),
                          ("align", align), ("text_x", text_x or None), ("text_y", text_y or None),
                          ("text_flags", "no_focus_test")], [])


def _host_picture(name: str, x: int, y: int, width: int, height: int, bitmap: str) -> list:
    return _widget(name, [("controller", 1), ("left", x), ("top", y), ("width", width), ("height", height),
                          ("bitmap", bitmap)], [])


def _host_frame(base: str, key: str, x: int, title: str, panel: str, panel_top: int) -> list:
    """a column's tab, with its title, and its panel"""
    lines = _widget(f"{base}/{key}_tab", [("type", "text"), ("controller", 1), ("left", x), ("top", HOST_TAB_Y),
                                          ("width", HOST_COLUMN_WIDTH), ("height", 28), ("bitmap", f"{HOST}/tab"),
                                          ("text", title), ("font", "ui\\large_ui"), ("color", HOST_WHITE),
                                          ("align", "center"), ("text_y", 4), ("text_flags", "no_focus_test")], [])
    lines += _host_picture(f"{base}/{key}_panel", x, panel_top, HOST_COLUMN_WIDTH, HOST_PANEL_BOTTOM - panel_top,
                           f"{HOST}/{panel}")
    return lines


# (START's picture on each console: browser_hint_pictures)
HOST_START_PICTURES = {"switch": "hints/switch_plus", "ps5": "hints/ps5_options"}


def _host_hints(base: str, hints: list, platform=None, suffix: str = "") -> list:
    """the footer's buttons, each its picture and what it does, the last
    ending at the right column's right edge (left-aligned each, so that the
    picture stays beside its words); a hint whose text starts with
    "%start-button" has the console's own picture of START (the menus' text
    has none) before its words. For the platforms given (suffix naming
    their widgets), or all"""
    lines, children = [], []
    widths = [22 + 7 * len(text.split(" ", 1)[1]) for _, text in hints]
    x = HOST_RIGHT_X + HOST_COLUMN_WIDTH - sum(widths) - 14 * (len(hints) - 1)
    for (key, text), width in zip(hints, widths):
        name = f"{base}/hint_{key}{suffix}"
        if text.startswith("%start-button "):
            lines += _host_text(name, x + 20, 418, width, 24, text.split(" ", 1)[1], "small", HOST_WHITE, text_y=4)
            for console, bitmap in HOST_START_PICTURES.items():
                lines += _widget(f"{name}_{console}", [("controller", 1), ("left", x + 2), ("top", 422), ("width", 14),
                                                       ("height", 14), ("bitmap", bitmap)], [])
                children.append(f'<child widget="{name}_{console}" platform="{console}"/>')
        else:
            lines += _host_text(name, x, 418, width + 8, 24, text, "small", HOST_WHITE, text_y=4)
        children.append(f'<child{attributes([("widget", name), ("platform", platform)])}/>')
        x += width + 14
    return lines, children


def _host_row(name: str, height: int, bitmap: str, handlers: list, texts: list) -> list:
    """a row of one of the Host screens' lists (host_list_update's list_item_N:
    its band's frame by its state, its words list_item_text, and a round's
    gametype under them, list_item_detail)"""
    return _widget(name, [("width", HOST_ROW_WIDTH), ("height", height), ("bitmap", bitmap)],
                   handlers + ['<on event="left_mouse" run="mouse emit accept event"/>'] +
                   [f'<child widget="{text}"/>' for text in texts])


def _host_pill(name: str, width: int, text: str, handlers: list) -> list:
    return _widget(name, [("type", "text"), ("width", width), ("height", 24), ("bitmap", f"{HOST}/pill_{width}"),
                          ("text", text), ("font", "ui\\small_ui"), ("color", HOST_WHITE), ("align", "center"),
                          ("text_y", 4)], handlers + ['<on event="left_mouse" run="mouse emit accept event"/>'])


def _host() -> list:
    lines = _widget(f"{MT}/multiplayer_type_host_item",
                    [("type", "text"), ("left", 51), ("width", 232), ("height", 32), ("bitmap", "bitmaps/list_item_bkd"),
                     ("string_list", f"{MT}/multiplayer_options"), ("string_index", 8), ("font", "ui\\large_ui"),
                     ("color", "#FF2896FF"), ("text_x", 13), ("text_y", 5)],
                    [f'<on event="a" open="{HOST}/host_screen"/>', f'<on event="start" open="{HOST}/host_screen"/>',
                     '<on event="left_mouse" run="mouse emit accept event"/>'])
    # (the rows' words: a row's, a round's map and its gametype under it)
    lines += _host_text(f"{HOST}/rows/list_item_text", 0, 0, HOST_ROW_WIDTH, HOST_ROW_HEIGHT, None, text_x=22,
                        text_y=4)
    # (large_ui's lines are 21 apart: a box less tall than that shows none)
    lines += _host_text(f"{HOST}/entries/list_item_text", 0, 0, HOST_ROW_WIDTH, 22, None, text_x=22, text_y=2)
    lines += _host_text(f"{HOST}/entries/list_item_detail", 0, 19, HOST_ROW_WIDTH, 17, None, "small", text_x=40)

    # the Host Hub: the playlists on the left, the one chosen on the right
    hub = f"{HOST}/hub"
    # (the consoles': their controller alone, START's picture their own and
    # no pills, so that the rows are all there is to choose; the others' the
    # pills, START unnamed)
    hints, hint_children = _host_hints(hub, [("host", "%a-button =HOST"), ("edit", "%x-button =EDIT"),
                                             ("delete", "%y-button =DELETE"), ("settings", "%start-button =SETTINGS"),
                                             ("back", "%b-button =BACK")], "switch ps5", "_console")
    other_hints, other_children = _host_hints(hub, [("host", "%a-button =HOST"), ("edit", "%x-button =EDIT"),
                                                    ("delete", "%y-button =DELETE"), ("back", "%b-button =BACK")],
                                              "desktop android web")
    hints += other_hints
    hint_children += other_children
    lines += _widget(f"{HOST}/host_screen", [("width", 640), ("height", 480),
                                             ("flags", "pass_unhandled_to_focused_child"),
                                             ("bitmap", "bitmaps/gradient")],
                     ['<on event="b" back="true"/>', '<on event="back" back="true"/>',
                      f'<child widget="{hub}/title"/>', f'<child widget="{hub}/playlists_tab"/>',
                      f'<child widget="{hub}/playlists_panel"/>', f'<child widget="{hub}/preview_tab"/>',
                      f'<child widget="{hub}/preview_panel"/>', f'<child widget="{HOST}/playlist_list"/>',
                      *hint_children])
    lines += _host_text(f"{hub}/title", 0, 20, 640, 32, "HOST SERVER", color=HOST_BLUE, align="center")
    lines += _host_frame(hub, "playlists", HOST_LEFT_X, "PLAYLISTS", "panel", HOST_PANEL_Y)
    lines += _host_frame(hub, "preview", HOST_RIGHT_X, "PLAYLIST PREVIEW", "panel", HOST_PANEL_Y)
    lines += hints
    rows = [f'<child widget="{hub}/list_item_{index}" x="{HOST_LEFT_X + 10}" y="{HOST_PANEL_Y + 8 + 28 * index}"/>'
            for index in range(HOST_ROWS)]
    # (the pills, under the preview: the list's, after its rows)
    pills = [("button_edit", "EDIT", "port host edit", f"{HOST}/builder_screen"),
             ("button_delete", "DELETE", "port host delete", None),
             ("button_settings", "SETTINGS", None, f"{HOST}/settings/settings_screen")]
    pill_x = HOST_RIGHT_X + (HOST_COLUMN_WIDTH - 3 * HOST_PILL_WIDTHS[1] - 2 * 6) // 2
    rows += [f'<child widget="{hub}/{key}" x="{pill_x + index * (HOST_PILL_WIDTHS[1] + 6)}" y="{HOST_PANEL_BOTTOM - 34}" '
             'platform="desktop android web"/>' for index, (key, *_) in enumerate(pills)]
    lines += _widget(f"{HOST}/playlist_list",
                     [("type", "column_list"), ("width", 640), ("height", 480),
                      ("flags", "pass_unhandled_to_focused_child up_down_tabs_children"),
                      ("description", f"{HOST}/playlist_details")],
                     ['<data input="port host playlists update"/>',
                      '<on event="created" run="port host init"/>',
                      f'<on event="x" run="port host edit" open="{HOST}/builder_screen"/>',
                      '<on event="y" run="port host delete"/>',
                      f'<on event="start" open="{HOST}/settings/settings_screen"/>', *rows])
    for index in range(HOST_ROWS):
        lines += _host_row(f"{hub}/list_item_{index}", HOST_ROW_HEIGHT, f"{HOST}/row",
                           [f'<on event="a" run="port host choose" open="{HOST}/builder_screen"/>'],
                           [f"{HOST}/rows/list_item_text"])
    for key, text, function, target in pills:
        handlers = [f'<on event="{event}"{attributes([("run", function), ("open", target)])}/>' for event in ("a",)]
        lines += _host_pill(f"{hub}/{key}", HOST_PILL_WIDTHS[1], text, handlers)
    # (in the preview: the playlist's name and its rounds)
    lines += _widget(f"{HOST}/playlist_details", [("width", 640), ("height", 480)],
                     [f'<child widget="{HOST}/playlist_details_name"/>', f'<child widget="{HOST}/playlist_details_text"/>'])
    lines += _host_text(f"{HOST}/playlist_details_name", HOST_RIGHT_X + 16, HOST_PANEL_Y + 10, HOST_COLUMN_WIDTH - 32,
                        24, None, color=HOST_WHITE)
    lines += _host_text(f"{HOST}/playlist_details_text", HOST_RIGHT_X + 16, HOST_PANEL_Y + 40, HOST_COLUMN_WIDTH - 32,
                        HOST_PANEL_BOTTOM - HOST_PANEL_Y - 84, None, "small")

    # the Playlist Builder: the maps (MULTIPLAYER's or CUSTOM MAPS', the
    # chooser over them) and the playlist's rounds side by side, left and
    # right going from one to the other (the screen's), up and down through
    # each; X saves it
    builder = f"{HOST}/builder"
    hints, hint_children = _host_hints(builder, [("save", "%x-button =SAVE PLAYLIST"), ("select", "%a-button =SELECT"),
                                                 ("back", "%b-button =BACK")])
    # (the consoles': the maps' kind a label over the list, not a row to
    # choose, the shoulders changing it, their hint at the left of the bar
    # while the focus is in the maps: menu_functions.c's host_maps_update)
    kind_x = HOST_LEFT_X + 4
    kind_children = [f'<child widget="{builder}/kind_label" x="{HOST_LEFT_X + 10}" y="{HOST_PANEL_Y + 8}" '
                     'platform="switch ps5"/>',
                     f'<child widget="{builder}/hint_kind" x="{kind_x + 34}" y="418" platform="switch ps5"/>']
    for console, pictures in (("switch", ("switch_l", "switch_r")), ("ps5", ("ps5_l1", "ps5_r1"))):
        for index, (side, picture) in enumerate(zip(("l", "r"), pictures)):
            name = f"{builder}/hint_kind_{side}_{console}"
            lines += _widget(name, [("controller", 1), ("width", 14), ("height", 14), ("bitmap", f"hints/{picture}")],
                             [])
            kind_children.append(f'<child widget="{name}" x="{kind_x + 16 * index}" y="422" platform="{console}"/>')
    # (Y removing the round the focus is on: its hint in the same place,
    # while the focus is on a round, menu_functions.c's host_entries_update)
    kind_children.append(f'<child widget="{builder}/hint_remove" x="{kind_x}" y="418"/>')
    lines += _host_text(f"{builder}/hint_remove", 0, 0, 100, 24, "%y-button =REMOVE", "small", HOST_WHITE, text_y=4)
    lines += _host_text(f"{builder}/hint_kind", 0, 0, 120, 24, "MAP TYPE", "small", HOST_WHITE, text_y=4)
    lines += _host_text(f"{builder}/kind_label", 0, 0, HOST_ROW_WIDTH, HOST_ROW_HEIGHT, None, text_x=22, text_y=4)
    lines += _widget(f"{HOST}/builder_screen", [("width", 640), ("height", 480),
                                                ("flags", "pass_unhandled_to_focused_child left_right_tabs_children"),
                                                ("bitmap", "bitmaps/gradient")],
                     [*HOST_BACK, '<on event="x" run="port host save" back="true"/>',
                      f'<child widget="{builder}/title"/>', f'<child widget="{builder}/maps_tab"/>',
                      f'<child widget="{builder}/maps_panel"/>', f'<child widget="{builder}/entries_tab"/>',
                      f'<child widget="{builder}/entries_panel"/>', f'<child widget="{builder}/status"/>',
                      f'<child widget="{builder}/map_list"/>', f'<child widget="{builder}/entry_list"/>',
                      *hint_children, *kind_children])
    lines += _host_text(f"{builder}/title", 0, 20, 640, 32, None, color=HOST_BLUE, align="center")
    lines += _host_frame(builder, "maps", HOST_LEFT_X, "SELECT MAP", "panel", HOST_PANEL_Y)
    lines += _host_frame(builder, "entries", HOST_RIGHT_X, "CURRENT PLAYLIST", "panel", HOST_PANEL_Y)
    lines += _host_text(f"{builder}/status", HOST_LEFT_X, 50, HOST_RIGHT_X + HOST_COLUMN_WIDTH - HOST_LEFT_X, 18,
                        None, "small", HOST_WHITE, align="center")
    lines += hints
    # (the maps' kind's row first, as the rounds' name's, then the maps)
    rows = [f'<child widget="{builder}/op_kind" x="{HOST_LEFT_X + 10}" y="{HOST_PANEL_Y + 8}" '
            'platform="desktop android web"/>']
    rows += [f'<child widget="{builder}/maps/list_item_{index}" x="{HOST_LEFT_X + 10}" '
             f'y="{HOST_PANEL_Y + 40 + 28 * index}"/>' for index in range(HOST_MAP_ROWS)]
    lines += _widget(f"{builder}/map_list",
                     [("type", "column_list"), ("width", 640), ("height", 480),
                      ("flags", "pass_unhandled_to_focused_child up_down_tabs_children")],
                     ['<data input="port host maps update"/>', '<on event="created" run="port host maps init"/>',
                      '<on event="white" run="port host map kind"/>',
                      '<on event="black" run="port host map kind"/>', *rows])
    # (the maps' kind: MULTIPLAYER or CUSTOM MAPS, A changing it)
    lines += _widget(f"{builder}/op_kind", [("type", "text"), ("width", HOST_ROW_WIDTH), ("height", HOST_ROW_HEIGHT),
                                            ("bitmap", f"{HOST}/row"), ("font", "ui\\large_ui"),
                                            ("color", HOST_TEXT), ("text_x", 22), ("text_y", 4),
                                            ("text_flags", "no_focus_test")],
                     ['<on event="a" run="port host map kind"/>', '<on event="start" run="port host map kind"/>',
                      '<on event="left_mouse" run="mouse emit accept event"/>'])
    for index in range(HOST_MAP_ROWS):
        lines += _host_row(f"{builder}/maps/list_item_{index}", HOST_ROW_HEIGHT, f"{HOST}/row",
                           [f'<on event="a" run="port host map choose" open="{HOST}/gametype_screen"/>',
                            f'<on event="start" run="port host map choose" open="{HOST}/gametype_screen"/>'],
                           [f"{HOST}/rows/list_item_text"])
    # (its name's row first, then the rounds, then REMOVE ALL and REORDER)
    rows = [f'<child widget="{builder}/op_name" x="{HOST_RIGHT_X + 10}" y="{HOST_PANEL_Y + 8}"/>']
    rows += [f'<child widget="{builder}/entries/list_item_{index}" x="{HOST_RIGHT_X + 10}" '
             f'y="{HOST_PANEL_Y + 40 + HOST_ENTRY_HEIGHT * index}"/>' for index in range(HOST_ENTRY_ROWS)]
    pill_x = HOST_RIGHT_X + (HOST_COLUMN_WIDTH - 2 * HOST_PILL_WIDTHS[0] - 8) // 2
    rows += [f'<child widget="{builder}/button_remove_all" x="{pill_x}" y="{HOST_PANEL_BOTTOM - 34}"/>',
             f'<child widget="{builder}/button_reorder" x="{pill_x + HOST_PILL_WIDTHS[0] + 8}" '
             f'y="{HOST_PANEL_BOTTOM - 34}"/>']
    lines += _widget(f"{builder}/entry_list",
                     [("type", "column_list"), ("width", 640), ("height", 480),
                      ("flags", "pass_unhandled_to_focused_child up_down_tabs_children")],
                     ['<data input="port host entries update"/>',
                      '<on event="y" run="port host entry remove"/>',
                      '<on event="white" run="port host entry up"/>', '<on event="black" run="port host entry down"/>',
                      *rows])
    lines += _widget(f"{builder}/op_name", [("type", "text"), ("width", HOST_ROW_WIDTH), ("height", HOST_ROW_HEIGHT),
                                            ("bitmap", f"{HOST}/row")],
                     ['<on event="a" run="port host name edit"/>', '<on event="start" run="port host name edit"/>',
                      '<on event="left_mouse" run="mouse emit accept event"/>',
                      f'<child widget="{builder}/name_value"/>'])
    lines += _host_text(f"{builder}/name_value", 0, 0, HOST_ROW_WIDTH, HOST_ROW_HEIGHT, None, color=HOST_WHITE,
                        text_x=22, text_y=4)
    for index in range(HOST_ENTRY_ROWS):
        lines += _host_row(f"{builder}/entries/list_item_{index}", HOST_ENTRY_HEIGHT, f"{HOST}/entry_row",
                           ['<on event="a" run="port host entry grab"/>', '<on event="up" run="port host entry up"/>',
                            '<on event="down" run="port host entry down"/>'],
                           [f"{HOST}/entries/list_item_text", f"{HOST}/entries/list_item_detail"])
    lines += _host_pill(f"{builder}/button_remove_all", HOST_PILL_WIDTHS[0], "REMOVE ALL",
                        ['<on event="a" run="port host remove all"/>'])
    lines += _host_pill(f"{builder}/button_reorder", HOST_PILL_WIDTHS[0], "REORDER",
                        ['<on event="a" run="port host reorder"/>'])

    # Select Gametype: the gametypes a round can play, A opening Round
    # Options for the round
    gametype = f"{HOST}/gametype"
    x = (640 - HOST_COLUMN_WIDTH) // 2
    hints, hint_children = _host_hints(gametype, [("select", "%a-button =SELECT"), ("back", "%b-button =BACK")])
    lines += _widget(f"{HOST}/gametype_screen", [("width", 640), ("height", 480),
                                                 ("flags", "pass_unhandled_to_focused_child"),
                                                 ("bitmap", "bitmaps/gradient")],
                     ['<on event="b" back="true"/>', '<on event="back" back="true"/>',
                      f'<child widget="{gametype}/title"/>', f'<child widget="{gametype}/types_tab"/>',
                      f'<child widget="{gametype}/types_panel"/>', f'<child widget="{gametype}/gametype_list"/>',
                      *hint_children])
    lines += _host_text(f"{gametype}/title", 0, 20, 640, 32, "SELECT GAME TYPE", color=HOST_BLUE, align="center")
    lines += _host_frame(gametype, "types", x, None, "panel", HOST_PANEL_Y)
    lines += hints
    rows = [f'<child widget="{gametype}/list_item_{index}" x="{x + 10}" y="{HOST_PANEL_Y + 10 + 28 * index}"/>'
            for index in range(HOST_GAMETYPE_ROWS)]
    lines += _widget(f"{gametype}/gametype_list",
                     [("type", "column_list"), ("width", 640), ("height", 480),
                      ("flags", "pass_unhandled_to_focused_child up_down_tabs_children")],
                     ['<data input="port host gametypes update"/>', *rows])
    for index in range(HOST_GAMETYPE_ROWS):
        lines += _host_row(f"{gametype}/list_item_{index}", HOST_ROW_HEIGHT, f"{HOST}/row",
                           [f'<on event="a" run="port host gametype choose" open="{HOST}/round_screen"/>',
                            f'<on event="start" run="port host gametype choose" open="{HOST}/round_screen"/>'],
                           [f"{HOST}/rows/list_item_text"])

    # Round Options: the round's own options, the gametype editor's screens
    # (Server Setup's) editing a copy of its gametype, whose changes are the
    # round's rules (menu_functions.c's host_round_add); ADD ROUND (X) adds
    # it and goes back to the Builder, B back to Select Gametype
    round_base = f"{HOST}/round"
    hints, hint_children = _host_hints(round_base, [("add", "%x-button =ADD ROUND"), ("select", "%a-button =SELECT"),
                                                    ("back", "%b-button =BACK")])
    lines += _widget(f"{HOST}/round_screen", [("width", 640), ("height", 480),
                                              ("flags", "pass_unhandled_to_focused_child"),
                                              ("bitmap", "bitmaps/gradient")],
                     ['<on event="b" run="port host round back" back="true"/>',
                      '<on event="back" run="port host round back" back="true"/>',
                      '<on event="x" run="port host round add" back="true"/>',
                      f'<child widget="{round_base}/title"/>', f'<child widget="{round_base}/options_tab"/>',
                      f'<child widget="{round_base}/options_panel"/>', f'<child widget="{round_base}/status"/>',
                      f'<child widget="{round_base}/option_list"/>', *hint_children])
    lines += _host_text(f"{round_base}/title", 0, 20, 640, 32, "ROUND OPTIONS", color=HOST_BLUE, align="center")
    lines += _host_frame(round_base, "options", x, None, "panel", HOST_PANEL_Y)
    lines += _host_text(f"{round_base}/status", HOST_LEFT_X, 50, HOST_RIGHT_X + HOST_COLUMN_WIDTH - HOST_LEFT_X, 18,
                        None, "small", HOST_WHITE, align="center")
    lines += hints
    rows = [f'<child widget="{round_base}/op_{key}" x="{x + 10}" y="{HOST_PANEL_Y + 10 + 28 * index}"/>'
            for index, (key, _, _) in enumerate(HOST_ROUND_OPTIONS)]
    rows.append(f'<child widget="{round_base}/button_add" x="{x + (HOST_COLUMN_WIDTH - HOST_PILL_WIDTHS[0]) // 2}" '
                f'y="{HOST_PANEL_BOTTOM - 34}"/>')
    lines += _widget(f"{round_base}/option_list",
                     [("type", "column_list"), ("width", 640), ("height", 480),
                      ("flags", "pass_unhandled_to_focused_child up_down_tabs_children")],
                     ['<data input="port host round update"/>', *rows])
    for key, title, screen in HOST_ROUND_OPTIONS:
        target = f"main_menu/settings_select/multiplayer_setup/{screen}"
        lines += _widget(f"{round_base}/op_{key}", [("type", "text"), ("width", HOST_ROW_WIDTH),
                                                    ("height", HOST_ROW_HEIGHT), ("bitmap", f"{HOST}/row"),
                                                    ("text", title), ("font", "ui\\large_ui"), ("color", HOST_TEXT),
                                                    ("text_x", 22), ("text_y", 4), ("text_flags", "no_focus_test")],
                         [f'<on event="a" run="port host round edit" open="{target}"/>',
                          f'<on event="start" run="port host round edit" open="{target}"/>',
                          '<on event="left_mouse" run="mouse emit accept event"/>'])
    lines += _host_pill(f"{round_base}/button_add", HOST_PILL_WIDTHS[0], "ADD ROUND",
                        ['<on event="a" run="port host round add" back="true"/>'])

    # Server Settings, as a settings screen: spinners writing config.toml
    # at OK, the values typed at once
    base = f"{HOST}/settings"
    # (ten rows, closer together, as Create Game's: the help above the buttons)
    spec = {"screen": "settings_screen", "spacing": 24, "help_top": 330,
            "header": ("header_settings", f"{MT}/server_settings/header_server_settings")}
    rows, extra = [], []
    for index, (label, setting, choices, _, function, key) in enumerate(HOST_SETTINGS):
        if choices is None:
            extra += _value_row(base, key, index, function)
            rows.append((f"{base}/op_{key}", None))
            continue
        key = setting.split(".", 1)[1]
        extra += _widget(f"{base}/op_{key}", [("width", 512), ("height", 28),
                                              ("flags", "pass_unhandled_to_focused_child"),
                                              ("bitmap", "bitmaps/option_bkds"), ("color", "#FF2896FF")],
                         [f'<child widget="{base}/{key}_label"/>', f'<child widget="{base}/{key}_spinner" x="320" y="1"/>'])
        extra += _widget(f"{base}/{key}_label", [("type", "text"), ("controller", 1), ("width", 300), ("height", 22),
                                                 ("string_list", f"{base}/labels"), ("string_index", index),
                                                 ("font", "ui\\large_ui"), ("color", "#FF2896FF"), ("text_x", 13),
                                                 ("text_y", 4)], [])
        extra += _widget(f"{base}/{key}_spinner",
                         [("type", "spinner"), ("left", 3), ("top", 2), ("width", 147), ("height", 20),
                          ("flags", "pass_unhandled_to_focused_child left_right_tabs_items"),
                          ("strings", "|".join(shown for shown, _ in choices)), ("setting", setting),
                          ("values", "|".join(value for _, value in choices)), ("font", "ui\\large_ui"),
                          ("color", "#FF2896FF"), ("align", "center"), ("text_y", 1),
                          ("header_bitmap", "bitmaps/arrow_sm_left"), ("footer_bitmap", "bitmaps/arrow_sm_right"),
                          ("header_bounds", "7 -6 19 0"), ("footer_bounds", "7 150 19 156")],
                         ['<on event="created" run="port setting load"/>'])
        rows.append((f"{base}/op_{key}", None))
    extra += _button(f"{base}/button_defaults", 3, ['<on event="a" run="port settings defaults"/>',
                                                    '<on event="start" run="port settings defaults"/>'])
    extra += _button(f"{base}/button_ok", 1, ['<on event="a" run="port settings save" back="true"/>',
                                              '<on event="start" run="port settings save" back="true"/>'])
    extra += _strings(f"{base}/labels", [label for label, *_ in HOST_SETTINGS])
    extra += _strings(f"{base}/help_strings", [""] + [help_text for _, _, _, help_text, *_ in HOST_SETTINGS])
    screen = _screen(base, spec, rows, ["port host settings update", "port settings help"], [], extra)
    lines += [line.replace('<on event="b" back="true"/>', HOST_BACK[0])
              .replace('<on event="back" back="true"/>', HOST_BACK[1]) for line in screen]
    return lines


def _item_options_extras() -> list:
    """Item Options' rows of the port's: the map's weapons (YES or NO), the
    loadout, CATEGORY (the weapon set) or CUSTOM (each player's primary and
    secondary weapons), and the frag and plasma grenades each player spawns
    with (DEFAULT, the game's, or a count)"""
    base = "main_menu/settings_select/multiplayer_setup/item_options_edit"
    lines = []
    for key, strings, label in (("map_weapons", "var_map_weapons", 8), ("loadout", "var_loadout", 5),
                                ("primary_weapon", "var_loadout_weapon", 6),
                                ("secondary_weapon", "var_loadout_weapon", 7)):
        lines += _widget(f"{base}/op_{key}", [("width", 512), ("height", 28),
                                               ("flags", "pass_unhandled_to_focused_child"),
                                               ("bitmap", "bitmaps/option_bkds"), ("color", "#FF2896FF")],
                         [f'<child widget="{base}/{key}_label"/>',
                          f'<child widget="{base}/{key}_spinner" x="286" y="1"/>'])
        lines += _widget(f"{base}/{key}_label", [("type", "text"), ("controller", 1), ("width", 300), ("height", 22),
                                                   ("string_list", f"{base}/item_options_labels"),
                                                   ("string_index", label), ("font", "ui\\large_ui"),
                                                   ("color", "#FF2896FF"), ("text_x", 13), ("text_y", 4)], [])
        lines += _widget(f"{base}/{key}_spinner",
                         [("type", "spinner"), ("top", 2), ("width", 206), ("height", 20),
                          ("flags", "pass_unhandled_to_focused_child left_right_tabs_items"),
                          ("string_list", f"{base}/{strings}"), ("font", "ui\\large_ui"), ("color", "#FF2896FF"),
                          ("align", "center"), ("text_y", 4), ("list_flags", "items_from_strings"),
                          ("header_bitmap", "bitmaps/arrow_sm_left"), ("footer_bitmap", "bitmaps/arrow_sm_right"),
                          ("header_bounds", "7 -13 19 -7"), ("footer_bounds", "7 208 19 214")],
                         ['<on event="left_mouse" run="mouse spinner 1wide click"/>'])
    lines += _strings(f"{base}/var_map_weapons", ["YES", "NO"])
    lines += _strings(f"{base}/var_loadout", ["CATEGORY", "CUSTOM"])
    lines += _strings(f"{base}/var_loadout_weapon", LOADOUT_WEAPONS + [LOADOUT_PACK_WEAPON])
    return lines


def _vehicle_option_row(key: str, label_index: int) -> list:
    """an on/off rule in the gametype's Vehicle Options"""
    base = VEHICLE_EDIT
    lines = []
    lines += _widget(f"{base}/op_{key}", [("width", 512), ("height", 28),
        ("flags", "pass_unhandled_to_focused_child"), ("bitmap", "bitmaps/option_bkds"),
        ("color", "#FF2896FF")], [f'<child widget="{base}/{key}_label"/>',
        f'<child widget="{base}/{key}_spinner" x="286" y="1"/>'])
    lines += _widget(f"{base}/{key}_label", [("type", "text"), ("controller", 1),
        ("width", 280), ("height", 22), ("string_list", f"{base}/vehicle_options_labels"),
        ("string_index", label_index), ("font", "ui\\large_ui"), ("color", "#FF2896FF"),
        ("text_x", 13), ("text_y", 4)], [])
    lines += _widget(f"{base}/{key}_spinner", [("type", "spinner"), ("top", 2),
        ("width", 206), ("height", 20), ("flags", "pass_unhandled_to_focused_child left_right_tabs_items"),
        ("string_list", f"{base}/var_{key}"), ("font", "ui\\large_ui"),
        ("color", "#FF2896FF"), ("align", "center"), ("text_y", 4),
        ("list_flags", "items_from_strings"), ("header_bitmap", "bitmaps/arrow_sm_left"),
        ("footer_bitmap", "bitmaps/arrow_sm_right"), ("header_bounds", "7 -13 19 -7"),
        ("footer_bounds", "7 208 19 214")], ['<on event="left_mouse" run="mouse spinner 1wide click"/>'])
    lines += _strings(f"{base}/var_{key}", ["ON", "OFF"])
    return lines


def _player_options_extras() -> list:
    """The host's aim-assist policy, shield effects and third person,
    hidden while editing saved gametypes."""
    base = PLAYER_EDIT
    lines = []
    lines += _setup_option_rows(base, "host", [
        ("aim_assist", "AIM ASSIST:", ["ALLOWED", "BLOCK M+KB"], AIM_ASSIST_HELP)], 28)
    screen = f"{base}/shield"
    lines += _widget(f"{base}/op_shield_effects", [("type", "text"), ("width", 512), ("height", 28),
        ("bitmap", "bitmaps/option_bkds"), ("color", "#FF2896FF"), ("text", "SHIELD EFFECTS:"),
        ("font", "ui\\large_ui"), ("text_x", 13), ("text_y", 4)],
        [f'<on event="a" open="{screen}/shield_screen"/>',
         f'<on event="start" open="{screen}/shield_screen"/>',
         '<on event="left_mouse" run="mouse emit accept event"/>'])
    lines += _setup_option_rows(base, "host_third", [
        ("third_person", "THIRD PERSON:", THIRD_PERSON_WORDS, THIRD_PERSON_HELP)], 28)
    rows = [
        ("shield_look", "SHIELD LOOK:", ["FORCED OFF", "PLAYER'S CHOICE"], [
            "Everyone sees Classic shields. Maps with\\ncustom shields keep their own look.",
            "Players choose Classic or Enhanced under\\nVideo Setup > Extra Effects."]),
        ("shield_effects", "GLOW & OVERSHIELD:", SHIELD_EFFECTS, SHIELD_EFFECTS_HELP),
    ]
    lines += _setup_option_screen(screen, "shield", rows, title="SHIELD EFFECTS")
    return lines


def _opence_options() -> list:
    """the gametype editor's OPENCE OPTIONS: its row, after the editor's own
    (as they are laid out), and its screen, as the gametype's options' are
    (_setup_option_screen), its spinners the gametype's (menu_functions.c's
    gametype_options), its header its words (no picture of its own)"""
    lines = _setup_option_screen(OPENCE_EDIT, "opence", OPENCE_ROWS)
    lines = [line.replace("port setup options init", "mp profile init opence options")
             .replace("port setup options save", "mp profile set opence options")
             .replace(f'bitmap="{OPENCE_EDIT}/header_opence"',
                      'type="text" text="OPENCE OPTIONS" font="ui\\large_ui" color="#FFFFFFFF" text_x="13" text_y="16"')
             for line in lines]
    # (the editor's row in OPENCE OPTIONS' place: its rows are GAME OPTIONS'
    # now, _game_options; TAG PROFILE, the Tag Injector multiplayer profile
    # the gametype plays, which hosting it takes in place of the game's TAG
    # PROFILE screen: menu_functions.c's gametype_tag_profile_open)
    lines += _widget(OPENCE_ITEM, [("type", "text"), ("left", 51), ("top", 309), ("width", 232), ("height", 32),
                                   ("bitmap", "bitmaps/list_item_bkd"), ("text", "TAG PROFILE"),
                                   ("font", "ui\\large_ui"), ("color", "#FF2896FF"), ("text_x", 13), ("text_y", 5)],
                     ['<on event="a" run="mp gametype tag profile"/>',
                      '<on event="start" run="mp gametype tag profile"/>',
                      '<on event="left_mouse" run="mouse emit accept event"/>'])
    return lines


def _pc_menus() -> tuple:
    """the PC version's menus as tools/ce_menus.py wrote them (its widgets by
    name, and its string lists' words by name), for the screens made of its
    rows: GAME OPTIONS' engines'"""
    import xml.etree.ElementTree as ElementTree

    folder = Path(__file__).resolve().parent.parent / "port/assets/menus/ce"
    widgets, strings = {}, {}
    for path in sorted(folder.glob("*.xml")):
        root = ElementTree.parse(path).getroot()
        for widget in root.iter("widget"):
            widgets[widget.get("name")] = widget
        for string_list in root.iter("strings"):
            strings[string_list.get("name")] = [string.get("text") for string in string_list.findall("string")]
    return widgets, strings


def _game_options() -> list:
    """the gametype editor's GAME OPTIONS for a gametype that is not
    Firefight's (GAME_OPTIONS_EDIT): BASE GAMEMODE (A: "mp game options
    base"), then OPENCE OPTIONS' rows and each engine screen's, those of the
    gametype shown (menu_functions.c's "mp game options update"), OK setting
    them all ("mp profile set game options"). Its helps: BASE GAMEMODE's,
    OPENCE OPTIONS', then each engine screen's, whole"""
    base = GAME_OPTIONS_EDIT
    widgets, strings = _pc_menus()
    children = ['<data input="mp game options update"/>', '<data input="game settings lists text update"/>',
                '<on event="created" run="mp profile init game options"/>']
    helps = [GAME_OPTIONS_BASE_HELP]
    shown = [f"{base}/op_go_base"]
    shown += [f"{OPENCE_EDIT}/op_{key}" for key, *_ in OPENCE_ROWS]
    helps += [text for *_, row_helps in OPENCE_ROWS for text in row_helps]
    for folder, list_name in GAME_OPTIONS_ENGINES:
        engine_list = widgets.get(f"{PLAYLIST_EDIT}/{folder}/{list_name}")
        if engine_list is None:
            raise SystemExit(f"port_settings: GAME OPTIONS needs {PLAYLIST_EDIT}/{folder}/{list_name} (ce_menus.py)")
        help_list = widgets[engine_list.get("description")].get("string_list")
        shown += [child.get("widget") for child in engine_list.findall("child")
                  if "/op_" in child.get("widget")]
        helps += strings[help_list]
    for index, row in enumerate(shown):
        children.append(f'<child widget="{row}" x="54" y="{73 + 25 * min(index, 13)}"/>')
    children.append(f'<child widget="{base}/game_options_button_bar" y="414"/>')
    lines = _widget(f"{base}/game_options_screen", [("width", 640), ("height", 480),
                                                    ("flags", "pass_unhandled_to_focused_child"),
                                                    ("bitmap", "bitmaps/gradient")],
                    [f'<child widget="{base}/header_game_options"/>', f'<child widget="{base}/game_options_menu"/>'])
    lines += _header(f"{base}/header_game_options", None, title="GAME OPTIONS")
    lines += _widget(f"{base}/game_options_help", [("type", "text"), ("controller", 1), ("left", 68), ("top", 341),
                                                   ("width", 482), ("height", 71),
                                                   ("string_list", f"{base}/cap_game_options"),
                                                   ("font", "ui\\large_ui"), ("color", "#FFFFFFFF")], [])
    lines += _widget(f"{base}/game_options_menu", [("type", "column_list"), ("width", 640), ("height", 480),
                                                   ("flags", "pass_unhandled_to_focused_child up_down_tabs_children"),
                                                   ("description", f"{base}/game_options_help")], children)
    lines += _widget(f"{base}/game_options_button_bar", [("type", "column_list"), ("width", 640), ("height", 28),
                                                         ("flags", "pass_unhandled_to_focused_child "
                                                                   "left_right_tabs_items")],
                     ['<data input="common button bar update"/>',
                      f'<child widget="{base}/game_options_button_ok" x="380" y="1"/>',
                      '<child widget="common_button_cancel" x="510" y="1"/>'])
    lines += _button(f"{base}/game_options_button_ok", 1,
                     ['<on event="a" run="mp profile set game options" back="true"/>',
                      '<on event="start" run="mp profile set game options" back="true"/>'])
    # (BASE GAMEMODE: its label, and its value, the gametype it is, the code's)
    lines += _widget(f"{base}/op_go_base", [("width", 512), ("height", 28), ("flags", "pass_unhandled_to_focused_child"),
                                            ("bitmap", "bitmaps/option_bkds"), ("color", "#FF2896FF")],
                     ['<on event="a" run="mp game options base"/>', '<on event="start" run="mp game options base"/>',
                      '<on event="left_mouse" run="mouse emit accept event"/>',
                      f'<child widget="{base}/go_base_label"/>', f'<child widget="{base}/go_base_value" x="286" y="1"/>'])
    lines += _widget(f"{base}/go_base_label", [("type", "text"), ("controller", 1), ("width", 280), ("height", 22),
                                               ("text", "BASE GAMEMODE:"), ("font", "ui\\large_ui"),
                                               ("color", "#FF2896FF"), ("text_x", 13), ("text_y", 4)], [])
    lines += _widget(f"{base}/go_base_value", [("type", "text"), ("controller", 1), ("left", 2), ("top", 2),
                                               ("width", 206), ("height", 20), ("font", "ui\\large_ui"),
                                               ("color", "#FF2896FF"), ("align", "center"), ("text_y", 4)], [])
    lines += _strings(f"{base}/cap_game_options", helps)
    return lines


def _floodfection_options() -> list:
    """Floodfection's settings (FLOOD_SCREENS): its screen of three, each
    opening its own screen of the gametype's options (as OPENCE OPTIONS'
    are: "mp profile init/set floodfection options"), the help the focused
    row's ("game settings lists text update": menu_functions.c's
    gametype_option_help); and the gametype editor's row opening it, after
    OPENCE OPTIONS"""
    weapons = {"primary_weapon": (LOADOUT_WEAPONS, LOADOUT_HELPS("primary")),
               "secondary_weapon": (LOADOUT_WEAPONS, LOADOUT_HELPS("secondary"))}
    base = FLOOD_EDIT
    lines = []
    for key, title, _, rows in FLOOD_SCREENS:
        rows = [(row_key, label, *weapons[row_key]) if row_key in weapons else (row_key, label, strings, helps)
                for row_key, label, strings, helps in rows]
        screen = _setup_option_screen(f"{base}/{key}", key, rows)
        lines += [line.replace("port setup options init", "mp profile init floodfection options")
                  .replace("port setup options save", "mp profile set floodfection options")
                  .replace(f'bitmap="{base}/{key}/header_{key}"',
                           f'type="text" text="{title}" font="ui\\large_ui" color="#FFFFFFFF" text_x="13" text_y="16"')
                  for line in screen]
    # (the screen of three: rows opening the screens, and BACK)
    children = ['<data input="game settings lists text update"/>']
    for index, (key, *_) in enumerate(FLOOD_SCREENS):
        children.append(f'<child widget="{base}/op_{key}" x="54" y="{73 + 30 * index}"/>')
    children.append(f'<child widget="{base}/floodfection_button_bar" y="414"/>')
    lines += _widget(f"{base}/floodfection_screen", [("width", 640), ("height", 480),
                                                     ("flags", "pass_unhandled_to_focused_child"),
                                                     ("bitmap", "bitmaps/gradient")],
                     [f'<child widget="{base}/header_floodfection"/>', f'<child widget="{base}/floodfection_menu"/>'])
    lines += _widget(f"{base}/header_floodfection", [("type", "text"), ("controller", 1), ("left", 35), ("top", 11),
                                                     ("width", 363), ("height", 59), ("text", "FLOODFECTION"),
                                                     ("font", "ui\\large_ui"), ("color", "#FFFFFFFF"), ("text_x", 13),
                                                     ("text_y", 16)], [])
    lines += _widget(f"{base}/floodfection_help", [("type", "text"), ("controller", 1), ("left", 68), ("top", 341),
                                                   ("width", 482), ("height", 71),
                                                   ("string_list", f"{base}/cap_floodfection"),
                                                   ("font", "ui\\large_ui"), ("color", "#FFFFFFFF")], [])
    lines += _widget(f"{base}/floodfection_menu", [("type", "column_list"), ("width", 640), ("height", 480),
                                                   ("flags", "pass_unhandled_to_focused_child up_down_tabs_children"),
                                                   ("description", f"{base}/floodfection_help")], children)
    lines += _widget(f"{base}/floodfection_button_bar",
                     [("type", "column_list"), ("width", 640), ("height", 28),
                      ("flags", "pass_unhandled_to_focused_child left_right_tabs_items")],
                     [f'<child widget="{base}/floodfection_button_back" x="510" y="1"/>'])
    lines += _text_button(f"{base}/floodfection_button_back", "BACK", ['<on event="a" back="true"/>',
                                                                       '<on event="start" back="true"/>'])
    for index, (key, title, _, _) in enumerate(FLOOD_SCREENS):
        target = f"{base}/{key}/{key}_screen"
        lines += _widget(f"{base}/op_{key}", [("type", "text"), ("width", 512), ("height", 28),
                                              ("bitmap", "bitmaps/option_bkds"), ("text", title),
                                              ("font", "ui\\large_ui"), ("color", "#FF2896FF"), ("text_x", 13),
                                              ("text_y", 4)],
                         [f'<on event="a" open="{target}"/>', f'<on event="start" open="{target}"/>',
                          '<on event="left_mouse" run="mouse emit accept event"/>'])
    lines += _strings(f"{base}/cap_floodfection", [help_text for _, _, help_text, _ in FLOOD_SCREENS])
    # (the gametype editor's row, below OPENCE OPTIONS: shown for a
    # Floodfection gametype, menu_functions.c's playlist_edit_description)
    lines += _widget(FLOOD_ITEM, [("type", "text"), ("left", 51), ("top", 342), ("width", 232), ("height", 32),
                                  ("bitmap", "bitmaps/list_item_bkd"), ("text", "FLOODFECTION"),
                                  ("font", "ui\\large_ui"), ("color", "#FF2896FF"), ("text_x", 13), ("text_y", 5)],
                     [f'<on event="a" open="{base}/floodfection_screen"/>',
                      f'<on event="start" open="{base}/floodfection_screen"/>',
                      '<on event="left_mouse" run="mouse emit accept event"/>'])
    return lines


def _teamplay_options_extras() -> list:
    """Teamplay Options' rows of the port's: the gametype's FORCE TEAM
    SPAWNS (game_engine.c), then the host's voice chat
    (port/linux/game/network_voice.c) and vote kicks (network_votekick.c),
    in Server Setup's copy only (menu_functions.c's gametype_options_init),
    kept in config.toml"""
    lines = []
    for index, (key, label, strings, _) in enumerate(TEAMPLAY_EXTRA_ROWS):
        lines += _widget(f"{TEAMPLAY_EDIT}/op_{key}", [("width", 512), ("height", 28),
                                                       ("flags", "pass_unhandled_to_focused_child"),
                                                       ("bitmap", "bitmaps/option_bkds"), ("color", "#FF2896FF")],
                         [f'<child widget="{TEAMPLAY_EDIT}/{key}_label"/>',
                          f'<child widget="{TEAMPLAY_EDIT}/{key}_spinner" x="286" y="1"/>'])
        lines += _widget(f"{TEAMPLAY_EDIT}/{key}_label", [("type", "text"), ("controller", 1), ("width", 300),
                                                          ("height", 22),
                                                          ("string_list", f"{TEAMPLAY_EDIT}/teamplay_options_labels"),
                                                          ("string_index", 3 + index), ("font", "ui\\large_ui"),
                                                          ("color", "#FF2896FF"), ("text_x", 13), ("text_y", 4)], [])
        lines += _widget(f"{TEAMPLAY_EDIT}/{key}_spinner",
                         [("type", "spinner"), ("top", 2), ("width", 206), ("height", 20),
                          ("flags", "pass_unhandled_to_focused_child left_right_tabs_items"),
                          ("string_list", f"{TEAMPLAY_EDIT}/var_{key}"), ("font", "ui\\large_ui"),
                          ("color", "#FF2896FF"), ("align", "center"), ("text_y", 4),
                          ("list_flags", "items_from_strings"),
                          ("header_bitmap", "bitmaps/arrow_sm_left"), ("footer_bitmap", "bitmaps/arrow_sm_right"),
                          ("header_bounds", "7 -13 19 -7"), ("footer_bounds", "7 208 19 214")],
                         ['<on event="left_mouse" run="mouse spinner 1wide click"/>'])
        lines += _strings(f"{TEAMPLAY_EDIT}/var_{key}", strings)
    return lines


def _map_kind() -> list:
    """the map lists' first row (New Game's and the Map screen's), as the
    gametype list's chooser: a spinner of SINGLEPLAYER or MULTIPLAYER maps,
    the Custom Edition maps of the custom_maps folder of either kind, or the
    DAILY CHALLENGES (menu_functions.c's map lists), for either controller (split screen
    co-op's New Game takes both)"""
    lines = _widget(MAP_KIND_CHOOSER, [("width", 256), ("height", 28), ("flags", "pass_unhandled_to_focused_child"),
                                       ("bitmap", "bitmaps/option_bkds_sm"), ("font", "ui\\large_ui"),
                                       ("color", "#FF2896FF"), ("align", "center"), ("text_y", 3)],
                    [f'<child widget="{MAP_KIND_CHOOSER}_spinner" x="9" y="2"/>'])
    # (wider than the gametype chooser's, for CUSTOM SINGLEPLAYER, its
    # arrows at the row's ends)
    lines += _widget(f"{MAP_KIND_CHOOSER}_spinner",
                     [("type", "spinner"), ("width", 238), ("height", 22), ("flags", "left_right_tabs_items"),
                      ("string_list", "main_menu/new_select/var_map_kinds"), ("font", "ui\\large_ui"),
                      ("color", "#FF2896FF"), ("align", "center"), ("text_y", 1), ("list_flags", "items_from_strings"),
                      ("header_bitmap", "bitmaps/arrow_sm_left"), ("footer_bitmap", "bitmaps/arrow_sm_right"),
                      ("header_bounds", "7 -6 19 0"), ("footer_bounds", "7 238 19 244")],
                     ['<on event="left_mouse" run="mouse spinner 1wide click"/>'])
    # (and the daily challenges, today's and the days before: community.c's,
    # each played at its own difficulty with its own randomizer and skulls)
    lines += _strings("main_menu/new_select/var_map_kinds",
                      ["SINGLEPLAYER", "MULTIPLAYER", "CUSTOM SINGLEPLAYER", "CUSTOM MULTIPLAYER", "DAILY CHALLENGES",
                       # (Content Extended's saved Forge maps: port/forge's
                       # forge_hooks.c lists them, a build without Forge none)
                       "FORGE MAPS", "MCC SINGLEPLAYER", "MCC MULTIPLAYER"])
    for name, top, height in (("name", 204, 54), ("help", 270, 124)):
        lines += _widget(f"main_menu/new_select/mcc_folder_{name}",
                         [("type", "text"), ("controller", 1), ("left", 417), ("top", top),
                          ("width", 146), ("height", height), ("font", "ui\\small_ui"),
                          ("color", "#FF2896FF")], [])
    lines += _text_button(MAP_IMPORT, "IMPORT MAP", ['<on event="a" run="port map import"/>'])
    return lines


def _level_records() -> list:
    """New Game's level details' records (LEVEL_RECORD): three lines, the
    profile's best score, time and medals of the level (PENDING for none),
    set by menu_functions.c, in the small font under the level's words (four
    lines at most, from 258, at LEVEL_DATA_TEXT_SCALE), where the
    difficulties' icons were; and those icons' badges (LEVEL_BADGE), over
    the picture's bottom"""
    lines = _widget(LEVEL_RECORD, [("type", "text"), ("controller", 1), ("left", 417), ("top", 334),
                                   ("width", 146), ("height", 64), ("font", "ui\\small_ui"), ("color", "#FFFFFFFF")],
                    [])
    # (the difficulty_indicator's picture, half its size)
    lines += _widget(LEVEL_BADGE, [("controller", 1), ("width", LEVEL_BADGE_SIZE[0]), ("height", LEVEL_BADGE_SIZE[1]),
                                   ("bitmap", LEVEL_BADGE_BITMAP)], [])
    lines += _widget(LEVEL_BADGE_PLATE, [("controller", 1), ("width", LEVEL_BADGE_PLATE_PLACE[2]),
                                         ("height", LEVEL_BADGE_PLATE_PLACE[3]), ("bitmap", LEVEL_BADGE_PLATE_BITMAP)],
                     [])
    return lines


def _leaderboard_screen(base: str, init: str, buttons: list) -> list:
    """a leaderboard's screen (base/leaderboard_screen): its title, a line of
    what it is of, the columns' headings (LEADERBOARD_COLUMNS) and their
    LEADERBOARD_ROWS rows, a note (none yet, loading, the server down), and
    the button bar's buttons (BACK at the right). init is run as it opens;
    menu_functions.c's "port leaderboard update" shows the rows, whichever
    leaderboard it is"""
    rows = []
    for index in range(LEADERBOARD_ROWS):
        top = 150 + 24 * index
        rows += [f'<child widget="{base}/row_{name}" y="{top}"/>' for name, *_ in LEADERBOARD_COLUMNS]
    lines = _widget(f"{base}/leaderboard_screen",
                    [("width", 640), ("height", 480), ("flags", "pass_unhandled_to_focused_child"),
                     ("bitmap", "bitmaps/gradient")],
                    [f'<data input="port leaderboard update"/>',
                     f'<on event="created" run="{init}"/>',
                     '<on event="b" back="true"/>', '<on event="back" back="true"/>',
                     f'<child widget="{base}/title"/>', f'<child widget="{base}/level"/>',
                     *[f'<child widget="{base}/heading_{name}"/>' for name, *_ in LEADERBOARD_COLUMNS],
                     f'<child widget="{base}/note"/>',
                     *rows, f'<child widget="{base}/button_bar" y="414"/>'])
    text = [("type", "text"), ("controller", 1)]
    lines += _widget(f"{base}/title", text + [("left", 60), ("top", 40), ("width", 520), ("height", 40),
                                              ("text", "LEADERBOARD"), ("font", "ui\\large_ui"),
                                              ("color", "#FF2896FF")], [])
    lines += _widget(f"{base}/level", text + [("left", 60), ("top", 80), ("width", 520), ("height", 30),
                                              ("font", "ui\\large_ui"), ("color", "#FFFFFFFF")], [])
    for name, label, left, width, align, large in LEADERBOARD_COLUMNS:
        lines += _widget(f"{base}/heading_{name}",
                         text + [("left", left), ("top", 122), ("width", width), ("height", 22), ("text", label),
                                 ("font", "ui\\small_ui"), ("color", "#FF808080"), ("align", align)], [])
        # (the rows', placed by the screen's children: menu_functions.c's
        # leaderboard_update; the name, score and time in the large font,
        # the rest in the small one, a line lower to share its foot)
        lines += _widget(f"{base}/row_{name}",
                         text + [("left", left), ("top", 0 if large else 4), ("width", width), ("height", 22),
                                 ("font", "ui\\large_ui" if large else "ui\\small_ui"),
                                 ("color", "#FF2896FF" if large else "#FFB8C8E0"), ("align", align)], [])
    lines += _widget(f"{base}/note", text + [("left", 90), ("top", 150), ("width", 470), ("height", 60),
                                             ("font", "ui\\small_ui"), ("color", "#FFB0B0B0")], [])
    lines += _widget(f"{base}/button_bar", [("type", "column_list"), ("width", 640), ("height", 28),
                                            ("flags", "pass_unhandled_to_focused_child left_right_tabs_items")],
                     [*buttons, '<child widget="common_button_back" x="510" y="1"/>'])
    return lines


def _leaderboard() -> list:
    """New Game's LEADERBOARD button (LEADERBOARD_BUTTON) and its screen:
    the level's name, then a row for each player with a record of it, its
    name, best score and best time, or a note of none; the online
    leaderboard's (community.c), or this machine's profiles' (VIEW: its
    button, "port leaderboard view"). menu_functions.c's "port leaderboard
    init" reads them as the screen opens; "port leaderboard update" shows
    them"""
    lines = _widget(LEADERBOARD_BUTTON, [("type", "text"), ("width", 128), ("height", 24),
                                         ("bitmap", "bitmaps/text_button_background"), ("text", "LEADERBOARD"),
                                         ("font", "ui\\small_ui"), ("color", "#FFFFFFFF"), ("align", "center"),
                                         ("text_y", 2)],
                    [f'<on event="a" open="{LEADERBOARD}/leaderboard_screen"/>',
                     f'<on event="start" open="{LEADERBOARD}/leaderboard_screen"/>',
                     '<on event="left_mouse" run="mouse emit accept event"/>'])
    lines += _leaderboard_screen(LEADERBOARD, "port leaderboard init",
                                 [f'<child widget="{LEADERBOARD}/button_view" x="24" y="1"/>'])
    lines += _text_button(f"{LEADERBOARD}/button_view", None,
                          ['<on event="a" run="port leaderboard view"/>',
                           '<on event="start" run="port leaderboard view"/>'])
    return lines


# ---------- the daily challenge (port/linux/game/community.c): Campaign's
# DAILY CHALLENGE (with Settings > Gameplay > Community's on) opens
# today's, from the community server or, offline, made on this machine (its
# level, difficulty, enemies and skulls, and this install's best of it); PLAY
# plays it with its settings, LEADERBOARD shows the day's, PAST DAYS the
# challenges before it, each of which opens the same screen. When the server
# cannot be reached, a window asks what to do: the default server (a custom
# one's), another server's address (the default's), offline, or again
# (menu_functions.c's "port daily" functions)

DAILY_ITEM_WIDTH = 320
# the challenge's screen's words: the widget, left, top, width, height,
# font, colour, its own words, and its text_scale
DAILY_TEXTS = [
    ("title", 60, 36, 520, 36, "large", "#FF2896FF", "DAILY CHALLENGE"),
    ("date", 60, 72, 520, 20, "small", "#FF909090", None),
    ("mission", 214, 100, 366, 18, "small", "#FF909090", None),
    ("level", 214, 118, 366, 28, "large", "#FFFFFFFF", None, 90),
    ("difficulty", 266, 166, 314, 28, "large", "#FFFFD659", None),
    ("details", 60, 224, 520, 66, "small", "#FFB8C8E0", None),
    ("skulls_heading", 60, 294, 520, 18, "small", "#FF909090", None),
    ("skulls", 60, 340, 520, 32, "small", "#FFB8C8E0", None),
    ("mine", 60, 372, 520, 22, "large", "#FF2896FF", None),
    ("note", 60, 396, 520, 18, "small", "#FFB0B0B0", None),
]
# the skulls' icons (skulls/icons, a frame a skull): as many as a challenge
# turns on, in a row
DAILY_SKULL_ICONS = 16
DAILY_SKULL_ICON_SPACE = 28
DAILY_HISTORY_ROWS = 10
# the past days' columns: the widgets' name, heading, left (in the row),
# width, alignment and whether in the large font
# (the small font's capitals are some 9 units wide: the mission's name, the
# longest 27 characters, in it; the day TODAY for today's; PLAYERS online only,
# and PLAYERS and RANK with scoring on)
DAILY_HISTORY_COLUMNS = [
    ("date", "DAY", 8, 86, None, True),
    ("level", "MISSION", 98, 244, None, False),
    ("difficulty", "DIFFICULTY", 346, 92, None, False),
    ("players", "PLAYERS", 440, 64, "right", False),
    ("mine", "RANK", 508, 48, "right", False),
]
DAILY_HISTORY_LEFT = 40
DAILY_HISTORY_WIDTH = 560


def _daily() -> list:
    """PLAY's DAILY CHALLENGE (DAILY_ITEM: its picture, tools/ce_menus.py's)
    and its screens: the day's challenge, its leaderboard, the past days, and
    the window of a server not reached"""
    text = [("type", "text"), ("controller", 1)]
    lines = _widget(DAILY_ITEM, [("type", "text"), ("width", DAILY_ITEM_WIDTH), ("height", 33),
                                 ("bitmap", "main_menu/menu_daily")],
                    [f'<on event="a" run="port daily today" open="{DAILY}/daily_screen"/>',
                     f'<on event="start" run="port daily today" open="{DAILY}/daily_screen"/>',
                     '<on event="left_mouse" run="mouse emit accept event"/>'])
    # the day's challenge: its level's picture, number and name, its
    # difficulty's icon and name, what is swapped, its skulls' icons and
    # names, and this install's best of it; the note (a line) says what is
    # wrong or what the challenge is (menu_functions.c's daily_update)
    icons = [f'<child widget="{DAILY}/skull_icon" x="{60 + index * DAILY_SKULL_ICON_SPACE}" y="312"/>'
             for index in range(DAILY_SKULL_ICONS)]
    lines += _widget(f"{DAILY}/daily_screen",
                     [("width", 640), ("height", 480), ("flags", "pass_unhandled_to_focused_child"),
                      ("bitmap", "bitmaps/gradient")],
                     ['<data input="port daily update"/>', '<on event="created" run="port daily init"/>',
                      # (back to Campaign's menu, however many days were looked at)
                      '<on event="b" run="port daily back"/>', '<on event="back" run="port daily back"/>',
                      *[f'<child widget="{DAILY}/{name}"/>' for name, *_ in DAILY_TEXTS],
                      f'<child widget="{DAILY}/picture"/>', f'<child widget="{DAILY}/difficulty_icon"/>', *icons,
                      f'<child widget="{DAILY}/button_bar" y="414"/>'])
    for name, left, top, width, height, font, color, label, *scale in DAILY_TEXTS:
        lines += _widget(f"{DAILY}/{name}", text + [("left", left), ("top", top), ("width", width), ("height", height),
                                                    *([("text", label)] if label else []),
                                                    ("font", f"ui\\{font}_ui"), ("color", color),
                                                    *([("text_scale", scale[0])] if scale else [])], [])
    # (the level's picture, as New Game's has it: ui.map's sp_levels, a
    # frame a level; the difficulties' icons, Normal to Legendary)
    lines += _widget(f"{DAILY}/picture", [("controller", 1), ("left", 60), ("top", 100), ("width", 140),
                                          ("height", 114), ("bitmap", "ui\\shell\\bitmaps\\sp_levels")], [])
    lines += _widget(f"{DAILY}/difficulty_icon",
                     [("controller", 1), ("left", 214), ("top", 152), ("width", 44), ("height", 48),
                      ("bitmap", "ui\\shell\\main_menu\\difficulty_select\\difficulty_options_small")], [])
    lines += _widget(f"{DAILY}/skull_icon", [("controller", 1), ("width", 24), ("height", 24),
                                             ("bitmap", "skulls/icons")], [])
    lines += _widget(f"{DAILY}/button_bar", [("type", "column_list"), ("width", 640), ("height", 28),
                                             ("flags", "pass_unhandled_to_focused_child left_right_tabs_items")],
                     [f'<child widget="{DAILY}/button_play" x="24" y="1"/>',
                      f'<child widget="{DAILY}/button_leaderboard" x="154" y="1"/>',
                      f'<child widget="{DAILY}/button_history" x="284" y="1"/>',
                      '<child widget="common_button_back" x="510" y="1"/>',
                      # (RANDOM RUN at the top right, beside the title, though
                      # the bar's: the focus goes to it with the others)
                      f'<child widget="{DAILY}/button_random" x="452" y="-374"/>'])
    lines += _text_button(f"{DAILY}/button_random", "RANDOM RUN", ['<on event="a" run="port daily random"/>',
                                                                  '<on event="start" run="port daily random"/>'])
    # (the map lists' DAILY CHALLENGES' skulls over the level's picture)
    lines += _widget(DAILY_LEVEL_SKULL, [("controller", 1), ("width", 24), ("height", 24),
                                         ("bitmap", "skulls/icons")], [])
    lines += _text_button(f"{DAILY}/button_play", "PLAY", ['<on event="a" run="port daily play"/>',
                                                          '<on event="start" run="port daily play"/>'])
    lines += _text_button(f"{DAILY}/button_leaderboard", "LEADERBOARD",
                          [f'<on event="a" open="{DAILY}/leaderboard/leaderboard_screen"/>',
                           f'<on event="start" open="{DAILY}/leaderboard/leaderboard_screen"/>'])
    lines += _text_button(f"{DAILY}/button_history", "PAST DAYS",
                          [f'<on event="a" open="{DAILY}/history_screen"/>',
                           f'<on event="start" open="{DAILY}/history_screen"/>'])
    # the day's leaderboard, as New Game's
    lines += _leaderboard_screen(f"{DAILY}/leaderboard", "port daily leaderboard init", [])
    # the past days, newest first: a row each (DAILY_HISTORY_ROWS of them,
    # scrolling over more, as the mods' list), A opening its challenge
    rows = [f'<child widget="{DAILY}/history_row_{index + 1}" x="{DAILY_HISTORY_LEFT}" y="{104 + 30 * index}"/>'
            for index in range(DAILY_HISTORY_ROWS)]
    lines += _widget(f"{DAILY}/history_screen",
                     [("width", 640), ("height", 480), ("flags", "pass_unhandled_to_focused_child"),
                      ("bitmap", "bitmaps/gradient")],
                     ['<on event="b" back="true"/>', '<on event="back" back="true"/>',
                      f'<child widget="{DAILY}/history_title"/>',
                      *[f'<child widget="{DAILY}/history_heading_{name}"/>' for name, *_ in DAILY_HISTORY_COLUMNS],
                      f'<child widget="{DAILY}/history_note"/>', f'<child widget="{DAILY}/history_list"/>'])
    lines += _widget(f"{DAILY}/history_title", text + [("left", 60), ("top", 36), ("width", 520), ("height", 36),
                                                       ("text", "PAST CHALLENGES"), ("font", "ui\\large_ui"),
                                                       ("color", "#FF2896FF")], [])
    for name, label, left, width, align, large in DAILY_HISTORY_COLUMNS:
        lines += _widget(f"{DAILY}/history_heading_{name}",
                         text + [("left", DAILY_HISTORY_LEFT + left), ("top", 82), ("width", width), ("height", 20),
                                 ("text", label), ("font", "ui\\small_ui"), ("color", "#FF808080"),
                                 ("align", align)], [])
    lines += _widget(f"{DAILY}/history_note", text + [("left", 90), ("top", 110), ("width", 470), ("height", 60),
                                                      ("font", "ui\\small_ui"), ("color", "#FFB0B0B0")], [])
    lines += _widget(f"{DAILY}/history_list",
                     [("type", "column_list"), ("width", 640), ("height", 480),
                      ("flags", "pass_unhandled_to_focused_child up_down_tabs_children")],
                     ['<data input="port history update"/>', '<on event="created" run="port history init"/>', *rows,
                      f'<child widget="{DAILY}/history_button_bar" y="414"/>'])
    for index in range(DAILY_HISTORY_ROWS):
        lines += _widget(f"{DAILY}/history_row_{index + 1}",
                         [("width", DAILY_HISTORY_WIDTH), ("height", 28), ("flags", "pass_unhandled_to_focused_child"),
                          ("bitmap", "bitmaps/sel_list_item_bkd_top" if index == 0 else "bitmaps/sel_list_item_bkd"),
                          ("color", "#FF2896FF")],
                         [f'<on event="a" run="port daily choose" open="{DAILY}/daily_screen"/>',
                          f'<on event="start" run="port daily choose" open="{DAILY}/daily_screen"/>',
                          '<on event="left_mouse" run="mouse emit accept event"/>',
                          *[f'<child widget="{DAILY}/history_{name}" x="{left}"/>'
                            for name, label, left, *_ in DAILY_HISTORY_COLUMNS]])
    for name, label, left, width, align, large in DAILY_HISTORY_COLUMNS:
        lines += _widget(f"{DAILY}/history_{name}",
                         text + [("width", width), ("height", 22), ("font", f"ui\\{'large' if large else 'small'}_ui"),
                                 ("color", "#FF2896FF" if large else "#FFB8C8E0"), ("align", align),
                                 ("text_y", 4 if large else 7), ("text_flags", "no_focus_test")], [])
    lines += _widget(f"{DAILY}/history_button_bar",
                     [("type", "column_list"), ("width", 640), ("height", 28),
                      ("flags", "pass_unhandled_to_focused_child left_right_tabs_items")],
                     ['<child widget="common_button_back" x="510" y="1"/>'])
    lines += _daily_connection()
    return lines


# the server not reached's window's rows (its question, as the skulls'):
# the widget, its words, the function A runs; TRY THE DEFAULT SERVER with a
# custom server, the address (a field) with the default one, in one place
DAILY_CONNECTION_ROWS = [
    ("connection_default", "TRY THE DEFAULT SERVER", "port daily try default", 0),
    ("connection_address", None, "port daily connection edit", 0),
    ("connection_offline", "GO OFFLINE", "port daily go offline", 1),
    ("connection_retry", "TRY AGAIN", "port daily retry", 2),
]


def _daily_connection() -> list:
    """the window the daily challenge's screen opens when the server cannot be
    reached (menu_functions.c's daily_menu_poll): what happened, and what to
    do, its rows each running its function, which goes back to the challenge;
    B and Cancel back to it as it was"""
    base = DAILY
    lines = _widget(f"{base}/connection_screen",
                    [("width", 640), ("height", 480), ("flags", "pass_unhandled_to_focused_child"),
                     ("bitmap", "bitmaps/gradient")],
                    ['<on event="b" back="true"/>', '<on event="back" back="true"/>',
                     f'<child widget="{base}/connection_title"/>', f'<child widget="{base}/connection_text"/>',
                     f'<child widget="{base}/connection_menu"/>'])
    lines += _widget(f"{base}/connection_title",
                     [("type", "text"), ("controller", 1), ("left", 40), ("top", 40), ("width", 560), ("height", 36),
                      ("text", "NO CONNECTION"), ("font", "ui\\large_ui"), ("color", "#FF2896FF")], [])
    lines += _widget(f"{base}/connection_text",
                     [("type", "text"), ("controller", 1), ("left", 40), ("top", 84), ("width", 560), ("height", 196),
                      ("font", "ui\\small_ui"), ("color", "#FFFFFFFF")], [])
    children = ['<data input="port daily connection update"/>']
    for row, _, _, place in DAILY_CONNECTION_ROWS:
        children.append(f'<child{attributes([("widget", f"{base}/{row}"), ("x", 64), ("y", 290 + place * 32)])}/>')
    children.append('<child widget="common_button_cancel" x="510" y="415"/>')
    lines += _widget(f"{base}/connection_menu",
                     [("type", "column_list"), ("width", 640), ("height", 480),
                      ("flags", "pass_unhandled_to_focused_child up_down_tabs_children")], children)
    for row, label, function, _ in DAILY_CONNECTION_ROWS:
        handlers = [f'<on event="a" run="{function}"/>', f'<on event="start" run="{function}"/>',
                    '<on event="left_mouse" run="mouse emit accept event"/>']
        if label:
            lines += _widget(f"{base}/{row}",
                             [("type", "text"), ("width", 512), ("height", 28), ("bitmap", "bitmaps/option_bkds"),
                              ("text", label), ("font", "ui\\large_ui"), ("color", "#FF2896FF"), ("text_x", 13),
                              ("text_y", 4)], handlers)
            continue
        # (the address: its label, and its value the field shows)
        lines += _widget(f"{base}/{row}",
                         [("width", 512), ("height", 28), ("flags", "pass_unhandled_to_focused_child"),
                          ("bitmap", "bitmaps/option_bkds"), ("color", "#FF2896FF")],
                         [*handlers, '<on event="b" run="port field back"/>', '<on event="back" run="port field back"/>',
                          f'<child widget="{base}/connection_address_label"/>',
                          f'<child widget="{base}/connection_address_value" x="200" y="1"/>'])
        lines += _widget(f"{base}/connection_address_label",
                         [("type", "text"), ("controller", 1), ("width", 200), ("height", 22), ("text", "SERVER ADDRESS:"),
                          ("font", "ui\\large_ui"), ("color", "#FF2896FF"), ("text_x", 13), ("text_y", 4)], [])
        lines += _widget(f"{base}/connection_address_value",
                         [("type", "text"), ("controller", 1), ("width", 306), ("height", 22), ("font", "ui\\small_ui"),
                          ("color", "#FF2896FF"), ("align", "center"), ("text_y", 5), ("text_flags", "no_focus_test")],
                         [])
    return lines


def _news_screen() -> list:
    """the news window: a release's name in two rows, its title and, after
    its " - ", its description (each in the small font when the large one's
    is too wide; a name of one part in the second row), and under it its day
    and build, centred over a panel
    (bitmaps/controller_border) of NEWS_ROWS lines of its notes; under the
    panel this build's number and whether it is the latest, and under that
    the buttons that
    turn to the newer and the older releases (the menus' arrows either side
    of which release it is), scroll (the menus' scroll arrows, shown while
    there is more than the panel holds) and close it (B as the console's
    picture of it: the menus' %-codes); the title's, the lines' and the
    release's texts menu_functions.c's alone, which makes them as long as it
    needs.
    Up and down (the D-pad, the sticks, the mouse wheel) scroll a line, left
    and right go to the newer and the older release, B, Back or X again close
    it. And the main menu's hint that X opens it (WIDGET_PATCHES)"""
    base = NEWS
    left, top = NEWS_PANEL[0] + 49, NEWS_PANEL[1] + 104
    close = ['<on event="b" run="port news close"/>', '<on event="back" run="port news close"/>',
             '<on event="x" run="port news close"/>']
    scroll = [f'<on event="{event}" run="port news up"/>' for event in ("up", "stick_up", "right_stick_up")]
    scroll += [f'<on event="{event}" run="port news down"/>' for event in ("down", "stick_down", "right_stick_down")]
    scroll += ['<on event="left" run="port news newer"/>', '<on event="right" run="port news older"/>']
    # (LB and RB, the other section: ae_news.c)
    scroll += ['<on event="white" run="ae news section"/>', '<on event="black" run="ae news section"/>']
    lines = _widget(f"{base}/news_screen", [("width", 640), ("height", 480), ("bitmap", "bitmaps/gradient_big")],
                    ['<data input="port news update"/>', '<on event="created" run="port news init"/>', *close,
                     *scroll, f'<child widget="{base}/news_panel" x="{NEWS_PANEL[0]}" y="{NEWS_PANEL[1]}"/>',
                     f'<child widget="{base}/news_title" x="{left}" y="{top - 68}"/>',
                     f'<child widget="{base}/news_title_small" x="{left}" y="{top - 62}"/>',
                     f'<child widget="{base}/news_title_2" x="{left}" y="{top - 42}"/>',
                     f'<child widget="{base}/news_title_2_small" x="{left}" y="{top - 36}"/>',
                     f'<child widget="{base}/news_subtitle" x="{left}" y="{top - 16}"/>',
                     # (the sections row over the band's top line, and the line under the footer saying where the
                     # section's news comes from: NEWS_SECTION_NAMES, NEWS_SOURCE_LINES)
                     *[f'<child widget="{base}/news_section_{name}_{state}" x="{x}" y="{NEWS_SECTION_ROW_Y}"/>'
                       for name, x, _, _ in NEWS_SECTION_NAMES for state in ("on", "off")],
                     f'<child widget="{base}/news_section_lb" x="{NEWS_SECTION_KEYS[0]}" y="{NEWS_SECTION_ROW_Y}"/>',
                     f'<child widget="{base}/white_butn_news_section" x="{NEWS_SECTION_KEYS[0]}" y="{NEWS_SECTION_ROW_Y}"/>',
                     f'<child widget="{base}/news_section_rb" x="{NEWS_SECTION_KEYS[1]}" y="{NEWS_SECTION_ROW_Y}"/>',
                     f'<child widget="{base}/black_butn_news_section" x="{NEWS_SECTION_KEYS[1]}" y="{NEWS_SECTION_ROW_Y}"/>',
                     *[f'<child widget="{base}/news_source_{row + 1}" x="2" y="{y}"/>'
                       for row, y in enumerate(NEWS_SOURCE_ROWS_Y)],
                     *[f'<child widget="{base}/news_line" x="{left + 16}" y="{top + 12 + 18 * row}"/>'
                       for row in range(NEWS_ROWS)],
                     # (just under the panel, over the buttons)
                     f'<child widget="{base}/news_build" x="{left}" y="{top + 253}"/>',
                     # (under the panel at its left, the release's arrows
                     # either side of which release it is, d-pad left and
                     # right to a tap or a click, as the scroll arrows below)
                     f'<child widget="{base}/dpad_left_butn_news" x="{left + 16}" y="{top + 275 + 7}"/>',
                     f'<child widget="{base}/news_page_text" x="{left + 40}" y="{top + 275}"/>',
                     f'<child widget="{base}/dpad_right_butn_news" x="{left + 112}" y="{top + 275 + 7}"/>',
                     # (under the panel, the buttons left to right from a little
                     # left of its middle: the up arrow, "Scroll", the down
                     # arrow, B's picture and "Back"; widgets of their own,
                     # which the menus' centring of a text with pictures in it
                     # put apart; no picture of the D-pad is drawn in text, so
                     # the menus' own scroll arrows. The arrows are the d-pad's
                     # up and down to a tap or a click (a key's icon by their
                     # names: ui_widget.c's ui_mouse_key_button), each further
                     # than a key's label from "Scroll", so that it is neither's.
                     # Their pictures sit high in their 16 texels: 7 down puts
                     # their middles at the text's)
                     f'<child widget="{base}/dpad_up_butn_news" x="{left + 164}" y="{top + 275 + 7}"/>',
                     f'<child widget="{base}/news_scroll_text" x="{left + 198}" y="{top + 275}"/>',
                     f'<child widget="{base}/dpad_down_butn_news" x="{left + 254}" y="{top + 275 + 7}"/>',
                     # (Back's tap and click: B's, as the hint's is X's)
                     f'<child widget="{base}/b_butn_news_back" x="{left + 300}" y="{top + 275}"/>',
                     f'<child widget="{base}/news_back_text" x="{left + 300}" y="{top + 275}"/>'])
    lines += _widget(f"{base}/news_panel", [("width", 640), ("height", 480), ("bitmap", "bitmaps/controller_border")],
                     [])
    for name, font, height, color in (("title", "large", 30, "#FF2896FF"), ("title_small", "small", 20, "#FF2896FF"),
                                      ("title_2", "large", 30, "#FF2896FF"),
                                      ("title_2_small", "small", 20, "#FF2896FF"),
                                      ("subtitle", "small", 18, "#FFCCCCCC"), ("build", "small", 18, "#FFCCCCCC")):
        lines += _widget(f"{base}/news_{name}", [("type", "text"), ("controller", 1), ("width", 507),
                                                 ("height", height), ("font", f"ui\\{font}_ui"), ("color", color),
                                                 ("align", "center"), ("text_flags", "no_focus_test")], [])
    lines += _widget(f"{base}/news_line", [("type", "text"), ("controller", 1), ("width", 475), ("height", 18),
                                          ("font", "ui\\small_ui"), ("color", "#FFFFFFFF"),
                                          ("text_flags", "no_focus_test")], [])
    # (the sections' names: the chosen one blue, the other the dock's grey; each drawn by the one of its pair that
    # menu_functions.c shows, a click on either the section's)
    for name, x, width, text in NEWS_SECTION_NAMES:
        for state, color in (("on", "#FF2896FF"), ("off", "#FF96A8BF")):
            lines += _widget(f"{base}/news_section_{name}_{state}",
                             [("type", "text"), ("controller", 1), ("width", width), ("height", 18),
                              ("text", text), ("font", "ui\\small_ui"), ("color", color), ("align", "center")],
                             [f'<on event="left_mouse" run="ae news section {name}"/>'])
    # (LB and RB as text, the keyboard's Q and C while it was used last; their widgets named as the keys' pictures,
    # so that a click presses the key: ui_widget.c's ui_mouse_key_button)
    for key, name, text in (("lb", "white", "LB"), ("rb", "black", "RB")):
        lines += _widget(f"{base}/news_section_{key}", [("type", "text"), ("controller", 1), ("width", 24),
                                                         ("height", 18), ("text", text), ("font", "ui\\small_ui"),
                                                         ("color", "#FFCCCCCC"), ("align", "center"),
                                                         ("text_flags", "no_focus_test")], [])
        lines += _widget(f"{base}/{name}_butn_news_section", [("width", 24), ("height", 18)], [])
    # (where the section's news comes from: one muted line, or two when it is long)
    for row in (1, 2):
        lines += _widget(f"{base}/news_source_{row}", [("type", "text"), ("controller", 1), ("width", 636),
                                                      ("height", 18), ("font", "ui\\small_ui"),
                                                      ("color", "#FF96A8BF"), ("align", "center"),
                                                      ("text_flags", "no_focus_test")], [])
    for name in ("up", "down", "left", "right"):
        lines += _widget(f"{base}/dpad_{name}_butn_news", [("width", 16), ("height", 16),
                                                           ("bitmap", f"bitmaps/arrow_sm_{name}")], [])
    lines += _widget(f"{base}/news_page_text", [("type", "text"), ("controller", 1), ("width", 64), ("height", 20),
                                               ("font", "ui\\small_ui"), ("color", "#FFFFFFFF"), ("align", "center"),
                                               ("text_flags", "no_focus_test")], [])
    for name, text, width in (("scroll", "Scroll", 48), ("back", "%b-button Back", 120)):
        lines += _widget(f"{base}/news_{name}_text", [("type", "text"), ("controller", 1), ("width", width),
                                                      ("height", 20), ("text", text), ("font", "ui\\small_ui"),
                                                      ("color", "#FFFFFFFF"), ("text_flags", "no_focus_test")], [])
    # (the hint's tap and click: a widget named as a screen key's icon is X's
    # to the pointer, and the text beside it its label, ui_widget.c's
    # ui_mouse_key_button; nothing of it drawn, the hint's own picture is)
    # (the build, after the main menu's version and renderer: "port build textbox")
    lines += _widget(f"{base}/build_tag", [("type", "text"), ("controller", 1), ("width", 80), ("height", 20),
                                           ("font", "ui\\small_ui"), ("color", "#FFFF8000"), ("align", "right")],
                     ['<data input="port build textbox"/>'])
    lines += _widget(f"{base}/x_butn_news", [("width", 16), ("height", 20)], [])
    lines += _widget(f"{base}/b_butn_news_back", [("width", 16), ("height", 20)], [])
    lines += _widget(f"{base}/news_hint", [("type", "text"), ("controller", 1), ("width", 60), ("height", 20),
                                          ("text", "%x-button NEWS"), ("font", "ui\\small_ui"),
                                          ("color", "#FFCCCCCC"), ("text_flags", "no_focus_test")], [])
    return lines


def _credits_screen() -> list:
    """Settings' Credits row, after About, and its screen: the news window's
    panel, with port/assets/credits.txt scrolled in NEWS_ROWS lines on the
    left and the logo on the right. Up and down scroll a line, left and right
    a page, B or Back close it"""
    base = CREDITS
    left, top = NEWS_PANEL[0] + 49, NEWS_PANEL[1] + 104
    text_left = left + 16
    # (the logo in the middle of what the text leaves of the panel, and of the
    # rows' height; its picture's margin is transparent)
    logo_x = round((text_left + CREDITS_LINE_WIDTH + left + 507) / 2) - 128
    logo_y = top + 12 + round(18 * NEWS_ROWS / 2) - 128
    close = ['<on event="b" run="port credits close"/>', '<on event="back" run="port credits close"/>']
    scroll = [f'<on event="{event}" run="port credits up"/>' for event in ("up", "stick_up", "right_stick_up")]
    scroll += [f'<on event="{event}" run="port credits down"/>' for event in ("down", "stick_down", "right_stick_down")]
    scroll += ['<on event="left" run="port credits page up"/>', '<on event="right" run="port credits page down"/>']
    lines = _widget(f"{PE}/credits_item", [("type", "text"), ("left", 51), ("top", profile_row_top("credits_item")),
                                           ("width", 232), ("height", 32), ("bitmap", "bitmaps/list_item_bkd"),
                                           ("text", "CREDITS"), ("font", "ui\\large_ui"), ("color", "#FF2896FF"),
                                           ("text_x", 13), ("text_y", 5)],
                    [f'<on event="a" open="{base}/credits_screen"/>',
                     f'<on event="start" open="{base}/credits_screen"/>',
                     '<on event="left_mouse" run="mouse emit accept event"/>'])
    lines += _widget(f"{base}/credits_screen", [("width", 640), ("height", 480), ("bitmap", "bitmaps/gradient_big")],
                     ['<data input="port credits update"/>', '<on event="created" run="port credits init"/>', *close,
                      *scroll, f'<child widget="{NEWS}/news_panel" x="{NEWS_PANEL[0]}" y="{NEWS_PANEL[1]}"/>',
                      f'<child widget="{base}/credits_title" x="{left}" y="{top - 34}"/>',
                      f'<child widget="{base}/credits_logo" x="{logo_x}" y="{logo_y}"/>',
                      *[f'<child widget="{base}/credits_line" x="{text_left}" y="{top + 12 + 18 * row}"/>'
                        for row in range(NEWS_ROWS)],
                      # (the news's buttons, in its places: _news_screen)
                      f'<child widget="{base}/dpad_up_butn_credits" x="{left + 164}" y="{top + 253 + 7}"/>',
                      f'<child widget="{NEWS}/news_scroll_text" x="{left + 198}" y="{top + 253}"/>',
                      f'<child widget="{base}/dpad_down_butn_credits" x="{left + 254}" y="{top + 253 + 7}"/>',
                      f'<child widget="{base}/b_butn_credits_back" x="{left + 300}" y="{top + 253}"/>',
                      f'<child widget="{NEWS}/news_back_text" x="{left + 300}" y="{top + 253}"/>'])
    lines += _widget(f"{base}/credits_title", [("type", "text"), ("controller", 1), ("width", 507), ("height", 30),
                                              ("font", "ui\\large_ui"), ("color", "#FF2896FF")], [])
    lines += _widget(f"{base}/credits_logo", [("width", 256), ("height", 256), ("bitmap", f"{base}/credits_logo")], [])
    lines += _widget(f"{base}/credits_line", [("type", "text"), ("controller", 1), ("width", CREDITS_LINE_WIDTH),
                                             ("height", 18), ("font", "ui\\small_ui"), ("color", "#FFFFFFFF"),
                                             ("text_flags", "no_focus_test")], [])
    for name in ("up", "down"):
        lines += _widget(f"{base}/dpad_{name}_butn_credits", [("width", 16), ("height", 16),
                                                              ("bitmap", f"bitmaps/arrow_sm_{name}")], [])
    lines += _widget(f"{base}/b_butn_credits_back", [("width", 16), ("height", 20)], [])
    return lines


def _invite_qr_screen() -> list:
    """(the Switch's) Server Setup's invite link as a QR code, for a phone
    to read: its own screen, opened by the invite row's A (menu_functions.c's
    invite_copy), which only B closes; the code is drawn above its line of
    text (menu_functions.c's link_qr_draw)"""
    base = f"{MT}/server_settings/invite_qr"
    lines = _widget(f"{base}/invite_qr_screen", [("width", 640), ("height", 480), ("flags", "pause_game"),
                                                 ("bitmap", "bitmaps/gradient")],
                    ['<on event="b" run="ss invite qr back"/>',
                     f'<child widget="{base}/invite_qr_title"/>',
                     f'<child widget="{base}/invite_qr_text"/>'])
    lines += _widget(f"{base}/invite_qr_title", [("type", "text"), ("controller", 1), ("left", 35), ("top", 24),
                                                 ("width", 570), ("height", 30), ("text", "INVITE LINK"),
                                                 ("font", "ui\\large_ui"), ("color", "#FF2896FF")], [])
    lines += _widget(f"{base}/invite_qr_text", [("type", "text"), ("controller", 1), ("left", 40), ("top", 410),
                                                ("width", 560), ("height", 18),
                                                ("text", "Scan it with your phone for the invite link. B: back"),
                                                ("font", "ui\\small_ui"), ("color", "#FFFFFFFF"), ("align", "center"),
                                                ("text_flags", "no_focus_test")], [])
    return lines


# COMMUNITY SERVICES (AE 0.3.5, port/linux/game/ae_community_screen.c): the first-run opt-in for the services the
# ChupathingyCE team runs at halo.milenko.org, opened in front of the main menu while network.community_services is
# "ask". The opt-in mockups' look A3: a settings screen's title and band; the LIST
# HOSTED GAMES row, its own opt-in (OFF until turned on; only USE writes it); the stock buttons USE COMMUNITY SERVICES
# and NOT NOW (in CANCEL's place), NOT NOW focused first ("ae community focus"). The text (what each service sends)
# and the card (who runs them, the thanks) are drawn by the screen's game data input with AE's renderer. B, BACK and
# Esc (START) are NOT NOW; nothing answers in the first half second. The pictures: tools/ae_optin_pictures.py
COMMUNITY_SCREEN = f"{COMMUNITY}/community_services_screen"
# the row: at 54 as the settings' rows, 187 down (its frame 8 px under GAME LIST's text, 8 over its help at 1080p),
# 328 wide (40 px short of the card); its value between arrows at 888 and 1049 px (the spinner at 237, 63 wide)
COMMUNITY_ROW_Y, COMMUNITY_ROW_WIDTH = 187, 328
COMMUNITY_SPINNER_X, COMMUNITY_SPINNER_WIDTH = 237, 63
# USE COMMUNITY SERVICES: its words and 40 px of face either side, ending where OK's button ends (380 + 128), 13 px
# before NOT NOW's at 1080p
COMMUNITY_USE_WIDTH = 216


def _community_services() -> list:
    base = COMMUNITY
    lines = _widget(COMMUNITY_SCREEN, [("width", 640), ("height", 480), ("flags", "pass_unhandled_to_focused_child"),
                                       ("bitmap", "bitmaps/gradient")],
                    ['<data input="ae community update"/>',
                     '<on event="b" run="ae community not now"/>', '<on event="back" run="ae community not now"/>',
                     '<on event="start" run="ae community not now"/>',
                     f'<child widget="{COMMUNITY_HEADER}"/>', f'<child widget="{base}/options_menu"/>'])
    # (605 wide, as the password screen's title: the picture is drawn across it, a little wider than its 512, as the
    # mockup's title is, and COMMUNITY SERVICES is longer than the stock headers' 363)
    lines += _widget(COMMUNITY_HEADER, [("controller", 1), ("left", 35), ("top", 11), ("width", 605), ("height", 59),
                                        ("bitmap", COMMUNITY_HEADER)], [])
    lines += _widget(f"{base}/options_menu",
                     [("type", "column_list"), ("width", 640), ("height", 480),
                      ("flags", "pass_unhandled_to_focused_child up_down_tabs_children")],
                     ['<on event="created" run="ae community focus"/>',
                      f'<child widget="{base}/op_list_hosted_games" x="54" y="{COMMUNITY_ROW_Y}"/>',
                      f'<child widget="{base}/button_bar" y="414"/>'])
    lines += _widget(f"{base}/op_list_hosted_games",
                     [("width", COMMUNITY_ROW_WIDTH), ("height", 28), ("flags", "pass_unhandled_to_focused_child"),
                      ("bitmap", "bitmaps/ae_option_bkds_optin"), ("color", "#FF2896FF")],
                     ['<on event="a" run="ae community row"/>',
                      f'<child widget="{base}/list_hosted_games_label"/>',
                      f'<child widget="{base}/list_hosted_games_spinner" x="{COMMUNITY_SPINNER_X}" y="1"/>'])
    lines += _widget(f"{base}/list_hosted_games_label",
                     [("type", "text"), ("controller", 1), ("width", 230), ("height", 22), ("text", "LIST HOSTED GAMES:"),
                      ("font", "ui\\large_ui"), ("color", "#FF2896FF"), ("text_x", 13), ("text_y", 4)], [])
    # (no setting: the screen holds the value until an answer writes it, ae_community_screen.c)
    lines += _widget(f"{base}/list_hosted_games_spinner",
                     [("type", "spinner"), ("left", 3), ("top", 2), ("width", COMMUNITY_SPINNER_WIDTH), ("height", 20),
                      ("flags", "pass_unhandled_to_focused_child left_right_tabs_items"), ("strings", "OFF|ON"),
                      ("font", "ui\\large_ui"), ("color", "#FF2896FF"), ("align", "center"), ("text_y", 1),
                      ("header_bitmap", "bitmaps/arrow_sm_left"), ("footer_bitmap", "bitmaps/arrow_sm_right"),
                      ("header_bounds", "7 -6 19 0"),
                      ("footer_bounds", f"7 {COMMUNITY_SPINNER_WIDTH + 3} 19 {COMMUNITY_SPINNER_WIDTH + 9}")], [])
    lines += _widget(f"{base}/button_bar",
                     [("type", "column_list"), ("width", 640), ("height", 28),
                      ("flags", "pass_unhandled_to_focused_child left_right_tabs_items")],
                     [f'<child widget="{base}/button_use" x="{380 + 128 - COMMUNITY_USE_WIDTH}" y="1"/>',
                      f'<child widget="{base}/button_not_now" x="510" y="1"/>'])
    for key, caption, width, bitmap, run in (
            ("use", "USE COMMUNITY SERVICES", COMMUNITY_USE_WIDTH, "bitmaps/ae_optin_button_use", "ae community use"),
            ("not_now", "NOT NOW", 128, "bitmaps/text_button_background", "ae community not now")):
        # (A only: START is the screen's, NOT NOW)
        lines += _widget(f"{base}/button_{key}",
                         [("type", "text"), ("width", width), ("height", 24), ("bitmap", bitmap), ("text", caption),
                          ("font", "ui\\small_ui"), ("color", "#FFFFFFFF"), ("align", "center"), ("text_y", 2)],
                         [f'<on event="a" run="{run}"/>', '<on event="left_mouse" run="mouse emit accept event"/>'])
    return lines


def community_services_files() -> dict:
    """the COMMUNITY SERVICES screen (the first-run opt-in)"""
    head = ['<?xml version="1.0" encoding="UTF-8"?>',
            "<!-- The community services' first-run opt-in, in the PC version's style (tools/port_settings.py) -->",
            "<menus>"]
    return {COMMUNITY.replace("/", ".") + ".xml": head + _community_services() + ["</menus>", ""]}


def multiplayer_files() -> dict:
    """the port's multiplayer widgets: the browser's additions, the server
    settings, the lobby"""
    head = ['<?xml version="1.0" encoding="UTF-8"?>',
            "<!-- The port's multiplayer screens, in the PC version's style (tools/port_settings.py) -->", "<menus>"]
    return {
        f"{MT}/join_game".replace("/", ".") + ".port.xml": head + _join_game_extras() + ["</menus>", ""],
        f"{MT}/server_settings".replace("/", ".") + ".xml": head + _server_settings() + _tag_profile_screen() +
            _map_content_tags_screen() +
        _invite_qr_screen() +
        ["</menus>", ""],
        f"{MT}/lobby".replace("/", ".") + ".xml": head + _lobby() + _community_download() + ["</menus>", ""],
        f"{MT}/coop".replace("/", ".") + ".xml": head + _coop() + ["</menus>", ""],
        f"{MT}/local".replace("/", ".") + ".xml": head + _create_local() + ["</menus>", ""],
        HOST.replace("/", ".") + ".xml": head + _host() + ["</menus>", ""],
        "main_menu/new_select".replace("/", ".") + ".port.xml": head + _map_kind() + ["</menus>", ""],
        "main_menu/solo_level_select".replace("/", ".") + ".port.xml": head + _level_records() + _leaderboard() +
        _map_manager() +
        ["</menus>", ""],
        PROFILE.replace("/", ".") + ".port.xml": head + _hint_widgets(PROFILE, PROFILE_HINTS) + ["</menus>", ""],
        # (and the main menu's news)
        NEWS.replace("/", ".") + ".xml": head + _news_screen() + ["</menus>", ""],
        # (and the settings' Credits)
        CREDITS.replace("/", ".") + ".xml": head + _credits_screen() + ["</menus>", ""],
        "main_menu/settings_select/multiplayer_setup/item_options_edit".replace("/", ".") + ".port.xml": head + _item_options_extras() + ["</menus>", ""],
        PLAYER_EDIT.replace("/", ".") + ".port.xml": head + _player_options_extras() + ["</menus>", ""],
        INDICATOR_EDIT.replace("/", ".") + ".port.xml": head + _indicator_options_extras() + _setup_option_rows(INDICATOR_EDIT, "host", KILL_FEED_ROWS, 30) + ["</menus>", ""],
        VEHICLE_EDIT.replace("/", ".") + ".port.xml": head + _vehicle_option_row("vehicle_riding", 9) +
        _vehicle_option_row("enemy_vehicle_entry", 10) + ["</menus>", ""],
        TEAMPLAY_EDIT.replace("/", ".") + ".port.xml": head + _teamplay_options_extras() + ["</menus>", ""],
        KOTH_EDIT.replace("/", ".") + ".port.xml": head + _setup_option_rows(KOTH_EDIT, "king", KOTH_ROWS, 30) + ["</menus>", ""],
        OPENCE_EDIT.replace("/", ".") + ".port.xml": head + _opence_options() + ["</menus>", ""],
        GAME_OPTIONS_EDIT.replace("/", ".") + ".port.xml": head + _game_options() + ["</menus>", ""],
        FLOOD_EDIT.replace("/", ".") + ".port.xml": head + _floodfection_options() + ["</menus>", ""],
        MODS.replace("/", ".") + ".xml": [head[0], "<!-- The port's Mods screen, in the PC version's style "
                                          "(tools/port_settings.py) -->", head[2]] + _mods() + _mods_hub() + ["</menus>", ""],
        DAILY.replace("/", ".") + ".xml": [head[0], "<!-- The port's Daily Challenge screens, in the PC version's "
                                           "style (tools/port_settings.py) -->", head[2]] + _daily() +
        ["</menus>", ""],
        THEATER.replace("/", ".") + ".xml": [head[0], "<!-- The port's Theater screen, in the PC version's style "
                                             "(tools/port_settings.py) -->", head[2]] + _theater() + ["</menus>", ""],
        SOCIAL.replace("/", ".") + ".xml": [head[0], "<!-- The port's Social screen, in the PC version's style "
                                            "(tools/port_settings.py) -->", head[2]] + _social() + ["</menus>", ""],
        PLAY.replace("/", ".") + ".xml": [head[0], "<!-- The main menu's PLAY, in the PC version's style "
                                          "(tools/port_settings.py) -->", head[2]] + _play() + ["</menus>", ""],
        # (and Content Extended's: Firefight's rules and Forge's menus)
        **content_extended_menus.files([head[0], "<!-- Content Extended's menus: Firefight's rules and Forge's "
                                        "(tools/content_extended_menus.py) -->", head[2]]),
        CUSTOM_CAMPAIGN.replace("/", ".") + ".xml": [head[0], "<!-- What the port adds to a custom campaign's own "
                                                     "menus (tools/port_settings.py) -->", head[2]] +
        _custom_campaign() + ["</menus>", ""],
        "pause.choose_team.xml": head + _pause_team() + ["</menus>", ""],
    }


# ---------- custom campaigns (port/linux/game/custom_campaigns.c,
# docs/custom_campaigns.md): a campaign with a ui.map of its own shows its own
# main menu, to which menu_tags.c adds this key, BACK TO HALO (Y, and a tap on
# it: its name begins y_butn, ui_widget.c's ui_mouse_key_button), and a Y
# handler on the screen that runs "port custom campaign back"
CUSTOM_CAMPAIGN = "custom_campaign"


def _custom_campaign() -> list:
    return _widget(f"{CUSTOM_CAMPAIGN}/y_butn_back_to_halo",
                   [("type", "text"), ("controller", 1), ("width", 200), ("height", 24),
                    ("text", "%y-button BACK TO HALO"), ("font", "ui\\small_ui"), ("color", "#FFFFFFFF"),
                    ("text_y", 2), ("text_flags", "no_focus_test")], [])


REPLACED_FOLDERS = [f"{MT}/server_settings"]


# ---------- the mods (port/linux/game/mods.c, docs/mods.md): the main menu's
# MODS, which opens the list of the mods folder's mods, in their load order,
# each turned on or off and moved up or down (menu_functions.c's "port mods"
# functions)

# the redraws' main menu items (svg/shell/main_menu/menu_*.svg): their
# letters' top and scale, and where their middle is
MENU_ITEM_TOP, MENU_ITEM_SCALE, MENU_ITEM_MIDDLE = 6.57, 0.9037, 130.0
# the space between two of the redraws' letters, in their units (their
# capitals are 21.5 high), for the pairs the port's items have: no redraw has
# these pairs, so each is the sum of a space after the first letter and one
# before the second, fitted (least squares) to the 53 pairs the redraws' items
# and headers have (D-I, of the main menu's Credits, gives D's right side).
# DAILY CHALLENGE's the same way, fitted to all 110 pairs of the redraws'
# words and the 24 that a space parts ("Y C": the space between words too)
MENU_ITEM_SPACES = {"MO": 3.17, "OD": 2.8, "DS": 2.3,
                    "DA": 0.93, "AI": 1.03, "IL": 4.12, "LY": -3.02, "Y C": 10.89, "CH": 3.13, "HA": 1.74,
                    "AL": 0.71, "LL": 0.8, "LE": 0.19, "EN": 4.22, "NG": 2.72, "GE": 2.5,
                    # (THEATER's: ER as the redraws' PLAYER has it; the
                    # others set by eye beside the PC version's items)
                    "TH": 2.5, "HE": 2.6, "EA": 1.5, "AT": 0.5, "TE": 1.5, "ER": 3.24,
                    # (PLAY's: as the redraws' MULTIPLAYER has them)
                    "PL": 2.27, "LA": -0.1, "AY": -3.74,
                    # (FORGE's and FIREFIGHT's: FI and IG as the redraws'
                    # PROFILES and SETTINGS have them, the others as pairs
                    # of the same shapes: OR as ON, RG as RO, IR as IP, RE as
                    # PR, EF as ER, GH as GN, HT as NT)
                    "FO": 1.6, "OR": 3.18, "RG": 1.6, "FI": 2.73, "IR": 4.13, "RE": 2.76, "EF": 3.24,
                    "IG": 3.47, "GH": 3.39, "HT": 1.66,
                    # (Firefight's and Forge's menus' rows, MENU_ITEMS: set
                    # by eye from the pairs above of the same shapes)
                    "SO": 2.6, "OL": 3.0, "LO": 0.4, "T V": 8.5, "VA": -3.5, "AR": 1.0, "RI": 3.2, "IA": 1.2,
                    "AN": 1.1, "NT": 1.7, "TS": 1.6, "SI": 3.3, "IN": 4.2, "GL": 3.3, "E P": 12.0, "YE": 0.5,
                    "ED": 3.3, "DI": 3.4, "IT": 2.0, "T M": 11.0, "MA": 1.2, "AP": 1.0, "PS": 2.0, "TA": 0.4,
                    "AG": 1.0, "G I": 13.0, "NJ": 3.0, "JE": 3.8, "EC": 2.9, "CT": 1.5, "TO": 1.4,
                    # (MAPS & MODS': the spaces about the ampersand as
                    # between words, set by eye)
                    "S &": 9.0, "& M": 9.0}
# letters no redraw has, drawn from theirs: V from A's strokes, J from L's, and
# the ampersand of MAPS & MODS
MENU_ITEM_LETTERS = {"V": "M0,0L4.67,0L11.44,16.6L18.21,0L22.88,0L14.11,21.5L8.77,21.5Z",
                     "J": "M10.24,0L14.92,0L14.92,14.24C14.92,18.25 11.67,21.5 7.66,21.5L0,21.5L0,17.66L6.79,17.66"
                          "C8.69,17.66 10.24,16.12 10.24,14.22Z",
                     # (MAPS & MODS': an ampersand of the redraws' stroke,
                     # 4.3 wide as M's stems, its ends cut square as theirs)
                     "&": ("M4.88,9.17L4.81,9.10L4.76,9.05L4.55,8.83L4.49,8.76L4.29,8.54L4.21,8.44L4.04,8.22L3.93,8.06L3.79,7.85"
                          "L3.69,7.68L3.59,7.48L3.54,7.36L3.44,7.16L3.40,7.04L3.32,6.82L3.28,6.70L3.21,6.48L3.18,6.35L3.13,6.14"
                          "L3.10,5.99L3.06,5.78L3.04,5.63L3.03,5.42L3.02,5.25L3.01,5.04L3.02,4.87L3.03,4.66L3.05,4.48L3.08,4.27"
                          "L3.12,4.08L3.17,3.88L3.22,3.71L3.29,3.50L3.35,3.35L3.44,3.14L3.50,3.01L3.60,2.80L3.67,2.68L3.79,2.47"
                          "L3.86,2.36L3.99,2.16L4.07,2.04L4.22,1.86L4.32,1.74L4.47,1.56L4.59,1.44L4.75,1.29L4.90,1.16L5.06,1.02"
                          "L5.28,0.87L5.46,0.76L5.69,0.64L5.89,0.54L6.08,0.47L6.29,0.39L6.44,0.34L6.67,0.28L6.79,0.25L7.02,0.20"
                          "L7.11,0.19L7.35,0.15L7.41,0.14L7.64,0.10L7.68,0.10L7.91,0.07L7.92,0.07L8.14,0.04L8.33,0.02L8.53,-0.0"
                          "1L8.57,-0.01L8.75,-0.03L8.81,-0.04L8.99,-0.05L9.05,-0.06L9.22,-0.07L9.29,-0.07L9.46,-0.07L9.54,-0.07"
                          "L9.71,-0.07L9.79,-0.07L9.96,-0.06L10.04,-0.06L10.21,-0.04L10.29,-0.04L10.47,-0.01L10.54,-0.00L10.73,"
                          "0.02L10.76,0.03L10.96,0.06L10.97,0.06L11.19,0.10L11.21,0.10L11.44,0.15L11.48,0.15L11.71,0.20L11.78,0"
                          ".22L12.01,0.27L12.10,0.29L12.32,0.36L12.43,0.39L12.65,0.47L12.79,0.52L13.00,0.61L13.18,0.69L13.36,0."
                          "79L13.58,0.93L13.75,1.04L13.96,1.22L14.11,1.35L14.26,1.51L14.40,1.66L14.52,1.81L14.64,1.98L14.74,2.1"
                          "2L14.85,2.30L14.93,2.44L15.03,2.63L15.09,2.76L15.18,2.95L15.23,3.08L15.30,3.28L15.34,3.41L15.40,3.61"
                          "L15.44,3.75L15.48,3.95L15.51,4.10L15.54,4.29L15.55,4.46L15.57,4.65L15.57,4.82L15.57,5.02L15.56,5.18L"
                          "15.54,5.38L15.52,5.52L15.49,5.72L15.46,5.86L15.42,6.06L15.38,6.19L15.32,6.39L15.28,6.52L15.21,6.71L1"
                          "5.15,6.84L15.07,7.02L15.01,7.15L14.92,7.33L14.84,7.46L14.74,7.63L14.68,7.72L14.57,7.88L14.51,7.96L14"
                          ".41,8.09L14.31,8.21L14.21,8.32L14.10,8.44L13.98,8.55L13.87,8.66L13.74,8.77L13.65,8.84L13.49,8.96L13."
                          "43,9.00L13.25,9.13L13.21,9.16L12.99,9.31L12.97,9.32L12.70,9.49L12.70,9.49L12.38,9.70L12.35,9.72L12.2"
                          "6,9.78L15.38,12.32L15.86,11.80L16.51,11.12L16.51,11.11L17.04,10.54L17.05,10.53L17.45,10.11L20.56,13."
                          "09L20.17,13.50L19.64,14.06L19.00,14.74L18.72,15.04L21.97,17.68L19.25,21.02L15.74,18.16L15.26,18.64L1"
                          "5.23,18.67L14.62,19.27L14.57,19.32L14.06,19.78L13.99,19.85L13.60,20.18L13.50,20.25L13.18,20.49L13.04"
                          ",20.59L12.78,20.75L12.57,20.87L12.35,20.98L12.07,21.09L11.88,21.15L11.57,21.23L11.40,21.25L11.18,21."
                          "28L11.02,21.29L10.96,21.29L10.85,21.29L10.81,21.29L10.71,21.31L10.48,21.36L10.37,21.38L10.11,21.42L1"
                          "0.02,21.43L9.75,21.46L9.68,21.46L9.41,21.48L9.35,21.48L9.08,21.50L9.03,21.50L8.76,21.50L8.73,21.50L8"
                          ".45,21.50L8.43,21.50L8.15,21.50L8.15,21.50L7.87,21.50L7.61,21.50L7.36,21.50L7.08,21.51L6.79,21.51L6."
                          "78,21.51L6.48,21.52L6.45,21.52L6.16,21.52L6.10,21.51L5.81,21.51L5.74,21.50L5.45,21.48L5.35,21.48L5.0"
                          "8,21.45L4.95,21.43L4.69,21.38L4.53,21.35L4.28,21.28L4.13,21.24L3.89,21.16L3.79,21.12L3.55,21.03L3.45"
                          ",20.99L3.22,20.88L3.11,20.83L2.89,20.72L2.78,20.66L2.57,20.53L2.46,20.46L2.26,20.32L2.15,20.24L1.96,"
                          "20.09L1.85,20.00L1.67,19.84L1.55,19.73L1.39,19.56L1.28,19.43L1.13,19.25L1.02,19.10L0.90,18.91L0.81,1"
                          "8.77L0.69,18.56L0.62,18.42L0.52,18.20L0.46,18.07L0.37,17.84L0.32,17.71L0.25,17.47L0.21,17.34L0.15,17"
                          ".09L0.12,16.96L0.07,16.71L0.05,16.56L0.02,16.32L0.01,16.16L0.00,15.92L0.00,15.74L0.01,15.51L0.02,15."
                          "34L0.05,15.11L0.08,14.96L0.12,14.73L0.15,14.58L0.22,14.35L0.26,14.21L0.34,13.98L0.39,13.85L0.48,13.6"
                          "2L0.54,13.50L0.65,13.27L0.71,13.16L0.84,12.93L0.90,12.83L1.05,12.60L1.11,12.50L1.28,12.27L1.34,12.19"
                          "L1.53,11.96L1.59,11.88L1.79,11.66L1.85,11.59L2.06,11.37L2.13,11.30L2.35,11.09L2.41,11.03L2.66,10.81L"
                          "2.71,10.77L2.97,10.55L3.02,10.51L3.30,10.29L3.34,10.26L3.65,10.03L3.68,10.00L4.01,9.77L4.04,9.75L4.3"
                          "9,9.50L4.41,9.49L4.80,9.22L4.84,9.20ZM8.73,6.88L8.75,6.87L9.26,6.57L9.69,6.31L10.05,6.09L10.35,5.89L"
                          "10.60,5.73L10.80,5.60L10.93,5.50L11.01,5.45L11.04,5.42L11.04,5.42L11.04,5.42L11.07,5.39L11.11,5.32L1"
                          "1.14,5.26L11.17,5.21L11.20,5.15L11.22,5.09L11.24,5.02L11.26,4.96L11.26,4.91L11.27,4.86L11.27,4.84L11"
                          ".27,4.83L11.26,4.80L11.25,4.75L11.23,4.69L11.21,4.62L11.18,4.55L11.15,4.50L11.10,4.48L10.98,4.44L10."
                          "82,4.41L10.65,4.37L10.46,4.34L10.26,4.30L10.07,4.27L9.93,4.25L9.82,4.24L9.72,4.23L9.62,4.23L9.53,4.2"
                          "3L9.43,4.23L9.32,4.23L9.20,4.24L9.06,4.26L8.88,4.28L8.88,4.28L8.67,4.31L8.66,4.31L8.44,4.34L8.23,4.3"
                          "6L8.04,4.39L7.88,4.42L7.74,4.45L7.65,4.47L7.63,4.48L7.63,4.48L7.58,4.53L7.53,4.61L7.47,4.69L7.42,4.7"
                          "8L7.37,4.87L7.34,4.95L7.32,5.00L7.32,5.02L7.32,5.04L7.31,5.07L7.32,5.11L7.32,5.17L7.33,5.23L7.35,5.3"
                          "1L7.37,5.40L7.41,5.48L7.45,5.57L7.48,5.63L7.50,5.67L7.57,5.75L7.69,5.89L7.84,6.05L8.02,6.23L8.22,6.4"
                          "1L8.41,6.59L8.59,6.76L8.61,6.77ZM8.30,12.10L8.07,12.24L7.60,12.53L7.20,12.79L6.84,13.03L6.51,13.27L6"
                          ".21,13.48L5.94,13.68L5.70,13.87L5.49,14.05L5.31,14.21L5.14,14.37L4.99,14.53L4.86,14.68L4.74,14.83L4."
                          "64,14.97L4.55,15.10L4.48,15.23L4.43,15.34L4.38,15.44L4.35,15.54L4.33,15.63L4.31,15.71L4.30,15.78L4.3"
                          "0,15.84L4.30,15.91L4.31,16.01L4.33,16.11L4.36,16.22L4.40,16.33L4.44,16.43L4.48,16.52L4.51,16.58L4.54"
                          ",16.62L4.57,16.66L4.61,16.70L4.67,16.75L4.74,16.81L4.83,16.87L4.93,16.93L5.05,16.99L5.17,17.05L5.30,"
                          "17.10L5.41,17.13L5.50,17.16L5.62,17.18L5.78,17.20L5.98,17.21L6.20,17.22L6.45,17.22L6.72,17.21L7.00,1"
                          "7.21L7.00,17.21L7.29,17.20L7.31,17.20L7.59,17.20L7.62,17.20L7.89,17.20L7.90,17.20L8.17,17.20L8.44,17"
                          ".20L8.69,17.20L8.92,17.20L9.14,17.19L9.34,17.17L9.53,17.16L9.69,17.13L9.89,17.09L9.93,17.08L10.16,17"
                          ".04L10.36,17.02L10.55,17.00L10.66,16.99L10.68,16.99L10.88,16.85L11.19,16.58L11.63,16.18L12.21,15.61L"
                          "12.39,15.43Z")}
# (a letter's id in an item's SVG: & is no name's)
MENU_ITEM_IDS = {"&": "amp"}
# Firefight's and Forge's menus' rows, as Campaign's: each picture's name, its
# words and its width (content_extended_menus.py centres them by it)
MENU_ITEMS = [("main_menu/menu_solo", "SOLO", 256),
              ("main_menu/menu_firefight_variants", "FIREFIGHT VARIANTS", 384),
              ("main_menu/menu_single_player", "SINGLE PLAYER", 320),
              ("main_menu/menu_tag_injector", "TAG INJECTOR", 320)]
# the mods' status icons (port/assets/icons/lucide): a mod out of the order it
# asks for, and one that cannot be played (another mod says it cannot be
# played with it, or this build cannot play it): menu_functions.c's
# mods_update shows frame 1 or 2
MOD_STATUS_ICONS = [("triangle-alert", "#FFB020"), ("circle-x", "#FF4040")]


def redraw_letters(redraws: Path) -> dict:
    """the redraws' letters (their <path id="gA">s, one drawing of each
    letter in every item and header), by letter"""
    letters = {}
    for svg in sorted(redraws.rglob("*.svg")):
        if any(part.startswith("_") for part in svg.relative_to(redraws).parts):
            continue
        for letter, path in re.findall(r'<path id="g([A-Z])" d="([^"]+)"', svg.read_text()):
            if letters.setdefault(letter, path) != path:
                sys.exit(f"{svg}: the redraws draw {letter} two ways")
    return letters


# the items with yellow frames too (2 and 3: menu_functions.c's
# menu_functions_picture_frame_offset, while a downloaded tag profile has an
# update), and the yellow (the Social hint's while friend requests wait)
MENU_ITEMS_ALERTED = {"FORGE", "TAG INJECTOR"}
MENU_ITEM_ALERT = "#ffc72c"


def menu_item_frames(text: str, redraws: Path, width: int = 256, disabled: bool = False) -> list:
    """the frames (svg, width, height) of a main menu item of the port's: its
    text in the redraws' own letters (redraw_letters), spaced, placed and
    coloured as their items are, dim, then white with their blue glow; a
    wider one (DAILY CHALLENGE's) as wide as `width`, about the same middle;
    one not yet there (disabled), its one frame grey; one of
    MENU_ITEMS_ALERTED, the two again in yellow"""
    from fontTools.pens.boundsPen import BoundsPen
    from fontTools.svgLib.path import parse_path

    letters = {**MENU_ITEM_LETTERS, **redraw_letters(redraws)}
    glyphs = text.replace(" ", "")
    widths = []
    for letter in glyphs:
        pen = BoundsPen(None)
        parse_path(letters[letter], pen)
        widths.append(pen.bounds[2])
    # (each pair's space; a pair a space parts is keyed with it, "Y C")
    pairs = re.findall(r"(?=([A-Z&] ?[A-Z&]))", text)
    spaces = [MENU_ITEM_SPACES[pair] for pair in pairs]
    middle = MENU_ITEM_MIDDLE + (width - 256) / 2
    x = middle - (sum(widths) + sum(spaces)) * MENU_ITEM_SCALE / 2
    uses = []
    for index, letter in enumerate(glyphs):
        uses.append(f'<use href="#g{MENU_ITEM_IDS.get(letter, letter)}" '
                    f'transform="translate({x:.2f},{MENU_ITEM_TOP}) scale({MENU_ITEM_SCALE})"/>')
        x += (widths[index] + (spaces[index] if index < len(spaces) else 0)) * MENU_ITEM_SCALE
    paths = [f'    <path id="g{MENU_ITEM_IDS.get(letter, letter)}" d="{letters[letter]}"/>' for letter in sorted(set(glyphs))]
    head = ['<svg xmlns="http://www.w3.org/2000/svg" xmlns:xlink="http://www.w3.org/1999/xlink" '
            f'width="{width}" height="64" viewBox="0 0 {width} 64">', "  <defs>", *paths]
    if disabled:
        grey = [*head, "  </defs>", f'  <!-- "{text}" (not yet: grey) -->',
                '  <g id="text" fill="#8c9099" fill-opacity="0.40">', *[f"    {use}" for use in uses], "  </g>",
                "</svg>", ""]
        return [("\n".join(grey), width, 64)]
    dim = [*head, "  </defs>", f'  <!-- "{text}" (normal state: dim blue) -->',
           '  <g id="text" fill="#2895ff" fill-opacity="0.467">', *[f"    {use}" for use in uses], "  </g>", "</svg>", ""]
    glow = [*head, f'    <filter id="glow" filterUnits="userSpaceOnUse" x="0" y="0" width="{width}" height="64">',
            '      <feGaussianBlur stdDeviation="2.19"/>', "    </filter>", "  </defs>",
            f'  <!-- "{text}" (highlighted: white with blue glow) -->',
            '  <g fill="#2895ff" stroke="#2895ff" stroke-width="6.3" stroke-linejoin="round" opacity="0.650" '
            'filter="url(#glow)">', *[f"    {use}" for use in uses], "  </g>",
            '  <g id="text" fill="#fff">', *[f"    {use}" for use in uses], "  </g>", "</svg>", ""]
    frames = [("\n".join(dim), width, 64), ("\n".join(glow), width, 64)]
    if text in MENU_ITEMS_ALERTED:
        frames += [(svg.replace("#2895ff", MENU_ITEM_ALERT).replace("blue", "yellow"), width, 64)
                   for svg, _, _ in frames]
    return frames


def mod_status_frames(icons: Path, size: int = 24) -> list:
    """the frames of the mods' status icon, `size` pixels square (the menus
    draw a bitmap at its size): none, out of order, incompatible"""
    blank = f'<svg xmlns="http://www.w3.org/2000/svg" width="{size}" height="{size}" viewBox="0 0 24 24"/>\n'
    return [(blank, size, size)] + [
        ((icons / f"{icon}.svg").read_text().replace('stroke="currentColor"', f'stroke="{color}"')
         .replace('width="24"', f'width="{size}"').replace('height="24"', f'height="{size}"'), size, size)
        for icon, color in MOD_STATUS_ICONS]


def _text_button(name: str, text, handlers: list, width: int = 128) -> list:
    """a button of the button bar with its own words; with none (None), the
    code's (a text widget's words of the file are drawn again each frame,
    over the code's: ui_widget.c)"""
    pairs = [("type", "text"), ("width", width), ("height", 24), ("bitmap", "bitmaps/text_button_background"),
             *([("text", text)] if text is not None else []), ("font", "ui\\small_ui"), ("color", "#FFFFFFFF"),
             ("align", "center"), ("text_y", 2)]
    return _widget(name, pairs, handlers + ['<on event="left_mouse" run="mouse emit accept event"/>'])


# (the Switch's and the PS5's button hints on the mods' screen, and where they are)
MOD_HINTS = [("mod_hint_save", "%a-button SAVE"), ("mod_hint_toggle", "%y-button ON / OFF"),
             ("mod_hint_move", "MOVE"), ("mod_hint_cancel", "%b-button CANCEL")]
MOD_HINT_PICTURES = [("mod_hint_l_switch", "hints/switch_l"), ("mod_hint_r_switch", "hints/switch_r"),
                     ("mod_hint_l_ps5", "hints/ps5_l1"), ("mod_hint_r_ps5", "hints/ps5_r1")]
MOD_HINT_PLACES = [("mod_hint_save", 8, 415, "switch ps5"), ("mod_hint_toggle", 80, 415, "switch ps5"),
                   ("mod_hint_l_switch", 184, 418, "switch"), ("mod_hint_r_switch", 200, 418, "switch"),
                   ("mod_hint_l_ps5", 184, 418, "ps5"), ("mod_hint_r_ps5", 200, 418, "ps5"),
                   ("mod_hint_move", 218, 415, "switch ps5"), ("mod_hint_cancel", 510, 415, "switch ps5")]

def _mods() -> list:
    """the main menu's MODS and its screen, laid out as the lobby is: on the
    left two thirds the mods as a resource pack list has them (the one at the
    top playing over those below it: the load order upside down), a row each
    with its status icon, name and ON or OFF; on the right third, in the
    lobby's frame, the mod chosen: its name, what is wrong with it, whether it
    is on and its priority, and what its mod.toml says. A turns the mod chosen
    on or off, left and right (and MOVE UP and MOVE DOWN, for the mouse) move
    it; OK keeps it all (load_order.toml) and plays them, Cancel forgets it
    (menu_functions.c). Android has a row fewer, and in its place a second
    bar: IMPORT (a mod's .zip file, the app's file picker,
    HaloActivity.importMods) and DELETE (the mod chosen, at a second press)"""
    base = MODS
    # (the main menu's MODS opens the hub, _mods_hub, whose OPENCE MODS is
    # this screen)
    lines = _widget("main_menu/main_menu_item_mods",
                    [("type", "text"), ("width", 256), ("height", 33), ("bitmap", "main_menu/menu_mods")],
                    [f'<on event="a" open="{base}/hub_screen"/>', f'<on event="start" open="{base}/hub_screen"/>',
                     '<on event="left_mouse" run="mouse emit accept event"/>'])
    lines += _widget(f"{base}/mods_screen", [("width", 640), ("height", 480),
                                             ("flags", "pass_unhandled_to_focused_child pause_game"),
                                             ("bitmap", "bitmaps/gradient")],
                     ['<on event="b" back="true"/>', '<on event="back" back="true"/>',
                      '<child widget="main_menu/new_select/sel_list_desc_bkd"/>',
                      f'<child widget="{base}/mods_list"/>',
                      f'<child widget="{base}/header_mods"/>',
                      # (the Switch's and the PS5's buttons as hints where the
                      # button bar's are, which a touchscreen keeps)
                      *[f'<child widget="{base}/{key}" x="{x}" y="{y}" platform="{platform}"/>'
                        for key, x, y, platform in MOD_HINT_PLACES]])
    lines += _header(f"{base}/header_mods", f"{base}/header_mods")
    # (the lobby's rows, MOD_ROWS of them, scrolling over more mods; the
    # last not on Android, where IMPORT and DELETE are)
    rows = [f'<child{attributes([("widget", f"{base}/op_mod_{index + 1}"), ("x", 20), ("y", 73 + 30 * index), ("platform", "desktop switch ps5 web" if index == MOD_ROWS - 1 else None)])}/>'
            for index in range(MOD_ROWS)]
    lines += _widget(f"{base}/mods_list", [("type", "column_list"), ("width", 640), ("height", 480),
                                           ("flags", "pass_unhandled_to_focused_child up_down_tabs_children"),
                                           ("description", f"{base}/mod_details")],
                     ['<data input="port mods update"/>', '<on event="created" run="port mods init"/>',
                      '<on event="deleted" run="port mods close"/>',
                      # (the north face button - Y, a Switch's X, a PS5's
                      # Triangle - turns the mod chosen on or off, the
                      # shoulders move it: the list's, whatever row has the
                      # focus)
                      '<on event="y" run="port mods toggle"/>', '<on event="white" run="port mods move up"/>',
                      '<on event="black" run="port mods move down"/>', *rows,
                      f'<child widget="{base}/button_bar_files" y="384" platform="android"/>',
                      f'<child widget="{base}/button_bar" y="414"/>'])
    for index in range(MOD_ROWS):
        lines += _widget(f"{base}/op_mod_{index + 1}",
                         [("width", 390), ("height", 28), ("flags", "pass_unhandled_to_focused_child"),
                          ("bitmap", "bitmaps/sel_list_item_bkd_top" if index == 0 else "bitmaps/sel_list_item_bkd"),
                          ("color", "#FF2896FF")],
                         # (A: on the Switch and the PS5 OK, elsewhere, and a
                         # tap, on or off: menu_functions.c's mods_accept)
                         ['<on event="a" run="port mods accept"/>', '<on event="start" run="port mods accept"/>',
                          '<on event="left" run="port mods move up"/>', '<on event="right" run="port mods move down"/>',
                          '<on event="left_mouse" run="mouse emit accept event"/>',
                          f'<child widget="{base}/mod_status" x="8" y="2"/>',
                          f'<child widget="{base}/mod_name" x="34"/>',
                          f'<child widget="{base}/mod_state" x="318"/>'])
    lines += _widget(f"{base}/mod_status", [("controller", 1), ("width", 24), ("height", 24),
                                            ("bitmap", "mods/status")], [])
    lines += _widget(f"{base}/mod_name",
                     [("type", "text"), ("controller", 1), ("width", 284), ("height", 22), ("font", "ui\\large_ui"),
                      ("color", "#FF2896FF"), ("text_y", 4)], [])
    lines += _widget(f"{base}/mod_state",
                     [("type", "text"), ("controller", 1), ("width", 66), ("height", 22), ("font", "ui\\large_ui"),
                      ("color", "#FF2896FF"), ("align", "center"), ("text_y", 4), ("text_flags", "no_focus_test")], [])
    # (in the lobby's frame, sel_list_desc_bkd's: the mod chosen's name, the
    # icon of what is wrong with it, and the rest)
    lines += _widget(f"{base}/mod_details", [("width", 640), ("height", 480)],
                     [f'<child widget="{base}/mod_details_name"/>', f'<child widget="{base}/mod_details_status"/>',
                      f'<child widget="{base}/mod_details_text"/>'])
    lines += _widget(f"{base}/mod_details_name",
                     [("type", "text"), ("controller", 1), ("left", DETAILS_LEFT), ("top", 84), ("width", DETAILS_WIDTH),
                      ("height", 44),
                      ("font", "ui\\large_ui"), ("color", "#FFFFFFFF")], [])
    lines += _widget(f"{base}/mod_details_status", [("controller", 1), ("left", DETAILS_LEFT), ("top", 132), ("width", 16),
                                                    ("height", 16), ("bitmap", "mods/status_small")], [])
    lines += _widget(f"{base}/mod_details_text",
                     [("type", "text"), ("controller", 1), ("left", DETAILS_LEFT), ("top", 130), ("width", DETAILS_WIDTH),
                      ("height", 272), ("font", "ui\\small_ui"), ("color", "#FF2896FF")], [])
    lines += _widget(f"{base}/button_bar",
                     [("type", "column_list"), ("width", 640), ("height", 28),
                      ("flags", "pass_unhandled_to_focused_child left_right_tabs_items")],
                     [f'<child widget="{base}/button_up" y="1" platform="desktop android web"/>',
                      f'<child widget="{base}/button_down" x="140" y="1" platform="desktop android web"/>',
                      f'<child widget="{base}/button_ok" x="370" y="1" platform="desktop android web"/>',
                      '<child widget="common_button_cancel" x="510" y="1" platform="desktop android web"/>'])
    # (Android's, under MOVE UP and MOVE DOWN)
    lines += _widget(f"{base}/button_bar_files",
                     [("type", "column_list"), ("width", 640), ("height", 28),
                      ("flags", "pass_unhandled_to_focused_child left_right_tabs_items")],
                     [f'<child widget="{base}/button_import" y="1"/>',
                      f'<child widget="{base}/button_delete" x="130" y="1"/>'])
    lines += _text_button(f"{base}/button_import", "IMPORT", ['<on event="a" run="port mods import"/>',
                                                             '<on event="start" run="port mods import"/>'])
    lines += _text_button(f"{base}/button_delete", "DELETE", ['<on event="a" run="port mods delete"/>',
                                                             '<on event="start" run="port mods delete"/>'])
    lines += _text_button(f"{base}/button_up", "MOVE UP", ['<on event="a" run="port mods move up"/>',
                                                          '<on event="start" run="port mods move up"/>'])
    lines += _text_button(f"{base}/button_down", "MOVE DOWN", ['<on event="a" run="port mods move down"/>',
                                                              '<on event="start" run="port mods move down"/>'])
    lines += _button(f"{base}/button_ok", 1, ['<on event="a" run="port mods save" back="true"/>',
                                              '<on event="start" run="port mods save" back="true"/>'])
    lines += _hint_widgets(base, MOD_HINTS, MOD_HINT_PICTURES)
    return lines


# ---------- the Map Manager (port/linux/game/map_manager.c): one Custom
# Edition map, opened from the map lists (New Game's and the Map screen's)
# by their MANAGE MAP (MAP_MANAGE_BUTTON, at the top right; X or Y on a
# controller), laid out as the Tag Injector is: on the left two thirds the
# rows of the list shown (the map's FOLDER, DESCRIPTION, PICTURE and DELETE
# MAP, its description's lines, the folders it can be moved to, its picture
# and shots, its replays), a row each with its name and state; on the right
# third, in the lobby's frame, the row chosen's details, and under them its
# picture or shot (map_picture, its picture the code's: ui_widget.c), of the
# menus' picture shape (menu_functions.c's "port maps" and "port map manage"
# functions)

# (MAPS, MAP_MANAGE_BUTTON: at the top, as WIDGET_PATCHES names them)
MAP_MANAGER_ROWS = MOD_ROWS
# the picture: left, top, width and height (140x114's shape, at the frame's
# foot)
MAP_PICTURE_BOUNDS = (412, 239, 200, 163)


def _map_manager() -> list:
    base = MAPS
    back = ['<on event="b" run="port maps back"/>', '<on event="back" run="port maps back"/>']
    lines = _widget(f"{base}/map_manager_screen", [("width", 640), ("height", 480),
                                                   ("flags", "pass_unhandled_to_focused_child pause_game"),
                                                   ("bitmap", "bitmaps/gradient")],
                    [*back, '<child widget="main_menu/new_select/sel_list_desc_bkd"/>',
                     f'<child widget="{base}/maps_list"/>', f'<child widget="{base}/header_maps"/>'])
    lines += _header(f"{base}/header_maps", f"{base}/header_maps")
    rows = [f'<child widget="{base}/op_map_{index + 1}" x="20" y="{73 + 30 * index}"/>'
            for index in range(MAP_MANAGER_ROWS)]
    lines += _widget(f"{base}/maps_list", [("type", "column_list"), ("width", 640), ("height", 480),
                                           ("flags", "pass_unhandled_to_focused_child up_down_tabs_children"),
                                           ("description", f"{base}/map_details")],
                     ['<data input="port maps update"/>', '<on event="created" run="port maps init"/>',
                      '<on event="deleted" run="port maps close"/>', *rows,
                      f'<child widget="{base}/button_bar" y="414"/>'])
    for index in range(MAP_MANAGER_ROWS):
        lines += _widget(f"{base}/op_map_{index + 1}",
                         [("width", 390), ("height", 28), ("flags", "pass_unhandled_to_focused_child"),
                          ("bitmap", "bitmaps/sel_list_item_bkd_top" if index == 0 else "bitmaps/sel_list_item_bkd"),
                          ("color", "#FF2896FF")],
                         ['<on event="a" run="port maps choose"/>', '<on event="start" run="port maps choose"/>',
                          '<on event="left_mouse" run="mouse emit accept event"/>',
                          f'<child widget="{base}/map_name" x="12"/>',
                          f'<child widget="{base}/map_state" x="250"/>'])
    lines += _widget(f"{base}/map_name",
                     [("type", "text"), ("controller", 1), ("width", 238), ("height", 22), ("font", "ui\\large_ui"),
                      ("color", "#FF2896FF"), ("text_y", 4)], [])
    lines += _widget(f"{base}/map_state",
                     [("type", "text"), ("controller", 1), ("width", 132), ("height", 22), ("font", "ui\\small_ui"),
                      ("color", "#FF2896FF"), ("align", "right"), ("text_y", 6), ("text_flags", "no_focus_test")],
                     [])
    # (in the lobby's frame, sel_list_desc_bkd's: the row chosen's title, the
    # rest, and under them its map's picture)
    lines += _widget(f"{base}/map_details", [("width", 640), ("height", 480)],
                     [f'<child widget="{base}/map_details_name"/>', f'<child widget="{base}/map_details_text"/>',
                      f'<child widget="{base}/map_picture"/>'])
    lines += _widget(f"{base}/map_details_name",
                     [("type", "text"), ("controller", 1), ("left", 412), ("top", 84), ("width", 200), ("height", 44),
                      ("font", "ui\\large_ui"), ("color", "#FFFFFFFF")], [])
    left, top, width, height = MAP_PICTURE_BOUNDS
    lines += _widget(f"{base}/map_details_text",
                     [("type", "text"), ("controller", 1), ("left", 412), ("top", 130), ("width", 200),
                      ("height", top - 130), ("font", "ui\\small_ui"), ("color", "#FF2896FF")], [])
    lines += _widget(f"{base}/map_picture", [("controller", 1), ("left", left), ("top", top), ("width", width),
                                            ("height", height), ("bitmap", "blank")], [])
    lines += _widget(f"{base}/button_bar",
                     [("type", "column_list"), ("width", 640), ("height", 28),
                      ("flags", "pass_unhandled_to_focused_child left_right_tabs_items")],
                     [f'<child widget="{base}/button_back" x="510" y="1"/>'])
    lines += _text_button(f"{base}/button_back", "BACK", ['<on event="a" run="port maps back"/>',
                                                         '<on event="start" run="port maps back"/>'])
    # (the map lists' MANAGE MAP, shown with a Custom Edition map of
    # custom_maps chosen: menu_functions.c's map_manage_show; its words
    # alone, centred over the whole button as LEADERBOARD's: an icon's
    # placeholder before them threw them off its middle)
    lines += _text_button(MAP_MANAGE_BUTTON, "MANAGE MAP", ['<on event="a" run="port map manage"/>',
                                                                 '<on event="start" run="port map manage"/>'])
    return lines


# ---------- the main menu's MODS (menu_functions.c's "port hub" functions):
# a hub laid out as the Map Manager is, a row each with its name and state,
# and on the right, in the lobby's frame, the row chosen's details: CE MAPS
# (the Map Manager at its library, the whole of custom_maps: "port ce maps
# init", map_manager.c), MCC MAPS (a hub of its own: REQUIRED FILES, IMPORT
# MCC MAPS, IMPORT MCC SHARED FILES, STEAM WORKSHOP), OPEN CE MODS (_mods'
# screen), and under them COMMUNITY CONTENT, greyed and no row (not yet). A
# row's screen is opened by the code, as an open= handler would, so that its
# B comes back to the row. CE MAPS and MCC MAPS have the desktop's OPEN
# FOLDER at their top right, in their button bars (left and right from BACK)
MODS_HUB = f"{MODS}/hub"
MODS_MCC = f"{MODS}/mcc_maps"
MODS_CE = f"{MODS}/ce_maps"
# (each hub's rows: the code hides those it has no item for)
MODS_HUB_ROWS = 3
MODS_MCC_ROWS = 4
# OPEN FOLDER's place: the screen's top right, beside its title, from its
# button bar (at 414)
MODS_FOLDER_BUTTON_PLACE = (470, 32 - 414)
MODS_FOLDER_BUTTON_WIDTH = 150


def _mods_folder_bar(base: str, back_run, folder_run: str) -> list:
    """a screen's button bar: BACK (back_run, else back=), and the
    desktop's OPEN FOLDER (folder_run) at the screen's top right"""
    x, y = MODS_FOLDER_BUTTON_PLACE
    lines = _widget(f"{base}/button_bar",
                    [("type", "column_list"), ("width", 640), ("height", 28),
                     ("flags", "pass_unhandled_to_focused_child left_right_tabs_items")],
                    [*([f'<child widget="{base}/button_folder" x="{x}" y="{y}" platform="desktop"/>']
                       if folder_run else []),
                     f'<child widget="{base}/button_back" x="510" y="1"/>'])
    back = ([f'<on event="a" run="{back_run}"/>', f'<on event="start" run="{back_run}"/>'] if back_run else
            ['<on event="a" back="true"/>', '<on event="start" back="true"/>'])
    lines += _text_button(f"{base}/button_back", "BACK", back)
    if folder_run:
        lines += _text_button(f"{base}/button_folder", "OPEN FOLDER",
                              [f'<on event="a" run="{folder_run}"/>', f'<on event="start" run="{folder_run}"/>'],
                              MODS_FOLDER_BUTTON_WIDTH)
    return lines


def _hub_header(name: str, text: str) -> list:
    """a screen's title as the Steam Workshop's is: words of the large font"""
    return _widget(name, [("type", "text"), ("controller", 1), ("left", 35), ("top", 11), ("width", 363),
                          ("height", 59), ("text", text), ("font", "ui\\large_ui"), ("color", "#FFFFFFFF"),
                          ("text_x", 13), ("text_y", 16)], [])


def _hub_screen(base: str, screen: str, list_name: str, header: list, rows: int, folder_run: str = None) -> list:
    """a hub's screen (screen, its widget's whole name): its rows (op_map_<n>,
    as the Map Manager's), their details, and BACK"""
    back = ['<on event="b" back="true"/>', '<on event="back" back="true"/>']
    lines = _widget(screen, [("width", 640), ("height", 480),
                             ("flags", "pass_unhandled_to_focused_child pause_game"), ("bitmap", "bitmaps/gradient")],
                    [*back, '<child widget="main_menu/new_select/sel_list_desc_bkd"/>',
                     f'<child widget="{base}/{list_name}"/>', *header])
    lines += _widget(f"{base}/{list_name}", [("type", "column_list"), ("width", 640), ("height", 480),
                                             ("flags", "pass_unhandled_to_focused_child up_down_tabs_children"),
                                             ("description", f"{base}/details")],
                     ['<data input="port hub update"/>', '<on event="created" run="port hub init"/>',
                      '<on event="deleted" run="port hub close"/>',
                      *[f'<child widget="{base}/op_map_{index + 1}" x="20" y="{73 + 30 * index}"/>'
                        for index in range(rows)],
                      f'<child widget="{base}/button_bar" y="414"/>'])
    for index in range(rows):
        lines += _widget(f"{base}/op_map_{index + 1}",
                         [("width", 390), ("height", 28), ("flags", "pass_unhandled_to_focused_child"),
                          ("bitmap", "bitmaps/sel_list_item_bkd_top" if index == 0 else "bitmaps/sel_list_item_bkd"),
                          ("color", "#FF2896FF")],
                         ['<on event="a" run="port hub choose"/>', '<on event="start" run="port hub choose"/>',
                          '<on event="left_mouse" run="mouse emit accept event"/>',
                          f'<child widget="{base}/map_name" x="12"/>',
                          f'<child widget="{base}/map_state" x="282"/>'])
    # (the name across the row, the state at its right end over it: the
    # rows' long names have none)
    lines += _widget(f"{base}/map_name",
                     [("type", "text"), ("controller", 1), ("width", 372), ("height", 22), ("font", "ui\\large_ui"),
                      ("color", "#FF2896FF"), ("text_y", 4)], [])
    lines += _widget(f"{base}/map_state",
                     [("type", "text"), ("controller", 1), ("width", 100), ("height", 22), ("font", "ui\\small_ui"),
                      ("color", "#FF2896FF"), ("align", "right"), ("text_y", 6), ("text_flags", "no_focus_test")],
                     [])
    lines += _widget(f"{base}/details", [("width", 640), ("height", 480)],
                     [f'<child widget="{base}/map_details_name"/>', f'<child widget="{base}/map_details_text"/>'])
    lines += _widget(f"{base}/map_details_name",
                     [("type", "text"), ("controller", 1), ("left", 412), ("top", 84), ("width", 200), ("height", 44),
                      ("font", "ui\\large_ui"), ("color", "#FFFFFFFF")], [])
    lines += _widget(f"{base}/map_details_text",
                     [("type", "text"), ("controller", 1), ("left", 412), ("top", 130), ("width", 200),
                      ("height", 272), ("font", "ui\\small_ui"), ("color", "#FF2896FF")], [])
    lines += _mods_folder_bar(base, None, folder_run)
    return lines


def _mods_hub() -> list:
    # (the main menu's item opens it: _mods)
    # (COMMUNITY CONTENT: words where a fourth row would be, greyed, no row
    # to choose)
    lines = _hub_screen(MODS_HUB, f"{MODS}/hub_screen", "hub_list",
                        [f'<child widget="{MODS_HUB}/header_hub"/>', f'<child widget="{MODS_HUB}/community_content"/>'],
                        MODS_HUB_ROWS)
    # (its title as the main menu's item has it; OPEN CE MODS' screen keeps MODS')
    lines += _hub_header(f"{MODS_HUB}/header_hub", "MAPS & MODS")
    lines += _widget(f"{MODS_HUB}/community_content",
                     [("type", "text"), ("controller", 1), ("left", 32), ("top", 73 + 30 * MODS_HUB_ROWS),
                      ("width", 372), ("height", 22), ("text", "COMMUNITY CONTENT (COMING SOON)"),
                      ("font", "ui\\large_ui"), ("color", "#FF4C5866"), ("text_y", 4),
                      ("text_flags", "no_focus_test")], [])
    lines += _hub_screen(MODS_MCC, f"{MODS_MCC}/mcc_maps_screen", "mcc_list",
                         [f'<child widget="{MODS_MCC}/header_mcc"/>'], MODS_MCC_ROWS, "port mcc maps folder")
    lines += _hub_header(f"{MODS_MCC}/header_mcc", "MASTER CHIEF COLLECTION MAPS")
    # (CUSTOM EDITION MAPS: the Map Manager's rows and details, its list's
    # opening the library's)
    back = ['<on event="b" run="port maps back"/>', '<on event="back" run="port maps back"/>']
    lines += _widget(f"{MODS_CE}/ce_maps_screen", [("width", 640), ("height", 480),
                                                  ("flags", "pass_unhandled_to_focused_child pause_game"),
                                                  ("bitmap", "bitmaps/gradient")],
                     [*back, '<child widget="main_menu/new_select/sel_list_desc_bkd"/>',
                      f'<child widget="{MODS_CE}/maps_list"/>', f'<child widget="{MODS_CE}/header_ce"/>'])
    lines += _hub_header(f"{MODS_CE}/header_ce", "CUSTOM EDITION MAPS")
    lines += _widget(f"{MODS_CE}/maps_list", [("type", "column_list"), ("width", 640), ("height", 480),
                                              ("flags", "pass_unhandled_to_focused_child up_down_tabs_children"),
                                              ("description", f"{MAPS}/map_details")],
                     ['<data input="port maps update"/>', '<on event="created" run="port ce maps init"/>',
                      '<on event="deleted" run="port maps close"/>',
                      *[f'<child widget="{MAPS}/op_map_{index + 1}" x="20" y="{73 + 30 * index}"/>'
                        for index in range(MAP_MANAGER_ROWS)],
                      f'<child widget="{MODS_CE}/button_bar" y="414"/>'])
    lines += _mods_folder_bar(MODS_CE, "port maps back", "port ce maps folder")
    lines += _map_archive()
    return lines


# ---------- CE MAPS' BROWSE MAPS (port/linux/src/map_archive.c,
# menu_functions.c's "port archive" functions): FractumSeraph's map archive,
# laid out as the Steam Workshop is, with its text boxes' names: on the left
# the rows (SEARCH, TYPE, SORT, SHOW, a page of 20 maps, PREVIOUS PAGE and
# NEXT PAGE), scrolling over more; on the right the row chosen's details
MAP_ARCHIVE = f"{MODS_CE}/browse"
MAP_ARCHIVE_ROWS = 11
# the chosen map's screenshot, under its details (archive_picture, the code's:
# ui_widget.c), 4:3 as the archive's screenshots are (map_archive.c fits each
# into its square texture so), its bottom inside the details' frame (406)
MAP_ARCHIVE_PICTURE_BOUNDS = (432, 280, 160, 120)


def _map_archive() -> list:
    base = MAP_ARCHIVE
    back = ['<on event="b" run="port archive back"/>', '<on event="back" run="port archive back"/>']
    lines = _widget(f"{MODS_CE}/browse_screen", [("width", 640), ("height", 480),
                                                ("flags", "pass_unhandled_to_focused_child pause_game"),
                                                ("bitmap", "bitmaps/gradient")],
                    [*back, '<child widget="main_menu/new_select/sel_list_desc_bkd"/>',
                     f'<child widget="{base}/archive_list"/>', f'<child widget="{base}/header_archive"/>'])
    lines += _hub_header(f"{base}/header_archive", "BROWSE MAPS")
    rows = [f'<child widget="{base}/op_map_{index + 1}" x="20" y="{73 + 30 * index}"/>'
            for index in range(MAP_ARCHIVE_ROWS)]
    lines += _widget(f"{base}/archive_list", [("type", "column_list"), ("width", 640), ("height", 480),
                                              ("flags", "pass_unhandled_to_focused_child up_down_tabs_children"),
                                              ("description", f"{base}/archive_details")],
                     ['<data input="port archive update"/>', '<on event="created" run="port archive init"/>',
                      '<on event="deleted" run="port archive close"/>', *rows,
                      f'<child widget="{base}/button_bar" y="414"/>'])
    for index in range(MAP_ARCHIVE_ROWS):
        lines += _widget(f"{base}/op_map_{index + 1}",
                         [("width", 390), ("height", 28), ("flags", "pass_unhandled_to_focused_child"),
                          ("bitmap", "bitmaps/sel_list_item_bkd_top" if index == 0 else "bitmaps/sel_list_item_bkd"),
                          ("color", "#FF2896FF")],
                         ['<on event="a" run="port archive choose"/>', '<on event="start" run="port archive choose"/>',
                          '<on event="left_mouse" run="mouse emit accept event"/>',
                          f'<child widget="{base}/map_name" x="12"/>',
                          f'<child widget="{base}/map_state" x="230"/>'])
    # (the state's right end at 368, short of the details' frame at 381)
    lines += _widget(f"{base}/map_name",
                     [("type", "text"), ("controller", 1), ("width", 214), ("height", 22), ("font", "ui\\large_ui"),
                      ("color", "#FF2896FF"), ("text_y", 4)], [])
    lines += _widget(f"{base}/map_state",
                     [("type", "text"), ("controller", 1), ("width", 118), ("height", 22), ("font", "ui\\small_ui"),
                      ("color", "#FF2896FF"), ("align", "right"), ("text_y", 6), ("text_flags", "no_focus_test")],
                     [])
    lines += _widget(f"{base}/archive_details", [("width", 640), ("height", 480)],
                     [f'<child widget="{base}/map_details_name"/>', f'<child widget="{base}/map_details_text"/>',
                      f'<child widget="{base}/archive_picture"/>'])
    lines += _widget(f"{base}/map_details_name",
                     [("type", "text"), ("controller", 1), ("left", 412), ("top", 84), ("width", 200), ("height", 44),
                      ("font", "ui\\large_ui"), ("color", "#FFFFFFFF")], [])
    left, top, width, height = MAP_ARCHIVE_PICTURE_BOUNDS
    lines += _widget(f"{base}/map_details_text",
                     [("type", "text"), ("controller", 1), ("left", 412), ("top", 130), ("width", 200),
                      ("height", top - 4 - 130), ("font", "ui\\small_ui"), ("color", "#FF2896FF")], [])
    lines += _widget(f"{base}/archive_picture", [("controller", 1), ("left", left), ("top", top), ("width", width),
                                                ("height", height), ("bitmap", "blank")], [])
    lines += _widget(f"{base}/button_bar",
                     [("type", "column_list"), ("width", 640), ("height", 28),
                      ("flags", "pass_unhandled_to_focused_child left_right_tabs_items")],
                     [f'<child widget="{base}/button_back" x="510" y="1"/>'])
    lines += _text_button(f"{base}/button_back", "BACK", ['<on event="a" run="port archive back"/>',
                                                         '<on event="start" run="port archive back"/>'])
    return lines


# ---------- the Steam Workshop (port/linux/src/steam_downloads.c; Mods >
# MASTER CHIEF COLLECTION MAPS > STEAM WORKSHOP, _mods_hub; the widgets keep
# their Network Setup names, which mcc_share.c opens): laid out as the Map Manager is, with its
# text boxes' names (menu_functions.c measures and fills them alike): on the
# left the rows (the account, MCC's shared files, the sort, a page of the
# Halo 1 Workshop's items, the pages), a row each with its name and state;
# on the right, in the lobby's frame, the row chosen's details and, while
# signing in, the QR code to scan (steam_picture, the code's: ui_widget.c)
STEAM_WORKSHOP = f"{PE}/network_setup/steam_workshop"
STEAM_ROWS = 11
# (a fifth smaller than the frame would hold: 160 overflowed it)
STEAM_PICTURE_BOUNDS = (448, 262, 128, 128)


def _steam_workshop() -> list:
    base = STEAM_WORKSHOP
    back = ['<on event="b" run="port steam back"/>', '<on event="back" run="port steam back"/>']
    lines = _widget(f"{base}/steam_workshop_screen", [("width", 640), ("height", 480),
                                                       ("flags", "pass_unhandled_to_focused_child"),
                                                       ("bitmap", "bitmaps/gradient")],
                    [*back, '<child widget="main_menu/new_select/sel_list_desc_bkd"/>',
                     f'<child widget="{base}/steam_list"/>', f'<child widget="{base}/header_steam"/>'])
    lines += _widget(f"{base}/header_steam",
                     [("type", "text"), ("controller", 1), ("left", 35), ("top", 11), ("width", 363), ("height", 59),
                      ("text", "STEAM WORKSHOP"), ("font", "ui\\large_ui"), ("color", "#FFFFFFFF"), ("text_x", 13),
                      ("text_y", 16)], [])
    rows = [f'<child widget="{base}/op_map_{index + 1}" x="20" y="{73 + 30 * index}"/>' for index in range(STEAM_ROWS)]
    lines += _widget(f"{base}/steam_list", [("type", "column_list"), ("width", 640), ("height", 480),
                                            ("flags", "pass_unhandled_to_focused_child up_down_tabs_children"),
                                            ("description", f"{base}/steam_details")],
                     ['<data input="port steam update"/>', '<on event="created" run="port steam init"/>',
                      '<on event="deleted" run="port steam close"/>', *rows,
                      f'<child widget="{base}/button_bar" y="414"/>'])
    for index in range(STEAM_ROWS):
        lines += _widget(f"{base}/op_map_{index + 1}",
                         [("width", 390), ("height", 28), ("flags", "pass_unhandled_to_focused_child"),
                          ("bitmap", "bitmaps/sel_list_item_bkd_top" if index == 0 else "bitmaps/sel_list_item_bkd"),
                          ("color", "#FF2896FF")],
                         ['<on event="a" run="port steam choose"/>', '<on event="start" run="port steam choose"/>',
                          '<on event="left_mouse" run="mouse emit accept event"/>',
                          f'<child widget="{base}/map_name" x="12"/>',
                          f'<child widget="{base}/map_state" x="250"/>'])
    lines += _widget(f"{base}/map_name",
                     [("type", "text"), ("controller", 1), ("width", 238), ("height", 22), ("font", "ui\\large_ui"),
                      ("color", "#FF2896FF"), ("text_y", 4)], [])
    lines += _widget(f"{base}/map_state",
                     [("type", "text"), ("controller", 1), ("width", 134), ("height", 22), ("font", "ui\\small_ui"),
                      ("color", "#FF2896FF"), ("align", "center"), ("text_y", 6), ("text_flags", "no_focus_test")],
                     [])
    lines += _widget(f"{base}/steam_details", [("width", 640), ("height", 480)],
                     [f'<child widget="{base}/map_details_name"/>', f'<child widget="{base}/map_details_text"/>',
                      f'<child widget="{base}/steam_picture"/>'])
    lines += _widget(f"{base}/map_details_name",
                     [("type", "text"), ("controller", 1), ("left", 412), ("top", 84), ("width", 200), ("height", 44),
                      ("font", "ui\\large_ui"), ("color", "#FFFFFFFF")], [])
    left, top, width, height = STEAM_PICTURE_BOUNDS
    lines += _widget(f"{base}/map_details_text",
                     [("type", "text"), ("controller", 1), ("left", 412), ("top", 130), ("width", 200),
                      ("height", top - 130), ("font", "ui\\small_ui"), ("color", "#FF2896FF")], [])
    lines += _widget(f"{base}/steam_picture", [("controller", 1), ("left", left), ("top", top), ("width", width),
                                              ("height", height), ("bitmap", "blank")], [])
    lines += _widget(f"{base}/button_bar",
                     [("type", "column_list"), ("width", 640), ("height", 28),
                      ("flags", "pass_unhandled_to_focused_child left_right_tabs_items")],
                     [f'<child widget="{base}/button_back" x="510" y="1"/>'])
    lines += _text_button(f"{base}/button_back", "BACK", ['<on event="a" run="port steam back"/>',
                                                         '<on event="start" run="port steam back"/>'])
    return lines


# ---------- the Theater (port/linux/REPLAY.md): the main menu's THEATER,
# the replays a host or a client records (port/linux/game/network_replay.c),
# laid out as the Mods screen is: on the left the replays, a row each, the
# newest first (its map and when, and its length), scrolling over more, A
# playing the one chosen (network_replay_playback.c); on the right, in the
# lobby's frame, what the one chosen is; and the buttons: RECORD (ON or OFF,
# network.record_replays), DELETE (the one chosen, at a second press), IMPORT
# and EXPORT (Android's: the app's file and folder pickers,
# HaloActivity.importReplays and exportReplays) and BACK (menu_functions.c's
# "port theater" functions). The Switch and the PS5 have
# fewer rows: under them a QR code of their replay page
# (network_replay_page.c)

THEATER_ROWS = 10
THEATER_QR_ROWS = 6
THEATER_ROW_TOP = 73


def _theater() -> list:
    base = THEATER
    lines = _widget("main_menu/main_menu_item_theater",
                    [("type", "text"), ("width", 256), ("height", 33), ("bitmap", "main_menu/menu_theater")],
                    [f'<on event="a" open="{base}/theater_screen"/>', f'<on event="start" open="{base}/theater_screen"/>',
                     '<on event="left_mouse" run="mouse emit accept event"/>'])
    lines += _widget(f"{base}/theater_screen", [("width", 640), ("height", 480),
                                                ("flags", "pass_unhandled_to_focused_child pause_game"),
                                                ("bitmap", "bitmaps/gradient")],
                     ['<on event="b" back="true"/>', '<on event="back" back="true"/>',
                      '<child widget="main_menu/new_select/sel_list_desc_bkd"/>',
                      f'<child widget="{base}/theater_list"/>',
                      f'<child widget="{base}/header_theater"/>',
                      f'<child widget="{base}/theater_qr_text" platform="switch ps5"/>',
                      # (the consoles' RECORD and DELETE: hints of the north
                      # and west buttons where the button bar's would be,
                      # which a touchscreen keeps; theater_list's bar at 414)
                      f'<child widget="{base}/theater_record_hint" x="8" y="415" platform="switch ps5"/>',
                      f'<child widget="{base}/theater_delete_hint" x="128" y="415" platform="switch ps5"/>',
                      f'<child widget="{base}/theater_back_hint" x="510" y="415" platform="switch ps5"/>'])
    lines += _header(f"{base}/header_theater", f"{base}/header_theater")
    rows = []
    for index in range(THEATER_ROWS):
        rows.append(f'<child{attributes([("widget", f"{base}/op_replay_{index + 1}"), ("x", 20), ("y", THEATER_ROW_TOP + 30 * index), ("platform", "desktop android web" if index >= THEATER_QR_ROWS else None)])}/>')
    lines += _widget(f"{base}/theater_list", [("type", "column_list"), ("width", 640), ("height", 480),
                                              ("flags", "pass_unhandled_to_focused_child up_down_tabs_children"),
                                              ("description", f"{base}/theater_details")],
                     ['<data input="port theater update"/>',
                      # (the west face button - X, a Switch's Y, a PS5's
                      # Square - deletes the replay chosen, asking first; the
                      # north - Y, a Switch's X, a PS5's Triangle - turns
                      # RECORD on or off: the list's, as the main menu's X is,
                      # whatever row has the focus)
                      '<on event="x" run="port theater delete"/>',
                      '<on event="y" run="port theater record"/>',
                      *rows, f'<child widget="{base}/button_bar" y="414"/>'])
    for index in range(THEATER_ROWS):
        lines += _widget(f"{base}/op_replay_{index + 1}",
                         [("width", 390), ("height", 28), ("flags", "pass_unhandled_to_focused_child"),
                          ("bitmap", "bitmaps/sel_list_item_bkd_top" if index == 0 else "bitmaps/sel_list_item_bkd"),
                          ("color", "#FF2896FF")],
                         ['<on event="a" run="port theater watch"/>', '<on event="start" run="port theater watch"/>',
                          '<on event="left_mouse" run="mouse emit accept event"/>',
                          f'<child widget="{base}/theater_replay_name" x="12"/>',
                          f'<child widget="{base}/theater_replay_length" x="290"/>'])
    lines += _widget(f"{base}/theater_replay_name",
                     [("type", "text"), ("controller", 1), ("width", 276), ("height", 22), ("font", "ui\\large_ui"),
                      ("color", "#FF2896FF"), ("text_y", 4)], [])
    lines += _widget(f"{base}/theater_replay_length",
                     [("type", "text"), ("controller", 1), ("width", 90), ("height", 22), ("font", "ui\\large_ui"),
                      ("color", "#FF2896FF"), ("align", "right"), ("text_y", 4), ("text_flags", "no_focus_test")], [])
    # (the Switch's and the PS5's: the replay page's QR code, drawn over this
    # line by menu_functions.c, network_replay_page.c)
    lines += _widget(f"{base}/theater_qr_text",
                     [("type", "text"), ("controller", 1), ("left", 20), ("top", 392), ("width", 390), ("height", 18),
                      ("text", "Scan it to download or upload replays."), ("font", "ui\\small_ui"),
                      ("color", "#FFFFFFFF"), ("align", "center"), ("text_flags", "no_focus_test")], [])
    # (in the lobby's frame, sel_list_desc_bkd's, as the mods' details)
    lines += _widget(f"{base}/theater_details", [("width", 640), ("height", 480)],
                     [f'<child widget="{base}/theater_details_text"/>'])
    lines += _widget(f"{base}/theater_details_text",
                     [("type", "text"), ("controller", 1), ("left", 412), ("top", 84), ("width", 200),
                      ("height", 318), ("font", "ui\\small_ui"), ("color", "#FF2896FF")], [])
    lines += _widget(f"{base}/button_bar",
                     [("type", "column_list"), ("width", 640), ("height", 28),
                      ("flags", "pass_unhandled_to_focused_child left_right_tabs_items")],
                     # (five buttons of 128 across the 640: Android's IMPORT
                     # and EXPORT between DELETE and BACK)
                     [f'<child widget="{base}/button_record" y="1" platform="desktop android web"/>',
                      f'<child widget="{base}/button_delete" x="128" y="1" platform="desktop android web"/>',
                      f'<child widget="{base}/button_import" x="256" y="1" platform="android"/>',
                      f'<child widget="{base}/button_export" x="384" y="1" platform="android"/>',
                      f'<child widget="{base}/button_back" x="512" y="1" platform="desktop android web"/>'])
    # (its words a string list's, OFF and ON, which "port theater update"
    # chooses between: a text widget's own words are its string list's again
    # each time it is drawn, so words set on it would not show)
    lines += _widget(f"{base}/button_record",
                     [("type", "text"), ("width", 128), ("height", 24), ("bitmap", "bitmaps/text_button_background"),
                      ("string_list", f"{base}/record_strings"), ("string_index", 0), ("font", "ui\\small_ui"),
                      ("color", "#FFFFFFFF"), ("align", "center"), ("text_y", 2)],
                     ['<on event="a" run="port theater record"/>', '<on event="start" run="port theater record"/>',
                      '<on event="left_mouse" run="mouse emit accept event"/>'])
    lines += _strings(f"{base}/record_strings", ["RECORD: OFF", "RECORD: ON"])
    # (DELETE alone, as the map lists': the west button's picture beside it
    # does not fit the button; theater_delete_hint, the consoles', has room)
    lines += _text_button(f"{base}/button_delete", "DELETE", ['<on event="a" run="port theater delete"/>',
                                                             '<on event="start" run="port theater delete"/>'])
    # (its words a string list's, as button_record's: "port theater update"
    # chooses OFF or ON)
    lines += _widget(f"{base}/theater_record_hint", [("type", "text"), ("controller", 1), ("width", 150),
                                                     ("height", 24), ("string_list", f"{base}/record_hint_strings"),
                                                     ("string_index", 0), ("font", "ui\\small_ui"),
                                                     ("color", "#FFFFFFFF"), ("text_y", 2),
                                                     ("text_flags", "no_focus_test")], [])
    lines += _strings(f"{base}/record_hint_strings", ["%y-button RECORD: OFF", "%y-button RECORD: ON"])
    lines += _widget(f"{base}/theater_back_hint", [("type", "text"), ("controller", 1), ("width", 128),
                                                   ("height", 24), ("text", "%b-button BACK"),
                                                   ("font", "ui\\small_ui"), ("color", "#FFFFFFFF"),
                                                   ("align", "center"), ("text_y", 2),
                                                   ("text_flags", "no_focus_test")], [])
    lines += _widget(f"{base}/theater_delete_hint", [("type", "text"), ("controller", 1), ("width", 200),
                                                     ("height", 24), ("text", "%x-button DELETE"),
                                                     ("font", "ui\\small_ui"), ("color", "#FFFFFFFF"),
                                                     ("text_y", 2),
                                                     ("text_flags", "no_focus_test")], [])
    lines += _text_button(f"{base}/button_import", "IMPORT", ['<on event="a" run="port theater import"/>',
                                                             '<on event="start" run="port theater import"/>'])
    lines += _text_button(f"{base}/button_export", "EXPORT", ['<on event="a" run="port theater export"/>',
                                                             '<on event="start" run="port theater export"/>'])
    lines += _text_button(f"{base}/button_back", "BACK", ['<on event="a" back="true"/>',
                                                         '<on event="start" back="true"/>'])
    return lines


# ---------- Social (port/linux/game/social_menu.c): opened by the main
# menu's Y. The social settings screen is SCREENS["gameplay/community/
# social"]. It is laid out as the Map Manager is: on the left two thirds
# the rows of the list shown
# (MY ACCOUNT, FRIENDLIST, ACTIVITY,
# SETTINGS; ACCOUNT SUMMARY, SYNC ACCOUNT; YOUR CODE, FRIEND REQUESTS, ADD
# FRIEND, FRIENDS, BLOCKED & MUTED; RECENT PLAYERS, MATCH HISTORY; CHAT NAME,
# CHAT COLOR; a list of friends, a player's page and what can be done about
# them, their matches), a row each with its name and state; on the right
# third, in the lobby's frame, the row chosen's details
# (menu_functions.c's "port social" functions); over both, last, the player's
# card (social_card, drawn by social_menu.c while it is shown)


def _play() -> list:
    """the main menu's PLAY and its screen, as Campaign's: the Halo logo,
    and Campaign's and Multiplayer's items (the PC version's, as they were on
    the main menu), DAILY CHALLENGE (_daily) and Back where the main menu's
    items were"""
    base = PLAY
    lines = _widget("main_menu/main_menu_item_play",
                    [("type", "text"), ("width", 256), ("height", 33), ("bitmap", "main_menu/menu_play")],
                    [f'<on event="a" open="{base}/play_screen"/>', f'<on event="start" open="{base}/play_screen"/>',
                     '<on event="left_mouse" run="mouse emit accept event"/>'])
    # (its items' places, FIREFIGHT's in the list: Content Extended's, which
    # chooses its gametypes before Multiplayer's screen)
    places = [("main_menu/main_menu_item_load_camp", 194), ("main_menu/main_menu_item_multiplayer", 192),
              (FIREFIGHT_ITEM, 192), (DAILY_ITEM, 160), ("main_menu/campaign_select/menu_item_back", 192)]
    top = {name: MAIN_MENU_ITEM_TOP + 32 + MAIN_MENU_ITEM_SPACING * index for index, (name, _) in enumerate(places)}
    lines += _widget(f"{base}/play_screen", [("width", 640), ("height", 480),
                                             ("flags", "pass_unhandled_to_focused_child")],
                     ['<on event="b" back="true"/>', '<on event="back" back="true"/>',
                      f'<child widget="main_menu/halo_logo" y="{MAIN_MENU_LOGO_TOP}"/>', f'<child widget="{base}/play_list"/>',
                      '<child widget="main_menu/current_profile_name"/>'])
    lines += _widget(f"{base}/play_list", [("type", "column_list"), ("width", 640), ("height", 480),
                                           ("flags", "pass_unhandled_to_focused_child up_down_tabs_items")],
                     ['<on event="created" run="port play init"/>'] +
                     [f'<child widget="{name}" x="{x}" y="{top[name]}"/>' for name, x in places])
    # (FORGE, Content Extended's: its own menu, port/forge's; FIREFIGHT: its
    # own too, whose games are Firefight's; "gamemode select" says which,
    # menu_functions.c)
    for item, mode, bitmap, target in [
            (FORGE_ITEM, "forge", "main_menu/menu_forge", "main_menu/forge_select/forge_menu"),
            (FIREFIGHT_ITEM, "firefight", "main_menu/menu_firefight", "main_menu/firefight_select/firefight_menu")]:
        lines += _widget(item, [("type", "text"), ("width", 256), ("height", 33), ("bitmap", bitmap)],
                         [f'<on event="a" run="gamemode select {mode}" open="{target}"/>',
                          f'<on event="start" run="gamemode select {mode}" open="{target}"/>',
                          '<on event="left_mouse" run="mouse emit accept event"/>'])
    return lines


# a tag profile's DOWNLOAD's question (a creator profile's DETAILS,
# social_menu.c; as the skulls' questions): what is missing and where from,
# and its rows (menu_functions.c's "port rebuild ask update" shows those that
# apply): the maps downloaded kept, or deleted once its tags are out (each
# then makes it), START (every map here), or a Steam sign-in first
# (KEEP and DELETE AFTER have no text of their own: the code's names their
# sizes, "KEEP THE MAPS (5.9 GB)", and dims one there is no room for)
# DOWNLOAD THE TAG PROFILE (its owner's uploaded files, of its revision,
# taken whole: no maps) comes after them, a row below KEEP and DELETE AFTER
# (download_files) or below START or SIGN IN TO STEAM (download_files_next)
SOCIAL_DOWNLOAD_ROWS = [("download_keep", None, "port rebuild keep"),
                        ("download_delete", None, "port rebuild delete"),
                        ("download_start", None, "port rebuild start"),
                        ("download_steam", "SIGN IN TO STEAM", "port rebuild steam"),
                        ("download_files", None, "port rebuild files"),
                        ("download_files_next", None, "port rebuild files")]


def _social_download() -> list:
    """DOWNLOAD's question, over the Social screen: its text (the code's)
    and a row of each answer, which goes back to the Social screen, where the
    profile is made under its checklist; B and Cancel back as it was"""
    base = SOCIAL
    lines = _widget(f"{base}/download_screen",
                    [("width", 640), ("height", 480), ("flags", "pass_unhandled_to_focused_child"),
                     ("bitmap", "bitmaps/gradient")],
                    ['<on event="b" back="true"/>', '<on event="back" back="true"/>',
                     f'<child widget="{base}/download_title"/>', f'<child widget="{base}/download_text"/>',
                     f'<child widget="{base}/download_menu"/>'])
    lines += _widget(f"{base}/download_title",
                     [("type", "text"), ("controller", 1), ("left", 40), ("top", 40), ("width", 560), ("height", 36),
                      ("text", "DOWNLOAD TAG PROFILE"), ("font", "ui\\large_ui"), ("color", "#FF2896FF")], [])
    lines += _widget(f"{base}/download_text",
                     [("type", "text"), ("controller", 1), ("left", 40), ("top", 84), ("width", 560), ("height", 196),
                      ("font", "ui\\small_ui"), ("color", "#FFFFFFFF")], [])
    # (KEEP and DELETE AFTER, or START, or SIGN IN TO STEAM; then DOWNLOAD
    # THE TAG PROFILE: three places at most)
    places = {"download_keep": 0, "download_delete": 1, "download_start": 0, "download_steam": 0,
              "download_files": 2, "download_files_next": 1}
    children = ['<data input="port rebuild ask update"/>']
    for row, _, _ in SOCIAL_DOWNLOAD_ROWS:
        children.append(f'<child{attributes([("widget", f"{base}/{row}"), ("x", 64), ("y", 290 + places[row] * 32)])}/>')
    children.append('<child widget="common_button_cancel" x="510" y="415"/>')
    lines += _widget(f"{base}/download_menu",
                     [("type", "column_list"), ("width", 640), ("height", 480),
                      ("flags", "pass_unhandled_to_focused_child up_down_tabs_children")], children)
    for row, label, function in SOCIAL_DOWNLOAD_ROWS:
        lines += _widget(f"{base}/{row}",
                         [("type", "text"), ("width", 512), ("height", 28), ("bitmap", "bitmaps/option_bkds"),
                          ("text", label), ("font", "ui\\large_ui"), ("color", "#FF2896FF"), ("text_x", 13),
                          ("text_y", 4)],
                         [f'<on event="a" run="{function}"/>', f'<on event="start" run="{function}"/>',
                          '<on event="left_mouse" run="mouse emit accept event"/>'])
    return lines


def _social() -> list:
    base = SOCIAL
    back = ['<on event="b" run="port social back"/>', '<on event="back" run="port social back"/>']
    lines = _widget(f"{base}/social_screen", [("width", 640), ("height", 480),
                                              ("flags", "pass_unhandled_to_focused_child pause_game"),
                                              ("bitmap", "bitmaps/gradient")],
                    [*back, '<child widget="main_menu/new_select/sel_list_desc_bkd"/>',
                     f'<child widget="{base}/social_list"/>', f'<child widget="{base}/header_social"/>',
                     f'<child widget="{base}/social_card"/>'])
    lines += _header(f"{base}/header_social", f"{base}/header_social")
    lines += _widget(f"{base}/social_card", [("type", "text"), ("controller", 1), ("left", 20), ("top", 73),
                                             ("width", 600), ("height", 335), ("font", "ui\\small_ui"),
                                             ("color", "#FFFFFFFF"), ("text_flags", "no_focus_test")], [])
    rows = [f'<child widget="{base}/op_soc_{index + 1}" x="20" y="{73 + 30 * index}"/>' for index in range(SOCIAL_ROWS)]
    lines += _widget(f"{base}/social_list", [("type", "column_list"), ("width", 640), ("height", 480),
                                             ("flags", "pass_unhandled_to_focused_child up_down_tabs_children"),
                                             ("description", f"{base}/social_details")],
                     ['<data input="port social update"/>', '<on event="created" run="port social init"/>',
                      '<on event="deleted" run="port social close"/>', *rows,
                      f'<child widget="{base}/button_bar" y="414"/>'])
    for index in range(SOCIAL_ROWS):
        lines += _widget(f"{base}/op_soc_{index + 1}",
                         [("width", 390), ("height", 28), ("flags", "pass_unhandled_to_focused_child"),
                          ("bitmap", "bitmaps/sel_list_item_bkd_top" if index == 0 else "bitmaps/sel_list_item_bkd"),
                          ("color", "#FF2896FF")],
                         ['<on event="a" run="port social choose"/>', '<on event="start" run="port social choose"/>',
                          '<on event="left_mouse" run="mouse emit accept event"/>',
                          f'<child widget="{base}/social_name" x="12"/>',
                          f'<child widget="{base}/social_state" x="250"/>'])
    lines += _widget(f"{base}/social_name",
                     [("type", "text"), ("controller", 1), ("width", 238), ("height", 22), ("font", "ui\\large_ui"),
                      ("color", "#FF2896FF"), ("text_y", 4)], [])
    lines += _widget(f"{base}/social_state",
                     [("type", "text"), ("controller", 1), ("width", 134), ("height", 22), ("font", "ui\\small_ui"),
                      ("color", "#FF2896FF"), ("align", "center"), ("text_y", 6), ("text_flags", "no_focus_test")],
                     [])
    # (in the lobby's frame, sel_list_desc_bkd's: the row chosen's title and
    # the rest)
    lines += _widget(f"{base}/social_details", [("width", 640), ("height", 480)],
                     [f'<child widget="{base}/social_details_name"/>', f'<child widget="{base}/social_details_text"/>'])
    lines += _widget(f"{base}/social_details_name",
                     [("type", "text"), ("controller", 1), ("left", DETAILS_LEFT), ("top", 84), ("width", DETAILS_WIDTH),
                      ("height", 44),
                      ("font", "ui\\large_ui"), ("color", "#FFFFFFFF")], [])
    lines += _widget(f"{base}/social_details_text",
                     [("type", "text"), ("controller", 1), ("left", DETAILS_LEFT), ("top", 130), ("width", DETAILS_WIDTH),
                      ("height", 272), ("font", "ui\\small_ui"), ("color", "#FF2896FF")], [])
    lines += _widget(f"{base}/button_bar",
                     [("type", "column_list"), ("width", 640), ("height", 28),
                      ("flags", "pass_unhandled_to_focused_child left_right_tabs_items")],
                     [f'<child widget="{base}/button_join" x="230" y="1"/>',
                      f'<child widget="{base}/button_options" x="370" y="1"/>',
                      f'<child widget="{base}/button_back" x="510" y="1"/>'])
    # (JOIN: a player's card's, a game of theirs that may be joined; OPTIONS:
    # a player's card's, another's only; "port social update" shows them)
    lines += _text_button(f"{base}/button_join", "JOIN", ['<on event="a" run="port social join"/>',
                                                         '<on event="start" run="port social join"/>'])
    lines += _text_button(f"{base}/button_options", "OPTIONS", ['<on event="a" run="port social options"/>',
                                                               '<on event="start" run="port social options"/>'])
    lines += _text_button(f"{base}/button_back", "BACK", ['<on event="a" run="port social back"/>',
                                                         '<on event="start" run="port social back"/>'])
    lines += _social_download()
    # (the main menu's social column: your totals and friends, and the chat
    # box, drawn over these text boxes: menu_functions.c's
    # menu_functions_text_box_drawn)
    for key, (left, top, width, height) in (("social_home", SOCIAL_HOME), ("social_home_chat", SOCIAL_HOME_CHAT)):
        lines += _widget(f"{base}/{key}", [("type", "text"), ("controller", 1), ("left", left), ("top", top),
                                          ("width", width), ("height", height), ("font", "ui\\small_ui"),
                                          ("color", "#FFFFFFFF"), ("text_flags", "no_focus_test")], [])
    # (the main menu's hint that Y opens it, beside the news' hint, yellow
    # while friend requests wait (menu_functions.c's pc_menu_text_color): a
    # tap or a click on it presses Y, as the news' does X (ui_widget.c's
    # ui_mouse_key_button); shown with social.enabled, "port news hint update")
    lines += _widget(f"{base}/y_butn_social", [("width", 16), ("height", 20)], [])
    lines += _widget(f"{base}/social_hint", [("type", "text"), ("controller", 1), ("width", 150), ("height", 20),
                                            ("text", "%y-button SOCIAL"), ("font", "ui\\small_ui"),
                                            ("color", "#FFCCCCCC"), ("text_flags", "no_focus_test")], [])
    return lines


# the MCC host download prompt (mcc_share.c; menu_functions.c's "port mcc
# share update" packs the shown actions from MCC_DOWNLOAD_ROW_TOP down,
# MCC_DOWNLOAD_ROW_PITCH apart): the header, the stock panel (controller_border,
# its frame 520 by 251 at 50, 106 in the picture) with the map's name and
# what downloading means, the actions in it, and CANCEL under its corner
MCC_DOWNLOAD_PANEL = (10, -30)
MCC_DOWNLOAD_ROW_TOP = 202
MCC_DOWNLOAD_ROW_PITCH = 28


def _mcc_download() -> list:
    """MCC-owned nonblocking consent screen: network updates continue behind it.
    The list's children keep their order (menu_functions.c focuses them by
    it): the panel, DOWNLOAD FROM HOST, DOWNLOAD WITH STEAM, OPEN IN STEAM,
    OPEN IN BROWSER, CANCEL, the header"""
    base = f"{PE}/network_setup/mcc_download"
    actions = [("download", "DOWNLOAD FROM HOST", "download"), ("steam", "DOWNLOAD WITH STEAM", "steam"),
               ("workshop", "OPEN IN STEAM", "workshop"), ("browser", "OPEN IN BROWSER", "browser")]
    panel_x, panel_y = MCC_DOWNLOAD_PANEL
    lines = _widget(f"{base}/screen", [("type", "column_list"), ("width", 640), ("height", 480),
                    ("bitmap", "bitmaps/gradient"),
                    ("flags", "pass_unhandled_to_focused_child up_down_tabs_children")],
                    ['<on event="b" run="port mcc share cancel"/>',
                     '<on event="back" run="port mcc share cancel"/>',
                     '<on event="deleted" run="port mcc share closed"/>',
                     '<data input="port mcc share update"/>',
                     f'<child widget="{base}/panel" x="{panel_x}" y="{panel_y}"/>',
                     *[f'<child widget="{base}/{name}" x="64" y="{MCC_DOWNLOAD_ROW_TOP + MCC_DOWNLOAD_ROW_PITCH * index}"/>'
                       for index, (name, _, _) in enumerate(actions)],
                     f'<child widget="{base}/cancel" x="452" y="338"/>',
                     f'<child widget="{base}/title"/>'])
    lines += _widget(f"{base}/title", [("type", "text"), ("controller", 1), ("left", 35), ("top", 11),
                     ("width", 400), ("height", 59), ("text", "MCC MAP DOWNLOAD"), ("font", "ui\\large_ui"),
                     ("color", "#FFFFFFFF"), ("text_x", 13), ("text_y", 16)], [])
    # (the frame's inside, from 66 and 118 of the picture: 16 in from its edges)
    # (as big as the news's panel, which draws the same picture)
    lines += _widget(f"{base}/panel", [("width", 640), ("height", 480), ("bitmap", "bitmaps/controller_border")],
                     [f'<child widget="{base}/map_title" x="66" y="116"/>',
                      f'<child widget="{base}/description" x="66" y="146"/>'])
    lines += _widget(f"{base}/map_title", [("type", "text"), ("controller", 1), ("width", 488), ("height", 28),
                     ("font", "ui\\large_ui"), ("color", "#FFFFFFFF"), ("text_flags", "no_focus_test")],
                     ['<data input="port mcc share title"/>'])
    lines += _widget(f"{base}/description", [("type", "text"), ("controller", 1),
                     ("width", 488), ("height", 84), ("font", "ui\\small_ui"),
                     ("color", "#FFD2E1F0"), ("text_flags", "no_focus_test")],
                     ['<data input="port mcc share text"/>'])
    for name, text, action in actions:
        # (the settings' rows' pill, as wide as the panel's inside: the
        # longest action is wider than the Settings list's highlight)
        lines += _widget(f"{base}/{name}", [("type", "text"), ("width", 512), ("height", 28),
                         ("bitmap", "bitmaps/option_bkds"), ("text", text), ("font", "ui\\large_ui"),
                         ("color", "#FF2896FF"), ("align", "center"), ("text_y", 4)],
                         [f'<on event="a" run="port mcc share {action}"/>',
                          f'<on event="start" run="port mcc share {action}"/>',
                          '<on event="left_mouse" run="mouse emit accept event"/>'])
    lines += _widget(f"{base}/cancel", [("type", "text"), ("width", 128), ("height", 24),
                     ("bitmap", "bitmaps/text_button_background"), ("text", "CANCEL"), ("font", "ui\\small_ui"),
                     ("color", "#FFFFFFFF"), ("align", "center"), ("text_y", 2)],
                     ['<on event="a" run="port mcc share cancel"/>',
                      '<on event="start" run="port mcc share cancel"/>',
                      '<on event="left_mouse" run="mouse emit accept event"/>'])
    return lines


def _mcc_import() -> list:
    """the map lists' IMPORT's own screen (port/android/host/host_mcc_import.c), opened when a package being imported is on
    disk already: REPLACE it, or KEEP VERSION ON DISK (B too); it stays up while the packages install, and then
    says what was imported, with OK"""
    base = f"{PE}/network_setup/mcc_import"
    lines = _widget(f"{base}/screen", [("type", "column_list"), ("width", 640), ("height", 480),
                    ("bitmap", "bitmaps/gradient"),
                    ("flags", "pass_unhandled_to_focused_child up_down_tabs_children")],
                    ['<on event="b" run="port mcc import keep"/>',
                     '<on event="back" run="port mcc import keep"/>',
                     '<on event="deleted" run="port mcc import closed"/>',
                     '<data input="port mcc import update"/>',
                     f'<child widget="{base}/description" x="40" y="80"/>',
                     f'<child widget="{base}/replace" x="150" y="340"/>',
                     f'<child widget="{base}/keep" x="150" y="380"/>',
                     f'<child widget="{base}/title" x="40" y="24"/>'])
    lines += _widget(f"{base}/title", [("type", "text"), ("width", 560), ("height", 40),
                     ("text", "IMPORT"), ("font", "ui\\large_ui"), ("color", "#FF2896FF")], [])
    lines += _widget(f"{base}/description", [("type", "text"), ("controller", 1),
                     ("width", 560), ("height", 240), ("font", "ui\\small_ui"),
                     ("color", "#FFFFFFFF")], ['<data input="port mcc import text"/>'])
    # (their labels are the screen's to set: KEEP VERSION ON DISK becomes OK once it is done)
    for name, action in [("replace", "replace"), ("keep", "keep")]:
        lines += _widget(f"{base}/{name}", [("type", "text"), ("width", 340), ("height", 32),
                         ("font", "ui\\large_ui"), ("color", "#FF2896FF"), ("align", "center")],
                         [f'<on event="a" run="port mcc import {action}"/>',
                          f'<on event="start" run="port mcc import {action}"/>',
                          '<on event="left_mouse" run="mouse emit accept event"/>'])
    return lines


def _map_import_page() -> list:
    """the consoles' IMPORT (map_import_page.c): the upload page's address and QR code, what to upload there, and how
    the import is going; B closes it"""
    base = f"{PE}/network_setup/map_import_page"
    lines = _widget(f"{base}/screen", [("type", "column_list"), ("width", 640), ("height", 480),
                    ("bitmap", "bitmaps/gradient"),
                    ("flags", "pass_unhandled_to_focused_child up_down_tabs_children")],
                    ['<on event="b" back="true"/>', '<on event="back" back="true"/>',
                     '<on event="deleted" run="port map import page closed"/>',
                     '<data input="port map import page update"/>',
                     f'<child widget="{base}/back" x="195" y="430"/>',
                     f'<child widget="{base}/description" x="40" y="70"/>',
                     f'<child widget="{base}/map_import_qr_text"/>',
                     f'<child widget="{base}/title" x="40" y="24"/>'])
    lines += _widget(f"{base}/title", [("type", "text"), ("width", 560), ("height", 40),
                     ("text", "IMPORT MAPS"), ("font", "ui\\large_ui"), ("color", "#FF2896FF")], [])
    lines += _widget(f"{base}/description", [("type", "text"), ("controller", 1),
                     ("width", 560), ("height", 170), ("font", "ui\\small_ui"),
                     ("color", "#FFFFFFFF"), ("text_flags", "no_focus_test")],
                     ['<data input="port map import page text"/>'])
    # (its QR code drawn above it, from y 252 to 378: menu_functions_text_box_drawn)
    lines += _widget(f"{base}/map_import_qr_text",
                     [("type", "text"), ("controller", 1), ("left", 125), ("top", 392), ("width", 390), ("height", 18),
                      ("text", "Scan it to upload maps."), ("font", "ui\\small_ui"),
                      ("color", "#FFFFFFFF"), ("align", "center"), ("text_flags", "no_focus_test")], [])
    lines += _widget(f"{base}/back", [("type", "text"), ("width", 250), ("height", 32), ("text", "BACK"),
                     ("font", "ui\\large_ui"), ("color", "#FF2896FF"), ("align", "center")],
                     ['<on event="a" back="true"/>', '<on event="start" back="true"/>',
                      '<on event="left_mouse" run="mouse emit accept event"/>'])
    return lines


def _mcc_downloads() -> list:
    base = f"{PE}/network_setup/mcc_downloads"
    lines = _widget(f"{base}/screen", [("type", "column_list"), ("width", 640), ("height", 480),
                    ("bitmap", "bitmaps/gradient"),
                    ("flags", "pass_unhandled_to_focused_child up_down_tabs_children")],
                    ['<on event="created" run="port mcc downloads open"/>',
                     '<on event="b" back="true"/>', '<on event="back" back="true"/>',
                     '<data input="port mcc downloads update"/>',
                     f'<child widget="{base}/description" x="40" y="80"/>',
                     f'<child widget="{base}/previous" x="40" y="300"/>',
                     f'<child widget="{base}/next" x="340" y="300"/>',
                     f'<child widget="{base}/remove" x="195" y="340"/>',
                     f'<child widget="{base}/back" x="195" y="390"/>',
                     f'<child widget="{base}/title" x="40" y="24"/>'])
    lines += _widget(f"{base}/title", [("type", "text"), ("width", 560), ("height", 40),
                     ("text", "MCC DOWNLOADS"), ("font", "ui\\large_ui"), ("color", "#FF2896FF")], [])
    lines += _widget(f"{base}/description", [("type", "text"), ("controller", 1),
                     ("width", 560), ("height", 210), ("font", "ui\\small_ui"),
                     ("color", "#FFFFFFFF")], ['<data input="port mcc downloads text"/>'])
    for name, text in [("previous", "PREVIOUS"), ("next", "NEXT"), ("remove", "REMOVE SELECTED"), ("back", "BACK")]:
        action = 'back="true"' if name == "back" else f'run="port mcc downloads {name}"'
        # The parent supplies the removal/confirmation label. Static text would
        # replace and shrink its owned buffer again in the renderer.
        label = [] if name == "remove" else [("text", text)]
        lines += _widget(f"{base}/{name}", [("type", "text"), ("width", 250), ("height", 32),
                         *label, ("font", "ui\\large_ui"), ("color", "#FF2896FF"), ("align", "center")],
                         [f'<on event="a" {action}/>', f'<on event="start" {action}/>',
                          '<on event="left_mouse" run="mouse emit accept event"/>'])
    return lines

def _pause_team() -> list:
    """the choose team screen of the in-game pause menu, laid out as the main pause
    screen is (values read from its dump): the port's box (the teambox pictures,
    tools/ce_menus.py's pause_art), a list of the map's own menu_bkds buttons, and the
    map's button_key_sm prompts in the box's footer. To line it up, change only the numbers."""
    base = "pause/choose_team"
    box_width = 226            # the stock box's width
    box_height = pause_box_height(2)
    box_x = (640 - box_width) // 2
    centred = (480 - box_height) // 2
    box_y = centred + 19       # bigger moves the box down
    button_width = 202
    button_height = 27
    button_x = box_x + 8       # the stock list is 8 in from the box
    button_top = centred + 30  # bigger moves all three buttons down
    pitch = 35                 # the distance between buttons
    key_x = box_x + 25         # the prompts, as the stock screen has them
    key_y = centred + box_height - 21   # the prompts; bigger moves them down
    buttons = [("blue", "BLUE TEAM", ['<on event="a" run="port team blue" close="all"/>',
                                      '<on event="start" run="port team blue" close="all"/>']),
               ("red", "RED TEAM", ['<on event="a" run="port team red" close="all"/>',
                                    '<on event="start" run="port team red" close="all"/>']),
               ("back", "BACK", ['<on event="a" back="true"/>', '<on event="start" back="true"/>'])]

    lines = _widget(f"{base}/choose_team_screen",
                    [("controller", 1), ("width", 640), ("height", 480),
                     ("flags", "pass_unhandled_to_focused_child")],
                    ['<on event="b" back="true"/>', '<on event="back" back="true"/>',
                     f'<child widget="{base}/box_left" x="{box_x}" y="{box_y}"/>',
                     f'<child widget="{base}/box_center" x="{box_x + 16}" y="{box_y}"/>',
                     f'<child widget="{base}/box_right" x="{box_x + box_width - 16}" y="{box_y}"/>',
                     f'<child widget="{base}/team_list"/>',
                     f'<child widget="ui\\shell\\main_menu\\button_key_sm" x="{key_x}" y="{key_y}"/>'])
    for piece, width in (("left", 16), ("center", box_width - 32), ("right", 16)):
        lines += _widget(f"{base}/box_{piece}",
                         [("width", width), ("height", box_height), ("bitmap", f"pause/teambox_{piece}")], [])
    lines += _widget(f"{base}/team_list",
                     [("type", "column_list"), ("width", 640), ("height", 480),
                      ("flags", "pass_unhandled_to_focused_child up_down_tabs_children")],
                     [f'<child widget="{base}/button_{key}" x="{button_x}" y="{button_top + index * pitch}"/>'
                      for index, (key, _, _) in enumerate(buttons)])
    for key, text, handlers in buttons:
        lines += _widget(f"{base}/button_{key}",
                         [("type", "text"), ("width", button_width), ("height", button_height),
                          ("bitmap", "ui\\shell\\bitmaps\\menu_bkds"), ("text", text), ("font", "ui\\large_ui"),
                          ("color", "#FFFFFFFF"), ("align", "center"), ("text_y", 4)],
                         handlers + ['<on event="left_mouse" run="mouse emit accept event"/>'])
    return lines
