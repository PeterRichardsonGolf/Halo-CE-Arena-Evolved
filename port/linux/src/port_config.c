/*
PORT_CONFIG.C

The native ports' settings (port_config.h), parsed with tomlc17
(port/third_party/tomlc17). Every setting is in the table below with its
type, default, the HALO_* environment variable that overrides it and the
comment written into a new file. The file is read once, on the first
question; unknown keys and values of the wrong type are reported in the log
and the defaults used instead. A new file has every setting commented out at
its default, so that a later version's default reaches it; a setting is
written as a value only when the player chooses one (config_write). Once
the file exists only those lines, the settings a newer version adds and an
older file's layout (config_version) are changed in it, so that the player's
edits and comments stay.
*/

#include "platform.h"
#include "port_config.h"
#if !defined(HALO_ANDROID) && !defined(HALO_WEB)
/* (the command line: --config, --server, --probe...) */
#include "posix.h"
#include "posix_server.h"
#endif
#include "ae_config_players.h" /* AE hook */
#include "ae_server_admin.h" /* AE hook */
#include "ae_private_files.h" /* AE hook */
#include "ae_mac_folder.h" /* AE hook */
#include "ae_restart.h" /* AE hook */
#include "../game/ae_target_framerate_rules.h" /* AE hook */
#include "capture.h"
#include "posix.h"

#include <time.h>
#include "tomlc17.h"

#include <SDL3/SDL.h>
#include <ctype.h>
#include <pthread.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#ifndef _WIN32
#include <unistd.h>
#endif
#ifdef HALO_SWITCH
/* the guest's write is not on the card until the host commits it (port/switch/host/host_main.c) */
void host_storage_commit(void);
#endif

/* ---------- the settings */

enum config_type
{
	_config_boolean,
	_config_integer,
	_config_real,
	_config_string,
};

/* how the setting's environment variable sets it */
enum config_environment
{
	/* the variable's text is the value ("0", "false", "no" and "off" are
	false for a boolean) */
	_environment_value,
	/* the variable being set (not empty, "0", "false", "no" or "off") makes it true */
	_environment_set_is_true,
	/* the variable being set (not empty, "0", "false", "no" or "off") makes it false */
	_environment_set_is_false,
};

/* the builds a setting means something in, and is written for */
enum
{
	/* an earlier version's setting, which a later one replaced: read from an
	older file or the environment (config_carry_over), never written */
	_platform_none = 0,
	_platform_desktop = 1,
	_platform_android = 2,
	_platform_all = _platform_desktop | _platform_android,
	/* (of the desktop builds, only Windows) */
	_platform_windows = 4,
	/* (the web build, which has the desktop's settings, and these) */
	_platform_web = 8,
	/* (a dedicated server's, of the Linux and Windows builds: written into
	config.toml only in server mode) */
	_platform_server = 16,
	/* the original Xbox (ChupathingyCE's port/xbox): not in _platform_all, each
	of its settings marked for it; never this build's (CONFIG_PLATFORM) */
	_platform_xbox = 32,
	/* (the Linux builds whose game runs as a guest of the Android port's
	host, port/linux/host, which have the desktop's settings, and the
	host's own) */
	_platform_guest = 64,
#ifdef HALO_PS5
	/* (the PS5's, port/ps5: a guest build, with the console's own rows and
	the Vulkan renderer's debugging rows, which its host reads) */
	_platform_ps5 = 128,
#elif defined(HALO_MACOS)
	/* (the macOS build's, port/macos: a guest build with the Vulkan
	renderer, whose debugging rows it has) */
	_platform_macos = 128,
#endif
	/* (those hosting from the menus has too, on Android, the Switch and the
	PS5: port/linux/game/host_dashboard.c) */
	_platform_host = 256,
};

/* the Vulkan renderer's debugging rows: Android's, and the PS5's */
#ifdef HALO_PS5
#define PLATFORM_VULKAN (_platform_android | _platform_ps5)
#elif defined(HALO_MACOS)
#define PLATFORM_VULKAN (_platform_android | _platform_macos)
#else
#define PLATFORM_VULKAN _platform_android
#endif

/* the rows the hosts read: Android's and the Switch's, and the PS5's */
#ifdef HALO_PS5
#define PLATFORM_HOST (_platform_android | _platform_ps5)
#else
#define PLATFORM_HOST _platform_android
#endif

/* the gyroscope's rows: every platform's (the phone's on Android, a
controller's with one everywhere: the Switch's, the DualSense, a DualShock
4, a Switch Pro Controller on a PC), and the PS5's (the DualSense's) */
#ifdef HALO_PS5
#define PLATFORM_GYRO _platform_ps5
#else
#define PLATFORM_GYRO _platform_all
#endif

struct config_setting
{
	const char *name;
	enum config_type type;
	/* as it is written in the file */
	const char *default_value;
	/* NULL: none, for a setting the Android app reads from the file itself */
	const char *environment;
	enum config_environment environment_style;
	unsigned platforms;
	const char *comment;
};

/* macOS starts in a window, as its games do */
#ifdef __APPLE__
#define DEFAULT_FULLSCREEN "false"
#else
#define DEFAULT_FULLSCREEN "true"
#endif

/* macOS's audio cuts out with SDL's 512-frame buffer when the mixer is late
(a 10.6 ms budget at 48 kHz); 2048 frames (43 ms) rides that out. Elsewhere
512 keeps the latency low; Android's callback is handed to a thread that
can run the guest (host_sdl.c), which 512 left too little time (the menus'
music broke up) and 1024 does not. */
#ifdef __APPLE__
#define DEFAULT_AUDIO_BUFFER_FRAMES "2048"
#elif defined(HALO_ANDROID)
#define DEFAULT_AUDIO_BUFFER_FRAMES "1024"
#else
#define DEFAULT_AUDIO_BUFFER_FRAMES "512"
#endif

/* crouching's keys (in a browser C alone: a page cannot keep Ctrl+W, Ctrl+S or
Ctrl+D, which moving and crouching would press, from the browser) */
#ifdef HALO_WEB
#define CROUCH_KEYS "\"C\""
#else
#define CROUCH_KEYS "\"Left Ctrl, C\""
#endif

/* display.resolution_scaling's default: on Android the Xbox's 480 lines, which
a phone's GPU draws with time to spare, elsewhere the window's resolution */
#ifdef HALO_ANDROID
#define RESOLUTION_SCALING "\"original\""
#define MAP_SELECTION_LAYOUT "\"filmstrip\""
#else
#define RESOLUTION_SCALING "\"native\""
#define MAP_SELECTION_LAYOUT "\"original\""
#endif

/* (0.7.8) the graphics defaults of the PC builds: smoothed edges, sharp floors, the display's own model
detail and lit models. Android, a browser and the dedicated server (which draws nothing) keep the
Xbox's: off, off, stock, false */
#if defined(HALO_ANDROID) || defined(HALO_WEB) || defined(HALO_SERVER)
#define DEFAULT_ANTI_ALIASING "\"off\""
#define DEFAULT_ANISOTROPIC "\"off\""
#define DEFAULT_MODEL_DETAIL "\"stock\""
#define DEFAULT_PER_PIXEL_LIGHTING "false"
#else
/* (0.8.1, owner 11-11: OpenCE's for a new install, so a weak laptop starts light; 0.7.8 to 0.8.0 had smaa, 16x,
native and true, which a file of theirs keeps: config_new_install_only) */
#define DEFAULT_ANTI_ALIASING "\"off\""
#define DEFAULT_ANISOTROPIC "\"off\""
#define DEFAULT_MODEL_DETAIL "\"stock\""
#define DEFAULT_PER_PIXEL_LIGHTING "false"
#endif

/* (0.8.0) the most a host sends of maps a second: a dedicated server (a data centre's upload) sends 10240 KB/s, a game
hosted at home 4096, so the player's own upload keeps room */
#if defined(HALO_SERVER)
#define DEFAULT_MAP_SHARE_UPLOAD "10240"
#else
#define DEFAULT_MAP_SHARE_UPLOAD "4096"
#endif

/* network.host_port's default (p2p_host_port.h): Halo's own 2302 on the
desktop and Android, so a host's port is the same every run; the consoles
keep a random one */
#if defined(HALO_SWITCH) || defined(HALO_PS5) || defined(HALO_WEB)
#define HOST_PORT_DEFAULT "0"
#else
#define HOST_PORT_DEFAULT "2302"
#endif

static const struct config_setting config_settings[] =
{
	{ "display.fullscreen", _config_boolean, DEFAULT_FULLSCREEN, "HALO_FULLSCREEN", _environment_value, _platform_desktop,
		"When display.mode is empty: true starts borderless, false in a window.\n"
		"F11 switches." },
	{ "display.mode", _config_string, "\"\"", "HALO_DISPLAY_MODE", _environment_value, _platform_desktop,
		"\"fullscreen\", \"borderless\" or \"windowed\". Empty: display.fullscreen's.\n"
		"F11 switches to the window and back." },
	{ "display.resolution", _config_string, "\"native\"", "HALO_RESOLUTION", _environment_value, _platform_desktop,
		"What fullscreen and borderless draw at: \"native\", the display's own, or\n"
		"\"<width>x<height>\" (\"1920x1080\"), 640x480 or more. Fullscreen sets the\n"
		"display to it; borderless draws it scaled to the display." },
	{ "display.resolution_scaling", _config_string, RESOLUTION_SCALING, "HALO_RESOLUTION_SCALING", _environment_value,
		_platform_all,
		"\"native\" draws at the window's resolution (fullscreen, the display's or\n"
		"display.resolution; on Android, the display's); \"75%\", \"50%\" or \"25%\"\n"
		"draw that part of it each way and scale it up; \"original\" draws the\n"
		"Xbox's 480 lines (640x480; on Android, at the display's shape) and\n"
		"scales them up, as Android does unless this is set." },
	{ "display.window_size", _config_string, "\"\"", "HALO_WINDOW_SIZE", _environment_value, _platform_desktop,
		"The window's size, \"<width>x<height>\" (\"1920x1080\"), 640x480 or more.\n"
		"Empty: display.window_scale's." },
	{ "display.window_scale", _config_integer, "2", "HALO_WINDOW_SCALE", _environment_value, _platform_desktop,
		"When display.window_size is empty: the window's size as a multiple of\n"
		"640x480." },
#ifdef HALO_PS5
	/* (the Switch's setting, with the PS5's values: port/ps5/host/host_main.c
	reads it, at the start and when the file changes) */
	{ "display.resolution_limit", _config_string, "\"2160\"", "HALO_RESOLUTION_LIMIT", _environment_value,
		_platform_ps5,
		"The PS5's: the most lines the game draws at, \"2160\" (3840x2160), \"1440\"\n"
		"(2560x1440) or \"1080\" (1920x1080), no more than the display shows (the\n"
		"console's video output), which the picture is scaled to. Changes at once." },
#endif
	{ "display.screen_width", _config_integer, "0", "HALO_SCREEN_WIDTH", _environment_value, _platform_android,
		"The picture's width in columns: 0 matches the display, 640 is 4:3." },
#ifndef HALO_SWITCH
	/* read by the Android host (port/android/host/host_vk_driver.c) */
	{ "display.vk_driver", _config_string, "\"\"", "HALO_VK_DRIVER", _environment_value, _platform_android,
		"The Vulkan driver the Vulkan renderer runs on: empty for the phone's own;\n"
		"or the name of a driver archive (an adrenotools zip) in freedreno_drivers\n"
		"in the game's folder, which Video Setup lists: the Turnip build the app\n"
		"downloads on an Adreno GPU, and any other put or imported there. One that\n"
		"does not load is logged and the phone's own is used." },
	/* read by the Android host before the game starts, to choose the game
	image built with that renderer (port/android/VULKAN.md) */
	{ "display.renderer", _config_string, "\"vulkan\"", "HALO_RENDERER", _environment_value, _platform_android,
		"How the game draws: \"vulkan\" (over display.vk_driver; OpenGL ES if Vulkan\n"
		"cannot start, which sets this to \"gl\") or \"gl\" (OpenGL ES over the\n"
		"phone's driver). Takes effect the next time the game starts. See the Android\n"
		"README, \"Graphics: OpenGL ES and Vulkan\"." },
#endif
	{ "display.texture_decode", _config_string, "\"auto\"", "HALO_TEXTURE_DECODE", _environment_value,
		_platform_android,
		"Where compressed textures are unpacked: \"gpu\", \"cpu\" (more memory) or\n"
		"\"auto\" (\"cpu\" on Adreno graphics, \"gpu\" on others)." },
	{ "display.vsync", _config_boolean, "true", "HALO_NO_VSYNC", _environment_set_is_false, _platform_all,
		"Wait for the display between frames; false draws as fast as possible." },
	{ "display.max_fps", _config_integer, "0", "HALO_MAX_FPS", _environment_value, _platform_all, /* AE hook */
		"With vsync off, the most frames a second: 0 for twice the display's\n"
		"refresh rate, -1 for no limit (which can hang some Intel graphics).\n"
		"Under gamescope (the Steam Deck's Game Mode), the display's refresh\n"
		"rate or a whole fraction of it (60 at 60 Hz, or 30) keeps the frames\n"
		"in step with the display, as V-Sync does." },
	{ "display.max_fps_own", _config_integer, "-2", "HALO_MAX_FPS_OWN", _environment_value, _platform_desktop, /* AE hook */
		"Kept by the game: the FRAME RATE LIMIT you set, while TARGET FRAMERATE\n"
		"holds display.max_fps higher; it comes back when the target goes\n"
		"down. -2: none kept." },
#if !defined(HALO_ANDROID) && !defined(HALO_WEB)
	{ "display.nvidia_threading", _config_string, "\"on\"", "HALO_NVIDIA_THREADING", _environment_value,
		_platform_desktop,
		"NVIDIA OpenGL threaded optimisation after a restart. \"on\" requests threading\n"
		"for OpenCE only. \"auto\" keeps the driver's settings." },
#endif
	{ "display.frames_in_flight", _config_integer, "3", "HALO_FRAMES_IN_FLIGHT", _environment_value,
		_platform_desktop,
		"The most frames the GPU has queued (1 to 8): a frame waits for the GPU\n"
		"to finish the one this many before it, so that frames come evenly when\n"
		"the GPU is the slower; 0 leaves it to the driver." },
	{ "display.low_latency", _config_string, "\"off\"", "HALO_LOW_LATENCY", _environment_value, _platform_desktop, /* AE hook */
		"Less delay from your hands to the screen: \"off\", \"on\" or \"boost\".\n"
		"With V-Sync and display.interpolation on, in a game, the game waits\n"
		"before it reads input so a frame ends just before the next refresh.\n"
		"\"boost\" also keeps one frame in flight, flushes the GPU before the\n"
		"swap and spins for the last half millisecond; it can lower the frame\n"
		"rate on a weak GPU." },
	{ "display.target_framerate", _config_string, "\"off\"", "HALO_TARGET_FRAMERATE", _environment_value, _platform_desktop, /* AE hook */
		"One player: the frame rate the 3D view holds by drawing at a lower\n"
		"resolution, down to half each way, and back up when it can: \"off\",\n"
		"\"60\", \"90\", \"120\", \"144\" or \"display\" (the screen's refresh rate).\n"
		"It caps no frames (display.max_fps does), and holds no more than the\n"
		"refresh rate with V-Sync, display.max_fps's cap without. The HUD and\n"
		"menus stay sharp. Needs display.resolution_scaling \"native\"." },
	{ "display.target_60_fps", _config_boolean, "false", "HALO_TARGET_60_FPS", _environment_value, _platform_none, /* AE hook */
		"An earlier version's: true is display.target_framerate \"60\", false\n"
		"\"off\", unless that is set itself." },
	{ "display.split_graphics", _config_string, "\"auto\"", "HALO_SPLIT_GRAPHICS", _environment_value, _platform_all, /* AE hook */
		"The graphics while two to four players share the screen: \"auto\"\n"
		"(the PERFORMANCE preset), \"same\" (one player's), \"quality\" or\n"
		"\"performance\"." },
	{ "display.split_target_framerate", _config_string, "\"60\"", "HALO_SPLIT_TARGET_FRAMERATE", _environment_value, /* AE hook */
		_platform_desktop,
		"Split screen: display.target_framerate for every view while two to\n"
		"four players share the screen." },
	{ "display.split_target_60_fps", _config_boolean, "true", "HALO_SPLIT_TARGET_60_FPS", _environment_value, /* AE hook */
		_platform_none,
		"An earlier version's: true is display.split_target_framerate \"60\",\n"
		"false \"off\", unless that is set itself." },
	{ "display.nvidia_threaded", _config_boolean, "true", "HALO_NVIDIA_THREADED", _environment_value, /* AE hook */
		_platform_desktop,
		"Linux with an NVIDIA GPU: the driver's own threaded mode\n"
		"(__GL_THREADED_OPTIMIZATIONS), which hands the game's GL calls to a\n"
		"thread of the driver's: many more frames a second where the game, not\n"
		"the GPU, sets the pace. Read at start; __GL_THREADED_OPTIMIZATIONS set\n"
		"in the environment wins. Other drivers and Windows ignore it." },
	{ "display.split_two_players", _config_string, "\"auto\"", "HALO_SPLIT_TWO_PLAYERS", _environment_value, /* AE hook */
		_platform_all,
		"How two players share the screen: \"top_and_bottom\", \"side_by_side\"\n"
		"(each view the screen's full height), or \"auto\" (side by side on a\n"
		"screen 21:9 or wider, top and bottom on a narrower one)." },
	{ "display.split_hud", _config_string, "\"compact\"", "HALO_SPLIT_HUD", _environment_value, _platform_all, /* AE hook */
		"The HUD while two players play side by side: \"one_player\" draws the\n"
		"one-player HUD in each view, \"compact\" split screen's smaller one.\n"
		"Top and bottom, and three or four players, always use compact." },
	{ "display.split_side_bars", _config_boolean, "false", "HALO_SPLIT_SIDE_BARS", _environment_value, _platform_all, /* AE hook */
		"Two players top and bottom: each view no wider than 1440:538, with black\n"
		"bars beside it (fewer pixels to draw, a less stretched view)." },
	{ "display.performance", _config_string, "\"off\"", "HALO_PERFORMANCE", _environment_value, _platform_all,
		"A line of performance at the top of the screen, above the HUD: \"fps\"\n"
		"(the frames a second), \"minimal\" (and the frame time), \"full\" (and\n"
		"the frame rate's 1% low and the draws of a frame), or \"off\"." },
	{ "display.performance_position", _config_string, "\"top_right\"", "HALO_PERFORMANCE_POSITION",
		_environment_value, _platform_all,
		"Where display.performance's line is: \"top_left\" or \"top_right\"." },
	{ "display.performance_ping", _config_boolean, "true", "HALO_PERFORMANCE_PING", _environment_value, /* AE hook */
		_platform_all,
		"In a network game, display.performance's line ends with this machine's\n"
		"ping to the host (the host: MAX PING, its slowest client's)." },
	{ "display.ping", _config_string, "\"off\"", "HALO_PING", _environment_value, /* AE hook */
		_platform_all,
		"In a network game, this machine's ping to the host on display.performance's line\n"
		"(the host: MAX PING, its slowest client's), alone on it while display.performance\n"
		"is off: \"off\", \"number\" or \"number_and_bars\" (and four bars, as the old\n"
		"display.latency_meter drew). One setting for the PC, not for each player." },
	{ "display.coordinates", _config_boolean, "false", "HALO_COORDINATES", _environment_value, /* AE hook */
		_platform_all,
		"For map makers: the performance line (alone when display.performance\n"
		"is off) ends with player 1's position in world units and facing in\n"
		"degrees: \"X 97.65 Y -169.62 Z 0.26  FACING 21\" (the camera's\n"
		"position while they have no body)." },
	/* (display.performance's before it: config_carry_over) */
	{ "display.fps_counter", _config_string, "\"off\"", "HALO_FPS_COUNTER", _environment_value, _platform_none,
		"The frames a second, at the top of the screen: \"top_left\",\n"
		"\"top_right\", or \"off\" (before that, true for the top right)." },
	{ "display.performance_overlay", _config_string, "\"off\"", "HALO_PERFORMANCE_OVERLAY", _environment_value,
		_platform_none,
		"The frame rate, its 1% low, the frame time and the draws of a frame, at\n"
		"the top of the screen: \"top_left\", \"top_right\", or \"off\" (before\n"
		"that, true for the top right)." },
	/* port: the frame counter the game draws at the bottom right of a game
	(main.c's main_framerate_render, display_framerate) for a setting, so the
	settings screens show it (tools/port_settings.py) and it is kept in
	config.toml: true to draw it, green from 30 frames a second, red below */
	{ "display.show_fps", _config_boolean, "false", "HALO_SHOW_FPS", _environment_set_is_true, _platform_all,
		"Draw the frame rate at the bottom right of a game, counted over half a\n"
		"second: green from 30 frames a second, red below." },
	{ "display.anti_aliasing", _config_string, DEFAULT_ANTI_ALIASING, "HALO_ANTI_ALIASING", _environment_value, _platform_all,
		"Smoothing of jagged edges, which the Xbox did not have: \"off\"; \"fxaa\"\n"
		"or \"smaa\" smooth the 3D view once it is drawn (the HUD and menus stay\n"
		"sharp); \"ssaa2x\" draws at twice the resolution each way (four times\n"
		"the work); \"msaa2x\", \"msaa4x\" or \"msaa8x\" draw with that many samples\n"
		"a pixel. Android has \"fxaa\" for \"smaa\", and no \"ssaa2x\". The default:\n"
		"\"off\" (0.7.8 to 0.8.0: \"smaa\" on computers, kept by their files)." },
	{ "display.interpolation", _config_boolean, "true", "HALO_INTERPOLATION", _environment_value, _platform_all,
		"Draw a frame for every display refresh, blending between the game's 30\n"
		"ticks a second; false keeps the original 30 frames a second." },
	{ "display.menu_cursor", _config_string, "\"large\"", "HALO_MENU_CURSOR", _environment_value, _platform_desktop,
		"The menus' pointer for the mouse: the game's blue arrow, \"small\",\n"
		"\"medium\", \"large\" or \"extra_large\" (18, 24, 32 or 40 of the menus'\n"
		"480 lines tall, at any resolution), or \"off\" for the system's pointer." },
	{ "display.direct_camera", _config_boolean, "true", "HALO_DIRECT_CAMERA", _environment_value, _platform_desktop,
		"In first person, point the view where the player aims now instead of\n"
		"where the last tick left it: the view turns the frame the mouse moves,\n"
		"not up to two ticks (66 ms) later." },
	{ "display.fov", _config_real, "0.0", "HALO_FOV", _environment_value, _platform_all,
		"The first-person view's field of view on foot, in degrees across at\n"
		"16:9 (20 to 150); 0 keeps the stock view. Vehicles, cinematics and\n"
		"scripted cameras keep their own." },
	{ "display.split_fov", _config_real, "-1.0", "HALO_SPLIT_FOV", _environment_value, _platform_all, /* AE hook */
		"The field of view while two to four players share the screen, in\n"
		"degrees across at 16:9 (20 to 150); 0 keeps the stock view, -1 uses\n"
		"display.fov. One player always plays with display.fov." },
	{ "display.viewmodel_sway", _config_real, "0", "HALO_VIEWMODEL_SWAY", _environment_value, _platform_all, /* AE hook */
		"How far the first-person weapon leans as you turn and walk, in percent\n"
		"of the stock lean (0 to 100): 0 (the default) holds it still in its\n"
		"place, locked to the crosshair; 100 is the stock sway. Below 100, or with\n"
		"display.viewmodel_sway_speed above 1, the sway is stepped every frame." },
	{ "display.viewmodel_sway_speed", _config_real, "1", "HALO_VIEWMODEL_SWAY_SPEED", _environment_value, _platform_all, /* AE hook */
		"How fast the first-person weapon's sway catches up with your turning and\n"
		"walking: 1 is the stock speed, 2 twice as fast, up to 8." },
	{ "display.reticle_scale", _config_real, "0.0", "HALO_RETICLE_SCALE", _environment_value, _platform_all,
		"The aiming reticle's size, as a multiple of the stock reticle, from\n"
		"0.25 to 4; 0 keeps it on its aim as display.fov widens the view." },
	{ "display.viewmodel_fov", _config_real, "0.0", "HALO_VIEWMODEL_FOV", _environment_value, _platform_all,
		"The first-person weapon's and hands' field of view, in degrees across\n"
		"at 16:9 (20 to 150); 0 keeps the weapon's stock view, also when\n"
		"display.fov widens the world." },
	{ "display.viewmodel_visible", _config_boolean, "true", "HALO_VIEWMODEL_VISIBLE", _environment_value, _platform_all,
		"Draw the first-person weapon, hands and what is attached to them.\n"
		"Off, they are not drawn; firing, animation, sound and lights go on." },
	{ "display.anisotropic", _config_string, DEFAULT_ANISOTROPIC, "HALO_ANISOTROPIC", _environment_value, /* AE hook */
		_platform_all,
		"Anisotropic filtering of the world's textures: \"off\" (as the Xbox:\n"
		"floors and walls blur at a grazing angle), \"2x\", \"4x\", \"8x\" or \"16x\"\n"
		"(sharper, at a little cost; the graphics card's most at most)." },
	{ "display.zoom_blur", _config_boolean, "false", "HALO_ZOOM_BLUR", _environment_value, /* AE hook */
		_platform_all,
		"The blur a zoomed weapon's scope puts at the screen's edges (the weapon's\n"
		"HUD screen effect, single view only), as Halo does; false: a clear view\n"
		"to the edges. The scope's own mask and its tint stay." },
	{ "display.vehicle_camera_recenter", _config_boolean, "true", "HALO_VEHICLE_CAMERA_RECENTER", _environment_value, /* AE hook */
		_platform_all,
		"A vehicle's camera swings back behind the vehicle when you let go of its\n"
		"free look (the orbit around it). False: it stays where you left it, until\n"
		"you change seat or vehicle." },
	{ "display.far_clip_distance", _config_real, "1024.0", "HALO_FAR_CLIP_DISTANCE", _environment_value, _platform_all,
		"How far the world is drawn, up to 10000. 1024: the Xbox's." },
	{ "display.match_timer", _config_boolean, "false", "HALO_MATCH_TIMER", _environment_value, _platform_all,
		"In a multiplayer game with a time limit, show the time left at the top\n"
		"of the screen; false shows it only on the scoreboard, as the Xbox did.\n"
		"(OpenCE build-244's match clock of this name is never drawn in Arena\n"
		"Evolved, whose own is display.match_clock.)" },
	{ "display.passenger_third_person", _config_boolean, "false", "HALO_PASSENGER_THIRD_PERSON", _environment_value, _platform_all,
		"Third-person Warthog and Scorpion passengers. Weapon zoom is disabled." },
	{ "display.high_res_hud", _config_boolean, "true", "HALO_HIGH_RES_HUD", _environment_value, _platform_all,
		"Draw the HUD (meters, counters, panels, motion sensor, reticles,\n"
		"waypoints, scopes) from the high-res assets (8x the maps' bitmaps);\n"
		"false draws the maps' own bitmaps." },
	{ "display.hud_button_style", _config_string, "\"classic\"", "HALO_HUD_BUTTON_STYLE", _environment_value, _platform_all,
		"Manual high-res gameplay button style, preserved while automatic detection\n"
		"is on. Xbox: classic, gems, xbox_modern (Classic Flat), xbox_duke, xbox_slim, xbox_360, xbox_one.\n"
		"PlayStation: ps_classic (Default), ps_modern, ps_gems, ps_dark_gems.\n"
		"Switch: switch_classic (Default), switch_modern, switch_gems. Controllers require high_res_hud.\n"
		"keyboard selects binding-aware gameplay keycaps independently of high_res_hud." },
	{ "display.menu_button_glyphs", _config_boolean, "false", "HALO_MENU_BUTTON_GLYPHS", _environment_value, _platform_all,
		"Use the selected keyboard/controller style in PC-menu face-button legends." },
	{ "display.menu_glyph_style", _config_string, "\"xbox_default\"", "HALO_MENU_GLYPH_STYLE", _environment_value, _platform_all,
		"Xbox menu A/B/X/Y buttons: xbox_default (Dark Gems), xbox_duke, xbox_slim, xbox_360 or xbox_one.\n"
		"Requires menu_button_glyphs and a detected or manually selected Xbox style. Slim and 360 share artwork." },
	{ "display.map_selection_layout", _config_string, MAP_SELECTION_LAYOUT, "HALO_MAP_SELECTION_LAYOUT", _environment_value, _platform_all,
		"Levels, maps, gametypes, profiles and multiplayer colours. original lists names, filmstrip shows five rows with pictures, xbox shows three cards." },
	{ "display.map_thumbnail_style", _config_string, "\"default\"", "HALO_MAP_THUMBNAIL_STYLE", _environment_value, _platform_all,
		"Pictures in lobbies, voting and the original and xbox map selection layouts. default fades the picture into the panel.\n"
		"original shows a smaller picture with a thin border." },
	{ "display.keyboard_glyphs", _config_boolean, "true", "HALO_KEYBOARD_GLYPHS", _environment_value, _platform_all, /* AE hook */
		"With auto button detection on, show binding-aware gameplay keycaps after\n"
		"keyboard/mouse activity. Off preserves existing prompts. Manual keyboard\n"
		"style works with detection off. Menu legends require menu_button_glyphs." },
	{ "display.hud_bumper_style", _config_string, "\"original\"", "HALO_HUD_BUMPER_STYLE", _environment_value, _platform_all,
		"Xbox Classic and Classic Gems bumpers: original or slim (black/white),\n"
		"or modern (LB/RB). Shared by local players, including automatic detection." },
	{ "display.hud_bumper_style_duke", _config_string, "\"original\"", "HALO_HUD_BUMPER_STYLE_DUKE", _environment_value, _platform_all,
		"Xbox Duke bumpers: original or slim (black/white), or modern (LB/RB)." },
	{ "display.hud_start_back_style_duke", _config_string, "\"original\"", "HALO_HUD_START_BACK_STYLE_DUKE", _environment_value, _platform_all,
		"Xbox Duke Start and Back: original (labels), slim (dark arrows) or xbox_360 (silver arrows)." },
	{ "display.hud_bumper_style_slim", _config_string, "\"slim\"", "HALO_HUD_BUMPER_STYLE_SLIM", _environment_value, _platform_all,
		"Xbox Slim bumpers: original or slim (black/white), or modern (LB/RB)." },
	{ "display.hud_start_back_style_slim", _config_string, "\"slim\"", "HALO_HUD_START_BACK_STYLE_SLIM", _environment_value, _platform_all,
		"Xbox Slim Start and Back: original (labels), slim (dark arrows) or xbox_360 (silver arrows)." },
	{ "display.hud_bumper_style_360", _config_string, "\"modern\"", "HALO_HUD_BUMPER_STYLE_360", _environment_value, _platform_all,
		"Xbox 360 bumpers: original or slim (black/white), or modern (LB/RB)." },
	{ "display.hud_start_back_style_360", _config_string, "\"xbox_360\"", "HALO_HUD_START_BACK_STYLE_360", _environment_value, _platform_all,
		"Xbox 360 Start and Back: original (labels), slim (dark arrows) or xbox_360 (silver arrows)." },
	{ "input.auto_button_detection", _config_boolean, "true", "HALO_AUTO_BUTTON_DETECTION", _environment_value, _platform_all,
		"Limit Button Style to the assigned controller's family. Unknown devices\n"
		"keep the manual choice. Device detection itself is always available." },
	{ "input.controller_navigation", _config_boolean, "true", "HALO_CONTROLLER_NAVIGATION", _environment_value, _platform_all,
		"Show controller shortcuts in PC menus while a controller is connected,\n"
		"or always when Auto Button Detection is off." },
	{ "input.controller_p1", _config_string, "\"\"", "HALO_CONTROLLER_P1", _environment_value, _platform_all,
		"P1 custom controller layout; empty uses the profile. Edit in Gamepads >\n"
		"Button Remapping. v3: stores 26 physical-button names, including unbound.\n"
		"Gameplay and debug camera have separate bindings. Old ten-action and v2 layouts\n"
		"are accepted. See docs/reading/controller_remapping.md for the full order." },
	{ "input.controller_p2", _config_string, "\"\"", "HALO_CONTROLLER_P2", _environment_value, _platform_all,
		"P2 custom controller buttons, same format as controller_p1. Empty uses the profile." },
	{ "input.controller_p3", _config_string, "\"\"", "HALO_CONTROLLER_P3", _environment_value, _platform_all,
		"P3 custom controller buttons, same format as controller_p1. Empty uses the profile." },
	{ "input.controller_p4", _config_string, "\"\"", "HALO_CONTROLLER_P4", _environment_value, _platform_all,
		"P4 custom controller buttons, same format as controller_p1. Empty uses the profile." },
	{ "display.hud_button_style_xbox", _config_string, "\"classic\"", "HALO_HUD_BUTTON_STYLE_XBOX", _environment_value, _platform_all,
		"Remembered automatic Xbox style: classic, gems, xbox_modern (Classic Flat), xbox_duke, xbox_slim, xbox_360, xbox_one." },
	{ "display.hud_button_style_ps", _config_string, "\"ps_classic\"", "HALO_HUD_BUTTON_STYLE_PS", _environment_value, _platform_all,
		"Remembered automatic PlayStation style: ps_classic (Default), ps_modern, ps_gems, ps_dark_gems." },
	{ "display.hud_button_style_switch", _config_string, "\"switch_classic\"", "HALO_HUD_BUTTON_STYLE_SWITCH", _environment_value, _platform_all,
		"Remembered automatic Switch style: switch_classic (Default), switch_modern, switch_gems." },
	{ "display.ally_reticle", _config_boolean, "true", "HALO_ALLY_RETICLE", _environment_value, _platform_all, /* AE hook */
		"ALLY RETICLE: your reticle turns green when you aim at an ally (a\n"
		"teammate, a co-op partner, a marine), as it turns red over an enemy.\n"
		"Only what this machine draws changes." },
	{ "display.high_res_text", _config_boolean, "true", "HALO_HIGH_RES_TEXT", _environment_value, _platform_all,
		"Draw the menus' and HUD's text and titles with high-res fonts." },
	{ "display.widescreen_loading", _config_boolean, "true", "HALO_WIDESCREEN_LOADING", _environment_value, _platform_all,
		"Widen the stock loading screen, keeping its original picture, sweep\n"
		"and glow trails. False keeps the central 4:3 framing." },
	{ "display.high_res_font", _config_string, "\"\"", "HALO_HIGH_RES_FONT", _environment_value, _platform_all,
		"A font file (.ttf or .otf) for the high-res text and Online Games. A\n"
		"name alone is a file in data/fonts beside the maps folder. Empty: the\n"
		"built-in fonts." },
	{ "display.high_res_font_large", _config_string, "\"\"", "HALO_HIGH_RES_FONT_LARGE", _environment_value,
		_platform_all,
		"A font file for the large text only, as display.high_res_font. Empty:\n"
		"display.high_res_font's." },
	{ "display.version_watermark", _config_boolean, "false", "HALO_VERSION_WATERMARK", _environment_value,
		_platform_all,
		"Show this build's version (as the main menu does) in the bottom right\n"
		"corner while playing too: handy for screenshots and bug reports." },
	{ "display.shadow_resolution", _config_integer, "128", "HALO_SHADOW_RESOLUTION", _environment_value,
		_platform_all,
		"The most the objects' shadows are drawn at, in pixels each way: 128 as\n"
		"on the Xbox, or 256, 512 or 1024 for smoother edges, as soft. Each\n"
		"stock shadow is sized for the object. Modern maps also accept 2048 and 4096." },
	{ "display.menus", _config_string, "\"pc\"", "HALO_MENUS", _environment_value, _platform_all,
		"The menus: \"pc\" (the default) for the PC version's main menu\n"
		"(port/assets/menus, and a menus folder here for your own), where the\n"
		"Arena Evolved settings are; \"xbox\" for the Xbox's (with Online Games)." },
	{ "display.server_filter", _config_string, "\"all\"", "HALO_SERVER_FILTER", _environment_value, /* AE hook */
		_platform_all,
		"The gametype chip the SERVER BROWSER and JOIN LAN GAMES leave off on: \"all\",\n"
		"\"slayer\", \"ctf\", \"king\" or \"oddball\". Each player's own." },
	{ "display.server_empty", _config_boolean, "true", "HALO_SERVER_EMPTY", _environment_value, /* AE hook */
		_platform_all,
		"The game lists show games with no one in them (the EMPTY chip). Each player's own." },
	{ "display.server_full", _config_boolean, "true", "HALO_SERVER_FULL", _environment_value, /* AE hook */
		_platform_all,
		"The game lists show games that are full (the FULL chip). Each player's own." },
	{ "display.server_ae_games", _config_boolean, "true", "HALO_SERVER_AE_GAMES", _environment_value, /* AE hook */
		_platform_all,
		"The game lists show only Arena Evolved's games (the AE GAMES chip); false lists\n"
		"other builds' games too. Each player's own." },
	{ "display.server_saved_folded", _config_boolean, "false", "HALO_SERVER_SAVED_FOLDED", _environment_value, /* AE hook */
		_platform_all,
		"The SERVER BROWSER's SAVED folder is folded (its games hidden). Each player's own." },
	{ "display.server_recent_folded", _config_boolean, "false", "HALO_SERVER_RECENT_FOLDED", _environment_value, /* AE hook */
		_platform_all,
		"The SERVER BROWSER's RECENT folder is folded (its games hidden). Each player's own." },
	{ "display.server_all_folded", _config_boolean, "false", "HALO_SERVER_ALL_FOLDED", _environment_value, /* AE hook */
		_platform_all,
		"The SERVER BROWSER's ALL GAMES folder is folded (its games hidden). Each player's own." },
	{ "display.arena_menus", _config_boolean, "true", "HALO_ARENA_MENUS", _environment_value, /* AE hook */
		_platform_all,
		"Arena Evolved's own menus (the default since 0.3.7): true shows them in\n"
		"place of the game's; false keeps the menus display.menus picks (the\n"
		"older PC or Xbox menus). Read at start-up." },
	{ "display.arena_menus_scale", _config_integer, "100", "HALO_ARENA_MENUS_SCALE", _environment_value, /* AE hook */
		_platform_all,
		"Arena Evolved's menus: their size, 90, 100, 115 or 130 (percent)." },
	{ "menus.maps_tab", _config_integer, "0", NULL, _environment_value, /* AE hook */
		_platform_all,
		"MAPS & MODS: the page it opens on, the one used last (0 INSTALLED, 1 REQUIRED FILES, 2 BROWSE CE MAPS,\n"
		"3 WORKSHOP, 4 MODS). The menu writes it." },
	{ "menus.main_row", _config_integer, "-1", "HALO_MENUS_MAIN_ROW", _environment_value, /* AE hook */
		_platform_all,
		"Arena Evolved's main menu: the row it opens on, the one used last (0\n"
		"CAMPAIGN, 1 AE TOURNAMENT, 2 MULTIPLAYER, 3 MAPS & MODS .. 10 FRIENDS); -1 (the first\n"
		"launch) opens on MULTIPLAYER. The menu writes it. (0.9.3 moved the rows:\n"
		"it replaces menus.last_main_row, whose old numbers meant other rows.)" },
	{ "forge.last_map", _config_string, "\"\"", NULL, _environment_value, /* AE hook */
		_platform_all,
		"The FORGE hub's CONTINUE: the level Forge was started on last (a level's path or a Custom Edition map's\n"
		"name). The menu writes it." },
	{ "forge.seconds", _config_integer, "0", NULL, _environment_value, /* AE hook */
		_platform_all,
		"The CAREER screen's FORGE TIME: the seconds spent flying as the Monitor in Forge. The game writes it." },
	{ "forge.maps_made", _config_integer, "0", NULL, _environment_value, /* AE hook */
		_platform_all,
		"The CAREER screen's FORGE MAPS MADE: the maps saved under a new name in Forge. The game writes it." },
	{ "forge.host_only_edit", _config_boolean, "false", "HALO_FORGE_HOST_ONLY_EDIT", _environment_value, /* AE hook */
		_platform_all,
		"A hosted Forge game: only the host edits (a joined machine places, moves and deletes nothing). Off: any joined\n"
		"machine may edit, within its budgets, as Content Evolved's Forge lets them." },
	{ "forge.clients_edit_map", _config_boolean, "true", "HALO_FORGE_CLIENTS_EDIT_MAP", _environment_value, /* AE hook */
		_platform_all,
		"A hosted Forge game: a joined machine may move, scale and delete the map's own objects (the reference's rule). Off: it\n"
		"edits only what was placed in Forge." },
	{ "menus.last_playlist", _config_string, "\"casual\"", "HALO_MENUS_LAST_PLAYLIST", _environment_value, /* AE hook */
		_platform_all,
		"Arena Evolved's MATCHMAKING: the playlist it opens on, the one picked\n"
		"last (an id of matchmaking.txt: casual, btb, comp). The menu writes it." },
	{ "menus.matchmaking_tab", _config_string, "\"online\"", "HALO_MENUS_MATCHMAKING_TAB", _environment_value, /* AE hook */
		_platform_all,
		"Arena Evolved's MATCHMAKING: no longer used (the offline games are AE\n"
		"TOURNAMENT, a main menu row of their own)." },
	{ "menus.last_social", _config_string, "\"team-slayer\"", "HALO_MENUS_LAST_SOCIAL", _environment_value, /* AE hook */
		_platform_all,
		"Arena Evolved's AE TOURNAMENT: the playlist it opens on, the one\n"
		"used last (an id of social.txt). The menu writes it." },
	{ "social.skills", _config_string, "\"\"", "HALO_SOCIAL_SKILLS", _environment_value, /* AE hook */
		_platform_all,
		"Arena Evolved's AE TOURNAMENT playlists: the bots' skill of each playlist that is not\n"
		"AUTO, as id=skill pairs separated by commas (team-slayer=heroic,doubles=elite).\n"
		"A playlist not named is AUTO: the bots are matched to how you play. The menu\n"
		"writes it." },
	{ "social.enabled", _config_boolean, "true", "HALO_SOCIAL", _environment_value, _platform_all,
		"With community.enabled: this install's account on the community server\n"
		"(made the first time, with no sign-up: community.key is its key), the\n"
		"records of its matches and levels (social.record_matches), and the\n"
		"fork's chat (social.chat). false: none of them is sent or asked." },
	{ "social.chat", _config_boolean, "true", "HALO_SOCIAL_CHAT", _environment_value, _platform_all,
		"The fork's chat box, in the game and the menus: the network games' text\n"
		"chat in it (its lines marked U), and the fork's own through the\n"
		"community server (marked F): the match's, the team's, private ones and\n"
		"global ones. T, Y, D-pad Up in a network game, or L + R + D-pad Up open\n"
		"it. false: the network games' text chat as it was." },
	{ "social.global_chat", _config_boolean, "true", "HALO_SOCIAL_GLOBAL_CHAT", _environment_value,
		_platform_all,
		"social.chat: the fork's global chat (every player of the fork's online)\n"
		"is heard; false hears the match's, the team's and private lines alone." },
	{ "social.global_everywhere", _config_boolean, "true", "HALO_SOCIAL_GLOBAL_EVERYWHERE", _environment_value,
		_platform_all,
		"social.global_chat: global lines show with the others, in a match too;\n"
		"false: only in the box's GLOBAL channel, which shows them alone." },
	{ "social.record_matches", _config_boolean, "false", "HALO_SOCIAL_RECORD_MATCHES", _environment_value, /* AE hook */
		_platform_all,
		"social.enabled: each multiplayer match played (kills, deaths, assists,\n"
		"medals with game.multiplayer_medals, won or lost) and each campaign\n"
		"level won is added to the account's records." },
	{ "social.private_chat", _config_boolean, "true", "HALO_SOCIAL_PRIVATE_CHAT", _environment_value,
		_platform_all,
		"social.chat: private lines reach you (and the box's PRIVATE channel is\n"
		"there); false: no one's private line reaches you, nor do you send any." },
	{ "social.private_anyone", _config_boolean, "true", "HALO_SOCIAL_PRIVATE_ANYONE", _environment_value,
		_platform_all,
		"social.private_chat: private lines with anyone; false: only your friends'\n"
		"reach you, and you write to your friends alone." },
	{ "social.show_reported", _config_boolean, "false", "HALO_SOCIAL_SHOW_REPORTED", _environment_value,
		_platform_all,
		"social.chat: the lines of players many others reported are shown\n"
		"(marked REPORTED); false hides them. Muted and blocked players' never show." },
	{ "social.friends", _config_boolean, "true", "HALO_SOCIAL_FRIENDS", _environment_value, _platform_all,
		"social.enabled: the friend list (main menu's Y: SOCIAL). false: your\n"
		"friends see you offline and no one can ask to be your friend." },
	{ "social.friend_requests", _config_boolean, "true", "HALO_SOCIAL_FRIEND_REQUESTS", _environment_value,
		_platform_all,
		"social.friends: other players can ask to be your friend (from the chat\n"
		"or your page); false: only those you give your code to can." },
	{ "social.show_activity", _config_boolean, "true", "HALO_SOCIAL_SHOW_ACTIVITY", _environment_value,
		_platform_all,
		"social.friends: your friends see what you are playing, your latest\n"
		"matches and levels; false: only that you are online." },
	{ "social.instant_join", _config_boolean, "true", "HALO_SOCIAL_INSTANT_JOIN", _environment_value,
		_platform_all,
		"social.friends: your friends can join the internet game you host from\n"
		"their friend list (its invite is theirs); false: only by your invite." },
	{ "display.arena_menus_fold_on_start", _config_boolean, "true", "HALO_ARENA_MENUS_FOLD_ON_START", _environment_value, /* AE hook */
		_platform_all,
		"Arena Evolved's menus: true starts every section of CHANGE MAP and\n"
		"CHANGE GAMETYPE (RECENT too) folded each time the game starts; what you\n"
		"open stays open until you quit. false keeps them as you left them." },
	{ "display.arena_menus_reduce_motion", _config_boolean, "false", "HALO_ARENA_MENUS_REDUCE_MOTION", _environment_value, /* AE hook */
		_platform_all,
		"Arena Evolved's menus: true draws every change at once (no sliding\n"
		"or fading; the text caret stays on)." },
	{ "display.enemy_name_color", _config_string, "\"red\"", "HALO_ENEMY_NAME_COLOR", _environment_value,
		_platform_all,
		"Enemies' names (anyone's in a free for all), the one under your\n"
		"reticle and those over heads (display.player_names): \"red\" in red,\n"
		"as the Master Chief Collection's ENEMY PLAYER NAME COLOR; \"classic\"\n"
		"in the HUD's blue, as the game drew its name under the reticle. Only\n"
		"this machine's look." },
	{ "display.dead_ally_markers", _config_boolean, "true", "HALO_DEAD_ALLY_MARKERS", _environment_value, _platform_all, /* AE hook */
		"DEAD ALLY MARKERS: in a team game, a cross over a fallen\n"
		"teammate's body, seen through walls, until they respawn. It takes their\n"
		"name's colour, WAYPOINTS' rows and HUD STYLE's look. Only what this\n"
		"machine draws changes." },
	{ "display.mark_prompt", _config_boolean, "true", "HALO_MARK_PROMPT", _environment_value, _platform_all, /* AE hook */
		"MARK PROMPT: the button and a word over what a mark would act on\n"
		"(ENEMY, SNIPER, GO HERE, OK). Off while the profile's IN-GAME HELP\n"
		"is off. Only what this machine draws changes." },
	{ "display.mark_prompt_look", _config_string, "\"full\"", "HALO_MARK_PROMPT_LOOK", _environment_value, _platform_all, /* AE hook */
		"MARK PROMPT LOOK: how strong the mark prompt's button and word are\n"
		"drawn, \"full\" (the default), \"soft\" or \"faint\". Only what this machine\n"
		"draws changes." },
	{ "display.mark_prompt_place", _config_string, "\"beside\"", "HALO_MARK_PROMPT_PLACE", _environment_value, _platform_all, /* AE hook */
		"MARK PROMPT PLACE: \"beside\" (the default) puts the mark prompt over\n"
		"or by what a mark would act on; \"below\" keeps it under your\n"
		"crosshair. Only what this machine draws changes." },
	{ "display.crosshair", _config_string, "\"own\"", "HALO_CROSSHAIR", _environment_value, _platform_all, /* AE hook */
		"CROSSHAIR (HUD > RETICLE): the player's main crosshair, \"own\" (each\n"
		"weapon's own reticle) or \"1\" to \"8\", one of the saved crosshairs. Only what\n"
		"this machine draws changes; a game's CUSTOM CROSSHAIRS rule can turn it off." },
	{ "display.crosshair_1", _config_string, "\"starter:1\"", "HALO_CROSSHAIR_1", _environment_value, _platform_all, /* AE hook */
		"A saved crosshair, \"NAME|AE1-code\": a name of up to 12 characters and the\n"
		"crosshair's share code. Empty is a free slot; \"starter:1\" to \"starter:3\" (slots\n"
		"1 to 3's defaults) are the starters PRECISE, SNAP and OCTA. Slots 1 to 8\n"
		"(display.crosshair_1 to display.crosshair_8) are written by SETTINGS > HUD > RETICLE." },
	{ "display.crosshair_2", _config_string, "\"starter:2\"", "HALO_CROSSHAIR_2", _environment_value, _platform_all, /* AE hook */
		"A saved crosshair (see display.crosshair_1)." },
	{ "display.crosshair_3", _config_string, "\"starter:3\"", "HALO_CROSSHAIR_3", _environment_value, _platform_all, /* AE hook */
		"A saved crosshair (see display.crosshair_1)." },
	{ "display.crosshair_4", _config_string, "\"\"", "HALO_CROSSHAIR_4", _environment_value, _platform_all, /* AE hook */
		"A saved crosshair (see display.crosshair_1)." },
	{ "display.crosshair_5", _config_string, "\"\"", "HALO_CROSSHAIR_5", _environment_value, _platform_all, /* AE hook */
		"A saved crosshair (see display.crosshair_1)." },
	{ "display.crosshair_6", _config_string, "\"\"", "HALO_CROSSHAIR_6", _environment_value, _platform_all, /* AE hook */
		"A saved crosshair (see display.crosshair_1)." },
	{ "display.crosshair_7", _config_string, "\"\"", "HALO_CROSSHAIR_7", _environment_value, _platform_all, /* AE hook */
		"A saved crosshair (see display.crosshair_1)." },
	{ "display.crosshair_8", _config_string, "\"\"", "HALO_CROSSHAIR_8", _environment_value, _platform_all, /* AE hook */
		"A saved crosshair (see display.crosshair_1)." },
	{ "display.crosshair_weapons", _config_string, "\"\"", "HALO_CROSSHAIR_WEAPONS", _environment_value, _platform_all, /* AE hook */
		"A crosshair for a weapon, \"weapon_key=own;weapon_key=3\": the weapon's own\n"
		"reticle or saved crosshair 1 to 8 for that weapon (vehicle guns too). A weapon\n"
		"not named uses the main crosshair. Written by SETTINGS > HUD > RETICLE > WEAPONS." },
	{ "display.reticle_size", _config_integer, "100", "HALO_RETICLE_SIZE", _environment_value, _platform_all, /* AE hook */
		"RETICLE SIZE: 50 to 200 percent of a weapon's own reticle (a weapon's own\n"
		"reticle only; a saved crosshair has its own size). Only what this machine\n"
		"draws changes." },
	{ "display.reticle_scaling", _config_string, "\"fov\"", "HALO_RETICLE_SCALING", _environment_value, _platform_all, /* AE hook */
		"RETICLE SCALING: \"fov\" (the default) keeps a weapon's own reticle on the same\n"
		"part of the world as the field of view changes; \"fixed\" keeps its size." },
	{ "display.reticle_color", _config_string, "\"original\"", "HALO_RETICLE_COLOR", _environment_value, _platform_all, /* AE hook */
		"RETICLE COLOR of a weapon's own reticle: \"original\" (the tag's), \"hud\",\n"
		"\"white\", \"ice\", \"cyan\", \"pink\" or \"yellow\". Red over an enemy and green over\n"
		"an ally win." },
	{ "display.reticle_enemy_color", _config_string, "\"red\"", "HALO_RETICLE_ENEMY_COLOR", _environment_value, _platform_all, /* AE hook */
		"ENEMY COLOR: the colour a crosshair and a weapon's own reticle take over an enemy in range: \"red\" (the\n"
		"default), \"orange\", \"yellow\", \"green\", \"cyan\", \"blue\", \"magenta\" or \"white\"." },
	{ "display.reticle_ally_color", _config_string, "\"green\"", "HALO_RETICLE_ALLY_COLOR", _environment_value, _platform_all, /* AE hook */
		"ALLY COLOR: the colour over an ally (ALLY RETICLE on): \"green\" (the default) or another word of ENEMY\n"
		"COLOR's." },
	{ "display.reticle_fov_base", _config_string, "\"70\"", "HALO_RETICLE_FOV_BASE", _environment_value, _platform_all, /* AE hook */
		"FOV BASE of RETICLE SCALING FOLLOWS FOV: \"70\" (the default) or \"78\", the field of view\n"
		"(degrees across a 4:3 view, as the game's own 70) at which a weapon's own reticle\n"
		"is its stock size. 70 keeps the reticle as the game draws it at its own view." },
	{ "display.reticle_motion", _config_string, "\"rifles\"", "HALO_RETICLE_MOTION", _environment_value, _platform_all, /* AE hook */
		"RETICLE MOTION of a weapon's own reticle: \"rifles\" (the default: the AE rifles'\n"
		"reticles grow a little a shot), \"all\" (every weapon's reticle grows with its\n"
		"real spread and a shot's kick, as a drawn crosshair moves) or \"off\"." },
	{ "display.crosshair_in_scope", _config_string, "\"same\"", "HALO_CROSSHAIR_IN_SCOPE", _environment_value, _platform_all, /* AE hook */
		"IN SCOPE: what you aim with while zoomed, with a crosshair of your own: \"same\"\n"
		"(the default: your crosshair stays, at the zoom's size) or \"scope\" (the weapon's\n"
		"own scope reticle takes over until the zoom ends)." },
	{ "display.medal_style", _config_string, "\"modern\"", "HALO_MEDAL_STYLE", _environment_value, /* AE hook */
		_platform_all,
		"MEDAL STYLE: how the medals you earn show. \"modern\" (the default,\n"
		"MODERN in the menu): a\n"
		"stack of rows by your reticle, each medal's name and its picture, your\n"
		"points above them and a Killed row for each of your kills. \"mcc\" (CLASSIC in the menu): the\n"
		"medals' pictures larger on the left of your view, each with its name\n"
		"under it. In split screen: \"modern\" in two views where it clears, else\n"
		"a line in your messages in the medal's colour. Only what this machine\n"
		"draws changes." },
	{ "display.kill_feed", _config_boolean, "true", "HALO_KILL_FEED", _environment_value, _platform_all, /* AE hook */
		"KILL FEED: everyone's kills listed in your view (who, with what, whom;\n"
		"a head shot and a perfect kill marked), in place of the game's own kill\n"
		"messages, and the game's pickup lines (ammo, grenades, weapons, power-\n"
		"ups) are not shown. In split screen a line in each player's messages.\n"
		"Off: the game's kill messages and pickup lines. Only what this machine\n"
		"draws changes. In a network game the host can turn it off for everyone\n"
		"(network.kill_feed)." },
	{ "display.kill_feed_lines", _config_boolean, "false", "HALO_KILL_FEED_LINES", _environment_value, _platform_all, /* AE hook */
		"Multiplayer: the game's messages say who killed whom for every death, as\n"
		"Halo PC does, whatever the HUD. Off: your own kills and deaths. The\n"
		"AE HUD's own feed is display.kill_feed. In a network game the host can\n"
		"turn both off for everyone (network.kill_feed)." },
	{ "display.call_lines", _config_string, "\"all\"", "HALO_CALL_LINES", _environment_value, _platform_all, /* AE hook */
		"CALL LINES: your team's marks and wheel calls as lines in your view\n"
		"(\"Jenkins: Rockets here\"): \"all\", \"people\" (none of the bots'; in a\n"
		"game someone else hosts the bots cannot be told apart, and theirs\n"
		"show) or \"off\". The marks themselves show either way. Only what this\n"
		"machine draws changes." },
	{ "display.medals", _config_boolean, "true", "HALO_MEDALS", _environment_value, _platform_all, /* AE hook */
		"MEDALS: a medal you earn shows at the left of your view as its picture\n"
		"from your MCC install (its name when there is none); in split screen\n"
		"as a line in your messages. Off shows nothing. Only what this machine\n"
		"draws changes." },
	{ "display.wheel_calls_sent", _config_integer, "0", "HALO_WHEEL_CALLS_SENT", _environment_value, _platform_all, /* AE hook */
		"Calls this player has sent from the callout wheel, to 5: the wheel's\n"
		"hints under it go after that. The game writes it; there is no row." },
	{ "display.shadow_map_reuse", _config_boolean, "false", "HALO_SHADOW_MAP_REUSE", _environment_value,
		_platform_all,
		"True: a small shadow's map is drawn every other frame, the frame\n"
		"between projecting the one kept where its object is now. Less GPU time\n"
		"with many shadows in view. False: each shadow's map each frame." },
	{ "display.menu_language", _config_string, "\"maps\"", "HALO_MENU_LANGUAGE", _environment_value, _platform_all,
		"The PC menus' language. \"maps\" uses loc.map from custom_maps, Custom\n"
		"Edition or MCC (English without one). \"english\" uses English. The\n"
		"port's own lines are English." },
	{ "display.player_names", _config_string, "\"all\"", "HALO_PLAYER_NAMES", _environment_value, _platform_all,
		"In multiplayer, whose names are drawn above their heads: \"all\",\n"
		"\"allies\", \"enemies\" or \"none\"." },
	{ "display.player_name_scale", _config_real, "1.0", "HALO_PLAYER_NAME_SCALE", _environment_value, _platform_all,
		"The size of player names, 0.25 to 4." },
	{ "display.follow_camera", _config_string, "\"long_waits\"", "HALO_FOLLOW_CAMERA", _environment_value, /* AE hook */
		_platform_all,
		"After a death, follow a living player's view: \"long_waits\" (only\n"
		"during a long respawn wait), \"always\" or \"off\". The camera stays on\n"
		"your body until you respawn, or press A, LB or RB from 3 s in (with\n"
		"\"long_waits\" only on a long wait); with no respawn coming (out of\n"
		"lives, the next round's) it moves on after 5 s. LB and RB, or Q and E,\n"
		"switch players." },
	{ "display.follow_camera_after", _config_real, "5.0", "HALO_FOLLOW_CAMERA_AFTER", _environment_value,
		_platform_all,
		"For \"long_waits\": the seconds of respawn wait left that start the\n"
		"follow camera." },
	{ "display.powerup_timers", _config_boolean, "true", "HALO_POWERUP_TIMERS", _environment_value, _platform_all,
		"Show the seconds left on your active camouflage, overshield and full\n"
		"spectrum vision." },
	{ "display.loading_screen_min_seconds", _config_real, "0.0", "HALO_LOADING_SCREEN_MIN_SECONDS",
		_environment_value, _platform_none,
		"ChupathingyCE 0.8.0's name of display.loading_screen_campaign_seconds,\n"
		"read into it once (config_carry_over)." },
	/* port: Halo PC's countdown of a time limit's end, which the Xbox game
	had not (it had no time limit): game_engine.c's
	game_engine_update_time_remaining. On by default: the project's choice */
	{ "display.time_remaining", _config_boolean, "true", "HALO_TIME_REMAINING", _environment_value, _platform_all,
		"In a multiplayer game with a time limit, count down its end in the HUD's\n"
		"messages, as Halo PC does: \"20:00 Remaining\", \"15:00\", \"10:00\", each\n"
		"minute from \"5:00\" to \"1:00\", \" :30\", then \" :05 Remaining\" to \" :01\n"
		"Remaining\", a line each second. Each player's own, in a network game\n"
		"too." },
	{ "display.scoreboard_team_layout", _config_string, "\"teams\"", "HALO_SCOREBOARD_TEAM_LAYOUT", _environment_value,
		_platform_all,
		"A team game's scoreboard: \"teams\" (a column for each team) or \"score\"\n"
		"(everyone in order of score)." },
	{ "display.scoreboard_stats", _config_boolean, "false", "HALO_SCOREBOARD_STATS", _environment_value,
		_platform_all, "Show kills and deaths on the full-screen multiplayer scoreboard (in co-op\n"
		"the enemies each player killed)." },
	{ "display.scoreboard_background", _config_boolean, "true", "HALO_SCOREBOARD_BACKGROUND", _environment_value,
		_platform_all,
		"Draw a panel behind the multiplayer scoreboard." },
	{ "display.scoreboard_platforms", _config_string, "\"auto\"", "HALO_SCOREBOARD_PLATFORMS", _environment_value,
		_platform_all,
		"Show each Chupathingy player's platform logo on the scoreboard: \"auto\"\n"
		"(Chupathingy menus only), \"on\" or \"off\"." },
	{ "display.show_quit_players", _config_boolean, "true", "HALO_SHOW_QUIT_PLAYERS", _environment_value,
		_platform_all,
		"Keep players who quit on the multiplayer scoreboard." },
	{ "display.scoreboard_background_color", _config_string, "\"16, 16, 16, 150\"", "HALO_SCOREBOARD_BACKGROUND_COLOR",
		_environment_value, _platform_all,
		"The scoreboard panel's colour: \"red, green, blue, alpha\", each 0 to 255\n"
		"(alpha 0 is see-through, 255 solid)." },
	{ "display.hud_style", _config_string, "\"ae\"", "HALO_HUD_STYLE", _environment_value, /* AE hook */
		_platform_all,
		"HUD STYLE: \"ae\" draws the score strip and Arena Evolved's look for its\n"
		"own HUD elements; \"classic\" draws the HUD exactly as before. A setting\n"
		"of this machine's display only: nothing goes over the network." },
	{ "display.custom_hud", _config_string, "\"off\"", "HALO_CUSTOM_HUD", _environment_value, /* AE hook */
		_platform_all,
		"With HUD STYLE AE, in multiplayer games: a map's own weapon, grenade and shield HUD in place of AE's: \"off\",\n"
		"\"custom\" (only HUDs that are not the stock game's) or \"always\"." },
	{ "display.campaign_hud", _config_string, "\"game\"", "HALO_CAMPAIGN_HUD", _environment_value, /* AE hook */
		_platform_all,
		"CAMPAIGN HUD, with HUD STYLE AE: \"game\" the game's own HUD in the campaign and co-op, \"ae\" Arena Evolved's\n"
		"HUD there, without the score panel and medal popups. Firefight always has the game's own HUD." },
	{ "display.hud_style_before_classic", _config_string, "\"\"", "HALO_HUD_STYLE_BEFORE_CLASSIC", _environment_value, /* AE hook */
		_platform_all,
		"The HUD STYLE a player had before the switch to the classic menus set it to \"classic\"; put back when\n"
		"Arena Evolved's menus come back, unless HUD STYLE was changed. Written by the menus." },
	{ "display.match_clock", _config_string, "\"both\"", "HALO_MATCH_CLOCK", _environment_value, _platform_all,
		"A clock in the bottom right corner of a multiplayer game's view: \"down\"\n"
		"the time left of the gametype's time limit (with none, the time played),\n"
		"\"up\" the time played, \"both\" the time left with the time played smaller\n"
		"above it (with no time limit, the time played alone), or \"off\". On Halo\n"
		"1: NHE's maps their own clock is never shown: this one is in its place,\n"
		"and off shows none." },
	{ "display.match_clock_labels", _config_boolean, "false", "HALO_MATCH_CLOCK_LABELS", _environment_value,
		_platform_all,
		"A small heading over each line of the match clock in the corner: TIME\n"
		"LEFT over the time left, ELAPSED over the time played (with BOTH, each\n"
		"line its own); the power column stays a cap above the top one." },
	{ "display.shotgun_power", _config_boolean, "true", "HALO_SHOTGUN_POWER", _environment_value, _platform_all,
		"SHOTGUN AS POWER: the shotgun is a power item, with its row in TIMERS'\n"
		"power column, TRAINING's waypoints and the callouts; false a weapon as\n"
		"any other, from the next game. Only this machine's timers: nothing is\n"
		"sent." },
	{ "display.power_list", _config_string, "\"clock\"", "HALO_POWER_LIST", _environment_value, _platform_all,
		"Where the gametype's TIMERS and TRAINING list the power items' next\n"
		"spawns with one player: \"clock\" a column over the match clock in the\n"
		"bottom right corner, the soonest at the foot, or \"top_left\" one line in\n"
		"the top left corner. \"off\" lists nothing; the waypoints stay\n"
		"(display.waypoint_style). Split screen's views have the column." },
	{ "display.campaign_timer", _config_boolean, "false", "HALO_CAMPAIGN_TIMER", _environment_value, _platform_all,
		"A clock in the bottom right corner of each view in the campaign, as the\n"
		"Master Chief Collection's: the time played on the level, in game time\n"
		"(stopped in the pause menu; the cutscenes count). A revert to a\n"
		"checkpoint keeps it; the level started again starts it at 0:00." },
	{ "display.hud_area", _config_string, "\"full\"", "HALO_HUD_AREA", _environment_value, _platform_all,
		"Where the HUD is drawn on a wider screen: \"full\" out to the screen's\n"
		"edges, \"16:9\" or \"4:3\" in a part of the screen of that shape at\n"
		"its middle (a split screen view's sides at the screen's edges move\n"
		"in). The view itself stays the full width." },
	{ "display.hud_safe_area", _config_integer, "0", "HALO_HUD_SAFE_AREA", _environment_value, /* AE hook */
		_platform_all,
		"HUD SAFE AREA: the HUD pulled in from the screen's edges, 0 to 10\n"
		"(percent of the screen's width and height) on each side, for TVs that\n"
		"cut the picture and very wide screens. 0 is as before. In split screen\n"
		"only the window's outer edges move. The view itself stays full." },
	{ "display.compact_hud", _config_boolean, "false", "HALO_COMPACT_HUD", _environment_value, _platform_all,
		"With one view, draw split screen's HUD: the game's own smaller meters,\n"
		"motion sensor and messages. The reticle stays as it is." },
	{ "display.scoreboard_fade", _config_string, "\"normal\"", "HALO_SCOREBOARD_FADE", _environment_value,
		_platform_all,
		"How fast the in-game scoreboard (hold BACK, or tab) fades in and out:\n"
		"\"instant\", \"fast\" (a quarter of a second), \"normal\" (half a\n"
		"second, as the original game) or \"slow\" (a second)." },
	{ "display.spawn_heat", _config_string, "\"mine\"", "HALO_SPAWN_HEAT", _environment_value, _platform_all,
		"The gametype's TRAINING's spawn markers coloured by how likely each\n"
		"spawn is to be picked next (CE's own rules, worked out on this machine;\n"
		"nothing is sent): \"mine\" where your player would spawn, \"enemy\"\n"
		"where the other team's would (in a team game; without teams as\n"
		"\"mine\"), \"off\" the plain green markers. Cold blue-grey is unlikely,\n"
		"hot orange-red the likeliest; dark red with a cross can't be picked\n"
		"now (an enemy within 6 m, a vehicle on it); a flash where a player\n"
		"really spawns." },
	{ "display.waypoint_style", _config_string, "\"both\"", "HALO_WAYPOINT_STYLE", _environment_value, /* AE hook */
		_platform_all,
		"What the gametype's item waypoints (TIMERS with waypoints, TRAINING) show\n"
		"by their arrows: \"text\", the item's name and the time to its spawn;\n"
		"\"icons\", the item's picture with the time in small text beside it;\n"
		"\"both\", the name and time, then the picture. A weapon's picture is\n"
		"the pickup prompt's, read from the map being played (a map or mod that\n"
		"has none shows that item's text); the overshield's and the active\n"
		"camouflage's are Arena Evolved's own. A setting of this machine's\n"
		"display only: nothing goes over the network." },
	{ "display.waypoint_size", _config_real, "70.0", "HALO_WAYPOINT_SIZE", _environment_value, /* AE hook */
		_platform_all,
		"The size of the gametype's item waypoints' labels (their name, distance,\n"
		"timer and picture), in percent of the full size: 50 to 100, in steps of 5.\n"
		"In split screen the size is smaller still, by the view's size; far items\n"
		"shrink gently (to three quarters of it at 60 metres). The power list,\n"
		"the clock and the overlay keep their sizes. A setting of this machine's\n"
		"display only: nothing goes over the network." },
	{ "display.short_messages", _config_boolean, "false", "HALO_SHORT_MESSAGES", _environment_value, _platform_all,
		"Shorter game messages, as Halo 1: NHE's: a killing spree reads\n"
		"\"Killing Spree!\" (with the count, if there is one). false keeps the\n"
		"game's own text." },
	{ "display.pause_change_teams", _config_boolean, "true", "HALO_PAUSE_CHANGE_TEAMS", _environment_value,
		_platform_all,
		"Show CHANGE TEAMS in the pause menu of a team game." },
	{ "display.server_messages", _config_boolean, "true", "HALO_SERVER_MESSAGES", _environment_value, _platform_all,
		"Show the banner for a Delta server's warnings and notices." },
	{ "display.server_message_text_color", _config_string, "\"\"", "HALO_SERVER_MESSAGE_TEXT_COLOR",
		_environment_value, _platform_all,
		"The banner's text colour, \"#RRGGBB\" or \"#RRGGBBAA\". Empty: the default." },
	{ "display.server_message_border_color", _config_string, "\"\"", "HALO_SERVER_MESSAGE_BORDER_COLOR",
		_environment_value, _platform_all,
		"The banner's outline colour, \"#RRGGBB\" or \"#RRGGBBAA\". Empty: the\n"
		"default." },
	{ "display.server_message_background_color", _config_string, "\"\"", "HALO_SERVER_MESSAGE_BACKGROUND_COLOR",
		_environment_value, _platform_all,
		"The banner's background colour, \"#RRGGBB\" or \"#RRGGBBAA\". Empty (or a\n"
		"value that does not parse): the default, dark blue." },
	{ "display.anisotropic_filtering", _config_integer, "0", "HALO_ANISOTROPIC_FILTERING", _environment_value, /* AE hook */
		_platform_all,
		"Sharpen textures seen at a grazing angle (floors, walls, terrain), which\n"
		"the Xbox did not: 2, 4, 8 or 16 times; 0 filters as the Xbox did. 4 keeps\n"
		"most of 16's sharpness at less cost on slower GPUs. (Arena Evolved:\n"
		"Settings' ANISOTROPIC FILTERING is display.anisotropic; this is OpenCE's\n"
		"own, also read: the higher of the two filters.)" },
	{ "display.dxt1_astc", _config_boolean, "true", "HALO_DXT1_ASTC", _environment_value, _platform_android,
		"On a GPU without DXT textures (Mali), give it the DXT1 textures as ASTC,\n"
		"which holds them nearly as they are in a quarter of the memory of the\n"
		"32-bit texels they are otherwise decoded to; false decodes them." },
	{ "display.latency_meter", _config_boolean, "false", "HALO_LATENCY_METER", _environment_value, _platform_all,
		"In a network game, your round trip to the host in milliseconds at the\n"
		"screen's top right, with bars (the host: its slowest player's), and\n"
		"\"Connection problem\" when the host has sent nothing for two seconds;\n"
		"the scoreboard's pings in the same colours, as this machine times them." },
	{ "display.shader_cache", _config_boolean, "true", "HALO_SHADER_CACHE", _environment_value, _platform_desktop,
		"Keep the GPU programs the game links under the save root (shader_cache),\n"
		"and load them from there next time instead of linking them again, which\n"
		"stalls a frame on some drivers; false links each every run." },
	{ "display.prepare_shaders", _config_boolean, "true", "HALO_PREPARE_SHADERS", _environment_value, _platform_desktop, /* AE hook */
		"Make a map's shaders while its loading screen is up, so that the game\n"
		"does not stop to make one in the middle of play. The loading screen\n"
		"waits up to 5 seconds for them; the rest are made as you play where\n"
		"the driver compiles in parallel. The stock maps' list comes with the\n"
		"game, and any other map's is kept from its first time. false makes\n"
		"each one when it is first drawn. OpenGL." },
	{ "display.shader_prepare", _config_boolean, "false", "HALO_SHADER_PREPARE", _environment_value, _platform_desktop,
		"Prepare observed shader pairs and bounded opaque/transparent material\n"
		"variants while loading. Uses recipe files in shader_cache and can\n"
		"extend loading. Effects outside this pass still prepare on first use." },
	{ "display.mcc_texture_prepare_mb", _config_integer, "0", "HALO_MCC_TEXTURE_PREPARE_MB", _environment_value, _platform_desktop,
		"MCC only: prepare large non-paletted textures during loading, within\n"
		"this estimated GPU memory budget in MiB (0 disables, maximum 512).\n"
		"Does not change texture quality or the Xbox/Custom Edition caches." },
	{ "display.texture_prepare_mb", _config_integer, "0", "HALO_TEXTURE_PREPARE_MB", _environment_value, _platform_desktop,
		"Xbox/Custom Edition: prepare non-paletted textures while loading.\n"
		"Budget in MiB (0 disables, maximum 128), conservatively accounting\n"
		"for both guest and GPU storage. MCC uses its own preparation budget." },
	{ "display.stats_log", _config_boolean, "false", "HALO_STATS_LOG", _environment_value, _platform_all,
		"A line a second in the log with the frame rate, the mode, the map, the\n"
		"renderer and the size of the 3D view, so a graphics bug's report or two\n"
		"builds compared say which of them was running and at what frame rate.\n"
		"Nothing is sent anywhere; off by default." },
	{ "display.sharp_reflections", _config_boolean, "true", "HALO_SHARP_REFLECTIONS", _environment_value, _platform_all, /* AE hook */
		"Mirrors' and active camouflage's picture at the 3D view's resolution.\n"
		"false: at half of it each way, as on the Xbox (softer, a little\n"
		"faster). SPLIT SCREEN's PERFORMANCE graphics play false." },
	{ "display.per_pixel_lighting", _config_boolean, DEFAULT_PER_PIXEL_LIGHTING, "HALO_PER_PIXEL_LIGHTING", _environment_value,
		_platform_all,
		"Light the models (characters, weapons, vehicles, scenery) for each\n"
		"pixel by the lights the game gives them, without the facets the light\n"
		"of each vertex shows across curved surfaces; false lights each vertex,\n"
		"as the Xbox does." },
	{ "display.structure_culling", _config_integer, "31", "HALO_STRUCTURE_CULLING", _environment_value,
		_platform_all,
		"Which tests skip the level's triangles the camera cannot see, as bits\n"
		"added together: 1 outside the view, 2 groups facing away, 4 triangles\n"
		"facing away, 8 smaller groups, 16 nearer rooms first; 0 walks them as\n"
		"the Xbox does. The console's structure_culling changes it until the\n"
		"game quits." },
	{ "display.model_detail", _config_string, DEFAULT_MODEL_DETAIL, "HALO_MODEL_DETAIL", _environment_value, _platform_all,
		"Which of their levels of detail models are drawn at: \"stock\" chooses by\n"
		"their size on the Xbox's 480 lines, at any resolution; \"native\" by their\n"
		"size on the display's, so that more detail is kept at a distance at high\n"
		"resolutions; \"highest\" draws the models \"native\" does, each at its most\n"
		"detailed level." },
	{ "display.draw_distance", _config_integer, "1024", "HALO_DRAW_DISTANCE", _environment_value, _platform_all,
		"How far the camera draws the level, objects and effects, in world units\n"
		"(one is ten feet), from 256 to 4096: 1024 as the Xbox; 2048 or 4096 to\n"
		"see across the largest Custom Edition maps. A map's fog that turns\n"
		"opaque nearer still ends the view there. The console's and a map's\n"
		"scripts' rasterizer_far_clip_distance change it until the next map." },
	{ "display.reversed_depth", _config_boolean, "true", "HALO_REVERSED_DEPTH", _environment_value, _platform_desktop,
		"Keep depth in 32-bit floats, reversed (1 near, 0 far), as precise far\n"
		"away as near: surfaces a few millimetres apart (the lights on Blood\n"
		"Gulch's base) stay apart at any distance in place of flickering\n"
		"through each other. false: 24 bits, as the Xbox's. Taken up when the\n"
		"game starts." },
#if !defined(HALO_ANDROID) && !defined(HALO_WEB)
	{ "display.color_depth", _config_integer, "8", "HALO_COLOR_DEPTH", _environment_value, _platform_desktop,
		"Colour depth at startup. 8 as on Xbox, or 10 for smoother skies, fog\n"
		"and glows. If the launch display only takes 8 bits, place the pointer\n"
		"on a 10-bit display before starting to use it instead. Otherwise the\n"
		"game falls back to 8 bits. Experimental: 10 can show black blocks for\n"
		"a moment on some graphics cards, so the menus only show it once set." },
	{ "display.dithering", _config_boolean, "false", "HALO_DITHERING", _environment_value, _platform_desktop,
		"Draw the picture in 16 bits a channel and hide the steps between the\n"
		"window's shades in a fine, still grain: smoother skies, fog and glows on\n"
		"any display. Twice the back buffer's memory at 8 bits." },
#endif
	{ "display.bloom", _config_string, "\"off\"", "HALO_BLOOM", _environment_value, _platform_all,
		"Glow around bright highlights in SDR and HDR: off, default, strong or stronger." },
	{ "display.surface_bloom", _config_boolean, "false", "HALO_SURFACE_BLOOM", _environment_value, _platform_all,
		"Glow from brightly lit sand at the selected Bloom strength. Requires Bloom." },
	{ "display.hdr", _config_boolean, "false", "HALO_HDR", _environment_value, _platform_all,
		"Draw the 3D view into a floating-point back buffer, which keeps what\n"
		"the game's additive effects (explosions, plasma, lights, the sun's\n"
		"glare) add past white, and tone map it before the HUD is drawn:\n"
		"display.hdr_tone_mapping brings it back to the display's range\n"
		"instead of clipping it. false draws into 8 bits a channel, as the\n"
		"Xbox does." },
	{ "display.hdr_exposure", _config_real, "1.0", "HALO_HDR_EXPOSURE", _environment_value, _platform_all,
		"With display.hdr, the 3D view's brightness in linear light before it\n"
		"is tone mapped, 0.25 to 4.0." },
	{ "display.hdr_tone_mapping", _config_string, "\"gt7\"", "HALO_HDR_TONE_MAPPING", _environment_value,
		_platform_all,
		"With display.hdr, the curve that fits the brightest light into what the\n"
		"display shows: \"gt7\" (Gran Turismo 7's: the brightest light turns to\n"
		"white, as film shows it), \"neutral\" (the picture as drawn, its\n"
		"brightest parts rolled off at their own colour), \"aces\" (filmic,\n"
		"more contrast) or \"reinhard\" (softer, and darker throughout)." },
	{ "display.hdr_output", _config_boolean, "false", "HALO_HDR_OUTPUT", _environment_value, _platform_desktop,
		"With display.hdr, ask for a floating-point window (scRGB), so that an\n"
		"HDR display shows what is past white brighter than the desktop's\n"
		"white rather than tone mapped down to it; the operating system's HDR\n"
		"must be on. Taken up when the game starts." },
	{ "display.hdr_paper_white", _config_integer, "0", "HALO_HDR_PAPER_WHITE", _environment_value, _platform_desktop,
		"With display.hdr_output on an HDR display, how bright white is, in\n"
		"nits (80 to 1000): the HUD, the menus, and the 3D view's white. 0:\n"
		"Windows' SDR content brightness." },
	{ "display.hdr_peak_brightness", _config_integer, "0", "HALO_HDR_PEAK_BRIGHTNESS", _environment_value,
		_platform_desktop,
		"With display.hdr_output on an HDR display, the brightest the display\n"
		"shows, in nits (250 to 10000), which the brightest light is fitted to.\n"
		"0: what Windows reports (set by its HDR Calibration app)." },
#if defined(HALO_SWITCH) || defined(HALO_PS5)
	{ "display.xbox_buttons", _config_boolean, "false", "HALO_XBOX_BUTTONS", _environment_value, _platform_all,
		"Draw the controller's buttons as the Xbox's (the green A, the red B...)\n"
		"in the menus, the game's prompts and the text, instead of this\n"
		"console's own. Changes at the next map (or the next start)." },
#endif

	{ "audio.enabled", _config_boolean, "true", "HALO_NO_AUDIO", _environment_set_is_false, _platform_all,
		"Play sound." },
	{ "audio.volume", _config_real, "1.0", "HALO_VOLUME", _environment_value, _platform_all,
		"The volume of everything, 0.0 to 1.0." },
	{ "audio.music_volume", _config_real, "1.0", "HALO_MUSIC_VOLUME", _environment_value, _platform_all,
		"The music's volume, 0.0 to 1.0." },
	{ "audio.effects_volume", _config_real, "1.0", "HALO_EFFECTS_VOLUME", _environment_value, _platform_all,
		"The volume of every other sound (effects and speech), 0.0 to 1.0 (of\n"
		"audio.volume)." },
	{ "audio.talking_timer", _config_boolean, "false", "HALO_TALKING_TIMER", _environment_value, _platform_all,
		"Call the game clock aloud in multiplayer: the seconds left in each\n"
		"minute, a countdown from 10, and each minute as it turns, up to 30\n"
		"minutes." },
	{ "audio.timer_volume", _config_real, "0.8", "HALO_TIMER_VOLUME", _environment_value, _platform_all,
		"The talking timer's voice, 0.0 to 1.0 (of audio.volume). 0.8 plays its\n"
		"clips at their recorded level; 1.0 is 25% louder." },
	{ "audio.dialogue_volume", _config_real, "1.0", "HALO_DIALOGUE_VOLUME", _environment_value, _platform_all, /* AE hook */
		"The volume of the game's characters' dialogue (Cortana, the marines, the Master Chief), 0.0 to 1.0, in place of\n"
		"audio.effects_volume for those sounds (still under audio.volume). Not the players' voice chat (audio.voice_volume)." },
	{ "audio.arena_menus_volume", _config_real, "1.0", "HALO_ARENA_MENUS_VOLUME", _environment_value, /* AE hook */
		_platform_all,
		"Arena Evolved's menus: their sounds' volume, 0.0 to 1.0." },
	{ "audio.mark_ping", _config_boolean, "true", "HALO_MARK_PING", _environment_value, /* AE hook */
		_platform_all,
		"The short tone a mark or a call makes when you place it, and when a\n"
		"teammate's is shown to you (its pitch tells the kind). False: marks and\n"
		"calls stay silent; the marker and its words are drawn as always." },
	{ "audio.menu_music", _config_string, "\"game_menus\"", "HALO_MENU_MUSIC", _environment_value, /* AE hook */
		_platform_all,
		"The menus' music: \"game_menus\" (each game's menu song and Halo CE's\n"
		"title theme, from this PC's MCC installation where it has them), \"one_song\"\n"
		"(audio.menu_music_song over and over), \"my_playlist\" (the songs of\n"
		"audio.menu_music_playlist), or \"off\". An older \"classic\", \"mcc_shuffle\" or\n"
		"\"mcc_order\" is written as one of these the first time the menus play." },
	{ "audio.menu_music_shuffle", _config_boolean, "true", "HALO_MENU_MUSIC_SHUFFLE", _environment_value, /* AE hook */
		_platform_all,
		"The menus' music in a new order each time (\"game_menus\", \"my_playlist\")." },
	{ "audio.menu_music_song", _config_string, "\"ce:title\"", "HALO_MENU_MUSIC_SONG", _environment_value, /* AE hook */
		_platform_all,
		"The song \"one_song\" plays: a game's folder in the MCC installation, a colon\n"
		"and the song's path, \"halo3:misc/halo3_trench/track1\"; \"ce:title\" is Halo\n"
		"CE's title theme." },
	{ "audio.menu_music_playlist", _config_string, "\"\"", "HALO_MENU_MUSIC_PLAYLIST", _environment_value, /* AE hook */
		_platform_all,
		"The songs \"my_playlist\" plays, in order: song ids (as audio.menu_music_song)\n"
		"joined with \";\"." },
	{ "audio.buffer_frames", _config_integer, DEFAULT_AUDIO_BUFFER_FRAMES, "HALO_AUDIO_BUFFER_FRAMES", _environment_value,
		_platform_all,
		"The audio device's buffer, in sample frames at 48 kHz (64 to 8192): larger\n"
		"rides out stalls that cut the sound out, smaller has less delay. 2048\n"
		"(43 ms) on macOS, 1024 on Android, 512 (11 ms) elsewhere." },
	{ "audio.channels", _config_string, "\"stereo\"", "HALO_AUDIO_CHANNELS", _environment_value, _platform_desktop,
		"\"stereo\", \"5.1\" (surround, as the Xbox's Dolby Digital), or \"auto\"\n"
		"for 5.1 when the sound device has six or more channels." },
	{ "audio.hrtf", _config_boolean, "true", "HALO_HRTF", _environment_value, _platform_all,
		"Use the measured Xbox spatial filters for 3D sounds on stereo and surround outputs." },
	{ "audio.reverb", _config_boolean, "true", "HALO_REVERB", _environment_value, _platform_all,
		"Reverberate the world's sounds as the place the player is in does (the\n"
		"maps' sound environments, as the Xbox's I3DL2 reverb did); false keeps\n"
		"them dry." },
	{ "audio.reverb_level", _config_integer, "35", "HALO_REVERB_LEVEL", _environment_value, /* AE hook */
		_platform_all,
		"How loud and long the reverberation is, in percent of the Xbox's (0 to 100).\n"
		"100 is the Xbox's own; below it the rooms ring quieter and shorter (their decay\n"
		"times 0.4 + 0.6 x the level). The default, 35, keeps the rooms' character with a\n"
		"short, quiet ring after loud sounds such as gunfire." },
	{ "audio.nhe_sound_filter", _config_boolean, "false", "HALO_NHE_SOUND_FILTER", _environment_value, /* AE hook */
		_platform_all,
		"Mute the sounds Halo 1: NHE 1.0 took out of its maps, on any map, for\n"
		"this machine: the plasma pistol's charging hum and the needler's firing\n"
		"(NHE SOUND FILTER on NHE OPTIONS)." },
	{ "audio.resampler", _config_string, "\"xbox\"", "HALO_AUDIO_RESAMPLER", _environment_value, _platform_all,
		"How sounds are converted to the output's rate: \"xbox\" models the Xbox;\n"
		"\"sinc\" uses a "
		"band-limited low pass; \"linear\" between neighbouring samples,\n"
		"brighter for the aliasing it lets through." },
	{ "audio.realtime", _config_boolean, "true", "HALO_AUDIO_REALTIME", _environment_value, _platform_android,
		"Play through AAudio's low latency path (on a phone that has it, straight to\n"
		"the hardware, past the system's mixer); false goes through the mixer,\n"
		"where screen recorders take the app's sound." },
	{ "audio.resampling", _config_string, "\"\"", "HALO_AUDIO_RESAMPLING", _environment_value, _platform_none, /* AE hook */
		"Earlier releases' name of audio.resampler (ChupathingyCE's), read into it once\n"
		"(config_carry_over)." },
	{ "audio.stereo_doppler", _config_boolean, "false", "HALO_STEREO_DOPPLER", _environment_value, _platform_all,
		"Shift the pitch of a stereo sound placed in the world (an engine, a\n"
		"rocket's flight) as it comes towards or goes away from the player, as\n"
		"3D sounds are; false plays them at their own pitch, as the Xbox did." },
	{ "audio.voice_chat", _config_string, "\"push_to_talk\"", "HALO_VOICE_CHAT", _environment_value, _platform_all,
		"Talking in network games' voice chat: \"push_to_talk\" (while\n"
		"controls.push_to_talk is held; the microphone opens the first time),\n"
		"\"open_mic\" (whenever the microphone hears speech), or \"off\". Others'\n"
		"voices play whatever this is (audio.voice_volume 0 silences them)." },
	{ "audio.voice_volume", _config_real, "1.0", "HALO_VOICE_VOLUME", _environment_value, _platform_all,
		"The volume of the other players' voices (0 to 2)." },
	{ "audio.output_device", _config_string, "\"default\"", "HALO_AUDIO_OUTPUT_DEVICE", _environment_value,
		_platform_desktop,
		"Where the game's sound and the voices play: a device's name as Settings >\n"
		"Audio lists it, or \"default\" for the system's (also if it is not found)." },
	{ "audio.input_device", _config_string, "\"default\"", "HALO_AUDIO_INPUT_DEVICE", _environment_value,
		_platform_desktop,
		"The microphone voice chat listens to: a device's name as Settings >\n"
		"Audio lists it, or \"default\" for the system's (also if it is not found)." },

	{ "capture.ffmpeg_path", _config_string, "\"\"", "HALO_FFMPEG", _environment_value, _platform_desktop,
		"The ffmpeg program F9's recordings are made with (the Windows download\n"
		"includes one; elsewhere use your own): its path, or a name looked for on the PATH. Empty:\n"
		"ffmpeg beside the game, else on the PATH." },
	{ "capture.record_fps", _config_integer, "60", "HALO_RECORD_FPS", _environment_value, _platform_desktop,
		"The recordings' frames a second, 60 or 30 (anything else is 60),\n"
		"whatever the game's frame rate: frames are repeated or left out to\n"
		"keep to real time." },
	{ "capture.record_quality", _config_string, "\"medium\"", "HALO_RECORD_QUALITY", _environment_value,
		_platform_desktop,
		"The recordings' quality and size: \"low\", \"medium\" or \"high\" (H.264\n"
		"at CRF 28, 23 or 18)." },
	{ "capture.record_indicator", _config_boolean, "true", "HALO_RECORD_INDICATOR", _environment_value,
		_platform_desktop,
		"A red dot at the top right while recording (never in the recording)." },
	{ "capture.record_directory", _config_string, "\"\"", "HALO_RECORD_DIR", _environment_value, _platform_desktop,
		"The folder recordings go to. Empty: recordings/ beside this file." },

	{ "input.touch_controls", _config_string, "\"auto\"", "HALO_TOUCH_CONTROLS", _environment_value, _platform_android | _platform_web,
#ifdef HALO_ANDROID
		"The on-screen touch controls in a game: \"auto\" hides them for\n"
		"controller input and brings them back on touch. \"on\" keeps the\n"
		"gameplay touch buttons visible with a controller. \"off\" turns off\n"
		"the overlay and its device gyro and vibration. Menus still take taps." },
#else
		"The on-screen touch controls in a game: \"auto\" shows them on a\n"
		"touchscreen while no controller is connected, \"on\" also with a\n"
		"controller, \"off\" never. A device without a touchscreen never shows\n"
		"them. The menus take taps in any case." },
#endif
	{ "input.touch_aim_assist", _config_boolean, "true", "HALO_TOUCH_AIM_ASSIST", _environment_value, _platform_android | _platform_web,
		"The touch controls' swipe aiming gets a controller's aim assist: the\n"
		"aim slows over a target and follows a moving one. false: none, as a\n"
		"mouse (the bullets' own autoaim stays)." },
	{ "input.mouse_sensitivity", _config_real, "1.0", "HALO_MOUSE_SENSITIVITY", _environment_value, _platform_desktop,
		"How fast the view turns with the mouse." },
	{ "input.playstation_kernel_driver", _config_boolean, "false", "HALO_PLAYSTATION_KERNEL_DRIVER",
		_environment_value, _platform_desktop,
		"Linux: a PlayStation controller (DualSense, DualShock 4) through the\n"
		"kernel's driver of it (hid-playstation, hid-sony), which needs no setup;\n"
		"false: through SDL's own, which needs Steam's udev rules to open it. Read\n"
		"at start-up." },
	{ "input.invert_mouse", _config_boolean, "false", "HALO_MOUSE_INVERT", _environment_set_is_true, _platform_desktop,
		"Moving the mouse forward looks down." },
	{ "network.block_mouse_aim_assist", _config_boolean, "false", "HALO_NET_BLOCK_MOUSE_AIM_ASSIST", _environment_value,
		_platform_all, "Host: disable optional mouse magnetism for mouse/keyboard players. Controllers and touch keep their own assist." },
	{ "network.third_person", _config_boolean, "false", "HALO_NET_THIRD_PERSON", _environment_value, _platform_all,
		"Host: in a multiplayer game, each player may see over their shoulder on\n"
		"foot (their own game.third_person); false keeps everyone in first person.\n"
		"A mode's own camera (Floodfection's CAMERA) decides in its games. Players\n"
		"of builds without it stay in first person. THIRD PERSON in Server Setup >\n"
		"Player Options writes its choice here." },
	{ "network.shield_effects", _config_string, "\"glow_overshield\"", "HALO_NET_SHIELD_EFFECTS", _environment_value, _platform_all,
		"Host: the shield effects every player of a network game sees, whatever\n"
		"their own: \"stock\", \"glow\", \"light_show\", \"overshield\",\n"
		"\"glow_overshield\" or \"light_show_overshield\" (display.shield_glow,\n"
		"its light_show intensity, display.overshield_effect); \"players\": not\n"
		"synced, each player sees their own settings'. An online co-op game is\n"
		"always each player's own. SHIELD EFFECTS in Server Setup > Player\n"
		"Options writes its choice here." },
	{ "network.allow_shield_look", _config_boolean, "false", "HALO_NET_ALLOW_SHIELD_LOOK", _environment_value, _platform_all,
		"Allow each player to use display.shield_look in multiplayer. Otherwise\n"
		"everyone sees Classic. Co-op always uses each player's own choice." },
	{ "network.kill_feed", _config_boolean, "true", "HALO_NET_KILL_FEED", _environment_value, _platform_all,
		"Host: let each player have the kill feed (display.kill_feed). false\n"
		"turns it off for everyone: they see only their own kills and deaths, as\n"
		"in the Xbox game." },
	{ "network.fire_origins", _config_boolean, "true", "HALO_NET_FIRE_ORIGINS", _environment_value, _platform_all,
		"Host: whether a reported hit the shooter's camera had no line of sight\n"
		"to may still count from where their machine says the shot left, when\n"
		"that is not the camera (a VR build's hand: past a corner the camera is\n"
		"behind), no further than a player leaning out and an arm, and in front\n"
		"of the eye. false: from the camera and vehicles' guns only." },
#if defined(HALO_SWITCH) || defined(HALO_PS5)
	/* (the link page: port/linux/src/link_page.c) */
	{ "network.link_page", _config_boolean, "true", "HALO_LINK_PAGE", _environment_value, _platform_all,
		"While Join Game > Direct Link is open, serve a page on the local network\n"
		"(its QR code and address are on that page) where a phone or a computer\n"
		"pastes an invite link for the console to join; nothing is served\n"
		"otherwise. false: none." },
#endif
	{ "network.head_check", _config_boolean, "true", "HALO_NET_HEAD_CHECK", _environment_value, _platform_all, /* AE hook */
		"Host: a client's reported shot that hit a head material counts as a\n"
		"headshot only when its point is near the target's head where the host\n"
		"had it; further off it is a body hit. false: the client's word." },
	{ "network.hit_cover", _config_boolean, "true", "HALO_NET_HIT_COVER", _environment_value, _platform_all, /* AE hook */
		"Host: a client's reported explosion or melee hit counts only when the\n"
		"level leaves a line to the target, as its reported shots already need:\n"
		"from the explosion (or to a point above the target), or from the\n"
		"striker's head or body. A refused hit is one line in debug.txt.\n"
		"false: explosions and melee blows are not checked for walls." },
	{ "input.keyboard_prompts", _config_boolean, "true", "HALO_KEYBOARD_PROMPTS", _environment_value, _platform_desktop,
		"Show keys in button prompts while using the keyboard and mouse." },
	{ "input.ab_swap", _config_string, "\"off\"", "HALO_AB_SWAP", _environment_value, /* AE hook */
		_platform_all,
		"A Nintendo pad's A and B (and X and Y): \"off\", each button does what its label says, in the\n"
		"menus and the game; \"in_game\", the game goes by an Xbox pad's places (the bottom button\n"
		"jumps) and the menus by labels; \"everywhere\", the menus by places too. Per player." },
	{ "input.button_prompts", _config_string, "\"auto\"", "HALO_BUTTON_PROMPTS", _environment_value, /* AE hook */
		_platform_all,
		"The pictures of a pad's buttons in AE's menus: \"auto\" (the pad's own family), \"xbox\",\n"
		"\"playstation\", \"nintendo\" or \"universal\" (a ring with the button's place marked).\n"
		"Per player." },
	{ "input.mouse_aim_assist", _config_boolean, "false", "HALO_MOUSE_AIM_ASSIST", _environment_value, _platform_desktop,
		"Aim assist for the mouse, as with a controller." },
	{ "input.mouse_vertical_sensitivity", _config_real, "0.0", "HALO_MOUSE_VERTICAL_SENSITIVITY", _environment_value,
		_platform_desktop,
		"How far the view turns up and down for the mouse's movement; 0 for the\n"
		"same as input.mouse_sensitivity." },
	{ "input.stick_vertical_sensitivity", _config_real, "0", "HALO_STICK_VERTICAL_SENSITIVITY", _environment_value,
		_platform_all,
		"How fast the controller's right stick turns the view up and down, 1 to\n"
		"15: 40 degrees a second and about 24.4 more a step (10 is 260, the top of\n"
		"the Xbox's Look Sensitivity left and right; 15 about 382). 0 for the\n"
		"game's own, half of Look Sensitivity's turn." },
	{ "input.left_stick_dead_zone", _config_integer, "-1", "HALO_LEFT_STICK_DEAD_ZONE", _environment_value, _platform_all,
		"How far the controller's left stick moves before it moves the player,\n"
		"in percent of its travel (0 to 50): lower for finer control, higher for\n"
		"a worn stick that drifts; -1 for the game's own (27%). Not the touch\n"
		"controls' sticks, which have their own." },
	{ "input.right_stick_dead_zone", _config_integer, "-1", "HALO_RIGHT_STICK_DEAD_ZONE", _environment_value, _platform_all,
		"How far the controller's right stick moves before it turns the view, in\n"
		"percent of its travel (0 to 50); -1 for the game's own (27%)." },
	{ "input.mouse_style", _config_string, "\"mcc\"", "HALO_MOUSE_STYLE", _environment_value, /* AE hook */
		_platform_desktop,
		"How the mouse's sensitivity numbers work: \"mcc\" (a new install's), where\n"
		"input.mouse_mcc_sensitivity matches Halo: The Master Chief\n"
		"Collection's number (the same for turning and looking up and down; 1.0\n"
		"is about 1% above CS:GO at sensitivity 1); \"classic\" is this port's own\n"
		"input.mouse_sensitivity and input.mouse_vertical_sensitivity (a file\n"
		"from before 0.7.8 keeps it). Only the MCC style reads\n"
		"input.mouse_zoom_scale and input.mouse_vehicle_scale." },
	{ "input.mouse_mcc_sensitivity", _config_real, "0.0", "HALO_MOUSE_MCC_SENSITIVITY", _environment_value, /* AE hook */
		_platform_desktop,
		"The MCC style's sensitivity, 0.1 to 10: the view turns this / 45 degrees\n"
		"for each count of the mouse. 0: not set yet; the first time the style is\n"
		"mcc it becomes input.mouse_sensitivity x 5.6723 (one decimal), which keeps\n"
		"the feel." },
	{ "input.mouse_zoom_scale", _config_real, "1.0", "HALO_MOUSE_ZOOM_SCALE", _environment_value, /* AE hook */
		_platform_desktop,
		"The MCC style's zoomed sensitivity scale, 0.1 to 2: multiplies the mouse\n"
		"while a weapon is zoomed, on top of the weapon's own magnification\n"
		"(the view already turns slower the more it zooms). Not read in the\n"
		"classic style." },
	{ "input.mouse_vehicle_scale", _config_real, "1.0", "HALO_MOUSE_VEHICLE_SCALE", _environment_value, /* AE hook */
		_platform_desktop,
		"The MCC style's vehicle sensitivity scale, 0.1 to 2: multiplies the mouse\n"
		"while seated in a vehicle (any seat: driver, gunner or passenger). Not\n"
		"read in the classic style." },
	{ "input.zoom_mode", _config_string, "\"both\"", "HALO_ZOOM_MODE", _environment_value, /* AE hook */
		_platform_all,
		"How the zoom action (a mouse button, a key or a controller button) works:\n"
		"\"toggle\", each press steps the zoom level in, to the next level and out, as\n"
		"Halo does; \"hold\", zoomed to the first level while it is held (no second\n"
		"level); \"both\", a tap steps the level as toggle does and a hold zooms\n"
		"while it is held, then returns to unzoomed." },
	{ "input.adaptive_triggers", _config_boolean, "true", "HALO_ADAPTIVE_TRIGGERS", _environment_value, /* AE hook */
		_platform_desktop,
		"A PS5 DualSense's adaptive triggers (ae_ds5.c): R2 a feel for each\n"
		"weapon and a kick at each shot, free while reloading, switching or\n"
		"empty; L2 light while zoomed. Other pads are never touched. On Linux\n"
		"it needs write access to the pad's hidraw node (Steam's udev rules,\n"
		"or the download's 70-ae-dualsense.rules)." },
	{ "input.trigger_strength", _config_string, "\"normal\"", "HALO_TRIGGER_STRENGTH", _environment_value, /* AE hook */
		_platform_desktop,
		"How strong a DualSense's trigger effects are: \"light\" (a hair\n"
		"trigger: every hold or click a short light break at the top of the\n"
		"pull, the rest at three quarters), \"normal\", \"strong\" (every effect x1.75\n"
		"and at least a step up, the motors x1.4)." },
	{ "input.lightbar", _config_string, "\"player_color\"", "HALO_LIGHTBAR", _environment_value, /* AE hook */
		_platform_desktop,
		"A PS5 DualSense's lightbar and player lights: \"player_color\", the\n"
		"lightbar in your color (your team's in a team game) with the powerups'\n"
		"glows (black armour: as \"shield\"); \"shield\", the lightbar your\n"
		"shield as the HUD's meter shows it;\n"
		"either way the player lights your split-screen number. \"off\": left alone." },
	{ "input.left_stick_deadzone", _config_integer, "0", "HALO_LEFT_STICK_DEADZONE", _environment_value, /* AE hook */
		_platform_all,
		"Every controller's left stick's dead zone, a percent of its throw on\n"
		"each axis: how far it moves before the player does. 0: the game's own\n"
		"(9000 of 32767, about 27%)." },
	{ "input.right_stick_deadzone", _config_integer, "0", "HALO_RIGHT_STICK_DEADZONE", _environment_value, /* AE hook */
		_platform_all,
		"Every controller's right stick's dead zone, a percent of its throw on\n"
		"each axis: how far it moves before the view turns. 0: the game's own\n"
		"(9000 of 32767, about 27%)." },
	{ "input.aim_control", _config_string, "\"modern\"", "HALO_AIM_CONTROL", _environment_value, /* AE hook */
		_platform_all,
		"How a controller's right stick turns the view: \"classic\" (the game's own look), or\n"
		"\"modern\" (the modern gamepad look: a smoother stick curve, a turn that speeds up\n"
		"while the stick is held all the way, and dead zones of 12% on each axis and then on\n"
		"the stick; the DEADZONE settings above then count in these terms). Every controller;\n"
		"the mouse is not touched. Stick layouts DEFAULT and SOUTHPAW only." },
	{ "input.look_acceleration", _config_integer, "1", "HALO_LOOK_ACCELERATION", _environment_value, /* AE hook */
		_platform_all,
		"With input.aim_control \"modern\": how fast the turn speeds up while the stick is held\n"
		"all the way, 0 to 10 (0: off; 1: full speed after 1.6 seconds, 5: after 1.15,\n"
		"10: after 0.84)." },
	{ "input.look_sensitivity_vertical", _config_string, "\"same\"", "HALO_LOOK_SENSITIVITY_VERTICAL", _environment_value, /* AE hook */
		_platform_all,
		"With input.aim_control \"modern\": the vertical look sensitivity, \"same\" to follow\n"
		"LOOK SENSITIVITY or \"1\" to \"10\" on its scale." },
	{ "input.look_radial_deadzone", _config_string, "\"same\"", "HALO_LOOK_RADIAL_DEADZONE", _environment_value, /* AE hook */
		_platform_all,
		"With input.aim_control \"modern\": the look stick's radial dead zone, \"same\" to\n"
		"follow RIGHT STICK DEADZONE or \"0\" to \"20\" percent of the stick's throw." },
	{ "input.zoom_reset", _config_string, "\"first\"", "HALO_ZOOM_RESET", _environment_value, /* AE hook */
		_platform_all,
		"Where a hold of the zoom action (the \"hold\" mode, and the hold of\n"
		"\"both\") starts: \"first\", at the weapon's first zoom level; \"last\", at\n"
		"the last level used on that weapon in hand, for each local player. While\n"
		"zoom is held, the mouse wheel steps the level up and down (it does not\n"
		"switch weapons) and the flashlight button steps to the next level, and\n"
		"back to the first after the last. In \"hold\", a tap and then a hold\n"
		"within the hold time starts at the second level." },
	{ "input.back_right", _config_string, "\"none\"", "HALO_BACK_RIGHT", _environment_value, /* AE hook */
		_platform_desktop,
		"What a controller's right back button does (a Switch 2 Pro\n"
		"Controller's GR, an Elite's or DualSense Edge's upper right paddle): the\n"
		"Xbox button it presses, so it follows your profile's controller layout:\n"
		"\"a\", \"b\", \"x\", \"y\", \"black\", \"white\", \"left_stick\",\n"
		"\"right_stick\", \"back\", \"start\", \"up\", \"down\", \"left\", \"right\";\n"
		"\"none\": nothing." },
	{ "input.back_left", _config_string, "\"none\"", "HALO_BACK_LEFT", _environment_value, /* AE hook */
		_platform_desktop,
		"What a controller's left back button does (GL, the upper left\n"
		"paddle): as input.back_right." },
	{ "input.back_right_2", _config_string, "\"none\"", "HALO_BACK_RIGHT_2", _environment_value, /* AE hook */
		_platform_desktop,
		"What a controller's second right back button does (a Steam Controller's\n"
		"lower right grip, an Elite's lower right paddle): as input.back_right." },
	{ "input.back_left_2", _config_string, "\"none\"", "HALO_BACK_LEFT_2", _environment_value, /* AE hook */
		_platform_desktop,
		"What a controller's second left back button does (a Steam Controller's\n"
		"lower left grip, an Elite's lower left paddle): as input.back_right." },
	{ "input.back_steam", _config_string, "\"none\"", "HALO_BACK_STEAM", _environment_value, /* AE hook */
		_platform_desktop,
		"What a Steam Controller's Steam button does (only that pad; on any other\n"
		"controller the guide button is left alone): as input.back_right." },
	{ "input.back_quick", _config_string, "\"none\"", "HALO_BACK_QUICK", _environment_value, /* AE hook */
		_platform_desktop,
		"What a Steam Controller's quick access (...) button does (only that pad):\n"
		"as input.back_right." },
	{ "input.back_trackpad", _config_string, "\"none\"", "HALO_BACK_TRACKPAD", _environment_value, /* AE hook */
		_platform_desktop,
		"What a Steam Controller's right trackpad click does (only that pad; the\n"
		"trackpad still aims): as input.back_right." },
	{ "input.zoom_hold_time", _config_real, "0.25", "HALO_ZOOM_HOLD_TIME", _environment_value, /* AE hook */
		_platform_all,
		"The most seconds a press of the zoom action lasts to be a tap in the\n"
		"\"both\" mode, 0.1 to 1: held longer, it is a hold." },
	{ "input.mouse_zoom_mode", _config_string, "\"same\"", "HALO_MOUSE_ZOOM_MODE", _environment_value, /* AE hook */
		_platform_all,
		"The zoom action's mode while you play with the keyboard and mouse:\n"
		"\"toggle\", \"hold\" or \"both\" (as input.zoom_mode), or \"same\", the\n"
		"controller's (input.zoom_mode). Each player has their own (SETTINGS:\n"
		"CONTROLS, in their profile's ae.toml)." },
	{ "input.wheel_zoom", _config_boolean, "true", "HALO_WHEEL_ZOOM", _environment_value, _platform_all, /* AE hook */
		"WHEEL ZOOM (on in a new install, off in a file from before 0.7.8): with the keyboard and mouse, the mouse wheel zooms by itself\n"
		"while the weapon in hand zooms: up a level in, down a level out. It then\n"
		"never switches weapons (the switch weapon key still does); with a weapon\n"
		"that does not zoom it switches weapons as before. Each player has their\n"
		"own (SETTINGS: CONTROLS, in their profile's ae.toml)." },
	{ "input.mouse_zoom_reset", _config_string, "\"same\"", "HALO_MOUSE_ZOOM_RESET", _environment_value, /* AE hook */
		_platform_all,
		"Where a hold of the mouse's zoom starts: \"first\" or \"last\" (as\n"
		"input.zoom_reset), or \"same\", the controller's." },
	{ "input.mouse_zoom_hold_time", _config_real, "0.0", "HALO_MOUSE_ZOOM_HOLD_TIME", _environment_value, /* AE hook */
		_platform_all,
		"The mouse's hold time in the \"both\" mode, 0.1 to 1 seconds; 0: the\n"
		"controller's (input.zoom_hold_time)." },
	/* gyro aiming (port/linux/src/xinput_sdl.c): the controller's gyroscope,
	each local player from their own */
	{ "input.gyro_aim", _config_string, "\"false\"", "HALO_GYRO_AIM", _environment_value, _platform_all, /* AE hook */
		"Aim with the controller's gyroscope, each local player from their own (a\n"
		"DualSense, a DualShock 4, a Pro Controller, a Joy-Con; on the Switch the\n"
		"console held in the hands): \"true\" always, \"zoom\" only while zoomed in\n"
		"(a scope), \"false\" never. SETTINGS > CONTROLS > GYRO. Changes at once." },
	{ "input.gyro_zoom_only", _config_boolean, "false", "HALO_GYRO_ZOOM_ONLY", _environment_value, PLATFORM_GYRO,
		"While input.gyro_aim is on, the gyroscope turns the view only while the\n"
		"player is zoomed in (a scope), for fine aiming. false: it aims all the\n"
		"time it is on. An older input.gyro_aim of \"zoom\", with this line not yet\n"
		"in the file, is read as this on." },
	{ "input.gyro_invert_horizontal", _config_boolean, "false", "HALO_GYRO_INVERT_HORIZONTAL",
		_environment_value, _platform_all, /* AE hook */
		"Invert the gyroscope's yaw. false: turning the controller right looks\n"
		"right. true: turning it right looks left. The stick's invert is its own." },
	{ "input.gyro_invert_vertical", _config_boolean, "false", "HALO_GYRO_INVERT_VERTICAL",
		_environment_value, _platform_all, /* AE hook */
		"Invert the gyroscope's pitch. false: tilting the controller up looks up.\n"
		"true: tilting it up looks down. The stick's invert is its own." },
	{ "input.gyro_sensitivity_horizontal", _config_real, "1.0", "HALO_GYRO_SENSITIVITY_HORIZONTAL",
		_environment_value, _platform_all, /* AE hook */
		"How far the view turns left and right for the gyroscope, when\n"
		"input.gyro_aim is on. 1 is the sensor's own turn. 0.25 to 10." },
	{ "input.gyro_sensitivity_vertical", _config_real, "1.0", "HALO_GYRO_SENSITIVITY_VERTICAL",
		_environment_value, _platform_all, /* AE hook */
		"How far the view turns up and down for the gyroscope, when\n"
		"input.gyro_aim is on. 1 is the sensor's own turn. 0.25 to 10." },
	/* the Steam Controller (2026) on PC (port/linux/src/ae_steam_pad.c) */
	{ "input.trackpad_aim", _config_boolean, "false", "HALO_TRACKPAD_AIM", _environment_value, _platform_desktop, /* AE hook */
		"Aim with the Steam Controller's right trackpad, added to the right stick's\n"
		"turn: a finger that slides turns the view, a finger that rests turns\n"
		"nothing, a flick glides on. On for the first Steam Controller plugged in\n"
		"unless chosen either way. SETTINGS > CONTROLS > GYRO. Changes at once." },
	{ "input.trackpad_sensitivity", _config_real, "1.0", "HALO_TRACKPAD_SENSITIVITY", _environment_value, /* AE hook */
		_platform_desktop,
		"How far the view turns for the right trackpad, when input.trackpad_aim is\n"
		"on. 1 is about 140 degrees for a finger across the pad. 0.25 to 10." },

	/* the keyboard and mouse's own controls (port/linux/src/xinput_sdl.c) */
	{ "chat.enabled", _config_boolean, "false", "HALO_CHAT", _environment_value, _platform_all, /* AE hook */
		"ChupathingyCE's text chat, with its players over Delta (on a host that\n"
		"speaks it; controls.chat_all says a line to everyone, controls.chat_team\n"
		"to your team). Arena Evolved's text chat is OpenCE's (controls.chat,\n"
		"controls.team_chat, display.text_chat), which every machine has; false\n"
		"(the default) shows and says no ChupathingyCE line; a server's own lines\n"
		"still show." },
	{ "chat.show", _config_string, "\"all\"", "HALO_CHAT_SHOW", _environment_value, _platform_all,
		"Whose chat lines show: \"all\", \"team\" or \"off\"." },
	{ "chat.filter", _config_string, "\"mask\"", "HALO_CHAT_FILTER", _environment_value, _platform_all,
		"Blocked words in chat: \"mask\" stars them out, \"hide\" hides the line,\n"
		"\"show\" shows it." },
	{ "chat.filter_file", _config_string, "\"chat_filter.txt\"", "HALO_CHAT_FILTER_FILE", _environment_value,
		_platform_all,
		"Your own blocked words, one per line, in the save folder. \"whole <word>\"\n"
		"blocks only the whole word. Lines starting with # are comments." },
	{ "chat.streamer_mode", _config_boolean, "false", "HALO_CHAT_STREAMER_MODE", _environment_value, _platform_all,
		"Show other players in chat by team name, and always star out blocked\n"
		"words." },
	{ "chat.quick_messages", _config_string,
		"\"Nice shot|Need backup|On my way|Thanks|Good game|Sorry\"", "HALO_CHAT_QUICK_MESSAGES",
		_environment_value, _platform_all,
		"Controller quick messages, separated by |. D-pad up picks one, D-pad\n"
		"down sends it. Empty: none." },
	{ "controls.move_forward", _config_string, "\"W\"", "HALO_KEY_MOVE_FORWARD", _environment_value, _platform_all,
		"Keyboard and mouse controls (Settings > Controls Setup): up to two\n"
		"each, separated by a comma. Keys by their US keyboard names (\"W\",\n"
		"\"Space\", \"Left Ctrl\", \"F1\"). Mouse: \"Mouse Left\", \"Mouse Right\",\n"
		"\"Mouse Middle\", \"Mouse 4\", \"Mouse 5\", \"Wheel\", \"Wheel Up\", \"Wheel Down\".\n"
		"Empty: none. Move forward:" },
	{ "controls.move_backward", _config_string, "\"S\"", "HALO_KEY_MOVE_BACKWARD", _environment_value, _platform_all,
		"Move backward." },
	{ "controls.strafe_left", _config_string, "\"A\"", "HALO_KEY_STRAFE_LEFT", _environment_value, _platform_all,
		"Move left." },
	{ "controls.strafe_right", _config_string, "\"D\"", "HALO_KEY_STRAFE_RIGHT", _environment_value, _platform_all,
		"Move right." },
	{ "controls.jump", _config_string, "\"Space\"", "HALO_KEY_JUMP", _environment_value, _platform_all,
		"Jumping (and skipping cutscenes)." },
	{ "controls.crouch", _config_string, CROUCH_KEYS, "HALO_KEY_CROUCH", _environment_value, _platform_all,
		"Crouching." },
	{ "controls.fire", _config_string, "\"Mouse Left\"", "HALO_KEY_FIRE", _environment_value, _platform_all,
		"Fire." },
	{ "controls.throw_grenade", _config_string, "\"G\"", "HALO_KEY_THROW_GRENADE", _environment_value,
		_platform_all,
		"Throw grenade." },
	{ "controls.melee", _config_string, "\"F, Mouse 4\"", "HALO_KEY_MELEE", _environment_value, _platform_all,
		"Melee attack." },
	{ "controls.reload", _config_string, "\"R\"", "HALO_KEY_RELOAD", _environment_value, _platform_all,
		"Reload." },
	{ "controls.zoom", _config_string, "\"Z, Mouse Right\"", "HALO_KEY_ZOOM", _environment_value, _platform_all,
		"Zoom." },
	{ "controls.switch_weapon", _config_string, "\"Wheel, 1\"", "HALO_KEY_SWITCH_WEAPON", _environment_value,
		_platform_all,
		"Switch weapon." },
	{ "controls.switch_grenade", _config_string, "\"X\"", "HALO_KEY_SWITCH_GRENADE", _environment_value, _platform_all,
		"Switch grenade." },
	{ "controls.action", _config_string, "\"E\"", "HALO_KEY_ACTION", _environment_value, _platform_all,
		"Action: pick up, swap weapons, enter and exit vehicles, press switches." },
	{ "controls.flashlight", _config_string, "\"Q\"", "HALO_KEY_FLASHLIGHT", _environment_value, _platform_all,
		"Flashlight." },
	{ "controls.mark", _config_string, "\"B\"", "HALO_KEY_MARK", _environment_value, _platform_all, /* AE hook */
		"Marks the spot, enemy or item you aim at, for your team." },
	{ "controls.grenade_next", _config_string, "\"N\"", "HALO_KEY_GRENADE_NEXT", _environment_value, _platform_all, /* AE hook */
		"The next grenade type you carry (SWITCH GRENADE's step)." },
	{ "controls.grenade_previous", _config_string, "\"\"", "HALO_KEY_GRENADE_PREVIOUS", _environment_value, _platform_all, /* AE hook */
		"The previous grenade type you carry; unbound by default." },
	{ "controls.scoreboard", _config_string, "\"Tab\"", "HALO_KEY_SCOREBOARD", _environment_value, _platform_all,
		"Show scores." },
	{ "controls.pause", _config_string, "\"Escape\"", "HALO_KEY_PAUSE", _environment_value, _platform_all,
		"The pause menu (the controller's Start)." },
	{ "controls.screenshot", _config_string, "\"F10\"", "HALO_KEY_SCREENSHOT", _environment_value, _platform_all,
		"Save a PNG screenshot in screenshots/ beside config.toml (press once per\n"
		"capture). F9, the recording's key, cannot be used here." },
	{ "controls.push_to_talk", _config_string, "\"V\"", "HALO_KEY_PUSH_TO_TALK", _environment_value, _platform_all,
		"Voice chat: talk while it is held (audio.voice_chat \"push_to_talk\")." },
	{ "controls.chat", _config_string, "\"T\"", "HALO_KEY_CHAT", _environment_value, _platform_all,
		"Network games' text chat: type a line to everyone (Enter sends it,\n"
		"Escape lets it go)." },
	{ "controls.team_chat", _config_string, "\"Y\"", "HALO_KEY_TEAM_CHAT", _environment_value, _platform_all,
		"Network games' text chat: type a line to your team." },
	/* (Arena Evolved: ChupathingyCE's Delta text chat (chat.c), off by default
	(chat.enabled): AE's is OpenCE's, controls.chat and controls.team_chat above;
	no keys of its own, so that T and Y open one chat) */
	{ "controls.chat_all", _config_string, "\"\"", "HALO_KEY_CHAT_ALL", _environment_value, _platform_all, /* AE hook */
		"ChupathingyCE's text chat (chat.enabled): saying a line to everyone\n"
		"(Enter sends, Escape cancels)." },
	{ "controls.chat_team", _config_string, "\"\"", "HALO_KEY_CHAT_TEAM", _environment_value, _platform_all, /* AE hook */
		"ChupathingyCE's text chat: saying a line to your team." },
	{ "controls.chat_log", _config_string, "\"\"", "HALO_KEY_CHAT_LOG", _environment_value, _platform_all, /* AE hook */
		"ChupathingyCE's text chat: its recent lines and its players, where M\n"
		"mutes one for you." },
	{ "controls.dev_camera", _config_string, "\"PageUp\"", "HALO_KEY_DEV_CAMERA", _environment_value, _platform_all, /* AE hook */
		"With system.dev_mode: the third-person camera over the shoulder, on or off\n"
		"(a controller: hold BACK, press the d-pad's down)." },
	{ "controls.dev_shoulder", _config_string, "\"F3\"", "HALO_KEY_DEV_SHOULDER", _environment_value, _platform_all, /* AE hook */
		"With system.dev_mode: the third-person camera's other shoulder (BACK and\n"
		"the d-pad's right)." },
	{ "controls.dev_free_camera", _config_string, "\"F6\"", "HALO_KEY_DEV_FREE_CAMERA", _environment_value, /* AE hook */
		_platform_all,
		"With system.dev_mode: the free camera, on or off (BACK and the d-pad's\n"
		"left). It moves and looks as you do; jump and crouch raise and lower it." },
	{ "controls.test_pass", _config_string, "\"F7\"", "HALO_KEY_TEST_PASS", _environment_value, _platform_all, /* AE hook */
		"TEST RUN: the verdict PASS for the test on the card (a controller: hold BACK, press A)." },
	{ "controls.test_fail", _config_string, "\"F8\"", "HALO_KEY_TEST_FAIL", _environment_value, _platform_all, /* AE hook */
		"TEST RUN: the verdict FAIL (BACK and B)." },
	{ "controls.test_note", _config_string, "\"F4\"", "HALO_KEY_TEST_NOTE", _environment_value, _platform_all, /* AE hook */
		"TEST RUN: a note on the test (BACK and X)." },
	{ "controls.test_skip", _config_string, "\"F5\"", "HALO_KEY_TEST_SKIP", _environment_value, _platform_all, /* AE hook */
		"TEST RUN: skip the test (BACK and Y)." },
	{ "controls.test_reload", _config_string, "\"Insert\"", "HALO_KEY_TEST_RELOAD", _environment_value, _platform_all, /* AE hook */
		"TEST RUN: reload the test's setup (BACK and the d-pad's up)." },
	{ "controls.test_back", _config_string, "\"Home\"", "HALO_KEY_TEST_BACK", _environment_value, _platform_all, /* AE hook */
		"TEST RUN: go back one test (BACK and LB)." },
	{ "controls.test_hide_card", _config_string, "\"End\"", "HALO_KEY_TEST_HIDE_CARD", _environment_value, _platform_all, /* AE hook */
		"TEST RUN: hide the card while it is held (BACK and RB)." },
	{ "controls.controller_layout", _config_string, "\"\"", "HALO_CONTROLLER_LAYOUT", _environment_value,
		_platform_all,
		"The Custom button layout, set on the Controls screen: \"action=button\"\n"
		"pairs separated by commas (\"jump=B,melee=RB\"). Empty: the default." },
	{ "controls.vote_yes", _config_string, "\"F1\"", "HALO_KEY_VOTE_YES", _environment_value, _platform_all,
		"Network games' votes (to kick a player, to end the game): vote yes in\n"
		"the vote running, whose box shows at the left." },
	{ "controls.vote_no", _config_string, "\"F2\"", "HALO_KEY_VOTE_NO", _environment_value, _platform_all,
		"Network games' votes: vote no in the vote running." },
	{ "controls.squad_smart", _config_string, "\"Keypad 5\"", "HALO_KEY_SQUAD_SMART", _environment_value, _platform_all, /* AE hook */
		"The callout wheel's slice as a key (a campaign squad's order): the smart call (what you aim at)." },
	{ "controls.squad_attack", _config_string, "\"Keypad 8\"", "HALO_KEY_SQUAD_ATTACK", _environment_value, _platform_all, /* AE hook */
		"The callout wheel's slice as a key (a campaign squad's order): attack here." },
	{ "controls.squad_enemy", _config_string, "\"Keypad 6\"", "HALO_KEY_SQUAD_ENEMY", _environment_value, _platform_all, /* AE hook */
		"The callout wheel's slice as a key (a campaign squad's order): enemy spotted." },
	{ "controls.squad_regroup", _config_string, "\"Keypad 3\"", "HALO_KEY_SQUAD_REGROUP", _environment_value, _platform_all, /* AE hook */
		"The callout wheel's slice as a key (a campaign squad's order): fall in (the squad comes to you)." },
	{ "controls.squad_defend", _config_string, "\"Keypad 2\"", "HALO_KEY_SQUAD_DEFEND", _environment_value, _platform_all, /* AE hook */
		"The callout wheel's slice as a key (a campaign squad's order): defend here." },
	{ "controls.squad_ride", _config_string, "\"Keypad 1\"", "HALO_KEY_SQUAD_RIDE", _environment_value, _platform_all, /* AE hook */
		"The callout wheel's slice as a key (a campaign squad's order): mount up (a vehicle)." },
	{ "controls.squad_going", _config_string, "\"Keypad 4\"", "HALO_KEY_SQUAD_GOING", _environment_value, _platform_all, /* AE hook */
		"The callout wheel's slice as a key (a campaign squad's order): move here." },
	{ "controls.squad_watch", _config_string, "\"Keypad 7\"", "HALO_KEY_SQUAD_WATCH", _environment_value, _platform_all, /* AE hook */
		"The callout wheel's slice as a key (a campaign squad's order): watch here." },
	{ "controls.teammate_names", _config_string, "\"F3\"", "HALO_KEY_TEAMMATE_NAMES", _environment_value, _platform_all,
		"Hide teammates' names above their heads, and show them again, as in\n"
		"Custom Edition. They show when the game starts; display.player_names\n"
		"says whose names show at all." },
	/* (port/android/host/host_packed_maps.c, told by port/linux/game/packed_maps.c) */
	{ "game.pack_maps", _config_string, "\"off\"", "HALO_PACK_MAPS", _environment_value, _platform_all,
		"Keep the maps packed with zstd on the storage, which loads them faster\n"
		"from a slow card and takes about half the room: \"loaded\" packs a map\n"
		"once it has been played, \"all\" every map of maps, custom_maps and\n"
		"mcc_maps (and those that arrive later), on a thread of the lowest\n"
		"priority. \"off\" packs no more (packed maps stay packed and load as\n"
		"before). docs/packed_maps.md." },
#ifdef HALO_SWITCH
	{ "controls.nintendo_menu_buttons", _config_boolean, "true", "HALO_NINTENDO_MENU_BUTTONS", _environment_value,
		_platform_all,
		"The menus' buttons as the Switch's own menus have them: the button\n"
		"marked A (on the right) chooses and the one marked B (at the bottom)\n"
		"goes back. false: as on an Xbox controller, the bottom button chooses\n"
		"and the right one goes back. A game's controls are the same either\n"
		"way. The buttons change at once; the menus' button pictures at the\n"
		"next map (or the next start)." },
#endif

	{ "game.console_log", _config_string, "\"none\"", "HALO_CONSOLE_LOG", _environment_value, _platform_all,
		"What the console shows on screen: \"important\", \"all\" or \"none\".\n"
		"debug.txt has every line." },

	{ "game.language", _config_string, "\"\"", "HALO_LANGUAGE", _environment_value, _platform_all,
		"The language the game asks the Xbox for: \"ja\", \"de\", \"fr\", \"es\" or \"it\";\n"
		"empty for English. The game data decides what is translated." },
	{ "display.text_chat", _config_boolean, "true", "HALO_TEXT_CHAT", _environment_value, _platform_all,
		"Show the text chat of network games: false hides its lines and keeps\n"
		"its keys (and a controller's D-pad Up) from opening it, as for purists\n"
		"and streamers." },
	{ "display.chat_style", _config_string, "\"colors\"", "HALO_CHAT_STYLE", _environment_value, _platform_all,
		"The text chat's colours: \"colors\" (names in their team's colour, the\n"
		"text a pale blue) or \"white\" (all white, as Custom Edition)." },
	{ "game.enhanced_animations", _config_boolean, "true", "HALO_ENHANCED_ANIMATIONS", _environment_value, _platform_all,
		"The player bipeds' grenade throws keep their legs moving (crouched,\n"
		"in the air and in a vehicle's seat too), riders' hands leave the grips\n"
		"to throw and reload, and a player turns with the aim while throwing\n"
		"and in the air (so shots after a turn in a jump go to the crosshair);\n"
		"false: the original animations, which freeze the legs and stand a\n"
		"rider up (the turning, which moves where shots go, stays on in a\n"
		"network game for every player)." },
	{ "game.ragdoll", _config_string, "\"none\"", "HALO_RAGDOLL", _environment_value, _platform_all,
		"The older ragdoll setting. When game.ragdoll_players or game.ragdoll_ai\n"
		"is not in this file, that one takes this (\"woody\", \"halo2\" or \"none\").\n"
		"A new file has \"none\", so both stay off. Once each has its own line,\n"
		"this is not read." },
	{ "game.ragdoll_players", _config_string, "\"none\"", "HALO_RAGDOLL_PLAYERS", _environment_value, _platform_all, /* AE hook */
		"TESTING (0.8.1: off by default). How a player's body falls, in a\n"
		"campaign or a multiplayer game:\n"
		"\"none\" (the original death animations); \"spaghetti_western\" (a ragdoll of light,\n"
		"freely swinging limbs, limp as it dies); \"exaggerated\" (a weightier\n"
		"ragdoll, limp as it dies: a heavy torso, limbs that keep out of it,\n"
		"joints that drag, thrown far by blasts); \"modern\" (a later game's\n"
		"ragdoll: limp from the tick it dies, no death animation, turned and\n"
		"popped up by the killing blow; a rigid torso, heavy\n"
		"legs, light arms, stiffer joints, more gravity, dry friction); or\n"
		"\"mixed\" (each death one of two ways, by a hash of the body: modern's\n"
		"full ragdoll from the first tick, always for a blast, melee, vehicle,\n"
		"fall or fire kill and for about half of the shots; or the original\n"
		"death animation until 30 to 60 percent of it has played, then limp with\n"
		"modern's physics; blasts push a little less). A cinematic\n"
		"keeps its own. On a client, and in a game of one\n"
		"machine, the ragdoll moves the body; the host of a network game leaves\n"
		"its bodies as the stock game moves them and only draws them as their\n"
		"ragdolls lie. Each machine draws its own." },
	{ "game.ragdoll_ai", _config_string, "\"none\"", "HALO_RAGDOLL_AI", _environment_value, _platform_all, /* AE hook */
		"TESTING (0.8.1: off by default). How an AI's body falls, the same\n"
		"choices as game.ragdoll_players.\n"
		"A cinematic keeps its own." },
	/* port: the view over the shoulder on foot (port/linux/game/third_person.c) */
	{ "game.third_person", _config_boolean, "false", "HALO_THIRD_PERSON", _environment_value, _platform_all,
		"Settings > Gameplay > Third Person. On foot, the view over your shoulder\n"
		"instead of first person, where the game leaves it to you: the campaign\n"
		"and co-op; in multiplayer, a game whose host allows it (network.third_person)\n"
		"or a mode that does (Floodfection's CAMERA set to PLAYERS' CHOICE). A mode\n"
		"may also force either view. A scope's zoom is first person. Shots still\n"
		"go from your eye." },
	{ "game.third_person_shoulder", _config_string, "\"right\"", "HALO_THIRD_PERSON_SHOULDER", _environment_value,
		_platform_all,
		"Over which shoulder the third-person view looks: \"right\", \"left\" or\n"
		"\"center\" (above the head)." },
	{ "game.third_person_distance", _config_string, "\"normal\"", "HALO_THIRD_PERSON_DISTANCE", _environment_value,
		_platform_all,
		"How far back the third-person view is: \"near\", \"normal\" or \"far\"." },
	{ "game.fall_damage", _config_boolean, "true", "HALO_FALL_DAMAGE", _environment_value, _platform_all,
		"In the campaign, players hurt by falls; false: landings never hurt, from\n"
		"any height (a pit and the map's kill volumes still kill). Multiplayer\n"
		"goes by the gametype's FALL DAMAGE (Arena Options) instead." },
	{ "game.keep_parties_together", _config_boolean, "true", "HALO_KEEP_PARTIES_TOGETHER", _environment_value, _platform_all, /* AE hook */
		"As a host of a team game, the players of one split screen go on the same\n"
		"team: joining, SWITCH TEAM, AUTO TEAM BALANCE and SHUFFLE TEAMS move them\n"
		"together (a bot is a team's player of its own). false: each player is\n"
		"placed alone, as in Halo CE. The gametype's KEEP PARTIES TOGETHER (TEAMS)\n"
		"can turn it off for one gametype; in-game CHANGE TEAMS stays per player." },
	{ "game.dynamic_blood", _config_boolean, "false", "HALO_DYNAMIC_BLOOD", _environment_value, _platform_all, /* AE hook */
		"Blood thrown onto the wall behind a body hit, running down walls in\n"
		"drops, and landing on trees and fences (port/linux/game/ae_blood.c).\n"
		"This machine's alone: nothing is sent. false: the game's own blood." },
	{ "game.weapon_packs", _config_boolean, "true", "HALO_WEAPON_PACKS", _environment_value, _platform_all, /* AE hook */
		"Weapon packs (the packs folder beside maps: the battle rifle) read when the\n"
		"game starts. false: none is read: a gametype that gives a pack's weapon\n"
		"plays its stock weapon here, and this machine cannot join a game that\n"
		"uses one. A change applies from the next start." },
	{ "game.firefight_enemy_fire_rate", _config_integer, "50", NULL, _environment_value, _platform_all,
		"How often Firefight's enemies fire, in percent of what their tags say\n"
		"(10 to 100): their rate and bursts that much, the pauses between bursts\n"
		"longer by as much. Firefight's enemies see the players across the map\n"
		"and charge them, so at 100 they fire far too often." },
	{ "game.firefight_enemy_firing_range", _config_integer, "20", NULL, _environment_value, _platform_all,
		"The farthest Firefight's enemies fire from, in world units (10 to 45):\n"
		"each keeps its own range under it, and no less than 10." },
	{ "game.firefight_enemy_aim_error", _config_integer, "150", NULL, _environment_value, _platform_all,
		"Firefight's enemies' aim, in percent of their tags' error (100 to 300):\n"
		"higher misses more." },
	{ "game.firefight_objectives_round", _config_boolean, "false", NULL, _environment_value, _platform_all,
		"Firefight's WAVE OBJECTIVES (Server Setup > OBJECTIVE SETTINGS): a challenge\n"
		"for a wave, rolled as each wave starts (game.firefight_objectives_round_chance), of\n"
		"those turned on below; done before the wave is cleared, it\n"
		"gives the team points (port/linux/game/firefight_objectives.c). The\n"
		"host's, the same on every map." },
	{ "game.firefight_objectives_round_chance", _config_integer, "50", NULL, _environment_value, _platform_all,
		"The chance, in percent (0 to 100), that a Firefight wave has a wave\n"
		"objective." },
	{ "game.firefight_objective_kills", _config_boolean, "true", NULL, _environment_value, _platform_all,
		"Wave objective KILLS: so many kills of a kind (headshots, melee,\n"
		"grenades, splatters, or a weapon class the players carry)." },
	{ "game.firefight_objective_no_deaths", _config_boolean, "true", NULL, _environment_value, _platform_all,
		"Wave objective NO DEATHS: the wave finished with no player dying." },
	{ "game.firefight_objective_shields", _config_boolean, "true", NULL, _environment_value, _platform_all,
		"Wave objective SHIELDS INTACT: the wave finished with no more than half\n"
		"the players' shields broken (falls, their own blasts and friendly fire\n"
		"count)." },
	{ "game.firefight_objective_kill_first", _config_boolean, "true", NULL, _environment_value, _platform_all,
		"Wave objective KILL THE MARKED ENEMY FIRST: one of the wave's,\n"
		"marked, killed before any other." },
	{ "game.firefight_objective_dont_use", _config_boolean, "true", NULL, _environment_value, _platform_all,
		"Wave objective DON'T USE: a weapon class (or a grenade) most players\n"
		"carry, never fired (or thrown) all wave." },
	{ "game.firefight_objective_vehicle_kills", _config_boolean, "true", NULL, _environment_value, _platform_all,
		"Wave objective VEHICLE KILLS: so many kills from a vehicle of a kind,\n"
		"one given the players if the map has none of it there." },
	{ "game.firefight_objective_travel", _config_boolean, "true", NULL, _environment_value, _platform_all,
		"Wave objective TRAVEL: a player reaches a marked point of the map, far\n"
		"from them, before the wave is cleared." },
	{ "game.firefight_objective_weapon_only", _config_boolean, "true", NULL, _environment_value, _platform_all,
		"Wave objective USE ONLY: a weapon dropped to every player in an\n"
		"ordnance pod; once it lands, firing any other fails it (grenades\n"
		"and melee are fine)." },
	{ "game.firefight_objectives_set", _config_boolean, "false", NULL, _environment_value, _platform_all,
		"Firefight's ROUND OBJECTIVES (Server Setup > GAME SETTINGS): a set piece on\n"
		"the map, rolled once a round (game.firefight_objectives_set_chance) and starting at\n"
		"its first or second wave, lasting until the round ends: those turned on\n"
		"below that the map has the points for. Won, the team's points, an\n"
		"ordnance pod for the better half of the players and more for the best." },
	{ "game.firefight_objectives_set_chance", _config_integer, "80", NULL, _environment_value, _platform_all,
		"The chance, in percent (0 to 100), that a Firefight round has a round\n"
		"objective." },
	{ "game.firefight_objective_target", _config_boolean, "true", NULL, _environment_value, _platform_all,
		"Round objective HIGH VALUE TARGET: an enemy camp round a map objective,\n"
		"its VIP at the middle; killed before the camp teleports out." },
	{ "game.firefight_objective_generator", _config_boolean, "true", NULL, _environment_value, _platform_all,
		"Round objective ENEMY GENERATOR: an enemy camp round a map objective, its\n"
		"generator at the middle, destroyed before time runs out." },
	{ "game.firefight_objective_purge", _config_boolean, "true", NULL, _environment_value, _platform_all,
		"Round objective CLEAR ENEMY BASE: an enemy camp round a map objective, every\n"
		"one of them killed before the round ends." },
	{ "game.firefight_objective_data_link", _config_boolean, "true", NULL, _environment_value, _platform_all,
		"Round objective DATA LINK: a King of the Hill hill turns on; held, with no\n"
		"enemy in it, for a quarter of the round's time, before half of it has\n"
		"passed. A map with hills." },
	{ "game.firefight_objective_flag", _config_boolean, "true", NULL, _environment_value, _platform_all,
		"Round objective FLAG: a flag turns on, carried to the other base before the\n"
		"round ends; every enemy goes for its carrier. A map with two flags." },
	{ "game.firefight_objective_rescue", _config_boolean, "true", NULL, _environment_value, _platform_all,
		"Round objective RESCUE: marines under attack somewhere on the map, lost if\n"
		"no one comes in a quarter of the round's time; saved, they follow the\n"
		"players, each alive at the round's end worth more points." },
	{ "game.firefight_objective_oddball", _config_boolean, "true", NULL, _environment_value, _platform_all,
		"Round objective ODDBALL: a boss carries a skull; killed, the skull is held\n"
		"for a quarter of the round's time, every enemy going for its holder. A map\n"
		"with an oddball spawn." },
	{ "game.firefight_objective_collect", _config_boolean, "true", NULL, _environment_value, _platform_all,
		"Round objective COLLECT: enemies the players kill drop skulls, taken by\n"
		"walking into them and banked at a hill or a flag's base; a carrier who\n"
		"dies drops all of theirs for anyone. A map with a hill or a flag." },
	{ "game.firefight_objective_bomb", _config_boolean, "true", NULL, _environment_value, _platform_all,
		"Round objective BOMB: a bomb (the oddball) carried to a far target and\n"
		"planted; defended until it goes off, enemies at it unopposed disarm it\n"
		"and it goes back. A map with two objective points." },
	{ "game.forge_fine_move_step", _config_real, "0.1", "HALO_FORGE_FINE_MOVE_STEP", _environment_value, _platform_all,
		"Forge's MAP SETTINGS > FINE MOVE STEP: how far an object's FINE TUNE\n"
		"page moves it on X, Y or Z each step, in world units (0.01 to 1)." },
	{ "game.forge_fine_rotate_step", _config_real, "0.5", "HALO_FORGE_FINE_ROTATE_STEP", _environment_value,
		_platform_all,
		"Forge's MAP SETTINGS > FINE ROTATE STEP: how far an object's FINE TUNE\n"
		"page turns it on YAW, PITCH or ROLL each step, in degrees (0.1 to 45)." },
	{ "game.skulls", _config_boolean, "true", "HALO_SKULLS", _environment_value, _platform_all,
		"Settings > Gameplay. true: after a campaign level's difficulty (and\n"
		"after the randomizer's screen, when that is on), a screen turns the\n"
		"skulls on and off (game.skulls_active), as the Master Chief\n"
		"Collection's. They then apply to every campaign game, Continue and Load\n"
		"Game too. A co-op client plays with the host's." },
	{ "game.skulls_active", _config_string, "\"\"", "HALO_SKULLS_ACTIVE", _environment_value, _platform_all,
		"The skulls turned on, with game.skulls, separated by commas: anger,\n"
		"assassins, bandanna, black_eye, blind, boom, catch, confetti_party,\n"
		"envy, eye_patch,\n"
		"famine, fog, foreign, ghost, grunt_birthday_party, grunt_funeral, iron,\n"
		"malfunction, mythic, pinata, protected, recession, sputnik, streaking,\n"
		"swarm, thats_just_wrong, thunderstorm, tough_luck, vampirism. Written by\n"
		"the skulls screen." },
	{ "game.skulls_unlock_mode", _config_string, "\"\"", "HALO_SKULLS_UNLOCK_MODE", _environment_value, _platform_all,
		"Whether the skulls screen's question (how the skulls are had) was\n"
		"answered, the first time it opened: \"play\" (game.skulls_all_unlocked\n"
		"says whether every skull is had, or those found: enemies carry the\n"
		"locked skulls, one picked up is on for that level, and kept once the\n"
		"level is finished; a death loses it), or \"\" (not asked yet). \"all\",\n"
		"of an older build, becomes \"play\" with ALL SKULLS on." },
	{ "game.skulls_unlocked", _config_string, "\"\"", "HALO_SKULLS_UNLOCKED", _environment_value, _platform_all,
		"With game.skulls_unlock_mode \"play\", the skulls found and kept,\n"
		"separated by commas (game.skulls_active's names). Grunt Birthday Party\n"
		"is always had. Written as levels are finished." },
	{ "game.skulls_all_unlocked", _config_boolean, "false", "HALO_SKULLS_ALL_UNLOCKED", _environment_value, _platform_all,
		"Settings > Gameplay's ALL SKULLS, once the skulls screen's question\n"
		"is answered (ALL UNLOCKED turns it on). true: every skull can be turned\n"
		"on, and none drop. false: those found (game.skulls_unlocked), which this\n"
		"leaves as they are, and the others dropped by enemies to be found." },
	{ "game.skulls_instant_unlock", _config_boolean, "false", "HALO_SKULLS_INSTANT_UNLOCK", _environment_value,
		_platform_all,
		"Settings > Gameplay's INSTANT UNLOCK, with ALL SKULLS off. true: a\n"
		"skull picked up is unlocked at once, and not turned on. false: it is on\n"
		"for the level, and unlocked once the level is finished (without dying,\n"
		"with game.skulls_lose_on_death)." },
	{ "game.skulls_lose_on_death", _config_boolean, "true", "HALO_SKULLS_LOSE_ON_DEATH", _environment_value,
		_platform_all,
		"Settings > Gameplay's LOSE ON DEATH, with ALL SKULLS and INSTANT UNLOCK\n"
		"off; the skulls screen's second question asks it after UNLOCK VIA\n"
		"GAMEPLAY. true: a death, or a return to a checkpoint, loses the skulls\n"
		"picked up and not yet unlocked (to be found again). false: they stay\n"
		"on, and are unlocked once the level is finished." },
	{ "game.skulls_drop_count", _config_integer, "0", "HALO_SKULLS_DROP_COUNT", _environment_value, _platform_all,
		"Settings > Gameplay's SKULLS PER LEVEL, with ALL SKULLS off: how many\n"
		"of the locked skulls the enemies of a campaign level drop (1 to 8), or\n"
		"0 for the difficulty's (one on easy to four on legendary). A co-op\n"
		"game drops the host's locked skulls by the host's, and every player\n"
		"who picks one up or sees it picked up gets it." },
	{ "game.skulls_drop_chance", _config_integer, "100", "HALO_SKULLS_DROP_CHANCE", _environment_value, _platform_all,
		"Settings > Gameplay's DROP CHANCE, with ALL SKULLS off: a kill's odds\n"
		"of dropping a skull, a percentage of the usual (one in as many enemies\n"
		"as are left, more for a headshot, a punch from behind, an instant kill,\n"
		"a group's or a vehicle's): 25, 50, 100, 200 or 400. The level's first\n"
		"skull always drops at the first kill. The host's in co-op." },
	{ "game.skulls_random_min", _config_integer, "1", "HALO_SKULLS_RANDOM_MIN", _environment_value, _platform_all,
		"The skulls screen's RANDOM: the fewest skulls it turns on (0 to 40)." },
	{ "game.skulls_random_max", _config_integer, "5", "HALO_SKULLS_RANDOM_MAX", _environment_value, _platform_all,
		"The skulls screen's RANDOM: the most skulls it turns on (0 to 40). It\n"
		"turns on a number between the two, at random, of the skulls had, and\n"
		"the rest off." },
	{ "game.terminal_output", _config_string, "\"menus\"", "HALO_TERMINAL_OUTPUT", _environment_value, _platform_all,
		"The game's messages at the bottom left of the screen (\"Shaders\n"
		"preloaded.\", what the console's commands print): \"none\", \"menus\" (in\n"
		"the main menu, not in a campaign or multiplayer game) or \"always\".\n"
		"While the console is open they are shown. Settings > Gameplay, or here." },
	{ "game.custom_edition", _config_boolean, "true", "HALO_CUSTOM_EDITION", _environment_value, _platform_all,
		"Load and run Halo Custom Edition maps (not those that need OpenSauce):\n"
		"put them and Custom Edition's bitmaps.map, sounds.map and loc.map in\n"
		"the custom_maps folder beside the maps folder; the map lists show them\n"
		"as CUSTOM SINGLEPLAYER and CUSTOM MULTIPLAYER. Their tags are checked\n"
		"as the game's own maps' are before they run; false refuses them\n"
		"(docs/custom_edition_caches.md)." },
	{ "game.firefight_pack", _config_boolean, "true", "HALO_FIREFIGHT_PACK", _environment_value, _platform_all,
		"Build Firefight's data at the main menu: the campaign maps' tags the enemies, ships and\n"
		"weapons of a Firefight game are copied from (the randomizer's, the game modes' and the\n"
		"skulls' data), once, from the player's own campaign maps, so a friend's Firefight game can\n"
		"be joined at once. false: built as the FIREFIGHT menu opens instead. A server started with\n"
		"--server never builds it for this." },
	{ "game.randomizer", _config_boolean, "true", "HALO_RANDOMIZER", _environment_value, _platform_all,
		"Settings > Gameplay. true: after the difficulty of one of the ten\n"
		"campaign levels, a screen sets how that level's enemies and weapons\n"
		"are swapped. The choice is kept for the later levels. A co-op game\n"
		"that is actually randomized is listed with \"[RNDM MOD]\" before its\n"
		"level's name, and a player whose build cannot run it is refused.\n"
		"A slayer game is not randomized." },
	{ "game.randomizer_enemies", _config_boolean, "true", "HALO_RANDOMIZER_ENEMIES", _environment_value, _platform_all,
		"The randomizer screen. true: a squad's actors are taken from the\n"
		"pool, except one with a command list or in a conversation." },
	{ "game.randomizer_allies", _config_boolean, "false", "HALO_RANDOMIZER_ALLIES", _environment_value, _platform_all, /* AE hook */
		"Swap the player's allies' actors, from game.randomizer_ally_pool." },
	{ "game.randomizer_pickups", _config_boolean, "true", "HALO_RANDOMIZER_PICKUPS", _environment_value, _platform_all,
		"The randomizer screen. true: a weapon lying in the level is swapped\n"
		"for another, except one a script names." },
	{ "game.randomizer_enemy_weapons", _config_boolean, "true", "HALO_RANDOMIZER_ENEMY_WEAPONS", _environment_value, _platform_all,
		"The randomizer screen. true: the weapon an actor is given is swapped\n"
		"for another that actor can hold." },
	{ "game.randomizer_pool", _config_string, "\"any\"", "HALO_RANDOMIZER_POOL", _environment_value, _platform_all, /* AE hook */
		"The actors the enemies become: \"any\", \"covenant\", \"flood\", \"human\", or \"one\"\n"
		"(game.randomizer_type)." },
	{ "game.randomizer_type", _config_string, "\"grunt\"", "HALO_RANDOMIZER_TYPE", _environment_value, _platform_all, /* AE hook */
		"With game.randomizer_pool \"one\": \"grunt\", \"elite\", \"jackal\", \"hunter\",\n"
		"\"flood_combat\", \"flood_carrier\", \"marine\", \"engineer\" or \"sentinel\"." },
	{ "game.randomizer_ally_pool", _config_string, "\"as_enemies\"", "HALO_RANDOMIZER_ALLY_POOL", _environment_value, _platform_all, /* AE hook */
		"The actors the allies become: \"as_enemies\" (game.randomizer_pool), or one of its values." },
	{ "game.randomizer_ally_type", _config_string, "\"marine\"", "HALO_RANDOMIZER_ALLY_TYPE", _environment_value, _platform_all, /* AE hook */
		"With game.randomizer_ally_pool \"one\": a value of game.randomizer_type." },
	{ "game.randomizer_pickup_pool", _config_string, "\"any\"", "HALO_RANDOMIZER_PICKUP_POOL", _environment_value, _platform_all, /* AE hook */
		"The weapons lying about: \"any\" (the level's own), \"covenant\", \"human\", \"precision\",\n"
		"\"automatic\", \"power\" or \"one\" (game.randomizer_pickup_type)." },
	{ "game.randomizer_pickup_type", _config_string, "\"pistol\"", "HALO_RANDOMIZER_PICKUP_TYPE", _environment_value, _platform_all, /* AE hook */
		"With game.randomizer_pickup_pool \"one\": \"pistol\", \"assault_rifle\", \"shotgun\",\n"
		"\"sniper_rifle\", \"rocket_launcher\", \"flamethrower\", \"plasma_pistol\", \"plasma_rifle\"\n"
		"or \"needler\"." },
	{ "game.randomizer_weapon_pool", _config_string, "\"any\"", "HALO_RANDOMIZER_WEAPON_POOL", _environment_value, _platform_all, /* AE hook */
		"The weapons the actors carry: the values of game.randomizer_pickup_pool, \"power\"\n"
		"adding the fuel rod and the energy sword." },
	{ "game.randomizer_weapon_type", _config_string, "\"plasma_rifle\"", "HALO_RANDOMIZER_WEAPON_TYPE", _environment_value, _platform_all, /* AE hook */
		"With game.randomizer_weapon_pool \"one\": a value of game.randomizer_pickup_type,\n"
		"\"fuel_rod\" or \"energy_sword\"." },
	{ "game.daily_challenge", _config_boolean, "false", "HALO_DAILY_CHALLENGE", _environment_value, _platform_all, /* AE hook */
		"Settings > Gameplay > Community's DAILY CHALLENGE: Campaign's DAILY\n"
		"CHALLENGE, a level a day with the randomizer and skulls set, the same\n"
		"for everyone (port/linux/game/community.c). false: no such item." },
	{ "game.campaign_score", _config_boolean, "false", "HALO_CAMPAIGN_SCORE", _environment_value, _platform_all,
		"Settings > Gameplay > Scoring's SCORING. Score the campaign as Halo 3: a\n"
		"kill is its enemy's points times its style (one shot one kill, headshot,\n"
		"melee, backsmack), the difficulty and the skulls on; killing allies or\n"
		"players, dying and reverting take points; the level's points are\n"
		"multiplied by its time against its par time when it is won. The values\n"
		"are port/linux/game/campaign_score_values.json's. The score and time are\n"
		"at the bottom right, the scoreboard (hold BACK, or tab) lists everyone's,\n"
		"and a summary is shown when a level is won, until A or B is pressed." },
	{ "game.campaign_medals", _config_boolean, "true", "HALO_CAMPAIGN_MEDALS", _environment_value, _platform_all,
		"Settings > Gameplay > Scoring's MEDAL POPUPS: show the medals at the\n"
		"center left as they are won. With SCORING on, the campaign always gives\n"
		"Halo 3's and Halo: Reach's medals (multi-kills, sprees, headshots,\n"
		"Wheelman, ...), each worth points\n"
		"(port/linux/game/campaign_score_values.json), and shows the last few\n"
		"above the score; this only hides the popups." },
	{ "game.multiplayer_medals", _config_boolean, "false", "HALO_MULTIPLAYER_MEDALS", _environment_value, /* AE hook */
		_platform_all,
		"Settings > Gameplay > Scoring's MEDALS, with MULTIPLAYER on: a kill of\n"
		"another player wins the campaign's medals (multi-kills, sprees,\n"
		"headshots, Revenge, ...), shown at the center left as they are won and\n"
		"the last few at the bottom right." },
	{ "game.multiplayer_scoring", _config_boolean, "false", "HALO_MULTIPLAYER_SCORING", _environment_value, /* AE hook */
		_platform_all,
		"Settings > Gameplay > Scoring's MULTIPLAYER: the campaign's medals and a\n"
		"score panel in multiplayer games, as game.multiplayer_medals and\n"
		"game.multiplayer_score_hud choose. Only this machine's players' are\n"
		"shown, and nothing is sent: a client has them whatever the host's." },
	{ "game.multiplayer_score_hud", _config_boolean, "false", "HALO_MULTIPLAYER_SCORE_HUD", _environment_value, /* AE hook */
		_platform_all,
		"Settings > Gameplay > Scoring's SCORE HUD, with MULTIPLAYER on: a panel\n"
		"at the bottom right of the player's name and place, kills and deaths,\n"
		"the game's kind and its score (captures, time on the hill, kills), a\n"
		"team game's standing (winning, losing, tied) and the game's time." },
	{ "game.score_hud_color", _config_string, "\"default\"", "HALO_SCORE_HUD_COLOR", _environment_value,
		_platform_all,
		"Settings > Gameplay > Scoring's HUD COLOR: the score panel's color at\n"
		"the bottom right (campaign and multiplayer): \"default\" (the Master\n"
		"Chief Collection's blue), \"spartan\" (your Spartan's: a team game's\n"
		"team color, a free for all's armor color, the campaign Spartan's own)\n"
		"or \"custom\" (game.score_hud_custom_color, whatever the Spartan's)." },
	{ "game.score_hud_margin", _config_real, "0", "HALO_SCORE_HUD_MARGIN", _environment_value, _platform_all,
		"Settings > Gameplay > Scoring's HUD EDGE MARGIN: how far in from the\n"
		"view's right and bottom edges the score panel at the bottom right, its\n"
		"medals and the skulls over it are drawn, a percent of the view's width\n"
		"and height, 0 to 15: 0 the corner, 7.5 the title-safe frame the game's\n"
		"own HUD keeps to (for a screen that cuts the game's edges off: a\n"
		"phone's cut-out or rounded corners, a TV's overscan)." },
	{ "game.score_hud_custom_color", _config_string, "\"blue\"", "HALO_SCORE_HUD_CUSTOM_COLOR", _environment_value,
		_platform_all,
		"Settings > Gameplay > Scoring's CUSTOM COLOR, with game.score_hud_color\n"
		"\"custom\": a multiplayer armor color: white, black, red, blue, gray,\n"
		"yellow, green, pink, purple, cyan, cobalt, orange, teal, sage, brown,\n"
		"tan, maroon or salmon (black is drawn grey)." },
	{ "game.campaign_progression", _config_string, "\"default\"", "HALO_CAMPAIGN_PROGRESSION", _environment_value,
		_platform_all,
		"Settings > Gameplay's CAMPAIGN PROGRESSION. \"default\": the campaign's\n"
		"levels open as they are reached (the first, those played, and the one\n"
		"after the last finished). \"all_unlocked\": every one of the ten can be\n"
		"chosen, whatever the profile has finished; what it has finished is\n"
		"kept, and shown as before." },
	{ "stats.api_url", _config_string, "\"\"", NULL, _environment_value, _platform_all, /* AE hook */
		"Firefight stats: the web address a finished game's stats are posted to. Empty: none. Nothing is sent\n"
		"unless network.community_services is \"yes\" and the game is a campaign or Firefight game." },
	{ "stats.web_url", _config_string, "\"\"", NULL, _environment_value, _platform_all, /* AE hook */
		"Firefight stats: the web address of the stats page a profile link opens. Empty: none." },
	{ "stats.auto_export_json", _config_boolean, "false", NULL, _environment_value, _platform_all, /* AE hook */
		"Firefight stats: a record of a finished game written as a JSON file in the saved games." },
	{ "game.randomizer_ally_custom_type", _config_string, "\"\"", "HALO_RANDOMIZER_ALLY_CUSTOM_TYPE", /* AE hook */
		_environment_value, _platform_all,
		"AI REPLACEMENT, when the ally type is \"tag_injector\": the custom\n"
		"type of the Tag Injector profile's actor variants the allies may\n"
		"become." },
	{ "game.randomizer_ally_elite_rank", _config_string, "\"any\"", "HALO_RANDOMIZER_ALLY_ELITE_RANK", /* AE hook */
		_environment_value, _platform_all,
		"AI REPLACEMENT, when the ally type is \"elite\": as\n"
		"game.randomizer_elite_rank." },
	{ "game.randomizer_ally_flood_combat_rank", _config_string, "\"any\"", "HALO_RANDOMIZER_ALLY_FLOOD_COMBAT_RANK", /* AE hook */
		_environment_value, _platform_all,
		"AI REPLACEMENT, when the ally type is \"flood_combat\": as\n"
		"game.randomizer_flood_combat_rank." },
	{ "game.randomizer_ally_grunt_rank", _config_string, "\"any\"", "HALO_RANDOMIZER_ALLY_GRUNT_RANK", /* AE hook */
		_environment_value, _platform_all,
		"AI REPLACEMENT, when the ally type is \"grunt\": as\n"
		"game.randomizer_grunt_rank." },
	{ "game.randomizer_ally_hunter_rank", _config_string, "\"any\"", "HALO_RANDOMIZER_ALLY_HUNTER_RANK", /* AE hook */
		_environment_value, _platform_all,
		"AI REPLACEMENT, when the ally type is \"hunter\": as\n"
		"game.randomizer_hunter_rank." },
	{ "game.randomizer_ally_jackal_rank", _config_string, "\"any\"", "HALO_RANDOMIZER_ALLY_JACKAL_RANK", /* AE hook */
		_environment_value, _platform_all,
		"AI REPLACEMENT, when the ally type is \"jackal\": as\n"
		"game.randomizer_jackal_rank." },
	{ "game.randomizer_vehicle_warthog", _config_string, "\"keep\"", "HALO_RANDOMIZER_VEHICLE_WARTHOG",
		_environment_value, _platform_all,
		"The randomizer's VEHICLES page: what each Warthog of a campaign\n"
		"level becomes, a script's too. \"keep\", \"random\" (one of the Tag\n"
		"Injector profile's vehicles for each), or one of them as the screen\n"
		"writes it. Played alone or as a co-op host." },
	{ "game.randomizer_vehicle_scorpion", _config_string, "\"keep\"", "HALO_RANDOMIZER_VEHICLE_SCORPION",
		_environment_value, _platform_all,
		"VEHICLES's SCORPION: as game.randomizer_vehicle_warthog, for\n"
		"each Scorpion." },
	{ "game.randomizer_crazy", _config_boolean, "false", "HALO_RANDOMIZER_CRAZY", _environment_value, _platform_all, /* AE hook */
		"Settings > Gameplay > Randomizer's Go Crazy. true: the parts of it on\n"
		"(game.randomizer_crazy_weapons, _enemies, _flamethrower), and as many\n"
		"of the infection forms swapped as game.randomizer_crazy_pods says.\n"
		"Things might not go as smooth. false: none of them, and one infection\n"
		"form in three swapped (the rest are not placed)." },
	{ "game.randomizer_crazy_enemies", _config_boolean, "true", "HALO_RANDOMIZER_CRAZY_ENEMIES", _environment_value, /* AE hook */
		_platform_all,
		"Go Crazy's, with game.randomizer_crazy. true: the unused NPCs\n"
		"(engineers, sentinels) join the enemy pools." },
	{ "game.randomizer_crazy_flamethrower", _config_boolean, "true", "HALO_RANDOMIZER_CRAZY_FLAMETHROWER", /* AE hook */
		_environment_value, _platform_all,
		"Go Crazy's, with game.randomizer_crazy. true: the multiplayer-only\n"
		"flamethrower can be the one weapon type of a pool, and joins the weapon\n"
		"pools of more than one weapon. false: neither (a type of the\n"
		"flamethrower is taken as the default: pistol, plasma rifle)." },
	{ "game.randomizer_crazy_pods", _config_integer, "30", "HALO_RANDOMIZER_CRAZY_PODS", _environment_value, /* AE hook */
		_platform_all,
		"Go Crazy's, with game.randomizer_crazy. How many of a squad's\n"
		"infection forms the enemy pool swaps for other actors, a percentage\n"
		"(10 to 100, in tens): the squad's first, then evenly; the rest are not\n"
		"placed. Without Go Crazy, one in three." },
	{ "game.randomizer_crazy_weapons", _config_boolean, "true", "HALO_RANDOMIZER_CRAZY_WEAPONS", _environment_value, /* AE hook */
		_platform_all,
		"Go Crazy's, with game.randomizer_crazy. true: any NPC can hold any\n"
		"weapon, but might not know how to use it (one with no animations for it\n"
		"holds it as a near weapon: a marine's plasma pistol as its pistol, an\n"
		"elite's shotgun as its plasma rifle). false: an actor keeps its own\n"
		"weapon instead." },
	{ "game.randomizer_custom_type", _config_string, "\"\"", "HALO_RANDOMIZER_CUSTOM_TYPE", _environment_value, /* AE hook */
		_platform_all,
		"The randomizer screen, when the one type is \"tag_injector\": the custom\n"
		"type (a tag's custom_type, else the last part of its path, in the Tag\n"
		"Injector) whose actor variants the pool is." },
	{ "game.randomizer_elite_rank", _config_string, "\"any\"", "HALO_RANDOMIZER_ELITE_RANK", _environment_value, _platform_all, /* AE hook */
		"The randomizer screen, when the one type is \"elite\": \"any\", \"minor\",\n"
		"\"major\", \"specops\", \"zealot\" (the gold commanders) or \"stealth\"." },
	{ "game.randomizer_extra_enemies", _config_integer, "1", "HALO_RANDOMIZER_EXTRA_ENEMIES", _environment_value, /* AE hook */
		_platform_all,
		"The randomizer screen's EXTRA ENEMIES: each squad of the players'\n"
		"enemies a campaign level places is this many times as large (1, off,\n"
		"to 32), as co-op's static multiplier (network.coop_enemies_multiplier)\n"
		"makes them; a co-op game's extra enemies come on top of it. Played\n"
		"alone or as a co-op host, never in a daily challenge." },
	{ "game.randomizer_flood_combat_rank", _config_string, "\"any\"", "HALO_RANDOMIZER_FLOOD_COMBAT_RANK", _environment_value, /* AE hook */
		_platform_all,
		"The randomizer screen, when the one type is \"flood_combat\": \"any\",\n"
		"\"human\" or \"elite\"." },
	{ "game.randomizer_grunt_rank", _config_string, "\"any\"", "HALO_RANDOMIZER_GRUNT_RANK", _environment_value, _platform_all, /* AE hook */
		"The randomizer screen, when the one type is \"grunt\": \"any\", \"minor\",\n"
		"\"major\" or \"specops\"." },
	{ "game.randomizer_hunter_rank", _config_string, "\"any\"", "HALO_RANDOMIZER_HUNTER_RANK", _environment_value, _platform_all, /* AE hook */
		"The randomizer screen, when the one type is \"hunter\": \"any\", \"minor\" or\n"
		"\"major\"." },
	{ "game.randomizer_jackal_rank", _config_string, "\"any\"", "HALO_RANDOMIZER_JACKAL_RANK", _environment_value, _platform_all, /* AE hook */
		"The randomizer screen, when the one type is \"jackal\": \"any\", \"minor\" or\n"
		"\"major\"." },
	{ "game.randomizer_pickup_custom", _config_string, "\"\"", "HALO_RANDOMIZER_PICKUP_CUSTOM", _environment_value, /* AE hook */
		_platform_all,
		"The randomizer screen, when the pickup type is \"tag_injector\": the\n"
		"custom type of the Tag Injector profile's weapons a pickup may become." },
	{ "game.randomizer_tag_profile", _config_string, "\"\"", "HALO_RANDOMIZER_TAG_PROFILE", _environment_value, /* AE hook */
		_platform_all,
		"The Tag Injector's profile the randomizer plays: its folder's name, or\n"
		"\"\" for none. Chosen on the screen before the randomizer's, with\n"
		"game.tag_injection on and a profile. A level played alone (not a network game, nor a challenge)\n"
		"is given its tags on, which join the pools their settings name, and the\n"
		"TAG INJECTOR pools and types." },
	{ "game.campaign_tag_profile", _config_string, "\"\"", "HALO_CAMPAIGN_TAG_PROFILE", _environment_value, /* AE hook */
		_platform_all,
		"The Tag Injector's campaign swap played: its file's name in tag_injector/campaign (without .toml), or \"\" for\n"
		"none. Chosen in the campaign lobby's RULES > ITEM SETS, with game.tag_injection on. A level played alone is\n"
		"given the swap's item set and swaps its weapons and enemies as the swap says, in the randomizer's place." },
	{ "game.tag_injection_textures", _config_string, "\"auto\"", "HALO_TAG_INJECTION_TEXTURES", _environment_value,
		_platform_all,
		"How large the bitmaps of a profile's tags are drawn in a level: \"full\"\n"
		"as they are, \"small\" from their mipmaps of 256 pixels at most (a\n"
		"Custom Edition weapon's are often uncompressed 512s, 16 MB of them),\n"
		"\"auto\" small where the texture cache is as small as the Xbox's (the\n"
		"web build's), else full. Bitmaps without mipmaps (a HUD's) are drawn\n"
		"as they are." },
	{ "game.randomizer_profile_1", _config_string, "\"\"", "HALO_RANDOMIZER_PROFILE_1", _environment_value, /* AE hook */
		_platform_all,
		"A saved setup of the randomizer's pages (SETUPS on its screen): a name, then each page's settings, separated\n"
		"by semicolons. Written by the screen; the oldest of the eight is dropped for a ninth." },
	{ "game.randomizer_profile_2", _config_string, "\"\"", "HALO_RANDOMIZER_PROFILE_2", _environment_value, /* AE hook */
		_platform_all,
		"A saved setup of the randomizer's pages (SETUPS on its screen): a name, then each page's settings, separated\n"
		"by semicolons. Written by the screen; the oldest of the eight is dropped for a ninth." },
	{ "game.randomizer_profile_3", _config_string, "\"\"", "HALO_RANDOMIZER_PROFILE_3", _environment_value, /* AE hook */
		_platform_all,
		"A saved setup of the randomizer's pages (SETUPS on its screen): a name, then each page's settings, separated\n"
		"by semicolons. Written by the screen; the oldest of the eight is dropped for a ninth." },
	{ "game.randomizer_profile_4", _config_string, "\"\"", "HALO_RANDOMIZER_PROFILE_4", _environment_value, /* AE hook */
		_platform_all,
		"A saved setup of the randomizer's pages (SETUPS on its screen): a name, then each page's settings, separated\n"
		"by semicolons. Written by the screen; the oldest of the eight is dropped for a ninth." },
	{ "game.randomizer_profile_5", _config_string, "\"\"", "HALO_RANDOMIZER_PROFILE_5", _environment_value, /* AE hook */
		_platform_all,
		"A saved setup of the randomizer's pages (SETUPS on its screen): a name, then each page's settings, separated\n"
		"by semicolons. Written by the screen; the oldest of the eight is dropped for a ninth." },
	{ "game.randomizer_profile_6", _config_string, "\"\"", "HALO_RANDOMIZER_PROFILE_6", _environment_value, /* AE hook */
		_platform_all,
		"A saved setup of the randomizer's pages (SETUPS on its screen): a name, then each page's settings, separated\n"
		"by semicolons. Written by the screen; the oldest of the eight is dropped for a ninth." },
	{ "game.randomizer_profile_7", _config_string, "\"\"", "HALO_RANDOMIZER_PROFILE_7", _environment_value, /* AE hook */
		_platform_all,
		"A saved setup of the randomizer's pages (SETUPS on its screen): a name, then each page's settings, separated\n"
		"by semicolons. Written by the screen; the oldest of the eight is dropped for a ninth." },
	{ "game.randomizer_profile_8", _config_string, "\"\"", "HALO_RANDOMIZER_PROFILE_8", _environment_value, /* AE hook */
		_platform_all,
		"A saved setup of the randomizer's pages (SETUPS on its screen): a name, then each page's settings, separated\n"
		"by semicolons. Written by the screen; the oldest of the eight is dropped for a ninth." },
#if !defined(HALO_ANDROID) && !defined(HALO_WEB)
	{ "game.custom_edition_discovery", _config_boolean, "true", "HALO_CUSTOM_EDITION_DISCOVERY",
		_environment_value, _platform_desktop,
		"Find Halo Custom Edition automatically when paths.custom_edition is empty.\n"
		"Windows checks the registry and Program Files. Linux checks Wine prefixes.\n"
		"If no installation is found, look for bitmaps.map, sounds.map and loc.map\n"
		"in MCC's halo1/maps/custom_edition folder through Steam (paths.steam).\n"
		"On by default. Set to false to disable both searches. Restart after changes." },
#endif
	{ "game.tag_injection", _config_boolean, "false", "HALO_TAG_INJECTION", _environment_value, _platform_all, /* AE hook */
		"true: a campaign level played alone is given the tags of an item set (game.randomizer_tag_profile): weapons and\n"
		"actors taken from Custom Edition maps. The randomizer screen's ITEM SET turns it on." },
	{ "game.tag_injection_profile", _config_string, "\"\"", "HALO_TAG_INJECTION_PROFILE", _environment_value,
		_platform_all,
		"The Tag Injector's profile the menu's maps add tags to: its folder's\n"
		"name in the data root's tag_injector folder. Written by the menu." },
	{ "game.multiplayer_tag_profile", _config_string, "\"\"", "HALO_MULTIPLAYER_TAG_PROFILE", _environment_value,
		_platform_all,
		"The Tag Injector multiplayer profile a multiplayer game hosted here plays\n"
		"on the game's own multiplayer maps (Server Setup's TAG PROFILE): its\n"
		"file's name, without .toml, in the data root's tag_injector/multiplayer\n"
		"folder; \"\" none. Its clients download its weapons from the host\n"
		"(docs/tag_injector.md, \"In multiplayer\")." },
	{ "community.enabled", _config_boolean, "true", "HALO_COMMUNITY", _environment_value, _platform_all, /* AE hook */
		"Settings > Campaign > Daily Challenge's ONLINE DAY AND BOARDS. true (the default), with network.community_services\n"
		"\"yes\" (the one consent): the daily challenge, the leaderboards and the social column come from the community server\n"
		"(community.server_mode) and a daily challenge's run is sent to it. false: nothing is sent or asked; the day's challenge\n"
		"is made on this machine, and its leaderboard is this machine's profiles'." },
	{ "community.server_mode", _config_string, "\"default\"", "HALO_COMMUNITY_SERVER_MODE", _environment_value, /* AE hook */
		_platform_all,
		"Settings > Campaign > Daily Challenge's SERVER: \"default\" (the Content Evolved community server,\n"
		"https://oceapi.watanoge.com) or \"custom\" (community.custom_server)." },
	{ "community.custom_server", _config_string, "\"\"", "HALO_COMMUNITY_CUSTOM_SERVER", _environment_value, /* AE hook */
		_platform_all,
		"Settings > Campaign > Daily Challenge's SERVER ADDRESS, with community.server_mode \"custom\": another community\n"
		"server's address (https only), as https://example.com." },
	{ "community.upload_scores", _config_boolean, "false", "HALO_COMMUNITY_UPLOAD_SCORES", _environment_value, /* AE hook */
		_platform_all,
		"Settings > Campaign > Daily Challenge's SHARE MY SCORES, with community.enabled: a campaign level won with scoring on,\n"
		"by one player on this machine, is sent to the online leaderboard with the profile's name. A daily challenge's run\n"
		"goes to its day's leaderboard whenever community.enabled is on." },
	{ "community.key", _config_string, "\"\"", "HALO_COMMUNITY_KEY", _environment_value, _platform_all, /* AE hook */
		"This install's own key on the community server, made the first time a request is sent (only with community.enabled):\n"
		"it keeps your scores yours. Keep it secret; copy it to move your scores to another install." },
	{ "game.randomizer_weapon_custom", _config_string, "\"\"", "HALO_RANDOMIZER_WEAPON_CUSTOM", _environment_value, /* AE hook */
		_platform_all,
		"The randomizer screen, when the enemy weapon type is \"tag_injector\":\n"
		"the custom type of the Tag Injector profile's weapons an actor may be\n"
		"given." },
	{ "game.randomizer_loadout", _config_string, "\"default\"", "HALO_RANDOMIZER_LOADOUT", _environment_value, _platform_all, /* AE hook */
		"The players' starting weapons: \"default\" (the level's), \"random\" (two each) or \"set\"\n"
		"(game.randomizer_loadout_primary and _secondary)." },
	{ "game.randomizer_loadout_primary", _config_string, "\"assault_rifle\"", "HALO_RANDOMIZER_LOADOUT_PRIMARY", _environment_value, _platform_all, /* AE hook */
		"With game.randomizer_loadout \"set\": a value of game.randomizer_pickup_type, \"none\", one of AE's weapons\n"
		"(\"ae:12\": its registry id; the seven of AE WEAPONS IN LEVELS) or a weapon of the item set that plays\n"
		"(\"tag:<hash>\"). One the level has not got sends the game back to the level's own loadout." },
	{ "game.randomizer_loadout_secondary", _config_string, "\"pistol\"", "HALO_RANDOMIZER_LOADOUT_SECONDARY", _environment_value, _platform_all, /* AE hook */
		"With game.randomizer_loadout \"set\": as game.randomizer_loadout_primary." },
	{ "game.randomizer_seed", _config_integer, "0", "HALO_RANDOMIZER_SEED", _environment_value, _platform_all, /* AE hook */
		"The roll of the level's layout: 0, a new one each start; else the same layout each\n"
		"start." },
	{ "game.health", _config_string, "\"classic\"", "HALO_HEALTH", _environment_value, _platform_all,
		"How players' health comes back in the campaign: \"classic\" only from\n"
		"health packs; \"reach\" the REACH timers (shields 6 s then 3 s; health\n"
		"4 s after the last body damage, then to the top of the third it is in; a\n"
		"health pack also ends the shields' wait); \"halo2\" and \"halo3\" the HALO 2\n"
		"timers, the same (shields 5 s then 2 s; health 10 s after the\n"
		"last body damage, then 5 s). Multiplayer goes by the gametype's HEALTH." },
	{ "game.disc", _config_string, "\"\"", "HALO_DISC", _environment_value, /* AE hook */
		_platform_desktop,
		"The modded disc played (a whole set of maps, as Halo 1: NHE's or CE+ X's):\n"
		"a folder of discs/ (next to maps/), whose maps/ holds the maps it replaces\n"
		"(the others are maps/'s); empty for none. A disc only in mods/, where\n"
		"earlier releases kept them, is played from there. SETTINGS > SYSTEM >\n"
		"FILES > MODDED DISC (the PC menus': Game Options > MODDED DISCS) chooses it, and the game starts again with it." },
	{ "game.mod", _config_string, "\"\"", "HALO_MOD", _environment_value, _platform_none, /* AE hook */
		"Earlier releases' name of game.disc, read into it once (config_carry_over)." },
	{ "paths.mcc_maps", _config_string, "\"\"", "HALO_MCC_MAPS_ROOT", _environment_value, _platform_desktop,
		"The folder for local MCC maps, packages, shared resources and downloads.\n"
		"Leave empty for mcc_maps in the data folder. Steam stays separate." },
	{ "paths.steam", _config_string, "\"\"", "HALO_STEAM_ROOT", _environment_value, _platform_desktop,
		"A Steam folder (or Steam library) to check first for MCC resources and\n"
		"Workshop items. Empty uses automatic discovery: Windows registry, Linux\n"
		"Steam/XDG hints, usual folders and their libraries. Windows paths use single\n"
		"quotes: 'D:\\Steam'." },
	{ "game.mcc_campaigns", _config_boolean, "true", "HALO_MCC_CAMPAIGNS", _environment_value, _platform_all,
		"Use explicit MCC campaign manifests for mission discovery, ordering and\n"
		"progression. Reopen the map list after changing this." },
	{ "game.mcc_host_conversion", _config_boolean, "true", "HALO_MCC_HOST_CONVERSION", _environment_value, _platform_all,
		"Convert an MCC map's sounds and textures on the host's threads as it loads,\n"
		"keeping its converted sounds in the host's memory. false converts them on the\n"
		"game's own thread, one after another, as before." },
	{ "game.companions", _config_integer, "0", "HALO_COMPANIONS", _environment_value, /* AE hook */
		_platform_all,
		"Campaign AI squad: how many allied Spartans (0 to 4) join a campaign level as co-op\n"
		"players, played by the level's own AI (port/linux/game/ae_companion.c). They follow the\n"
		"players, fight, come back after a death and join each level. Only the machine that runs\n"
		"the AI has them (a single player, the host of co-op). 0: none." },
	{ "game.companions_brain", _config_string, "\"bot\"", "HALO_COMPANIONS_BRAIN", _environment_value, /* AE hook */
		_platform_all,
		"Campaign AI squad: what plays the squad's bodies. bot: the multiplayer bots' brain (aim, strafes,\n"
		"grenades, blows, following the player). actor: the level's own AI actor, kept on a leash." },
	{ "game.companions_skill", _config_string, "\"heroic\"", "HALO_COMPANIONS_SKILL", _environment_value, /* AE hook */
		_platform_all,
		"Campaign AI squad, bot brain: the bots' level (recruit, easy, normal, heroic, veteran, elite,\n"
		"legendary, demon)." },
	{ "game.companions_player_down", _config_string, "\"checkpoint\"", "HALO_COMPANIONS_PLAYER_DOWN", _environment_value, /* AE hook */
		_platform_all,
		"Campaign AI squad: what happens when a player goes down. checkpoint: as in co-op, a player comes back\n"
		"only beside another player, and with no player left standing the game goes back to the last checkpoint.\n"
		"respawn: a player comes back beside anyone standing, the squad included, within 10 seconds; the game\n"
		"goes back to the last checkpoint only when no one is standing." },
	{ "game.companions_door_stack", _config_string, "\"order\"", "HALO_COMPANIONS_DOOR_STACK", _environment_value, /* AE hook */
		_platform_all,
		"Campaign AI squad at doors. order: the squad lines up beside a door the player marks (DEFEND or SMART)\n"
		"and goes in on ATTACK. every: it also lines up beside any closed door the player waits at, and goes in\n"
		"when the player walks through or calls ATTACK." },
	{ "network.slipstream_extensions", _config_boolean, "false", "HALO_NET_SLIPSTREAM_EXTENSIONS", _environment_value,
		_platform_all,
		"Content Evolved's capability announcement (network_extensions.c): false (the default) sends none, so a game of\n"
		"this build speaks only Arena Evolved's own on game packet 255. true sends it to a joining machine that is not an\n"
		"Arena Evolved (its custom Xbox map and file share capabilities). Off until cross-play with those hosts is proven." },
	{ "network.leave_on_tag_mismatch", _config_boolean, "false", "HALO_LEAVE_ON_TAG_MISMATCH", _environment_value, /* AE hook */
		_platform_all,
		"A host that says its level's shared tags (a randomizer's, the skulls') are not this game's: true leaves\n"
		"the game with a message; false (the default) plays on with the warning lines, enemies and items\n"
		"possibly out of step with the host's." },
	{ "game.companions_formations", _config_boolean, "true", "HALO_SQUAD_FORMATIONS", _environment_value, /* AE hook */
		_platform_all,
		"Campaign AI squad: automatic formations. true: the squad forms up by itself as it follows (a file in\n"
		"tight halls, a stagger, a wedge outdoors, a halt), stacks at any closed door the player waits at with\n"
		"game.companions_door_stack every, and moves as one on an order. false: no formation of its own; each\n"
		"member goes to its own place, and the squad stacks only at a door the player marks." },
	{ "game.companions_hints", _config_boolean, "false", "HALO_SQUAD_HINTS", _environment_value, /* AE hook */
		_platform_all,
		"Campaign AI squad: a player with no progress for 2 minutes is led by a squad member, by voice and on\n"
		"foot, to where the level wants them next (port/linux/game/ae_hint.c). A testing feature: the place is\n"
		"sometimes wrong, and some places give no hint." },
	{ "game.companions_loadout", _config_string, "\"standard\"", "HALO_COMPANIONS_LOADOUT", _environment_value, /* AE hook */
		_platform_all,
		"Campaign AI squad, bot brain: what each squad member carries. standard: the level's co-op start\n"
		"weapons. ae: AE's weapons, a primary and a sidearm of its own for each member (needs the\n"
		"weapon pack on the level; a level without it plays the standard weapons)." },
	{ "game.campaign_skip_training", _config_boolean, "false", "HALO_CAMPAIGN_SKIP_TRAINING", _environment_value, /* AE hook */
		_platform_all,
		"Campaign: the first level (Pillar of Autumn) starts after its training: no cryo calibration, look\n"
		"prompts or walk to the bridge, as the level plays in co-op or on heroic and up (its own short start,\n"
		"port/linux/game/ae_skip_training.c). Alone on normal only; the level's later parts are unchanged." },
	{ "game.campaign_ae_weapons", _config_boolean, "false", "HALO_CAMPAIGN_AE_WEAPONS", _environment_value, /* AE hook */
		_platform_all,
		"Campaign: a share of the level's weapons (lying in it, and carried by its AI) is swapped for AE's\n"
		"by kind (port/linux/game/ae_campaign_weapons.c): assault rifles, pistols, snipers, needlers and\n"
		"rocket launchers. The same each time the level loads. Alone or as the host of co-op; a level\n"
		"whose weapon pack was refused keeps its own weapons." },
	{ "game.campaign_ae_weapons_share", _config_integer, "60", "HALO_CAMPAIGN_AE_WEAPONS_SHARE", _environment_value, /* AE hook */
		_platform_all,
		"Campaign AE weapons: the percent (0 to 100) of the level's swappable weapons that are swapped." },
	{ "game.workshop_maps", _config_boolean, "true", "HALO_WORKSHOP_MAPS", _environment_value, _platform_desktop,
		"Discover installed Halo CE Steam Workshop maps. Read-only desktop\n"
		"discovery; manually installed mcc_maps packages always remain available." },
	{ "game.mcc_collections", _config_boolean, "true", "HALO_MCC_COLLECTIONS", _environment_value, _platform_all,
		"Group identified MCC packages into the bundled Workshop collections.\n"
		"Works with imported packages without Steam; reopen the map list after changing." },
	{ "game.mcc_path", _config_string, "\"\"", NULL, _environment_value, /* AE hook */
		_platform_desktop,
		"The folder of Halo: The Master Chief Collection (the one holding halo1/)\n"
		"whose Custom Edition files (halo1/maps/custom_edition: bitmaps.map,\n"
		"sounds.map, loc.map) Custom Edition maps read when maps_ce has none; empty:\n"
		"found in Steam's libraries. The first start's MCC folder button (or\n"
		"the PC menus' Settings > MAP FILES BROWSE) sets it. HALO_MCC_PATH names one for a run (after this one). The files\n"
		"are only read, never changed or copied." },
	{ "game.mcc_use", _config_string, "\"yes\"", "HALO_MCC_USE", _environment_value, /* AE hook */
		_platform_desktop,
		"Whether Custom Edition maps read MCC's Custom Edition files (game.mcc_path)\n"
		"when maps_ce, maps/ce and custom_maps lack them: \"yes\"; \"no\"; \"ask\" (the\n"
		"menus ask when such a map is picked; elsewhere it counts as no). With \"no\"\n"
		"Steam's folders are looked in only by Settings > MAP FILES. Arena Evolved\n"
		"also plays MCC's own maps and Workshop maps by it. SETTINGS > SYSTEM >\n"
		"MCC > MCC FILES changes it." },
	{ "game.mcc_asked_again", _config_boolean, "false", NULL, _environment_value, /* AE hook */
		_platform_desktop,
		"Whether the main menu has asked once more to use a found MCC's files after\n"
		"an earlier version's game.mcc_use \"no\" (0.7.9: asked one time only)." },
	{ "game.mcc_missing_told", _config_string, "\"\"", NULL, _environment_value, /* AE hook */
		_platform_desktop,
		"The version whose first start said MCC was not found (once a version)." },
	{ "game.first_profile_asked", _config_boolean, "false", NULL, _environment_value, /* AE hook */
		_platform_desktop,
		"Whether the first start's NEW PROFILE step (a name for player 1's profile, shown with no profile or one\n"
		"still called Player) was answered. Naming the profile sets it; PROFILES > EDIT > RENAME changes the name." },
	{ "game.mcc_last_start", _config_string, "\"\"", NULL, _environment_value, /* AE hook */
		_platform_desktop,
		"What the last start's MCC detection found: \"found\", \"not found\", or \"\" before any start recorded it." },
	{ "game.mcc_found_told", _config_boolean, "false", NULL, _environment_value, /* AE hook */
		_platform_desktop,
		"Whether the MCC FOUND notice (MCC found at a start after one that had none) was shown. Shown once." },
	{ "game.steam_first_start_asked", _config_boolean, "false", NULL, _environment_value, /* AE hook */
		_platform_desktop,
		"Whether the first start's MCC FROM STEAM page (sign in with Steam for MCC's files, shown with no MCC\n"
		"found) was answered. Any answer sets it; SETTINGS > SYSTEM > MCC > STEAM ACCOUNT signs in later." },
	{ "game.ce_archive", _config_boolean, "false", NULL, _environment_value, /* AE hook */
		_platform_desktop,
		"Browse and download Custom Edition maps from the community map archive (a list signed by the archive's\n"
		"maintainer, fetched over HTTPS, and map files fetched over plain HTTP and checked against the list's\n"
		"hashes). Off: the game never contacts the archive. It also needs game.ce_archive_consented." },
	{ "game.ce_archive_consented", _config_boolean, "false", NULL, _environment_value, /* AE hook */
		_platform_desktop,
		"Whether the first-use card of the community map archive was accepted (it says which hosts are asked and\n"
		"what they see). Set by the card; nothing is fetched without it." },
	{ "game.intro_movies", _config_boolean, "true", "HALO_INTRO_MOVIES", _environment_value, /* AE hook */
		_platform_desktop,
		"The opening movie when the game starts and the movies the main menu\n"
		"plays when left alone: true plays them (any button or Escape skips one);\n"
		"false goes straight to the menu. SETTINGS > SYSTEM > STARTUP > INTRO\n"
		"MOVIES changes it. The credits' movie always plays." },
	{ "game.callouts", _config_string, "\"items_clock\"", "HALO_CALLOUTS", _environment_value, _platform_all, /* AE hook */
		"Spoken callouts in multiplayer, in game.callout_voice's voice, on this\n"
		"machine only: \"items\" (where the gametype's TIMERS show the items, or\n"
		"with TRAINING) each power item's call 10\n"
		"seconds before it spawns (\"rockets in ten\", else the name), five to\n"
		"one before the rockets, and \"<item> is up\" as it spawns (when the\n"
		"voice has it); \"items_clock\" also Halo 1: NHE's talking timer (the\n"
		"minutes, thirty and twenty seconds left, ten to one, its beeps);\n"
		"\"items_countdown\" instead the time left of the gametype's time limit\n"
		"(five minutes, one minute and thirty seconds left, ten to one, with\n"
		"beeps; none without a time limit or in Infection); \"off\".\n"
		"Silent on Halo 1: NHE's maps, whose own scripts talk." },
	{ "game.callout_detail", _config_string, "\"standard\"", "HALO_CALLOUT_DETAIL", _environment_value, _platform_all,
		"How much the callouts say of the power items spawning together (a\n"
		"wave): \"minimal\" one line a wave (\"power items in ten\", an item alone\n"
		"its own) and the first item's \"is up\", no beeps, no five to one, and\n"
		"of the clock only the minutes and thirty seconds left; \"standard\" the\n"
		"item beep, an overshield and camo as one line, three items or more as\n"
		"the line of their kinds, else each item's, and each \"is up\";\n"
		"\"verbose\" every item named (\"rockets, sniper and overshield in ten\")\n"
		"and each item's own \"is up\" (a wave that can't be said so in 8 seconds\n"
		"as \"standard\"). Waves start early enough to end by their 10 seconds\n"
		"mark." },
	{ "game.callout_voice", _config_string, "\"aurora\"", "HALO_CALLOUT_VOICE", _environment_value, _platform_all,
		"The callouts' voice: a folder of voices/ (next to maps/) holding WAVs\n"
		"named for what they say (one.wav, rockets.wav, ...); the modded disc\n"
		"played's own discs/<disc>/voices/<folder>/ clips come first. With no such folder,\n"
		"the first folder of voices/ speaks (this setting stays)." },

	{ "game.announcer", _config_string, "\"auto\"", "HALO_ANNOUNCER", _environment_value, /* AE hook */
		_platform_all,
		"Who announces the game: \"auto\" (Arena Evolved's default: the MCC\n"
		"announcer Arena Evolved picks when this PC's MCC installation has it,\n"
		"else the map's own), \"classic\" (the map's own announcer), or a game\n"
		"folder of this PC's MCC installation (one with fmod/pc/english.fsb): that\n"
		"game's announcer, read where it is installed; or \"pack:<folder>\", the\n"
		"WAVs of announcers/<folder>/ (next to maps/). Its lines it has none for\n"
		"stay the map's; the item callouts stay game.callout_voice's." },

	{ "game.unlock_all_levels", _config_boolean, "false", "HALO_UNLOCK_ALL_LEVELS", _environment_value, _platform_all,
		"New profiles start with every campaign level unlocked." },

	{ "game.downloaded_maps", _config_string, "\"\"", "HALO_DOWNLOADED_MAPS", _environment_value, _platform_all,
		"Maps treated as downloaded, separated by commas (bloodgulch,\n"
		"hugeass@ce), or \"*\" for all. Their scripts can't change your settings\n"
		"or other players' games." },
	{ "game.maps.path", _config_string, "\"\"", "HALO_MAPS_PATH", _environment_value, _platform_all,
		"The folder the game's maps are read from; empty for the maps folder in\n"
		"the data folder. A relative path is under the data folder. Read once,\n"
		"at the start. The disc's maps are only ever unpacked into the data\n"
		"folder's maps, so a folder named here must hold them already (on\n"
		"Android, the launcher's \"Use another folder\" sets this and unpacks\n"
		"them there)." },
	{ "game.custom_maps.path", _config_string, "\"\"", "HALO_CUSTOM_MAPS_PATH", _environment_value, _platform_all,
		"The folder Custom Edition maps are read from (and map sharing's\n"
		"downloads go to); empty for the custom_maps folder in the data folder.\n"
		"A relative path is under the data folder. On Android, Settings >\n"
		"Gameplay > CUSTOM MAPS FOLDER chooses it; a change takes effect at once." },
	{ "game.mods.path", _config_string, "\"\"", "HALO_MODS_PATH", _environment_value, _platform_all,
		"The folder the mods are read from (and Android's IMPORT puts them in);\n"
		"empty for the mods folder in the data folder. A relative path is under\n"
		"the data folder." },
	{ "game.mcc.path", _config_string, "\"\"", NULL, _environment_value, _platform_all, /* AE hook */
		"The folder holding mcc_maps (the MCC maps, and Steam's downloads of them);\n"
		"empty for the data folder. A relative path is under the data folder. Read\n"
		"once, at the start. mcc_staging stays in the data folder." },

	{ "game.move_old_map_folders", _config_string, "\"no\"", "HALO_MOVE_OLD_MAP_FOLDERS", _environment_value,
		_platform_all,
		"Halo PC maps have folders of their own beside maps: maps_ce (Custom\n"
		"Edition, with its bitmaps.map, sounds.map and loc.map), maps_md (HaloMD)\n"
		"and maps_pc (Halo PC). The older maps/ce and md_maps are still played\n"
		"from. \"no\" (Arena Evolved's default): left where they are, so builds that\n"
		"know only maps/ce keep working; \"ask\": the game offers once to move them into the new folders\n"
		"(each folder moved whole, never copied; one that cannot be moved stays\n"
		"where it is); \"yes\": moved without asking; \"no\": left where they are.\n"
		"Android moves them unless this is \"no\"." },
	{ "bots.count", _config_integer, "0", "HALO_BOTS", _environment_value, _platform_all, /* AE hook */
		"Computer players (bots) in a local (split screen) game of any mode\n"
		"(Slayer, CTF, Oddball, King of the Hill, Race) and in the LAN and\n"
		"internet games you host (debug.network_bots): they join its lobby with\n"
		"the players, as far as the game has room. The menus' BOTS row goes to\n"
		"31, this to 127. 0: none, as in the stock game." },
	{ "bots.firefight_enabled", _config_boolean, "true", NULL, _environment_value, _platform_all,
		"Firefight's bots.enabled: whether bots join a Firefight game hosted here\n"
		"as the players' allies (Firefight's BOTS screen), kept apart from a\n"
		"multiplayer game's." },
	{ "bots.firefight_count", _config_integer, "0", NULL, _environment_value, _platform_all,
		"Firefight's bots.count: the bots in a Firefight game hosted here (0 to 16),\n"
		"kept apart from a multiplayer game's." },
	{ "bots.firefight_skill", _config_string, "\"distributed\"", NULL, _environment_value, _platform_all,
		"Firefight's bots.skill (the same words), kept apart from a multiplayer\n"
		"game's." },
	{ "bots.keep_min", _config_boolean, "true", "HALO_BOTS_KEEP_MIN", _environment_value, _platform_all,
		"In a system link or internet game hosted here: a player who joins takes\n"
		"a bot's place (20 bots, one joins: 19 bots and the player), and a bot\n"
		"takes theirs again when they leave, in the lobby and in the game. One\n"
		"player's place is kept free for them to join into. false: the bots stay\n"
		"as many as bots.count while the game has room." },
	{ "bots.skill", _config_string, "\"normal\"", "HALO_BOT_SKILL", _environment_value, _platform_all, /* AE hook */
		"How well the bots play: \"recruit\" (for new players), \"easy\", \"normal\",\n"
		"\"heroic\", \"elite\", \"legendary\" or \"demon\" (how soon they react, how well they\n"
		"aim, how far they see)." },
	{ "bots.kind", _config_string, "\"birchwood\"", "HALO_BOT_KIND", _environment_value, _platform_all,
		"The kind of bot added from now on: \"birchwood\" (the bots as they\n"
		"were) or \"provinggrounds\" (a second kind, with hidden personalities,\n"
		"that also plays Oddball and Race). Each bot keeps the kind it joined as,\n"
		"so one game can hold both; in Oddball and Race every bot plays as\n"
		"Proving Grounds." },
	{ "bots.shooting_skill", _config_string, "\"same\"", "HALO_BOT_SHOOTING_SKILL", _environment_value, _platform_all, /* AE hook */
		"SHOOTING SKILL: the bots' aim, reactions, sight, grenades, blows and\n"
		"headshots at a level of their own: \"recruit\" .. \"demon\", or\n"
		"\"same\" (the default) for BOT SKILL's." },
	{ "bots.movement_skill", _config_string, "\"same\"", "HALO_BOT_MOVEMENT_SKILL", _environment_value, _platform_all, /* AE hook */
		"MOVEMENT SKILL: the bots' strafing, jumping, crouching, closing in and\n"
		"retreating at a level of their own: \"recruit\" .. \"demon\", or\n"
		"\"same\" (the default) for BOT SKILL's; \"standing\" (for tests): they stay\n"
		"where they spawn and only turn, aim and shoot." },
	{ "bots.teams", _config_string, "\"even\"", "HALO_BOT_TEAMS", _environment_value, _platform_all,
		"In team games: \"even\" puts the bots on both teams, evening them with\n"
		"the players; \"against\" puts them all on the team the players are not on." },
	{ "bots.vehicles", _config_integer, "1", "HALO_BOT_VEHICLES", _environment_value, _platform_all,
		"1: the bots drive and ride the map's vehicles (Warthogs, Ghosts and\n"
		"Scorpions) to goals a long way off, and man its turrets; 0: they stay\n"
		"on foot." },
	{ "bots.playfight", _config_boolean, "false", "HALO_BOT_PLAYFIGHT", _environment_value, _platform_all, /* AE hook */
		"PLAYFIGHT: the bots move, strafe,\n"
		"jump and aim at you, but never shoot, throw a grenade or strike (aim\n"
		"practice for new players). Takes effect at once, in game too." },
	{ "bots.routes", _config_string, "\"auto\"", "HALO_BOT_ROUTES", _environment_value, _platform_all, /* AE hook */
		"The bots' mini squads' LEFT and RIGHT routes: \"auto\" walks the side\n"
		"lanes found through the map's walkable surfaces between the bases (a map\n"
		"with none keeps the offset points); \"offset\": the offset points only.\n"
		"Takes effect at once, in game too." },
	{ "bots.vantage", _config_boolean, "true", "HALO_BOT_VANTAGE", _environment_value, _platform_all, /* AE hook */
		"Bots with a long precision weapon (sniper rifle, scoped rifle) or a\n"
		"rocket launcher hold the map's best overlooks, found once a map, for\n"
		"30 to 60 seconds. false: the bots play as before, with no spots looked\n"
		"for. Takes effect at once, in game too." },
	{ "bots.high_ground", _config_boolean, "true", "HALO_BOT_HIGH_GROUND", _environment_value, _platform_all, /* AE hook */
		"Bots with nothing else to do hold an overlook near them (within 25\n"
		"units) with any weapon, for 10 to 20 seconds, at most a third of a\n"
		"team at once, and fight from it as they fight anywhere (needs\n"
		"bots.vantage). false: only the long and heavy weapons hold them.\n"
		"Takes effect at once, in game too." },
	{ "bots.calls", _config_boolean, "true", "HALO_BOTS_CALLS", _environment_value, _platform_all, /* AE hook */
		"Bots on a team with a player make the communication wheel's calls (an\n"
		"enemy seen, a power item, a flank, a place held, a ride, regroup), at\n"
		"most one a bot every 6 s. The host's value decides. Takes effect at\n"
		"once, in game too." },
	{ "display.viewmodel_shield", _config_boolean, "false", "HALO_VIEWMODEL_SHIELD", _environment_value, _platform_all,
		"The energy shield's flare on the first-person arms too, as on the body\n"
		"(the stock game draws it on the body only)." },
	{ "display.first_person_legs", _config_boolean, "false", "HALO_FIRST_PERSON_LEGS", _environment_value, _platform_all,
		"Your own legs in first person, seen looking down: your body as others\n"
		"see it, drawn from the waist down, moving as it moves." },
	{ "display.backpack_weapons", _config_boolean, "true", "HALO_BACKPACK_WEAPONS", _environment_value, _platform_all, /* AE hook */
		"BACKPACK WEAPONS: the weapons a player carries but does not hold, drawn\n"
		"on their body: a long one across the back, a\n"
		"small one on the thigh. Only what this machine draws changes." },
	{ "display.environment_fixtures", _config_boolean, "false", "HALO_ENVIRONMENT_FIXTURES", _environment_value, _platform_desktop,
		"Fixture Shadows enables nearby fixtures and the flashlight beam." },
	{ "display.emissive_shader_shadows", _config_boolean, "false", "HALO_EMISSIVE_SHADER_SHADOWS", _environment_value, _platform_desktop,
		"With Modern Fixture Shadows, use the expanded set of emissive map surfaces and models.\n"
		"False keeps the original limited map-surface projectors. Applies on the next map load." },
	{ "display.flashlight_shadows", _config_boolean, "false", "HALO_FLASHLIGHT_SHADOWS", _environment_value, _platform_desktop,
		"Earlier flashlight preference. Either this or environment_fixtures enables Fixture Shadows." },
	{ "display.flashlight_extra_slot", _config_boolean, "false", "HALO_FLASHLIGHT_EXTRA_SLOT", _environment_value, _platform_desktop,
		"Give an active shadowed flashlight an extra slot alongside all eight other local lights." },
	{ "display.environment_sun", _config_boolean, "false", "HALO_ENVIRONMENT_SUN", _environment_value, _platform_desktop,
		"Directional sun shadows on eligible nearby map geometry and objects in Modern Hard and Soft." },
	{ "display.environment_distant_sun", _config_boolean, "false", "HALO_ENVIRONMENT_DISTANT_SUN", _environment_value, _platform_desktop,
		"Extend Sun Shadows into the distance and toward scoped targets. Applies on the next map load." },
	{ "display.sun_colour_tint", _config_boolean, "true", "HALO_SUN_COLOUR_TINT", _environment_value, _platform_desktop,
		"Add the sky's sunlight colour with Modern Sun Shadows. Turn off to preserve exposed lightmaps." },
	{ "display.near_shadow_filter", _config_string, "\"default\"", "HALO_NEAR_SHADOW_FILTER", _environment_value, _platform_desktop,
		"Nearby sun shadows: default blends detail gradually. Cheaper skips the intermediate shadow map. Applies on the next map load." },
	{ "display.sun_shadow_detail_range", _config_integer, "12", "HALO_SUN_SHADOW_DETAIL_RANGE", _environment_value, _platform_desktop,
		"Detailed sun shadows extend to 4, 8, 12, 16 or 20 world units. Applies on the next map load." },
	{ "display.modern_shadows", _config_string, "\"off\"", "HALO_MODERN_SHADOWS", _environment_value, _platform_all,
		"Rendered shadows for up to eight enabled dynamic lights: \"off\",\n"
		"\"hard\" or \"soft\". AMD GPUs temporarily use Hard for Soft. Changes\n"
		"apply on the next map load. Sun, fixture and flashlight shadows are the\n"
		"desktop OpenGL renderer's alone." },
	{ "display.soft_shadow_filter", _config_string, "\"pcss\"", "HALO_SOFT_SHADOW_FILTER", _environment_value, _platform_desktop,
		"Soft shadows use a full blocker search (\"pcss\") or fewer samples (\"fast\"). Applies on map load." },
	{ "display.plasma_occlusion", _config_boolean, "false", "HALO_PLASMA_OCCLUSION", _environment_value, _platform_all,
		"Collision-filtered projectile, Covenant emitter and Shield Glow visibility.\n"
		"Off preserves unoccluded plasma lighting. At most eight occluded lights." },
	{ "display.jackal_shield_lighting", _config_boolean, "false", "HALO_JACKAL_SHIELD_LIGHTING", _environment_value, _platform_all,
		"Soft illumination from visible Jackal shields, following their colour and pose.\n"
		"Stock shield effects remain intact. Optional occlusion uses plasma_occlusion." },
	{ "display.weapon_glow", _config_boolean, "false", "HALO_WEAPON_GLOW", _environment_value, _platform_all,
		"Held energy weapons cast soft light. Disabled by default." },
	{ "display.vehicle_lighting", _config_boolean, "false", "HALO_VEHICLE_LIGHTING", _environment_value, _platform_all,
		"Vehicle engines and headlights illuminate nearby surfaces. Disabled by default." },
	{ "display.world_lighting", _config_boolean, "false", "HALO_WORLD_LIGHTING", _environment_value, _platform_all,
		"Visible powerups and teleporters cast soft light. Disabled by default." },
	{ "display.needler_lighting", _config_boolean, "false", "HALO_NEEDLER_LIGHTING", _environment_value, _platform_all,
	  "Soft pink-purple spill and luminous crystals on held Needlers." },
	{ "display.ammo_counter_lighting", _config_boolean, "false", "HALO_AMMO_COUNTER_LIGHTING", _environment_value, _platform_all,
	  "Blue spill and screen emission from held Assault Rifle ammo counters (off by default)." },
	{ "display.fuel_rod_lighting", _config_boolean, "false", "HALO_FUEL_ROD_LIGHTING", _environment_value, _platform_all,
		"Soft green illumination from exposed Grunt and Hunter fuel rods.\n"
		"Stock weapon effects remain intact. Optional occlusion uses plasma_occlusion." },
	{ "display.covenant_shield_lighting", _config_boolean, "false", "HALO_COVENANT_SHIELD_LIGHTING", _environment_value, _platform_all,
		"Soft illumination from active stationary Covenant shield emitters.\n"
		"Stock shield effects remain intact. Optional occlusion uses plasma_occlusion." },
	{ "display.muzzle_lighting", _config_boolean, "false", "HALO_MUZZLE_LIGHTING", _environment_value, _platform_all,
		"Optional soft muzzle illumination with a smooth render-time fade.\n"
		"Stock flash effects remain intact. Off keeps stock lighting." },
	{ "display.plasma_lighting", _config_boolean, "false", "HALO_PLASMA_LIGHTING", _environment_value, _platform_all,
		"Supported plasma, Covenant and rocket flight lights follow rendered poses\n"
		"with soft world/model falloff and omni highlights. Off keeps stock lighting." },
	{ "display.overshield_effect", _config_boolean, "false", "HALO_OVERSHIELD_EFFECT", _environment_value, _platform_all,
		"The overshield as this machine draws it: its flare rising up the body as\n"
		"it charges (2 seconds, 3 from a shield that was down) and staying lit,\n"
		"its energy slower, green above 200% shield and pink through 200%; on the\n"
		"arms too with viewmodel_shield, and as faint as a cloak is strong; a hit\n"
		"on it plays what the projectile plays on an Elite's shield. Only what is\n"
		"drawn and heard changes.\n"
		"In a network game, the host's network.shield_effects decides, unless\n"
		"it is \"players\" (each player's own) or the game is co-op." },
	{ "display.shield_glow", _config_boolean, "false", "HALO_SHIELD_GLOW", _environment_value, _platform_all,
		"Energy shields light what is around them as they flare, as plasma\n"
		"does, in the shield's own color. In a network game, the host's\n"
		"network.shield_effects decides, unless it is \"players\" (each\n"
		"player's own) or the game is co-op." },
	{ "display.shield_glow_intensity", _config_string, "\"default\"", "HALO_SHIELD_GLOW_INTENSITY", _environment_value, _platform_all,
		"How far the shield glow reaches: \"default\" or \"light_show\" (three\n"
		"times as far, and at full strength from a third of the flare).\n"
		"In a network game, the host's network.shield_effects decides, unless\n"
		"it is \"players\" (each player's own) or the game is co-op." },
	{ "display.pistol_color", _config_string, "\"default\"", "HALO_PISTOL_COLOR", _environment_value, _platform_all, /* AE hook */
		"PISTOL COLOR (cosmetic, your own view only): your pistol's silver body in\n"
		"first person in a multiplayer armor color: \"default\" (the pistol's own)\n"
		"or white, black, red, blue, gray, yellow, green, pink, purple, cyan,\n"
		"cobalt, orange, teal, sage, brown, tan, maroon or salmon." },
	{ "display.pistol_trim", _config_string, "\"default\"", "HALO_PISTOL_TRIM", _environment_value, _platform_all, /* AE hook */
		"PISTOL TRIM (cosmetic, your own view only): your pistol's dark parts in\n"
		"first person, in a color as display.pistol_color." },
	{ "display.shield_color", _config_string, "\"default\"", "HALO_SHIELD_COLOR", _environment_value, _platform_all,
		"Your energy shield's color, as this machine draws it: \"default\" (the\n"
		"shield's own) or a multiplayer armor color: white, black, red, blue,\n"
		"gray, yellow, green, pink, purple, cyan, cobalt, orange, teal, sage,\n"
		"brown, tan, maroon or salmon." },
#if defined(HALO_ANDROID) && !defined(HALO_SWITCH)
	/* (the phone's: sdl_platform.c's platform_resolution_scale. The screen's
	own by default) */
	{ "display.resolution_limit", _config_string, "\"native\"", "HALO_RESOLUTION_LIMIT", _environment_value,
		_platform_android,
		"The most lines the game draws at, no more than the screen has: \"native\"\n"
		"(the screen's own), \"2160\", \"1440\", \"1080\", \"720\" or \"480\" (the game's\n"
		"own), in the screen's shape. More lines are sharper and work the GPU\n"
		"harder. Changes at once." },
#endif
#ifdef HALO_SWITCH
	/* (720 by default: a handheld console's own lines, 1280x720) */
	{ "display.resolution_limit", _config_string, "\"720\"", "HALO_RESOLUTION_LIMIT", _environment_value,
		_platform_android,
		"The lines the game draws at: \"480\" (the game's own), \"720\", \"900\" or\n"
		"\"1080\" (or any number between), no more than the console shows (1280x720\n"
		"in handheld, 1920x1080 docked), which the picture is scaled up to. Changes\n"
		"at once." },
	{ "display.dynamic_resolution", _config_boolean, "false", "HALO_DYNAMIC_RESOLUTION", _environment_value,
		_platform_android,
		"While the GPU would hold the game under 55 frames a second (for half a\n"
		"second), draw one step lower (1080 to 900, 900 to 720, 720 to 480: never\n"
		"more), and go back once the frame would fit in 90% of a 60 Hz frame for\n"
		"a second. Video Setup, or here. debug.show_resolution shows it. Changes\n"
		"at once." },
#endif
	{ "display.big_sprite_limit", _config_integer, "8", "HALO_BIG_SPRITE_LIMIT", _environment_value, _platform_android,
		"The most sprites covering more than half the view drawn in a frame (the\n"
		"Xbox's 11): each is a layer over most of the screen, and the Halo level's\n"
		"falls have 11 sheets of mist. Changes at once." },
	{ "display.shadow_limit", _config_integer, "16", "HALO_SHADOW_LIMIT", _environment_value, _platform_all,
		"The most objects' shadows drawn at once: the biggest on the screen keep\n"
		"theirs, and the rest fade out as the crowd moves. 0 for no limit, as on\n"
		"the Xbox (each shadow redraws the level under it: a crowd of them is\n"
		"the most of a busy frame). Changes at once." },
#ifdef HALO_SWITCH_CONSOLE
	{ "display.particle_limit", _config_integer, "2048", "HALO_PARTICLE_LIMIT", _environment_value, _platform_all,
#else
	{ "display.particle_limit", _config_integer, "4096", "HALO_PARTICLE_LIMIT", _environment_value, _platform_all,
#endif
		"The most particles (sparks, smoke, casings, debris) alive at once; past\n"
		"it the oldest goes to make room for each new one. The Xbox's limit was\n"
		"1024. 0 for the port's own 8192 (a 64-player firefight fills them, and\n"
		"every one costs the processor and the GPU: 2048 on the Switch, 4096\n"
		"elsewhere). Changes at once." },
#ifdef HALO_CONSOLE_PARTICLE_TICKS
	{ "display.particle_ticks", _config_boolean, "true", "HALO_PARTICLE_TICKS", _environment_value, _platform_all,
#else
	{ "display.particle_ticks", _config_boolean, "false", "HALO_PARTICLE_TICKS", _environment_value, _platform_all,
#endif
		"Move the particles that are not attached to an object (sparks, casings,\n"
		"debris) once a 30 Hz tick, as on the Xbox, and draw them between their\n"
		"ticks: two in three of their collision tests spared at 60 frames a\n"
		"second, more at 120. false moves them at every frame drawn, smooth at\n"
		"high refresh rates: the desktop's default; the consoles' is true.\n"
		"Takes effect at the next map." },
#ifdef HALO_CONSOLE_LIGHT_LIMITS
	{ "display.dynamic_light_limit", _config_integer, "8", "HALO_DYNAMIC_LIGHT_LIMIT", _environment_value, _platform_all,
#else
	{ "display.dynamic_light_limit", _config_integer, "0", "HALO_DYNAMIC_LIGHT_LIMIT", _environment_value, _platform_all,
#endif
		"The most dynamic lights (muzzle flashes, plasma, explosions) that light\n"
		"the level at once: the biggest on the screen keep their light on the\n"
		"walls and floor, the rest light only the objects near them. 0 for no\n"
		"limit, as on the Xbox (each redraws the level it reaches twice: a\n"
		"firefight of many is the most of a busy frame's GPU time): the\n"
		"desktop's default; the consoles' is 8. Changes at once." },
#ifdef HALO_CONSOLE_LIGHT_LIMITS
	{ "display.specular_light_limit", _config_integer, "2", "HALO_SPECULAR_LIGHT_LIMIT", _environment_value, _platform_all,
#else
	{ "display.specular_light_limit", _config_integer, "0", "HALO_SPECULAR_LIGHT_LIMIT", _environment_value, _platform_all,
#endif
		"Of those, the most that add their specular highlights (the shine on\n"
		"metal and wet floors): the biggest on the screen, the first-person\n"
		"weapon's first. The others still light the level, without the shine.\n"
		"0 for no limit, as on the Xbox (a near light's highlights cover most\n"
		"of the screen: the costliest pass of a firefight): the desktop's\n"
		"default; the consoles' is 2. Changes at once." },
	{ "display.delta_profile", _config_boolean, "true", "HALO_DELTA_PROFILE", _environment_value, _platform_all,
		"Show Delta Profile in the menus and Online Games." },
	{ "display.full_model_detail", _config_boolean, "false", "HALO_FULL_MODEL_DETAIL", _environment_value,
		_platform_all,
		"Draw every model at full detail at any distance." },
	{ "display.loading_screen", _config_boolean, "true", "HALO_LOADING_SCREEN", _environment_value,
		_platform_all,
		"Keep the original loading screen up for a while when a level loads,\n"
		"as loading from the Xbox's disc did, for the times below; false loads\n"
		"every level as fast as it can." },
	{ "display.loading_screen_campaign_seconds", _config_real, "0.0", "HALO_LOADING_SCREEN_CAMPAIGN_SECONDS",
		_environment_value, _platform_all,
		"The least seconds the loading screen stays up when a campaign level\n"
		"loads on this machine alone, split screen co-op too (up to 30); 0 for\n"
		"no wait. A longer load shows for as long as it takes." },
	{ "display.loading_screen_multiplayer_seconds", _config_real, "0.0", "HALO_LOADING_SCREEN_MULTIPLAYER_SECONDS",
		_environment_value, _platform_all,
		"The same for every other game: split screen multiplayer, system link,\n"
		"online and network co-op, up to 5: the network waits while the\n"
		"loading screen is held." },
	{ "display.profile_names", _config_boolean, "true", "HALO_PROFILE_NAMES", _environment_value, _platform_all,
		"Show players by their shared Delta profile name in Delta games." },
	{ "display.shield_look", _config_string, "\"classic\"", "HALO_SHIELD_LOOK", _environment_value, _platform_all,
		"\"classic\" keeps the map's shields. \"classic_with_sprinkles\" (Enhanced)\n"
		"adds a flare, electrical arcs and a recharge animation to stock player\n"
		"shields. In multiplayer the host controls network.allow_shield_look." },

	{ "game.campaign_armor_color", _config_boolean, "true", "HALO_CAMPAIGN_ARMOR_COLOR", _environment_value,
		_platform_all,
		"Wear your profile's armor color in the campaign too. false keeps the\n"
		"Master Chief's own green, as the Xbox's campaign does. Network co-op\n"
		"always uses the players' colors, which tell them apart. Counts from the\n"
		"next level or respawn." },
	{ "game.defaults_answered", _config_integer, "0", "HALO_DEFAULTS_ANSWERED", _environment_value, _platform_all,
		"Set by the game after it asks about changed defaults. Do not edit." },
	{ "game.bomb_arm_time", _config_real, "1.0", "HALO_BOMB_ARM_TIME", _environment_value, _platform_all,
		"In a Bomb or Grifball game you host, the seconds the bomb arms once it\n"
		"is planted in the enemy goal (up to 10): a defender who reaches it in\n"
		"that time saves it (it resets, no score); else it goes off and scores.\n"
		"0: it scores the moment it is planted." },
	{ "game.bomb_open_pitch_carrier_health", _config_integer, "0", "HALO_BOMB_OPEN_PITCH_CARRIER_HEALTH",
		_environment_value, _platform_all,
		"The bomb carrier's health in a Grifball: Open Pitch game you host, in\n"
		"percent of everyone's (10 to 400). 0: the game type's own, 400 (with\n"
		"the resistance's 400, it lives through one melee blow, not two)." },
	{ "game.bomb_open_pitch_carrier_resistance", _config_integer, "0",
		"HALO_BOMB_OPEN_PITCH_CARRIER_RESISTANCE", _environment_value, _platform_all,
		"The bomb carrier's damage resistance in a Grifball: Open Pitch game you\n"
		"host, in percent (25 to 400; 150 takes two thirds of the damage). 0: the\n"
		"game type's own, 400." },
	{ "game.bomb_open_pitch_carrier_shields", _config_string, "\"none\"", "HALO_BOMB_OPEN_PITCH_CARRIER_SHIELDS",
		_environment_value, _platform_all,
		"The bomb carrier's shields in a Grifball: Open Pitch game you host:\n"
		"\"none\" (everyone's: none), \"normal\" or \"overshield\"." },
	{ "game.bomb_open_pitch_fumble", _config_boolean, "true", "HALO_BOMB_OPEN_PITCH_FUMBLE", _environment_value,
		_platform_all,
		"true: in a Grifball: Open Pitch game you host, a melee blow that doesn't\n"
		"kill the bomb carrier knocks the bomb out of their hands." },
	{ "game.bomb_open_pitch_speed", _config_integer, "0", "HALO_BOMB_OPEN_PITCH_SPEED", _environment_value,
		_platform_all,
		"Everyone's speed in a Grifball: Open Pitch game you host, in percent\n"
		"(50 to 200; the carrier's 115% on top stops at 200). 0: the game\n"
		"type's own, 175." },
	{ "game.bomb_spawns", _config_string, "\"\"", "HALO_BOMB_SPAWNS", _environment_value, _platform_all,
		"Where a Bomb or Grifball game you host puts the bomb on a map, for maps\n"
		"whose spot halfway between the goals plays badly: \"<map> <x> <y> [<z>]\"\n"
		"(the map as a playlist names it: bloodgulch, timberland@ce), entries\n"
		"separated by commas. The bomb rests on the first ground under the point\n"
		"(from a little over its height, when given). A map not named has the\n"
		"game's own spot: Blood Gulch's halfway between its teleporters' exits,\n"
		"any other map's halfway between the goals." },
	{ "game.bomb_flag_spawns", _config_boolean, "true", "HALO_BOMB_FLAG_SPAWNS", _environment_value, _platform_all, /* AE hook */
		"In a Bomb game you host (not melee only): the bomb spawns at one team's\n"
		"flag and that team attacks (the other can't pick it up); the teams swap\n"
		"each round, red first. false: the bomb halfway between the goals,\n"
		"anyone's (game.bomb_spawns)." },
	{ "game.bomb_defuse_time", _config_real, "3.0", "HALO_BOMB_DEFUSE_TIME", _environment_value, _platform_all, /* AE hook */
		"In a Bomb game you host (not melee only), the seconds a defender stands\n"
		"on the planted bomb to save it; leaving it, or dying, starts it over.\n"
		"0: a touch saves it." },
	{ "game.bomb_fuse_time", _config_real, "5.0", "HALO_BOMB_FUSE_TIME", _environment_value, _platform_all, /* AE hook */
		"In a Bomb game you host (not melee only), the seconds the planted bomb\n"
		"takes to go off and score (up to 10); a melee-only game's is\n"
		"game.bomb_arm_time's." },
	{ "debug.network_test_cache_weapon", _config_integer, "0", "HALO_NETWORK_TEST_CACHE_WEAPON", _environment_value, _platform_all, /* AE hook */
		"An automated test host's gametype names the weapon cache's AE WEAPONS and starts everyone with this\n"
		"weapon id (1-65535, the cache registry's: 22 the grenade launcher) as the primary weapon; 0 none. A test aid." },
	{ "debug.network_test_cache_set", _config_integer, "0", "HALO_NETWORK_TEST_CACHE_SET", _environment_value, _platform_all, /* AE hook */
		"With debug.network_test_cache_weapon: the weapon set the game names (0 casual, 1 comp, 2 BTB)." },
	{ "debug.player_model", _config_integer, "0", "HALO_PLAYER_MODEL", _environment_value, _platform_all, /* AE hook */
		"A test aid: the PLAYER MODEL (a biped pack's slot, 1-4) of every game this machine hosts or plays offline,\n"
		"whatever its gametype names; 0 the gametype's own." },
	{ "debug.network_test_grenade_types", _config_integer, "0", "HALO_NETWORK_TEST_GRENADE_TYPES", _environment_value, _platform_all, /* AE hook */
		"An automated test host's gametype's AE grenade types (a mask: 1 the EMP),\n"
		"held as a saved gametype holds them; 0 none." },
	{ "game.grenade_types", _config_integer, "0", "HALO_GRENADE_TYPES", _environment_value, _platform_all, /* AE hook */
		"A test override: the AE grenade types of every game you host (a mask: 1\n"
		"the EMP, 2 the SMOKE, ...), written into its gametype so the clients\n"
		"play them too; 0 the gametype's. A client never reads it (a build without\n"
		"the weapon cache stores no grenade types: there every machine sets it)." },
	{ "debug.grenade_test", _config_integer, "0", "HALO_GRENADE_TEST", _environment_value, _platform_all, /* AE hook */
		"A test aid: at this second of a game with AE grenade types, player 1\n"
		"gets the most of each type, and a second later an EMP goes off at the\n"
		"vehicle nearest player 1; 0 never." },
	{ "debug.grenade_test_me", _config_integer, "0", "HALO_GRENADE_TEST_ME", _environment_value, _platform_all, /* AE hook */
		"A test aid: set to N in a game with the EMP, an EMP thrown by nobody\n"
		"goes off at player 1 N seconds later (player 1 is scrambled); set it\n"
		"again to another value for another; 0 none." },
	{ "debug.weapon_set", _config_string, "\"auto\"", "HALO_AE_WEAPON_SET", _environment_value, _platform_all, /* AE hook */
		"Weapon spawners (ae_spawners.h): the weapon set the map's weapon spots spawn from:\n"
		"\"auto\" (the gametype's AE WEAPONS set), \"casual\", \"comp\", \"btb\" or \"off\" (CE's\n"
		"items as before). A test setting: the gametype decides in play." },
	{ "debug.spawners", _config_boolean, "false", "HALO_AE_SPAWNERS", _environment_set_is_true, _platform_all, /* AE hook */
		"The weapon spawners' dev view: a chip over each spawner (class, tier, its state:\n"
		"READY, a countdown, RED) and its weapon. The host only." },
	{ "debug.spawner_holo_off", _config_boolean, "false", "HALO_AE_SPAWNER_HOLO_OFF", _environment_set_is_true, _platform_all, /* AE hook */
		"A test aid: hides the weapon spawners' hologram (ae_spawner_holo.h), the outline of a returning weapon\n"
		"that fills as the timer runs. The item timers still run." },
	{ "debug.grenade_stand_in", _config_boolean, "false", "HALO_GRENADE_STAND_IN", _environment_set_is_true, _platform_all, /* AE hook */
		"A test aid: without the grenade pack, an AE grenade type plays with the\n"
		"map's frag grenade's tags (its effects run; it looks and throws as a frag)." },
	{ "debug.mcc_convert_threads", _config_integer, "-1", "HALO_MCC_CONVERT_THREADS", _environment_value, _platform_all, /* AE hook */
		"Worker threads that convert an MCC map's Ogg Vorbis sounds while it\n"
		"loads, beside the loading thread: 0 none (all on the loading thread); N\n"
		"workers (at most 8); -1 as many as the processor leaves, up to 4 (two\n"
		"processors kept for the game, so none on one or two). The sounds are the\n"
		"same bytes either way." },
	{ "debug.mcc_convert_digest", _config_boolean, "false", "HALO_MCC_CONVERT_DIGEST", _environment_set_is_true, _platform_all, /* AE hook */
		"A test aid: after an MCC map's sounds are converted, debug.txt gets a CRC\n"
		"of them, to compare a load with debug.mcc_convert_threads against one\n"
		"without." },
	{ "game.bomb_snd", _config_boolean, "false", "HALO_BOMB_SND", _environment_value, _platform_all, /* AE hook */
		"A test override: SEARCH AND DESTROY in any Bomb game you host (not\n"
		"melee only, with game.bomb_flag_spawns), as the AE SND gametype plays\n"
		"it without this row: one life a round; a round goes to the attackers\n"
		"when the bomb goes off or every defender is dead, to the defenders when\n"
		"it is defused, every attacker is dead before the plant, or the time\n"
		"runs out with none planted. A round won is a point." },
	{ "game.smoke_grenade", _config_boolean, "false", "HALO_SMOKE_GRENADE", _environment_value, _platform_all, /* AE hook */
		"A test override: the plasma grenade is the AE smoke grenade in any\n"
		"game you host (the pack ae_smoke is needed): a cloud that blocks the\n"
		"bots' sight for 10 seconds, thinning out over 3 more. SEARCH AND\n"
		"DESTROY has it without this row." },
	{ "game.bomb_snd_drop", _config_boolean, "false", "HALO_BOMB_SND_DROP", _environment_value, _platform_all, /* AE hook */
		"A test override: BOMB DROP in any SEARCH AND DESTROY game you host, as\n"
		"the gametype's BOMB DROP row turns it on: the carrier drops the bomb at\n"
		"their feet by holding the action button with nothing in reach." },
	{ "game.zone_look", _config_string, "\"a\"", "HALO_ZONE_LOOK", _environment_value, _platform_all, /* AE hook */
		"How the round modes' danger zone's edge is drawn: \"a\" the energy wall\n"
		"(a violet band 10 world units tall), \"b\" the light curtain (5 units, a\n"
		"light foot and ribs). The DEV MODE command zone look a|b sets it for\n"
		"one run." },
	{ "game.bomb_snd_round_time", _config_real, "150.0", "HALO_BOMB_SND_ROUND_TIME", _environment_value, _platform_all, /* AE hook */
		"SEARCH AND DESTROY: the seconds a round lasts before the bomb is\n"
		"planted (the defenders win it when they run out)." },
	{ "game.bomb_snd_fuse_time", _config_real, "45.0", "HALO_BOMB_SND_FUSE_TIME", _environment_value, _platform_all, /* AE hook */
		"SEARCH AND DESTROY: the seconds the planted bomb takes to go off (up to\n"
		"120)." },
	{ "game.bomb_snd_defuse_time", _config_real, "5.0", "HALO_BOMB_SND_DEFUSE_TIME", _environment_value, _platform_all, /* AE hook */
		"SEARCH AND DESTROY: the seconds a defender stands on the planted bomb\n"
		"to defuse it." },
	{ "game.bomb_snd_countdown", _config_real, "6.0", "HALO_BOMB_SND_COUNTDOWN", _environment_value, _platform_all, /* AE hook */
		"SEARCH AND DESTROY with the gametype's PRE-GAME COUNTDOWN on: the\n"
		"seconds of every round's countdown (the first round's too), the\n"
		"players frozen (strategy time). Other Bomb games count down 3." },
	{ "game.bomb_snd_round_switch", _config_integer, "3", "HALO_BOMB_SND_ROUND_SWITCH", _environment_value, _platform_all, /* AE hook */
		"SEARCH AND DESTROY: the teams swap sides (attack, defend) every this\n"
		"many rounds, red attacking first. AE BOMB without\n"
		"it swaps every round." },
	{ "game.bomb_snd_plant_time", _config_real, "5.0", "HALO_BOMB_SND_PLANT_TIME", _environment_value, _platform_all, /* AE hook */
		"SEARCH AND DESTROY: the seconds the carrier stands in the enemy goal to\n"
		"plant the bomb (the gametype's arm time otherwise). 0: the gametype's." },
	{ "game.bomb_snd_rounds_to_win", _config_integer, "4", "HALO_BOMB_SND_ROUNDS_TO_WIN", _environment_value, _platform_all, /* AE hook */
		"SEARCH AND DESTROY: the rounds a team wins the game with. 0: the\n"
		"gametype's score to win." },
	{ "game.pack_menus", _config_string, "\"\"", "HALO_PACK_MENUS", _environment_value, _platform_all | _platform_xbox,
		"Play with a map pack's own menus, by the pack's folder name: \"cex\" uses\n"
		"maps_cex/ui.map (Halo CE+'s) in place of the game's; \"\" (the default)\n"
		"keeps the game's. Takes effect after a restart." },
	{ "game.start_with_one_player", _config_boolean, "false", "HALO_START_WITH_ONE_PLAYER", _environment_value,
		_platform_all | _platform_xbox,
		"Let a game you host start with only you. Others can join in progress." },
	{ "game.overlay_menu", _config_boolean, "true", "HALO_OVERLAY_MENU", _environment_value, _platform_all,
		"Holding L and R and pressing the d-pad's down opens the game's overlay\n"
		"menu, and closes it, as | does on the keyboard: cheats, the game's\n"
		"speed, the HUD, the camera and the renderer's switches, in a panel at\n"
		"the left of the screen (on Android also three or four fingers on the\n"
		"screen together). While it is open the game gets no input; it is not\n"
		"paused.\n"
		"false: neither the buttons nor | open it." },

	{ "paths.data", _config_string, "\"\"", "HALO_DATA_ROOT", _environment_value, _platform_desktop,
		"The folder holding the maps folder; empty for the working folder and\n"
		"its assets folder. Use single quotes for Windows paths: 'C:\\Games\\Halo'." },
	{ "paths.saves", _config_string, "\"\"", "HALO_SAVE_ROOT", _environment_value, _platform_desktop,
		"Where saved games and profiles go; empty for the usual place\n"
		"(~/.local/share/halo-linux, or %APPDATA%\\halo on Windows)." },
	{ "paths.custom_edition", _config_string, "\"\"", "HALO_CUSTOM_EDITION_ROOT", _environment_value, _platform_desktop,
		"The Halo Custom Edition folder containing maps. OpenCE checks it after\n"
		"custom_maps for maps, bitmaps.map, sounds.map and loc.map. Leave empty\n"
		"for automatic discovery, including MCC resources (game.custom_edition_discovery).\n"
		"A path overrides both searches. Use single quotes for Windows paths,\n"
		"for example 'D:\\Games\\Halo Custom Edition'." },
	{ "paths.logs", _config_string, "\"\"", "HALO_LOG_ROOT", _environment_value, _platform_desktop,
		"Where the logs go (debug.txt, halo.log and crash reports waiting to be\n"
		"sent); empty for the data folder itself, beside maps (Arena Evolved)." },
	{ "paths.cache", _config_string, "\"\"", "HALO_CACHE_ROOT", _environment_value, _platform_desktop,
		"Where the game keeps its cache; empty for cache/ in the save folder." },
	{ "paths.custom_maps", _config_string, "\"\"", "HALO_CUSTOM_MAPS_ROOT", _environment_value, _platform_desktop,
		"The custom_maps folder (Custom Edition maps, and their bitmaps.map,\n"
		"sounds.map and loc.map); empty for the one in the data folder." },

	{ "network.address", _config_string, "\"\"", "HALO_NET_ADDRESS", _environment_value, _platform_all,
		"This machine's IPv4 address for system link; empty chooses one." },
	{ "network.broadcast", _config_string, "\"\"", "HALO_NET_BROADCAST", _environment_value, _platform_all,
		"IPv4 addresses for system link announcements, separated by commas\n"
		"(for VPNs); empty for the local network." },
	{ "network.online", _config_boolean, "true", "HALO_NET_ONLINE", _environment_value, _platform_all,
		"Host and join games over the internet by invite links. false: local\n"
		"network only." },
	{ "network.join_from_clipboard", _config_string, "\"never\"", "HALO_NET_JOIN_FROM_CLIPBOARD", _environment_value,
		_platform_all,
		"An invite link on the clipboard when the game comes to the front:\n"
		"\"ask\", \"always\" (join it) or \"never\"." },
	{ "network.delta_list", _config_string, "\"https://stats.chupathingy.org\"", "HALO_NET_DELTA_LIST",
		_environment_value, _platform_all,
		"Where Delta's signed table of network versions comes from (and, if it\n"
		"gives none, GitHub). Empty fetches nothing: the built-in versions play." },
	{ "network.delta", _config_boolean, "false", "HALO_NET_DELTA", _environment_value, _platform_all, /* AE hook */
		"Off: this build's own Delta Peer (delta_peer_game.c) holds UDP 5160, so this\n"
		"second Delta channel stays unbound.\n"
		"Joining a host that speaks Delta (the open network spec's), tell it\n"
		"this machine's platform, so it keeps the game to this machine's limits.\n"
		"The game plays the same either way." },
	{ "network.map_downloads", _config_string, "\"ask\"", "HALO_NET_MAP_DOWNLOADS", _environment_value,
		_platform_all,
		"Download a missing Custom Edition map from the community repositories:\n"
		"\"ask\", \"always\" or \"never\"." },
	{ "network.tunnel_port", _config_integer, "0", "HALO_NET_TUNNEL_PORT", _environment_value, _platform_all,
		"The UDP port internet play uses, joining and hosting, from the start;\n"
		"0 picks one each run, and a game this machine hosts moves to\n"
		"network.host_port. A fixed one can be forwarded on the router." },
	/* (p2p_host_port.h: Chupathingy's hosts take 2302 the same way; the
	consoles keep a random port, as theirs do) */
	{ "network.host_port", _config_integer, HOST_PORT_DEFAULT, "HALO_NET_HOST_PORT", _environment_value, _platform_all,
		"The UDP port a game this machine hosts moves internet play to (with\n"
		"network.tunnel_port 0), or the next free one of the 4 after it: the\n"
		"same every run, so it can be forwarded on the router, and UPnP asks\n"
		"for it at once. 0 keeps the random port." },
	{ "network.client_timeout_seconds", _config_integer, "15", "HALO_NET_CLIENT_TIMEOUT_SECONDS", _environment_value,
		_platform_all,
		"Seconds a host waits for a machine it hears nothing from before it\n"
		"drops it (5 to 300; the stock game's 15). Longer keeps players whose\n"
		"connection stalls (a browser tab in the background) at the cost of\n"
		"frozen players for longer when one really goes." },
	{ "network.clock_slew", _config_boolean, "true", "HALO_NET_CLOCK_SLEW", _environment_value, /* AE hook */
		_platform_all,
		"Client: a game running 3 to 30 ticks behind the host's catches up by\n"
		"running up to 5 percent fast (in proportion to how far behind), instead\n"
		"of staying behind. Never slows the game; over 30 ticks behind it still\n"
		"jumps to the host's time. false: only the jump." },
	{ "network.allow_upnp", _config_boolean, "true", "HALO_NET_ALLOW_UPNP", _environment_value, _platform_all,
		"Let internet play ask the router (UPnP) to forward its port, for\n"
		"networks whose NAT stops connections: when a player joins this\n"
		"machine's game, and when joining a game takes too long. False never\n"
		"asks." },
	{ "network.protocol", _config_string, "\"auto\"", "HALO_NET_PROTOCOL", _environment_value, _platform_all,
		"Talk to other Chupathingy machines: \"auto\" (Delta where it can,\n"
		"OpenCE otherwise), \"opence\" (OpenCE only) or \"delta\" (as \"auto\" for\n"
		"now)." },
	{ "network.chat", _config_string, "\"on\"", "HALO_NET_CHAT", _environment_value, _platform_all,
		"Text chat in games you host: \"on\", \"team\" or \"off\"." },
	{ "network.team_change", _config_string, "\"balanced\"", "HALO_NET_TEAM_CHANGE", _environment_value,
		_platform_all,
		"Team changes in team games you host: \"balanced\", \"allow\" or \"off\"." },
	{ "network.team_change_margin", _config_integer, "1", "HALO_NET_TEAM_CHANGE_MARGIN", _environment_value,
		_platform_all,
		"For \"balanced\": how many more players one team may have, 0 to 16." },
	{ "network.chat_filter", _config_boolean, "true", "HALO_NET_CHAT_FILTER", _environment_value, _platform_all,
		"In games you host, block chat lines with blocked words." },
	{ "network.share_profile", _config_boolean, "false", "HALO_NET_SHARE_PROFILE", _environment_value,
		_platform_all,
		"Show your Chupathingy player ID to other Chupathingy players over\n"
		"Delta." },
	{ "network.platform_limits", _config_string, "\"on\"", "HALO_NET_PLATFORM_LIMITS", _environment_value,
		_platform_all,
		"Delta hosts keep games to this platform's player limit: \"on\" or \"off\"." },
	{ "network.host_platform_limits", _config_boolean, "true", "HALO_NET_HOST_PLATFORM_LIMITS", _environment_value,
		_platform_all,
		"Games you host keep to their Delta players' platform limits. false is\n"
		"for testing." },
	{ "network.ipv6", _config_boolean, "false", "HALO_NET_IPV6", _environment_value, _platform_all, /* AE hook */
		"Also connect internet play over IPv6, where this machine has a global\n"
		"IPv6 address: IPv6 has no NAT, so it connects machines whose carrier\n"
		"NATs (CGNAT) stop IPv4 connections. Both machines need it on. Off by\n"
		"default in Arena Evolved: in games you host, a player banned over IPv4\n"
		"could come back over IPv6, and an IPv6 ban covers one /64 only. False\n"
		"uses IPv4 alone. Read at start." },
	{ "network.public_lobby", _config_boolean, "true", "HALO_NET_PUBLIC_LOBBY", _environment_value, _platform_all,
		"The server browser: public games are listed through the signalling\n"
		"brokers, and Join Game > Server Browser shows them. False lists no\n"
		"game of this machine's and shows none." },
	{ "network.party_service", _config_string, "\"\"", "HALO_NET_PARTY_SERVICE", _environment_value, _platform_all, /* AE hook */
		"Arena Evolved: the online party and QUICK PLAY service's address (for\n"
		"example https://master.arenaevolved.com/party). Empty: no online party\n"
		"and no QUICK PLAY; the rest of multiplayer works as before. The service\n"
		"gets this PC's friend code and party key, profile name, game version,\n"
		"split-screen players, what it does in the party, and for QUICK PLAY its\n"
		"pings to AE servers, the last server played and the invite of a game the\n"
		"party leader hosts. It sees the connection's address (kept only as a\n"
		"keyed code for a few minutes, for rate limits) and shows no address to\n"
		"other players." },
	{ "network.steam_friends", _config_boolean, "false", "HALO_NET_STEAM_FRIENDS", _environment_value, _platform_all, /* AE hook */
		"Arena Evolved: STEAM FRIENDS, not available yet. The online party service\n"
		"takes no Steam ids until Steam sign-in is built, so this setting does\n"
		"nothing outside DEV tests. Needs network.party_service." },
	{ "network.browser_pings", _config_boolean, "true", "HALO_NET_BROWSER_PINGS", _environment_value, /* AE hook */
		_platform_all,
		"Arena Evolved (DamnationCE's): the Server Browser times each public\n"
		"game's ping and shows it, coloured. Timing it makes the same\n"
		"connection a join makes, so each listed host sees this machine's\n"
		"address. False (Settings > Network SERVER PINGS) contacts no host until\n"
		"you join one." },
	{ "network.rejoin_after_drop", _config_boolean, "true", "HALO_NET_REJOIN_AFTER_DROP", _environment_value, /* AE hook */
		_platform_all,
		"Arena Evolved (rc6): when your connection to a server or host drops in a\n"
		"game with no reason from it (no kick, ban or restart), the game joins it\n"
		"again by itself: up to 3 tries in 30 seconds, back into the game in\n"
		"progress, then the lost-connection error. False shows the error at once\n"
		"(Settings > Online REJOIN AFTER A DROP)." },
	{ "network.ping_games", _config_boolean, "false", "HALO_NET_PING_GAMES", _environment_value, _platform_all, /* AE hook */
		"Online Games pings the listed games whose hosts answer pings, before\n"
		"joining (the host sees this machine's public address, as when\n"
		"joining). False (Arena Evolved's default: an opt-in, as SERVER PINGS):\n"
		"no pings; the games' estimated pings (~) only." },
	{ "network.advertise_version", _config_integer, "0", "HALO_NET_ADVERTISE_VERSION", _environment_value, /* AE hook */
		_platform_all,
		"When you host: the network version your game says it is of. 0: this\n"
		"build's. Builds from before this setting join only a host of their own\n"
		"version: an older one this build plays with (43) lets that version's\n"
		"players join, and turns away those of this version; this build and\n"
		"later ones join either. An MCC map's game says 44 at least." },
	{ "debug.net_join_version", _config_integer, "0", "HALO_NET_JOIN_VERSION", _environment_value, _platform_all, /* AE hook */
		"Testing: the network version a join request says (0: the host's, when it is older and this build plays\n"
		"with it, else this build's)." },
	{ "network.host_public", _config_boolean, "true", "HALO_NET_HOST_PUBLIC", _environment_value, _platform_all,
		"Whether a new game of Create Game > Internet starts as PUBLIC (listed\n"
		"in everyone's server browser: anyone can see and join it) or, false,\n"
		"PRIVATE (only players with its invite link can join). Server Setup's\n"
		"LISTING changes it for each game." },
	{ "network.voice_lobby", _config_boolean, "true", "HALO_NET_VOICE_LOBBY", _environment_value, _platform_all,
		"Hosting: voice chat in the lobby, before and after a game, where every\n"
		"player hears every other." },
	{ "network.voice_mode", _config_string, "\"team_global_enemy_proximity\"", "HALO_NET_VOICE_MODE",
		_environment_value, _platform_all,
		"Hosting: voice chat in a game: \"off\"; \"team_proximity\" (teammates\n"
		"near); \"team_enemy_proximity\" (anyone near); \"team_global\" (all\n"
		"teammates); or \"team_global_enemy_proximity\" (all teammates, and\n"
		"enemies near). A game without teams has only enemies; co-op only\n"
		"teammates." },
	{ "network.voice_kbps", _config_integer, "24", "HALO_NET_VOICE_KBPS", _environment_value, _platform_all,
		"Hosting: the voices' quality, in the lobby and in a game, in kilobits a\n"
		"second (8 to 64)." },
	{ "network.voice_proximity", _config_real, "15.0", "HALO_NET_VOICE_PROXIMITY", _environment_value,
		_platform_all,
		"Hosting: how near (world units: 1 is about 3 metres) a player must be\n"
		"to be heard by proximity voice chat (5 to 100)." },
	{ "network.text_chat", _config_string, "\"on\"", "HALO_NET_TEXT_CHAT", _environment_value, _platform_all,
		"Hosting: the text chat: \"on\" (links in lines are refused), \"links\"\n"
		"(links allowed) or \"off\", in either case, in every game you host:\n"
		"public, private, LAN, or a dedicated server's." },
	{ "network.marks", _config_boolean, "true", "HALO_NET_MARKS", _environment_value, _platform_all, /* AE hook */
		"Hosting: players can mark and call on the wheel in games you host.\n"
		"Off, nobody's marks are made or shown." },
	{ "network.record_replays", _config_boolean, "false", "HALO_NET_RECORD_REPLAYS", _environment_value, _platform_all, /* AE hook */
		"RECORD GAMES: off by default. On, each network game this machine hosts (a\n"
		"dedicated server's too) is recorded to the replays folder of the save\n"
		"root: what a client that sees every player is sent, for the Theater to\n"
		"play. Off records nothing. Read at a game's first tick; campaigns are not\n"
		"recorded." },
	{ "network.replay_hints", _config_boolean, "true", "HALO_NET_REPLAY_HINTS", _environment_value,
		_platform_all,
		"Watching a replay: the bars of the buttons and of the camera's controls\n"
		"over the seek bar. The replay's pause menu turns them on and off (the\n"
		"north button: Y, the Switch's X, the PS5's triangle)." },
	{ "network.full_detail_to_clients", _config_boolean, "false", "HALO_NET_FULL_DETAIL_TO_CLIENTS",
		_environment_value, _platform_all,
		"Hosting: send every client every player every tick (not those far\n"
		"from its own, or out of their sight, less often) and every damage\n"
		"event (not only those near its players), so that a client's replay\n"
		"holds all of the game. More to send: a client's download grows with\n"
		"the players. Read each tick." },
	{ "network.replays_kept", _config_integer, "30", "HALO_NET_REPLAYS_KEPT", _environment_value, _platform_all, /* AE hook */
		"How many recordings the replays folder keeps (1 to 500): the oldest of\n"
		"its own recordings are removed as a new one starts; other files are left.\n"
		"A recording marked KEPT (DEV MODE: replay keep <n>) is never removed." },
	{ "network.replays_budget_mb", _config_integer, "2000", "HALO_NET_REPLAYS_BUDGET_MB", _environment_value, _platform_all, /* AE hook */
		"The replays folder's size in megabytes (100 to 100000): the oldest\n"
		"recordings are removed to stay under it, and a recording that grows past it\n"
		"stops there. No recording starts, and one stops, with under 1024 MB free." },
	{ "network.votekick", _config_boolean, "true", "HALO_NET_VOTEKICK", _environment_value, _platform_all,
		"Hosting: let the players vote to kick a player (the scoreboard's\n"
		"right-click, or the console's votekick; F1 or the D-pad's left votes\n"
		"yes, F2 or its right no). The yes votes needed are\n"
		"network.votekick_threshold's, counted once per address, and more yes\n"
		"than no." },
	{ "network.votekick_threshold", _config_string, "\"dynamic\"", "HALO_NET_VOTEKICK_THRESHOLD", _environment_value,
		_platform_all,
		"Hosting: the yes votes a vote (to kick, to end the game) needs, of the\n"
		"players who may vote: \"dynamic\", scaled with the players (more than\n"
		"half up to 8, 40% up to 32, 30% beyond); \"static\",\n"
		"network.votekick_percent of them. At least 2 either way." },
	{ "network.votekick_percent", _config_integer, "50", "HALO_NET_VOTEKICK_PERCENT", _environment_value,
		_platform_all,
		"Hosting: with network.votekick_threshold \"static\", the percentage of\n"
		"the players who may vote whose yes passes a vote (1 to 100, rounded\n"
		"up; a kick's never more than those who can vote)." },
	{ "network.vote_end_game", _config_boolean, "true", "HALO_NET_VOTE_END_GAME", _environment_value, _platform_all,
		"Hosting: let the players vote to end the game (\"!endgame\" in the chat;\n"
		"F1 votes yes, F2 no), counted as a vote to kick. The game ends with its\n"
		"scores, as sv_end_game ends it." },
	{ "network.one_team_ends_game", _config_boolean, "true", "HALO_NET_ONE_TEAM_ENDS_GAME", _environment_value,
		_platform_all,
		"Hosting: a team game ends as soon as only one team's players are in it\n"
		"(the Xbox game's rule): one that starts before the other team's players\n"
		"have loaded, or that they leave. false: it goes on to its score or time\n"
		"limit; a team out of lives still ends it. A dedicated server goes by\n"
		"server.one_team_ends_game." },
	{ "network.votekick_minutes", _config_integer, "5", "HALO_NET_VOTEKICK_MINUTES", _environment_value,
		_platform_all,
		"Hosting: the minutes a player must have played on this server to start\n"
		"a vote to kick (0 to 60); to vote, 2 minutes or this, the less." },
	{ "network.votekick_ban_minutes", _config_integer, "30", "HALO_NET_VOTEKICK_BAN_MINUTES", _environment_value,
		_platform_all,
		"Hosting: the minutes a player kicked by a vote cannot join again (1 to\n"
		"1440)." },
	{ "network.map_share", _config_boolean, "true", "HALO_NET_MAP_SHARE", _environment_value, _platform_all,
		"Hosting: send a player who joins without the game's Custom Edition map\n"
		"the map (from maps_ce or custom_maps), and the resource maps it needs\n"
		"that the player lacks (bitmaps.map, sounds.map, loc.map), from\n"
		"custom_maps or Custom Edition. MCC's own files are never sent. The\n"
		"game's other players help (network.map_seed). For MCC maps, joiners\n"
		"must supply matching base resources." },
	{ "network.map_share_upload", _config_integer, DEFAULT_MAP_SHARE_UPLOAD, "HALO_NET_MAP_SHARE_UPLOAD", _environment_value,
		_platform_all,
		"Hosting: the most kilobytes a second the host sends of maps (16 to\n"
		"256000: 250 MB/s), so that the game's own traffic keeps the rest of the\n"
		"upload (10240 on a dedicated server, 4096 in a game hosted at home)." },
	{ "network.map_share_lan_upload", _config_integer, "16384", "HALO_NET_MAP_SHARE_LAN_UPLOAD", _environment_value, /* AE hook */
		_platform_all,
		"Hosting a game whose players are all on the local network: the most\n"
		"kilobytes a second the host sends of maps (16 to 20480), when more\n"
		"than network.map_share_upload (which a game with a player on the\n"
		"internet keeps)." },
	{ "network.map_seed", _config_boolean, "true", "HALO_NET_MAP_SEED", _environment_value, _platform_all,
		"Playing in another's game: help send its map to players who join\n"
		"without it, as a torrent's peers do (the pieces this machine has, at\n"
		"most network.map_seed_upload)." },
	{ "network.map_seed_upload", _config_integer, "1024", "HALO_NET_MAP_SEED_UPLOAD", _environment_value,
		_platform_all,
		"Playing in another's game: the most kilobytes a second this machine\n"
		"sends of maps to other players (16 to 10240: 10 MB/s)." },
	{ "network.map_upload_in_game", _config_integer, "25", "HALO_NET_MAP_UPLOAD_IN_GAME", _environment_value,
		_platform_all,
		"While a game is being played on this machine, the part of\n"
		"network.map_share_upload and network.map_seed_upload that map uploads\n"
		"take, in percent (10 to 100), so that the game's own traffic comes\n"
		"first; in the lobby and after a game, the whole of it." },
	{ "network.map_download", _config_boolean, "true", "HALO_NET_MAP_DOWNLOAD", _environment_value, _platform_all,
		"Joining a game on a map this machine does not have: get it from its\n"
		"host (and the resource maps it needs), if the host shares it\n"
		"(network.map_share), with no question; in the lobby the host's other\n"
		"maps follow, up to network.map_download_limit. false: nothing is\n"
		"downloaded, and a game on a map you lack is left, saying which map." },
	{ "game.community_maps_online", _config_boolean, "true", "HALO_COMMUNITY_MAPS_ONLINE", _environment_value, _platform_all,
		"Refresh Community Maps using FractumSeraph's signed index on GitHub,\n"
		"its HaloMaps archive and previews, and the HaloNet (HAC2) map list.\n"
		"The server browser, lobbies and map votes can fetch Custom Edition\n"
		"previews even for maps you haven't installed.\n"
		"Online, you can also choose Community Maps when joining a game\n"
		"if the host offers a map matching a signed listing.\n"
		"Native builds can also try HaloNet and its mirrors for the same version.\n"
		"Off uses installed maps and cached listings and previews." },
	{ "network.map_archive", _config_boolean, "true", "HALO_NET_MAP_ARCHIVE", _environment_value, _platform_all,
		"When joining a game on a Custom Edition map this machine does not\n"
		"have (network.map_download on): look for the host's version of it in\n"
		"FractumSeraph's map archive first and download it from there, asking\n"
		"the host's players only if the archive has not got it\n"
		"(port/linux/src/map_archive.c). Not in the browser build." },
	{ "network.map_share_internet", _config_boolean, "true", "HALO_NET_MAP_SHARE_INTERNET", _environment_value, _platform_all, /* AE hook */
		"Hosting: also send maps to players who are not on the local network\n"
		"(an internet game's). Off, they get no map from this host; players on\n"
		"the local network get them as network.map_share says." },
	{ "network.map_download_internet", _config_boolean, "true", "HALO_NET_MAP_DOWNLOAD_INTERNET", _environment_value, _platform_all, /* AE hook */
		"Joining: also download maps from a host that is not on the local\n"
		"network (an internet game's). Off, only a host on the local network is\n"
		"asked for maps (network.map_download); a game on an internet host's\n"
		"map you lack is then left, saying so." },
	{ "network.map_download_steam", _config_boolean, "true", "HALO_NET_MAP_DOWNLOAD_STEAM", _environment_value, _platform_all, /* AE hook */
		"Joining a server whose games are on Steam Workshop maps this machine does not have: get the maps its\n"
		"table lists (its game first) from Steam, one at a time (the sign-in of Settings > MCC >\n"
		"STEAM ACCOUNT, and MCC's files, are needed), at most 1 GB a server and network.map_download_limit with\n"
		"the host's maps. Needs network.map_download (and network.map_download_internet off the local network).\n"
		"false: nothing is fetched from Steam." },
	{ "network.map_download_limit", _config_integer, "4096", "HALO_NET_MAP_DOWNLOAD_LIMIT", _environment_value, _platform_all, /* AE hook */
		"Joining: the most megabytes of maps taken from one host (0 to 65536)." },
	{ "debug.script_refuse", _config_string, "\"\"", "HALO_SCRIPT_REFUSE", _environment_value, _platform_all, /* AE hook */
		"Testing: the name of one script of the next MCC campaign level the script check refuses, as if its calls were\n"
		"not allowed, so the level's notice of switched off scripts can be staged (DEV MODE's script_refuse).\n"
		"Empty: none." },
	{ "debug.map_share_test", _config_string, "\"\"", "HALO_MAP_SHARE_TEST", _environment_value, _platform_all, /* AE hook */
		"Tests: \"internet\" (the host taken for an internet one; the host's\n"
		"other maps are fetched in the lobby by themselves). A host's:\n"
		"\"lie-size\", \"lie-hash\" (its list is not what it offers), \"lie-map\" (it\n"
		"lists files whose headers are not their names'), \"lobby-map:<seconds>:<map>\"\n"
		"or \"lobby-name:...\" (it moves its lobby to a map of its list that long after\n"
		"the list was hashed, naming it by its level's path or by its plain name),\n"
		"\"no-tag-cache\" (a machine without Custom Edition's maps' memory). Read only in\n"
		"a network test (debug.network_test)." },
	{ "network.coop_score_type", _config_string, "\"competitive\"", "HALO_NET_COOP_SCORE_TYPE", _environment_value,
		_platform_all,
		"How a co-op game's campaign score (game.campaign_score) is kept, split\n"
		"screen and online: \"competitive\" (INDIVIDUAL) gives each player a\n"
		"score of their own, \"cooperative\" (TEAM) adds the players' scores\n"
		"together. SCORING TYPE in co-op's Server Setup > Co-op Options and\n"
		"Settings > Gameplay > Scoring's CO-OP SCORING write it; the host's counts." },
	{ "network.map_share_compress", _config_boolean, "true", "HALO_NET_MAP_SHARE_COMPRESS", _environment_value,
		_platform_all,
		"Compress shared CE and MCC map transfers with zlib when both peers\n"
		"support it, falling back to uncompressed transfers for older builds\n"
		"or incompressible blocks. On-disk map files remain unchanged." },
	{ "network.coop_public", _config_boolean, "false", "HALO_NET_COOP_PUBLIC", _environment_value, _platform_all,
		"Whether an online co-op game (Create Game > Internet, a SINGLEPLAYER\n"
		"map) starts as PUBLIC or, false, PRIVATE: Server Setup's LISTING in\n"
		"co-op, which writes its choice here." },
	{ "network.coop_team_wipe", _config_string, "\"auto\"", "HALO_NET_COOP_TEAM_WIPE", _environment_value,
		_platform_all,
		"When every co-op player dies: \"auto\" reverts the checkpoint in a\n"
		"PRIVATE game and only respawns in a PUBLIC game; \"revert\" or\n"
		"\"respawn\" overrides that choice. A password does not make a PUBLIC\n"
		"game private. Reverting requires a saved checkpoint with the current\n"
		"players and machines; otherwise they respawn without a world reset.\n"
		"TEAM WIPE in Server Setup > Co-op Options writes its choice here." },
	{ "network.coop_friendly_fire", _config_string, "\"on\"", "HALO_NET_COOP_FRIENDLY_FIRE", _environment_value,
		_platform_all,
		"Whether the players of an online co-op game hurt each other: \"off\",\n"
		"\"on\", \"shields_only\" or \"explosives_only\" (FRIENDLY FIRE in\n"
		"co-op's Server Setup > Co-op Options writes its choice here). Their AI\n"
		"allies they hurt as network.coop_ally_friendly_fire says." },
	{ "network.coop_ally_friendly_fire", _config_boolean, "true", "HALO_NET_COOP_ALLY_FRIENDLY_FIRE",
		_environment_value, _platform_all,
		"Whether the players of an online co-op game hurt their AI allies (the\n"
		"Marines, Captain Keyes, the Sentinels while they are allies), as in the\n"
		"campaign; false, the players' weapons, grenades and vehicles do them\n"
		"no harm. ALLY FRIENDLY FIRE in co-op's Server Setup > Co-op Options\n"
		"writes its choice here." },
	{ "network.coop_own_friendly_fire", _config_boolean, "true", "HALO_NET_COOP_OWN_FRIENDLY_FIRE",
		_environment_value, _platform_all,
		"Whether this machine's players hurt, and are hurt by, the other players\n"
		"of an online co-op game: two players hurt each other only if both have\n"
		"it true. FRIENDLY FIRE in that game's pause menu writes its choice\n"
		"here. A player away from the controls for over 70 seconds is hurt by\n"
		"every player, whatever either chose." },
	{ "network.coop_player_collisions", _config_boolean, "true", "HALO_NET_COOP_PLAYER_COLLISIONS", _environment_value,
		_platform_all,
		"Whether the players of an online co-op game bump into each other;\n"
		"false, they walk through each other (the AI's characters they still\n"
		"bump into). PLAYER COLLISIONS in co-op's Server Setup > Co-op Options\n"
		"writes its choice here." },
	{ "network.vehicle_riding", _config_boolean, "false", "HALO_NET_VEHICLE_RIDING", _environment_value, _platform_all,
		"Host: the base setting: players standing on a moving vehicle are\n"
		"carried by it (co-op's options in Server Setup set it). In\n"
		"multiplayer each gametype's VEHICLE RIDING rule overrides it (a\n"
		"gametype without the rule is off), and a dedicated server's co-op\n"
		"entry may with +riding. A map's own choice still wins. Changes count\n"
		"from the next map." },
	{ "network.coop_enemies_mode", _config_string, "\"per_player\"", "HALO_NET_COOP_ENEMIES_MODE", _environment_value,
		_platform_all,
		"Online co-op's extra enemies: \"none\", \"per_player\" (each squad of\n"
		"enemies grows by coop_enemies for each player past the first) or\n"
		"\"multiplier\" (each is coop_enemies_multiplier times as large, for any\n"
		"number of players). EXTRA ENEMIES in co-op's Server Setup > Co-op\n"
		"Options writes its choice here." },
	{ "network.coop_pickups", _config_string, "\"none\"", "HALO_NET_COOP_PICKUPS", _environment_value, _platform_all,
		"Extra campaign weapons, grenades, health kits, overshields and camouflage.\n"
		"Modes: \"none\", \"per_player\" (coop_enemies percent per extra player),\n"
		"or \"multiplier\" (coop_enemies_multiplier times as many), up to 8 times\n"
		"the original pickups. Only safe nearby places receive copies." },
	{ "network.coop_vehicles", _config_string, "\"none\"", "HALO_NET_COOP_VEHICLES", _environment_value, _platform_all,
		"Extra campaign vehicles: \"none\", \"per_player\" or \"multiplier\".\n"
		"After a player clears its unloaded starting place by both bounding\n"
		"radii plus 15 percent, make one more there, up to\n"
		"floor((players - 1) * coop_enemies * 2 / 300) extras, or floor((coop_enemies_multiplier - 1) * 2 / 3) in static mode.\n"
		"The host alone creates them, and waits while the starting place is blocked." },
	{ "network.coop_enemies", _config_integer, "50", "HALO_NET_COOP_ENEMIES", _environment_value, _platform_all,
		"Online co-op's extra enemies per player, a percentage: for each player\n"
		"past the first, each squad of enemies a level places gets this much of\n"
		"itself more (100: as many again; 25 to 200). PER PLAYER in co-op's\n"
		"Server Setup > Co-op Options writes its choice here." },
	{ "network.coop_enemies_multiplier", _config_integer, "2", "HALO_NET_COOP_ENEMIES_MULTIPLIER", _environment_value,
		_platform_all,
		"Online co-op's shared static multiplier (2 to 32). Pickups are capped\n"
		"at 8 times their original count; extra vehicle growth uses two thirds\n"
		"of (multiplier - 1), rounded down. MULTIPLIER in\n"
		"co-op's Server Setup > Co-op Options writes its choice here." },
	{ "network.brokers_file", _config_string, "\"brokers.txt\"",
		"HALO_NET_BROKERS_FILE", _environment_value, _platform_all,
		"The file of MQTT brokers that connect invites, one host:port per line,\n"
		"up to 5. Updates replace brokers.txt, so keep your own under another\n"
		"name." },
	{ "network.public_address", _config_string, "\"\"", "HALO_NET_PUBLIC_ADDRESS", _environment_value,
		_platform_desktop,
		"Hosting: the internet address joiners reach this machine at, as\n"
		"host[:port] (the port: the one forwarded to network.tunnel_port), for a\n"
		"server behind a NAT with one forwarded port; offered first, its name\n"
		"looked up again every 5 minutes. Empty: what STUN and UPnP find." },
	{ "network.join_address", _config_string, "\"\"", "HALO_NET_JOIN_ADDRESS", _environment_value, /* AE hook */
		_platform_desktop,
		"A dedicated server listed on the Arena Evolved master: where players\n"
		"join it, as host[:port] (the port 5150 when left out): the game port\n"
		"(UDP and TCP) as the internet reaches it, which may be another tunnel\n"
		"than network.public_address's (UDP, to network.tunnel_port). Sent with\n"
		"server.master_publish_address; the master probes it over UDP and TCP and\n"
		"serves it as the server's address. Empty: network.public_address's way." },
	{ "network.listings", _config_string, "\"both\"", "HALO_NET_LISTINGS", _environment_value, _platform_all,
		"What the server browser lists: \"both\" (dedicated servers from the\n"
		"master servers first, then the games players host, from the brokers),\n"
		"\"masters\" (the master servers' alone) or \"brokers\" (the brokers'\n"
		"alone)." },
	{ "network.masters_file", _config_string, "\"masters.txt\"", "HALO_NET_MASTERS_FILE", _environment_value,
		_platform_all,
		"The file of the master servers the server browser asks for dedicated\n"
		"servers, beside this file unless a full path: an https:// URL and its\n"
		"key (ed25519:<hex>) on each line, up to 4. None named (no file, or\n"
		"comments alone): the official masters, built in." },
	{ "network.link_share", _config_string, "\"when_needed\"", "HALO_NET_LINK_SHARE", _environment_value,
		_platform_all,
		"When the game shows a server the Discord account linked to it\n"
		"(Settings > Network Setup > Discord Account): \"when_needed\" (a server\n"
		"that asks, to let you in from a VPN), \"always\" or \"never\"." },
	{ "network.browser_source", _config_string, "\"all\"", "HALO_NET_BROWSER_SOURCE", _environment_value,
		_platform_all,
		"The server browser's games: \"all\" (ALL GAMES: the dedicated\n"
		"servers first, then the games players host), \"dedicated\" (the\n"
		"master servers' dedicated servers) or \"players\" (P2P GAMES: games\n"
		"players host). Its top-left tab changes it." },
	{ "network.browser_favourites", _config_string, "\"\"", "HALO_NET_BROWSER_FAVOURITES", _environment_value,
		_platform_all,
		"Favourite servers, saved by the browser as space-separated server ids." },
	{ "network.browser_network", _config_string, "\"all\"", "HALO_NET_BROWSER_NETWORK", _environment_value,
		_platform_all,
		"Whose games the server browser lists: \"all\" (ALL GAMES),\n"
		"\"opence\" (OpenCE's, this build's among them) or \"chupathingy\"\n"
		"(Chupathingy's). Its top-left tab changes it." },
	{ "network.chupathingy_list", _config_boolean, "true", "HALO_NET_CHUPATHINGY_LIST", _environment_value,
		_platform_all,
		"While the server browser is open, read Chupathingy's game list\n"
		"(stats.chupathingy.org) to tell their games apart, their dedicated\n"
		"servers among them. Not in the web build." },
	{ "network.browser_show_empty", _config_boolean, "true", "HALO_NET_BROWSER_SHOW_EMPTY", _environment_value,
		_platform_all,
		"The server browser lists games with no player (its Filters screen)." },
	{ "network.browser_show_full", _config_boolean, "true", "HALO_NET_BROWSER_SHOW_FULL", _environment_value,
		_platform_all,
		"The server browser lists full games (its Filters screen)." },
	{ "network.browser_maps", _config_string, "\"yes\"", "HALO_NET_BROWSER_MAPS", _environment_value, _platform_all,
		"The server browser lists games on maps this machine lacks: \"yes\", \"no\",\n"
		"or \"downloadable\" (those of a Custom Edition map its host shares)." },
	{ "network.browser_gametype", _config_string, "\"any\"", "HALO_NET_BROWSER_GAMETYPE", _environment_value,
		_platform_all,
		"The server browser lists games of one kind only: \"any\", \"ctf\",\n"
		"\"slayer\", \"oddball\", \"king\" or \"race\" (its Filters screen)." },
	{ "network.browser_vanilla_maps", _config_boolean, "true", "HALO_NET_BROWSER_VANILLA_MAPS", _environment_value,
		_platform_all,
		"The server browser lists games on the game's own maps (its Filters\n"
		"screen's VANILLA MAPS)." },
	{ "network.browser_custom_edition_maps", _config_boolean, "true", "HALO_NET_BROWSER_CUSTOM_EDITION_MAPS",
		_environment_value, _platform_all,
		"The server browser lists games on Custom Edition maps (its Filters\n"
		"screen's CUSTOM EDITION MAPS)." },
	{ "network.browser_mcc_maps", _config_boolean, "true", "HALO_NET_BROWSER_MCC_MAPS", _environment_value,
		_platform_all,
		"The server browser lists games on MCC maps (its Filters screen's MCC\n"
		"MAPS)." },
	{ "network.browser_mode", _config_string, "\"all\"", "HALO_NET_BROWSER_MODE", _environment_value, _platform_all,
		"The server browser lists \"all\" games, \"multiplayer\" games or\n"
		"\"campaign\" co-op games alone (its Filters screen's GAME MODE)." },
	{ "network.browser_favorites_only", _config_boolean, "false", "HALO_NET_BROWSER_FAVORITES_ONLY",
		_environment_value, _platform_all,
		"The server browser lists your favorite servers alone (its Filters\n"
		"screen's FAVORITES ONLY)." },
	{ "network.browser_favorites", _config_string, "\"\"", "HALO_NET_BROWSER_FAVORITES", _environment_value,
		_platform_all,
		"The server browser's favorite servers, listed first with a star: their\n"
		"names' letters and digits in lower case, between bars. The browser's\n"
		"FAVORITE button (a controller's left trigger, F on a keyboard) adds\n"
		"the chosen one, or takes it out." },
	{ "network.browser_sort", _config_string, "\"servers\"", "HALO_NET_BROWSER_SORT", _environment_value,
		_platform_all,
		"The server browser's order: \"servers\" (dedicated servers first, then by\n"
		"players; \"dedicated\" is the same), \"players\", \"name\", \"map\", \"type\",\n"
		"\"locked\" (a password's first), \"bots\" (the most first) or \"ping\" (the\n"
		"lowest first, those not timed yet last); \"-\" before one reverses it\n"
		"(\"-players\"). A column title sorts by it, and again the other way." },
	{ "network.stun_servers", _config_string, "\"stun.l.google.com:19302,stun.cloudflare.com:3478\"",
		"HALO_NET_STUN", _environment_value, _platform_all,
		"Public STUN servers that tell this machine its internet address;\n"
		"comma-separated host:port." },
	{ "network.legacy_table_fetch", _config_boolean, "false", "HALO_LEGACY_TABLE_FETCH", _environment_value,
		_platform_all,
		"Fetch ChupathingyCE's signed legacy table (Delta) from network.browser_url\n"
		"(else GitHub) at start and every few hours. Off in Arena Evolved: its\n"
		"own wire has no row in those tables, so they change nothing here." },
	{ "network.tag_share", _config_boolean, "false", "HALO_NET_TAG_SHARE", _environment_value, _platform_all,
		"Experimental, off by default, no menu row. True: a game this machine\n"
		"hosts offers its Tag Injector profile's tags (a multiplayer or co-op\n"
		"profile, Firefight, the randomizer, Forge) to the players who join, and\n"
		"a game joined takes the host's. Both machines need it on. False: no\n"
		"tags are offered or taken: games are hosted with the stock tags,\n"
		"and a game whose host shares tags is left, with a message." },
	{ "network.legacy_table", _config_string, "\"\"", "HALO_LEGACY_TABLE", _environment_value, _platform_all,
		"Testing only: an unsigned legacy table file (docs/delta.md) that sets\n"
		"the OpenCE network versions. Empty for none." },
#ifdef HALO_GAME_BROWSER
	{ "network.browser_url", _config_string, "\"https://halo.milenko.org\"", "HALO_NET_BROWSER", _environment_value,
		_platform_all,
		"The game list server (configure.py --game-browser): hosted games are\n"
		"listed there, and System Link shows its games; empty for none." },
	{ "network.community_services", _config_string, "\"ask\"", "HALO_COMMUNITY_SERVICES", _environment_value, /* AE hook */
		_platform_all,
		"Arena Evolved: the community services the ChupathingyCE team runs at\n"
		"network.browser_url (halo.milenko.org): System Link's list of internet\n"
		"games, LIST HOSTED GAMES, SHARE GAME STATS and SHARE HOSTED STATS (Link\n"
		"Profile and the profile page too). \"yes\" uses them (each of those\n"
		"settings still says whether its part runs); \"no\" never contacts that\n"
		"server; \"ask\" (a new install's, and an upgrade's from 0.3.4) asks once,\n"
		"before the first main menu, and is off until then. SETTINGS > ONLINE >\n"
		"COMMUNITY SERVICES changes it (the PC menus': Network Setup)." },
	{ "network.community_page", _config_integer, "0", NULL, _environment_value, /* AE hook */
		_platform_all,
		"Arena Evolved: the version of the COMMUNITY SERVICES page that network.community_services was answered on\n"
		"(0: the page that named one operator; 2: the page that names both). An answer given to an older page is asked\n"
		"once more. Written with the answer." },
	{ "network.list_hosted_games", _config_boolean, "false", "HALO_NET_LIST_GAMES", _environment_value, _platform_all,
		"List the system link games this machine hosts on network.browser_url,\n"
		"where anyone can find and join them, and send each one's carnage report\n"
		"there when it ends. False (this build's default: an opt-in, Settings >\n"
		"Network) keeps them to invites and the local network, and sends no report." },
	{ "network.report_hosted_games", _config_boolean, "true", "HALO_NET_REPORT_HOSTED", _environment_value,
		_platform_all,
		"Send network.browser_url the stats of the games this machine hosts: a\n"
		"listed game's carnage report and its Delta Stats (network.report_events).\n"
		"False sends neither, and the game stays listed (network.list_hosted_games)." },
	{ "network.report_joined_games", _config_boolean, "false", "HALO_NET_REPORT_GAMES", _environment_value,
		_platform_all,
		"When an internet game this machine joined ends, send network.browser_url\n"
		"its scores as this machine saw them, with this copy's player ID, so that\n"
		"games whose host does not report them are recorded too, and confirm\n"
		"this machine's players' lines in the host's report of it (/v1/claim),\n"
		"which puts the game on their profile. False (this build's default: an\n"
		"opt-in, Settings > Network) sends neither." },
	{ "network.report_events", _config_boolean, "false", "HALO_NET_REPORT_EVENTS", _environment_value, _platform_all,
		"Delta Stats: record the games this machine hosts (kills with weapons and\n"
		"positions, accuracy, medals, objectives, vehicles, pickups, positions a\n"
		"few seconds apart) and send them to network.browser_url when each ends,\n"
		"for the site's match pages, heatmaps and leaderboards. Players are their\n"
		"names, never a hardware ID or an address; an OpenCE player is only their\n"
		"name, team, score, place, kills and deaths. False (this build's default:\n"
		"an opt-in, Settings > Network; ChupathingyCE's is true) records and sends\n"
		"no events; a listed game's carnage report still goes (list_hosted_games).\n"
		"A game that is not listed records and sends none, unless events_token is set." },
	{ "network.events_token", _config_string, "\"\"", "HALO_EVENTS_TOKEN", _environment_value, _platform_all,
		"A dedicated server's Delta Stats token, from the game list's operator." },
	{ "network.events_positions", _config_integer, "2", "HALO_EVENTS_POSITIONS", _environment_value, _platform_all,
		"Delta Stats: seconds between position samples, 1 to 60; 0 for none." },
	{ "network.events_limit", _config_integer, "40000", "HALO_EVENTS_LIMIT", _environment_value, _platform_all,
		"Delta Stats: the most events kept for a game, 64 to 200000." },
	{ "network.events_part_minutes", _config_integer, "30", "HALO_EVENTS_PART_MINUTES", _environment_value,
		_platform_all,
		"Delta Stats: send a long game in parts every this many minutes; 0\n"
		"sends it only at the end." },
	{ "network.events_folder", _config_string, "\"\"", "HALO_EVENTS_FOLDER", _environment_value, _platform_all,
		"Delta Stats: a folder to keep a copy of each batch sent; empty for\n"
		"none." },
	{ "network.chat_legacy", _config_boolean, "true", "HALO_NET_CHAT_LEGACY", _environment_value, _platform_all,
		"In games you host, let OpenCE players chat too (over their own\n"
		"text chat, bridged), while network.chat is on." },
	{ "network.copy_to_clipboard", _config_boolean, "false", "HALO_NET_COPY_TO_CLIPBOARD", _environment_value,
		_platform_all,
		"Put a game's invite link on the clipboard when you start to host it.\n"
		"false: the log has it, and the Gearbox menus' Server Settings copy it." },
#endif
#ifndef HALO_CONSOLE_NO_DISCORD
	/* (Arena Evolved: OpenCE's Discord application, as it had before; not
	ChupathingyCE's, "Chupathingy") */
	{ "discord.application_id", _config_string, "\"1553978809840050229\"", "HALO_DISCORD_APPLICATION",
		_environment_value, _platform_desktop,
		"The Discord application internet play invites go through while the\n"
		"Discord desktop client runs; empty for none." },
	{ "discord.show_server", _config_boolean, "true", "HALO_DISCORD_SHOW_SERVER", _environment_value,
		_platform_desktop,
		"Show in Discord the server you play on: the game's name, its players\n"
		"and a hosted game's invite; false shows only what is played\n"
		"(\"Multiplayer\", \"Co-op\")." },
#endif

#ifndef HALO_CONSOLE_NO_UPDATER
	{ "update.auto", _config_boolean, "true", "HALO_UPDATE_AUTO", _environment_value, _platform_all, /* AE hook */
		"A release's build (from 0.4.3, Linux and Windows) looks for a new\n"
		"version on GitHub when the game starts and asks before it updates;\n"
		"false never looks. Do not ask again writes false." },
#endif
	/* (a dedicated server's: halo --server, port/linux/src/server_mode.c;
	written into the file only by one) */
	{ "server.enabled", _config_boolean, "false", "HALO_SERVER", _environment_set_is_true, _platform_server,
		"Run as a dedicated server (as --server does): host games with no\n"
		"window, sound or player of its own, one after another from\n"
		"server.rotation (docs/dedicated_server.md)." },
#if defined(HALO_ANDROID) || defined(HALO_PS5)
	/* (hosting from the menus: no name until the host gives one, which
	Server Settings asks for before the first game: menu_functions.c) */
	{ "server.name", _config_string, "\"\"", "HALO_SERVER_NAME", _environment_value, _platform_server | _platform_host,
		"The server's name in the lobby and the server browser: 15 characters\n"
		"of printable ASCII. Empty until it is set: Multiplayer > Host Server >\n"
		"Server Settings, which hosting asks for first." },
#else
	{ "server.name", _config_string, "\"OpenCE Server\"", "HALO_SERVER_NAME", _environment_value, _platform_server | _platform_host,
		"The game's name in the lobby and the server browser: 15 characters of\n"
		"printable ASCII." },
#endif
	{ "server.max_players", _config_integer, "16", "HALO_SERVER_MAX_PLAYERS", _environment_value, _platform_server | _platform_host,
		"The most players (2 to 127)." },
	{ "server.min_players", _config_integer, "1", "HALO_SERVER_MIN_PLAYERS", _environment_value, _platform_server | _platform_host,
		"Players in the lobby before it counts down to a game (1 to 16)." },
	{ "server.bots_fill", _config_string, "\"auto\"", "HALO_SERVER_BOTS_FILL", _environment_value, _platform_server, /* AE hook */
		"Bots that keep a game full: \"auto\" (the default) is \"minimum\" for\n"
		"an AE gametype and \"off\" for the others; \"minimum\" adds bots until\n"
		"the people and the bots are server.min_players; \"empty_slots\" fills\n"
		"every slot up to server.max_players; \"off\" has none. A person who joins\n"
		"takes a bot's place when that bot next dies. Bots are never rated." },
	{ "server.bots_skill", _config_string, "\"normal\"", "HALO_SERVER_BOTS_SKILL", _environment_value, _platform_server, /* AE hook */
		"How well the server's bots play: \"recruit\", \"easy\", \"normal\",\n"
		"\"heroic\", \"elite\", \"legendary\" or \"demon\"." },
	{ "server.bots_alone", _config_boolean, "false", "HALO_SERVER_BOTS_ALONE", _environment_value, _platform_server, /* AE hook */
		"false: with nobody in, the server waits (no game, no bots). true: bots\n"
		"play on their own (a server that runs all day for its bot data)." },
	{ "server.bots_delay", _config_integer, "10", "HALO_SERVER_BOTS_DELAY", _environment_value, _platform_server, /* AE hook */
		"Seconds the lobby waits for other people once the first is in before\n"
		"bots fill it (0 to 300)." },
	{ "server.password", _config_string, "\"\"", "HALO_SERVER_PASSWORD", _environment_value, _platform_server | _platform_host,
		"The password the server browser asks for (the invite link still joins);\n"
		"empty for none. Never logged. Players who join through a tunnel agent\n"
		"(server.tunnel_addresses) cannot prove it and are refused: give a\n"
		"passworded server a direct port." },
	{ "server.public", _config_boolean, "true", "HALO_SERVER_PUBLIC", _environment_value, _platform_server | _platform_host,
		"List the server in everyone's server browser (on the master servers,\n"
		"with network.online); false: joined by its invite link and on the LAN." },
	{ "server.listing", _config_string, "\"internet_public\"", "HALO_SERVER_LISTING", _environment_value, _platform_host,
		"Hosting from the menus (Host Server's Server Settings, LISTING): where the\n"
		"server is found, as Create Game's INTERNET and LAN choose. \"internet_public\":\n"
		"in everyone's server browser; \"internet_private\": by its invite link and\n"
		"on the LAN; \"lan\": on the LAN only. The internet's need network.online.\n"
		"(A dedicated server goes by server.public and network.online instead.)" },
	{ "server.rotation", _config_string, "\"bloodgulch:ctf, sidewinder:team_slayer, prisoner:slayer\"",
		"HALO_SERVER_ROTATION", _environment_value, _platform_server | _platform_host,
		"The games played one after another: map[:gametype[+rule=value...]],\n"
		"separated by commas, 256 at most. A map is a multiplayer map's name\n"
		"(bloodgulch), custom_maps\\<name> or a level's path; a gametype a\n"
		"built-in's name (slayer, team_slayer, ctf...), an OpenCE gametype's\n"
		"(swat...), a gametypes/<name>.toml or file=<saved gametype>." },
	{ "server.rotation_fallback", _config_boolean, "false", "HALO_SERVER_ROTATION_FALLBACK", _environment_value,
		_platform_server,
		"With no playable rotation entry, play bloodgulch:slayer rather than\n"
		"stop (exit code 3)." },
	{ "server.rotation_shuffle", _config_boolean, "false", "HALO_SERVER_ROTATION_SHUFFLE", _environment_value,
		_platform_server,
		"Play each pass over the rotation in a new random order, not the\n"
		"file's. Never the same map twice in a row (a new pass included), and\n"
		"where the games allow it not the same mode. The map vote still draws\n"
		"its choices from the whole rotation." },
	{ "server.lobby_seconds", _config_integer, "15", "HALO_SERVER_LOBBY_SECONDS", _environment_value,
		_platform_server | _platform_host,
		"Seconds the lobby counts down once min_players are in (0 to 300; 0\n"
		"starts at once)." },
	{ "server.postgame_seconds", _config_integer, "12", "HALO_SERVER_POSTGAME_SECONDS", _environment_value,
		_platform_server | _platform_host,
		"Seconds the scores show after a game (0 to 300)." },
	{ "server.empty_seconds", _config_integer, "30", "HALO_SERVER_EMPTY_SECONDS", _environment_value,
		_platform_server | _platform_host,
		"Seconds a game nobody is in goes on before it ends (0: never). A game\n"
		"whose last player leaves ends at once, as the game ends it." },
	{ "server.idle_minutes", _config_integer, "0", "HALO_SERVER_IDLE_MINUTES", _environment_value, _platform_server | _platform_host,
		"Minutes a game goes on with no score before it ends (0: never)." },
	{ "server.team_start", _config_string, "\"one\"", "HALO_SERVER_TEAM_START", _environment_value, _platform_server | _platform_host,
		"A team game: \"one\" starts with one team's players (the next joiners\n"
		"balance), \"both\" waits for a player on each team, \"skip\" skips team\n"
		"games while one player waits." },
	{ "server.one_team_ends_game", _config_boolean, "false", "HALO_SERVER_ONE_TEAM_ENDS_GAME", _environment_value,
		_platform_server,
		"true: a team game ends as soon as only one team's players are in it, as\n"
		"the Xbox game's does: one that starts while the other team's players\n"
		"still load the map, or that they leave. false: it goes on to its score\n"
		"or time limit; a team out of lives still ends it." },
	{ "server.team_switch", _config_boolean, "true", "HALO_SERVER_TEAM_SWITCH", _environment_value,
		_platform_server | _platform_host,
		"A player in a team game may say \"!switch\" (or \"!team\") in the chat to\n"
		"change teams: not in Infection, and with the gametype's auto team\n"
		"balance only to the smaller team." },
	{ "server.team_switch_cooldown_seconds", _config_integer, "30", "HALO_SERVER_TEAM_SWITCH_COOLDOWN_SECONDS",
		_environment_value, _platform_server | _platform_host,
		"Seconds a player waits after a !switch before another (0 to 3600)." },
	{ "server.motd", _config_string, "\"\"", "HALO_SERVER_MOTD", _environment_value, _platform_server | _platform_host,
		"A notice each machine is shown as it joins (127 characters); empty for\n"
		"none." },
	{ "server.frame_rate", _config_integer, "60", "HALO_SERVER_FRAME_RATE", _environment_value, _platform_server,
		"Frames a second (30 to 120); the game's ticks stay 30 a second. A\n"
		"server with no other machine runs 10." },
	{ "server.tick_health", _config_boolean, "true", "HALO_SERVER_TICK_HEALTH", _environment_value, _platform_server, /* AE hook */
		"A dedicated server's health line, once a minute, also says the frame rate\n"
		"it kept against the one it was set to, the slow frames, each thread's CPU\n"
		"and (Linux, in a cgroup) how often the CPU limit held it back." },
	{ "server.console", _config_boolean, "true", "HALO_SERVER_CONSOLE", _environment_value, _platform_server,
		"Take commands from the standard input." },
	{ "server.console_exit_on_eof", _config_boolean, "false", "HALO_SERVER_CONSOLE_EXIT_ON_EOF", _environment_value,
		_platform_server,
		"Stop when the standard input ends; false goes on (a panel may close\n"
		"it)." },
	{ "server.init_file", _config_string, "\"init.txt\"", "HALO_SERVER_INIT_FILE", _environment_value,
		_platform_server,
		"Commands run once at the start, one a line: in the data folder unless a\n"
		"full path; empty for none." },
	{ "server.web_port", _config_integer, "8080", "HALO_SERVER_WEB_PORT", _environment_value, _platform_server,
		"The TCP port of the web page, its API and the remote console (RCON);\n"
		"0 for none." },
	{ "server.web_bind", _config_string, "\"127.0.0.1\"", "HALO_SERVER_WEB_BIND", _environment_value,
		_platform_server,
		"The address the web port listens on. Any but 127.0.0.1 needs\n"
		"web_password (behind a reverse proxy with TLS)." },
	{ "server.web_password", _config_string, "\"\"", "HALO_SERVER_WEB_PASSWORD", _environment_value,
		_platform_server,
		"The web page's admin password (8 characters or more). Empty: one is\n"
		"made at the first start, printed once and written here." },
	{ "server.web_owner_password", _config_string, "\"\"", "HALO_SERVER_WEB_OWNER_PASSWORD", _environment_value,
		_platform_server,
		"A password with the owner role (quit, sv_restart, sv_stop, the owner's\n"
		"settings, the game's console), for a supervisor on this machine: it\n"
		"signs in from 127.0.0.0/8 alone. 8 characters or more; empty for none." },
	{ "server.web_moderator_password", _config_string, "\"\"", "HALO_SERVER_WEB_MODERATOR_PASSWORD",
		_environment_value, _platform_server,
		"A second password, with the moderator role (kick, mute, say, the next\n"
		"map, bans of a day at most); empty for none." },
	{ "server.web_viewer_password", _config_string, "\"\"", "HALO_SERVER_WEB_VIEWER_PASSWORD", _environment_value,
		_platform_server,
		"A password with the viewer role (the status, the players, the log: no\n"
		"changes); empty for none." },
	{ "server.web_ui", _config_boolean, "true", "HALO_SERVER_WEB_UI", _environment_value, _platform_server,
		"Serve the admin page on the web port; false: its API and RCON only." },
	{ "server.web_trusted_proxy", _config_string, "\"\"", "HALO_SERVER_WEB_TRUSTED_PROXY", _environment_value,
		_platform_server,
		"The address of a reverse proxy in front of the web port, whose\n"
		"X-Forwarded-For (its last entry, the proxy's), -Host and -Proto are\n"
		"believed; empty for none. Behind a reverse proxy it is needed: without\n"
		"it every visitor shares the proxy's address, and one wrong password\n"
		"locks all of them out." },
	{ "server.web_insecure_http", _config_boolean, "false", "HALO_SERVER_WEB_INSECURE_HTTP", _environment_value,
		_platform_server,
		"Say that the web port is open beyond this machine (server.web_bind) with\n"
		"no TLS reverse proxy (server.web_trusted_proxy) on purpose, on a\n"
		"network you trust: the warning at the start is not given. Passwords\n"
		"and sessions cross such a network in clear text (and must have 12\n"
		"characters)." },
	{ "server.web_hosts", _config_string, "\"\"", "HALO_SERVER_WEB_HOSTS", _environment_value, _platform_server,
		"Host names (comma separated) a browser may reach the web page by, besides\n"
		"IP addresses and localhost: a page on another name is refused (DNS\n"
		"rebinding). A reverse proxy's names need not be listed." },
	{ "server.metrics", _config_boolean, "false", "HALO_SERVER_METRICS", _environment_value, _platform_server,
		"Serve /metrics (Prometheus) on the web port without a password (off by\n"
		"unless you turn it on: it names the state and the load)." },
	{ "server.log_format", _config_string, "\"text\"", "HALO_SERVER_LOG_FORMAT", _environment_value,
		_platform_server,
		"The standard output's lines: \"text\" or \"json\"." },
	{ "server.log_addresses", _config_boolean, "false", "HALO_SERVER_LOG_ADDRESSES", _environment_value,
		_platform_server,
		"Players' internet addresses and hardware ids in the log, the events and\n"
		"the API for every role (the owner's console has them always)." },
	{ "server.log_debug_echo", _config_boolean, "false", "HALO_SERVER_LOG_DEBUG_ECHO", _environment_value,
		_platform_server,
		"Also write debug.txt's lines to the standard error." },
	{ "server.status_file", _config_string, "\"\"", "HALO_SERVER_STATUS_FILE", _environment_value,
		_platform_server,
		"A file the status (as /api/status) is written to every 2 seconds, for a\n"
		"panel without HTTP; empty for none." },
	{ "server.auto_update", _config_string, "\"check\"", "HALO_SERVER_AUTO_UPDATE", _environment_value,
		_platform_server,
		"\"install\" installs a newer release at once, on a thread of its own,\n"
		"and stops (exit code 5) to be started again: once the server has been\n"
		"empty for 10 minutes, or, for a new network version, once the game\n"
		"being played is over (server.update_game_minutes at most). \"check\"\n"
		"logs a newer release; \"off\" looks for none. A server whose files it\n"
		"may not write (a container's image) is \"check\"." },
	{ "server.update_check_minutes", _config_integer, "30", "HALO_SERVER_UPDATE_CHECK_MINUTES", _environment_value,
		_platform_server,
		"Minutes between looks for a newer release, with server.auto_update\n"
		"(5 to 1440; a tenth either way at random)." },
	{ "server.update_game_minutes", _config_integer, "30", "HALO_SERVER_UPDATE_GAME_MINUTES", _environment_value,
		_platform_server,
		"A new network version installed: the minutes a game may go on before\n"
		"it is ended (its scores and postgame shown) and the server restarts\n"
		"(0: it waits for the game's end)." },
	{ "server.upnp", _config_boolean, "false", "HALO_SERVER_UPNP", _environment_value, _platform_server,
		"Ask the router (UPnP) to forward the tunnel's port (network.allow_upnp,\n"
		"for a server at home)." },
	{ "server.coop_difficulty", _config_string, "\"normal\"", "HALO_SERVER_COOP_DIFFICULTY", _environment_value,
		_platform_server,
		"Co-op rotation entries' (<level>:coop) difficulty: \"easy\", \"normal\",\n"
		"\"hard\" or \"impossible\"." },
	{ "server.list_on_brokers", _config_boolean, "false", "HALO_SERVER_LIST_ON_BROKERS", _environment_value,
		_platform_server,
		"Also list the server among the games players host (through the\n"
		"signalling brokers), for server browsers with no master server." },
	{ "server.master_publish", _config_boolean, "true", "HALO_SERVER_MASTER_PUBLISH", _environment_value,
		_platform_server,
		"Publish a public server to the official master servers, signed with\n"
		"the publisher key (publisher_key_file)." },
	{ "server.masters_file", _config_string, "\"masters.txt\"", "HALO_SERVER_MASTERS_FILE", _environment_value,
		_platform_server,
		"The master servers published to, beside this file unless a full path:\n"
		"an https:// URL and its key (ed25519:<hex>) on each line. None named:\n"
		"the official masters, built in." },
	{ "server.publisher_key_file", _config_string, "\"publisher.key\"", "HALO_SERVER_PUBLISHER_KEY_FILE",
		_environment_value, _platform_server,
		"The operator's Ed25519 key for the master servers (--server\n"
		"--keygen makes it), beside this file unless a full path.\n"
		"HALO_SERVER_PUBLISHER_KEY holds the key itself for containers." },
	{ "server.instance", _config_string, "\"\"", "HALO_SERVER_INSTANCE", _environment_value, _platform_server,
		"A short name telling this server from the operator's others on the\n"
		"master servers (letters, digits, - and _); empty: from server.name." },
	{ "server.region", _config_string, "\"\"", "HALO_SERVER_REGION", _environment_value, _platform_server,
		"A region shown in the server browser (eu, na-east...): 16 characters;\n"
		"empty for none." },
	{ "server.chat_filter", _config_string, "\"off\"", "HALO_SERVER_CHAT_FILTER", _environment_value, _platform_server | _platform_host,
		"The words the server keeps out of its chat and its players' names\n"
		"(streamer mode's list, by chat_filter_slurs, _swearing and _insults):\n"
		"\"off\"; \"censor\", a line's words shown as stars; \"block\", a line\n"
		"with them refused (its sender is told why) and a player whose name has\n"
		"them refused at the door. Links are network.text_chat's." },
	{ "server.chat_filter_slurs", _config_string, "\"mild\"", "HALO_SERVER_CHAT_FILTER_SLURS", _environment_value,
		_platform_server | _platform_host,
		"With server.chat_filter, the slurs (race, sexuality, gender, disability)\n"
		"kept out: \"off\", \"severe\" (the worst), \"strong\" or \"mild\" (all)." },
	{ "server.chat_filter_swearing", _config_string, "\"off\"", "HALO_SERVER_CHAT_FILTER_SWEARING",
		_environment_value, _platform_server | _platform_host,
		"With server.chat_filter, the swearing and sexual words kept out: \"off\",\n"
		"\"severe\", \"strong\" or \"mild\" (all)." },
	{ "server.chat_filter_insults", _config_string, "\"off\"", "HALO_SERVER_CHAT_FILTER_INSULTS",
		_environment_value, _platform_server | _platform_host,
		"With server.chat_filter, the insults that are not slurs kept out: \"off\",\n"
		"\"severe\", \"strong\" or \"mild\" (all)." },
	{ "server.master_publish_address", _config_boolean, "false", "HALO_SERVER_MASTER_PUBLISH_ADDRESS",
		_environment_value, _platform_server,
		"Let the master servers give this server's address to players; false:\n"
		"only their reachability probe uses it." },
	{ "server.vpn_policy", _config_string, "\"link\"", "HALO_SERVER_VPN_POLICY", _environment_value, _platform_server,
		"Machines joining from the address of a VPN, a Tor exit or a datacenter\n"
		"(the master servers' netlist): \"link\", refused unless the player shows\n"
		"a Discord account linked at a master server this server publishes to;\n"
		"\"block\", refused; \"off\", let in." },
	{ "server.vpn_fail", _config_string, "\"open\"", "HALO_SERVER_VPN_FAIL", _environment_value, _platform_server,
		"Until a netlist is held: \"open\" lets every machine in, \"closed\"\n"
		"refuses those from the internet as server.vpn_policy \"block\" would." },
	{ "server.vpn_list", _config_string, "\"\"", "HALO_SERVER_VPN_LIST", _environment_value, _platform_server,
		"A netlist file checked besides the master servers' (beside this file\n"
		"unless a full path): for a server that publishes nowhere, or a test.\n"
		"Read at the start and by sv_reload." },
	{ "server.vpn_check_lan", _config_boolean, "false", "HALO_SERVER_VPN_CHECK_LAN", _environment_value,
		_platform_server,
		"Check the LAN's machines' addresses against the netlist too (tests)." },
	{ "server.link_min_age_days", _config_integer, "365", "HALO_SERVER_LINK_MIN_AGE_DAYS", _environment_value,
		_platform_server,
		"A machine joining over a VPN with a linked Discord account is refused\n"
		"when the account is younger than this many days (0: any age)." },
	{ "server.link_one_seat", _config_boolean, "true", "HALO_SERVER_LINK_ONE_SEAT", _environment_value,
		_platform_server,
		"Refuse a second machine of a linked Discord account already in the game." },
	{ "server.max_machines_per_address", _config_integer, "3", "HALO_SERVER_MAX_MACHINES_PER_ADDRESS",
		_environment_value, _platform_server | _platform_host,
		"The most machines that play from one address (an internet play peer's\n"
		"real one); one more is refused (0: no limit; 3 by default). Households,\n"
		"LAN cafes\n"
		"and mobile carriers share one address among many players." },
	{ "server.tunnel_addresses", _config_string, "\"auto\"", "HALO_SERVER_TUNNEL_ADDRESSES", _environment_value,
		_platform_server,
		"Addresses a tunnel or relay agent connects from (the playit.gg agent on this\n"
		"computer, a reverse proxy): every player who joins through it comes from\n"
		"that one address, so it says nothing of who they are. A machine from one is\n"
		"told apart by its hardware id (not its address): bans, kicks and\n"
		"server.max_machines_per_address never go by the address. \"auto\" (the\n"
		"default): this computer's own addresses and loopback; \"\": none; or a list\n"
		"of IPv4 addresses, \"auto\" among them, e.g. \"auto, 10.0.0.5\". Players\n"
		"behind one router are told apart without it (by the port their packets come\n"
		"from)." },
	{ "server.afk_kick_minutes", _config_integer, "5", "HALO_SERVER_AFK_KICK_MINUTES", _environment_value,
		_platform_server | _platform_host,
		"Minutes a player may stand idle in a game (no move, look or button)\n"
		"before the server kicks them, told a minute before (0: never). The\n"
		"lobby, the postgame, cutscenes and waiting to respawn do not count." },
	{ "server.afk_kick_when_full", _config_boolean, "false", "HALO_SERVER_AFK_KICK_WHEN_FULL", _environment_value,
		_platform_server | _platform_host,
		"Kick idle players only when the server is full, after\n"
		"server.afk_kick_full_minutes (server.afk_kick_minutes is not used)." },
	{ "server.afk_kick_full_minutes", _config_integer, "3", "HALO_SERVER_AFK_KICK_FULL_MINUTES", _environment_value,
		_platform_server | _platform_host,
		"With server.afk_kick_when_full, the minutes a player may stand idle while\n"
		"the server is full (told a minute before)." },
	{ "server.coop_bsp_switch", _config_string, "\"majority\"", "HALO_SERVER_COOP_BSP_SWITCH", _environment_value,
		_platform_server,
		"A co-op game's loading zones: \"majority\", a zone switches the level's\n"
		"part only once more than half of the living players who are not idle\n"
		"stand in zones to the same part (the others are told how many more it\n"
		"needs); \"anyone\", any player's crossing brings everyone. The\n"
		"mission's own switches are never held." },
	{ "server.coop_bsp_switch_cooldown_seconds", _config_integer, "15", "HALO_SERVER_COOP_BSP_SWITCH_COOLDOWN_SECONDS",
		_environment_value, _platform_server,
		"Seconds after a co-op loading zone switched the level's part before\n"
		"another may (0 to 300)." },
	{ "server.vehicle_riding_override_gametype", _config_boolean, "false", "HALO_SERVER_VEHICLE_RIDING_OVERRIDE_GAMETYPE",
		_environment_value, _platform_server | _platform_host,
		"True: on a dedicated server, turns the gametype's riding override\n"
		"off, so multiplayer uses network.vehicle_riding. A map's own choice\n"
		"still wins. Changes count from the next map." },
	{ "server.enemy_vehicle_entry", _config_boolean, "false", "HALO_SERVER_ENEMY_VEHICLE_ENTRY",
		_environment_value, _platform_server,
		"Allow players to enter empty seats in vehicles occupied by opponents\n"
		"when server.enemy_vehicle_entry_override_gametype is true." },
	{ "server.enemy_vehicle_entry_override_gametype", _config_boolean, "false",
		"HALO_SERVER_ENEMY_VEHICLE_ENTRY_OVERRIDE_GAMETYPE", _environment_value, _platform_server,
		"Use server.enemy_vehicle_entry in place of the gametype's ENEMY\n"
		"VEHICLE ENTRY rule in multiplayer. Changes count from the next map." },
	{ "server.map_vote", _config_boolean, "false", "HALO_SERVER_MAP_VOTE", _environment_value, _platform_server | _platform_host,
		"As the lobby opens after a game, the players vote for the next among\n"
		"server.map_vote_choices distinct entries of the rotation picked at\n"
		"random. Skip the last game when enough other entries are available." },
	{ "server.map_vote_choices", _config_integer, "4", "HALO_SERVER_MAP_VOTE_CHOICES", _environment_value,
		_platform_server | _platform_host,
		"The entries a map vote offers (2 to 5), SAME AGAIN not counted." },
	{ "server.map_vote_seconds", _config_integer, "20", "HALO_SERVER_MAP_VOTE_SECONDS", _environment_value,
		_platform_server | _platform_host,
		"How long a map vote runs (5 to 120 seconds); it ends sooner once every\n"
		"player has voted." },
	{ "server.vote_no_repeat", _config_integer, "2", "HALO_SERVER_VOTE_NO_REPEAT", _environment_value, _platform_server, /* AE hook */
		"How many of the last games played the map vote keeps out of its\n"
		"choices (0 to 8; 0 is none). Fewer than two choices left: the rule\n"
		"gives way." },
	{ "server.vote_nominate", _config_boolean, "true", "HALO_SERVER_VOTE_NOMINATE", _environment_value, _platform_server, /* AE hook */
		"Players can put a map in the next map vote by saying !nominate and its\n"
		"name in chat (one each; needs server.map_vote)." },
	{ "server.vote_rtv", _config_boolean, "true", "HALO_SERVER_VOTE_RTV", _environment_value, _platform_server, /* AE hook */
		"Players can say !rtv (rock the vote) during a game: when more than half\n"
		"of the people in it have, the game ends now and the lobby's map vote\n"
		"follows. Bots never count." },
	{ "server.vote_extend_minutes", _config_integer, "0", "HALO_SERVER_VOTE_EXTEND_MINUTES", _environment_value, _platform_server, /* AE hook */
		"The minutes one !extend gives a timed game, once a game, when more than\n"
		"half of the people in it have said it (0, the default, is off; 1 to 60)." },
	{ "server.restart_warning_seconds", _config_integer, "60", "HALO_SERVER_RESTART_WARNING_SECONDS", _environment_value, _platform_server, /* AE hook */
		"The warning before sv_stop or sv_restart (with no delay given) and the\n"
		"daily restart: players read a chat notice at the start and at 60, 30, 10\n"
		"and 5 seconds, then the server stops. 0 stops at once (0 to 3600)." },
	{ "server.restart_daily", _config_string, "\"\"", "HALO_SERVER_RESTART_DAILY", _environment_value, _platform_server, /* AE hook */
		"A restart every day at this time of the server's day, \"HH:MM\" (24 hours,\n"
		"the machine's time zone), warned as server.restart_warning_seconds says.\n"
		"Empty: none. The server exits with code 5; a service manager starts it again." },
	{ "server.backups_keep", _config_integer, "20", "HALO_SERVER_BACKUPS_KEEP", _environment_value, _platform_server, /* AE hook */
		"How many backups of config.toml, bans.txt, api_keys.txt, admins.txt,\n"
		"command_access.txt and whitelist.txt are kept in\n"
		"the data folder's backups folder (1 to 1000); a copy is made before each\n"
		"write, and the older ones past this are dropped." },
	{ "server.whitelist", _config_boolean, "false", "HALO_SERVER_WHITELIST", _environment_value, _platform_server, /* AE hook */
		"With this on, only a machine whose address, hardware id or Discord account is in\n"
		"whitelist.txt (data folder), or whose player's name is listed there, joins;\n"
		"an admin row (admins.txt, a network row) always does. sv_whitelist edits the list." },
	{ "server.reserved_slots", _config_integer, "0", "HALO_SERVER_RESERVED_SLOTS", _environment_value, _platform_server, /* AE hook */
		"This many of the last player slots are kept for the admins of admins.txt's\n"
		"network rows (moderator or above): other machines are told the game is full\n"
		"when only they are left. 0: none (0 to 32)." },
	{ "server.map_download_peers", _config_integer, "2", "HALO_SERVER_MAP_DOWNLOAD_PEERS", _environment_value, _platform_server, /* AE hook */
		"GET MAPS: how many players fetching this server's maps for AE TOURNAMENT\n"
		"may be connected at once while it plays (0 to 4; 0: none). They never join\n"
		"the game, and one is let go when a player who joins finds no room." },
	{ "server.chat_flood_lines", _config_integer, "0", "HALO_SERVER_CHAT_FLOOD_LINES", _environment_value, _platform_server, /* AE hook */
		"A player who sends more than this many chat lines in 5 seconds is muted for\n"
		"server.chat_flood_mute_minutes. The chat already holds a player to a burst of\n"
		"5 lines then one every 1.5 seconds, so 2 to 7 act. 0: off (0 to 31)." },
	{ "server.chat_flood_mute_minutes", _config_integer, "2", "HALO_SERVER_CHAT_FLOOD_MUTE_MINUTES", _environment_value, _platform_server, /* AE hook */
		"How long a chat flood mutes the player (1 to 1440 minutes)." },
	{ "server.ping_kick_ms", _config_integer, "0", "HALO_SERVER_PING_KICK_MS", _environment_value, _platform_server, /* AE hook */
		"A player whose ping stays over this many milliseconds for\n"
		"server.ping_kick_seconds is kicked (they may join again). 0: off (0 to 5000)." },
	{ "server.ping_kick_seconds", _config_integer, "30", "HALO_SERVER_PING_KICK_SECONDS", _environment_value, _platform_server, /* AE hook */
		"How long a ping must stay over server.ping_kick_ms to kick (5 to 600)." },
	{ "server.alert_webhook", _config_string, "\"\"", "HALO_SERVER_ALERT_WEBHOOK", _environment_value, _platform_server, /* AE hook */
		"An https:// address the server posts JSON alerts to (a restart loop, a listing\n"
		"refused or withdrawn, an update installed, a low disk, an empty server). The\n"
		"owner's setting; the address is a secret (it often holds a token). Empty: none." },
	{ "server.alert_disk_mb", _config_integer, "500", "HALO_SERVER_ALERT_DISK_MB", _environment_value, _platform_server, /* AE hook */
		"With a webhook set: alert when the data folder's disk has less than this many\n"
		"megabytes free (0: never; at most one alert in 6 hours)." },
	{ "server.alert_empty_hours", _config_integer, "0", "HALO_SERVER_ALERT_EMPTY_HOURS", _environment_value, _platform_server, /* AE hook */
		"With a webhook set: alert once when no one has played for this many hours\n"
		"(0: off, up to 720)." },
	{ "server.alert_restart_loop", _config_integer, "3", "HALO_SERVER_ALERT_RESTART_LOOP", _environment_value, _platform_server, /* AE hook */
		"With a webhook set: alert when the server has started this many times within\n"
		"10 minutes (a crash loop; 0: off)." },
	{ "server.on_event", _config_string, "\"\"", "HALO_SERVER_ON_EVENT", _environment_value, _platform_server, /* AE hook */
		"A file in the data folder of event hooks, \"<event> -> command; command\" a line, that\n"
		"run server commands when an event happens (docs/dedicated_server.md, \"Event\n"
		"hooks\"). The owner's setting. Empty: none." },
	{ "server.claim", _config_boolean, "false", "HALO_SERVER_CLAIM", _environment_value, _platform_server, /* AE hook */
		"With no web password set, make none: write a claim token (claim-token, mode 0600\n"
		"in the data folder) and say the claim link once. The first visitor who gives\n"
		"the token sets the admin password (POST /api/claim). Off: a password is made." },
	{ "streamer.enabled", _config_boolean, "false", "HALO_STREAMER_MODE", _environment_value, _platform_all,
		"Hide offensive words in names and text from other players, maps and mods\n"
		"as stars, at the levels below (Settings > Network Setup > Streamer Mode)." },
	{ "streamer.slurs", _config_string, "\"mild\"", "HALO_STREAMER_SLURS", _environment_value, _platform_all,
		"With streamer.enabled, the slurs (race, sexuality, gender, disability)\n"
		"hidden: \"off\", \"severe\", \"strong\" (and severe) or \"mild\" (all)." },
	{ "streamer.swearing", _config_string, "\"strong\"", "HALO_STREAMER_SWEARING", _environment_value, _platform_all,
		"With streamer.enabled, the swearing and sexual words hidden: \"off\",\n"
		"\"severe\", \"strong\" (and severe) or \"mild\" (all)." },
	{ "streamer.insults", _config_string, "\"off\"", "HALO_STREAMER_INSULTS", _environment_value, _platform_all,
		"With streamer.enabled, the insults that are not slurs hidden: \"off\",\n"
		"\"severe\", \"strong\" (and severe) or \"mild\" (all)." },
	{ "system.dev_mode", _config_boolean, "false", "HALO_DEV_MODE", _environment_set_is_true, _platform_all, /* AE hook */
		"DEV MODE: this PC's tools for testing AE (port/linux/game/ae_dev_mode.h):\n"
		"F2 a third-person camera over the shoulder, F3 the other shoulder, F6 a\n"
		"free camera (controls.dev_*; a controller: BACK with the d-pad's down,\n"
		"right, left). On foot.\n"
		"Hit markers: brackets round the reticle when your damage lands (red: a kill).\n"
		"Never on in another machine's network game, where the host's rules hold." },
	{ "system.dev_camera_distance", _config_real, "100", "HALO_DEV_CAMERA_DISTANCE", _environment_value, _platform_all, /* AE hook */
		"With system.dev_mode, the third-person dev camera's distance behind the\n"
		"shoulder, in percent (25 to 400)." },
	{ "system.dev_infinite_ammo", _config_boolean, "false", "HALO_DEV_INFINITE_AMMO", _environment_set_is_true, _platform_all, /* AE hook */
		"With system.dev_mode, your weapons' reserve never runs out: a reload\n"
		"takes nothing from it and an energy weapon never drains (a bot's weapons\n"
		"as always). Never in another machine's network game." },
	{ "system.dev_bottomless_clip", _config_boolean, "false", "HALO_DEV_BOTTOMLESS_CLIP", _environment_set_is_true, _platform_all, /* AE hook */
		"With system.dev_mode, your weapons never empty: a shot takes nothing from\n"
		"the magazine and adds no heat (a bot's weapons as always). Never in\n"
		"another machine's network game." },
	{ "crash_reports.upload", _config_string, "\"ask\"", "HALO_CRASH_REPORTS", _environment_value, _platform_desktop,
		"No effect: Arena Evolved's builds send no crash reports and keep none\n"
		"to send (ChupathingyCE's releases send theirs through\n"
		"network.browser_url, port/linux/src/crash_report.h). Where they are on:\n"
		"\"yes\" sends them, \"no\" never does, \"ask\" asks after the next crash\n"
		"and writes the answer here." },

	{ "debug.network_test", _config_string, "\"\"", "HALO_NETWORK_TEST", _environment_value, _platform_all,
		"Automated system link sessions for testing (port/linux/game/network_test.c):\n"
		"\"host:<map>\" hosts a game on that map, \"local:<map>\" plays a local (split\n"
		"screen) game on it, \"join\" joins the first game found,\n"
		"\"browse\" the one with the most players the server browser lists (not\n"
		"co-op, if it can), \"log\" logs the game that runs (and runs its cues);\n"
		"empty for none." },
	{ "debug.network_test_start", _config_real, "15.0", "HALO_NETWORK_TEST_START", _environment_value, _platform_all,
		"Seconds after hosting that an automated test game starts." },
	{ "debug.network_test_drop", _config_string, "\"\"", "HALO_NETWORK_TEST_DROP", _environment_value, _platform_all, /* AE hook */
		"A test drop of a joining machine's connection: \"<seconds>:reset\" closes it\n"
		"that many seconds into its game (the host sees it close), \"<seconds>:silent\"\n"
		"lets it go with its stream left open (the host hears nothing); once for\n"
		"each value (a TEST RUN test's own value drops again). Empty none\n"
		"(network.rejoin_after_drop's test)." },
	{ "debug.network_test_kill", _config_real, "0.0", "HALO_NETWORK_TEST_KILL", _environment_value, _platform_all,
		"Every this many seconds an automated test host's own player (else the first)\n"
		"kills the last other player; 0 never." },
	{ "debug.network_test_team_change", _config_real, "0.0", "HALO_NETWORK_TEST_TEAM_CHANGE", _environment_value,
		_platform_all,
		"Every this many seconds a test player changes teams; 0 never." },
	{ "debug.network_test_pause", _config_real, "0.0", "HALO_NETWORK_TEST_PAUSE", _environment_value, _platform_all,
		"That many seconds into an automated test game, the first player's pause\n"
		"menu opens (to see it); 0 never." },
	{ "debug.network_test_score", _config_integer, "0", "HALO_NETWORK_TEST_SCORE", _environment_value, _platform_all,
		"The score an automated test host's game type plays to (a short game, to\n"
		"test the next); 0 the game type's own." },
	{ "debug.network_test_time_limit", _config_integer, "0", "HALO_NETWORK_TEST_TIME_LIMIT", _environment_value,
		_platform_all,
		"The time limit, in minutes, of an automated test host's game type (the\n"
		"match clock's time left); 0 the game type's own." },
	{ "debug.network_test_shoot", _config_real, "0.0", "HALO_NETWORK_TEST_SHOOT", _environment_value, _platform_all,
		"Every this many seconds each test player hits the next; 0 never." },
	{ "debug.network_test_vehicle", _config_real, "0.0", "HALO_NETWORK_TEST_VEHICLE", _environment_value, _platform_all,
		"Seconds into a test game to seat the last player in a vehicle; 0\n"
		"never." },
	{ "debug.network_test_pickup", _config_real, "0.0", "HALO_NETWORK_TEST_PICKUP", _environment_value, _platform_all,
		"This many seconds into an automated test game the host stands its last\n"
		"player on a weapon, which a joining player then picks up; 0 never." },
	{ "debug.network_test_hurt", _config_real, "0.0", "HALO_NETWORK_TEST_HURT", _environment_value, _platform_all,
		"An automated test host leaves the first player 40% of their health, shields\n"
		"full, this many seconds into the game; 0 never." },
	{ "debug.network_test_damage", _config_string, "\"\"", "HALO_NETWORK_TEST_DAMAGE", _environment_value,
		_platform_all,
		"An automated test host hits its first player with its weapon's bullet at\n"
		"given game times: \"seconds:scale,seconds:scale\" (the damage times the\n"
		"scale), and logs every change of their health and shields with its tick." },
	{ "debug.network_test_ball", _config_string, "\"\"", "HALO_NETWORK_TEST_BALL", _environment_value,
		_platform_all,
		"An automated test host puts a ball in its first local player's hand at a game\n"
		"time, once: \"seconds[:shield[:offset]]\": the last other player's shields\n"
		"set (3 is an overshield) and stood offset (default 1.2) along x from the\n"
		"first (they look along +x: negative faces the blow). For BALL MELEE tests." },
	{ "debug.network_test_ball_melee", _config_boolean, "false", "HALO_NETWORK_TEST_BALL_MELEE", _environment_value,
		_platform_all,
		"An automated test host's gametype gets BALL MELEE LETHAL (for built-in\n"
		"gametypes, such as a juggernaut game)." },
	{ "debug.network_test_silent", _config_string, "\"\"", "HALO_NETWORK_TEST_SILENT", _environment_value, /* AE hook */
		_platform_all,
		"An automated test host's gametype's SILENT MOVEMENT and SILENT WEAPONS:\n"
		"\"MOVEMENT,WEAPONS\" or one for both, each normal, just_me or silent;\n"
		"empty leaves the gametype's (the muted counts are logged as they grow)." },
	{ "debug.bot_links", _config_boolean, "true", "HALO_BOT_LINKS", _environment_value, _platform_all, /* AE hook */
		"Bots take teleporters and the map's layout jumps (bot jump lines) on\n"
		"their way when that is shorter; false for tests of how they did without\n"
		"(the teleports are still counted on halo.log's \"bots: travel\" line)." },
	{ "debug.bot_hints", _config_boolean, "false", "HALO_BOT_HINTS", _environment_set_is_true, _platform_all, /* AE hook */
		"For map layout authors: log the map's layout header line, each of\n"
		"player 1's jumps as a ready \"bot jump at ... to ...\" line and a\n"
		"\"bot avoid\" line where player 1 crouches still a second." },
	{ "debug.bot_events", _config_boolean, "false", "HALO_BOT_EVENTS", _environment_set_is_true, _platform_all, /* AE hook */
		"Log each bot's fight events (target seen, shots, hits, melee, strafe, crouch,\n"
		"kills, deaths, a position each second) as \"bot event:\" lines, for\n"
		"tools/ae_test/bot_report.py." },
	{ "debug.no_map_volumes", _config_boolean, "false", "HALO_NO_MAP_VOLUMES", _environment_set_is_true, _platform_all, /* AE hook */
		"Every map plays as its file is: no kill from a trigger volume named as a kill\n"
		"zone, no lift between volumes named TP<letter>. A map read from MCC's files (a\n"
		"Workshop map too) never gets the lifts; its kill zones kill. The host's." },
	{ "debug.bot_runner", _config_boolean, "false", "HALO_BOT_RUNNER", _environment_set_is_true, _platform_all, /* AE hook */
		"Tests: in a local game with bots, the host's first local player is played by a\n"
		"bot brain at the game's bot skill (its action is a bot's, not its pad's), so a\n"
		"headless run has a player who fights. Off: the player's own controls." },
	{ "debug.objective_log", _config_string, "\"\"", "HALO_OBJECTIVE_LOG", _environment_value, /* AE hook */
		_platform_all,
		"Log the objective modes (capture the flag, oddball, king of the hill and\n"
		"territories, bomb and search and destroy) as \"ae obj:\" lines in debug.txt,\n"
		"for tools/ae_test/obj_report.py: off (empty), events (flags, balls, hill,\n"
		"bomb, rounds, a bot's job changes), snap (+ the state each second) or full\n"
		"(+ every player each second). debug.bot_events turns on full. The host's." },
	{ "debug.match_film", _config_string, "\"off\"", "HALO_MATCH_FILM", _environment_value, /* AE hook */
		_platform_all,
		"Write a match film for each game this machine hosts, to a file of its own\n"
		"in the films folder of the config folder: where every player and bot is ten\n"
		"times a second, and the game's events (spawns, deaths, kills, damage, shots,\n"
		"the objectives). off (the default); people: a game is recorded once a person\n"
		"(not a bot) is in it: one that began with bots only starts its film then,\n"
		"with a spawn line for everyone alive;\n"
		"all: every game, one of bots only too (on is the same). The host's only." },
	{ "debug.match_film_budget_mb", _config_integer, "2000", "HALO_MATCH_FILM_BUDGET_MB", _environment_value, /* AE hook */
		_platform_all,
		"The films folder's size in megabytes (at least 100): when a film is opened or\n"
		"closed and the folder is over it, the oldest films are removed, never the one\n"
		"being written." },
	{ "debug.hit_feedback", _config_boolean, "false", "HALO_HIT_FEEDBACK", _environment_set_is_true, _platform_all, /* AE hook */
		"For tests and quick launches: every multiplayer game plays HIT FEEDBACK:\n"
		"ARENA EVOLVED, whatever its gametype says (this machine's drawing only)." },
	{ "debug.arena_audit", _config_boolean, "false", "HALO_ARENA_AUDIT", _environment_set_is_true, _platform_all, /* AE hook */
		"For checking the gametypes: once the arena gametypes are seeded, write\n"
		"every field of each one (and of the stock gametypes) to the save root's\n"
		"z/arena_audit.tsv, for tools/ae_gametype_audit.py." },
	{ "debug.network_test_melee", _config_boolean, "false", "HALO_NETWORK_TEST_MELEE", _environment_value,
		_platform_all,
		"With debug.network_test_shoot, each player strikes with the weapon's melee\n"
		"blow instead of its projectile." },
	{ "debug.network_test_flags", _config_integer, "0", "HALO_NETWORK_TEST_FLAGS", _environment_value,
		_platform_all,
		"Bits an automated test host sets in its game variant's flags (the port's\n"
		"gametype options, game_engine.h: 65536 no fall damage; health 524288 REACH,\n"
		"1048576 HALO 3, 1572864 HALO 2)." },
	{ "debug.network_test_gametype", _config_string, "\"\"", "HALO_NETWORK_TEST_GAMETYPE", _environment_value,
		_platform_all,
		"An automated test host's gametype: a custom one of the save root, by its\n"
		"stored name (with its PC options, as picking it in the menus does), in\n"
		"place of the built-in one; not found, the built-in one. Empty for none.\n"
		"(Looking seeds the Arena Evolved gametypes into the save root in use:\n"
		"set HALO_SAVE_ROOT for tests.)" },
	{ "debug.waypoint_icons", _config_string, "\"\"", "HALO_WAYPOINT_ICONS", _environment_value, /* AE hook */
		_platform_all,
		"For the automated tests of the item waypoints' pictures\n"
		"(display.waypoint_style): \"no_sheet\" plays as a map whose HUD has no\n"
		"messaging icons, \"bad_sequence\" as one whose weapons name a picture\n"
		"its sheet has not: every weapon's waypoint shows its text. Empty for\n"
		"the map's own." },
	{ "debug.network_test_pack_loadout", _config_string, "\"\"", "HALO_NETWORK_TEST_PACK_LOADOUT", _environment_value, /* AE hook */
		_platform_all,
		"An automated test host's gametype uses the weapon pack in its custom\n"
		"loadout: primary, secondary or both (the stock values stay an assault rifle\n"
		"and a pistol, the fallbacks); primary2, secondary2 the second named pack's\n"
		"weapon; first_second the first's and the second's; second_first the second's\n"
		"and the first's. Empty for none." },
	{ "debug.network_test_pack_map_spawns", _config_boolean, "false", "HALO_NETWORK_TEST_PACK_MAP_SPAWNS", _environment_value, /* AE hook */
		_platform_all,
		"An automated test host's gametype uses the weapon packs and has their MAP\n"
		"SPAWNS (the map's pistols spawn the battle rifle, its assault rifles the\n"
		"SMG, where those packs are named). A test switch: no gametype has it." },
	{ "debug.network_test_weapon_packs", _config_integer, "0", "HALO_NETWORK_TEST_WEAPON_PACKS", _environment_value, /* AE hook */
		_platform_all,
		"An automated test host's gametype names these weapon packs, a mask of\n"
		"their slots: 1 the battle rifle, 2 the SMG, 4 the silenced SMG, 8 the\n"
		"carbine (3: the BR and the SMG); slots 9-16 from 256 (256 the 9th).\n"
		"0: the battle rifle alone, when a pack option above is set." },
	{ "debug.network_test_pack_start", _config_integer, "0", "HALO_NETWORK_TEST_PACK_START", _environment_value, /* AE hook */
		_platform_all,
		"An automated test host's gametype starts everyone with this weapon pack's slot\n"
		"(1-16: the START byte, how slots 9 and up start) as the primary weapon. 0: the\n"
		"loadout the other options give. A test aid." },
	{ "debug.weapon_pack_file", _config_string, "\"\"", "HALO_WEAPON_PACK_FILE", _environment_value, /* AE hook */
		_platform_all,
		"A weapon pack read in place of packs\\ae_battle_rifle.aepack (tests: variants\n"
		"and refusals). An Xbox path, not a path of this computer: it starts d:\\, the\n"
		"data root (d:\\pack_file\\x.aepack is pack_file/x.aepack beside maps/). Its\n"
		"SHA-256 names it as any pack's does. Empty for the packs folder's." },
	{ "debug.weapon_pack_ground", _config_boolean, "false", "HALO_WEAPON_PACK_GROUND", _environment_value, /* AE hook */
		_platform_all,
		"For automated tests' pictures: one more of the weapon pack's weapon lies a\n"
		"step ahead of each local player who spawns with it, and of one who spawns\n"
		"without it in a game that asks for the pack (BATTLE RIFLE ON MAP: the swap\n"
		"prompt, or a pickup). Only on a host or with no network game; a client in\n"
		"another's game ignores it." },
	{ "debug.weapon_pack_table_limit", _config_integer, "0", "HALO_WEAPON_PACK_TABLE_LIMIT", _environment_value, /* AE hook */
		_platform_all,
		"For automated tests of a full tag table: the most tags a map and a weapon\n"
		"pack's own may have together, below the built-in 49152 (0xC000); a map\n"
		"past it refuses the pack. 0 for the built-in limit." },
	{ "debug.digits", _config_string, "\"\"", "HALO_DEBUG_DIGITS", _environment_value, /* AE hook */
		_platform_all,
		"For the automated tests of the HUD's counter digits (ae_hud_digits.c): the\n"
		"text (digits, \":\" and spaces) drawn in magenta at 24 px in the first view's\n"
		"top left, and its measures in the log." },
	{ "debug.lone_pad_first", _config_boolean, "false", "HALO_DEBUG_LONE_PAD_FIRST", _environment_value, /* AE hook */
		_platform_all,
		"For test launches (ae_platform.c): in split screen a lone gamepad stays\n"
		"player 1's, with the keyboard, and player 2 stands with no input. Off:\n"
		"the keyboard is player 1 and the lone gamepad player 2." },
	{ "debug.ds5_log", _config_boolean, "false", "HALO_DEBUG_DS5_LOG", _environment_value, /* AE hook */
		_platform_all,
		"A DualSense's effects in debug.txt (ae_ds5.c): the bytes written, what\n"
		"each player's triggers and lightbar are asked for as it changes, the\n"
		"rumble, each weapon tag's kind once a map." },
	{ "debug.ae_panel_primitives", _config_boolean, "false", "HALO_DEBUG_AE_PANEL_PRIMITIVES", _environment_value, /* AE hook */
		_platform_all,
		"For the automated tests of the AE panels (ae_panel_draw.c): one of each of\n"
		"their primitives on a grey plate in the first view, and their places in the\n"
		"log." },
	{ "debug.ae_panel_log", _config_boolean, "false", "HALO_DEBUG_AE_PANEL_LOG", _environment_value, /* AE hook */
		_platform_all,
		"For the automated tests of the AE panels (ae_panel_engine.c): every 2\n"
		"seconds, one line per local player of what the ammo, grenade, shield and\n"
		"health panels read from the game. Only this machine's log." },
	{ "debug.ae_panel_powerups", _config_string, "\"\"", "HALO_DEBUG_AE_PANEL_POWERUPS", _environment_value, /* AE hook */
		_platform_all,
		"For the automated tests of the AE panels (ae_panel_engine.c): an automated\n"
		"test host gives its first player the overshield or camo at these seconds of\n"
		"game time (\"overshield:10,camo:20\"); empty never." },
	{ "debug.ae_panel_state", _config_string, "\"\"", "HALO_DEBUG_AE_PANEL_STATE", _environment_value, /* AE hook */
		_platform_all,
		"For the automated tests and pictures of the AE panels (ae_panels.c): a\n"
		"state drawn over the game's (low, empty, overheated, shield_low,\n"
		"shield_down, overshield1, overshield2, camo, buffs, health_low,\n"
		"script_blink: the scripts' health, shield and sensor blink)." },
	{ "debug.ae_message_test", _config_string, "\"\"", "HALO_DEBUG_AE_MESSAGE_TEST", _environment_value, /* AE hook */
		_platform_all,
		"For the automated tests and pictures of HUD STYLE AE's message lines\n"
		"(ae_hud_messages.c): a comma list of the game's own messages to set:\n"
		"vehicle (a vehicle's enter prompt), swap (a swap prompt for the player's\n"
		"weapon), long (a long custom prompt with a button picture), pickup (an\n"
		"ammunition line every 4 s). wrap2x breaks lines at twice the ammo\n"
		"group's width; bigicons draws the pictures 1.36 x taller; ce draws the\n"
		"lines as before (CE's own, smaller). A log line of the lines' places\n"
		"every 2 seconds." },
	{ "debug.ae_panel_seat", _config_string, "\"\"", "HALO_DEBUG_AE_PANEL_SEAT", _environment_value, /* AE hook */
		_platform_all,
		"For the automated tests of the AE panels (ae_panel_engine.c): an automated\n"
		"test host seats its first player in a vehicle (\"ghost:driver:8\",\n"
		"\"warthog:gunner:8\": the vehicle's tag, the seat, the second)." },
	{ "debug.score_strip_log", _config_boolean, "false", "HALO_DEBUG_SCORE_STRIP_LOG", _environment_value, /* AE hook */
		_platform_all,
		"For the automated tests of the score strip (ae_strip_engine.c): every 5\n"
		"seconds of game time, one line per local player of what the strip says.\n"
		"Any machine; only this machine's log." },
	{ "debug.bomb_bar", _config_string, "\"\"", "HALO_DEBUG_BOMB_BAR", _environment_value, /* AE hook */
		_platform_all,
		"For the automated tests of Bomb's PLANTING / DEFUSING bar (HUD STYLE AE,\n"
		"ae_score_strip.c): the first view shows it whenever its strip does\n"
		"(\"planting:0.6\", \"defusing:0.35\": the label, how far)." },
	{ "debug.smoke_test_drop", _config_integer, "0", "HALO_SMOKE_TEST_DROP", _environment_value, /* AE hook */
		_platform_all,
		"For testing the AE smoke grenade (ae_smoke_grenade.c): this many seconds\n"
		"into a game that plays it, a smoke grenade is dropped 7 world units in\n"
		"front of the first local player (0: none)." },
	{ "debug.bomb_blast_look", _config_integer, "0", "HALO_BOMB_BLAST_LOOK", _environment_value, /* AE hook */
		_platform_all,
		"For the owner's pick of SEARCH AND DESTROY's blast (ae_bomb_pack.c):\n"
		"1 the tank shell, 2 the super rocket, 3 the warthog's fireball, from\n"
		"the bomb pack (0: the owner's pick, 3). Any machine; only what it draws." },
	{ "debug.bomb_pickup_sound", _config_string, "\"\"", "HALO_BOMB_PICKUP_SOUND", _environment_value, /* AE hook */
		_platform_all,
		"For the owner's pick of SEARCH AND DESTROY's pickup tone\n"
		"(ae_bomb_feedback.c): a sound tag of the map's, as\n"
		"sound/sfx/ui/pickup_health; empty, the bomb pack's chirp-chirp, else\n"
		"the bomb's beeps (debug.bomb_pickup_beeps)." },
	{ "debug.speed_readout", _config_boolean, "false", "HALO_SPEED_READOUT", _environment_value, /* AE hook */
		_platform_all,
		"DEV MODE: the performance line ends with player 1's ground speed in\n"
		"world units a second, how far the move stick is pushed and how far\n"
		"down the crouch is: \"SPEED 2.25 WU/S  STICK 100%  CROUCH 0%\"." },
	{ "debug.player_speed_percent", _config_integer, "0", "HALO_PLAYER_SPEED_PERCENT", _environment_value, /* AE hook */
		_platform_all,
		"DEV MODE, for trying a movement speed: the players' speed on foot in\n"
		"percent (50 to 150). Only in a game with no other machine in it." },
	{ "debug.spike_ghost", _config_string, "\"\"", "HALO_SPIKE_GHOST", _environment_value, _platform_all, /* AE hook */
		"A developer's test option: CMT's ghost in place of the map's,\n"
		"\"evolved\" or \"h1\" (a test vehicle pack's); empty, the map's." },
	{ "debug.bomb_pickup_beeps", _config_string, "\"\"", "HALO_BOMB_PICKUP_BEEPS", _environment_value, /* AE hook */
		_platform_all,
		"For the owner's pick of SEARCH AND DESTROY's pickup beeps\n"
		"(ae_bomb_feedback.c): the ticks after the pickup each beep plays\n"
		"(\"0 4\"), without the bomb pack's chirp-chirp; empty, the default." },
	{ "debug.weapon_log", _config_boolean, "false", "HALO_WEAPON_LOG", _environment_value, /* AE hook */
		_platform_all,
		"For automated tests of the battle rifle (ae_burst_rifle.c): each round it\n"
		"fires (its burst, the tick, the magazine), each burst's distance from the\n"
		"last, and the zoomed view's angle. Any machine; only this machine's log." },
	{ "debug.dump_bitmap", _config_string, "\"\"", "HALO_DUMP_BITMAP", _environment_value, /* AE hook */
		_platform_all,
		"For tests: a part of a bitmap tag's name (burning flame). The first time\n"
		"that bitmap is ready to draw, its decoded pixels go to dump_bitmap.<tag>.ce.raw\n"
		"or dump_bitmap.<tag>.mcc.raw in the current folder, and the log says its size,\n"
		"format and checksum. Empty is off." },
	{ "debug.crosshair_rule", _config_string, "\"\"", "HALO_CROSSHAIR_RULE", _environment_value, /* AE hook */
		_platform_all,
		"For automated tests of CROSSHAIR (ae_crosshair.c): \"off\" or \"on\" stands for the\n"
		"gametype's CUSTOM CROSSHAIRS rule, whatever the game's is; empty the game's." },
	{ "debug.zoom_force", _config_string, "\"\"", "HALO_ZOOM_FORCE", _environment_value, _platform_all, /* AE hook */
		"For automated tests of the reticles: \"1\" or \"2\" holds every local player's\n"
		"weapon at that zoom level (one that has it), so a headless game shows the zoomed\n"
		"reticle; empty for none." },
	{ "debug.reticle_force_state", _config_string, "\"\"", "HALO_RETICLE_FORCE_STATE", _environment_value, /* AE hook */
		_platform_all,
		"For automated tests of CROSSHAIR (ae_crosshair.c): \"enemy\" or \"ally\" draws the\n"
		"crosshair as if one were under the aim, so the red and green that win over\n"
		"the chosen colour can be shot; empty none." },
	{ "debug.reticle_growth", _config_integer, "-1", "HALO_RETICLE_GROWTH", _environment_value, /* AE hook */
		_platform_all,
		"For the owner's tests of the AE rifles' reticle growth a shot\n"
		"(ae_reticle_growth.c): its peak, a percent of the reticle's size (0 none);\n"
		"-1, the rifle's own (the default). The HUD only: the spread is not changed." },
	{ "debug.burst_autofire", _config_integer, "0", "HALO_BURST_AUTOFIRE", _environment_value, /* AE hook */
		_platform_all,
		"For automated tests of the battle rifle's cadence: a local player holding\n"
		"it pulls the trigger by itself, 1 again as soon as the rifle allows, 2 once\n"
		"in the middle of each recovery (lost) and again half a second after it.\n"
		"Only on a host or with no network game; a client in another's game ignores\n"
		"it (logged). The pulls are the host's own, not its player's input: other\n"
		"machines in a network game do not see these bursts. 0 off." },
	{ "debug.weapon_hit_log", _config_boolean, "false", "HALO_WEAPON_HIT_LOG", _environment_value, /* AE hook */
		_platform_all,
		"For automated tests of the battle rifle's damage: each round of this\n"
		"machine's players that hits an object (head or not, shield and body\n"
		"before and after, dead). Any machine; only this machine's log. The\n"
		"numbers are a host's or a game without network: a client deals no damage." },
	{ "debug.waypoint_log", _config_boolean, "false", "HALO_WAYPOINT_LOG", _environment_value, _platform_all,
		"For the automated tests of the power items' waypoints: each second, per\n"
		"view and entry in its window, whether it is on screen, LINE OF SIGHT's\n"
		"ray, and whether it is drawn; and each item call muted at LINE OF SIGHT." },
	{ "debug.network_test_loadout", _config_string, "\"\"", "HALO_NETWORK_TEST_LOADOUT", _environment_value,
		_platform_all,
		"An automated test host's custom loadout: \"primary,secondary\" as the\n"
		"gametype editor's weapon numbers (0 none, 2 assault rifle, 3 pistol, 4\n"
		"shotgun, 5 sniper rifle, 6 rocket launcher...); empty: the gametype's." },
	{ "debug.network_test_auto_balance", _config_boolean, "false", "HALO_NETWORK_TEST_AUTO_BALANCE",
		_environment_value, _platform_all,
		"An automated test host turns its gametype's AUTO TEAM BALANCE on (a team\n"
		"game whose players all joined red, NHE EXTRAS, then starts)." },
	{ "debug.network_test_pickup_give", _config_boolean, "false", "HALO_NETWORK_TEST_PICKUP_GIVE",
		_environment_value, _platform_all,
		"With debug.network_test_pickup, an automated test host puts the weapon the\n"
		"last player stands on in its inventory two seconds on (a host pickup)." },
	{ "debug.network_test_kill_host", _config_boolean, "false", "HALO_NETWORK_TEST_KILL_HOST", _environment_value,
		_platform_all,
		"An automated test host's kill (debug.network_test_kill) kills its local player\n"
		"1 instead, by another of its local players (split screen)." },
	{ "debug.item_log", _config_boolean, "false", "HALO_ITEM_LOG", _environment_value, _platform_all,
		"For the automated tests of DROP SECONDARY: each item a unit drops (its\n"
		"owned time, the rule) and each item the 30 second purge deletes." },
	{ "debug.los_test_blink", _config_boolean, "false", "HALO_LOS_TEST_BLINK", _environment_value, _platform_all,
		"For the automated tests of LINE OF SIGHT: every other second of game time\n"
		"nothing counts as in sight, so the logs show the 0.3 s hold ending." },
	{ "debug.set_display_name", _config_string, "\"\"", "HALO_DEBUG_SET_DISPLAY_NAME", _environment_value,
		_platform_all,
		"For the automated tests of own gametypes' display names: \"STORED=DISPLAY\"\n"
		"gives the saved gametype of that stored name that display name, once at the\n"
		"start (logged). Empty: nothing. Never on a real save root." },
	{ "debug.display_name_log", _config_boolean, "false", "HALO_DISPLAY_NAME_LOG", _environment_value,
		_platform_all,
		"For the automated tests of own gametypes' display names: a log line each time a\n"
		"gametype file is read for one, and at the start of a game the name the\n"
		"lobby and scoreboard show for its gametype." },
	{ "debug.arena_test_migration", _config_integer, "0", "HALO_ARENA_TEST_MIGRATION", _environment_value,
		_platform_all,
		"For the automated tests of the seeded gametypes' migrations: 1 adds a\n"
		"value update after the last revision (AE TEAM SLY's score 50 -> 51, in\n"
		"place); 2 the same, its write failing on purpose. 0: none. Never on a\n"
		"real save root." },
	{ "debug.network_test_local_players", _config_integer, "1", "HALO_NETWORK_TEST_LOCAL_PLAYERS", _environment_value,
		_platform_all,
		"The players an automated test host has on its own machine (split screen,\n"
		"1 to 4; the last controller's added first)." },
	{ "debug.network_test_profiles", _config_boolean, "true", "HALO_NETWORK_TEST_NO_PROFILES", _environment_set_is_false,
		_platform_all,
		"An automated test host's local players play with a profile, as a lobby's\n"
		"do: player 1's last used, else the first saved; false: with none (the\n"
		"default profile's settings, players 2-4 with no profile of their own)." },
	{ "debug.benchmark", _config_string, "\"\"", "HALO_BENCHMARK", _environment_value, /* AE hook */
		_platform_all,
		"A benchmark run, the same each time (port/linux/game/benchmark.c, from Halo\n"
		"Content Evolved): \"standard\" plays Blood Gulch, Damnation, Sidewinder and\n"
		"Chill Out 15 seconds each, a local Slayer game with debug.benchmark_bots bots,\n"
		"the view turning, and writes the frame rates to benchmark.txt in the data\n"
		"folder; or a list of map:seconds (\"bloodgulch:15,a30:30\"; a campaign level\n"
		"a10 to d40 by name). Empty: none, the game as it is." },
	{ "debug.benchmark_bots", _config_integer, "15", "HALO_BENCHMARK_BOTS", _environment_value, /* AE hook */
		_platform_all,
		"The computer players in the benchmark's multiplayer games (0 to 120)." },
	{ "debug.benchmark_manual", _config_boolean, "false", "HALO_BENCHMARK_MANUAL", _environment_set_is_true, /* AE hook */
		_platform_all,
		"The benchmark leaves the player's view to the player rather than turning\n"
		"it, to measure the game as it is played (the player still cannot be hurt)." },
	{ "debug.benchmark_weapon", _config_string, "\"\"", "HALO_BENCHMARK_WEAPON", _environment_value, _platform_all,
		"Everyone in the benchmark's multiplayer games starts with this weapon, with\n"
		"no others on the map, playing to 1000 kills: \"assault_rifle\", \"pistol\",\n"
		"\"shotgun\", \"sniper_rifle\", \"rocket_launcher\", \"plasma_pistol\",\n"
		"\"plasma_rifle\" or \"needler\". Empty: the map's weapons, as usual." },
	{ "debug.benchmark_quit", _config_boolean, "true", "HALO_BENCHMARK_QUIT", _environment_value, /* AE hook */
		_platform_all,
		"Quit the game once the benchmark is done; false goes back to the main\n"
		"menu." },
	{ "debug.core_dump_tick", _config_integer, "0", "HALO_CORE_DUMP_TICK", _environment_value, _platform_all,
		"A core of the first level played (d:\\core\\game_state_<address>.bin,\n"
		"named for where the game state is) written at this game tick, for\n"
		"comparing saved games across runs; 0 for none." },
	{ "debug.core_load", _config_string, "\"\"", "HALO_CORE_LOAD", _environment_value, _platform_all,
		"A core (a file in d:\\core, as debug.core_dump_tick writes) loaded into\n"
		"the first level played at debug.core_dump_tick, in place of writing\n"
		"one: a core of a run whose window lay elsewhere, for trying saved games\n"
		"across windows; empty for none." },
	{ "debug.capture_on_event", _config_string, "\"\"", "HALO_CAPTURE_ON_EVENT", _environment_value, /* AE hook */
		_platform_all,
		"Test hook, off while empty: a comma list of game events that each save a\n"
		"screenshot shortly after (screenshots/, a \"test capture\" line in the log):\n"
		"hud (a HUD message), start, pickup, kill, death, postgame, dead_ally (a\n"
		"DEAD ALLY MARKER first seen), hit_marker, hit_marker_kill (DEV MODE's). A\n"
		"kind may need a text: hud:Spree." },
	{ "debug.test_verdict_file", _config_string, "\"\"", "HALO_TEST_VERDICT_FILE", _environment_value, /* AE hook */
		_platform_all,
		"Test hook, off while empty: F7 (PASS) and F8 (FAIL) append a line \"<date> <time>\n"
		"<test name> PASS|FAIL\" to this file and quit the game (the batch runner then\n"
		"starts the next test); the name is debug.test_name." },
	{ "debug.test_verdict_auto", _config_string, "\"\"", "HALO_TEST_VERDICT_AUTO", _environment_value, /* AE hook */
		_platform_all,
		"With debug.test_verdict_file: \"PASS:30\" or \"FAIL:30\" writes that verdict by itself\n"
		"30 seconds after the start (the batch runner's own checks, no key to press)." },
	{ "debug.test_name", _config_string, "\"\"", "HALO_TEST_NAME", _environment_value, /* AE hook */
		_platform_all,
		"The test's name in the line debug.test_verdict_file's keys write." },
	{ "debug.scoreboard_shown", _config_boolean, "false", "HALO_DEBUG_SCOREBOARD_SHOWN", _environment_value, /* AE hook */
		_platform_all,
		"Test hook: every view's scoreboard stays shown in a game, as with BACK (Tab)\n"
		"held, for screenshots of it." },
	{ "debug.network_test_all_weapons", _config_boolean, "false", "HALO_NETWORK_TEST_ALL_WEAPONS", _environment_value, /* AE hook */
		_platform_all,
		"An automated test host runs cheat_all_weapons for its first local player a second after\n"
		"each spawn (the map's weapon list around them), and logs the list." },
	{ "debug.network_test_quit", _config_real, "0.0", "HALO_NETWORK_TEST_QUIT", _environment_value, _platform_all,
		"This many seconds into an automated test game controller 1's player\n"
		"quits, as their pause menu's QUIT does (split screen: the others stay); 0 never." },
	{ "debug.network_test_chat", _config_real, "0.0", "HALO_NETWORK_TEST_CHAT", _environment_value, _platform_all,
		"This many seconds into an automated test game each machine's player\n"
		"says a chat line to everyone, then to the team and to the vehicle (the\n"
		"host seats the last two players in one first), then the host mutes and\n"
		"unmutes a player, refuses a link and turns the chat off, and the\n"
		"clients type on the on-screen keyboard (port/linux/NETCODE.md); 0 never." },
	{ "debug.network_test_say", _config_string, "\"\"", "HALO_NETWORK_TEST_SAY", _environment_value, _platform_all, /* AE hook */
		"An automated test game's client says these chat lines to everyone at\n"
		"these game seconds: \"20:!nominate hang;40:!extend\" (; between lines)." },
	{ "debug.network_test_name", _config_string, "\"\"", "HALO_NETWORK_TEST_NAME", _environment_value, _platform_all,
		"The name this machine's player takes in an automated test game (ASCII);\n"
		"empty keeps its profile's." },
	{ "debug.network_test_pickup_weapon", _config_string, "\"\"", "HALO_NETWORK_TEST_PICKUP_WEAPON", _environment_value,
		_platform_all,
		"The weapon network_test_pickup stands the player on: the first whose tag\n"
		"name has this in it (\"sniper\", say); empty any." },
	{ "debug.network_test_cues", _config_string, "\"\"", "HALO_NETWORK_TEST_CUES", _environment_value, _platform_all,
		"Console lines an automated test runs at a game second, from the first tick\n"
		"every player of debug.network_test_cue_players has a unit:\n"
		"\"<second> <line>|<second> <line>...\" (the host's, or a game of one machine;\n"
		"not on the web)." },
	{ "debug.network_test_cue_players", _config_integer, "1", "HALO_NETWORK_TEST_CUE_PLAYERS", _environment_value,
		_platform_all,
		"The players debug.network_test_cues waits for." },
	{ "debug.network_test_public", _config_boolean, "false", "HALO_NETWORK_TEST_PUBLIC", _environment_value,
		_platform_all,
		"The network test's host lists its game in the server browser, as Create\n"
		"Game > Internet's PUBLIC does (debug.network_test \"browse\" joins it)." },
	{ "debug.network_bots", _config_boolean, "true", "HALO_NETWORK_BOTS", _environment_value, _platform_all, /* AE hook */
		"The host's bots (bots.count, up to 120) in every network game it hosts,\n"
		"LAN and internet: past its three free controllers they sit on machines of\n"
		"the host's own (four each), \"BOT \" before their names; a team game whose\n"
		"players are odd gets one more at the start, for even teams. Off: up to 3,\n"
		"in LAN games only (0.3.6). halo.log has their brain's time a minute." },
	{ "debug.telnet_console", _config_boolean, "false", "HALO_TELNET_CONSOLE", _environment_set_is_true, _platform_all,
		"A console on 127.0.0.1 (telnet_console_port), with no password." },
	{ "debug.telnet_console_port", _config_integer, "2323", "HALO_TELNET_CONSOLE_PORT", _environment_value,
		_platform_all,
		"The telnet console's port." },
	{ "debug.log_addresses", _config_boolean, "false", "HALO_LOG_ADDRESSES", _environment_set_is_true, _platform_all,
		"Write full internet addresses in debug.txt and the console. Do not post\n"
		"a debug.txt written with this on." },
	{ "debug.touch_targets", _config_boolean, "false", "HALO_TOUCH_TARGETS", _environment_set_is_true, _platform_all,
		"Outline the menus' tap targets and log each tap." },
	{ "debug.solo_game", _config_boolean, "false", "HALO_SOLO_GAME", _environment_set_is_true, _platform_all,
		"Let a system link or split screen game start with one player." },
	{ "debug.network_latency", _config_real, "0.0", "HALO_NETWORK_LATENCY", _environment_value, _platform_all,
		"Milliseconds to delay everything received; 0 none." },
	{ "debug.network_loss", _config_real, "0.0", "HALO_NETWORK_LOSS", _environment_value, _platform_all,
		"Percent of received datagrams to drop; 0 none." },
	{ "debug.network_corrupt", _config_real, "0.0", "HALO_NETWORK_CORRUPT", _environment_value, _platform_all,
		"Percent of received datagrams to damage; 0 none." },
	{ "debug.network_corrupt_stream", _config_real, "0.0", "HALO_NETWORK_CORRUPT_STREAM", _environment_value,
		_platform_all,
		"Percent of stream reads to damage; 0 none." },
	{ "debug.network_corrupt_after", _config_real, "0.0", "HALO_NETWORK_CORRUPT_AFTER", _environment_value,
		_platform_all,
		"Seconds after the start before anything is damaged." },
	{ "debug.riding_damage_speed", _config_real, "0.0", "HALO_RIDING_DAMAGE_SPEED", _environment_value, _platform_all,
		"Riding: the closing speed (world units a tick) above which a vehicle\n"
		"still hurts a player who just left it; 0 takes twice the player's own\n"
		"run and jump speed." },
	{ "debug.riding_teleport_step", _config_real, "4.0", "HALO_RIDING_TELEPORT_STEP", _environment_value, _platform_all,
		"Riding: a vehicle that moves further in one update is teleported; its\n"
		"riders are not carried along but put in the air from it, keeping\n"
		"their motion, as if they had jumped." },
	{ "debug.riding_moved_alone", _config_real, "0.25", "HALO_RIDING_MOVED_ALONE", _environment_value, _platform_all,
		"Riding: a rider this far from where it ended its last tick was moved\n"
		"by something else, and is put in the air from the vehicle, keeping\n"
		"its motion, as if it had jumped." },
	{ "debug.riding_transition_leash", _config_real, "0.25", "HALO_RIDING_TRANSITION_LEASH", _environment_value, _platform_all,
		"Riding: the host's position allowance in world units during takeoff\n"
		"and landing disagreement; never a velocity or accumulated movement\n"
		"allowance. Non-finite or negative values mean none." },
	{ "debug.riding_look_carry", _config_boolean, "true", "HALO_RIDING_LOOK_CARRY", _environment_value, _platform_all,
		"Riding: the vehicle's turn turns the rider's view; false keeps the\n"
		"view where the player put it (a test aid)." },
	{ "debug.riding_air_grip", _config_real, "0.045", "HALO_RIDING_AIR_GRIP", _environment_value, _platform_all,
		"Riding: how much, each tick, the motion of a player in the air over\n"
		"the vehicle they left may change to follow its turns and its speed\n"
		"back up to the speed they jumped with, or inside a vehicle that\n"
		"encloses them any speeding up (world units a tick); a slowing\n"
		"vehicle is followed at once, never ahead of it." },
	{ "debug.riding_enclosure_grace_ticks", _config_real, "4", "HALO_RIDING_ENCLOSURE_GRACE_TICKS", _environment_value,
		_platform_all,
		"Riding: how many player ticks in a row a rider standing in an enclosed\n"
		"vehicle may miss its cabin test (sliding about) before the cabin counts\n"
		"as open (0 to 30)." },
	{ "debug.test_input", _config_string, "\"\"", "HALO_TEST_INPUT", _environment_value, _platform_all,
		"\"bot:<seed>\" plays controller 1 with a scripted pattern (automated\n"
		"network tests); \"look:<seed>\" stands still, only turning and looking\n"
		"up and down; \"menu:<buttons>\" presses menu buttons one a second (a,\n"
		"b, x, y, up, down, left, right, start, back, lb, rb, lt, rt or wait,\n"
		"separated by spaces or commas), for testing the menus; empty for none." },
	{ "debug.virtual_gamepads", _config_integer, "0", "HALO_VIRTUAL_GAMEPADS", _environment_value, _platform_desktop,
		"Attach this many SDL virtual gamepads (0 to 4), which the game takes for\n"
		"gamepads plugged in, for testing split screen; debug.virtual_gamepad_script\n"
		"drives them." },
	{ "debug.virtual_gamepad_script", _config_string, "\"\"", "HALO_VIRTUAL_GAMEPAD_SCRIPT", _environment_value,
		_platform_desktop,
		"What debug.virtual_gamepads press: \"<seconds> <pad> <what>; ...\", the\n"
		"seconds from when the network lobby first opens, the pad 1 to 4 (0: the\n"
		"keyboard, a SPACE and start Enter), and a button (a, b, x, y, start, back,\n"
		"up, down, left, right, lb, rb, lt, rt: pressed for 150 ms),\n"
		"\"walk\" (the sticks move from then on) or \"still\"." },
	{ "debug.bot_trace", _config_integer, "0", "HALO_BOT_TRACE", _environment_value, _platform_all,
		"Log each bot's state (bots.count) every this many seconds: where it is\n"
		"and goes, its path, target and weapon; 0 never." },
	{ "debug.bot_nav_show", _config_integer, "0", "HALO_BOT_NAV_SHOW", _environment_value, _platform_all, /* AE hook */
		"DEV MODE: draw the bots' vehicle navigation in the world: 1 the nav file's routes,\n"
		"2 also the obstacles, closed ground, drive troubles and each driver's path;\n"
		"0 off. The dev console's \"nav show off|routes|all\" changes it mid-game." },
	{ "debug.bot_vehicles", _config_integer, "1", "HALO_BOT_VEHICLES", _environment_value, _platform_all, /* AE hook */
		"Bots and vehicles: 0 they leave them alone, 1 they take a Warthog's or a\n"
		"turret's gun and ride with a teammate, and drive a Warthog or Ghost on\n"
		"Blood Gulch only (the default), 2 they also drive on every other map (a\n"
		"test: not good enough to play yet)." },
	{ "debug.bots_drive_classic", _config_boolean, "false", "HALO_BOTS_DRIVE_CLASSIC", _environment_set_is_true, _platform_all, /* AE hook */
		"Bots at a vehicle's wheel drive by the 0.8 rules: full speed until a few\n"
		"units before a sharp turn. Off (the default), they plan their speed ahead\n"
		"of corners and the goal and coast or brake to it, and their routes keep\n"
		"off the spots where drivers wedged earlier in the game. Read each tick: the dev\n"
		"console's \"config debug.bots_drive_classic on|off\" changes it mid-game.\n"
		"debug.bot_events logs both modes' drive_stats counters once a minute." },
	{ "bots.drive_obstacles", _config_boolean, "true", "HALO_BOT_DRIVE_OBSTACLES", _environment_value, _platform_all, /* AE hook */
		"Bots at a vehicle's wheel know the map's scenery (rocks, trees, bushes, base\n"
		"pieces that have a collision model; not doors or gates): their routes keep off\n"
		"them, they steer round one early, and a low ray set sees low rocks.\n"
		"Off: as before. Read each tick: the dev console's \"config\n"
		"bots.drive_obstacles on|off\" changes it mid-game (for an A/B)." },
	{ "bots.learn_map", _config_boolean, "true", "HALO_BOT_LEARN_MAP", _environment_value, _platform_all, /* AE hook */
		"Bots keep what they learnt of a map from game to game, in the config\n"
		"folder's bots_learnt/<map>_<version>.txt: where drivers wedged, where bots on foot\n"
		"stood stuck (both cost more on their routes from then on, never a wall),\n"
		"and the jumps you landed and lived after (links the bots may take from\n"
		"the next map load). Only games with bots on this machine count. What\n"
		"stops happening fades game by game. Off: nothing is read or written." },
	{ "bots.nav", _config_boolean, "true", "HALO_BOT_NAV", _environment_value, _platform_all, /* AE hook */
		"Bots use a map's hand-placed nav file when it has one: routes the\n"
		"drivers follow to far goals, keepouts (rocks and trees) their routes\n"
		"go round, and extra ways and places to avoid on foot. Built-in files\n"
		"come from port/assets/bot_nav; a file in the config folder's bot_nav\n"
		"folder is used in its place. Off: bots drive and walk as before." },
	{ "bots.enabled", _config_boolean, "true", "HALO_BOTS_ENABLED", _environment_value, _platform_all,
		"Whether bots join the games hosted here at all: false keeps them out\n"
		"without bots.count's number being lost (Server Setup > BOTS > BOTS: OFF)." },
	{ "debug.test_gamepads", _config_integer, "0", "HALO_TEST_GAMEPADS", _environment_value, _platform_desktop,
		"Virtual gamepads (up to 4) for tests of split screen: debug.test_input's\n"
		"\"menu:\" script presses their buttons and sticks as pad<n>:<button>, and\n"
		"pad<n>:unplug and pad<n>:plug take one out and put it back. 0 none." },
#ifndef HALO_CONSOLE_NO_UPDATER
	{ "debug.update_answer", _config_string, "\"\"", "HALO_UPDATE_ANSWER", _environment_value, _platform_desktop,
		"The answer to the update question, for tests: \"yes\", \"no\" or \"never\";\n"
		"empty asks." },
#endif
	{ "debug.fixed_step", _config_boolean, "false", "HALO_FIXED_STEP", _environment_set_is_true, _platform_all,
		"A game of this machine alone runs one tick a frame, whatever time has\n"
		"passed, so that it plays the same every time (tests); game_speed has no\n"
		"effect." },
	{ "debug.chat_test", _config_string, "\"\"", "HALO_CHAT_TEST", _environment_value, _platform_all,
		"Scripted chat for tests: steps of\n"
		"\"<seconds>:<all|team|server|mute|unmute|localmute|log|close|type>[:<text>]\"\n"
		"separated by ;. Empty: none." },
	{ "debug.dev_camera", _config_string, "\"\"", "HALO_DEV_CAMERA", _environment_value, _platform_all, /* AE hook */
		"For tests, with system.dev_mode: the dev camera on from the start, as\n"
		"controls.dev_camera (\"third\"), it and controls.dev_shoulder\n"
		"(\"third_left\") or controls.dev_free_camera (\"free\") would; empty none." },
	{ "debug.camera_black_switch", _config_boolean, "false", "HALO_CAMERA_BLACK_SWITCH", _environment_value, _platform_all, /* AE hook */
		"The Xbox's debug camera switch: holding a gamepad's black button (RB) a\n"
		"second turns a host's game camera (first person, following, flying).\n"
		"Off, RB held does nothing to the camera (DEV MODE's cameras have their\n"
		"own keys and chords)." },
	{ "debug.exit_after", _config_real, "0.0", "HALO_EXIT_AFTER", _environment_value, _platform_all,
		"Quit this many seconds after the window opens (without a window, after\n"
		"the first frame); 0 never." },
	{ "debug.hidden_window", _config_boolean, "false", "HALO_HIDDEN_WINDOW", _environment_set_is_true, _platform_desktop,
		"Keep the window hidden (and never fullscreen)." },
	{ "debug.voice_test", _config_boolean, "false", "HALO_VOICE_TEST", _environment_set_is_true, _platform_all,
		"Voice chat's automated tests: a tone instead of the microphone, and\n"
		"each voice heard logged once a second." },
	{ "debug.null_renderer", _config_boolean, "false", "HALO_NULL_RENDERER", _environment_set_is_true, _platform_all,
		"Run without a window, drawing nothing." },
	{ "debug.gl_debug", _config_boolean, "false", "HALO_GL_DEBUG", _environment_set_is_true, _platform_all,
		"Report OpenGL errors in the log." },
	{ "debug.menu_open", _config_string, "\"\"", "HALO_MENU_OPEN", _environment_value, _platform_all,
		"Start on this screen of the menus (port/assets/menus) instead of the main\n"
		"menu, a player profile being edited; empty for the main menu." },
	{ "debug.network_extensions_require", _config_string, "\"\"", "HALO_NETWORK_EXTENSIONS_REQUIRE", _environment_value,
		_platform_all,
		"Capabilities (docs/network_extensions.md) this machine's games require when it\n"
		"hosts, separated by commas, whatever the game is: a machine without them is\n"
		"told and removed (for testing the handshake); empty for none." },
	{ "debug.custom_campaign", _config_string, "\"\"", "HALO_CUSTOM_CAMPAIGN", _environment_value, _platform_all,
		"Mount this folder of custom_campaigns as the game starts, its own menus\n"
		"and maps played instead of the stock ones (docs/custom_campaigns.md);\n"
		"empty for none." },
	{ "debug.dynamic_resolution_force", _config_integer, "0", "HALO_DYNAMIC_RESOLUTION_FORCE", _environment_value, /* AE hook */
		_platform_all,
		"For tests: hold TARGET FRAMERATE's scale at this percent (50 to 100)\n"
		"while a game is drawn, whatever display.target_framerate and\n"
		"display.split_target_framerate say. 0: the settings decide." },
	{ "debug.ae_test_screen", _config_integer, "0", "HALO_AE_TEST_SCREEN", _environment_value, /* AE hook */
		_platform_all,
		"With display.arena_menus: open Arena Evolved's debug screens at the main\n"
		"menu (for the automated tests). 0: none; 1, 2 or 4: the test screen over\n"
		"the whole screen or drawn into that many split-screen views; 9: the test\n"
		"screen with the game's menus closed; 11 to 15: the widget gallery's page\n"
		"1 to 5; 21, 23: the gallery in 2 views (pages 1-2, 3-4); 41: the gallery\n"
		"in 4 views (pages 1-4); 90: host a LAN game (with bots); 91: join the\n"
		"first LAN game, then leave; 92: host a LAN game for one AE player, end it,\n"
		"back; 93: host a local game; 94: the profiles; 95: host an internet\n"
		"game." },
	{ "debug.ae_lobby_countdown_ms", _config_integer, "5999", "HALO_AE_LOBBY_COUNTDOWN_MS", _environment_value, /* AE hook */
		_platform_all,
		"Arena Evolved's CREATE GAME: the countdown START GAME runs before the\n"
		"game starts, in milliseconds (5999: 5, 4, 3, 2, 1, then the start); 0\n"
		"starts at once (for the automated tests)." },
	{ "debug.test_run", _config_string, "\"\"", "HALO_TEST_RUN", _environment_value, _platform_all, /* AE hook */
		"TEST RUN (with system.dev_mode): start this list (test-runs/<id>.txt in the data folder) once the main\n"
		"menu has loaded, and play its pending tests (port/linux/game/ae_test_run.h)." },
	{ "debug.test_run_auto", _config_string, "\"\"", "HALO_TEST_RUN_AUTO", _environment_value, _platform_all, /* AE hook */
		"TEST RUN, for the automated tests: the verdicts to give, each after this many seconds with the\n"
		"test ready, cycling, e.g. \"PASS:6,FAIL:6,NOTE:6,SKIP:6\"; a note is typed as \"auto\". With OWNER\n"
		"in it (\"OWNER,PASS:6\") PASS and SKIP are pressed on the first pad as BACK + A and BACK + Y, and\n"
		"the run goes the way a run by hand goes (tools/ae_test/preflight.py --owner)." },
	{ "debug.gpu_flush_draws", _config_integer, "-1", "HALO_GPU_FLUSH_DRAWS", _environment_value, _platform_desktop,
		"Flush the GPU every this many draws: -1 for every 3 on Intel with Mesa,\n"
		"0 never." },
	{ "debug.draw_every_shader", _config_boolean, "false", "HALO_DRAW_EVERY_SHADER", _environment_set_is_true, _platform_desktop, /* AE hook */
		"Draw a map's first frame first, unseen, through every shader its tags\n"
		"hold, so that its shader key list has them all: how the stock maps' list\n"
		"is made (tools/shader_keys.py)." },
	{ "debug.frame_hitches", _config_integer, "0", "HALO_FRAME_HITCHES", _environment_value, _platform_desktop, /* AE hook */
		"Log every frame in a map's first minute that comes more than this many\n"
		"milliseconds after the one before it, and how many there were. 33 is\n"
		"two frames at 60 Hz. 0 for none." },
	{ "debug.frame_summary", _config_boolean, "false", "HALO_FRAME_SUMMARY", _environment_set_is_true, _platform_all, /* AE hook */
		"Log the frames every 10 seconds: how many a second, the middle and the\n"
		"longest time between two, how many over 25 ms, and display.frames_in_flight,\n"
		"so that a TEST RUN's log shows what a setting cost (a map's load is left\n"
		"out: the 10 seconds start again as its game starts)." },
	{ "debug.gpu_stats", _config_boolean, "false", "HALO_GPU_STATS", _environment_set_is_true, _platform_all,
		"Log the renderer's draw counts once a second (otherwise, on Android's Vulkan,\n"
		"only a second whose draws were skipped), when a map's geometry buffers are made,\n"
		"replaced or released, and what dynamic lighting's fields did." },
	{ "debug.gpu_trace_frame", _config_integer, "-1", "HALO_GPU_TRACE", _environment_value, _platform_all,
		"Log every draw of this frame; -1 none." },
	{ "debug.gpu_trace_constants", _config_boolean, "false", "HALO_GPU_TRACE_CONSTANTS", _environment_set_is_true, _platform_all,
		"With gpu_trace_frame, also the vertex shader constants." },
	{ "debug.gpu_skip_vertex_shaders", _config_string, "\"\"", "HALO_GPU_SKIP_VS", _environment_value, _platform_all,
		"Comma-separated ids of vertex shaders not to draw with." },
	{ "debug.gpu_dump_shaders", _config_string, "\"\"", "HALO_GPU_DUMP_SHADERS", _environment_value, _platform_all,
		"A folder to write the generated GLSL to; empty none." },
	{ "debug.gpu_debug_expression", _config_string, "\"\"", "HALO_GPU_DEBUG_EXPR", _environment_value, _platform_all,
		"A GLSL expression every pixel shader shows instead of its result." },
	{ "debug.gpu_debug_texture0", _config_boolean, "false", "HALO_GPU_DEBUG_T0", _environment_set_is_true, _platform_all,
		"Pixel shaders show their first texture." },
	{ "debug.modern_shadows_debug", _config_boolean, "false", "HALO_MODERN_SHADOWS_DEBUG", _environment_set_is_true,
		_platform_all,
		"Vulkan and deko3d: Modern Dynamic Shadows' receivers drawn as their test sees them: red\n"
		"shadowed, green lit by a shadowed light, blue outside its reach. Takes effect for\n"
		"shaders made after it is set (the next start)." },
	{ "debug.gpu_debug_flat", _config_boolean, "false", "HALO_GPU_DEBUG_FLAT", _environment_set_is_true, _platform_all,
		"Pixel shaders show their vertex colour." },
	{ "debug.screenshot_directory", _config_string, "\"\"", "HALO_SCREENSHOT_DIR", _environment_value, _platform_all,
		"A folder to save frames to (with screenshot_every); empty none." },
	{ "debug.screenshot_every", _config_integer, "0", "HALO_SCREENSHOT_EVERY", _environment_value, _platform_all,
		"Save every this many frames to screenshot_directory; 0 none." },
	{ "debug.screenshot_format", _config_string, "\"bmp\"", "HALO_SCREENSHOT_FORMAT", _environment_value,
		_platform_all,
		"The screenshot_every frames' format: \"bmp\" or \"png\"." },
	{ "debug.record_seconds", _config_real, "0.0", "HALO_RECORD_SECONDS", _environment_value, _platform_desktop,
		"Record this many seconds (as F9 does) from the first frame of play\n"
		"(a map other than the main menu's), once; 0 never." },
	{ "debug.screenshot_window", _config_boolean, "false", "HALO_SCREENSHOT_WINDOW", _environment_set_is_true,
		_platform_all,
		"With screenshot_every, save the window as shown instead of the game's\n"
		"frame." },
	{ "debug.texture_dump_directory", _config_string, "\"\"", "HALO_TEXTURE_DUMP", _environment_value, _platform_all,
		"A folder to write every texture to as it is uploaded; empty none." },
	{ "debug.log_files", _config_boolean, "true", "HALO_LOG_FILES", _environment_value, _platform_all,
		"Write the game's log to debug.txt, beside the data. false writes none,\n"
		"which spares the storage a write for each line; nothing is kept to say\n"
		"what went wrong. Changes at once." },
#if defined(HALO_ANDROID) || defined(HALO_PS5)
	/* (read by the host before the game starts: port/android/host/host_main.c,
	port/switch/host/host_main.c, port/ps5/host/host_main.c) */
	{ "debug.halo_log", _config_boolean, "true", "HALO_HALO_LOG", _environment_value, PLATFORM_HOST,
		"Write the program's log to halo.log too, begun again each start (the last\n"
		"session's kept as halo.old.log): beside\n"
		"the data on Android (logcat's lines of tag \"halo\"), beside the program\n"
		"on the Switch (nxlink's), in /data/halo on the PS5 (the kernel log's).\n"
		"false writes none. Takes effect the next start." },
#endif
#ifndef HALO_CONSOLE_NO_DISCORD
	{ "debug.discord_log", _config_boolean, "false", "HALO_DISCORD_LOG", _environment_set_is_true,
		_platform_desktop,
		"Log each activity sent to Discord." },
#endif
	{ "debug.texture_log", _config_boolean, "false", "HALO_TEXTURE_LOG", _environment_set_is_true, _platform_all,
		"Log texture uploads." },
	{ "debug.texture_no_cache", _config_boolean, "false", "HALO_TEXTURE_NO_CACHE", _environment_set_is_true, _platform_all,
		"Upload textures again every time they are used." },
	{ "debug.sample_seconds", _config_real, "0.0", "HALO_SAMPLE", _environment_value, _platform_android | _platform_guest,
		"Log where every game thread is this often, in seconds (read by the\n"
		"app, port/android/host/host_debug.c); 0 never." },
	{ "debug.memory_watch", _config_boolean, "true", NULL, _environment_value, _platform_android,
		"Notice the game's writes to cached textures and vertices by page\n"
		"protection; false compares page contents once a frame instead, which is\n"
		"slower. Under ARM translation (the x86 emulator) the app always compares\n"
		"contents. Read by the app from the file (port/android/host/host_main.c)." },
	{ "debug.show_resolution", _config_boolean, "false", "HALO_SHOW_RESOLUTION", _environment_value, _platform_all,
		"Show the frames a second and the resolution the game draws at, in the\n"
		"bottom right corner (\"(dynamic)\" while display.dynamic_resolution has\n"
		"dropped a step). Changes at once." },
	{ "debug.original_particles", _config_boolean, "false", "HALO_ORIGINAL_PARTICLES", _environment_value, _platform_all,
		"Move the particles that are not attached to an object (sparks, casings,\n"
		"debris) at every frame drawn, as before, rather than once a 30 Hz tick\n"
		"as on the Xbox and drawn between their ticks (which spares the CPU two\n"
		"in three of their collision tests at 60 frames a second, more at 120).\n"
		"Takes effect at the next map." },
#if defined(HALO_ANDROID) && !defined(HALO_SWITCH)
	{ "debug.original_sun_glow", _config_boolean, "false", "HALO_ORIGINAL_SUN_GLOW", _environment_value, _platform_android,
		"Make the sun's glow from a copy of the screen in the middle of each frame,\n"
		"as the game does, rather than at the frame's end for the next frame\n"
		"(which spares the GPU storing the screen and loading it back; the\n"
		"glow follows what is in front of the sun a frame later). Takes effect\n"
		"the next start." },
	{ "debug.original_water", _config_boolean, "false", "HALO_ORIGINAL_WATER", _environment_value, _platform_android,
		"Make the water's ripples in the middle of each frame, as the game does,\n"
		"rather than at the frame's end for the next frame (which spares the\n"
		"GPU storing the screen and loading it back; the ripples move a frame\n"
		"later). Takes effect the next start." },
	{ "debug.original_multisample", _config_boolean, "false", "HALO_ORIGINAL_MULTISAMPLE", _environment_value, _platform_android,
		"Under Vulkan with display.anti_aliasing's multisampling: draw the colour\n"
		"into images of the samples beside the screen's, resolved as each\n"
		"rendering ends, rather than keeping its samples in the GPU's tile memory\n"
		"only (where the phone's driver can,\n"
		"VK_EXT_multisampled_render_to_single_sampled), which spares storing and\n"
		"loading them at every break of the frame. Takes effect the next start." },
	{ "debug.gpu_split_parts", _config_boolean, "false", "HALO_GPU_SPLIT_PARTS", _environment_value, _platform_android,
		"With debug.profile_run under Vulkan: end the GPU's rendering at each part\n"
		"of the frame the game names (the sky, the objects, the particles...), so\n"
		"that gpu.txt times each part on its own. The stores and loads it adds\n"
		"make every frame slower: for ranking the parts, in a run of its own.\n"
		"Takes effect the next start." },
	{ "debug.profile_run", _config_boolean, "false", "HALO_PROFILE_RUN", _environment_set_is_true, _platform_android,
		"Profile each run, to send to the developers: a folder of its own in the\n"
		"phone's Download/halo_profiles (named for the day and time it started:\n"
		"DDMMYYYY_HHMMSS) gets where the game's threads spend their time\n"
		"(profile.bin, sampled debug.profile_hz times a second, 500 if that is\n"
		"0), the GPU's time by part of the frame (gpu.txt, under Vulkan), the\n"
		"log and the phone's details (run.txt). Android 9 and 10 ask for storage\n"
		"once. Costs a little speed. Takes effect the next start." },
#endif
#if (defined(HALO_ANDROID) || defined(HALO_PS5) || defined(HALO_MACOS)) && !defined(HALO_SWITCH)
	/* the Vulkan renderer's (port/android/guest/d3d8_vk.c), Android's and the PS5's: the GPU's savings the Switch's
	renderer made first, which the Switch's own rows below name for it. Declared only there, these were not settings
	here, and the draw scissor, false when a setting is not one, was off */
	{ "debug.gpu_draw_scissor", _config_boolean, "true", "HALO_GPU_DRAW_SCISSOR", _environment_value,
		PLATFORM_VULKAN,
		"Rasterize an object's shadow and a dynamic light's pass only inside the\n"
		"rectangle of the screen they can change; false rasterizes their whole\n"
		"triangles, to compare. Takes effect the next start." },
	{ "debug.gpu_texture_clip", _config_string, "\"on\"", "HALO_GPU_TEXTURE_CLIP", _environment_value,
		PLATFORM_VULKAN,
		"Shadows cast on the level drawn only over their map: \"on\", \"off\", or\n"
		"\"wide\" (clipped by limits nothing reaches, to tell the clip's own effect).\n"
		"Takes effect the next start." },
	{ "debug.original_zoom", _config_boolean, "false", "HALO_ORIGINAL_ZOOM", _environment_value,
		PLATFORM_VULKAN,
		"Draw the zoom's blur as the game does, in passes over the whole screen,\n"
		"rather than on a small copy blended over it once. Takes effect the next\n"
		"start." },
	{ "debug.original_blur", _config_boolean, "false", "HALO_ORIGINAL_BLUR", _environment_value,
		PLATFORM_VULKAN,
		"Draw a blur screen effect (the cryo bay's waking up, cutscenes) as the\n"
		"game does, in passes over the whole screen, rather than its passes on\n"
		"smaller copies of it. Takes effect the next start." },
#endif
#ifdef HALO_SWITCH
	{ "debug.resolution_uncapped", _config_boolean, "false", "HALO_RESOLUTION_UNCAPPED", _environment_value,
		_platform_android,
		"Draw at display.resolution_limit's lines even past what the console\n"
		"shows, scaled down to it: a Switch Lite (720p) drawing 1080p, to test\n"
		"a docked console's GPU load. Changes at once." },
#endif
#ifdef HALO_SWITCH
	{ "performance.cpu_clock", _config_string, "\"1785\"", "HALO_CPU_CLOCK", _environment_value, _platform_android,
		"The CPU's clock: \"1785\" (1.7 GHz, the most Nintendo's own games use),\n"
		"\"1020\" (1 GHz, the console's handheld rate: cooler, and the battery\n"
		"lasts longer) or \"stock\" (left as the console has it). Changes at once." },
#endif
#ifdef HALO_SWITCH
	{ "debug.profiler", _config_boolean, "false", "HALO_PROFILER", _environment_set_is_true, _platform_android,
		"Profile the game: sample where its threads are (debug.profile_hz times a\n"
		"second) and write the counts to the profile folder every 20 s, for\n"
		"tools/switch_profile.py. Takes effect the next start." },
	{ "debug.profile_hz", _config_integer, "500", "HALO_PROFILE_HZ", _environment_value, _platform_android,
		"The profiler's samples a second, when debug.profiler is true." },
	{ "debug.mic_probe", _config_boolean, "false", "HALO_MIC_PROBE", _environment_set_is_true, _platform_android,
		"For two minutes from the start, log what the console's microphone input\n"
		"hears (port/switch/host/host_mic_probe.c): its inputs, the format it gives\n"
		"and the sound's level each second. Takes effect the next start." },
	{ "debug.texture_verify_compressed", _config_boolean, "false", "HALO_TEXTURE_VERIFY_COMPRESSED",
		_environment_set_is_true, _platform_android,
		"Read each DXT-compressed texture back out of its image after it is written,\n"
		"and log where it differs from the game's bytes (port/switch/host/host_dk.c).\n"
		"Slow: it waits for the GPU each time. Takes effect the next start." },
	{ "debug.gpu_trace", _config_boolean, "false", "HALO_GPU_TRACE_FAULTS", _environment_set_is_true, _platform_android,
		"Keep a record of the GPU's last commands, and after a GPU fault write it and\n"
		"the console's account of the fault to halo.log (port/switch/host/host_dk.c).\n"
		"It costs the GPU some time. Takes effect the next start." },
	{ "debug.gpu_fault_test", _config_boolean, "false", "HALO_GPU_FAULT_TEST", _environment_set_is_true,
		_platform_android,
		"Make the GPU fault on purpose at the 1200th frame, to see gpu_trace's record.\n"
		"Takes effect the next start." },
	{ "debug.gpu_profile", _config_boolean, "false", "HALO_GPU_PROFILE", _environment_set_is_true, _platform_android,
		"Every 300 frames, log the GPU's time by part of the frame (the sky, the\n"
		"objects, the fog...) and what a frame asks of it. Takes effect the next start." },
	{ "debug.gpu_capture", _config_boolean, "false", "HALO_GPU_CAPTURE", _environment_set_is_true, _platform_android,
		"With gpu_profile, time one frame of every 300 draw by draw, and log the GPU's\n"
		"time by shader, target and kind of command. Takes effect the next start." },
	{ "debug.gpu_experiment", _config_string, "\"\"", "HALO_GPU_EXPERIMENT", _environment_value, _platform_android,
		"Measurements of what a change could save, comma-separated:\n"
		"\"no_compression\" (render targets without hardware compression),\n"
		"\"no_target_barriers\" (no wait before a render target change; may draw\n"
		"wrong), \"lod_bias\" (textures sampled three levels smaller: blurry).\n"
		"Empty for none. Takes effect the next start." },
	{ "debug.gpu_shader_ranges", _config_boolean, "true", "HALO_GPU_SHADER_RANGES", _environment_value,
		_platform_android,
		"Leave out of the pixel shaders the clamps their values cannot need\n"
		"(port/switch/guest/nv2a_psh_dk.c); false writes them all, as before, to\n"
		"compare the two. Takes effect the next start." },
	{ "debug.gpu_texture_clip", _config_string, "\"on\"", "HALO_GPU_TEXTURE_CLIP", _environment_value,
		_platform_android,
		"Shadows cast on the level drawn only over their map: \"on\", \"off\", or\n"
		"\"wide\" (clipped by limits nothing reaches, to tell the clip's own effect).\n"
		"Takes effect the next start." },
	{ "debug.original_zoom", _config_boolean, "false", "HALO_ORIGINAL_ZOOM", _environment_value, _platform_android,
		"Draw the zoom's blur as the game does, in passes over the whole screen,\n"
		"rather than on a small copy blended over it once (about 3.7 ms less of\n"
		"the GPU's frame at 720p). Takes effect the next start." },
	{ "debug.mod_models_in_heap", _config_boolean, "false", "HALO_MOD_MODELS_IN_HEAP", _environment_value,
		_platform_android,
		"Keep the mods' models outside the Xbox's contiguous memory, as a model past\n"
		"their budget is, to try that path with any mod. Takes effect the next map." },
	{ "debug.gpu_blend_discard", _config_boolean, "true", "HALO_GPU_BLEND_DISCARD", _environment_value,
		_platform_android,
		"Let a blended draw's pixels go where they would leave the screen as it was\n"
		"(the empty parts of particles and glows); false blends them all in, as\n"
		"before, to compare. Takes effect the next start." },
	{ "debug.render_thread", _config_boolean, "true", "HALO_RENDER_THREAD", _environment_value, _platform_android,
		"Turn the game's drawing commands into the GPU's on a thread of their own,\n"
		"on another core, while the game goes on with its next frame; false runs\n"
		"them on the game's thread, as before. Takes effect the next start." },
#endif
#ifdef HALO_SWITCH
#ifdef HALO_SWITCH
	{ "debug.frame_pace_ahead", _config_boolean, "false", "HALO_FRAME_PACE_AHEAD", _environment_value, _platform_android,
		"With the render thread, let the game begin a frame while the one before\n"
		"waits to be presented, a refresh more lag; false waits for that present.\n"
		"Takes effect the next start." },
#endif
#endif
#ifdef HALO_SWITCH
	{ "debug.gpu_draw_scissor", _config_boolean, "true", "HALO_GPU_DRAW_SCISSOR", _environment_value,
		_platform_android,
		"Rasterize an object's shadow and a dynamic light's pass only inside the\n"
		"rectangle of the screen they can change; false rasterizes their whole\n"
		"triangles, as before, to compare. Takes effect the next start." },
	{ "debug.original_blur", _config_boolean, "false", "HALO_ORIGINAL_BLUR", _environment_value, _platform_android,
		"Draw a blur screen effect (cutscenes) as the game does, in passes over the\n"
		"whole screen, rather than its passes on a small copy of it. Takes effect\n"
		"the next start." },
	{ "debug.gpu_glsl_folder", _config_string, "\"\"", "HALO_GPU_GLSL_FOLDER", _environment_value, _platform_android,
		"A folder to write each shader the game draws with to, as GLSL named by its\n"
		"hash (the names gpu_capture logs); the folder must exist. Empty for none." },
#endif
#ifndef HALO_SWITCH
	{ "debug.vk_present_marker", _config_boolean, "false", "HALO_VK_PRESENT_MARKER", _environment_set_is_true, PLATFORM_VULKAN,
		"Under the Vulkan renderer, draw a red square at the top left and a green one\n"
		"at the top right of the picture, so that a screenshot shows which way up it is." },
	{ "debug.vk_static_geometry", _config_boolean, "true", "HALO_VK_STATIC_GEOMETRY", _environment_set_is_true,
		PLATFORM_VULKAN,
		"Under the Vulkan renderer, draw the map's geometry (written once as it loads)\n"
		"from a copy made the first time it is drawn, rather than copying it at each\n"
		"draw. false copies it at each draw, as before." },
	{ "debug.custom_edition_elsewhere", _config_boolean, "false", "HALO_CUSTOM_EDITION_ELSEWHERE", _environment_set_is_true,
		PLATFORM_HOST,
		"Put Custom Edition's tag cache somewhere other than 0x40440000 even where\n"
		"that address is free, and move its maps' addresses there, as on a phone\n"
		"whose Java runtime holds 0x40440000. For testing that move." },
	{ "debug.mcc_elsewhere", _config_boolean, "false", "HALO_MCC_ELSEWHERE", _environment_set_is_true,
		PLATFORM_HOST,
		"Put an MCC map's tags somewhere other than the address they were written for\n"
		"(0x50000000) even where it is free, and move their addresses there, as when\n"
		"the launcher has put something there first. For testing that move." },
	{ "debug.vk_static_check", _config_boolean, "false", "HALO_VK_STATIC_CHECK", _environment_set_is_true, PLATFORM_VULKAN,
		"Under the Vulkan renderer, compare the game's static geometry with what was\n"
		"copied every 60 frames and log a range that changed (it would be drawn stale)." },
	{ "debug.vk_render_thread", _config_boolean, "true", "HALO_VK_RENDER_THREAD", _environment_set_is_true, _platform_android,
		"Under the Vulkan renderer, record the game's commands, hand them to the\n"
		"driver and present on a thread of their own, while the game makes the next\n"
		"frame. false runs them on the game's thread, as before." },
	{ "debug.vk_self_test", _config_boolean, "false", "HALO_VK_SELF_TEST", _environment_set_is_true, PLATFORM_VULKAN,
		"Under the Vulkan renderer, try the renderer's clears and the copying of a\n"
		"draw's data on small targets of its own at start-up; the log says ok or FAILED." },
	/* the Android app's Vulkan probe and profiler (port/android/host); the Switch's
	profiler has its own debug.profile_hz above */
	{ "debug.vk_probe", _config_string, "\"\"", "HALO_VK_PROBE", _environment_value, _platform_android,
		"Run the Vulkan probe (port/android/host/host_vk_probe.c) instead of the\n"
		"game: \"all\", or a list of caps, memory, compile, pipelines, draw, present;\n"
		"empty runs the game. It writes vk_probe.txt." },
	{ "debug.vk_validation", _config_boolean, "false", "HALO_VK_VALIDATION", _environment_set_is_true, PLATFORM_VULKAN,
		"Turn on Vulkan's validation layer in the probe and in the Vulkan renderer,\n"
		"when the app carries it." },
	{ "debug.profile_hz", _config_integer, "0", "HALO_PROFILE_HZ", _environment_value, _platform_android,
		"Sample every game thread this many times a second into profile.bin\n"
		"(port/android/host/host_debug.c); 0 off." },
#endif
#ifdef HALO_PROFILE
	{ "debug.profile_record", _config_boolean, "false", "HALO_PROFILE_RECORD", _environment_value, _platform_all,
		"Record a profile with no command (configure.py --profile builds): from\n"
		"when profile_record_when says until profile_stop, a map change or the\n"
		"end, into numbered part files in the data folder's profiles folder\n"
		"(tools/net_report.py reads it)." },
	{ "debug.profile_record_when", _config_string, "\"start\"", "HALO_PROFILE_RECORD_WHEN", _environment_value,
		_platform_all,
		"\"start\": from the first frame until the first map change; \"game\":\n"
		"each game that is not the main menu, a recording each, until its map\n"
		"goes." },
	{ "debug.profile_memory", _config_integer, "256", "HALO_PROFILE_MEMORY", _environment_value, _platform_all,
		"Megabytes a recording keeps in memory, 4 to 1024: two halves, each\n"
		"written out as a part when it fills." },
	{ "debug.audio_capture_seconds", _config_real, "0.0", "HALO_AUDIO_CAPTURE_SECONDS", _environment_value,
		_platform_all | _platform_xbox,
		"Record this many seconds of the sound of each game played (solo,\n"
		"system link or online), with a log of the player's position and every\n"
		"sound started, to d:\\audio_probe\\capture-<map>-<n>-* (that folder must\n"
		"be there; port/linux/game/audio_probe.c); 0 none." },
	{ "debug.audio_probe", _config_string, "\"\"", "HALO_AUDIO_PROBE", _environment_value, _platform_all | _platform_xbox,
		"A probe file (port/linux/game/audio_probe.c), named as the game names\n"
		"its files (d:\\ is the game's folder: on the desktop, the data folder):\n"
		"the game loads its map, plays its sounds at its spots, records what it\n"
		"plays beside the file (to compare with tools/audio_probe_compare.py),\n"
		"and quits. Empty: none." },
#endif
	{ "console.debug_geometry", _config_boolean, "false", NULL, _environment_value, _platform_xbox,
		"For development: the debug build's debug geometry (lines and triangles\n"
		"drawn by debug commands), whose buffers take 1440 KB. Off, as the retail\n"
		"game had none; a stock 64 MB console may not have the room." },
	{ "console.delta", _config_string, "\"auto\"", NULL, _environment_value, _platform_xbox,
		"Delta Peer: when joining a game whose host offers it, tell the host\n"
		"this is an Xbox (its platform, memory and nothing else), so the stats\n"
		"site, the scoreboard and the server show Xbox. \"auto\": on; \"off\" for\n"
		"the legacy protocol alone. The game is the same either way." },
	{ "console.log_flush", _config_string, "\"buffered\"", NULL, _environment_value, _platform_xbox,
		"When debug.txt is written. \"buffered\": the game's lines wait in memory\n"
		"and are written together, once a second, when 8 KB are waiting, and\n"
		"at once for an assert, an exit or a crash. \"every_line\": each line is\n"
		"written as it comes (slow, a file opened for each), for a crash hunt\n"
		"where even the last line before the console stops must be there." },
};

#define NUMBER_OF_CONFIG_SETTINGS (sizeof(config_settings) / sizeof(config_settings[0]))

#ifdef HALO_ANDROID
#define CONFIG_BUILD_PLATFORM (_platform_android | _platform_host)
#elif defined(HALO_WEB)
#define CONFIG_BUILD_PLATFORM (_platform_desktop | _platform_web)
#elif defined(_WIN32)
#define CONFIG_BUILD_PLATFORM (_platform_desktop | _platform_windows)
#elif defined(HALO_PS5)
#define CONFIG_BUILD_PLATFORM (_platform_desktop | _platform_guest | _platform_ps5 | _platform_host)
#elif defined(HALO_MACOS)
#define CONFIG_BUILD_PLATFORM (_platform_desktop | _platform_guest | _platform_macos)
#elif defined(HALO_GUEST)
#define CONFIG_BUILD_PLATFORM (_platform_desktop | _platform_guest)
#else
#define CONFIG_BUILD_PLATFORM _platform_desktop
#endif

/* a dedicated server (server.enabled, --server, HALO_SERVER: decided as the
file is read): its settings are written into the file too */
static int config_server_mode;
/* a run that only answers its command line (--version...): nothing written */
static int config_answer_only;
/* --probe [<invite>]: a list site's look at a game (network_test.c's
"probe"), headless */
static int config_probe_mode;
static int config_first_start; /* AE hook */
#define CONFIG_PLATFORM (CONFIG_BUILD_PLATFORM | (config_server_mode ? _platform_server : 0))

struct config_value
{
	int boolean;
	long integer;
	double real;
	char *string;
	/* set by the file or the environment, not the default (config_carry_over) */
	int chosen;
};

static struct config_value config_values[NUMBER_OF_CONFIG_SETTINGS];
static struct config_value config_overrides[NUMBER_OF_CONFIG_SETTINGS]; /* AE hook */
static unsigned char config_overridden[NUMBER_OF_CONFIG_SETTINGS]; /* AE hook */
/* whether the file or the environment gives the setting a value */
static int config_given[NUMBER_OF_CONFIG_SETTINGS];
static __thread struct config_value ae_player_value; /* AE hook */
/* the settings an existing file would see change with this version's
defaults, until the player is asked (config_find_new_defaults): 1 for one
that follows the default (commented out, or not there), 2 for one that an
older version wrote as a value beside the commented one; and the old
default each had, as written */
static int config_pending[NUMBER_OF_CONFIG_SETTINGS];
static const char *config_pending_old[NUMBER_OF_CONFIG_SETTINGS];
static int config_loaded = 0;
static pthread_mutex_t config_lock = PTHREAD_MUTEX_INITIALIZER;

/* ---------- the command line */

#if !defined(HALO_ANDROID) && !defined(HALO_WEB)
/* whether the command line has the argument name ("--server"), and with
value, the one after it (or after "=": --config=<path>) */
static int config_argument(const char *name, char *value, size_t size)
{
	char text[1024];
	size_t length = strlen(name);
	int index;

	for (index = 1; posix_command_line_argument(index, text, (posix_ulong)sizeof(text)); index++)
	{
		if (!strcmp(text, name))
			return !value || posix_command_line_argument(index + 1, value, (posix_ulong)size);
		if (value && !strncmp(text, name, length) && text[length] == '=')
		{
			snprintf(value, size, "%s", text + length + 1);
			return 1;
		}
	}
	return 0;
}
#endif

/* ---------- the file */

int platform_app_folder(char *path, unsigned long size)
{
#if defined(__APPLE__)
	const char *base = SDL_GetBasePath();
	const char *home = getenv("HOME");

	if (!base || !strstr(base, ".app/Contents/") || !home || !*home)
		return 0;
	return ae_mac_app_folder(path, size); /* AE hook */
#elif defined(__linux__) && !defined(HALO_ANDROID)
	/* an AppImage (which sets APPIMAGE) runs from its own file, mounted
	read-only: its data and settings go in the save root's usual place
	(Arena Evolved's, halo-linux: xbox_files.c), or a test's HALO_SAVE_ROOT */
	const char *appimage = getenv("APPIMAGE");
	const char *save_root = getenv("HALO_SAVE_ROOT");
	const char *data_home = getenv("XDG_DATA_HOME");
	const char *home = getenv("HOME");

	if (!appimage || !*appimage)
		return 0;
	if (save_root && *save_root)
		snprintf(path, (size_t)size, "%s", save_root);
	else if (data_home && *data_home)
		snprintf(path, (size_t)size, "%s/halo-linux", data_home);
	else if (home && *home)
		snprintf(path, (size_t)size, "%s/.local/share/halo-linux", home);
	else
		return 0;
	SDL_CreateDirectory(path);
	return 1;
#else
	(void)path;
	(void)size;
	return 0;
#endif
}

static void config_path(char *path, size_t size)
{
#ifndef HALO_ANDROID
	char folder[1024];
#endif
#ifdef __APPLE__
	const char *save_root = getenv("HALO_SAVE_ROOT");

	/* (a copy given a save root of its own, a test's, keeps its settings
	there too, not in the player's) */
	if (save_root && *save_root)
	{
		snprintf(path, size, "%s/config.toml", save_root);
		return;
	}
#endif
#ifndef HALO_ANDROID
	/* (the application's folder: not the application, which is signed, or
	the AppImage, which cannot be written) */
	if (platform_app_folder(folder, sizeof(folder)))
	{
		snprintf(path, size, "%s/config.toml", folder);
		return;
	}
#endif
#if defined(HALO_ANDROID) || defined(HALO_WEB)
	/* the data folder, which the app names (port/android/host/host_main.c;
	on the web, port/web/src/web_main.c) */
	const char *root = getenv("HALO_DATA_ROOT");

	snprintf(path, size, "%s/config.toml", root && *root ? root : ".");
#else
	/* HALO_CONFIG_FILE or --config <path> (a dedicated server's instance's
	own), else the executable's folder's, with its separator */
	const char *file = getenv("HALO_CONFIG_FILE");
	const char *base;

	if (file && *file)
	{
		snprintf(path, size, "%s", file);
		return;
	}
	if (config_argument("--config", path, size) && *path)
		return;
	base = SDL_GetBasePath();
	snprintf(path, size, "%sconfig.toml", base ? base : "");
#endif
}

/* the whole file, NUL terminated, or NULL; free() it */
static char *config_read_file(const char *path, size_t *size)
{
#ifdef HALO_ARM64_GUEST
	FILE *file = fopen(path, "rb");
	char *text = NULL;
	long length;

	if (!file)
		return NULL;
	if (fseek(file, 0, SEEK_END) == 0 && (length = ftell(file)) >= 0 && fseek(file, 0, SEEK_SET) == 0)
	{
		text = malloc((size_t)length + 1);
		if (text && fread(text, 1, (size_t)length, file) == (size_t)length)
		{
			text[length] = 0;
			*size = (size_t)length;
		}
		else
		{
			free(text);
			text = NULL;
		}
	}
	fclose(file);
	return text;
#else
	/* SDL's, for UTF-8 paths on Windows */
	void *data = SDL_LoadFile(path, size);
	char *text;

	if (!data)
		return NULL;
	text = malloc(*size + 1);
	if (text)
	{
		memcpy(text, data, *size);
		text[*size] = 0;
	}
	SDL_free(data);
	return text;
#endif
}

static int config_unreadable; /* AE hook */
static int config_write_file_whole(const char *path, const char *text); /* AE hook */
static int config_write_file(const char *path, const char *text) { return config_unreadable ? ae_config_file_refuse(path) : config_write_file_whole(path, text); } /* AE hook */
static int config_write_file_whole(const char *path, const char *text) /* AE hook */
{
#ifdef HALO_ARM64_GUEST
	FILE *file = fopen(path, "wb");
	int written;

	if (!file)
		return 0;
	written = fwrite(text, 1, strlen(text), file) == strlen(text);
	return fclose(file) == 0 && written;
#elif !defined(HALO_ANDROID) && !defined(HALO_WEB)
	/* (a dedicated server's holds its passwords: its user's to read alone, from its creation: made with mode 0600,
	not changed after) */
	if (config_server_mode)
		ae_server_backup_file(path); /* AE hook */
	if (config_server_mode)
		return posix_server_write_private_file(path, text, strlen(text)); /* AE hook */
return ae_config_file_save(path, text); /* AE hook */
#else
return ae_config_file_save(path, text); /* AE hook */
#endif
}

/* the file's layout: 2 writes a setting at its default commented out (1,
before config_version, wrote every value, which kept a default a later
version changed) */
#define CONFIG_VERSION 2
/* the defaults the game has asked about (game.defaults_answered): 1 the ones
of v0.8.0, 2 Arena Evolved 0.7.8's */
#define CONFIG_DEFAULTS_GENERATION 2
#define CONFIG_VERSION_LINE "config_version = 2\n"
#define CONFIG_VERSION_LINES "# The layout of this file, for the game: leave it.\n" CONFIG_VERSION_LINE
#define CONFIG_VERSION_TEXT "\n" CONFIG_VERSION_LINES

struct config_text
{
	char *buffer;
	size_t length, capacity;
};

static void config_append(struct config_text *text, const char *string)
{
	size_t length = strlen(string);

	if (text->length + length + 1 > text->capacity)
	{
		size_t capacity = (text->capacity ? text->capacity : 4096) * 2 + length;
		char *buffer = realloc(text->buffer, capacity);

		if (!buffer)
			return;
		text->buffer = buffer;
		text->capacity = capacity;
	}
	memcpy(text->buffer + text->length, string, length + 1);
	text->length += length;
}

/* the first length characters of text, as a string of their own */
static char *config_copy(const char *text, size_t length)
{
	char *copy = malloc(length + 1);

	if (copy)
	{
		memcpy(copy, text, length);
		copy[length] = 0;
	}
	return copy;
}

/* the line's key, if it is "key = ..." (after spaces), in key */
static int config_line_key(const char *line, const char *end, const char *key)
{
	size_t length = strlen(key);

	while (line < end && (*line == ' ' || *line == '\t'))
		line++;
	if ((size_t)(end - line) <= length || strncmp(line, key, length) != 0)
		return 0;
	line += length;
	while (line < end && (*line == ' ' || *line == '\t'))
		line++;
	return line < end && *line == '=';
}

/* the section the line opens, if it is "[section]" (after spaces) */
static int config_line_section(const char *line, const char *end, char *section, size_t size)
{
	const char *close;

	while (line < end && (*line == ' ' || *line == '\t'))
		line++;
	if (line >= end || *line != '[')
		return 0;
	close = memchr(line, ']', (size_t)(end - line));
	if (!close || (size_t)(close - line - 1) >= size)
		return 0;
	memcpy(section, line + 1, (size_t)(close - line - 1));
	section[close - line - 1] = 0;
	return 1;
}

/* the line's key, if it is a setting written at its default, "# key = ..."
(config_append_setting) */
static int config_line_commented_key(const char *line, const char *end, const char *key)
{
	while (line < end && (*line == ' ' || *line == '\t'))
		line++;
	return line < end && *line == '#' && config_line_key(line + 1, end, key);
}

/* one setting as the file holds it: its comment, and its key at the
default, commented out, so that it follows the default of whichever version
reads the file until the player chooses a value (config_write) */
static void config_append_setting(struct config_text *text, const struct config_setting *setting)
{
	const char *dot = strchr(setting->name, '.');
	const char *line;
	char buffer[256];

	config_append(text, "\n");
	for (line = setting->comment; *line;)
	{
		size_t length = strcspn(line, "\n");

		snprintf(buffer, sizeof(buffer), "# %.*s\n", (int)length, line);
		config_append(text, buffer);
		line += length;
		if (*line)
			line++;
	}
#ifndef HALO_ANDROID
	/* (Android apps have no environment to set) */
	switch (setting->environment_style)
	{
	case _environment_value:
		snprintf(buffer, sizeof(buffer), "# (for one run: %s=<value>)\n", setting->environment);
		break;
	case _environment_set_is_true:
		snprintf(buffer, sizeof(buffer), "# (for one run: %s=1 makes it true)\n", setting->environment);
		break;
	case _environment_set_is_false:
		snprintf(buffer, sizeof(buffer), "# (for one run: %s=1 makes it false)\n", setting->environment);
		break;
	}
	config_append(text, buffer);
#endif
	snprintf(buffer, sizeof(buffer), "# %s = %s\n", dot + 1, setting->default_value);
	config_append(text, buffer);
}

/* marks files created or upgraded since the HDR controls were withdrawn */
#define CONFIG_SDR_DEFAULTS "# OpenCE: SDR defaults applied"

/* the file with every setting of this build at its default */
static char *config_default_text(void)
{
	struct config_text text = { NULL, 0, 0 };
	char section[32] = "";
	size_t index;

	config_append(&text, CONFIG_SDR_DEFAULTS "\n");
#ifdef HALO_ANDROID
	config_append(&text,
		"# Halo settings\n"
		"#\n"
		"# The game writes this file with the defaults when it is missing. A\n"
		"# setting at its default is commented out (\"# key = value\") and follows\n"
		"# the default of the version that runs: take out the \"# \" and change the\n"
		"# value to choose another. A line starting with # does nothing. The game\n"
		"# reads this file when it starts: restart it after an edit. Delete the\n"
		"# file to go back to the defaults.\n"
		CONFIG_VERSION_TEXT);
#else
	config_append(&text,
		"# Halo settings\n"
		"#\n"
		"# The game writes this file with the defaults when it is missing. A\n"
		"# setting at its default is commented out (\"# key = value\") and follows\n"
		"# the default of the version that runs: take out the \"# \" and change the\n"
		"# value to choose another. A line starting with # does nothing. The game\n"
		"# reads this file when it starts: restart it after an edit. Delete the\n"
		"# file to go back to the defaults.\n"
		"# Each setting can also be set for one run with the environment variable\n"
		"# named with it, which wins over this file.\n"
		CONFIG_VERSION_TEXT);
#endif
	/* each section once, where its first setting is, with all of its
	settings: TOML refuses a section twice, and the whole file would go
	unread (config_join_sections) */
	for (index = 0; index < NUMBER_OF_CONFIG_SETTINGS; index++)
	{
		const struct config_setting *setting = &config_settings[index];
		const char *dot = strchr(setting->name, '.');
		size_t length, other;
		char buffer[64];

		if (!(setting->platforms & CONFIG_PLATFORM) || !dot)
			continue;
		length = (size_t)(dot - setting->name);
		for (other = 0; other < index; other++)
		{
			if ((config_settings[other].platforms & CONFIG_PLATFORM) &&
				!strncmp(config_settings[other].name, setting->name, length + 1))
				break;
		}
		if (other < index)
			continue;
		snprintf(section, sizeof(section), "%.*s", (int)length, setting->name);
		snprintf(buffer, sizeof(buffer), "\n[%s]\n", section);
		config_append(&text, buffer);
		for (other = index; other < NUMBER_OF_CONFIG_SETTINGS; other++)
		{
			if ((config_settings[other].platforms & CONFIG_PLATFORM) &&
				!strncmp(config_settings[other].name, setting->name, length + 1))
				config_append_setting(&text, &config_settings[other]);
		}
	}
	return text.buffer;
}

/* whether text has the setting's line in its section: as a value, or (with
commented) also commented out at its default */
static int config_text_has_key(const char *text, const char *name, int commented)
{
	const char *dot = strchr(name, '.');
	char section[64], current[64] = "";
	const char *line;

	snprintf(section, sizeof(section), "%.*s", (int)(dot - name), name);
	for (line = text; *line;)
	{
		const char *end = line + strcspn(line, "\n");

		if (!config_line_section(line, end, current, sizeof(current)) && !strcmp(current, section) &&
			(config_line_key(line, end, dot + 1) || (commented && config_line_commented_key(line, end, dot + 1))))
		{
			return 1;
		}
		line = *end ? end + 1 : end;
	}
	return 0;
}

/* an older controls file may already use F3 in either binding */
static int config_f3_bound(size_t teammate_names)
{
	size_t index;

	for (index = 0; index < NUMBER_OF_CONFIG_SETTINGS; index++)
	{
		const char *key = config_values[index].string;

		if (index == teammate_names || strncmp(config_settings[index].name, "controls.", 9) || !key ||
			!strncmp(config_settings[index].name, "controls.dev_", 13)) /* AE hook */
			continue;
		while (*key)
		{
			key += strspn(key, " ,");
			if ((key[0] == 'F' || key[0] == 'f') && key[1] == '3')
			{
				const char *end = key + 2 + strspn(key + 2, " ");

				if (!*end || *end == ',')
					return 1;
			}
			key += strcspn(key, ",");
		}
	}
	return 0;
}

/* the settings of this build that text (the file, parsed as table) lacks,
neither a value nor commented out at a default, added to it in their
sections (commented out), keeping the rest as it is: a newer version's
settings appear in an older file. Returns the new text, or NULL if nothing
was missing */
static char *config_add_missing(const char *text, toml_datum_t table)
{
	char *result = NULL;
	size_t index;

	for (index = 0; index < NUMBER_OF_CONFIG_SETTINGS; index++)
	{
		const struct config_setting *setting = &config_settings[index];
		struct config_setting upgrade;
		const char *dot = strchr(setting->name, '.');
		const char *current = result ? result : text;
		struct config_text block = { NULL, 0, 0 };
		struct config_text updated = { NULL, 0, 0 };
		char header[40];
		const char *line;
		const char *insert = NULL;

		if (!(setting->platforms & CONFIG_PLATFORM) || !dot || toml_seek(table, setting->name).type != TOML_UNKNOWN ||
			config_pending[index] || config_text_has_key(current, setting->name, 1))
			continue;
		if (!strcmp(setting->name, "controls.teammate_names") &&
			config_values[index].string && !config_values[index].string[0])
		{
			upgrade = *setting;
			upgrade.default_value = "\"\"";
			setting = &upgrade;
		}
		snprintf(header, sizeof(header), "[%.*s]", (int)(dot - setting->name), setting->name);
		/* the end of the section's last line that is not blank */
		for (line = current; *line; )
		{
			const char *start = line;
			size_t length = strcspn(line, "\n");

			while (*start == ' ' || *start == '\t')
				start++;
			if (insert && *start == '[')
				break;
			if (!insert && !strncmp(start, header, strlen(header)))
				insert = line + length;
			else if (insert && start < line + length && *start != '\r')
				insert = line + length;
			line += length;
			if (*line)
				line++;
		}
		if (insert)
		{
			if (*insert)
				insert++;
			config_append_setting(&block, setting);
		}
		else
		{
			/* no such section: a new one at the end */
			insert = current + strlen(current);
			config_append(&block, current[0] && insert[-1] != '\n' ? "\n\n" : "\n");
			config_append(&block, header);
			config_append(&block, "\n");
			config_append_setting(&block, setting);
		}
		if (!block.buffer)
			continue;
		{
			char *before = config_copy(current, (size_t)(insert - current));

			if (before)
				config_append(&updated, before);
			free(before);
		}
		if (insert > current && insert[-1] != '\n')
			config_append(&updated, "\n");
		config_append(&updated, block.buffer);
		config_append(&updated, insert);
		free(block.buffer);
		if (updated.buffer)
		{
			free(result);
			result = updated.buffer;
			platform_log("settings: added %s (new in this version) at its default", setting->name);
		}
	}
	return result;
}

static int config_line_section(const char *line, const char *end, char *section, size_t size);

/* text from start to end, appended */
static void config_append_range(struct config_text *text, const char *start, const char *end)
{
	char *copy = config_copy(start, (size_t)(end - start));

	if (copy)
		config_append(text, copy);
	free(copy);
}

/* a file with a section twice, which TOML refuses (the defaults of the
versions from 2026-10-10 had a second [display] after [game]): each
section's later parts moved to the end of its first, the rest kept as it
is. Returns the new text, or NULL if no section is there twice */
static char *config_join_sections(const char *text)
{
	enum { PARTS_MAXIMUM = 64 };
	struct
	{
		char name[64];
		const char *start, *end;
	} parts[PARTS_MAXIMUM];
	struct config_text joined = { NULL, 0, 0 };
	const char *line;
	const char *first_part = NULL;
	int count = 0, repeated = 0, index, other;

	/* the parts, each from its section's line to the next one's */
	for (line = text; *line; )
	{
		size_t length = strcspn(line, "\n");
		char name[64];

		if (config_line_section(line, line + length, name, sizeof(name)))
		{
			if (count == PARTS_MAXIMUM)
				return NULL;
			if (count)
				parts[count - 1].end = line;
			else
				first_part = line;
			for (other = 0; other < count; other++)
				repeated |= !strcmp(parts[other].name, name);
			strcpy(parts[count].name, name);
			parts[count].start = line;
			count++;
		}
		line += length;
		if (*line)
			line++;
	}
	if (!repeated)
		return NULL;
	parts[count - 1].end = line;

	config_append_range(&joined, text, first_part);
	for (index = 0; index < count; index++)
	{
		for (other = 0; other < index && strcmp(parts[other].name, parts[index].name); other++)
			;
		if (other < index)
			continue;
		config_append_range(&joined, parts[index].start, parts[index].end);
		for (other = index + 1; other < count; other++)
		{
			const char *body;

			if (strcmp(parts[other].name, parts[index].name))
				continue;
			/* (its settings, without its section's line) */
			body = memchr(parts[other].start, '\n', (size_t)(parts[other].end - parts[other].start));
			if (!body)
				continue;
			if (joined.length && joined.buffer[joined.length - 1] != '\n')
				config_append(&joined, "\n");
			config_append_range(&joined, body + 1, parts[other].end);
		}
	}
	return joined.buffer;
}

/* ---------- values */

static int config_text_is_false(const char *text)
{
	char lower[8];
	size_t index;

	for (index = 0; index + 1 < sizeof(lower) && text[index]; index++)
		lower[index] = (char)tolower((unsigned char)text[index]);
	lower[index] = 0;
	return !strcmp(lower, "0") || !strcmp(lower, "false") || !strcmp(lower, "no") || !strcmp(lower, "off");
}

/* whether a variable that only has to be set (_environment_set_is_true or
_environment_set_is_false) is: empty, "0", "false", "no" or "off" is not */
static int config_environment_set(const char *text)
{
	return text[0] && !config_text_is_false(text);
}

static void config_set_from_text(struct config_value *value, enum config_type type, const char *text)
{
	switch (type)
	{
	case _config_boolean:
		value->boolean = !config_text_is_false(text);
		break;
	case _config_integer:
		value->integer = strtol(text, NULL, 10);
		break;
	case _config_real:
		value->real = strtod(text, NULL);
		break;
	case _config_string:
		/* (the old string is kept, not freed: config_string's callers hold
		its pointer, and Settings writes few, seldom) */
		value->string = strdup(text);
		break;
	}
}

static int config_was_boolean(const char *name);

/* the value in the file, if it is there and of the setting's type */
static void config_set_from_file(struct config_value *value, const struct config_setting *setting,
	toml_datum_t table)
{
	toml_datum_t datum = toml_seek(table, setting->name);
	int wrong_type = 0;

	if (datum.type == TOML_UNKNOWN)
		return;
	switch (setting->type)
	{
	case _config_boolean:
		if (datum.type == TOML_BOOLEAN)
			value->boolean = datum.u.boolean;
		else
			wrong_type = 1;
		break;
	case _config_integer:
		if (datum.type == TOML_INT64)
			value->integer = (long)datum.u.int64;
		else
			wrong_type = 1;
		break;
	case _config_real:
		if (datum.type == TOML_FP64)
			value->real = datum.u.fp64;
		else if (datum.type == TOML_INT64)
			value->real = (double)datum.u.int64;
		else
			wrong_type = 1;
		break;
	case _config_string:
		if (datum.type == TOML_BOOLEAN && !strcmp(setting->name, "display.bloom"))
		{
			/* Older playtests stored Bloom as an on/off switch. */
			free(value->string);
			value->string = strdup(datum.u.boolean ? "default" : "off");
		}
		else if (datum.type == TOML_STRING)
		{
			free(value->string);
			value->string = strdup(datum.u.s);
		}
		/* (true or false: an earlier version's string setting that was true or
		false before that, read as the text: config_carry_over; or a word
		setting that once was true or false: config_old_words) */
		else if (datum.type == TOML_BOOLEAN &&
			(setting->platforms == _platform_none || config_was_boolean(setting->name)))
		{
			free(value->string);
			value->string = strdup(datum.u.boolean ? "true" : "false");
		}
		else
		{
			wrong_type = 1;
		}
		break;
	}
	if (wrong_type)
	{
		static const char *const expected[] = { "true or false", "a whole number", "a number", "a quoted string" };

		platform_log("config.toml line %d: %s should be %s; using %s", datum.lineno, setting->name,
			expected[setting->type], setting->default_value);
	}
	else
	{
		value->chosen = 1;
	}
}

/* how many times a setting has been written (config_write): readers that
keep a setting watch this, to read it again */
static volatile unsigned long config_change_count;

/* the settings by name's hash, made the first time one is looked for: the
game asks for settings by name many times a frame (every config_string,
config_boolean...), each a walk of the whole table otherwise. Open
addressing, a slot an index plus one (0 empty) */
enum
{
	CONFIG_NAME_SLOTS = 4096, /* AE hook */
};
static unsigned short config_name_slots[CONFIG_NAME_SLOTS];
static int config_names_hashed;
/* (half full at most: a name's probe is short) */
typedef char config_name_slots_room[NUMBER_OF_CONFIG_SETTINGS < CONFIG_NAME_SLOTS / 2 ? 1 : -1];

static unsigned long config_name_hash(const char *name)
{
	unsigned long hash = 2166136261UL;

	while (*name)
		hash = (hash ^ (unsigned char)*name++) * 16777619UL;
	return hash;
}

/* (any thread may be first: each makes the same table, and it is taken
only once whole) */
static void config_names_hash(void)
{
	size_t index;

	for (index = 0; index < NUMBER_OF_CONFIG_SETTINGS; index++)
	{
		unsigned long slot = config_name_hash(config_settings[index].name) % CONFIG_NAME_SLOTS;

		while (config_name_slots[slot] && config_name_slots[slot] != index + 1)
			slot = (slot + 1) % CONFIG_NAME_SLOTS;
		config_name_slots[slot] = (unsigned short)(index + 1);
	}
	__atomic_store_n(&config_names_hashed, 1, __ATOMIC_RELEASE);
}

static long config_setting_index(const char *name)
{
	size_t index;

	if (!__atomic_load_n(&config_names_hashed, __ATOMIC_ACQUIRE))
		config_names_hash();
	if (__atomic_load_n(&config_names_hashed, __ATOMIC_ACQUIRE))
	{
		unsigned long slot = config_name_hash(name) % CONFIG_NAME_SLOTS;

		while (config_name_slots[slot])
		{
			index = config_name_slots[slot] - 1;
			if (!strcmp(config_settings[index].name, name))
				return (long)index;
			slot = (slot + 1) % CONFIG_NAME_SLOTS;
		}
		return -1;
	}
	for (index = 0; index < NUMBER_OF_CONFIG_SETTINGS; index++)
	{
		if (!strcmp(config_settings[index].name, name))
			return (long)index;
	}
	return -1;
}

/* a key in the file that is no setting, likely misspelt or in the wrong
section: said in the log, with the section of a setting of that name */
static void config_report_unknown_key(int line, const char *name)
{
	const char *key = strrchr(name, '.');
	const char *found = NULL;
	size_t index, count = 0;

	key = key ? key + 1 : name;
	for (index = 0; index < NUMBER_OF_CONFIG_SETTINGS; index++)
	{
		const char *dot = strchr(config_settings[index].name, '.');

		if (dot && !strcmp(dot + 1, key))
		{
			found = config_settings[index].name;
			count++;
		}
	}
	/* (only a name one setting has: the section is then sure) */
	if (count == 1)
	{
		platform_log("config.toml line %d: unknown setting %s, ignored (%s goes under [%.*s])", line, name, key,
			(int)(strchr(found, '.') - found), found);
	}
	else
	{
		platform_log("config.toml line %d: unknown setting %s, ignored", line, name);
	}
}

/* keys in the file that are no setting, likely misspelt */
static void config_report_unknown_keys(toml_datum_t table)
{
	int section_index;

	for (section_index = 0; section_index < table.u.tab.size; section_index++)
	{
		toml_datum_t section = table.u.tab.value[section_index];
		int key_index;

		if (!strcmp(table.u.tab.key[section_index], "config_version"))
			continue;
		if (section.type != TOML_TABLE)
		{
			config_report_unknown_key(section.lineno, table.u.tab.key[section_index]);
			continue;
		}
		for (key_index = 0; key_index < section.u.tab.size; key_index++)
		{
			char name[128];

			snprintf(name, sizeof(name), "%s.%s", table.u.tab.key[section_index], section.u.tab.key[key_index]);
			if (config_setting_index(name) < 0)
				config_report_unknown_key(section.u.tab.value[key_index].lineno, name);
		}
	}
}

/* ---------- older files */

/* the settings whose default an earlier version had otherwise, with that
default as it was written */
static const struct
{
	const char *name;
	const char *default_value;
	/* whether a file of the current layout holding it is moved to the
	current default too (the value was never a choice a player made) */
	int follow;
	/* for an existing file that has the setting at the old default (or not
	set): the change in words, to ask about it (config_find_new_defaults) */
	const char *change;
} config_old_defaults[] =
{
	/* upstream's, which ChupathingyCE kept until v0.5.2b */
	{ "display.menus", "\"pc\"", 0, NULL },
	/* ChupathingyCE's from v0.5.2b, before Arena Evolved went back to "pc" */
	{ "display.menus", "\"xbox\"", 0, NULL },
	/* (0.7.8) Arena Evolved's new defaults, for a file that exists: the player is asked once at the main menu
	(ae_defaults_offer.c; config_find_new_defaults), with these words, one line a change (a setting that is part of
	the line before it has the same words: the line is said once). A value the player set (a line at the old
	default) is not asked about; "keep mine" writes the old values */
	{ "input.aim_control", "\"classic\"", 0, "Modern aim on the controller" },
	{ "display.enemy_name_color", "\"classic\"", 0, "Red enemy names" },
	{ "network.shield_effects", "\"stock\"", 0, "Shield glow and the overshield look" },
	{ "display.shield_glow", "false", 0, "Shield glow and the overshield look" },
	{ "display.overshield_effect", "false", 0, "Shield glow and the overshield look" },
	{ "display.viewmodel_shield", "false", 0, "Shield glow and the overshield look" },
	{ "game.callouts", "\"off\"", 0, "Item and match callouts (spoken)" },
	{ "game.callout_detail", "\"standard\"", 0, "Item and match callouts (spoken)" },
	{ "display.powerup_timers", "false", 0, "Powerup timers" },
	{ "display.anisotropic", "\"off\"", 0, "Sharper textures and smoother edges (PC)" },
	{ "display.anti_aliasing", "\"off\"", 0, "Sharper textures and smoother edges (PC)" },
	{ "display.model_detail", "\"stock\"", 0, "More detail on far models, per-pixel lighting (PC)" },
	{ "display.per_pixel_lighting", "false", 0, "More detail on far models, per-pixel lighting (PC)" },
	{ "network.map_share_internet", "false", 0, "Hosts send maps to internet players" },
	{ "network.map_share_upload", "1024", 0, "Faster map sharing" },
	{ "network.map_seed_upload", "256", 0, "Faster map sharing" },
	{ "input.zoom_mode", "\"toggle\"", 0, "Zoom: a tap steps the zoom, a hold zooms while held" },
	{ "network.browser_pings", "false", 0, "Server pings in the server browser" },
	{ "display.fov", "0.0", 0, "Wider field of view (85)" },
	{ "display.viewmodel_fov", "0.0", 0, "Wider field of view (85)" },
	{ "display.match_clock", "\"down\"", 0, "Match clock with the time left and the time played" },
	{ "display.first_person_legs", "false", 0, "Your own legs in first person" },
	{ "display.zoom_blur", "true", 0, "No blur at the scope's edges" },
	/* (0.8.0) */
	{ "game.announcer", "\"classic\"", 0, "The MCC announcer, when MCC is installed" },
	/* (for a new install only: not asked about; config_pin_old_defaults keeps them for a file that exists) */
	{ "input.mouse_style", "\"classic\"", 0, NULL },
	{ "input.wheel_zoom", "false", 0, NULL },
	{ "controls.zoom", "\"Z, Mouse Middle\"", 0, NULL },
	{ "controls.throw_grenade", "\"Mouse Right, G\"", 0, NULL },
};

#define NUMBER_OF_CONFIG_OLD_DEFAULTS (sizeof(config_old_defaults) / sizeof(config_old_defaults[0]))

/* whether the file's value is the default written as text */
static int config_datum_is(toml_datum_t datum, enum config_type type, const char *text)
{
	struct config_value value = { 0, 0, 0.0, NULL };
	size_t length = strlen(text);

	switch (type)
	{
	case _config_boolean:
		config_set_from_text(&value, type, text);
		return datum.type == TOML_BOOLEAN && !datum.u.boolean == !value.boolean;
	case _config_integer:
		config_set_from_text(&value, type, text);
		return datum.type == TOML_INT64 && datum.u.int64 == value.integer;
	case _config_real:
		config_set_from_text(&value, type, text);
		return (datum.type == TOML_FP64 && datum.u.fp64 == value.real) ||
			(datum.type == TOML_INT64 && (double)datum.u.int64 == value.real);
	case _config_string:
		/* (a TOML basic string without escapes) */
		return datum.type == TOML_STRING && length >= 2 && strlen(datum.u.s) == length - 2 &&
			!strncmp(datum.u.s, text + 1, length - 2);
	}
	return 0;
}

/* a setting's line the player changed but left commented out, "# key =
value" with a value other than the default written there: it does nothing,
which the log says (the file as the game writes it, every line at its
default, says nothing). A setting given a value elsewhere in the file is
left alone */
static void config_report_commented(const char *text, toml_datum_t table)
{
	char section[64] = "";
	const char *line;
	int line_number = 1;

	for (line = text; *line; line_number++)
	{
		const char *end = line + strcspn(line, "\n");
		const char *next = *end ? end + 1 : end;
		size_t index;

		for (index = 0; !config_line_section(line, end, section, sizeof(section)) &&
			index < NUMBER_OF_CONFIG_SETTINGS; index++)
		{
			const struct config_setting *setting = &config_settings[index];
			const char *dot = strchr(setting->name, '.');
			const char *value;
			char *probe;
			size_t probe_size;
			toml_result_t parsed;
			int same;

			if (!(setting->platforms & CONFIG_PLATFORM) || !dot ||
				strncmp(section, setting->name, (size_t)(dot - setting->name)) ||
				section[dot - setting->name] != 0 || !config_line_commented_key(line, end, dot + 1))
			{
				continue;
			}
			if (toml_seek(table, setting->name).type != TOML_UNKNOWN || config_pending[index])
				break;
			/* (the value read as TOML: 1.0 is 1.00) */
			value = (const char *)memchr(line, '=', (size_t)(end - line)) + 1;
			probe_size = (size_t)(end - value) + 8;
			probe = malloc(probe_size);
			if (!probe)
				break;
			snprintf(probe, probe_size, "v = %.*s\n", (int)(end - value), value);
			parsed = toml_parse(probe, (int)strlen(probe));
			same = parsed.ok && config_datum_is(toml_seek(parsed.toptab, "v"), setting->type, setting->default_value);
			toml_free(parsed);
			free(probe);
			if (!same)
			{
				platform_log("config.toml line %d: %s is commented out, so it does nothing; remove the '# ' to use it",
					line_number, setting->name);
			}
			break;
		}
		line = next;
	}
}

/* a file from before config_version (text, parsed as table) wrote every
setting at the default of the version that wrote it, so that a default
changed since never reached it: its lines holding this version's default
are commented out at it, as a new file has them, and config_version
written. Any other value stays, being the player's, even an older
version's default (the player may have chosen it: display.menus = "gearbox"),
which the log says. Returns the new text, or NULL if the file has its
version */
static char *config_update_layout(const char *text, toml_datum_t table)
{
	toml_datum_t version = toml_seek(table, "config_version");
	int lines[NUMBER_OF_CONFIG_SETTINGS];
	struct config_text out = { NULL, 0, 0 };
	int line_number = 1, defaults = 0, version_written;
	const char *line;
	size_t index;

	if (version.type == TOML_INT64 && version.u.int64 >= CONFIG_VERSION)
		return NULL;
	/* (an older version's line is changed where it is) */
	version_written = version.type != TOML_UNKNOWN;
	for (index = 0; index < NUMBER_OF_CONFIG_SETTINGS; index++)
	{
		const struct config_setting *setting = &config_settings[index];
		toml_datum_t datum = toml_seek(table, setting->name);
		size_t old;

		lines[index] = 0;
		if (datum.type == TOML_UNKNOWN)
			continue;
		if (config_datum_is(datum, setting->type, setting->default_value))
		{
			lines[index] = datum.lineno;
			continue;
		}
		for (old = 0; old < NUMBER_OF_CONFIG_OLD_DEFAULTS; old++)
		{
			if (!strcmp(config_old_defaults[old].name, setting->name) &&
				config_datum_is(datum, setting->type, config_old_defaults[old].default_value))
			{
				platform_log("settings: %s = %s is kept (an older version's default; this version's is %s, which "
					"commenting the line out follows)", setting->name,
					config_old_defaults[old].default_value, setting->default_value);
			}
		}
	}
	for (line = text; *line; line_number++)
	{
		const char *end = line + strcspn(line, "\n");
		const char *next = *end ? end + 1 : end;
		char section[64];
		long setting_index = -1;

		for (index = 0; index < NUMBER_OF_CONFIG_SETTINGS; index++)
		{
			/* (only the line "key = value" in the section: not a dotted key
			or an inline table, which hold more) */
			if (lines[index] == line_number &&
				config_line_key(line, end, strchr(config_settings[index].name, '.') + 1))
			{
				setting_index = (long)index;
			}
		}
		if (version.type != TOML_UNKNOWN && version.lineno == line_number &&
			config_line_key(line, end, "config_version"))
		{
			config_append(&out, CONFIG_VERSION_LINE);
		}
		else if (setting_index >= 0)
		{
			const struct config_setting *setting = &config_settings[setting_index];
			char buffer[256];

			snprintf(buffer, sizeof(buffer), "# %s = %s\n", strchr(setting->name, '.') + 1, setting->default_value);
			config_append(&out, buffer);
			defaults++;
		}
		else
		{
			char *copy;

			/* (the version goes before the first section, as TOML has it,
			after the blank line that is there) */
			if (!version_written && config_line_section(line, end, section, sizeof(section)))
			{
				config_append(&out, CONFIG_VERSION_LINES "\n");
				version_written = 1;
			}
			copy = config_copy(line, (size_t)(next - line));
			if (copy)
				config_append(&out, copy);
			free(copy);
		}
		line = next;
	}
	if (!version_written)
	{
		if (out.length && out.buffer[out.length - 1] != '\n')
			config_append(&out, "\n");
		config_append(&out, CONFIG_VERSION_TEXT);
	}
	platform_log("settings: config.toml updated (config_version %d): %d lines at this version's default commented "
		"out, to follow it; every other value is kept", CONFIG_VERSION, defaults);
	return out.buffer;
}

/* (AE) display.ping, where an earlier version had the performance line's PING (display.performance on, and
display.performance_ping, on by default): "number", unless display.ping is set itself */
static void ae_config_carry_over_ping(void) /* AE hook */
{
	struct config_value *ping = &config_values[config_setting_index("display.ping")];
	const struct config_value *performance = &config_values[config_setting_index("display.performance")];
	const struct config_value *earlier = &config_values[config_setting_index("display.performance_ping")];
	const char *carried;

	if (ping->chosen)
		return;
	if (!performance->string || !performance->string[0] || !strcmp(performance->string, "off") || !earlier->boolean)
		return;
	carried = "number";
	free(ping->string);
	ping->string = strdup(carried);
	platform_log("settings: the performance line's ping (an earlier version's): display.ping \"%s\"", carried);
}

/* (AE) display.target_framerate and display.split_target_framerate, where an earlier version's display.target_60_fps
and display.split_target_60_fps are set: their true as "60", false as "off" (ae_target_framerate_carry_over), unless
the new one is set itself */
static void ae_config_carry_over_target_framerate(void) /* AE hook */
{
	static const char *const names[][2] =
	{
		{ "display.target_framerate", "display.target_60_fps" },
		{ "display.split_target_framerate", "display.split_target_60_fps" },
	};
	size_t index;

	for (index = 0; index < sizeof(names) / sizeof(names[0]); index++)
	{
		struct config_value *target = &config_values[config_setting_index(names[index][0])];
		const struct config_value *earlier = &config_values[config_setting_index(names[index][1])];
		const char *carried;

		if (target->chosen || !earlier->chosen)
			continue;
		carried = AE_TARGET_FRAMERATE_CARRY_OVER(earlier->boolean);
		free(target->string);
		target->string = strdup(carried);
		platform_log("settings: %s (an earlier version's) is %s: %s \"%s\"", names[index][1],
			earlier->boolean ? "true" : "false", names[index][0], carried);
	}
}

static const struct config_value *config_value(const char *name, enum config_type type);

/* (AE) whether a setting was set (the file, the environment or Settings), not left at its default */
int ae_config_chosen(const char *name) /* AE hook */
{
	long index = config_setting_index(name);

	if (index < 0)
		return 0;
	config_value(name, config_settings[index].type);
	return config_values[index].chosen != 0;
}

/* settings that replaced an earlier version's, which an older file (or the
environment) still sets instead: display.performance and
display.performance_position from display.performance_overlay (its line:
"full") or else display.fps_counter (the frame rate: "fps"), each
"top_left", "top_right" or "off" (true the top right, false off). The
replacing setting keeps its value where it is set itself, as it is once
Settings writes it; the earlier ones are left in the file, and not written
in a new one (_platform_none) */
/* (AE) audio.resampling, ChupathingyCE's name of OpenCE's audio.resampler: its value, unless audio.resampler is
set itself */
static void ae_config_carry_over_resampling(void) /* AE hook */
{
	struct config_value *resampler = &config_values[config_setting_index("audio.resampler")];
	const struct config_value *resampling = &config_values[config_setting_index("audio.resampling")];

	if (resampler->chosen || !resampling->chosen || !resampling->string[0])
		return;
	free(resampler->string);
	resampler->string = strdup(resampling->string);
	platform_log("settings: audio.resampling (an earlier version's setting) is \"%s\": audio.resampler \"%s\"",
		resampling->string, resampler->string);
}

static void config_carry_over(void)
{
	static const struct
	{
		const char *name;
		const char *level;
	} earlier[] =
	{
		{ "display.performance_overlay", "full" },
		{ "display.fps_counter", "fps" },
	};
	struct config_value *level = &config_values[config_setting_index("display.performance")];
	struct config_value *position = &config_values[config_setting_index("display.performance_position")];
	struct config_value *disc = &config_values[config_setting_index("game.disc")]; /* AE hook */
	const struct config_value *mod = &config_values[config_setting_index("game.mod")];
	size_t index;

	/* (game.mod, earlier releases' game.disc: the disc it names, unless game.disc is set itself) */
	if (!disc->chosen && mod->chosen && mod->string[0])
	{
		free(disc->string);
		disc->string = strdup(mod->string);
		platform_log("settings: game.mod (an earlier version's setting) is \"%s\": game.disc \"%s\"", mod->string,
			disc->string);
	}
	ae_config_carry_over_resampling(); /* AE hook */
	ae_config_carry_over_ping(); /* AE hook */
	ae_config_carry_over_target_framerate(); /* AE hook */
	/* (ChupathingyCE 0.8.0b's display.loading_screen_min_seconds: a campaign
	level's least time now, unless that is set itself) */
	{
		const struct config_value *old = &config_values[config_setting_index("display.loading_screen_min_seconds")];
		struct config_value *campaign = &config_values[config_setting_index("display.loading_screen_campaign_seconds")];

		if (old->chosen && !campaign->chosen)
		{
			campaign->real = old->real;
			platform_log("settings: display.loading_screen_min_seconds (an earlier version's setting) is %.1f: "
				"display.loading_screen_campaign_seconds", old->real);
		}
	}
	if (level->chosen && position->chosen)
		return;
	for (index = 0; index < sizeof(earlier) / sizeof(earlier[0]); index++)
	{
		const struct config_value *value = &config_values[config_setting_index(earlier[index].name)];

		if (!value->chosen || !value->string[0] || config_text_is_false(value->string))
			continue;
		/* (nothing holds the defaults' strings yet) */
		if (!level->chosen)
		{
			free(level->string);
			level->string = strdup(earlier[index].level);
		}
		if (!position->chosen)
		{
			free(position->string);
			position->string = strdup(!strcmp(value->string, "top_left") ? "top_left" : "top_right");
		}
		platform_log("settings: %s (an earlier version's setting) is %s: display.performance \"%s\", "
			"display.performance_position \"%s\"", earlier[index].name, value->string, level->string,
			position->string);
		break;
	}
}

/* whether the value is the setting's default, or one an earlier version had */
static int config_datum_is_a_default(toml_datum_t datum, const struct config_setting *setting)
{
	size_t old;

	if (config_datum_is(datum, setting->type, setting->default_value))
		return 1;
	for (old = 0; old < NUMBER_OF_CONFIG_OLD_DEFAULTS; old++)
	{
		if (!strcmp(config_old_defaults[old].name, setting->name) &&
			config_datum_is(datum, setting->type, config_old_defaults[old].default_value))
		{
			return 1;
		}
	}
	return 0;
}

/* whether text has the setting commented out at a default in its section,
"# key = ..." */
static int config_text_has_commented_key(const char *text, const char *name)
{
	const char *dot = strchr(name, '.');
	char section[64], current[64] = "";
	const char *line;

	snprintf(section, sizeof(section), "%.*s", (int)(dot - name), name);
	for (line = text; *line;)
	{
		const char *end = line + strcspn(line, "\n");

		if (!config_line_section(line, end, current, sizeof(current)) && !strcmp(current, section) &&
			config_line_commented_key(line, end, dot + 1))
		{
			return 1;
		}
		line = *end ? end + 1 : end;
	}
	return 0;
}

/* whether the line (from its '#') is a setting commented out, "# key = ..." */
static int config_line_is_commented_setting(const char *line)
{
	const char *start;

	line++;
	while (*line == ' ' || *line == '\t')
		line++;
	start = line;
	while ((*line >= 'a' && *line <= 'z') || (*line >= '0' && *line <= '9') || *line == '_')
		line++;
	if (line == start)
		return 0;
	while (*line == ' ' || *line == '\t')
		line++;
	return *line == '=';
}

/* a version from before config_version, run on a file of this layout, sees
the settings commented out at their default as missing, and adds each as a
value at its own default (with its comment, after a blank line) at the end
of its section: the file then holds the setting twice, "# key = default"
from this layout and "key = value" from the older version, and the value
pins the older version's default. Such a value that is a default, this
version's or an older one, is taken out with its comment, so that the
setting follows this version's default again; a value that is no default
stays, being the player's. Returns the new text, or NULL if there was none */
static char *config_drop_added_defaults(const char *text, toml_datum_t table)
{
	toml_datum_t version = toml_seek(table, "config_version");
	int lines[NUMBER_OF_CONFIG_SETTINGS];
	struct config_text out = { NULL, 0, 0 };
	int line_number = 1, dropped = 0, any = 0;
	const char *line;
	size_t index;

	if (version.type != TOML_INT64 || version.u.int64 < 2)
		return NULL;
	for (index = 0; index < NUMBER_OF_CONFIG_SETTINGS; index++)
	{
		const struct config_setting *setting = &config_settings[index];
		toml_datum_t datum = toml_seek(table, setting->name);

		lines[index] = 0;
		if (datum.type != TOML_UNKNOWN && config_datum_is_a_default(datum, setting) &&
			config_text_has_commented_key(text, setting->name))
		{
			lines[index] = datum.lineno;
			any = 1;
		}
	}
	if (!any)
		return NULL;
	for (line = text; *line; line_number++)
	{
		const char *end = line + strcspn(line, "\n");
		const char *next = *end ? end + 1 : end;
		int drop = 0;

		for (index = 0; index < NUMBER_OF_CONFIG_SETTINGS && !drop; index++)
		{
			drop = lines[index] == line_number &&
				config_line_key(line, end, strchr(config_settings[index].name, '.') + 1);
		}
		if (drop)
		{
			/* (its comment above it, and the blank line before that) */
			while (out.length)
			{
				size_t start = out.length - 1;
				const char *first;

				while (start > 0 && out.buffer[start - 1] != '\n')
					start--;
				for (first = out.buffer + start; *first == ' ' || *first == '\t'; first++)
				{
				}
				/* (not another setting's line, "# key = value") */
				if (*first != '#' || config_line_is_commented_setting(first))
					break;
				out.length = start;
				out.buffer[start] = 0;
			}
			if (out.length >= 2 && out.buffer[out.length - 1] == '\n' && out.buffer[out.length - 2] == '\n')
				out.buffer[--out.length] = 0;
			dropped++;
		}
		else
		{
			char *copy = config_copy(line, (size_t)(next - line));

			if (copy)
				config_append(&out, copy);
			free(copy);
		}
		line = next;
	}
	platform_log("settings: config.toml held %d settings twice, commented out and as a default an older version "
		"added; those values are taken out, to follow this version's defaults", dropped);
	return out.buffer;
}

/* a default's text without its quotes, as config_write takes it */
static void config_unquote(const char *text, char *out, size_t size)
{
	size_t length = strlen(text);

	if (length >= 2 && text[0] == '"')
	{
		text++;
		length -= 2;
	}
	if (length >= size)
		length = size - 1;
	memcpy(out, text, length);
	out[length] = 0;
}

#ifndef HALO_SERVER
/* whether the setting is commented out in text ("# key = ...") at the value
(a default as written): 1 if so, 0 if at another, -1 if it is not there */
static int config_commented_value_is(const char *text, const struct config_setting *setting, const char *value_text)
{
	const char *dot = strchr(setting->name, '.');
	char section[64], current[64] = "";
	const char *line;

	snprintf(section, sizeof(section), "%.*s", (int)(dot - setting->name), setting->name);
	for (line = text; *line;)
	{
		const char *end = line + strcspn(line, "\n");

		if (!config_line_section(line, end, current, sizeof(current)) && !strcmp(current, section) &&
			config_line_commented_key(line, end, dot + 1))
		{
			const char *value = (const char *)memchr(line, '=', (size_t)(end - line)) + 1;
			size_t probe_size = (size_t)(end - value) + 8;
			char *probe = malloc(probe_size);
			toml_result_t parsed;
			int same;

			if (!probe)
				return 0;
			snprintf(probe, probe_size, "v = %.*s\n", (int)(end - value), value);
			parsed = toml_parse(probe, (int)strlen(probe));
			same = parsed.ok && config_datum_is(toml_seek(parsed.toptab, "v"), setting->type, value_text);
			toml_free(parsed);
			free(probe);
			return same;
		}
		line = *end ? end + 1 : end;
	}
	return -1;
}

#endif

/* An existing file (text, parsed as table) whose settings this version's
defaults would change: those at an older default that follow the default (at
the old one, commented out, or not there at all, the file being from before
the setting), and those an older version wrote as a value beside the
commented one (config_drop_added_defaults). They are listed in
config_pending, to be asked about once (config_new_defaults_pending); the
file is left as it is, and the settings keep their old values, until the
player answers. A file that was answered (game.defaults_answered) has none.
The dedicated server keeps its own defaults and is never asked. */
static void config_find_new_defaults(const char *text, toml_datum_t table)
{
#ifndef HALO_SERVER
	toml_datum_t version = toml_seek(table, "config_version");
	toml_datum_t answered = toml_seek(table, "game.defaults_answered");
	size_t old;

	if (answered.type == TOML_INT64 && answered.u.int64 >= CONFIG_DEFAULTS_GENERATION)
		return;
	for (old = 0; old < NUMBER_OF_CONFIG_OLD_DEFAULTS; old++)
	{
		long index = config_old_defaults[old].change ? config_setting_index(config_old_defaults[old].name) : -1;
		const struct config_setting *setting;
		toml_datum_t datum;

		if (index < 0)
			continue;
		setting = &config_settings[index];
		if (!(setting->platforms & CONFIG_PLATFORM) || !strcmp(config_old_defaults[old].default_value, setting->default_value))
			continue;
		datum = toml_seek(table, setting->name);
		if (datum.type != TOML_UNKNOWN)
		{
			if (version.type == TOML_INT64 && version.u.int64 >= 2 &&
				config_datum_is(datum, setting->type, config_old_defaults[old].default_value) &&
				config_text_has_commented_key(text, setting->name))
			{
				config_pending[index] = 2;
			}
		}
		else if (config_commented_value_is(text, setting, config_old_defaults[old].default_value) != 0)
		{
			config_pending[index] = 1;
		}
		if (config_pending[index])
			config_pending_old[index] = config_old_defaults[old].default_value;
	}
#else
	(void)text;
	(void)table;
#endif
}

/* whether the line is blank */
static int config_line_blank(const char *line, const char *end)
{
	while (line < end && (*line == ' ' || *line == '\t' || *line == '\r'))
		line++;
	return line == end;
}

/* whether the line is a comment */
static int config_line_comment(const char *line, const char *end)
{
	while (line < end && (*line == ' ' || *line == '\t'))
		line++;
	return line < end && *line == '#';
}

/* a file that holds, for a setting whose old default is followed, that
default as a value: the setting's lines are taken out of it (the value, and
a copy commented out at that default with its help text of that day, each
with the comment above it and one blank line), and config_add_missing then
writes it again as this version has it, commented out at the current
default, so that it follows. Returns the new text, or NULL if there was
nothing to change */
static char *config_follow_old_defaults(const char *text, toml_datum_t table)
{
	char *result = NULL;
	size_t old;

	for (old = 0; old < NUMBER_OF_CONFIG_OLD_DEFAULTS; old++)
	{
		const char *source = result ? result : text;
		const struct config_setting *setting;
		struct config_text out = { NULL, 0, 0 };
		toml_datum_t datum;
		const char *dot, *line;
		const char **starts;
		size_t count = 0, capacity = 0, line_index, found = 0;
		unsigned char *drop;
		char section[64], current[64] = "";
		long index = config_old_defaults[old].follow ? config_setting_index(config_old_defaults[old].name) : -1;

		if (index < 0)
			continue;
		setting = &config_settings[index];
		datum = toml_seek(table, setting->name);
		if (!config_datum_is(datum, setting->type, config_old_defaults[old].default_value) ||
			config_datum_is(datum, setting->type, setting->default_value))
			continue;
		dot = strchr(setting->name, '.');
		snprintf(section, sizeof(section), "%.*s", (int)(dot - setting->name), setting->name);
		for (line = source; *line; line += strcspn(line, "\n") + (line[strcspn(line, "\n")] ? 1 : 0))
			capacity++;
		starts = malloc((capacity + 1) * sizeof(*starts));
		drop = calloc(capacity + 1, 1);
		if (!starts || !drop)
		{
			free(starts);
			free(drop);
			continue;
		}
		for (line = source; *line; line += strcspn(line, "\n") + (line[strcspn(line, "\n")] ? 1 : 0))
			starts[count++] = line;
		starts[count] = line;
		for (line_index = 0; line_index < count; line_index++)
		{
			const char *start = starts[line_index];
			const char *end = start + strcspn(start, "\n");

			if (config_line_section(start, end, current, sizeof(current)))
				continue;
			if (!strcmp(current, section) &&
				(config_line_key(start, end, dot + 1) || config_line_commented_key(start, end, dot + 1)))
			{
				size_t back = line_index;

				drop[line_index] = 1;
				found++;
				while (back > 0 && config_line_comment(starts[back - 1], starts[back - 1] + strcspn(starts[back - 1], "\n")))
					drop[--back] = 1;
				if (back > 0 && config_line_blank(starts[back - 1], starts[back - 1] + strcspn(starts[back - 1], "\n")))
					drop[back - 1] = 1;
			}
		}
		if (found)
		{
			for (line_index = 0; line_index < count; line_index++)
			{
				if (!drop[line_index])
				{
					char *copy = config_copy(starts[line_index], (size_t)(starts[line_index + 1] - starts[line_index]));

					if (copy)
						config_append(&out, copy);
					free(copy);
				}
			}
			if (out.buffer)
			{
				free(result);
				result = out.buffer;
				platform_log("settings: %s = %s was an older version's default; it follows this version's (%s) now",
					setting->name, config_old_defaults[old].default_value, setting->default_value);
			}
		}
		free(starts);
		free(drop);
	}
	return result;
}

/* ---------- words */

/* the settings that take one of a few words: one in any case is taken (as
written here), and another is said once in the log */
static const struct
{
	const char *name;
	/* NULL ended; "" where empty is one */
	const char *words[24];
	/* what the game does with another, for the log (NULL: what reads the
	setting says it) */
	const char *otherwise;
} config_words[] =
{
	{ "display.mode", { "", "fullscreen", "borderless", "windowed", NULL }, "display.fullscreen's" },
	{ "display.menus", { "pc", "xbox", NULL }, NULL },
#if !defined(HALO_ANDROID) && !defined(HALO_WEB)
	{ "display.nvidia_threading", { "auto", "on", NULL }, "the driver default" },
#endif
	{ "display.soft_shadow_filter", { "pcss", "fast", NULL }, NULL },
	{ "server.listing", { "internet_public", "internet_private", "lan", NULL }, NULL },
	{ "game.score_hud_color", { "default", "spartan", "custom", NULL }, NULL },
	{ "game.score_hud_custom_color", { "white", "black", "red", "blue", "gray", "yellow", "green", "pink",
		"purple", "cyan", "cobalt", "orange", "teal", "sage", "brown", "tan", "maroon", "salmon", NULL }, NULL },
	{ "bots.routes", { "direct", "lanes", "mixed", NULL }, "\"direct\"'s" },
	{ "bots.kind", { "birchwood", "provinggrounds", NULL }, "\"birchwood\"'s" },
	{ "network.coop_score_type", { "cooperative", "competitive", NULL }, NULL },
	{ "display.resolution_scaling", { "native", "75%", "50%", "25%", "original", NULL }, "\"native\"" },
	{ "display.low_latency", { "off", "on", "boost", NULL }, "\"off\"" }, /* AE hook */
	{ "display.target_framerate", { AE_TARGET_FRAMERATE_WORDS, NULL }, "\"off\"" }, /* AE hook */
	{ "display.split_target_framerate", { AE_TARGET_FRAMERATE_WORDS, NULL }, "\"60\"" }, /* AE hook */
	{ "display.split_graphics", { "auto", "same", "quality", "performance", NULL }, "\"auto\"" }, /* AE hook */
	{ "display.split_two_players", { "auto", "top_and_bottom", "side_by_side", NULL }, "\"auto\"" }, /* AE hook */
	{ "display.split_hud", { "compact", "one_player", NULL }, "\"compact\"" }, /* AE hook */
	{ "display.anti_aliasing", { "off", "fxaa", "smaa", "ssaa2x", "msaa2x", "msaa4x", "msaa8x", NULL }, NULL },
	{ "display.menus", { "xbox", "pc", "gearbox", NULL }, "\"pc\"" },
	{ "display.player_names", { "all", "allies", "allys", "enemies", "none", NULL }, "\"all\"" },
	{ "display.scoreboard_team_layout", { "teams", "score", NULL }, "\"teams\"" },
	{ "display.menu_glyph_style", { "xbox_default", "xbox_duke", "xbox_slim", "xbox_360", "xbox_one", NULL }, NULL },
	{ "display.hud_button_style", { "classic", "gems", "xbox_modern", "xbox_duke", "xbox_slim", "xbox_360", "xbox_one",
		"ps_classic", "ps_gems", "ps_dark_gems", "ps_modern", "switch_classic", "switch_gems", "switch_modern", "keyboard", NULL }, NULL },
	{ "display.hud_button_style_xbox", { "classic", "gems", "xbox_modern", "xbox_duke", "xbox_slim", "xbox_360", "xbox_one", NULL }, NULL },
	{ "display.hud_bumper_style", { "original", "modern", "slim", NULL }, NULL },
	{ "display.hud_bumper_style_duke", { "original", "slim", "modern", NULL }, NULL },
	{ "display.hud_start_back_style_duke", { "original", "slim", "xbox_360", NULL }, NULL },
	{ "display.hud_bumper_style_slim", { "original", "slim", "modern", NULL }, NULL },
	{ "display.hud_start_back_style_slim", { "original", "slim", "xbox_360", NULL }, NULL },
	{ "display.hud_bumper_style_360", { "original", "slim", "modern", NULL }, NULL },
	{ "display.hud_start_back_style_360", { "original", "slim", "xbox_360", NULL }, NULL },
	{ "display.map_selection_layout", { "original", "filmstrip", "xbox", NULL }, NULL },
	{ "display.map_thumbnail_style", { "default", "original", NULL }, NULL },
	{ "display.hud_button_style_ps", { "ps_classic", "ps_gems", "ps_dark_gems", "ps_modern", NULL }, NULL },
	{ "display.hud_button_style_switch", { "switch_classic", "switch_gems", "switch_modern", NULL }, NULL },
	{ "display.chat_style", { "colors", "white", NULL }, NULL },
	{ "display.shield_glow_intensity", { "default", "light_show", NULL }, NULL },
	{ "display.shield_color", { "default", "white", "black", "red", "blue", "gray", "yellow", "green", "pink",
		"purple", "cyan", "cobalt", "orange", "teal", "sage", "brown", "tan", "maroon", "salmon", NULL }, NULL },
	{ "display.pistol_color", { "default", "white", "black", "red", "blue", "gray", "yellow", "green", "pink", /* AE hook */
		"purple", "cyan", "cobalt", "orange", "teal", "sage", "brown", "tan", "maroon", "salmon", NULL }, NULL }, /* AE hook */
	{ "display.pistol_trim", { "default", "white", "black", "red", "blue", "gray", "yellow", "green", "pink", /* AE hook */
		"purple", "cyan", "cobalt", "orange", "teal", "sage", "brown", "tan", "maroon", "salmon", NULL }, NULL }, /* AE hook */
	{ "audio.resampler", { "xbox", "sinc", "linear", NULL }, "\"xbox\"" }, /* AE hook */
	{ "display.call_lines", { "all", "people", "off", NULL }, NULL }, /* AE hook */
	{ "display.shield_look", { "classic", "classic_with_sprinkles", NULL }, NULL },
	{ "audio.voice_chat", { "push_to_talk", "open_mic", "off", NULL }, NULL },
	{ "display.scoreboard_platforms", { "auto", "on", "off", NULL }, "\"auto\"" },
	{ "display.follow_camera", { "long_waits", "always", "off", NULL }, "\"long_waits\"" },
	{ "display.texture_decode", { "auto", "gpu", "cpu", NULL }, "\"auto\"" },
	{ "input.touch_controls", { "on", "auto", "off", NULL }, "\"on\"" },
	{ "game.console_log", { "important", "all", "none", NULL }, "\"none\"" },
	{ "game.language", { "", "ja", "de", "fr", "es", "it", NULL }, NULL },
	{ "game.move_old_map_folders", { "ask", "yes", "no", NULL }, "\"ask\"" },
	{ "network.protocol", { "auto", "opence", "delta", NULL }, NULL },
	{ "network.map_downloads", { "ask", "always", "never", NULL }, "\"ask\"" },
	{ "network.join_from_clipboard", { "ask", "always", "never", NULL }, "\"never\"" },
	{ "network.team_change", { "balanced", "allow", "off", NULL }, "\"balanced\"" },
#ifndef HALO_CONSOLE_NO_DISCORD
#endif
	{ "network.platform_limits", { "on", "off", NULL }, "\"on\"" },
	{ "network.coop_team_wipe", { "auto", "revert", "respawn", NULL }, NULL },
	{ "network.votekick_threshold", { "dynamic", "static", NULL }, NULL },
	{ "network.link_share", { "when_needed", "always", "never", NULL }, NULL },
	{ "server.vpn_policy", { "link", "block", "off", NULL }, NULL },
	{ "server.vpn_fail", { "open", "closed", NULL }, NULL },
	{ "server.coop_bsp_switch", { "majority", "anyone", NULL }, NULL },
	{ "network.coop_friendly_fire", { "off", "on", "shields_only", "explosives_only", NULL }, NULL },
	{ "network.shield_effects", { "stock", "glow", "light_show", "overshield", "glow_overshield",
		"light_show_overshield", "players", NULL }, NULL },
	{ "network.coop_enemies_mode", { "none", "per_player", "multiplier", NULL }, "\"none\"" },
	{ "network.text_chat", { "on", "links", "off", NULL }, NULL },
	{ "server.chat_filter", { "off", "censor", "block", NULL }, NULL },
	{ "server.chat_filter_slurs", { "off", "severe", "strong", "mild", NULL }, NULL },
	{ "server.chat_filter_swearing", { "off", "severe", "strong", "mild", NULL }, NULL },
	{ "server.chat_filter_insults", { "off", "severe", "strong", "mild", NULL }, NULL },
	{ "network.voice_mode", { "off", "team_proximity", "team_enemy_proximity", "team_global",
		"team_global_enemy_proximity", NULL }, NULL },
	{ "streamer.slurs", { "off", "severe", "strong", "mild", NULL }, NULL },
	{ "streamer.swearing", { "off", "severe", "strong", "mild", NULL }, NULL },
	{ "streamer.insults", { "off", "severe", "strong", "mild", NULL }, NULL },
	{ "crash_reports.upload", { "ask", "yes", "no", NULL }, "\"ask\"" },
	{ "network.community_services", { "ask", "yes", "no", NULL }, "\"ask\"" }, /* AE hook */
};

#define NUMBER_OF_CONFIG_WORDS (sizeof(config_words) / sizeof(config_words[0]))

/* an older version's value of a word setting, read as the word that took
its place (a setting that was true or false: the file's true and false are
taken as these words' "true" and "false": config_set_from_file) */
static const struct
{
	const char *name;
	const char *old_word;
	const char *word;
} config_old_words[] =
{
	{ "display.hud_button_style", "menu_gems", "gems" },
	{ "display.hud_button_style", "dark_gems", "gems" },
	{ "display.hud_button_style_xbox", "menu_gems", "gems" },
	{ "display.hud_button_style_xbox", "dark_gems", "gems" },
	{ "network.join_from_clipboard", "true", "always" },
	{ "network.join_from_clipboard", "false", "never" },
};

#define NUMBER_OF_CONFIG_OLD_WORDS (sizeof(config_old_words) / sizeof(config_old_words[0]))

/* whether the setting once was true or false, which the file may still say */
static int config_was_boolean(const char *name)
{
	size_t index;

	for (index = 0; index < NUMBER_OF_CONFIG_OLD_WORDS; index++)
	{
		if (!strcmp(config_old_words[index].name, name))
			return 1;
	}
	return 0;
}

/* the word settings' values as their readers compare them (lowercase:
"Borderless" is "borderless"), and the log told of one that is none of
its words */
static void config_check_words(void)
{
	size_t word_index;

	for (word_index = 0; word_index < NUMBER_OF_CONFIG_WORDS; word_index++)
	{
		long index = config_setting_index(config_words[word_index].name);
		const char *const *words = config_words[word_index].words;
		struct config_value *value;
		char list[400] = "";
		size_t word;

		if (index < 0 || !(config_settings[index].platforms & CONFIG_PLATFORM))
			continue;
		value = &config_values[index];
		for (word = 0; word < NUMBER_OF_CONFIG_OLD_WORDS; word++)
		{
			if (!strcmp(config_old_words[word].name, config_words[word_index].name) &&
				!SDL_strncasecmp(value->string, config_old_words[word].old_word, strlen(config_old_words[word].old_word) + 1))
			{
				free(value->string);
				value->string = strdup(config_old_words[word].word);
				break;
			}
		}
		for (word = 0; words[word] && SDL_strncasecmp(value->string, words[word], strlen(words[word]) + 1); word++)
		{
		}
		if (words[word])
		{
			if (strcmp(value->string, words[word]))
			{
				free(value->string);
				value->string = strdup(words[word]);
			}
			continue;
		}
		if (!config_words[word_index].otherwise)
			continue;
		/* ("a", "b" or "c", and "or empty" for "") */
		for (word = 0; words[word]; word++)
		{
			size_t length = strlen(list);

			if (!words[word][0])
				continue;
			snprintf(list + length, sizeof(list) - length, "%s\"%s\"",
				!length ? "" : !words[word + 1] && words[0][0] ? " or " : ", ", words[word]);
		}
		if (!words[0][0])
			snprintf(list + strlen(list), sizeof(list) - strlen(list), " or empty");
		platform_log("settings: %s = \"%s\" is not %s; using %s", config_words[word_index].name, value->string, list,
			config_words[word_index].otherwise);
		/* (the menus: another game that shares this file writes its own menus' name, which would open the Xbox's
		here; the file keeps what it says) */
		if (!strcmp(config_words[word_index].name, "display.menus"))
		{
			free(value->string);
			value->string = strdup("pc");
		}
	}
}

/* the most lines of a file that cannot be read that are skipped to read
the rest */
#define CONFIG_MAXIMUM_SKIPPED_LINES 16

/* the line a parse error is on ("(line 12) ..."), or 0 */
static int config_error_line(const char *message)
{
	const char *at = strstr(message, "(line ");
	int line = 0;

	if (!at || sscanf(at, "(line %d)", &line) != 1)
		return 0;
	return line;
}

/* the line of text that cannot be read, said in the log with what likely
makes it so, and emptied (its number kept for the lines after it): returns
whether it was there */
static int config_skip_line(char *text, int line_number, const char *message)
{
	char *line = text, *end, *value, *value_end;
	const char *reason = strchr(message, ')');
	char key[64] = "";
	char hint[160] = "";
	int number;

	for (number = 1; number < line_number && *line; number++)
		line += strcspn(line, "\n") + (line[strcspn(line, "\n")] ? 1 : 0);
	if (line_number < 1 || number != line_number || !*line)
		return 0;
	end = line + strcspn(line, "\n");
	reason = reason ? reason + 1 : message;
	while (*reason == ' ')
		reason++;
	/* "key = value": the value as written, to the end of the line or a
	comment */
	value = memchr(line, '=', (size_t)(end - line));
	if (value)
	{
		char *key_start = line, *key_end = value;

		while (key_start < key_end && (*key_start == ' ' || *key_start == '\t'))
			key_start++;
		while (key_end > key_start && (key_end[-1] == ' ' || key_end[-1] == '\t'))
			key_end--;
		snprintf(key, sizeof(key), "%.*s", (int)(key_end - key_start), key_start);
		value++;
		while (value < end && (*value == ' ' || *value == '\t'))
			value++;
		value_end = value + strcspn(value, "#\n");
		if (value_end > end)
			value_end = end;
		while (value_end > value && (value_end[-1] == ' ' || value_end[-1] == '\t' || value_end[-1] == '\r'))
			value_end--;
		if ((value_end - value == 4 && !SDL_strncasecmp(value, "true", 4)) ||
			(value_end - value == 5 && !SDL_strncasecmp(value, "false", 5)))
		{
			snprintf(hint, sizeof(hint), ": true and false are lowercase, %s = %.*s", key, (int)(value_end - value),
				value_end - value == 4 ? "true" : "false");
		}
		else if (value < value_end && isalpha((unsigned char)*value))
		{
			snprintf(hint, sizeof(hint), ": text needs quotes, %s = \"%.*s\"", key, (int)(value_end - value), value);
		}
	}
	platform_log("config.toml line %d cannot be read (%s), so it is skipped%s", line_number, reason, hint);
	memset(line, ' ', (size_t)(end - line));
	return 1;
}

#if !defined(HALO_ANDROID) && !defined(HALO_WEB)
/* a config.toml the game never reads, likely edited in its place: said in
the log, with the one it reads (path) */
static void config_report_unread(const char *path)
{
	char other[1100];
#ifdef __APPLE__
	/* beside the application, or in it (the game's is in Application
	Support) */
	const char *base = SDL_GetBasePath();
	const char *bundle = base ? strstr(base, ".app/Contents/") : NULL;

	if (bundle)
	{
		const char *folder_end = bundle;

		while (folder_end > base && folder_end[-1] != '/')
			folder_end--;
		snprintf(other, sizeof(other), "%sconfig.toml", base);
		if (SDL_GetPathInfo(other, NULL))
			platform_log("settings: %s is not read; the game's settings are %s", other, path);
		snprintf(other, sizeof(other), "%.*sconfig.toml", (int)(folder_end - base), base);
		if (SDL_GetPathInfo(other, NULL))
			platform_log("settings: %s is not read; the game's settings are %s", other, path);
	}
#elif !defined(_WIN32)
	/* in the folder the game was started from, when that is not the
	executable's (the game's is beside the executable) */
	char folder[1024];

	if (getcwd(folder, sizeof(folder)))
	{
		snprintf(other, sizeof(other), "%s/config.toml", folder);
		if (strcmp(other, path) && SDL_GetPathInfo(other, NULL))
		{
			SDL_PathInfo mine, theirs;

			/* (the same file by another name is the one read) */
			if (!SDL_GetPathInfo(path, &mine) || !SDL_GetPathInfo(other, &theirs) ||
				mine.size != theirs.size || mine.modify_time != theirs.modify_time)
			{
				platform_log("settings: %s is not read; the game's settings are %s", other, path);
			}
		}
	}
#endif
	/* the file saved with .txt after it, by an editor that adds it (and
	Windows Explorer hides it) */
	snprintf(other, sizeof(other), "%s.txt", path);
	if (SDL_GetPathInfo(other, NULL))
	{
#ifdef _WIN32
		platform_log("settings: %s is not read: Windows saved it as config.toml.txt; rename it to config.toml", other);
#else
		platform_log("settings: %s is not read; rename it to config.toml", other);
#endif
	}
}
#endif

/* the passwords a file may hold instead of their variable (a container's
secrets): <variable>_FILE names it, and its first line is the value */
static const char *const config_secret_files[] =
{
	"server.password", "server.web_password", "server.web_owner_password", "server.web_moderator_password",
	"server.web_viewer_password",
};
#define NUMBER_OF_CONFIG_SECRET_FILES (sizeof(config_secret_files) / sizeof(config_secret_files[0]))

/* the value of the setting's <variable>_FILE (read once, at the first
question: a file changed after the start is not read again), NULL if
there is none, it cannot be read or its first line is empty */
static const char *config_environment_file(const struct config_setting *setting)
{
	static char values[NUMBER_OF_CONFIG_SECRET_FILES][512];
	static signed char read[NUMBER_OF_CONFIG_SECRET_FILES];
	size_t index;

	for (index = 0; index < NUMBER_OF_CONFIG_SECRET_FILES && strcmp(config_secret_files[index], setting->name); index++)
	{
	}
	if (index == NUMBER_OF_CONFIG_SECRET_FILES || !setting->environment)
		return NULL;
	if (!read[index])
	{
		char variable[96];
		const char *path;
		char *text;
		size_t size = 0, length;

		read[index] = -1;
		snprintf(variable, sizeof(variable), "%s_FILE", setting->environment);
		path = getenv(variable);
		if (!path || !path[0])
			return NULL;
		text = config_read_file(path, &size);
		if (!text)
		{
			platform_log("settings: %s names %s, which cannot be read: %s is not set by it", variable, path,
				setting->name);
			return NULL;
		}
		/* (the first line, its CR and LF off) */
		length = strcspn(text, "\n");
		if (length && text[length - 1] == '\r')
			length--;
		if (length >= sizeof(values[index]))
		{
			platform_log("settings: the first line of %s (%s) is longer than %d characters: %s is not set by it",
				path, variable, (int)sizeof(values[index]) - 1, setting->name);
			length = 0;
		}
		memcpy(values[index], text, length);
		values[index][length] = 0;
		memset(text, 0, size);
		free(text);
		read[index] = length ? 1 : -1;
	}
	return read[index] > 0 ? values[index] : NULL;
}

/* a setting's environment variable, NULL if it is not set; a dedicated
server's settings' empty ones are not set either (a panel passes every
variable it has, empty ones too: an empty password must not stand for one).
A password's variable that is not set may be read from its file
(<variable>_FILE: config_environment_file) */
static const char *config_environment(const struct config_setting *setting)
{
	const char *environment = setting->environment ? getenv(setting->environment) : NULL;

	if (environment && !environment[0] &&
		(setting->platforms == _platform_server || !strcmp(setting->name, "network.public_address") ||
		!strcmp(setting->name, "network.join_address"))) /* AE hook */
	{
		environment = NULL;
	}
	if (!environment)
		environment = config_environment_file(setting);
	if (environment && !strcmp(setting->name, "display.bloom"))
	{
		if (!strcmp(environment, "strong") || !strcmp(environment, "stronger"))
			return environment;
		/* HALO_BLOOM also accepts the previous boolean spellings. */
		return config_text_is_false(environment) ? "off" : "default";
	}
	return environment;
}

#if !defined(HALO_ANDROID) && !defined(HALO_WEB)
/* a dedicated server (port/linux/src/server_mode.c) has no window, sound,
microphone or player, never asks anything, and is reached only as its
settings say, whatever the file and the environment say of these (for this
run: nothing of it is written) */
/* --probe: no window, sound, update, Discord or menus' test; the
network test's probe, and a deadline (internet play as set: on by default,
which an invite needs) */
static void config_apply_probe_mode(void)
{
	static const char *const forced[][2] =
	{
		{ "debug.null_renderer", "true" },
		{ "debug.hidden_window", "true" },
		{ "display.fullscreen", "false" },
		{ "audio.enabled", "false" },
		{ "audio.voice_chat", "off" },
		{ "network.join_from_clipboard", "false" },
		{ "update.auto", "false" },
		{ "crash_reports.upload", "no" },
		{ "discord.application_id", "" },
		{ "debug.network_test", "probe" },
		{ "server.enabled", "false" },
		{ "debug.test_input", "" },
		{ "debug.menu_open", "" },
		{ "debug.exit_after", "45" },
	};
	size_t index;

	for (index = 0; index < sizeof(forced) / sizeof(forced[0]); index++)
	{
		long found = config_setting_index(forced[index][0]);

		if (found >= 0)
			config_set_from_text(&config_values[found], config_settings[found].type, forced[index][1]);
	}
}

static void config_apply_server_mode(void)
{
	static const char *const forced[][2] =
	{
		{ "server.enabled", "true" },
		{ "debug.null_renderer", "true" },
		{ "debug.hidden_window", "true" },
		{ "display.fullscreen", "false" },
		{ "display.vsync", "false" },
		{ "display.interpolation", "false" },
		{ "display.high_res_hud", "false" },
		{ "display.high_res_text", "false" },
		{ "display.anti_aliasing", "off" },
		{ "audio.enabled", "false" },
		{ "audio.voice_chat", "off" },
		{ "network.join_from_clipboard", "false" },
		{ "update.auto", "false" },
		{ "crash_reports.upload", "no" },
		{ "discord.application_id", "" },
		{ "debug.network_test", "" },
		{ "debug.test_input", "" },
		{ "debug.menu_open", "" },
	};
	const char *tunnel_port = getenv("HALO_NET_TUNNEL_PORT");
	size_t index;

	for (index = 0; index < sizeof(forced) / sizeof(forced[0]); index++)
	{
		long found = config_setting_index(forced[index][0]);

		if (found >= 0)
			config_set_from_text(&config_values[found], config_settings[found].type, forced[index][1]);
	}
	/* (the tunnel's port fixed, Halo PC's 2302, unless one is given: a
	server's players and firewall need to know it; a router asked to
	forward it only as server.upnp says) */
	if ((!tunnel_port || !*tunnel_port) && !config_values[config_setting_index("network.tunnel_port")].integer)
		config_values[config_setting_index("network.tunnel_port")].integer = 2302;
	config_values[config_setting_index("network.allow_upnp")].boolean =
		config_values[config_setting_index("server.upnp")].boolean;
}
#endif

#ifndef HALO_SERVER
/* (0.7.8) settings whose new default is for a new install only: a file that already exists, with the setting
commented out at the old default (an earlier version's) or without it, would change what the player's mouse does,
so the setting is written in it as a value, the old one, which is what it had. The old default is
config_old_defaults' */
static const struct { const char *name, *new_default, *kept; } config_new_install_only[] =
{
	{ "input.mouse_style", "\"mcc\"", NULL },
	{ "input.wheel_zoom", "true", NULL },
	{ "controls.zoom", "\"Z, Mouse Right\"", NULL },
	{ "controls.throw_grenade", "\"G\"", NULL },
	/* (0.8.1, owner 11-11) OpenCE's graphics for a new install; a file of 0.7.8 to 0.8.0 keeps theirs (kept: the value
	written, where the old default of config_old_defaults is the one before 0.7.8) */
#if !defined(HALO_ANDROID) && !defined(HALO_WEB)
	{ "display.anti_aliasing", "\"off\"", "\"smaa\"" },
	{ "display.anisotropic", "\"off\"", "\"16x\"" },
	{ "display.model_detail", "\"stock\"", "\"native\"" },
	{ "display.per_pixel_lighting", "false", "true" },
#endif
	{ "display.shield_glow", "false", "true" },
	{ "display.overshield_effect", "false", "true" },
	{ "display.viewmodel_shield", "false", "true" },
	{ "display.fov", "0.0", "85.0" },
	{ "display.viewmodel_fov", "0.0", "85.0" },
	{ "display.first_person_legs", "false", "true" },
};

/* for text (the file, parsed as table; added_missing: the names of a start that added the settings the file
lacked, commented out at the new default): the text with each such setting a value, or NULL if the file needs none
(a value of its own, or commented out at the new default: a file this version made) */
static char *config_pin_old_defaults(const char *text, toml_datum_t table, const char *const *added_missing)
{
	char *result = NULL;
	size_t each, old;

	for (each = 0; each < sizeof(config_new_install_only) / sizeof(config_new_install_only[0]); each++)
	{
		const char *name = config_new_install_only[each].name;
		long index = config_setting_index(name);
		const char *source = result ? result : text;
		const char *dot = strchr(name, '.');
		const char *old_default = NULL;
		struct config_text out = { NULL, 0, 0 };
		char section[64], current[64] = "", line_text[128];
		const char *line;
		int pinned = 0;

		if (index < 0 || toml_seek(table, name).type != TOML_UNKNOWN || !(config_settings[index].platforms & CONFIG_PLATFORM))
			continue;
		old_default = config_new_install_only[each].kept;
		for (old = 0; !old_default && old < NUMBER_OF_CONFIG_OLD_DEFAULTS; old++)
		{
			if (!strcmp(config_old_defaults[old].name, name))
				old_default = config_old_defaults[old].default_value;
		}
		if (!old_default)
			continue;
		/* (a kept value is a 0.7.8 to 0.8.0 file's, which wrote every setting: only a line commented out at it is pinned; a
		file without the line is older, at the stock value the new default is) */
		if (config_new_install_only[each].kept)
		{
			if (config_commented_value_is(source, &config_settings[index], config_new_install_only[each].kept) != 1)
				continue;
		}
		else if (!(added_missing && added_missing[each]) &&
			config_commented_value_is(source, &config_settings[index], config_new_install_only[each].new_default) == 1)
			continue;
		snprintf(section, sizeof(section), "%.*s", (int)(dot - name), name);
		snprintf(line_text, sizeof(line_text), "%s = %s\n", dot + 1, old_default);
		for (line = source; *line;)
		{
			const char *end = line + strcspn(line, "\n");
			const char *next = *end ? end + 1 : end;

			config_line_section(line, end, current, sizeof(current));
			if (!pinned && !strcmp(current, section) && config_line_commented_key(line, end, dot + 1))
			{
				config_append(&out, line_text);
				pinned = 1;
			}
			else
			{
				char *copy = config_copy(line, (size_t)(next - line));

				if (copy)
					config_append(&out, copy);
				free(copy);
			}
			line = next;
		}
		if (!pinned)
		{
			free(out.buffer);
			continue;
		}
		free(result);
		result = out.buffer;
		{
			char value[64];

			config_unquote(old_default, value, sizeof(value));
			config_set_from_text(&config_values[index], config_settings[index].type, value);
		}
		platform_log("settings: %s = %s is kept (this version's default, %s, is for a new install)", name, old_default,
			config_new_install_only[each].new_default);
	}
	return result;
}
#endif

/* a string setting, replaced (the old one freed: callers of config_string
hold the pointer only after load) */
static void config_replace_string(const char *name, const char *text)
{
	long index = config_setting_index(name);
	char *copy;

	if (index < 0 || config_settings[index].type != _config_string || !text)
		return;
	copy = strdup(text);
	if (!copy)
		return;
	free(config_values[index].string);
	config_values[index].string = copy;
}

/* settings added after an older one that meant both: a file that has
game.ragdoll and not game.ragdoll_players or game.ragdoll_ai gives that
value to the one it lacks (a new file has both, at "none") */
static void config_apply_older_settings(toml_datum_t table)
{
	toml_datum_t legacy = toml_seek(table, "game.ragdoll");

	if (legacy.type == TOML_STRING)
	{
		if (toml_seek(table, "game.ragdoll_players").type == TOML_UNKNOWN)
			config_replace_string("game.ragdoll_players", legacy.u.s);
		if (toml_seek(table, "game.ragdoll_ai").type == TOML_UNKNOWN)
			config_replace_string("game.ragdoll_ai", legacy.u.s);
	}
}

/* tomlc17 counts columns in bytes, after any leading UTF-8 BOM */
static char *config_value_position(char *text, toml_datum_t value)
{
	char *line = text;
	int number;

	if (!strncmp(line, "\xEF\xBB\xBF", 3))
		line += 3;
	for (number = 1; number < value.lineno && line; number++)
	{
		line = strchr(line, '\n');
		if (line)
			line++;
	}
	if (!line || value.colno < 1 || (size_t)value.colno > strcspn(line, "\n"))
		return NULL;
	return line + value.colno - 1;
}

/* the scene and window have separate HDR switches. Keep later manual edits
and one-run environment overrides while the menu controls are unavailable. */
static char *config_reset_hdr(char *text, toml_datum_t table, int can_write)
{
	static const char *const names[] = { "display.hdr", "display.hdr_output" };
	char *positions[2], *updated, *start = text;
	const char *line;
	size_t index, count = 0;

	if (!strncmp(start, "\xEF\xBB\xBF", 3))
		start += 3;
	/* (players may have added their own comments above the marker) */
	for (line = start; *line; line += strcspn(line, "\n"))
	{
		line += strspn(line, " \t\r\n");
		if (*line != '#')
			break;
		if (!strncmp(line, CONFIG_SDR_DEFAULTS, sizeof(CONFIG_SDR_DEFAULTS) - 1))
			return NULL;
	}
	for (index = 0; index < sizeof(names) / sizeof(names[0]); index++)
	{
		struct config_value *value = &config_values[config_setting_index(names[index])];

		if (value->boolean)
		{
			char *position = config_value_position(text, toml_seek(table, names[index]));

			value->boolean = 0;
			if (position && !strncmp(position, "true", 4))
				positions[count++] = position;
			else
				can_write = 0;
		}
	}
	if (!can_write)
		return NULL;

	/* ("false" takes one more byte than "true". Change the later value
	first so both positions still refer to the parsed text.) */
	updated = malloc(strlen(text) + sizeof(CONFIG_SDR_DEFAULTS "\n") + count);
	if (!updated)
		return NULL;
	strcpy(updated, text);
	if (count == 2 && positions[0] > positions[1])
	{
		char *first = positions[1];

		positions[1] = positions[0];
		positions[0] = first;
	}
	while (count)
	{
		char *position = updated + (positions[--count] - text);

		memmove(position + 5, position + 4, strlen(position + 4) + 1);
		memcpy(position, "false", 5);
	}
	start = updated + (start - text);
	memmove(start + sizeof(CONFIG_SDR_DEFAULTS), start, strlen(start) + 1);
	memcpy(start, CONFIG_SDR_DEFAULTS "\n", sizeof(CONFIG_SDR_DEFAULTS));
	return updated;
}

static void config_load(void)
{
	char path[1024];
	size_t size = 0;
	char *text;
	char *sdr_before = NULL; /* (the text before the SDR switch, which the parsed settings point into) */
	size_t index;

	for (index = 0; index < NUMBER_OF_CONFIG_SETTINGS; index++)
	{
		const char *default_value = config_settings[index].default_value;

		if (config_settings[index].type == _config_string)
		{
			/* written as a TOML basic string without escapes */
			size_t length = strlen(default_value);

			config_values[index].string = length >= 2 ? config_copy(default_value + 1, length - 2) : strdup("");
		}
		else
		{
			config_set_from_text(&config_values[index], config_settings[index].type, default_value);
		}
	}

	config_path(path, sizeof(path));
#if !defined(HALO_ANDROID) && !defined(HALO_WEB)
	config_report_unread(path);
	/* (a dedicated server's file has its settings too: asked for by the
	command line or the environment, or by the file's server.enabled; a
	probe is never one, whatever they say) */
	config_probe_mode = config_argument("--probe", NULL, 0);
	{
		const char *environment = getenv("HALO_SERVER");

		config_server_mode = !config_probe_mode && (config_argument("--server", NULL, 0) ||
			(environment && config_environment_set(environment)));
	}
	/* (a run that only answers its command line, --version, writes no
	settings: the file read is left as it is) */
	config_answer_only = config_argument("--help", NULL, 0) || config_argument("--version", NULL, 0) ||
		config_argument("--keygen", NULL, 0) || config_argument("--sign", NULL, 0) || config_probe_mode;
#endif
	text = config_read_file(path, &size);
if (!text && ae_config_file_there(path)) { config_unreadable = 1; platform_log("config: %s is there but could not be read: the defaults this run, the file kept as it is", path); } /* AE hook */
	config_first_start = !text && !config_answer_only && !config_server_mode && !config_unreadable; /* AE hook */
	if (text)
	{
		char *joined = config_join_sections(text);
		/* (a file with a section twice is written back joined, below) */
		int sections_joined = joined != NULL;
		toml_result_t result;
		int skipped = 0;

		if (joined)
		{
			free(text);
			text = joined;
			size = strlen(text);
		}
		result = toml_parse(text, (int)size);
		/* (a line that cannot be read is skipped, in memory, so that the
		rest is) */
		while (!result.ok && skipped < CONFIG_MAXIMUM_SKIPPED_LINES &&
			config_skip_line(text, config_error_line(result.errmsg), result.errmsg))
		{
			toml_free(result);
			result = toml_parse(text, (int)strlen(text));
			skipped++;
		}
		if (result.ok)
		{
			char *updated = config_update_layout(text, result.toptab);
			char *completed;
			char *sdr;

			if (updated && !config_answer_only)
			{
				/* (read as it is now, the defaults it gave up taking effect) */
				toml_result_t updated_result = toml_parse(updated, (int)strlen(updated));

				if (updated_result.ok)
				{
					toml_free(result);
					free(text);
					result = updated_result;
					text = updated;
				}
				else
				{
					toml_free(updated_result);
					free(updated);
					updated = NULL;
				}
			}
			{
				/* (a value that was an older version's default, followed) */
				char *followed = config_follow_old_defaults(text, result.toptab);
				toml_result_t followed_result;

				if (followed)
				{
					followed_result = toml_parse(followed, (int)strlen(followed));
					if (followed_result.ok)
					{
						toml_free(result);
						free(text);
						result = followed_result;
						text = followed;
						updated = text;
					}
					else
					{
						toml_free(followed_result);
						free(followed);
					}
				}
			}
			config_find_new_defaults(text, result.toptab);
			for (index = 0; index < NUMBER_OF_CONFIG_SETTINGS; index++)
			{
				config_set_from_file(&config_values[index], &config_settings[index], result.toptab);
				config_given[index] = toml_seek(result.toptab, config_settings[index].name).type != TOML_UNKNOWN;
			}
			config_apply_older_settings(result.toptab);
#if !defined(HALO_ANDROID) && !defined(HALO_WEB)
			if (config_values[config_setting_index("server.enabled")].boolean && !config_probe_mode)
				config_server_mode = 1;
#endif
			/* (until the player is asked, the values stay what they were: the
			new defaults take effect only when they say so) */
			for (index = 0; index < NUMBER_OF_CONFIG_SETTINGS; index++)
			{
				if (config_pending[index])
				{
					char old[64];

					config_unquote(config_pending_old[index], old, sizeof(old));
					config_set_from_text(&config_values[index], config_settings[index].type, old);
				}
			}
			index = config_setting_index("controls.teammate_names");
			if (toml_seek(result.toptab, "controls.teammate_names").type == TOML_UNKNOWN &&
				config_values[index].string && config_f3_bound(index))
			{
				config_values[index].string[0] = 0;
			}
			config_report_unknown_keys(result.toptab);
			platform_log("settings: %s", path);
			/* (upstream's one-time switch to SDR while its HDR controls are withdrawn: a run that only answers its
			command line, or a file with lines skipped, writes nothing) */
			sdr_before = text;
			sdr = config_reset_hdr(text, result.toptab, !config_answer_only && !skipped);
			if (sdr)
			{
				text = sdr;
				updated = text;
			}
			else
				sdr_before = NULL;
			completed = skipped ? NULL : config_add_missing(text, result.toptab);
#ifndef HALO_SERVER
			if (!skipped)
			{
				/* (0.7.8: an existing file keeps what it had where the new default is for new installs only) */
				const char *added[sizeof(config_new_install_only) / sizeof(config_new_install_only[0])];
				char *pinned;
				size_t each;

				for (each = 0; each < sizeof(added) / sizeof(added[0]); each++)
					added[each] = completed && !config_text_has_key(text, config_new_install_only[each].name, 1) ? "" : NULL;
				pinned = config_pin_old_defaults(completed ? completed : text, result.toptab, added);
				if (pinned)
				{
					free(completed);
					completed = pinned;
				}
			}
#endif
			config_report_commented(completed ? completed : text, result.toptab);
			/* (a file with lines skipped is left as the player wrote it, to
			be fixed) */
			if (skipped)
			{
				platform_log("settings: %d line%s of config.toml skipped; every other setting in it is used", skipped,
					skipped == 1 ? "" : "s");
			}
			else if (!config_answer_only && (completed || updated || sections_joined) &&
				!config_write_file(path, completed ? completed : text))
			{
				platform_log("settings: cannot write %s", path);
			}
			else if (sections_joined && !config_answer_only)
				platform_log("settings: joined the sections %s had twice", path);
			free(completed);
		}
		else
		{
			platform_log("config.toml cannot be read (%s): every setting is at its default until that is fixed",
				result.errmsg);
		}
		toml_free(result);
		free(text);
		free(sdr_before);
	}
	else if (!config_answer_only)
	{
		char *defaults = config_default_text();

		if (defaults && config_write_file(path, defaults))
			platform_log("settings: wrote the defaults to %s", path);
		else
			platform_log("settings: cannot write %s; using the defaults", path);
		free(defaults);
	}

	for (index = 0; index < NUMBER_OF_CONFIG_SETTINGS; index++)
	{
		const struct config_setting *setting = &config_settings[index];
		const char *environment = config_environment(setting);

		/* (one set to "", "0", "false", "no" or "off" is as if it were not:
		HALO_LOG_ADDRESSES=0 never turns a setting on) */
		if (!environment || (setting->environment_style != _environment_value && !config_environment_set(environment)))
			continue;
		config_given[index] = 1;
		switch (setting->environment_style)
		{
		case _environment_value:
			config_set_from_text(&config_values[index], setting->type, environment);
			break;
		case _environment_set_is_true:
			config_values[index].boolean = 1;
			break;
		case _environment_set_is_false:
			config_values[index].boolean = 0;
			break;
		}
		config_values[index].chosen = 1;
	}
#if !defined(HALO_ANDROID) && !defined(HALO_WEB)
	if (config_server_mode)
		config_apply_server_mode();
	else if (config_probe_mode)
		config_apply_probe_mode();
#endif
	config_carry_over();
	config_check_words();
#ifndef HALO_ANDROID
	{
		long mode = config_setting_index("display.mode");
		long fullscreen = config_setting_index("display.fullscreen");

		/* (said once: which of the two the window follows) */
		const char *value = config_values[mode].string;

		if ((!strcmp(value, "fullscreen") || !strcmp(value, "borderless") || !strcmp(value, "windowed")) &&
			config_given[fullscreen])
		{
			platform_log("settings: display.mode = \"%s\" is used; display.fullscreen is ignored",
				config_values[mode].string);
		}
	}
#endif
}

/* the file read, the first time a setting is asked for */
static void config_ensure_loaded(void)
{
	pthread_mutex_lock(&config_lock);
	if (!config_loaded)
	{
		config_load();
		config_loaded = 1;
	}
	pthread_mutex_unlock(&config_lock);
}

static const struct config_value *config_value(const char *name, enum config_type type)
{
	static const struct config_value none = { 0, 0, 0.0, "" };
	long index;

	config_ensure_loaded();
	index = config_setting_index(name);
	if (index < 0 || config_settings[index].type != type)
	{
		platform_log("settings: no %s setting %s", type == _config_string ? "string" : "such", name);
		return &none;
	}
	if (config_overridden[index]) /* AE hook */
		return &config_overrides[index]; /* AE hook */
	if (ae_config_player_value(name, config_settings[index].environment, (int)type, &ae_player_value.boolean, &ae_player_value.integer, &ae_player_value.real, &ae_player_value.string)) /* AE hook */
		return &ae_player_value;
	return &config_values[index];
}

/* the settings a daily challenge sets for its run (community.c), over the file's and the environment's, which they leave as they are */
int config_override(const char *name, const char *value) { long index = config_setting_index(name); if (index < 0 || !value || strlen(value) > 160) return 0; config_value(name, config_settings[index].type); pthread_mutex_lock(&config_lock); config_set_from_text(&config_overrides[index], config_settings[index].type, value); config_overridden[index] = 1; config_change_count++; pthread_mutex_unlock(&config_lock); return 1; } /* AE hook */
void config_overrides_clear(void) { size_t index; int any = 0; pthread_mutex_lock(&config_lock); for (index = 0; index < NUMBER_OF_CONFIG_SETTINGS; index++) { if (config_overridden[index]) { config_overridden[index] = 0; any = 1; } } if (any) config_change_count++; pthread_mutex_unlock(&config_lock); } /* AE hook */

/* sets a setting for this run only, as its environment variable does (config.toml is not changed) */
int config_set(const char *name, const char *value) { long index = config_setting_index(name); if (index < 0 || !value) return 0; config_value(name, config_settings[index].type); pthread_mutex_lock(&config_lock); config_set_from_text(&config_values[index], config_settings[index].type, value); config_values[index].chosen = 1; config_change_count++; pthread_mutex_unlock(&config_lock); return 1; } /* AE hook */

/* (AE) a setting's integer read without config_lock, for the server's backups, which config_write_file makes with the lock held (config_integer would wait on it for ever); 0 if there is no such setting */
long ae_config_integer_held(const char *name) /* AE hook */
{
	long index = config_setting_index(name);

	return index >= 0 && config_settings[index].type == _config_integer ? config_values[index].integer : 0;
}

/* ---------- writing a setting */

/* the longest string config_write takes */
#define CONFIG_MAXIMUM_WRITTEN_STRING 16384 /* AE hook */

/* (AE) whether a setting is set for this run alone (config_override): such a setting is never written to config.toml; said once for each */
static int config_write_overridden(long index, const char *name) { static unsigned char told[NUMBER_OF_CONFIG_SETTINGS]; if (!config_overridden[index]) return 0; if (!told[index]) { told[index] = 1; platform_log("settings: %s is set for this run (a daily challenge), config.toml keeps the player's own value", name); } return 1; } /* AE hook */

/* sets a setting, for now and in config.toml, from its value as text
("true", "60", "1.5", "all"): its line there is changed (or added, or the
line at its default taken out of its comment, now that the player chose
it), the rest of the file kept as it is */
int config_write(const char *name, const char *value)
{
	const char *dot = strchr(name, '.');
	long index = config_setting_index(name);
	char section[64], key[64], wanted[80], current[64] = "", path[1024];
	struct config_text out = { 0 };
	size_t size = 0, line_size;
	char *text, *line_text;
	const char *line;
	int written = 0, in_section = 0, has_value, succeeded;

	/* (a string as long as a server's rotation, server_rotation.h's
	SERVER_ROTATION_MAXIMUM_TEXT; any other value is a word or a number) */
	if (index < 0 || !dot || (size_t)(dot - name) >= sizeof(section) ||
		strlen(value) > (config_settings[index].type == _config_string ? CONFIG_MAXIMUM_WRITTEN_STRING : 256))
	{
		return 0;
	}
	if (config_write_overridden(index, name)) return 0; /* AE hook */
	/* (the line: its key, and its value with each character escaped as
	\uXXXX at most) */
	line_size = strlen(dot + 1) + 6 * strlen(value) + 64;
	line_text = malloc(line_size);
	if (!line_text)
		return 0;
	/* (the file read first, as the other settings are) */
	config_value(name, config_settings[index].type);
	pthread_mutex_lock(&config_lock);
	config_set_from_text(&config_values[index], config_settings[index].type, value);
	/* (a run that only answers its command line, a probe's too, writes
	nothing: the value is this run's alone) */
	if (config_answer_only)
	{
		config_change_count++;
		pthread_mutex_unlock(&config_lock);
		free(line_text);
		return 1;
	}
	snprintf(section, sizeof(section), "%.*s", (int)(dot - name), name);
	snprintf(key, sizeof(key), "%s", dot + 1);
	switch (config_settings[index].type)
	{
	case _config_boolean:
		snprintf(line_text, line_size, "%s = %s\n", key, config_values[index].boolean ? "true" : "false");
		break;
	case _config_integer:
		snprintf(line_text, line_size, "%s = %ld\n", key, config_values[index].integer);
		break;
	case _config_real:
		/* (with its point: TOML reads 1 as an integer) */
		snprintf(line_text, line_size, "%s = %.15g", key, config_values[index].real);
		if (!strpbrk(line_text + strlen(key) + 3, ".en"))
			strcat(line_text, ".0");
		strcat(line_text, "\n");
		break;
	case _config_string:
	{
		char *end = line_text + snprintf(line_text, line_size, "%s = \"", key);
		const char *character;

		/* (a TOML basic string: quotes and backslashes escaped, and control
		characters, so that a value cannot end its line) */
		for (character = config_values[index].string; *character; character++)
		{
			if ((unsigned char)*character < 0x20 || *character == 0x7F)
			{
				end += sprintf(end, "\\u%04x", (unsigned)(unsigned char)*character);
				continue;
			}
			if (*character == '"' || *character == '\\')
				*end++ = '\\';
			*end++ = *character;
		}
		strcpy(end, "\"\n");
		break;
	}
	}
	snprintf(wanted, sizeof(wanted), "%s", section);
	config_path(path, sizeof(path));
	text = config_read_file(path, &size);
	/* (the commented-out line is the one replaced only when there is no
	value) */
	has_value = text && config_text_has_key(text, name, 0);
	for (line = text ? text : ""; *line;)
	{
		const char *end = line + strcspn(line, "\n");
		const char *next = *end ? end + 1 : end;

		if (config_line_section(line, end, current, sizeof(current)))
		{
			/* (leaving the section without the key: it goes at its end) */
			if (in_section && !written)
			{
				config_append(&out, line_text);
				written = 1;
			}
			in_section = !strcmp(current, wanted);
		}
		else if (in_section && !written &&
			(has_value ? config_line_key(line, end, key) : config_line_commented_key(line, end, key)))
		{
			config_append(&out, line_text);
			written = 1;
			line = next;
			continue;
		}
		{
			char *copy = config_copy(line, (size_t)(next - line));

			if (copy)
			{
				config_append(&out, copy);
				free(copy);
			}
		}
		line = next;
	}
	if (!written)
	{
		if (out.length && out.buffer[out.length - 1] != '\n')
			config_append(&out, "\n");
		if (!in_section)
		{
			char header[80];

			snprintf(header, sizeof(header), "\n[%s]\n", section);
			config_append(&out, header);
		}
		config_append(&out, line_text);
	}
	succeeded = out.buffer && config_write_file(path, out.buffer);
	config_change_count++;
	pthread_mutex_unlock(&config_lock);
	free(out.buffer);
	free(text);
	free(line_text);
	ae_config_player_written(name, value); /* AE hook */
	return succeeded;
}

/* the file's lines "# key = <an older default>" for a setting, at the
current default again, so that the file reads as this version writes it
(NULL if there is none) */
static char *config_refresh_commented(const char *text, const struct config_setting *setting)
{
	const char *dot = strchr(setting->name, '.');
	struct config_text out = { NULL, 0, 0 };
	char section[64], current[64] = "", buffer[256];
	const char *line;
	int changed = 0;

	snprintf(section, sizeof(section), "%.*s", (int)(dot - setting->name), setting->name);
	for (line = text; *line;)
	{
		const char *end = line + strcspn(line, "\n");
		const char *next = *end ? end + 1 : end;

		config_line_section(line, end, current, sizeof(current));
		if (!strcmp(current, section) && config_line_commented_key(line, end, dot + 1))
		{
			snprintf(buffer, sizeof(buffer), "# %s = %s\n", dot + 1, setting->default_value);
			config_append(&out, buffer);
			changed = 1;
		}
		else
		{
			char *copy = config_copy(line, (size_t)(next - line));

			if (copy)
				config_append(&out, copy);
			free(copy);
		}
		line = next;
	}
	if (!changed)
	{
		free(out.buffer);
		return NULL;
	}
	return out.buffer;
}

int config_new_defaults_pending(char *text, size_t size)
{
	size_t old;
	int count = 0;

	if (size)
		text[0] = 0;
	/* (the file read first) */
	config_value("game.defaults_answered", _config_integer);
	pthread_mutex_lock(&config_lock);
	for (old = 0; old < NUMBER_OF_CONFIG_OLD_DEFAULTS; old++)
	{
		long index = config_old_defaults[old].change ? config_setting_index(config_old_defaults[old].name) : -1;
		size_t used = strlen(text);

		if (index >= 0 && config_pending[index] && config_pending_old[index] == config_old_defaults[old].default_value &&
			config_old_defaults[old].change[0])
		{
			/* (a line said once: several settings can be one change) */
			int said = 0;
			const char *line = text;

			while (*line)
			{
				size_t length = strcspn(line, "\n");

				said |= length == strlen(config_old_defaults[old].change) &&
					!strncmp(line, config_old_defaults[old].change, length);
				line += length + (line[length] ? 1 : 0);
			}
			if (said)
				continue;
			snprintf(text + used, size - used, "%s%s", count ? "\n" : "", config_old_defaults[old].change);
			count++;
		}
	}
	pthread_mutex_unlock(&config_lock);
	return count;
}

void config_new_defaults_answer(int use_new)
{
	int pending[NUMBER_OF_CONFIG_SETTINGS];
	const char *old_value[NUMBER_OF_CONFIG_SETTINGS];
	size_t index;
	char path[1024];

	config_value("game.defaults_answered", _config_integer);
	pthread_mutex_lock(&config_lock);
	memcpy(pending, config_pending, sizeof(pending));
	memcpy(old_value, config_pending_old, sizeof(old_value));
	memset(config_pending, 0, sizeof(config_pending));
	pthread_mutex_unlock(&config_lock);
	if (use_new)
	{
		size_t size = 0;
		char *text;

		config_path(path, sizeof(path));
		text = config_read_file(path, &size);
		if (text)
		{
			toml_result_t result = toml_parse(text, (int)size);
			char *changed = NULL;

			/* (the values an older version added beside the commented ones,
			which pinned the old defaults, taken out; the commented lines
			at the old defaults written at the new ones) */
			if (result.ok)
				changed = config_drop_added_defaults(text, result.toptab);
			toml_free(result);
			for (index = 0; index < NUMBER_OF_CONFIG_SETTINGS; index++)
			{
				if (pending[index])
				{
					char *refreshed = config_refresh_commented(changed ? changed : text, &config_settings[index]);

					if (refreshed)
					{
						free(changed);
						changed = refreshed;
					}
				}
			}
			if (changed && !config_write_file(path, changed))
				platform_log("settings: cannot write %s", path);
			free(changed);
			free(text);
		}
		pthread_mutex_lock(&config_lock);
		for (index = 0; index < NUMBER_OF_CONFIG_SETTINGS; index++)
		{
			if (pending[index])
			{
				char value[64];

				config_unquote(config_settings[index].default_value, value, sizeof(value));
				config_set_from_text(&config_values[index], config_settings[index].type, value);
				platform_log("settings: %s follows this version's default (%s) now", config_settings[index].name,
					config_settings[index].default_value);
			}
		}
		config_change_count++;
		pthread_mutex_unlock(&config_lock);
	}
	else
	{
		for (index = 0; index < NUMBER_OF_CONFIG_SETTINGS; index++)
		{
			if (pending[index])
			{
				char value[64];

				config_unquote(old_value[index], value, sizeof(value));
				/* (a value an older version wrote is there already) */
				if (pending[index] == 1)
					config_write(config_settings[index].name, value);
				platform_log("settings: %s = %s is kept", config_settings[index].name, old_value[index]);
			}
		}
	}
	config_write("game.defaults_answered", "2");
}

int config_write_boolean(const char *name, int value)
{
	long index = config_setting_index(name);

	return index >= 0 && config_settings[index].type == _config_boolean && config_write(name, value ? "true" : "false");
}

/* a setting's value as text ("true", "60", "1.5", "all"): 0 if there is no
such setting */
int config_text(const char *name, char *text, size_t size)
{
	long index = config_setting_index(name);
	const struct config_value *value;

	if (index < 0)
		return 0;
	value = config_value(name, config_settings[index].type);
	switch (config_settings[index].type)
	{
	case _config_boolean:
		snprintf(text, size, "%s", value->boolean ? "true" : "false");
		break;
	case _config_integer:
		snprintf(text, size, "%ld", value->integer);
		break;
	case _config_real:
		snprintf(text, size, "%.15g", value->real);
		break;
	case _config_string:
		snprintf(text, size, "%s", value->string ? value->string : "");
		break;
	}
	return 1;
}

void config_folder(char *path, size_t size)
{
	char file[1024];
	char *separator;

	config_path(file, sizeof(file));
	separator = strrchr(file, '/');
#ifndef HALO_ANDROID
	if (!separator || (strrchr(file, '\\') && strrchr(file, '\\') > separator))
		separator = strrchr(file, '\\');
#endif
	if (separator)
		separator[1] = 0;
	else
		file[0] = 0;
	snprintf(path, size, "%s", file);
}

/* ---------- public code */

char *config_file_read(const char *path, size_t *size)
{
	return config_read_file(path, size);
}

/* the settings config.toml changes while the game runs, edited by hand
(Settings writes them through config_write): the volumes, which their
readers read again when config_changes moves (dsound_sdl.c,
sound_manager.c). The rest still take effect from the next start */
static const char *const config_live_settings[] =
{
	"audio.volume",
	"audio.music_volume",
	"audio.effects_volume",
	"audio.dialogue_volume", /* AE hook */
};

enum
{
	/* config.toml's time looked at no more often than this (seconds; the
	C library's clock, which the dedicated server, without SDL, has too) */
	CONFIG_FOLLOW_INTERVAL_SECONDS = 1
};

/* config.toml changed on disk since it was last looked at: its live
settings read again from it (one given by the environment kept), and
config_changes moved if any is different */
static void config_follow_file(void)
{
	static time_t looked_at;
	static posix_ulong modified, modified_nanoseconds, modified_size;
	static int looked;
	static char path[1024];
	time_t now = time(NULL);
	struct posix_file_information info;
	size_t size = 0;
	char *text;
	toml_result_t result;
	size_t live;
	int changed = 0;

	if (!config_loaded || (looked && now - looked_at < CONFIG_FOLLOW_INTERVAL_SECONDS))
		return;
	looked_at = now;
	if (!path[0])
		config_path(path, sizeof(path));
	if (posix_stat(path, &info) != 0)
		return;
	/* (the first look keeps the file as it was read; the size too, for a
	file system whose times are whole seconds) */
	if (!looked || (info.modification_seconds == modified &&
		info.modification_nanoseconds == modified_nanoseconds && info.size_low == modified_size))
	{
		looked = 1;
		modified = info.modification_seconds;
		modified_nanoseconds = info.modification_nanoseconds;
		modified_size = info.size_low;
		return;
	}
	modified = info.modification_seconds;
	modified_nanoseconds = info.modification_nanoseconds;
	modified_size = info.size_low;
	text = config_read_file(path, &size);
	if (!text)
		return;
	result = toml_parse(text, (int)size);
	if (result.ok)
	{
		pthread_mutex_lock(&config_lock);
		for (live = 0; live < sizeof(config_live_settings) / sizeof(config_live_settings[0]); live++)
		{
			long index = config_setting_index(config_live_settings[live]);
			const struct config_setting *setting;
			struct config_value value;

			if (index < 0)
				continue;
			setting = &config_settings[index];
			if (getenv(setting->environment))
				continue;
			memset(&value, 0, sizeof(value));
			config_set_from_text(&value, setting->type, setting->default_value);
			config_set_from_file(&value, setting, result.toptab);
			if (value.real != config_values[index].real)
			{
				config_values[index].real = value.real;
				platform_log("settings: config.toml changed: %s = %g", setting->name, value.real);
				changed = 1;
			}
		}
		if (changed)
			config_change_count++;
		pthread_mutex_unlock(&config_lock);
	}
	toml_free(result);
	free(text);
}

unsigned long config_changes(void)
{
	config_follow_file();
	return config_change_count + ae_config_player_value_changes(); /* AE hook */
}

int config_is_first_start(void) { return config_first_start; } /* AE hook */

int config_server_mode_enabled(void)
{
	config_value("server.enabled", _config_boolean);
	return config_server_mode;
}

int config_setting_info(int index, struct config_setting_info *info)
{
	static const char *const types[] = { "boolean", "integer", "real", "string" };
	const struct config_setting *setting;
	const char *environment;

	if (index < 0 || (size_t)index >= NUMBER_OF_CONFIG_SETTINGS)
		return 0;
	setting = &config_settings[index];
	memset(info, 0, sizeof(*info));
	info->name = setting->name;
	info->type = types[setting->type];
	info->environment = setting->environment;
	info->comment = setting->comment;
	config_default(setting->name, info->default_text, sizeof(info->default_text));
	environment = config_environment(setting);
	info->pinned = environment && (setting->environment_style == _environment_value || config_environment_set(environment));
	info->written = (setting->platforms & CONFIG_PLATFORM) != 0;
	return 1;
}

int config_reload(const char *prefix)
{
	char path[1024];
	size_t size = 0;
	size_t length = strlen(prefix);
	char *text;
	toml_result_t result;
	size_t index;

	config_ensure_loaded();
	config_path(path, sizeof(path));
	text = config_read_file(path, &size);
	if (!text)
		return 0;
	result = toml_parse(text, (int)size);
	if (!result.ok)
	{
		platform_log("settings: %s cannot be read again (%s); the settings stay as they were", path, result.errmsg);
		toml_free(result);
		free(text);
		return 0;
	}
	pthread_mutex_lock(&config_lock);
	for (index = 0; index < NUMBER_OF_CONFIG_SETTINGS; index++)
	{
		const struct config_setting *setting = &config_settings[index];
		const char *environment = config_environment(setting);
		struct config_value value;

		/* (the setting's own: those of the environment stay its) */
		if (strncmp(setting->name, prefix, length) ||
			(environment && (setting->environment_style == _environment_value || config_environment_set(environment))))
		{
			continue;
		}
		memset(&value, 0, sizeof(value));
		if (setting->type == _config_string)
		{
			size_t default_length = strlen(setting->default_value);

			value.string = default_length >= 2 ? config_copy(setting->default_value + 1, default_length - 2) : strdup("");
		}
		else
		{
			config_set_from_text(&value, setting->type, setting->default_value);
		}
		config_set_from_file(&value, setting, result.toptab);
		/* (the old string kept, as config_set_from_text keeps it) */
		config_values[index] = value;
	}
#if !defined(HALO_ANDROID) && !defined(HALO_WEB)
	/* (what the run forces, forced again: a server started by --server
	stays one whatever the file's server.enabled says, and its router asked
	as its server.upnp now says) */
	if (config_server_mode)
		config_apply_server_mode();
	else if (config_probe_mode)
		config_apply_probe_mode();
#endif
	config_change_count++;
	pthread_mutex_unlock(&config_lock);
	toml_free(result);
	free(text);
	config_check_words();
	return 1;
}

int config_default(const char *name, char *text, size_t size)
{
	long index = config_setting_index(name);
	const char *value;
	size_t length;

	if (index < 0)
		return 0;
	value = config_settings[index].default_value;
	length = strlen(value);
	/* (a string's without its quotes: the defaults have no escapes) */
	if (config_settings[index].type == _config_string && length >= 2 && value[0] == '"')
	{
		value++;
		length -= 2;
	}
	snprintf(text, size, "%.*s", (int)length, value);
	return 1;
}

int config_boolean(const char *name)
{
	return config_value(name, _config_boolean)->boolean;
}

int halo_fixed_step(void)
{
	static int fixed_step = -1;

	if (fixed_step < 0)
		fixed_step = config_boolean("debug.fixed_step") != 0;
	return fixed_step;
}

long config_integer(const char *name)
{
	return config_value(name, _config_integer)->integer;
}

unsigned long network_client_timeout_milliseconds(void)
{
	long seconds = config_integer("network.client_timeout_seconds");

	if (seconds < 5)
		seconds = 5;
	if (seconds > 300)
		seconds = 300;
	return (unsigned long)seconds * 1000UL;
}

double config_real(const char *name)
{
	return config_value(name, _config_real)->real;
}

const char *config_string(const char *name)
{
	const char *string = config_value(name, _config_string)->string;

	return string ? string : "";
}

/* ---------- folders (platform.h) */

int platform_folder_exists(const char *path)
{
	struct posix_file_information information;
	void *opened;

	/* (a folder, and one that opens, as opendir() alone told before) */
	if (posix_stat(path, &information) != 0 || !(information.flags & _posix_file_is_directory))
		return 0;
	opened = posix_directory_open(path);
	if (!opened)
		return 0;
	posix_directory_close(opened);
	return 1;
}

int platform_folder_list(const char *path, void (*visit)(const char *name, void *context), void *context)
{
	void *opened = posix_directory_open(path);
	char name[260];

	if (!opened)
		return 0;
	while (posix_directory_next(opened, name, sizeof(name)))
		visit(name, context);
	posix_directory_close(opened);
	return 1;
}

/* ---------- starting again (Settings > Mods: game.mod) */

#if defined(__linux__) && !defined(HALO_ANDROID) && !defined(__ANDROID__)
#include <fcntl.h>
#include <sys/syscall.h>
#include <unistd.h>
#endif

/* starts the game again in this process, with the arguments it was started
with (/proc/self/cmdline), its files and sockets closed as it does so that the
new game binds the same ports: 0 where it cannot (and returns), as on Windows */
int platform_restart(void)
{
#if defined(__linux__) && !defined(HALO_ANDROID) && !defined(__ANDROID__)
	static char line[8192];
	char *arguments[64];
	int argument_count = 0;
	ssize_t length = 0, got;
	int file = open("/proc/self/cmdline", O_RDONLY | O_CLOEXEC);
	ssize_t index;

	if (file < 0)
		return 0;
	while (length < (ssize_t)sizeof(line) - 1 && (got = read(file, line + length, sizeof(line) - 1 - length)) > 0)
		length += got;
	close(file);
	line[length] = 0;
	for (index = 0; index < length && argument_count < 63; index += (ssize_t)strlen(line + index) + 1)
		arguments[argument_count++] = line + index;
	arguments[argument_count] = NULL;
	if (!argument_count)
		return 0;
	/* (a recording saved, the screenshots written: atexit is not run) */
	capture_shutdown();
	fflush(NULL);
	/* (closed only if the new game starts: one that cannot leaves this one
	as it was) */
#ifdef SYS_close_range
	if (syscall(SYS_close_range, 3u, ~0u, 4u /* CLOSE_RANGE_CLOEXEC */) != 0)
#endif
	{
		for (index = 3; index < 1024; index++)
			fcntl((int)index, F_SETFD, FD_CLOEXEC);
	}
	setenv("HALO_RESTARTED", "1", 1); /* AE hook */
	execv("/proc/self/exe", arguments);
	/* (it did not start: this game goes on, capture with it) */
	capture_resume();
	return 0;
#else
	return ae_restart_other(); /* AE hook */
#endif
}

#ifdef HALO_CONFIG_SECTIONS_TEST
/* tools/test_linux_port.py (test_config_sections_join) compiles this file with
HALO_CONFIG_SECTIONS_TEST defined and runs it. Not part of the game. */

void platform_log(const char *format, ...)
{
	(void)format;
}

#ifdef HALO_SWITCH
void host_storage_commit(void)
{
}
#endif

/* (the check links no SDL: config_skip_line's hint compares words with it) */
int SDL_strncasecmp(const char *first, const char *second, size_t length)
{
	size_t index;

	for (index = 0; index < length; index++)
	{
		int a = tolower((unsigned char)first[index]), b = tolower((unsigned char)second[index]);

		if (a != b || !a)
			return a - b;
	}
	return 0;
}

/* what the loader does with a file's text (config_load): a section twice joined, then the lines that cannot be read
skipped, in memory. Returns the text the loader would parse, with what it parsed in *parsed, or NULL when no section is
there twice or the text still does not parse */
static char *config_repair_repeated_sections(const char *text, toml_result_t *parsed)
{
	char *joined = config_join_sections(text);
	int skipped = 0;

	if (!joined)
		return NULL;
	*parsed = toml_parse(joined, (int)strlen(joined));
	while (!parsed->ok && skipped < CONFIG_MAXIMUM_SKIPPED_LINES &&
		config_skip_line(joined, config_error_line(parsed->errmsg), parsed->errmsg))
	{
		toml_free(*parsed);
		*parsed = toml_parse(joined, (int)strlen(joined));
		skipped++;
	}
	if (!parsed->ok)
	{
		toml_free(*parsed);
		free(joined);
		return NULL;
	}
	return joined;
}

static int config_header_count(const char *text, const char *header)
{
	int count = 0;
	const char *line;

	for (line = text; *line; )
	{
		const char *end = line + strcspn(line, "\n");
		const char *next = *end ? end + 1 : end;
		char name[64];

		if (config_line_section(line, end, name, sizeof(name)) && !strcmp(name, header))
			count++;
		line = next;
	}
	return count;
}

static int config_fail(const char *message)
{
	fprintf(stderr, "%s\n", message);
	return 1;
}

int main(void)
{
	char *defaults;
	char *repaired;
	toml_result_t parsed;
	toml_datum_t aim;
	static const char duplicated[] =
		"[display]\n"
		"fov = 0.0\n"
		"\n"
		"[input]\n"
		"touch_controls = \"auto\"\n"
		"\n"
		"[game]\n"
		"custom_edition = true\n"
		"\n"
		"[display]\n"
		"viewmodel_shield = false\n"
		"\n"
		"[input]\n"
		"gyro_aim = true\n"
		"\n"
		"[debug]\n"
		"profiler = false\n"
		"\n"
		"[debug]\n"
		"profile_hz = 500\n";
	static const char earlier_wins[] =
		"[input]\n"
		"gyro_aim = true\n"
		"\n"
		"[input]\n"
		"gyro_aim = false\n";
	static const char broken[] =
		"[input]\n"
		"gyro_aim = \"unterminated\n";
	static const char still_broken[] =
		"[input]\n"
		"gyro_aim = \"unterminated\n"
		"[display]\n"
		"fov = 0.0\n"
		"[input]\n"
		"touch_controls = \"auto\"\n";

	defaults = config_default_text();
	if (!defaults)
		return config_fail("no default text");
	if (config_header_count(defaults, "display") != 1 ||
		config_header_count(defaults, "input") != 1 ||
		config_header_count(defaults, "debug") != 1)
		return config_fail("default file repeats a section");
	parsed = toml_parse(defaults, (int)strlen(defaults));
	if (!parsed.ok)
		return config_fail(parsed.errmsg);
	/* (a setting at its default is written commented out, here: its line says the default) */
	if (!strstr(defaults, "# gyro_aim = \"false\"\n"))
		return config_fail("default gyro_aim is not \"false\"");
	toml_free(parsed);
	free(defaults);

	repaired = config_repair_repeated_sections(duplicated, &parsed);
	if (!repaired)
		return config_fail("duplicated sections were not joined");
	if (config_header_count(repaired, "display") != 1 ||
		config_header_count(repaired, "input") != 1 ||
		config_header_count(repaired, "debug") != 1)
		return config_fail("joined file repeats a section");
	aim = toml_seek(parsed.toptab, "input.gyro_aim");
	if (aim.type != TOML_BOOLEAN || !aim.u.boolean)
		return config_fail("saved gyro_aim was not kept");
	if (toml_seek(parsed.toptab, "display.viewmodel_shield").type == TOML_UNKNOWN)
		return config_fail("a display key stayed in the wrong section");
	toml_free(parsed);
	free(repaired);

	repaired = config_repair_repeated_sections(earlier_wins, &parsed);
	if (!repaired)
		return config_fail("a repeated key was not joined");
	aim = toml_seek(parsed.toptab, "input.gyro_aim");
	if (aim.type != TOML_BOOLEAN || !aim.u.boolean)
		return config_fail("the earlier gyro_aim was not kept");
	toml_free(parsed);
	free(repaired);

	if (config_repair_repeated_sections(broken, &parsed))
		return config_fail("a file with no repeated section was rewritten");
	if (config_repair_repeated_sections(still_broken, &parsed))
		return config_fail("a file that still does not parse was rewritten");

	/* a value cut short: that line skipped, the rest read */
	{
		static const char cut_short[] =
			"[display]\n"
			"fov = 90.0\n"
			"[input]\n"
			"gyro_sensitivity_horizontal =\n"
			"gyro_aim = \"zoom\"\n";
		char text[sizeof(cut_short)];
		int line;

		memcpy(text, cut_short, sizeof(cut_short));
		parsed = toml_parse(text, (int)strlen(text));
		if (parsed.ok)
			return config_fail("a value cut short parsed");
		line = config_error_line(parsed.errmsg);
		if (line != 4 || !config_skip_line(text, line, parsed.errmsg))
			return config_fail("the line cut short was not the one skipped");
		toml_free(parsed);
		parsed = toml_parse(text, (int)strlen(text));
		if (!parsed.ok)
			return config_fail("a file with a value cut short was not read");
		aim = toml_seek(parsed.toptab, "input.gyro_aim");
		if (aim.type != TOML_STRING || strcmp(aim.u.s, "zoom"))
			return config_fail("a setting after the line cut short was lost");
		aim = toml_seek(parsed.toptab, "display.fov");
		if (aim.type != TOML_FP64 || aim.u.fp64 != 90.0)
			return config_fail("a setting before the line cut short was lost");
		toml_free(parsed);
	}
	printf("PASS\n");
	return 0;
}
#endif
