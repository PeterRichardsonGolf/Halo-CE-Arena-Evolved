# Linux

`ninja linux` compiles the game with clang for 32-bit x86 Linux. The result
is a native executable, `build/linux/halo`. The game shows its graphics with
OpenGL 4.5. It plays sound through SDL3. It accepts keyboard, mouse and
gamepad input.

The game is 32-bit code because its data (tags, cache files, saved games)
contains 32-bit pointers, as on the Xbox.

`ninja linux_arm64` builds the game for 64-bit ARM Linux. Refer to
"64-bit ARM". `ninja linux_x86_64` builds it as a 64-bit x86 executable,
which needs no 32-bit libraries. Refer to "64-bit x86".

## Requirements

You do not need the Xbox SDK. The declarations that the game uses are in
`port/include/xdk`.

To build:

- Python and ninja (`python3` and `ninja-build` on Debian and Ubuntu,
  `python` and `ninja` on Arch Linux).
- clang and lld. A release build is optimised with the profiles in `pgo/`
  only with clang 22, the version that wrote them; with an older clang it
  is built without them. Debian and Ubuntu get clang 22 from
  [apt.llvm.org](https://apt.llvm.org) (`clang-22`, `lld-22`, `llvm-22`);
  put `/usr/lib/llvm-22/bin` first on `PATH`, or give `configure.py` the
  compiler with `--linux-cc clang-22`. Arch Linux has it as `clang` and
  `lld`. The option `--linux-cc` of `configure.py` selects a different
  compiler.
- The 32-bit glibc development files: `lib32-glibc` on Arch Linux,
  `gcc-multilib` and `libc6-dev-i386` on Debian and Ubuntu.
- The 32-bit SDL3: `lib32-sdl3` on Arch Linux, `libsdl3-dev:i386` on Debian
  and Ubuntu. The portable build does not need it: refer to "Portable
  build".

To start the game:

- glibc 2.29 or later (32-bit), for the builds from GitHub Actions, which
  are built against glibc 2.31. They start on SteamOS 3 (Steam Deck). They
  should also start on Debian 11, Ubuntu 20.04, Fedora 32 and later
  distributions, but this is not tested. A build that you make without
  `--portable` needs the glibc of the computer that built it, or a later
  one.
- The 32-bit OpenGL libraries (`lib32-mesa`).
- The 32-bit PipeWire or PulseAudio client libraries (`lib32-pipewire` or
  `lib32-libpulse`).
- The 32-bit X11 libraries (`lib32-libx11`, `lib32-libxext`, and
  `lib32-libxi`, with which SDL holds the mouse; without it the game hides
  the pointer and moves it back to the middle of the window instead). In a
  Wayland session, the game uses them through XWayland. SDL uses Wayland
  itself only if the 32-bit Wayland libraries are version 1.20 or later
  (`lib32-wayland`, `lib32-libxkbcommon`; Debian 11, Ubuntu 20.04 and
  Fedora 32 have older ones) and the compositor has the fifo-v1 protocol.
  On GNOME, the window then has borders only with the 32-bit libdecor
  (`lib32-libdecor`).

SteamOS has all of these. Its system is read-only, and the builds from
GitHub Actions need no package: they bring their own SDL3
(`libSDL3.so.0`, next to the executable).

### Portable build

The builds from GitHub Actions are portable builds (`--portable`). The
portable build starts on more systems than the build machine's:

- It is compiled and linked against the 32-bit glibc 2.31 of Debian 11, the
  glibc of the Steam Runtime 3 ("sniper"), not against the glibc of the
  build machine. An executable needs the glibc version that it was built
  against, or a later one.
- It brings SDL 3 (`libSDL3.so.0`), built from source against the same
  glibc. The executable looks for it in its own folder first (a `DT_RPATH`
  of `$ORIGIN`, which comes before `LD_LIBRARY_PATH`), so that it uses this
  SDL even when Steam sets `LD_LIBRARY_PATH`. Few distributions have a
  32-bit SDL 3. This SDL loads X11, Wayland, libdecor, PipeWire, PulseAudio
  and ALSA when it starts, so it starts with whichever of them the system
  has. It is linked only to glibc. Its license is `SDL3-LICENSE.txt`.

At the first build, `tools/linux_sysroot.py` downloads the Debian packages
(about 25 MB) and the source of SDL. Each package comes from
`archive.debian.org` or `deb.debian.org`, or else from
`snapshot.debian.org`; the source of SDL comes from GitHub or from
`libsdl.org`. It checks each download against its SHA-256 sum. The system root is in
`build/linux/third_party/sysroot`. `tools/linux_sysroot.cmake` builds SDL
against it.

To make the portable build you need, in addition to the tools above,
CMake, `pkg-config` (`pkgconf`) and `wayland-scanner` (`wayland` on Arch
Linux, `libwayland-bin` on Debian and Ubuntu). You do not need the 32-bit
SDL3. You need the 32-bit glibc only for the tests. Keep the checkout in a
folder whose path has no spaces: SDL's build takes the system root's
include folders from `pkg-config`, which splits a path at its spaces, so the
portable build stops with a message there.

To see the glibc version that a build needs, enter
`readelf -V build/linux/halo | grep -o 'GLIBC_[0-9.]*' | sort -uV | tail -1`.

## Build the game

1. Install the tools. On Debian and Ubuntu, after adding apt.llvm.org's
   `llvm-toolchain-<release>-22` repository (its instructions are at
   [apt.llvm.org](https://apt.llvm.org); its script does it with
   `sudo ./llvm.sh 22`), enter:

   ```sh
   sudo apt install clang-22 lld-22 llvm-22 gcc-multilib libc6-dev-i386 \
     python3 ninja-build cmake pkg-config libwayland-bin
   export PATH=/usr/lib/llvm-22/bin:$PATH
   ```

   On Arch Linux, enable the multilib repository and enter
   `sudo pacman -S clang lld lib32-glibc python ninja cmake pkgconf wayland`.
   GitHub Actions builds on Ubuntu 24.04 this way
   (`.github/workflows/build.yml`).
2. Go to the root folder of the repository.
3. Enter `python3 configure.py` (with `--portable` for a build that
   starts on other computers, as the releases are: "Portable build").
4. Enter `ninja linux`.

### 64-bit

`ninja linux64` builds the same game as native x86-64 code,
`build/linux64/halo`, the way the macOS build does (the 64-bit build in
[port/macos/README.md](../macos/README.md): `HALO_64BIT` and the `long`
rewrite, `tools/lp64_build.py`). It needs the 64-bit glibc and SDL3
development files (`libsdl3-dev` on Debian 13 and Ubuntu 25.04 or later,
`sdl3` on Arch Linux) instead of the 32-bit ones, and the 64-bit OpenGL and
sound libraries to start. An SDL3 built by hand is found through
`LIBRARY_PATH` when linking and `LD_LIBRARY_PATH` when starting. With
`--portable`, as the releases are built, it needs neither: it is built
against Debian 11's 64-bit glibc 2.31 and brings its own SDL3, as the 32-bit
portable build does (refer to "Portable build"). It is not
optimised with a profile (the committed profiles are the 32-bit build's).
Its releases are their own downloads: `-linux64.zip`, built on Ubuntu 22.04 with
its own SDL3 beside `halo` (any distribution with glibc 2.35 or later), and
`-linux64-arch.zip`, built on Arch Linux with the system's SDL3
(`docs/dependencies.md`).
It plays Halo PC's maps (`maps_ce/`, `maps_md/`, `maps_pc/`) and plays with
the 32-bit builds and the other ports over the
network, and it is a dedicated server too (`server/README.md`).

## Start the game

Enter `build/linux/halo`. If your archive manager lost the execute bits, run
`chmod +x halo halo-server` in the extracted release folder.

To play on a Steam Deck, unpack `halo-linux-release.zip` into a folder (in
Desktop Mode), and add `halo` to Steam as a non-Steam game ("Add a Game" in
the Games menu of Steam). The game then starts in Game Mode as well. Refer
to "Steam Deck".

The game data is the folder that contains `maps/`, from an Xbox disc image
of any version of the game. The game looks for this folder in this
sequence:

1. `paths.data` in `config.toml`.
2. The current folder.
3. The folder of the executable.
4. `assets/` in the current folder, and `assets/` in the repository that
   contains the executable.

If the game finds no data, it asks for an Xbox disc image (`.xiso` or
`.iso`). This occurs at the first start. First the game looks for a disc
image in the folder of the executable (a name that ends in `.iso` or
`.xiso`, in capitals or not). If it finds one, it names that image in its
question:

- Select "No" to stop the game.
- Select "Yes" to copy `maps/` from the disc image. If the game found an
  image next to the executable, it uses that image and shows no file picker.
  Otherwise it opens a file picker: select the disc image, or cancel to see
  the question again. The game copies `maps/` next to the executable and
  shows the progress. If the copy from the image found next to the
  executable fails, the next "Yes" opens the file picker.

On Linux, the file picker needs the desktop portal or `zenity`. If neither
is present, the game says to put the disc image next to the executable (or
to install `zenity`) and stops. Put the image there and start the game
again.

The game writes the copy to `maps.partial`. When the copy is complete, the
game changes the name to `maps`. If the copy stops before it is complete,
the game asks for the disc image again at the next start. The movies follow
the maps, each written as `<name>.partial` first. A movie that is already in
`bink/` is never replaced, and a movie that can't be copied does not stop the
extraction.

### Steam Deck

Do the set-up in Desktop Mode: unpack the release, put `maps/` next to
`halo` (or start the game one time to copy it from a disc image), and add
`halo` to Steam. Then start the game from the library in Game Mode.

- Screen: the game fills the screen without borders (`display.mode` empty,
  thus borderless). The 3D view and the HUD have the shape of the screen
  (16:10) and are drawn at its resolution; the menus are at the center.
- Controls: Steam Input gives the game a virtual controller, which the game
  operates as the controller of the Xbox. With the template that Steam selects
  ("Gamepad With Joystick Trackpad"), the buttons, sticks and triggers have
  the functions of the same controls on an Xbox controller, the right
  trackpad operates as the right stick, and the back buttons (L4, L5, R4,
  R5) do nothing until you assign them in the controller settings of the
  game in Steam. With a template that makes a trackpad a mouse, the mouse
  aims in the game and moves the pointer in the menus.
- Text: names of profiles and gametypes use the keyboard of the game, which
  the controller operates. The text fields of the menus (the name and the
  password in Server Setup, and the password of a game in the server
  browser) open the keyboard of Steam. Type the text, then select Enter on
  that keyboard.
- Frame rate: the game shows one frame for each refresh of the display. It
  follows the refresh rate and the frame limit of Quick Access >
  Performance (40 to 60 Hz on the LCD model, up to 90 Hz on the OLED model).
  The world is calculated at 30 Hz at all rates. Keep `display.vsync =
  true`. Refer to "Frame rate".
- Sleep: the clocks of the game do not count the time that the Deck sleeps,
  so the game continues from where it stopped. A network game does not
  wait: the host drops a machine that it has not heard from for 15 seconds,
  and while a Deck that hosts sleeps, the other players have no host.

### NVIDIA on Wayland

The game is a 32-bit program. NVIDIA's driver draws OpenGL into a Wayland
window through its `egl-wayland` library, which most distributions only
ship 64-bit (Arch and its derivatives have no 32-bit package of it). A
32-bit OpenGL window on Wayland then falls back to Mesa's `llvmpipe`, which
draws on the processor: the log shows `OpenGL ... on llvmpipe`, and the
game is slow or never finishes loading.

So on a Wayland desktop with NVIDIA's driver loaded, the game opens its
window through XWayland (X11), where the 32-bit driver draws, unless a
32-bit `egl-wayland` is installed. The log says so ("video: NVIDIA's
driver ..."). `SDL_VIDEO_DRIVER=wayland` or `SDL_VIDEO_DRIVER=x11` chooses
the video driver yourself.

## Files and folders

| Xbox drive | Folder |
| --- | --- |
| `d:\` | The data root: the folder that contains `maps/`. |
| `z:\` | `z/` in the save root. This folder contains the cache (approximately 800 MB of map data) and the saved games. |
| `u:\` | `u/` in the save root. This folder contains the user data. |

The save root is `paths.saves` in `config.toml`. If that setting is empty,
the save root is `$XDG_DATA_HOME/halo-linux` (usually
`~/.local/share/halo-linux`). (Arena Evolved keeps this folder: ChupathingyCE
0.8's own `chupathingyce` folder, and its one-time copy of the saves into it,
are not used.)

The game makes the folders when it needs them. Names of files and folders
are not case-sensitive, as on the Xbox.

On Windows and Linux the save root also has `shader_cache/`: one file for
each graphics driver (named by a hash of its vendor, renderer and version),
with the GPU programs the game has linked on it (`display.shader_cache`).
The first time a material or an effect comes into view the driver links its
program, which can stop the game for a frame of 30 to 90 ms (more on
integrated graphics); after that the program is loaded from this file in
under 2 ms, in that game and the next. The files grow to 64 MB at most (a
large map's programs take some 2 MB). Delete the folder to clear them.

Beside the maps and the saves, the game keeps folders of its own
(`port/linux/src/port_folders.h`), the same on every platform:

| Folder | Contents |
| --- | --- |
| the data root itself | The logs: `debug.txt`, `halo.log` (Windows) and `crashes/` (Arena Evolved: ChupathingyCE 0.8 puts them in `logs/` in the data root; Arena Evolved's tests and tools read them in the data root). `paths.logs` (`HALO_LOG_ROOT`) puts them elsewhere. |
| `data/` in the data root | What a player adds that is not a map: `data/fonts/` holds the player's own fonts (`display.high_res_font`). |
| `cache/` in the save root | What the game can make again; safe to delete. `paths.cache` (`HALO_CACHE_ROOT`) puts it elsewhere. |
| `private/` in the save root | What is the player's alone. Among it, `playlists.txt` (0.9.4): CREATE GAME's playlists, one `# playlist: NAME` section each (its games as a server's rotation lines, `# weight N`, and `# order: in-turn`, `shuffle` or `random`, `# map vote:`, `# no repeats:`, `# next:`), with `# in use: NAME` (or `OFF`) at the top: up to 16 playlists of 64 games, written whole after each change. The playlist in use is also written as `playlist.txt` (one section, a server's rotation) so older builds and a copied rotation keep working; a `playlist.txt` from before 0.9.4 is read as the first playlist, `MY PLAYLIST`, when there is no `playlists.txt`. A `playlists.txt` past 128 KB is kept as it is and never written over. |

An update never touches these folders.

A release also carries `packs/` (the weapon packs and their credits), `voices/` (the callout voices) and `sounds/` (the
horn), which the game reads from the data root. The Windows and Linux downloads hold them beside the game, which is
the data root there. The macOS download cannot: its data root is `~/Library/Application Support/Arena Evolved`, and
the application may not be changed after it is signed. Its three folders sit beside `ArenaEvolved.app`, and at each
start the game copies into the data root any file it lacks, or has an older one of
(`port/linux/src/ae_extras.c`; the log says `extras: ... found in ...: N files copied`). A newer file in the data root
is the player's and stays. `HALO_EXTRAS_ROOT` names one more folder to copy from on any platform (the tests use it).


These files are in the data root:

| File | Contents |
| --- | --- |
| `debug.txt` | The log of the game. At start-up, the game shows the logs folder and the data root in the terminal. A crash writes its report (the faulting address and the calls that led to it) here as well; the `reference address` line at the top of each session places those addresses in the build. Within one run it is capped at 64 MB: the earlier lines become `debug.old.txt` and the newest stay in `debug.txt`. |
| `crashes/` | Crash reports that wait to be sent (Linux and macOS; refer to "Crash reports"). |
| `init.txt` | Console commands that the game does at start-up. For example, `map_name levels\a10\a10` starts the first campaign level. |
| `mods/` | Mods: folders of Halo PC tag files whose sounds, bitmaps, text and models play over the maps' on this machine, in the order of the main menu's Mods (`load_order.toml`). Refer to [docs/mods.md](../../docs/mods.md). |

Voice packs for the spoken callouts (item and clock timers) are folders of
WAVs in `voices/<pack>/` in the data root (`one.wav` ... `ten.wav`,
`one_minute.wav` ... `thirty_minutes.wav`, `rockets.wav`, `beep.wav` and so
on, with a `manifest.json`). A pack may also have `beep_minute.wav`,
`beep_tick.wav` and `beep_item.wav` (else `beep.wav` is used),
`rockets_in_ten.wav` and the like for the 10-second calls (else the name),
`red_rockets.wav` / `blue_rockets.wav` (and `red_sniper`, `blue_overshield`
and so on) for the 10-second call of an item a map has at both bases, when the pack
has both sides' (else the call above, said once for both),
and `rockets_up.wav`, `sniper_up.wav`, `overshield_up.wav`, `camo_up.wav`
said at the spawn (else nothing). Items spawning together use
`overshield_camo_in_ten.wav` / `overshield_camo_up.wav` (an overshield and
a camo), and three or more the line of their kinds:
`power_weapons_in_ten.wav` / `_up`, `power_items_in_ten.wav` / `_up` (the
powerups) or `weapons_and_power_items_in_ten.wav` / `_up` (else
`weapons_and_powerups_*`, else `powerups_in_ten.wav` and each item's "is
up"); a spawn point of overshield or camo at random
`overshield_or_camo_in_ten.wav`, and `powerup_up.wav` when its item is not
seen; CALLOUT DETAIL's VERBOSE lists use `and.wav` and `in_ten.wav`; each
when the pack has them (else the separate calls). `python tools/import_nhe_voice.py
<discs/NHE/maps> <data root>/voices/nhe` makes the `nhe` pack from Halo 1:
NHE's voice timer clips. The clips come from the player's own NHE map files
and are not distributed with the game; the tool does not write inside the
repository (except under `build/`). CALLOUTS (`game.callouts`) says them in
the voice `game.callout_voice` names.

The settings are in `config.toml` next to the executable. Refer to
"Settings". Internet play's MQTT brokers are in `brokers.txt` next to it
(`network.brokers_file`).

If the game stops because of a fatal signal, it writes the address and a
backtrace to the standard error. To find the function at the address, enter
`addr2line -e build/linux/halo <address>`.

### Crash reports

(Arena Evolved: none. Its builds write no crash report, ask nothing and send
nothing, whatever `crash_reports.upload` says: `crash_reports_armed` in
`src/crash_report.c` is always false. This section describes
ChupathingyCE's builds. A crash's lines still go to `debug.txt`.)

Releases and nightlies on Linux and macOS also write a crash report when
the game stops because of `SIGSEGV`, `SIGBUS`, `SIGILL`, `SIGFPE` or
`SIGABRT` (`port/linux/src/posix_crash.c`). The report goes to `crashes/`
in the logs folder (in Arena Evolved the data root itself). When the game starts
the next time, it does what
`crash_reports.upload` says: `"yes"` sends the reports to the ChupathingyCE
site (`network.browser_url`, `POST /v1/crash`) in the background, `"no"`
deletes them, and `"ask"` asks the player first. `crashes/` keeps at most 8
reports.

A report has the same format as on Windows
(`port/linux/src/crash_report.h`), without a minidump: the build, the
system, the signal, up to 32 calls (each a module and an offset in it, for
example `halo+0x2715b4`), and the last 200 lines of `debug.txt` from before
the crash, with each public IP address replaced with `[address]`. To find
the function of a call on macOS, enter `atos -o halo -l 0x100000000
0x1002715b4` (the offset plus `0x100000000`); on Linux, enter
`addr2line -e halo 0x2715b4`.

Local builds send no crash reports. To test the crash reports with such a
build, set the `HALO_CRASH_REPORTS_ANY_BUILD` environment variable. Android
and the dedicated server have no crash reports.

## Controls

The keyboard and the mouse are a control scheme of their own for the player
of controller 1: each action has up to two keys or mouse buttons, which
Settings > Controls > Keyboard (or `[controls]` in `config.toml`) changes. The
game adds the input of the first gamepad to controller 1. The other
gamepads operate controllers 2 to 4. With two or more players on this
computer (co-op, or split screen in a network game) and only one gamepad,
that gamepad is controller 2 (player 2) and the keyboard and mouse stay
controller 1; with more gamepads, SPACE on the ADD PLAYER screen does the
same for the first (refer to the network games' split screen below). The
gamepad changes controller only when none of its buttons is held. The
profile's button layout (Settings > Gamepads > BUTTON
LAYOUT, which shows the layout chosen on a picture of the controller,
what each button does by it) is the gamepads' only. Besides the Xbox's
five, it has the Master Chief
Collection's Bumper Jumper: jump on the left bumper, melee on the right,
switching grenades on A, action and reload on B and the flashlight on X.
Fishsticks has zoom on the left trigger and melee on the right stick's
button, the grenade thrown with the right bumper, crouch on B and grenades
switched with the pad's left direction (which then does not strafe or turn).

Recon is the standard layout with action and reload on the right bumper and
grenades switched with the left bumper (the flashlight moves to X).

On Linux a PlayStation controller (DualSense, DualShock 4) goes through the
kernel's driver of it (`hid-playstation` since Linux 5.12, which also drives
the DualShock 4 since 6.2; `hid-sony`): the buttons, sticks, triggers and
rumble should work with no setup (not yet confirmed on real hardware). An older kernel
leaves it to SDL's own driver, which needs access to the controller's
`/dev/hidraw` device: Steam's udev rules give it (`steam-devices`, or
Steam installed). Each gamepad found has a line in `debug.txt`
(`gamepad: <name> is a <kind> pad, read through <device>`), and one line
says which driver reads PlayStation pads. (From
DamnationCE.)

A PS5 DualSense (and DualSense Edge) gets **adaptive triggers**, its
**lightbar** in the player's colour and its **player lights** showing the
split-screen number (Settings > Gamepads: ADAPTIVE TRIGGERS, TRIGGER
STRENGTH, LIGHTBAR; all on by default, and no other pad is touched). R2 has
a profile for each weapon (`port/linux/src/ae_ds5_rules.c`'s table: human
weapons mechanical with a left-motor pulse at each shot, Covenant ones
energy with a right-motor pulse) and the weapon's state first: free while
drawn and a settle as it is ready, free while reloading with a bump as the
magazine goes in, a dry click when empty, locked with a venting throb while
overheated; the shotgun's pump at its recoil animation's key frame. In a
vehicle the seat that fires the gun (the vehicle's gunner) feels it. L2 is
the grenades (a hold, firmer wound up, a jolt at the throw, a dry click
with none) and light while zoomed. The pulses go into the game's own rumble
and follow the profile's VIBRATION. The
lightbar pulses while an overshield charges, dims with active camouflage
and flashes when you become the juggernaut. On Windows and macOS SDL's own
driver sends the effects. On Linux the kernel's driver keeps reading the
pad and the game writes the effects to the pad's `/dev/hidraw` node, which
Steam's udev rules open to the player; without Steam, the download's
`70-ae-dualsense.rules` does (once:
`sudo cp 70-ae-dualsense.rules /etc/udev/rules.d/ && sudo udevadm control --reload`,
then plug the pad in again). There the game's rumble goes in the game's own
reports too (one writer a pad, not SDL's rumble through the kernel), and on
Bluetooth a pad gets one report every 50 ms at most, the changes in between
merged; a pad whose link drops is opened again when it is back, and gets
everything again. `debug.txt` says how each DualSense is driven,
or why it is not (with the rule's line); `debug.ds5_log` adds every effect
written, and each minute a pad's reports written, merged, deferred and failed.

| Action | Keys and buttons (default) |
| --- | --- |
| move | W, A, S, D |
| aim | mouse (direct aim) |
| fire | left mouse button |
| throw a grenade | G (an install from before 0.7.8: right mouse button, G) |
| jump (and skip a cutscene) | space |
| crouch | left ctrl, C (C alone in the web build) |
| melee | F, mouse button 4 |
| reload | R |
| action (pick up, hold to swap weapons, enter or leave a vehicle; never reloads) | E |
| change the weapon | mouse wheel, 1 |
| change the grenade | X |
| flashlight | Q |
| zoom | Z, right mouse button (an install from before 0.7.8: Z, middle mouse button) |
| show the scores (hold) | tab |
| pause menu | escape |
| screenshot | F10 |
| talk in voice chat (hold) | V (with a controller, D-pad Down) |
| type a chat line to everyone | T |
| type a chat line to your team | Y |
| vote yes in the vote running (to kick a player, to end the game) | F1 (a controller: the D-pad's left, while the vote runs) |
| vote no in the vote running | F2 (a controller: the D-pad's right, while the vote runs) |
| hide teammates' names above their heads, or show them again | F3 (unbound on upgrade if another action uses F3) |
| while typing a chat line: to everyone, the team or the vehicle, in turn | Tab |

With a controller, D-pad Up, or the touch controls' Chat button, opens the text
chat's on-screen keyboard (on Android's touch controls, Android's own
keyboard; refer to "Text chat"), and D-pad Down held talks in voice chat;
both in a game. The d-pad does not move the player: the sticks alone move
and turn, in every stick layout.

Always: \` opens the developer console, F12 releases or captures the mouse,
F11 changes between fullscreen and window, and F9 starts or stops a
recording. Screenshot (default F10, rebindable under Controls Setup >
Actions, below Pause Menu; not on Android) saves a PNG. Refer to
"Screenshots and recordings".

One movement of the mouse wheel changes the weapon one time. A second
movement after a short pause changes it again.

In the menus, the mouse moves a pointer, a blue arrow
(`port/assets/cursor/menu_cursor.png`) in place of the system's, sized to
the window as Halo PC's was (Settings > Mouse > MENU CURSOR:
`display.menu_cursor`, large by default, 32 of the menus' 480 lines tall;
off shows the system's pointer):

- The item below the pointer gets the focus.
- A left click selects the item. On a setting with values, a click on the
  left or right half changes the value. On a button in the key of a screen
  (for example "B = Back"), a click pushes that button.
- ENTER NAME uses the same keyboard in Original and Filmstrip. Click a key
  or a footer action. On an Xbox controller, A selects a key, B goes back,
  X deletes the previous character, Y shifts the next key, LB and RB move
  the cursor and Start finishes the name.
- A right click goes back.
- The mouse wheel moves through the items.

The keyboard also operates the menus, with keys of its own: the arrow keys
(and W, A, S, D) move, space or enter selects, escape or backspace goes
back (escape resumes the game from the pause menu), delete deletes. When the game continues, the mouse aims again. A mouse button that you hold from the menu does not fire until
you push it again.

## Screenshots and recordings

The Screenshot action (F10 unless you bind another key or mouse button:
Controls Setup > Actions, or `controls.screenshot`) saves the game's picture
(every split-screen view, the HUD and the game's menus) as a PNG file in `screenshots/` next to `config.toml`, named by the
date, the time and the map (`2026-10-07_21-05-12_bloodgulch.png`; a second
one in the same second gets `_2`, and so on to `_99`). "SCREENSHOT SAVED"
shows at the top right for a moment. The overlay screens that are drawn
over the window and not by the game (the game list's) are not in it.

F9 starts a recording and F9 again stops it: a video with the game's
sound, `recordings/<date>_<time>_<map>.mp4` next to `config.toml`
(`capture.record_directory`). A red dot shows at the top right while
recording (`capture.record_indicator`); the dot is never in the video.
The sound of the video is the sound that you hear: it includes the voices
of the other players in voice chat, but not your microphone.
Recordings need [ffmpeg](https://ffmpeg.org), which the game does not ship:
put `ffmpeg` (`ffmpeg.exe` on Windows) next to the game or on the `PATH`,
or set `capture.ffmpeg_path` (its path, or a name to look for on the
`PATH`). Without it, F9 shows "RECORDING NEEDS FFMPEG" and does nothing
else. On Windows, ffmpeg runs without a window of its own.

- The video has a fixed frame rate (`capture.record_fps`, 60 or 30) and
  plays at the real speed: a frame that the game draws slower than that
  is repeated, and frames that it draws faster are left out.
- The picture is the game's own resolution: the window's, 640x480 with
  `display.resolution_scaling = "original"`, and larger than the window
  with supersampling (a 1080p window gives a 4K video, four times the
  data). The frames on their way to ffmpeg have a memory budget (160 MB,
  48 MB in the 32-bit builds): a picture too large for it is not recorded
  ("RECORDING TOO LARGE").
- The video keeps the size the picture had when the recording started. If
  the window grows during a recording, the video shows the middle of the
  picture; if it shrinks, the picture is in the middle of the video, on
  black.
- The video is H.264 (`capture.record_quality`: CRF 28, 23 or 18) and the
  sound AAC, from what you hear (after the volumes). The game writes the
  picture and the sound into two files beside the video while it records,
  and puts them together when the recording stops ("RECORDING SAVED").
- The game never waits for ffmpeg: if ffmpeg falls behind, frames are left
  out (the log counts them), and the video keeps to real time. If ffmpeg
  fails or stops, the recording stops at once ("RECORDING FAILED"); an
  ffmpeg that takes no frame for 10 seconds is stopped.
- When the game closes during a recording, it saves the recording first
  (the log says so), for up to 30 seconds in all. A recording that is not
  saved by then is lost: the game stops its ffmpeg and removes its files,
  and keeps no video without its sound. Files that are still being written have names that
  end in `.part`; the game removes any that an earlier session left (10
  minutes old or more) when it starts.

`debug.record_seconds` (`HALO_RECORD_SECONDS`) records that many seconds
from the first frame of play (a map other than the main menu's), for tests.

## DEV MODE and TEST RUN

DEV MODE (`system.dev_mode`) is this PC's set of tools for testing AE: the
cameras (F2, F3, F6) and hit markers. Its settings are in "Settings" below.

| DEV command | Staged scene |
| --- | --- |
| `ride [warthog\|ghost\|scorpion] [circle\|line]` | With a TEST RUN test's `set network.vehicle_riding true`, puts the local player on top of the nearest vehicle of that kind, making one when needed (Warthog and circle by default). The scene names the requested path, but does not force movement because the bot driver has no DEV command helper. |

TEST RUN plays a list of tests in one running game. It sets each scenario up
for you, shows a card with what to check, and takes your verdict. It needs
`system.dev_mode` on and AE's menus on (`display.arena_menus`).

In a release build the DEV MODE switch in SETTINGS > SYSTEM is hidden, unless
`system.dev_mode` is already on (so it can be turned off again); set it in
`config.toml` to use it there. Dev and preview builds always show it.

Start a run in SETTINGS > SYSTEM > DEV > TEST RUN: pick a list. Or start one
at boot with `debug.test_run` (`HALO_TEST_RUN=<list>`). A run plays the
pending tests: those with no PASS since the test's `retest` revision (no
`retest` line: any PASS counts). RESTART ALL on the TEST RUN screen plays every
test.

| Verdict | Keyboard | Pad |
| --- | --- | --- |
| PASS | F7 | hold BACK, press A |
| FAIL | F8 | hold BACK, press B |
| NOTE | F4 | hold BACK, press X |
| SKIP | F5 | hold BACK, press Y |
| Set the test up again | F1 | BACK and d-pad up |
| Back one test | Home | BACK and LB |
| Toggle the card (press under 0.3 s); hide while held | End | BACK and RB |

A card hidden by a short press returns on the next press, when the next test
starts, when a note or verdict box opens, and at the summary.

A FAIL or NOTE asks for a note and saves a screenshot. After a NOTE is saved
(Enter, A on a tag, or START/DONE on the pad keyboard), TEST RUN asks what
now: PASS, FAIL or CONTINUE (which records SKIP). Pick one with F7, F8 or F5, or
move with the arrows (the d-pad on a pad) and press Enter (A). That writes ONE
record with your verdict, the note and the screenshot, and goes on to the next
test; a FAIL from here opens no second note box. Escape (B) stays on the test
and records a NOTE, so the note is not lost. Escape (B) in the note box itself
records nothing and stays. A test marked `video` is recorded (needs ffmpeg, see
"Screenshots and recordings"), and the clip is kept only for a FAIL or NOTE. The
keys are bindable (`controls.test_*`); the chooser's F7, F8 and F5 are fixed.

The hints on the card and in the boxes follow the device you used last, as the AE
menus' footers do: keys for the keyboard and mouse (a mouse move counts), and for
a pad its family's glyphs and words (Xbox, PlayStation with CREATE and L1/R1,
Nintendo by button position). They change back and forth as you switch.

Files. The lists are in `test-runs/` in the data root (`<id>.txt`). The
results are in `test-runs/<list>.results.jsonl` next to `config.toml`; shots
go to `test-runs/shots/` and clips to `test-runs/clips/` there. Each record
is written and synced to disk when you give it. After a crash or a closed
game, run the list again: it resumes at the first test the crashed run did not
record. The tests that run already gave a FAIL or SKIP for are still pending, so
they are played after the resumed ones.

Writing a list (for contributors). One text file in `tools/ae_test/test_runs/`,
named `<id>.txt`. One key and its value per line; a line that starts with `#`
is a comment. The format is in `port/linux/game/ae_test_run_list.h`, and
`tools/ae_test/test_runs/sample.txt` shows every key. A list has `list <id>`,
`revision <n>` and `title`. Each `test <id>` has 1 to 3 `check` lines (60
characters at most), and either `map <name>` (with an optional `gametype`) or
`screen <n>` (a `debug.ae_test_screen`). It may also have `set <key> <value>`
(a plain setting, for this test only, up to 16), `players <1-4>`, `video`,
`card top|bottom` and `retest <n>`. To make tests
play again, raise `revision` and put `retest <new revision>` on each test that
must be played again: a PASS from before that revision no longer counts. A
`revision` bump alone re-opens nothing. Check a list before you ship it:

    python3 tools/ae_test/test_run_lint.py tools/ae_test/test_runs/<id>.txt

Before a person plays a list (for contributors). Four steps, each a script, in this
order:

    python3 tools/ae_test/box_sync.py <host>:<folder> --owner "<who made it>"
    # build there with plain `ninja linux64` (the program and the files beside it)
    python3 tools/ae_test/preflight.py --owner tools/ae_test/test_runs/<id>.txt --game build/linux64/halo --root <folder>
    python3 tools/ae_test/deploy_latest.py --from <host>:<folder> --label <name> --lists [--cache <host>:<cache>] --go
    python3 tools/ae_test/testenv.py check <install> <id> --preflight <host>:<folder>

`box_sync.py` copies the tree's files so that ninja rebuilds what changed, and
writes `BUILD_COMMIT`, so the build and every result it records name their
commit. `preflight.py --owner` plays the list the way a person does: one game,
the tests in order, the verdicts pressed on a pad (BACK + A), the NOTE box and
the screens as in a run by hand. It fails a list whose setup line was refused,
whose press never reached TEST RUN, or whose `expect` line the setup alone does
not meet (nobody moves in it). It writes `<id>.preflight.json` in its root.
`deploy_latest.py` prints its plan unless given `--go`, then puts the program,
the playlists and the changelog in place with a backup of each, and writes
`halo-latest.deploy.json`. `testenv.py check` passes only when the install's
program and files are the deployed ones, the list lints, the install's copy is
the repo's, the list still has tests to play, and its run-by-hand preflight
passed on this list text and this build. `testenv.py left <install> <id>`
names the tests the list will open.

Lists are for testing. They are not part of a release package.

## Menus

The menus are the PC version's (Halo Custom Edition's): its main menu and
every screen it leads to (campaign, profiles, multiplayer with its server
browser, direct IP and server setup, the gametype editor, and the profile's
settings: controls, gamepads, mouse, audio, video, network and colour),
laid out as it has them. Their pictures are the high-res redraws; the few
that are not yet (3D renders, screenshots) are drawn from the Xbox's own
menus where it has the same, else a placeholder, listed in
`port/assets/menus/NON_HANDDRAWN.md`.

The campaign is wired: Campaign, on player 1's profile (the one last used),
continues its saved game, starts a level it has reached at a difficulty (New
Game), or loads or deletes any profile's saved game (Load Game). Many of the
other functions behind the screens are not wired to this game yet
(`port/assets/menus/UNWIRED.md`): the lists they fill (profiles, maps,
servers, key bindings) are empty, and the settings they change do not
change. The screens open, close and move between each other as the PC
version's. Arena Evolved starts on these PC menus (`display.menus = "pc"`), which
hold its settings. `display.menus = "xbox"` (Settings > Video Setup > MAIN MENU)
gives the Xbox's menus, which start every kind of game but have no server
browser, internet play or the port's settings screens. On the Xbox's main
menu, Y (the keyboard's Tab), or a click or tap on the line at its bottom
left, switches back to the PC version's. On a touchscreen, PC MENUS stays
available. On other displays the hint fades after five seconds and Y still works. The menus switch when the main
menu has the focus again: after Video Setup's OK, once Settings is closed.
A value the game does not know reads as `"pc"`: another game that shares the
file (ChupathingyCE) writes its own menus' name there.

The main menu adds two items of the port's: Theater, under Multiplayer,
the replays this machine recorded of the network games it played
([REPLAY.md](REPLAY.md)), and Mods (refer to
[docs/mods.md](../../docs/mods.md)). Theater lists the replays, the newest
first, each with its map, when and its length; A plays the one chosen,
and the panel says what it is (its game type, server, who recorded it,
its size). A replay is the game as it was played: A watches the next
player and X the one before; the d-pad's left and right skip back and on
10 seconds (to the keyframe before or after); Y goes round three views
(behind them, which the right stick flies round them, its click turning
it with them again, and the left stick zooms; through their eyes with
their arms and weapon, or from behind their vehicle as they saw it; and a
free camera moved with the sticks and the triggers; a replay a client
recorded has only its own player's eyes); the right and left
shoulder buttons (R and L on the Switch, R1 and L1 on the PS5) play it
faster or slower, to a pause; Back held shows the scores; B hides the
lines over the screen; Start pauses it, and in the pause menu B leaves and
Start resumes. Its
buttons: RECORD turns `network.record_replays` on or off; DELETE deletes
the one chosen (pressed twice); on Android, EXPORT opens the system's
folder picker and copies the replays to the folder chosen (those it
already holds, by name, are left out), as the app's own folder cannot be
opened by other apps. On the Switch and the PS5 the Theater shows a QR
code and an address instead: a page on the local network, while the
Theater is open, that downloads the replays and uploads others
(`network.link_page` turns it off, with Direct Link's). The folder keeps
the newest `network.replays_kept`, and a recording shorter than 15 seconds
is deleted as it ends.

The menus' text is in the language of the Custom Edition whose `loc.map` is
in `custom_maps`, a Custom Edition installation or MCC (French, German, Italian, Spanish and so on), as that
edition shows it: each of the PC version's texts is that `loc.map`'s
(`display.menu_language`). Without one, and for the lines the port adds,
it is English. The pictures with words in them (the screens' titles, the
main menu's items) are drawn in English.

To host the campaign online instead: Multiplayer > CREATE GAME > INTERNET,
switch the chooser in the map list's top row to SINGLEPLAYER, pick a level
and a difficulty, then Server Setup.

Multiplayer > CO-OP CAMPAIGN is the Xbox's cooperative play, which the PC
version does not have: two players on this computer play the campaign in
split screen. Player 1 is the player who chose it, on the current profile.
Player 2 then chooses a profile with their own controller (a gamepad), and
New Game's levels are those either profile has reached. Either player's
controller chooses the level and the difficulty. A co-op game does
not continue a saved game of one player.

Multiplayer > CREATE GAME > LOCAL lets you play multiplayer maps
offline with one to four players on this computer. Choose a map and
gametype, then select START GAME to open the lobby.

Network games also support up to four players on each computer. The
game lobby's ADD PLAYER button, or another controller's START, opens the
Xbox's SELECT PROFILE screen (its own widgets): a quarter for each
controller. Each controller not yet playing presses A to join, chooses a
profile with left and right (it starts on one no other player has, and one
another player has cannot be selected), and presses A to select it; its B
goes back a step. A when all players have selected their profiles (Enter on
the keyboard) brings them into the lobby; player 1's B (Escape) goes back
without them. The keyboard and the first gamepad share controller 1 until
SPACE is pressed on that screen: the keyboard is then player 1 alone, and
that gamepad joins in a quarter of its own (with four gamepads, every
controller is taken, and the keyboard stays with the first). The screen's
bottom left lists the keyboard's keys. Two players on one profile get
different names from the host. A
player's B in the lobby leaves the game alone, and the last player of the
computer leaves it for all of them. When all the players are on the host's
computer, START NOW starts the game without another computer, and a team
game does not need a player on each team. The host's START NOW starts the
game at once; another computer's starts the countdown or takes five
seconds off it. In the game, each player's pause menu
opens on their part of the screen, and its LEAVE GAME is theirs: their part
of the screen stays until the game ends. A split-screen game on this machine
alone (no other computers) is different: LEAVE GAME leaves the match for
every player on it and returns to the main menu. A game under way shows its own
screen before JOIN GAME: players join there the same way, START or ADD
PLAYER, and JOIN GAME brings them all into the game.

With the PC menus, the pause menu (escape) has SETTINGS after RESUME GAME,
which opens the profile's settings: in the campaign the game stays paused,
in a multiplayer game it goes on. A multiplayer game's host also gets END
GAME, which ends the game as its time limit does: the players stay, and
after the carnage report the host picks the next map and gametype (PICK
GAME). LEAVE GAME of the host still ends the game for everyone. The buttons
go into the map's own pause menu, so the buttons of a custom map stay. The
Xbox's pause box is drawn as it is, its middle longer to hold them; a custom
map's box keeps its size, and what is below its list moves down. The few
pictures of the settings that come from the main menu's map are not drawn
there.

In the campaign (one player, split screen or co-op), the pause menu has
SETTINGS too, before REVERT TO SAVED (in a list without it, before its quit
button), in the same box, which keeps its size: its rows move closer
together. It opens the same settings with only Controls, Gamepads, Mouse,
Audio and Video Setup; each split-screen player edits their own profile,
and Gamepads' OK saves it at once. The game stays paused there, unless it
is a network game.

In a multiplayer game (and in network co-op) the settings' Network Setup has
only its pages that work in a game (Map Sharing, Multiplayer HUD with the
text chat, and Streamer Mode), not INTERNET PLAY, which would drop the game.

In an online co-op game, the pause menu also has FRIENDLY FIRE ON or
FRIENDLY FIRE OFF, after SETTINGS, in a box drawn taller for it: whether this
computer's players hurt, and are hurt by, the other players
(`network.coop_own_friendly_fire`). A or enter changes it, from that moment.

The menus are XML files in `port/assets/menus` (`tools/ce_menus.py` writes
them from the PC version's tags), which the game contains. To change them,
put files in a `menus` folder next to `config.toml`: a file with the same
path replaces one of the game's, and another `.xml` file is added.
`port/assets/menus/README.md` describes the files. If a file has a problem,
the game uses the Xbox's menus and the log names the file, the line and the
problem.

### Map folders

The maps folder's folders hold maps as the maps folder does (one level:
`maps/<folder>/<name>.map`; Custom Edition maps in `maps_ce/<folder>/` or
`maps/ce/<folder>/`). The PC menus' map lists (New Game, the Map screen of
LAN, internet and split screen games) show them as pages of their first
row's chooser: SINGLEPLAYER (not on split screen), STOCK (the 13 stock maps,
wherever their files are), each folder by its name in capitals A-Z, then
MULTIPLAYER (the maps loose in `maps`, `maps_ce` and the others, a mod's and
map sharing's downloads). A page with no maps is not shown; the folders
`ce`, `previews`, `layouts`, `_shared` and any starting with `.` or `_` are
not pages, nor one named STOCK, MULTIPLAYER or SINGLEPLAYER (its maps are
loose). A list opens on the page and map shown last this session, else the
page of the map played last. A map is still known by its name alone (the
network, gametypes, the last map, layouts, pictures): two machines may keep
it in different folders, or loose. The first of a name is played, in this
order: the stock maps and the mod's, the maps folder's, the folders A-Z,
map sharing's downloads; a later one is logged once (`[maps] ... is another
map named ...`). The scan logs each page (`[maps] page <NAME>: N maps`). A
folder map's picture and layout file are looked for in its folder's
`previews/` and `layouts/`, then in the maps folder's own. Map sharing's
host lists the folders' maps too. The Xbox-style menus list every map as
before.

## Bots

Computer players (bots) can play a local multiplayer game with you:
`bots.count` (1 to 15) of them join the lobby of a game played on this
computer, which is Multiplayer > Split Screen in the Xbox's menus and
SPLIT SCREEN in the PC menus' Multiplayer, and up to 127 join a LAN or
internet game you host (`debug.network_bots`, on by default: past the
host's three free controllers they sit on machines of the host's own, four
each, with no connection; their names start "BOT "; in a team game whose
players are odd one more joins at the start, so the teams are even). Changed during a local game (the pause menu's SETTINGS), the
count takes effect at once: bots join the game in progress, one a frame
on the teams `bots.teams` asks for, or leave it (in a team game the larger
team's last bot first), as a player who joins or quits a game does
(`game/ae_bots_live.c`); a game you host does the same (`game/ae_lan_bots.c`:
a person joining it full takes a bot's place, and a bot comes back once a
person leaves); after a game, the change waits for the next lobby. `bots.teams` changed
during a team game moves the bots at once, one a half second, as the host's
move of a player does (a living bot dies as nobody's kill and respawns on its
new team): `"against"` takes every bot off the people's team, `"even"` takes
the larger team's last bots while the teams are 2 or more apart. They are players as you are: in the scores, the respawns
and the game's rules, on the teams that `bots.teams` asks for, and they
follow the teams' changes in the lobby. They look for enemies, aim, fire,
throw grenades and pick up better weapons, as well as `bots.skill` lets
them (`bots.shooting_skill` and `bots.movement_skill` can set the aim and
the movement apart: `game/ae_bots_combat.c`), and walk the paths that the
campaign's AI finds on the maps' walkable surfaces (`game/bots.c`). They play every mode
(`game/ae_bots_objective.c`): each one weighs the fight against its mode's
goal. In CTF they take the enemy flag, bring
it home (the carrier keeps running whatever it meets, and strikes what
blocks it), return or hunt down their own flag, defend it (a team of three
players or more keeps one defender, two from six) and escort a carrier; in
Oddball they go for the ball, keep it away from enemies and go after its
holder (in reverse tag, after the one who is "it"); in King of the Hill
they go to the hill and hold it; in Juggernaut they hunt the juggernaut,
who breaks away when badly hurt; in Race they run to the next flag.
halo.log says when a bot takes, captures, drops or returns a flag, holds
the ball or enters the hill, and a line each minute counts it. They use
vehicles as a player does, with the action button at a seat
(`game/ae_bots_vehicle.c`): a free Warthog gun or gun turret near their
way (or near them in a fight they are losing), and the gunner's or
passenger's seat of a Warthog a teammate drives; a gunner fights with the
same aim, the vehicle's gun its weapon. A CTF carrier rides as a
passenger, never at a gun (a trigger pull drops the flag). They get out
when the vehicle is wrecked, flipped, without a driver or standing still a
while, or when their goal is near or the vehicle takes them away from it.
No Banshee or Scorpion; driving is a test, off by default
(`debug.bot_vehicles`). Nothing that the machines send each other
changes: in a network game the host runs them, and the other machines see
them as the host's players.

Getting around (`game/ae_bots_travel.c`): a bot whose walk to its goal is
long, or finds no way, takes a teleporter when the pad is near it and sends
it near its goal (Blood Gulch's, Chill Out's, Sidewinder's, Wizard's ...: it
steps on the pad's centre and goes on from the receiver, and does not take
the pad back at once), and a hurt bot that is not fighting goes by a health
pack in reach when the gametype's HEALTH does not bring all of it back
(HALO CE, REACH). A map's layout file (`maps/layouts/<map>.txt`, beside the
map; `maps/ce/layouts` for Custom Edition maps) can help them where the
walkable surfaces fall short:

    bot jump at <x> <y> <z> to <x> <y> <z>    a jump across a gap or up a ledge
    bot avoid <x> <y> <z> radius <r>           a place they keep out of

A bot whose way passes within a unit of a jump's first point, moving
towards the second, faces it and jumps (its route may also go there on
purpose); an avoid zone closes the bots' walkable surfaces whose middle lies
in it and the roaming places there (it closes the ways through it too:
check the minute line after adding one). To write them: `debug.bot_hints` logs
the map's layout header line, each of player 1's jumps as a ready
`bot jump` line and a `bot avoid` line where player 1 crouches still a
second; halo.log's `bots: travel` line each minute lists where bots stood
stuck that minute (and the teleports, jumps and packs taken).

`bots.skill` sets six levels, from `"recruit"` (for new players: it reacts
late, aims loosely and never throws) to `"legendary"`. Each level fights as
a player of that level does (`game/bots_combat.c`): its reaction is never
the same twice; the lower levels' aim trails a target that turns back, and
every level but `"legendary"` keeps an aim error at long range; from
`"normal"` up a bot aims at the head once the shields are down, paces the
pistol at range and zooms the sniper rifle (again, a moment after a hit
knocks the zoom out); its blows and grenades follow its level (how near,
how soon, how often; from `"heroic"` a throw leads the target's path, from
`"veteran"` one goes to where a target was last seen); it strafes in the
level's rhythm, from long sidesteps to short jiggles at the top, halts,
crouches and jumps; from `"easy"` it steps in for a blow when near; from
`"normal"` it backs off along a path when it is losing, and from
`"veteran"` as soon as its shields pop; from `"heroic"` it runs in to finish
a won fight; it does not see a player far above or below where it looks
(unless near, or shot by them); and from `"veteran"` it prefers high ground
as it roams. Infection's zombies keep their own fight, and a bot on the
hill, carrying the flag or the ball, or holding a vantage point never backs
off nor runs in. halo.log's bots line each minute is followed by the
fight's counts.

`"distributed"`, the default, gives each bot a level of its own on a curve:
of every 24 bots, 2 are `"recruit"`, 4 `"easy"`, 6 `"normal"`, 6
`"heroic"`, 4 `"veteran"` and 2 `"legendary"`. Bots go to the levels two at
a time, and the lobby puts each bot on the smaller team, so the two of a
level are on opposite teams and even teams are as skilled. The first bots
take the middle levels, so a few bots are a curve too: 1 or 2 `"normal"`,
then `"heroic"`, `"easy"`, `"veteran"`, and so on. A bot keeps its level
(by its number: Johnson is always `"normal"`). halo.log's bots line gives
each bot's level by its first letter (`3:4/2/h`).

## OpenCE gametypes

Create Game's Select Gametype screen has a bank between STANDARD and
CUSTOM: OPENCE, the port's own gametypes (`game/game_modes.c`). (Arena
Evolved: the classic menus' screen; in its own menus, CHANGE GAMETYPE's
OPENCE folder lists them; GAME OPTIONS has OPENCE MODE, its rows and
HARDCORE. Its bots play SWAT and Gun Game as Slayer; Infection's roles and
goals they do not know yet: they hardly fight in it.)

| Gametype | Rules |
| --- | --- |
| SWAT | Team Slayer with no shields, in which a shot to the head of any weapon kills (a bullet's, a plasma bolt's, a needle's or a shotgun pellet's, not a melee's or an explosion's). Everyone starts with a pistol and an assault rifle; no weapons are on the map, no one has grenades, and there is no motion sensor. |
| Infection | Team Slayer. Humans are red and keep the map's weapons; zombies are blue, carry the Oddball skull and nothing else, move faster, hit harder with the skull, and cannot drive, pick up grenades or powerups. Once two players are alive the round counts down, then the host chooses the first zombies (a human is always left). A human killed by a zombie, by themselves or by a fall becomes a zombie, one killed by a teammate does not; a zombie respawns a zombie, and a player who joins late is one. The zombies win when no human is left, the humans when the round's time runs out (5 minutes). Each player scores a kill of the other side. The rules follow pull request #420's (`game/infection.c`). |
| Gun Game | Free for all Slayer. Everyone starts with the first weapon of a list (the rocket launcher, the shotgun, the sniper rifle, the plasma rifle, the assault rifle, the needler, the plasma pistol, the pistol, of those the map has); each kill gives the killer the next, and a kill with the last wins. No one picks up a weapon, a weapon emptied is refilled, and a melee kill takes the victim back a weapon (`game/gun_game.c`). |
| Headhunter, Team Headhunter | King of the Hill, free for all or on teams, with two hills in play at once, which move to others each minute, each showing its nav point while in view, with no arrow at the screen's edge to those out of it (a build without Headhunter shows none). A player killed by an enemy drops a skull and every skull they carried (one skull object per skull, up to 10, the rest shared among them), and one who kills themselves, falls, is killed by the map or by a teammate only the skulls they carried; one killed on a hill drops none (any they carried are delivered); walking over one picks it up, carried without being held. Stepping into a hill delivers every skull carried, a point each; the first to 25 (teams: 50) wins, in 10 minutes, respawning after 5 seconds with an assault rifle and a pistol. Ten delivered at once earn a Skullamanjaro. A skull no one picks up goes after 30 seconds. The chat tells each player their own skulls carried ("You have 3 skulls", to them alone), and everyone each delivery with the score, each Skullamanjaro and "Destination moved!" when the hills move. The announcer says nothing of a hill controlled or contested (a build without Headhunter still does). The names over players' heads show the skulls they carry, "Guven (4)" (`display.player_names`: allies always, enemies in sight). The skulls are the map's Oddball skull, which no one picks up as a weapon (`game/headhunter.c`). |
| Hardcore Slayer, Hardcore CTF, Hardcore Oddball, Hardcore King | The team gametypes with Hardcore's rules: no motion sensor (the flag, the ball and the hill keep their nav points), no aim assist (no autoaim nor magnetism, for controllers and the mouse alike), friendly fire on, and a kill restores the killer's health, and their shields unless an overshield has them past full. |

Edit Gametypes edits them as any gametype, and its OPENCE OPTIONS screen
(after TEAMPLAY OPTIONS) gives any gametype these rules: its MODE (NONE,
SWAT, INFECTION or GUN GAME: Slayer only; Infection is played on teams and
Gun Game free for all, which the screen's OK sets; HEADHUNTER: King of the
Hill only, whose score to win is in skulls), HARDCORE (any game
type), and the mode's own options: Infection's first zombies, zombie speed,
skull damage, zombie respawn time, countdown and zombie shields, and Gun
Game's weapon order (strongest first, weakest first, or random, drawn by
the host for each game) and whether a melee kill demotes. A saved gametype
keeps them with its PC options (`saved games/playlist_profile.c`, version 2
of their block; a gametype saved before them has none), and the network
game carries them to every machine (network version 35, `NETCODE.md`).
Only the host decides each mode's events (Infection's zombies, Gun Game's
weapons, Headhunter's skulls, Hardcore's restores); the clients take them
from it as they take the rest of the game. A Headhunter host sends nothing
of its own (the skulls each player carries go in King's state, in the bytes
of who is on the hill, which no client reads): a build without Headhunter plays the game as King of the Hill,
its scoreboard showing each skull as a second of time on the hill (0:07 for
7 skulls), and the chat's lines the same. The lobby and Server Setup name
the gametype's mode. `debug.network_test` hosts them by name: `swat`,
`infection`, `gun_game`, `hardcore`, `hardcore_ctf`, `hardcore_oddball`,
`hardcore_king`, `headhunter`, `team_headhunter`, `floodfection` and
`tag_gun_game` (`host:bloodgulch:infection`).

This fork adds two takes on them (the options' `mode_variant`, from their
reserved bytes, which builds without it zero and so play the mode itself;
upstream's starting grenades share those bytes, so a Floodfection gametype
plays the game's own grenades):
**Floodfection**, Infection whose round starts with a tenth of the players
as zombies (rounded up, so 11 players start 2; the gametype's own count if
more; always leaving a human), whose zombies are green, have no shields,
150% speed and 150% health whatever the gametype says, are not killed
outright by headshots (a multiplayer headshot's damage instead), bleed the
Flood's green (each projectile's Flood combat form impact, visual only:
`projectiles.c`) and burst into the Flood's bits as they die (garbage, each
machine's own), and are drawn as Flood combat forms, a human's
or an elite's for each body (the same on every machine), animated by what
their Spartan does, though their own player sees the Spartan's arms and
the skull in first person (where the gametype's CAMERA has them see over
their shoulder, its default FLOOD's, they see the form: `third_person.c`);
their bodies vanish as they die. Only the
drawing changes (`floodfection_forms.c`, hooked in `render_objects.c`): hit
boxes and physics stay the Spartan's. Its humans each wear
their own colour as in free for all, and whose every map is under a green
fog that hides the sky past some 55 world units, 16 under a roof (a cluster
with no sky), blended walking through a door (drawn by each machine of the
fork: `infection.c`'s `infection_fog`, called by `render.c`). Where a human
turns or a zombie dies, each machine plays a Flood carrier's burst
(particles, decals and sound, no damage or objects). The burst and the
forms' models and animations are Two Betrayals' (`c40.map`), copied into
the level as it loads from `tag_pack/watanoge_gamemodes.pack`,
which the main menu writes once at start-up when `c40.map` is there, and
again whenever its manifest changes what it holds (its header carries the
manifest's content hash; a stale one is not read, and the level copies
nothing until it is written again: `TAG_INJECTION.md`);
and **Tag Gun Game**, Gun Game whose weapons the host draws for each game
from the map's and, in a game playing a Tag Injector multiplayer profile
(the TAG PROFILE screen), the weapons its share added
(`tag_multiplayer_level_weapons`). Both are in the OPENCE bank and the
OPENCE OPTIONS screen's MODE.

## Settings

The settings are in `config.toml` next to the executable
(`build/linux/config.toml`). At the first start, the game writes the file
with a comment for each setting and its default value, commented out:

```toml
# The menus: "pc" (the default) for the PC version's main menu
# ...
# menus = "pc"
```

A setting that is commented out follows the default of the version that
runs, so a new version with a different default changes it. To choose a
value, remove the `# ` at the start of the line and change the value. Only
the settings that you (or the Settings menu) change are lines without `#`;
those stay as they are, also if a later version changes the default. To get
the default values again, delete the file.

The game reads the file once, when it starts: restart the game after you
edit it. The volumes (`audio.volume`, `audio.music_volume`,
`audio.effects_volume`) are the exception: a change to them saved while the
game runs applies within a second. If a key is not correct, or a value has the wrong type, the game
writes the line to the log and uses the default value. If a line has a
mistake that TOML cannot read, such as a word without quotes (`menus = pc`
for `menus = "pc"`) or `True` for `true`, the game skips that line, reads
all of the others, and the log names the line and the likely fix. If you
change the value of a line but do not remove its `# `, the line does
nothing, and the log names it. Words such as `"borderless"` can be in any
case; a word that a setting does not know is in the log, with what the game
uses in its place. The Settings menu (Controls, Display, Audio and Online)
changes the useful settings, writes them into the file (only their lines
change: the line of a setting at its default loses its `#`) and applies
them at once, but `audio.enabled`, and `display.menus` once the main
menu has the focus again. A new version adds its new settings to the file, commented out.

Earlier versions wrote every setting as a value. The first start of this
version updates such a file once (`config_version = 2` at the top
marks it): a setting that holds the default of this version, or the
default of an earlier version (`display.menus = "pc"`, the default before
ChupathingyCE 0.5.2b, or `"xbox"`, its default since), is commented out, so that it follows the default. A setting with
another value stays. The log has one line that tells what changed.

A version from before `config_version`, run on a file of this layout, adds
each commented-out setting again as a value at its own default, so that the
file holds the setting twice: `# key = default` and `key = value`. Such a
value is taken out (with the comment the older version wrote above it) only
when the player answers "Use the new settings" to the question below; "Keep
mine" leaves it, and a value that is no default stays in either case.

When a version changes the default of settings that a `config.toml` has
untouched (commented out, or not there), the game asks once, before the
window opens, in a message box on the desktop and on Android: "Use the new
settings" or "Keep mine" (Return and Escape). It lists the changes in words
(ChupathingyCE's: smoother edges, sharper shadows, its own menus, and on
Android a larger audio buffer; Arena Evolved keeps its defaults, so it asks
nothing yet). Until it is answered, the settings keep their old
values and the file is left as it is. "Keep mine" writes the old values into
`config.toml`; "Use the new settings" lets them follow the new defaults. The
answer is `game.defaults_answered`; the question does not come again. A new
`config.toml` has the new defaults and is not asked. A run without anyone to
answer (a hidden window, a test) logs the question and keeps the old values.
The dedicated server never asks and keeps its own defaults.

Each profile keeps some settings of its own, in `settings.toml` in its folder
(beside its `blam.sav`): its keys (`[controls]`, Controls Setup), its mouse's
(`input.mouse_sensitivity`, `input.mouse_vertical_sensitivity`,
`input.invert_mouse`, `input.mouse_aim_assist`) and its gyroscope's
(`input.gyro_aim` and the four after it, Gyro Aim). Those menus write them
there, for the profile they were opened from. A setting the profile's file
does not have is `config.toml`'s, which is also the setting of a game played
with no profile. The keys and the mouse are player 1's profile's; with the
gyroscope, each local player has their own profile's. A profile renamed keeps
its file, and one deleted takes it with it.

Each setting has an environment variable. The environment variable changes
the setting for one start of the game. It has priority over the file, and
over a profile's own `settings.toml`.

| Setting | Default | Environment variable | Function |
| --- | --- | --- | --- |
| `display.mode` | `""` | `HALO_DISPLAY_MODE` | `"fullscreen"`: the display, taken at the mode of `display.resolution` (the nearest the display has), or at its desktop mode. `"borderless"`: a window over the whole desktop, whose mode does not change. `"windowed"`: a window of `display.window_size`. Empty: `display.fullscreen` decides (`true`: borderless). When it is set, `display.fullscreen` is ignored, and the log says so if both are set. F11 changes between the window and the fullscreen mode. Video Setup sets it. |
| `display.fullscreen` | `true` | `HALO_FULLSCREEN` | `true`: borderless, as `display.mode = "borderless"`. `false`: a window, as `display.mode = "windowed"`. Used only when `display.mode` is empty. |
| `display.resolution` | `"native"` | `HALO_RESOLUTION` | What fullscreen and borderless draw at: `"native"`, the display's own resolution, or `"<width>x<height>"`, such as `"1920x1080"`, 640x480 or more. Fullscreen sets the display to it. Borderless draws at it and scales the picture to the display, where the display has room for it. The picture has 480 lines of the game and the width of the resolution's shape. A window draws at its own size instead. Video Setup's Resolution sets it, from the display's modes; it shows with Fullscreen and Borderless. |
| `display.resolution_scaling` | `"native"` (Android: `"original"`) | `HALO_RESOLUTION_SCALING` | `"native"`: the game draws at the resolution of the window, or of the display (or `display.resolution`) fullscreen. `"75%"`, `"50%"` or `"25%"`: the game draws at that part of it each way (`"50%"` of 1920x1080 is 960x540) and scales the picture up, for a GPU that cannot keep up with the full resolution. `"original"`: the game draws the 640x480 picture of the Xbox (on Android, 480 lines at the display's shape) and scales it up to the window or the display, whatever `display.mode` is. Video Setup sets it. |
| `display.low_latency` | `"off"` | `HALO_LOW_LATENCY` | Windows and Linux. `"off"`, `"on"` or `"boost"`. In a running game with `display.vsync` and `display.interpolation` on, the game waits before it reads input so that the frame ends just before the next refresh, instead of a whole refresh before it. The refresh is the measured time between swaps (the middle of the last 32), checked against the display mode's refresh rate: one more than 3% off it (frames that miss refreshes, or a variable refresh rate under its top) is learnt again, and the third time turns it off for that game; the wait is the next refresh less the cost (the largest of the last 60 frames' time, the slower of the CPU's work and the GPU's) and a margin of 1 ms that grows 0.5 ms (to 4 ms) after each frame that misses the refresh and shrinks slowly. No wait while a frame needs over 85% of the refresh (waiting again under 65%), the frame after a miss, nor in the menus; nor after a swap the driver held for 1.5 refreshes (a full queue); nothing waits until a second of frames is known, and if the middle of those frames already needs over 85% of the refresh it is off for that game at once; 3 such stops or 10 missed refreshes within a minute (no time to spare: the delay would keep moving) turn it off for that game; swaps under 2 ms apart (that do not wait for a display) turn it off for that game, and frames over 50 ms apart (under 20 a second) are not paced until they are faster, each with a line in the log. `"boost"` also keeps one frame in flight (as `display.frames_in_flight = 1`, only while it works), calls `glFlush` before the swap and spins for the last 0.5 ms of the wait; it can lower the frame rate on a weak GPU. The performance line at FULL shows `LATE`, the frames that missed the refresh since the game began. Android and the browser keep it off. VIDEO > DISPLAY > LOW LATENCY. |
| `display.target_framerate` | `"off"` | `HALO_TARGET_FRAMERATE` | One player: the frame rate the 3D view holds by drawing at a lower resolution (down to half each way, scaled up; the HUD and menus stay sharp), and back up when it can: `"off"`, `"60"`, `"90"`, `"120"`, `"144"` or `"display"` (the display's refresh rate). It caps no frames (`display.max_fps` does) and holds no more than the frames can reach: the refresh rate with `display.vsync`, `display.max_fps`'s cap without (twice the refresh rate at `0`). Needs `display.resolution_scaling = "native"`. The scale goes in 5% steps from 100% to 50%. Without V-Sync: down after 3 frames in a row over 90% of the target's frame time (15 ms at 60), to what the last one says fits, up one step after 60 in a row under 72% of it (12 ms at 60), from the slower of the CPU's work and the GPU's time each frame. With V-Sync: frames shown later than 1.3 of the target's interval (or the refresh's, if longer) count as missed. A game's first 90 frames are not counted; the performance line's MINIMAL and FULL show it as RES, and the log gives each change with the target. An earlier version's `display.target_60_fps` (true: `"60"`, false: `"off"`) carries over until this is set. Set in a menu with V-Sync off, a target above `display.max_fps` raises it to the target (`display.max_fps_own` keeps the limit set before, which comes back when the target goes down or off), and a `display.max_fps` set below a target steps the target down to its highest value at or under it (`"off"` under 60); `-1` never moves; with V-Sync on nothing moves until it is turned off. PC builds; Android and the browser draw at full resolution. VIDEO > PERFORMANCE > TARGET FRAMERATE. |
| `display.split_graphics` | `"auto"` | `HALO_SPLIT_GRAPHICS` | The graphics while two to four players share the screen: `"auto"` (the PERFORMANCE preset), `"same"` (one player's settings), `"quality"` or `"performance"`. The renderer plays the preset's anti-aliasing, anisotropic filtering, per-pixel lighting and model detail (not the other four rows VIDEO's GRAPHICS PRESET sets) while two or more local players are in the game (PERFORMANCE: off, off, off, stock; QUALITY: the PC's defaults), from the frame the second view opens to the frame the last extra view closes; VIDEO's own values are kept and never written. SPLIT SCREEN > SPLIT GRAPHICS. |
| `display.split_target_framerate` | `"60"` | `HALO_SPLIT_TARGET_FRAMERATE` | Split screen: `display.target_framerate` for every view while two to four players share the screen, one scale for all of them (at any RESOLUTION SCALING). An earlier version's `display.split_target_60_fps` (true: `"60"`, false: `"off"`) carries over until this is set. SPLIT SCREEN > TARGET FRAMERATE. |
| `display.nvidia_threaded` | `true` | `HALO_NVIDIA_THREADED` | Linux with an NVIDIA GPU: turns on the driver's own threaded mode (`__GL_THREADED_OPTIMIZATIONS=1`) at start, which hands the game's GL calls to a driver thread: many more frames a second where the game, not the GPU, sets the pace. `__GL_THREADED_OPTIMIZATIONS` set in the environment wins. Other drivers and Windows ignore it. |
| `debug.dynamic_resolution_force` | `0` | `HALO_DYNAMIC_RESOLUTION_FORCE` | For tests: holds `display.target_framerate`'s scale at this percent (50 to 100) while a game is drawn, whatever `display.target_framerate` and `display.split_target_framerate` say; the log says so once. `0`: the settings decide. |
| `display.split_two_players` | `"auto"` | `HALO_SPLIT_TWO_PLAYERS` | How two players share the screen: `"top_and_bottom"`, `"side_by_side"` (each view the screen's full height, as wide across as a 16:9 view at `display.fov`), or `"auto"`: side by side on a screen 21:9 or wider (2.2:1), top and bottom on a narrower one. A side-by-side view shows more above and below than one player's, so things and the first-person weapon look smaller; its HUD is the four-player HUD at the view's corners. Three and four players are laid out as before. SPLIT SCREEN > TWO PLAYERS. |
| `display.split_hud` | `"compact"` | `HALO_SPLIT_HUD` | The HUD of a view while two players play side by side: `"one_player"` draws the one-player HUD (meters, weapon elements, motion sensor, messages, and the AE HUD style's panels, medals, marks and wheel at one player's size); `"compact"` is split screen's smaller HUD. Top and bottom, and three or four players, always use `"compact"`. The reticle and the scoreboard are unchanged. A player's own value, in their `ae.toml`. Settings > HUD > SPLIT SCREEN HUD. |
| `display.split_side_bars` | `false` | `HALO_SPLIT_SIDE_BARS` | Two players top and bottom: each view no wider than 1440:538, centred with black bars beside it (on 16:9, 240 pixels each side; on 2560x1080, 560): fewer pixels to draw and a less stretched view. The HUD keeps the two-player size inside the narrowed view. Not with side by side. SPLIT SCREEN > SIDE BARS. |
| `display.window_size` | `""` | `HALO_WINDOW_SIZE` | The size of the window, as `"<width>x<height>"`, such as `"1920x1080"`, 640x480 or more. You can change the size of the window; the game's picture takes its shape. Empty: `display.window_scale` decides. Video Setup's Window Size sets it, from sizes of each shape (4:3, 16:10, 16:9 and 21:9) that fit the desktop; it shows with Windowed. |
| `display.window_scale` | `2` | `HALO_WINDOW_SCALE` | Used when `display.window_size` is empty: the size of the window, as a multiple of 640x480. |
| `display.vsync` | `true` | `HALO_NO_VSYNC=1` sets `false` | `true`: each frame waits for the display. |
| `display.max_fps` | `0` | `HALO_MAX_FPS` | With vsync off, the most frames each second. `0`: twice the display's refresh rate (on Android, 120). `-1`: no limit, which can hang some Intel graphics (Raptor Lake), resetting the desktop's graphics too, and heats a phone. Under gamescope (the Steam Deck's Game Mode), a limit at the display's refresh rate is given to the window as vsync, so the frames stay in step with the display and don't judder; a whole fraction of it (30 at 60 Hz) works the same way with SDL's x11 driver, and with the Wayland driver the clock keeps the limit, because SDL takes any interval above 1 as 1 there. The log says when this applies. Everywhere else the clock keeps the limit as before. |
| `display.max_fps_own` | `-2` | `HALO_MAX_FPS_OWN` | Kept by the game: the `display.max_fps` set before a TARGET FRAMERATE above it raised it; it comes back when the target goes down or off, and is forgotten when FRAME RATE LIMIT is set by hand. `-2`: none kept. PC builds. |
| `display.anti_aliasing` | `"off"` (0.7.8 to 0.8.0: `"smaa"` on computers; a config.toml of theirs keeps it) | `HALO_ANTI_ALIASING` | The smoothing of jagged edges, which the Xbox did not have. `"off"`: none, as on the Xbox. `"fxaa"` or `"smaa"`: a pass over the 3D view after the game draws it. The HUD and the menus stay sharp. SMAA is the sharper and costs more. `"ssaa2x"`: the game draws at two times the resolution in each direction (at most the GPU's largest texture), and the picture is scaled down. The GPU does four times the work. Not with `display.resolution_scaling = "original"`. `"msaa2x"`, `"msaa4x"` or `"msaa8x"`: each pixel of the 3D view has that many samples (at most the GPU's). On Android, `"smaa"` gives FXAA and `"ssaa2x"` none. A change applies from the next frame. Refer to "Anti-aliasing" in "What operates". Settings' VIDEO > GRAPHICS > GRAPHICS PRESET sets it with `display.anisotropic`, `display.per_pixel_lighting`, `display.model_detail`, `display.shadow_resolution`, `display.particle_limit`, `display.dynamic_light_limit` and `display.hdr` at once: QUALITY is the computers' best look and defaults (`"smaa"`, `"16x"`, `true`, `"native"`, `128`, `4096`, `0`; HDR is left as it is), PERFORMANCE `"off"`, `"off"`, `false`, `"stock"`, `128`, `1024`, `4`, `false`. On Android and in a browser the two limits are not preset rows. It leaves `display.far_clip_distance` alone. Any other mix shows CUSTOM; the preset is not stored. |
| `display.frames_in_flight` | `3` | `HALO_FRAMES_IN_FLIGHT` | Windows and Linux: the most frames the GPU has queued, 1 to 8 (a change takes effect at once, in a game too). Each frame waits until the GPU has finished the frame this many before it, so that the frames come evenly when the GPU is slower than the game. `0`: the driver decides, which on a slow GPU can give a long frame every few frames. Refer to "Frame rate". |
| `debug.gpu_flush_draws` | `-1` | `HALO_GPU_FLUSH_DRAWS` | Flush the GPU's pipeline every this many draws. `-1`: every 3 on Intel graphics with Mesa's driver, which can otherwise hang in the game's long runs of small draws and reset the desktop's graphics too. `0`: never. |
| `display.interpolation` | `true` | `HALO_INTERPOLATION` | `true`: one frame for each refresh of the display. `false`: 30 frames each second, as on the Xbox. Refer to "Frame rate". |
| `display.menu_cursor` | `"large"` | `HALO_MENU_CURSOR` | Windows, Linux and the web: the menus' pointer for the mouse, the game's blue arrow, sized to the window as Halo PC's was: `"small"`, `"medium"`, `"large"` or `"extra_large"` (18, 24, 32 or 40 of the menus' 480 lines tall; on Windows at most 64 pixels, the largest standard cursor size, which older graphics drivers need to show it in fullscreen), or `"off"` for the system's pointer. MENU CURSOR in Settings > Mouse writes its choice here. |
| `display.show_fps` | `false` | `HALO_SHOW_FPS=1` sets `true` | `true`: the frame rate at the bottom right of a game, counted over half a second and green from 30 frames each second, red below. The game's own counter, which the Xbox version's `display_framerate` console variable showed. Refer to "Frame rate". |
| `display.direct_camera` | `true` | `HALO_DIRECT_CAMERA` | `true`: in first person, on foot, the view points where the player aims in each frame, not where the last tick left it. Refer to "Frame rate". |
| `display.fov` | `0.0` (0.7.8 to 0.8.0: `85.0`, kept by a config.toml of theirs) | `HALO_FOV` | The first-person view's field of view on foot, in degrees across at 16:9, from 20 to 150. `0`: the stock view. Refer to "Field of view". |
| `display.reticle_scale` | `0.0` | `HALO_RETICLE_SCALE` | The aiming reticle's size, as a multiple of the stock reticle, from 0.25 to 4 (25% to 400%; the menu offers 50% to 200%). `0`: the reticle scales with `display.fov`, so that it stays on the aim. Refer to "Field of view". |
| `display.split_fov` | `-1.0` | `HALO_SPLIT_FOV` | The field of view while two to four players share the screen, in degrees across at 16:9, from 20 to 150. `0`: the stock view. `-1`: `display.fov`'s. One player always plays with `display.fov`. A player's own value, in their `ae.toml`. Settings > View > First Person > SPLIT SCREEN FOV. |
| `display.viewmodel_fov` | `0.0` (0.7.8 to 0.8.0: `85.0`, kept by a config.toml of theirs) | `HALO_VIEWMODEL_FOV` | The first-person weapon's and hands' field of view, in degrees across at 16:9, from 20 to 150. `0`: the weapon's stock view, also when `display.fov` widens the world. Refer to "Field of view". |
| `display.viewmodel_visible` | `true` | `HALO_VIEWMODEL_VISIBLE` | `true`: the first-person weapon, hands and what is attached to them are drawn. `false`: they are not; firing, animation, sound and lights go on, and other players' models are drawn. |
| `display.zoom_blur` | `false` | `HALO_ZOOM_BLUR` | `true`: a zoomed weapon's scope blurs the screen's edges, as Halo does (the weapon HUD's screen effect, its convolution, in a single view only). `false`: the view stays clear to the edges; the scope's mask and tint stay. ZOOM BLUR on Video Setup > FOV AND VIEWMODELS. |
| `display.passenger_third_person` | `false` | `HALO_PASSENGER_THIRD_PERSON` | Third-person view for the Warthog's passenger and the Scorpion's four passengers. Uses the gunner's camera on the Warthog and the driver's on the Scorpion, within the passenger's firing arc. Smooth entry and exit; weapon zoom is disabled while riding. The reticle follows the shot's centre ray. Local view only. In the campaign and co-op only: not in multiplayer, where seeing around the vehicle would be an advantage. |
| `display.vehicle_camera_recenter` | `true` | `HALO_VEHICLE_CAMERA_RECENTER` | `true`: a vehicle's camera swings back behind the vehicle when you let go of its free look (the orbit around it), as in Halo. `false`: it stays where you left it, until you change seat or vehicle (a passenger's view and the third-person view over the shoulder take no orbit, and clear it). |
| `display.viewmodel_shield` | `false` (0.7.8 to 0.8.0: `true`, kept by a config.toml of theirs) | `HALO_VIEWMODEL_SHIELD` | `true`: the energy shield's flare (its hits, its charging, its fall) is drawn on the first-person arms too, as on the body, with the unit's own shield shader, with its final displacement limited by the arms' distance and the viewmodel field of view. The stock game draws it on the body only. |
| `display.first_person_legs` | `false` (0.7.8 to 0.8.0: `true`, kept by a config.toml of theirs) | `HALO_FIRST_PERSON_LEGS` | `true`: your own body is drawn from the waist down in first person, so you see your legs when you look down, moving as the body's animation moves them. Refer to "Field of view". |
| `display.backpack_weapons` | `true` | `HALO_BACKPACK_WEAPONS` | `true`: the weapons a player carries but does not hold are drawn on their body: a rifle, shotgun or launcher across the back, a sniper rifle upright on the back, a pistol, needler or plasma rifle on the right thigh (a second small one on the left). Never an objective item, nor in a vehicle seat or your own first person. Only what this machine draws changes (`game/ae_backpack_weapons.c`). |
| `display.shield_color` | `default` | `HALO_SHIELD_COLOR` | Your energy shield's flare as this machine draws it: `default` (the shield's own) or a multiplayer armor color (`white`, `black`, `red`, `blue`, `gray`, `yellow`, `green`, `pink`, `purple`, `cyan`, `cobalt`, `orange`, `teal`, `sage`, `brown`, `tan`, `maroon`, `salmon`), whatever the armor's, on the body and, with `display.viewmodel_shield`, on the first-person arms. The shield's own shader is drawn with its two colors replaced at their brightness; the flare is added to what is behind it, so `black` is drawn a faint grey. Only this machine sees it. |
| `display.pistol_color` | `"default"` | `HALO_PISTOL_COLOR` | PISTOL COLOR (Settings > VIEW > WEAPON COSMETICS): your pistol's silver body in first person in a multiplayer armor color (the names as `display.shield_color`'s), or `"default"`, the pistol's own. Cosmetic and only this machine's view of your own pistol: others' pistols, third person and the pistol on the ground are unchanged, and nothing is sent. Only the stock pistol's first-person shaders (`weapons\pistol\fp\shaders\silver`, `...\black`); a map whose pistol has others keeps its look. Each player has their own. |
| `display.pistol_trim` | `"default"` | `HALO_PISTOL_TRIM` | PISTOL TRIM: the same for the pistol's dark parts. |
| `display.shield_look` | `classic` | `HALO_SHIELD_LOOK` | `classic` keeps the map's shields. `classic_with_sprinkles` (ENHANCED) draws the shield closer to the body, including the animated overshield. Arcs appear when shields are down. The shield flares as it recharges. Only recognized stock shields change. Video Setup > Extra Effects sets it. In multiplayer the host must allow it with `network.allow_shield_look`. Co-op always uses each player's own choice. |
| `display.high_res_hud` | `true` | `HALO_HIGH_RES_HUD` | `true`: the HUD (meters, counters, panels and their outlines, the motion sensor, reticles, waypoints, scopes) is drawn from the high-res assets in `port/assets/hud`, 8x the size of the maps' bitmaps. The bitmaps with English text keep the maps' own. `false`: the maps' own bitmaps. |
| `display.hud_button_style` | `classic` | `HALO_HUD_BUTTON_STYLE` | Manual high-res gameplay button style: `classic`, `gems` (Xbox Classic Gems), `xbox_modern` (Xbox Classic Flat), `xbox_duke`, `xbox_slim`, `xbox_360`, `xbox_one`, `ps_classic` (PS Default), `ps_modern`, `ps_gems`, `ps_dark_gems`, `switch_classic` (Switch Default), `switch_modern`, `switch_gems`, `keyboard`. Keyboard uses current gameplay bindings and works with High-Res HUD off; select it with auto detection off. Xbox Classic and Classic Gems use Original Xbox Start and Back. Selecting Duke, Slim or 360 resets its bumper and Start/Back choices to their defaults. OK saves any changes you make afterward. Xbox One and Xbox Classic Flat use their own Menu and View icons and always show LB/RB. |
| `input.auto_button_detection` | `true` | `HALO_AUTO_BUTTON_DETECTION` | Gamepads > Button Appearance uses the assigned controller's family until it disconnects. Off uses the manual style. When an older configuration first gains Controller Navigation, the game enables Auto Button Detection, Menu Glyphs and Keyboard Glyphs once. Later changes are saved. |
| `display.menu_button_glyphs` | `false` | `HALO_MENU_BUTTON_GLYPHS` | PC menus show controller prompts or keyboard keycaps. PlayStation uses Dark Gems and Switch uses Gems. Keyboard controls are Return, Esc, Del and Tab. Press Enter or the controller's confirm button to dismiss a map load error or a system link disconnect alert. Start still works. At the carnage report the host can continue with Enter and anyone can leave with Esc. With Menu Glyphs off, Xbox prompts use Dark Gems, Black/White and the original Start and Back buttons. |
| `display.menu_glyph_style` | `xbox_default` | `HALO_MENU_GLYPH_STYLE` | Choose Xbox A/B/X/Y in PC menus with Menu Glyphs on. Auto Button Detection requires a connected Xbox controller. With detection off, select any Xbox Button Style. Options are `xbox_default` (Dark Gems), `xbox_duke`, `xbox_slim`, `xbox_360` and `xbox_one`. Slim and 360 share the same art. Bumpers and Start/Back follow the player's Button Appearance settings. |
| `input.controller_navigation` | `true` | `HALO_CONTROLLER_NAVIGATION` | Show shortcuts in PC menus with an assigned controller, or always with automatic detection off. Turning this off also applies to later connections. On Xbox, A opens a submenu or accepts changes after adjusting a value with the D-pad. In Server Setup, X starts the game from any row (Square on PlayStation, Y on Switch). For profiles and gametypes, X creates and Y asks to delete. The Xbox menu style uses Y to create and X to delete (Tab and Delete on the keyboard). In Mods, X moves down and Y moves up. Y restores settings defaults, X refreshes the server browser, bumpers change its filter and triggers turn browser and lobby pages. In a lobby, Y opens Game Setup for hosts or Add Player for clients. |
| `display.map_selection_layout` | `"original"` on desktop and web, `"filmstrip"` on Android | `HALO_MAP_SELECTION_LAYOUT` | Video Setup > User Interface > Menu Style offers Default (`"original"`), Modern (`"filmstrip"`) and Xbox (`"xbox"`). Original lists ten names for levels, maps and gametypes, and eleven for Multiplayer Color and profile selection, including co-op and lobby Add Player. Filmstrip shows five rows with thumbnails. Xbox shows three cards side by side and keeps the Xbox prompt format (for example, B =CANCEL) in menus, on the keyboard and in the carnage report. The glyph follows your input device. Settings on the main menu first asks which profile to edit. You can delete a profile there. Use Left and Right to browse, the bumpers or Q and E to change map format, and the triggers or Z and C to switch between Campaign and Multiplayer when hosting. All three styles support MCC folders. Xbox keeps the list for individual gametype options. Use the bumpers or Q and E to switch between Standard, OpenCE and Custom gametypes. All three layouts use the same Choose Difficulty screen. |
| `display.map_thumbnail_style` | `"default"` | `HALO_MAP_THUMBNAIL_STYLE` | Video Setup > User Interface > Thumbnail Style changes previews in lobbies, games in progress, map voting and the Default and Xbox selection layouts. `"default"` fades the picture into the panel. `"original"` shows the inset picture with square corners and a thin blue border. |
| `display.keyboard_glyphs` | `true` | `HALO_KEYBOARD_GLYPHS` | Show keyboard bindings when automatic detection finds a keyboard and player one has no controller. On Android and the web, keyboard or mouse activity selects keycaps and touch restores native icons. With detection off, choose Keyboard in Button Style manually. See [keyboard prompts](../../docs/reading/keyboard_prompts.md). |
| `display.hud_bumper_style` | `original` | `HALO_HUD_BUMPER_STYLE` | Gamepads > Button Appearance offers `original` (Original Xbox black/white), `modern` (LB/RB) and `slim` (OG Xbox Slim black/white) for Xbox Classic and Classic Gems. Shared by local players, including with automatic detection on. |
| `display.hud_bumper_style_duke` | `original` | `HALO_HUD_BUMPER_STYLE_DUKE` | Xbox Duke bumpers. Choose `original` or `slim` for black/white, or `modern` for Xbox 360 LB/RB. |
| `display.hud_start_back_style_duke` | `original` | `HALO_HUD_START_BACK_STYLE_DUKE` | Xbox Duke Start and Back. Choose `original` (labelled ovals), `slim` (dark arrow buttons) or `xbox_360` (silver arrow buttons). |
| `display.hud_bumper_style_slim` | `slim` | `HALO_HUD_BUMPER_STYLE_SLIM` | Xbox Slim bumpers. Same choices as Duke. |
| `display.hud_start_back_style_slim` | `slim` | `HALO_HUD_START_BACK_STYLE_SLIM` | Xbox Slim Start and Back. Same choices as Duke. |
| `display.hud_bumper_style_360` | `modern` | `HALO_HUD_BUMPER_STYLE_360` | Xbox 360 bumpers. Same choices as Duke. |
| `display.hud_start_back_style_360` | `xbox_360` | `HALO_HUD_START_BACK_STYLE_360` | Xbox 360 Start and Back. Same choices as Duke. |
| `input.controller_p1` | `""` | `HALO_CONTROLLER_P1` | P1 custom controller layout, including D-pad, communication, debug camera and unbound actions; empty uses the profile preset. Debug includes Cycle Camera (hold RB/Black for one second by default) to enter and leave flying view. Edit in Gamepad Setup > Button Remapping. See [format and behavior](../../docs/reading/controller_remapping.md). |
| `input.controller_p2` | `""` | `HALO_CONTROLLER_P2` | P2 custom controller layout; empty uses the profile preset. Edit in Gamepad Setup > Button Remapping. See [format and behavior](../../docs/reading/controller_remapping.md). |
| `input.controller_p3` | `""` | `HALO_CONTROLLER_P3` | P3 custom controller layout; empty uses the profile preset. Edit in Gamepad Setup > Button Remapping. See [format and behavior](../../docs/reading/controller_remapping.md). |
| `input.controller_p4` | `""` | `HALO_CONTROLLER_P4` | P4 custom controller layout; empty uses the profile preset. Edit in Gamepad Setup > Button Remapping. See [format and behavior](../../docs/reading/controller_remapping.md). |
| `display.hud_button_style_xbox` | `classic` | `HALO_HUD_BUTTON_STYLE_XBOX` | Xbox preference while automatic detection is on: `classic`, `gems`, `xbox_modern` (Xbox Classic Flat), `xbox_duke`, `xbox_slim`, `xbox_360`, `xbox_one`. |
| `display.hud_button_style_ps` | `ps_classic` | `HALO_HUD_BUTTON_STYLE_PS` | PlayStation preference while automatic detection is on: `ps_classic` (PS Default), `ps_modern`, `ps_gems`, `ps_dark_gems`. |
| `display.hud_button_style_switch` | `switch_classic` | `HALO_HUD_BUTTON_STYLE_SWITCH` | Switch preference while automatic detection is on: `switch_classic` (Switch Default), `switch_modern`, `switch_gems`. Preferences are per family; each split-screen viewport resolves its own assigned controller. See the [controller walkthrough](../../docs/reading/controller_buttons.md). |
| `display.high_res_text` | `true` | `HALO_HIGH_RES_TEXT` | `true`: the menus' and HUD's text is drawn with the fonts in `port/assets/fonts` (Overpass, in place of the maps' Interstate) at the resolution the game draws at, laid out by the fonts' own letter widths with same-width digits (a string with a character the fonts lack keeps the maps' bitmaps and layout); the menus' titles are drawn from the high-res pictures in `port/assets/titles`, and the controller button icons from those in `port/assets/buttons`. `false`: the maps' bitmap fonts, titles and button icons. |
| `display.widescreen_loading` | `true` | `HALO_WIDESCREEN_LOADING` | Widen the original loading screen, keeping its stock mask, sweep, blur and glow trails. Off keeps the central 4:3 framing. PC Settings > Video > Graphics, including from the PC-style pause menu. See [loading presentation](../../docs/loading_presentation.md). |
| `display.coordinates` | `false` | `HALO_COORDINATES` | For map makers: the performance line (`display.performance`; alone in its corner when that is off) ends with player 1's position in world units and facing in degrees about the up axis (0 along +x, counterclockwise): `X 97.65 Y -169.62 Z 0.26  FACING 21`. The position is the body's origin (its feet), the camera's while there is no body. SHOW COORDINATES on Video Setup > GRAPHICS. |
| `display.anisotropic` | `"off"` (0.7.8 to 0.8.0: `"16x"` on computers; a config.toml of theirs keeps it) | `HALO_ANISOTROPIC` | Anisotropic filtering of textures drawn with linear mipmapped filtering (the world's floors and walls): `"off"` as the Xbox (the game never asks for it, so they blur at a grazing angle), `"2x"`, `"4x"`, `"8x"`, `"16x"` (the graphics card's most at most). Takes effect at once; the log says `texture filter: anisotropic Nx` when it changes. ANISOTROPIC FILTERING on Video Setup > GRAPHICS. |
| `display.shadow_resolution` | `128` | `HALO_SHADOW_RESOLUTION` | The size of the maps that the shadows of the objects are drawn in, in pixels each way: `128`, `256`, `512` or `1024` (other values go down to one of these). The game draws the shadow of each object into a map of 128x128 pixels, blurs it and projects it onto the ground. On a large screen, the edges of these shadows show steps that move when the object moves. A larger map makes the edges smooth; the blur is made wider to match, so the shadows are as soft as on the Xbox. Each doubling adds two passes of the blur. `128`: as on the Xbox. |
| `display.shadow_map_reuse` | `false` | `HALO_SHADOW_MAP_REUSE` | `true`: a shadow smaller than 160 pixels on the screen (in the game's 480 lines) has its map drawn every other frame, the objects taking turns; the frame between projects the map kept from the frame before where the object is now. A map is drawn again when its size, the light's direction or the object's size changes. The kept maps are in at most 64 MB of the GPU's memory: as many objects' as fit at `display.shadow_resolution` (128 up to 256; at 512, 113 on desktop OpenGL and 48 on OpenGL ES; at 1024, 40 and 12), the others' drawn each frame. Less GPU time with many shadows in view. `false`: each shadow's map is drawn each frame, as on the Xbox. |
| `display.shader_prepare` | `false` | `HALO_SHADER_PREPARE` | Windows and Linux: prepare observed shader pairs and bounded opaque/transparent material variants during loading. Records GLSL recipes in `shader_cache/`, including when the driver binary cache is unavailable. Effects outside the pass still prepare on first use. |
| `display.texture_prepare_mb` | `0` | `HALO_TEXTURE_PREPARE_MB` | Windows and Linux, Xbox/CE maps: load non-paletted textures through the existing cache before gameplay. Conservative budget in MiB, at most 128; zero disables. Does not change texture quality. |
| `display.modern_shadows` | `"off"` | `HALO_MODERN_SHADOWS` | Classic, Hard or Soft. On AMD GPUs, Soft is temporarily unavailable because it can cause grainy shadows. The game uses Hard for a saved Soft preference and keeps the preference in the file. Hard and Soft shadow up to eight local lights per view. Changes take effect on map load. See the [renderer guide](../../docs/reading/modern_dynamic_shadows.md). |
| `display.soft_shadow_filter` | `"pcss"` | `HALO_SOFT_SHADOW_FILTER` | Choose Soft Shadow Filter under Graphics > Shadows when Modern Soft is selected. Shadows stay sharp at contact and soften with distance from the caster. `"pcss"` samples a wider area. `"fast"` uses fewer samples and limits the blur. Applies on the next map load. |
| `display.environment_sun` | `false` | `HALO_ENVIRONMENT_SUN` | Shadow nearby geometry and objects using the active sky direction. |
| `display.sun_colour_tint` | `true` | `HALO_SUN_COLOUR_TINT` | Add sky-coloured sunlight with Modern Sun Shadows. Off preserves exposed lightmaps and casts neutral shadows using the same sky direction and authored power. |
| `display.environment_fixtures` | `false` | `HALO_ENVIRONMENT_FIXTURES` | Fixture Shadows controls nearby baked fixtures and the flashlight beam. The menu writes both stored preferences. |
| `display.emissive_shader_shadows` | `false` | `HALO_EMISSIVE_SHADER_SHADOWS` | With Modern Fixture Shadows, enables expanded emissive map surfaces and model lights. Off uses the original limited set of glowing map surfaces. Applies on the next map load. |
| `display.flashlight_shadows` | `false` | `HALO_FLASHLIGHT_SHADOWS` | Earlier flashlight preference. Enabling either this or `display.environment_fixtures` enables the combined Fixture Shadows control. |
| `display.flashlight_extra_slot` | `false` | `HALO_FLASHLIGHT_EXTRA_SLOT` | Give the active flashlight its own shadow slot. By default it shares the eight local slots. |
| `display.environment_distant_sun` | `false` | `HALO_ENVIRONMENT_DISTANT_SUN` | Extend environmental sunlight shadows into the distance, including scoped views. Requires Sun Shadows. |
| `display.near_shadow_filter` | `"default"` | `HALO_NEAR_SHADOW_FILTER` | In Modern Hard and Soft, `"default"` blends nearby sun shadow detail gradually. `"cheaper"` skips the intermediate shadow map to save GPU memory and rendering work. The change in detail is more visible as you move. Applies on the next map load. |
| `display.sun_shadow_detail_range` | `12` | `HALO_SUN_SHADOW_DETAIL_RANGE` | Detailed sun shadows on eligible map geometry and objects begin fading at the selected distance (4, 8, 12, 16 or 20 world units). With Distant Sun Shadows enabled, they blend into the coarse sun shadow where it covers the scene. Otherwise they fade back to the map’s lighting. Wider ranges use more GPU memory where available. Applies on the next map load. |
| `display.plasma_lighting` | `false` | `HALO_PLASMA_LIGHTING` | Illuminate the world and models from supported projectiles, including plasma bolts, armed plasma grenades and rockets. |
| `display.muzzle_lighting` | `false` | `HALO_MUZZLE_LIGHTING` | Enable short-lived muzzle lights on supported handheld weapons and vehicle guns. |
| `display.plasma_occlusion` | `false` | `HALO_PLASMA_OCCLUSION` | Test supported local lights against blockers. A successfully rendered shadow map takes over for that light. |
| `display.jackal_shield_lighting` | `false` | `HALO_JACKAL_SHIELD_LIGHTING` | Enable light from the equipped Jackal shield. |
| `display.covenant_shield_lighting` | `false` | `HALO_COVENANT_SHIELD_LIGHTING` | Enable light from stationary Covenant shield emitters. |
| `display.vehicle_lighting` | `false` | `HALO_VEHICLE_LIGHTING` | Enable vehicle headlights and running lights, including Covenant engine lights. |
| `display.world_lighting` | `false` | `HALO_WORLD_LIGHTING` | Enable supported powerup and teleporter lights. |
| `display.fuel_rod_lighting` | `false` | `HALO_FUEL_ROD_LIGHTING` | Light nearby surfaces from exposed fuel rods. |
| `display.weapon_glow` | `false` | `HALO_WEAPON_GLOW` | Light nearby surfaces from held energy weapons. The Weapon Glow menu group also controls fuel rods, the AR counter and Needler crystals. |
| `display.ammo_counter_lighting` | `false` | `HALO_AMMO_COUNTER_LIGHTING` | Enable local blue spill from the assault rifle counter. |
| `display.needler_lighting` | `false` | `HALO_NEEDLER_LIGHTING` | Soft pink-purple radial spill from held Needler crystals in first and third person, with enhanced masked needle emission. Nearby hands and housing receive light in every direction; farther downward spill fades to avoid a floor pool. Shares the bounded emitter pool; disabled by default. Unavailable on Android; saved values are ignored there. |
| `display.menus` | `"pc"` | `HALO_MENUS` | `"pc"` (Arena Evolved's default): the PC version's menus, where AE's settings are, from the files in `port/assets/menus` and a `menus` folder next to `config.toml`. `"xbox"`: the Xbox's menus, with Online Games. `"gearbox"` is the same as `"pc"` (ChupathingyCE 0.8's name for it; its own `"chupathingy"` menus are not in Arena Evolved). Any other value reads as `"pc"`. Refer to "Menus". |
| `display.arena_menus` | `true` | `HALO_ARENA_MENUS` | Arena Evolved's own menus, the default since 0.3.7. `false`: the menus `display.menus` picks (the older PC or Xbox menus). Read at start-up. |
| `display.enemy_name_color` | `"red"` | `HALO_ENEMY_NAME_COLOR` | Enemies' names (anyone's in a free for all): the name the game shows for the player under your reticle (in the upper middle of the view, fading in as you hold on them) and the names over heads (`display.player_names`). `"red"`: in red, as the Master Chief Collection's ENEMY PLAYER NAME COLOR. `"classic"`: in the HUD's blue, as teammates' (the game drew its one name, the one under the reticle, in blue; it had no names over heads). With HUD STYLE AE, `"red"` also draws teammates' names in white (not their team's color). Only this machine's look: nothing is sent. Settings > Network Setup > MULTIPLAYER HUD sets it (ENEMY NAME COLOR). |
| `display.ally_reticle` | `true` | `HALO_ALLY_RETICLE` | `true`: the aim reticle is drawn green (the friendly green, with the reticle's own alpha) while a living ally is under it, as it turns red over an enemy: a teammate in a team game, another player or a marine in co-op and the campaign; never yourself, nor anyone in a free for all game. A ray from the view's centre finds the unit, as a shot's aiming ray goes (`game/ae_ally_reticle.c`, rules in `game/ae_ally_reticle_rules.c`). The red frame (the game's aim assist found an enemy) keeps priority. Only what this machine draws changes. Settings > HUD > ALLY RETICLE. |
| `display.dead_ally_markers` | `true` | `HALO_DEAD_ALLY_MARKERS` | DEAD ALLY MARKERS (Settings > HUD > NAMES): in a team game, a cross over a fallen teammate's body, seen through walls, until they respawn or the body is gone. Its colour is their name's (`display.enemy_name_color`; white with `"red"` in HUD STYLE AE), its rows are `display.waypoint_style`'s (`"text"`: the name and the cross; `"icons"`: the distance and the cross; `"both"`: all three) at `display.waypoint_size`, and `display.hud_style` gives its look (`"ae"`: a dark outline; `"classic"`: plain). Each player's own; only this machine's look: nothing is sent. |
| `display.mark_prompt` | `true` | `HALO_MARK_PROMPT` | MARK PROMPT (Settings > HUD > RETICLE): the mark button's picture and a word (ENEMY, SNIPER, FLAG, GO HERE, and OK, NEVER MIND, DIBS or CANCEL over a teammate's or your own marker) over what a press of it would act on. It sits above the target, above the name over it, or beside it, outside the reticle's zone, within 150 pixels of the view's middle (at 1080 lines, one view) and clear of the game's text lines; where no place clears them there is no prompt. Hidden while the wheel is open, while dead, with the scoreboard up and in a cinematic. Off when the profile's IN-GAME HELP is off. Each player's own; only this machine's look. |
| `display.medal_style` | `"modern"` | `HALO_MEDAL_STYLE` | MEDAL STYLE (Settings > HUD, under MEDALS; shown while MEDALS is on). `"modern"` (MODERN in the menu): a stack by your reticle at 1080 lines, scaled by the view's height: each medal's name right aligned with its end at x 720 (of a 1920 stage, from the view's centre), its picture 56 across to the right of it, your points above (28 px, their middle at y 468), and a Killed row (the enemy's name in the feed's colour) for each of your kills; a picture row is 58 high, a text row 40, the rows grow down from a fixed top and none comes below y 667 (the oldest goes first), at most five. A row lives three seconds (two for the oldest of a full stack); a name pops from 1.3 times its size in 100 ms and the points in 200 ms. In two views the stack is used where it clears the message list by 8 pixels; in three or four, and where it does not clear, a medal is a line of your message list in its colour. `"mcc"` (CLASSIC in the menu): the medals larger on the left (the MCC layout: pictures 80 across with their names under them, four to a row), the kill feed above them; past four medals every picture shrinks to 56 and the places' pitches with it. Each player's own; only this machine's look. |
| `display.kill_feed` | `true` | `HALO_KILL_FEED` | KILL FEED (Settings > HUD, under MEDAL STYLE): everyone's kills listed in your view as rows (the killer, the weapon's picture, a head shot's ring or a perfect kill's tag, the victim), in place of the game's own kill messages; its multi kill and spree messages stay, and in a multiplayer game the pickup lines (ammo, grenades, weapons, powerups) are hidden, as the HUD's counts show them. A lone player's view has the rows at the left, left aligned, their ticks 13 pixels left of the motion sensor's left edge, growing up from a bottom edge at the stage's line 782 (517 with the MCC medals, above their holder), at most five in a pitch of 28.5; the placement, alignment and the backing of your own rows are constants in `game/ae_killfeed_rules.h`. Every row lives five seconds; with five up the oldest leaves once it has had three, and a sixth that comes before that takes its place at once: no queue. Your own kills and deaths, and kills you helped with, have a light tick and a faint backing. The weapon's picture is its pickup prompt's (a weapon pack's own); where there is none a plain text tag (MELEE, FALL, VEHICLE, PLASMA, PERF) stands in. Names take the colours of the names over heads (CLASSIC with ENEMY NAME COLOR CLASSIC draws enemies white in the feed alone). With more than one local player each has a line in their message list instead: `Name WEAPON Name`, with HEADSHOT or PERFECT, not wrapped. The perfect mark and assists are the host's knowledge; a guest's rows have the weapon and the head shot. Each player's own; only this machine's look: nothing is sent. In a network game the host can turn it off for everyone (network.kill_feed). |
| `display.medals` | `true` | `HALO_MEDALS` | MEDALS (Settings > HUD): a medal you earn shows in your view at the left (the stage's 150, 525 at 1080 lines, four to a row, 100 apart), sliding in, holding two seconds and fading out, as the picture MCC's own install has for it (read from the install `game.mcc_path` finds, never copied or shipped); its name as text where there is no install or no picture. In split screen it is a line in your message list instead. Not shown with the scoreboard up or the HUD hidden. Off: no medal is added. Each player's own; only this machine's look. |
| `display.wheel_calls_sent` | `0` | `HALO_WHEEL_CALLS_SENT` | The calls this player has sent from the callout wheel, up to 5. The legend of hints under the wheel goes after the fifth. Each player's own, written by the game (no row in Settings). |
| `display.menu_language` | `"maps"` | `HALO_MENU_LANGUAGE` | The PC menus' language. `"maps"` uses `loc.map` from `custom_maps`, Custom Edition or MCC (English without one). `"english"` uses English. The port's own lines are English. |
| `display.full_model_detail` | `false` | `HALO_FULL_MODEL_DETAIL` | `true`: every model (characters, vehicles, weapons, scenery) is drawn with its most detailed geometry at any distance, instead of the simpler versions the game uses for models far away. Drawing only: the game itself is unchanged. `false`: as on the Xbox. |
| `display.particle_limit` | `4096` | `HALO_PARTICLE_LIMIT` | ChupathingyCE's: the most particles (sparks, smoke, casings, debris) alive at once; past it the oldest goes to make room for each new one. The Xbox's limit was 1024. `0`: the port's own 8192. Changes at once. |
| `display.particle_ticks` | `false` | `HALO_PARTICLE_TICKS` | ChupathingyCE's: `true`: the particles not attached to an object (sparks, casings, debris) move once a 30 Hz tick, as on the Xbox, and are drawn between their ticks (two in three of their collision tests spared at 60 frames a second, more at 120). `false`: they move at every frame drawn, smooth at high refresh rates (the consoles' default is `true`). Takes effect at the next map. |
| `display.dynamic_light_limit` | `0` | `HALO_DYNAMIC_LIGHT_LIMIT` | ChupathingyCE's: the most dynamic lights (muzzle flashes, plasma, explosions) that light the level at once: the biggest on the screen keep their light on the walls and floor, the rest light only the objects near them; the first-person weapon's always light it. `0`: no limit, as on the Xbox (the consoles' default is 8). Changes at once. |
| `display.specular_light_limit` | `0` | `HALO_SPECULAR_LIGHT_LIMIT` | ChupathingyCE's: of those, the most that add their specular highlights (the shine on metal and wet floors), the first-person weapon's first. `0`: no limit, as on the Xbox (the consoles' default is 2). Changes at once. |
| `display.player_names` | `"all"` | `HALO_PLAYER_NAMES` | In multiplayer, whose names are drawn above their heads: `"all"`, `"allies"`, `"enemies"` or `"none"`. An ally's name is drawn above the triangle the game shows over teammates. An enemy's name shows only within the motion sensor's reach, while the enemy is in sight and not camouflaged, so it never shows where an enemy hides. The gametype's motion tracker setting also applies: no names if it shows no players, only allies' if it shows only friends. F3 (`controls.teammate_names`) hides allies' names until it is pressed again; the triangles over teammates stay. |
| `display.player_name_scale` | `1.0` | `HALO_PLAYER_NAME_SCALE` | How large the players' names are drawn: `1.0` is three quarters of the size of the HUD's text, from `0.25` to `4`. With high-res text, larger names are rasterized at their size, so they stay sharp. |
| `display.match_timer` | `false` | `HALO_MATCH_TIMER` | ChupathingyCE's: `true`: a timed multiplayer game shows its time left at the top of each view. OpenCE's clock of this name (build-244, the bottom right corner) is not drawn in Arena Evolved: its clock is MATCH CLOCK (`display.match_clock`, Settings > HUD's MULTIPLAYER GAME TIMER). Not in the menus. |
| `display.time_remaining` | `true` | `HALO_TIME_REMAINING` | `true`: in a multiplayer game with a time limit, the HUD's messages (on the left, under the health and shield meters) count down its end as Halo Custom Edition and MCC do: `20:00 Remaining`, `15:00 Remaining`, `10:00 Remaining`, a line each minute from `5:00 Remaining` to `1:00 Remaining`, `:30 Remaining`, then a line a second from `:05 Remaining` to `:01 Remaining`, each fading as the game's messages do. A line whose time has already passed when the game starts or is joined is not shown. Each player's own setting, in a network game too: each machine counts from its own game time, so the host sends nothing for it. The Xbox game had no time limit; the countdown is on by default by the project's choice. TIME REMAINING in Settings > Network Setup > Multiplayer HUD. |
| `display.text_chat` | `true` | `HALO_TEXT_CHAT` | Show the text chat of network games (Settings > Network Setup > Multiplayer HUD > TEXT CHAT). `false` hides its lines, and its keys and a controller's D-pad Up open nothing. Refer to "Text chat". |
| `display.chat_style` | `"colors"` | `HALO_CHAT_STYLE` | The text chat's colours (Settings > Network Setup > Multiplayer HUD > CHAT TEXT): `"colors"`, the player's name in their team's colour and the text a pale blue; `"white"`, all of it white, as Custom Edition. |
| `display.far_clip_distance` | `1024.0` | `HALO_FAR_CLIP_DISTANCE` | How far the world is drawn, in world units: `1024`, as on the Xbox, up to `10000`. Raise it on large maps that cut off in the distance (Extinction, Hugeass). It is a floor under the map's own far clip, so it holds across map loads and joins, in single player and multiplayer; scripts and `init.txt` can raise the clip further but not below it. Only the picture changes: the game itself, what each machine sends and the near clip do not. Fog can still end the view sooner. Depth precision at a distance gets coarser as the value grows (about 9 units at 3000, 95 at 10000), so distant overlapping surfaces may flicker at the largest values. |
| `display.high_res_font` | `""` | `HALO_HIGH_RES_FONT` | The player's own font file (`.ttf` or `.otf`) for the high-res text and the menu text of Online Games, in place of the built-in fonts (`port/assets/fonts/fonts.json`). A relative path is in `data/fonts/` in the data root (a path that leaves that folder is refused); an absolute path is used as it is. A file that is missing or is not a font is logged, and the built-in font is drawn. A change applies while the game runs. |
| `display.high_res_font_large` | `""` | `HALO_HIGH_RES_FONT_LARGE` | As `display.high_res_font`, for the large text only (the font tags with the role `large` in `fonts.json`: `ui\large_ui`, `ui\interstate`; Online Games' large menu text). Empty: `display.high_res_font`. |
| `display.version_watermark` | `false` | `HALO_VERSION_WATERMARK` | `true`: the build's version ("0.7.5a (5c1a363)"), which the main menu shows small and faint in the bottom right corner, is shown there while playing too: handy for screenshots and bug reports. |
| `display.follow_camera` | `"long_waits"` | `HALO_FOLLOW_CAMERA` | In multiplayer, when a dead player's camera follows a living player from behind: a teammate in a team game, the killer (or the leader) in a game without teams. The death camera starts at the player's eyes and eases out to their body, looking at their killer while in sight (the right stick orbits it); it stays until they press A, LB or RB (Q and E, jump, or the mouse wheel, on the keyboard; from 3 seconds after death), or for 5 seconds of a long wait; it then cuts (fading in) to the player followed, behind them and turning with their aim, and cuts again when LB and RB switch who (gliding to a player near and in view), and a "FOLLOWING" line near the bottom says who; it returns to the player's own view on respawn. `"long_waits"`: only when the wait to respawn is long (`display.follow_camera_after`), the player is out of lives or odd man out, or the game type holds spawns until its next round; a short respawn keeps the original death camera. `"always"`: after every death. `"off"`: the original death camera only. Only what this machine shows changes, so it works in any host's game. Split screen: each player's own. |
| `display.follow_camera_after` | `5.0` | `HALO_FOLLOW_CAMERA_AFTER` | For `display.follow_camera`'s `"long_waits"`: how many seconds of the wait to respawn must be left for the camera to follow someone. |
| `display.powerup_timers` | `true` | `HALO_POWERUP_TIMERS` | `true`: a small line of the HUD's text near the top of the view shows the seconds left on the player's active camouflage, overshield and full spectrum vision while one is on ("CAMO 12   OVERSHIELD 41"). The overshield's time is what is left of it above full: it counts down only in multiplayer, where it drains, so in campaign it shows none. Split screen: each player's own. `false`: none, as the original game. |
| `display.loading_screen` | `true` | `HALO_LOADING_SCREEN` | Keep the original loading screen (the picture with the glow that crosses it) up for a while when a level loads, as loading from the Xbox's disc did; the port's loads are usually over before it shows. How long is set for each kind of game below; the default is no wait. Press A (Space or Enter on the keyboard) to skip the rest of the wait; a load that is still running finishes first. Also when the level is already loaded (a restart). Never for the main menu or a saved film. `false`: every level loads as fast as it can. |
| `display.loading_screen_campaign_seconds` | `0.0` | `HALO_LOADING_SCREEN_CAMPAIGN_SECONDS` | The least seconds the loading screen stays up when a campaign level loads on this machine alone, split screen co-op too, up to 30. A load that takes longer shows for as long as it takes. `0`: no wait. A value set in 0.8.0's `display.loading_screen_min_seconds` is moved to this setting the first time the game starts. |
| `display.loading_screen_multiplayer_seconds` | `0.0` | `HALO_LOADING_SCREEN_MULTIPLAYER_SECONDS` | The same for every other game: split screen multiplayer, system link, online and network co-op, on a machine that joins and on one that hosts and plays, up to 5: while the loading screen is held, the machine hears nothing from the network, and a host drops a machine it hears nothing from for 15 seconds. Machines already finish loading at their own times. Never on the dedicated server. `0`: no wait. |
| `display.scoreboard_team_layout` | `"teams"` | `HALO_SCOREBOARD_TEAM_LAYOUT` | How the multiplayer scoreboard (hold BACK, or tab) lists a team game's players. `"teams"`: a column for each team, red on the left and blue on the right. `"score"`: all the players in order of score. With more players than fit, the mouse wheel and Page Up / Page Down scroll the scoreboard. |
| `display.scoreboard_stats` | `false` | `HALO_SCOREBOARD_STATS` | Show kills and deaths on the full-screen multiplayer scoreboard, network co-op's included, where the kills are the enemies each player killed, as the host counts them. Choose Kills and Deaths in Video Setup under Multiplayer HUD. |
| `display.scoreboard_background` | `true` | `HALO_SCOREBOARD_BACKGROUND` | `true`: the multiplayer scoreboard (hold BACK, or tab) has a panel behind its text, for clearer text. |
| `display.scoreboard_platforms` | `"auto"` | `HALO_SCOREBOARD_PLATFORMS` | A small logo of each player's platform (Windows, macOS, Linux, Android, Steam Deck, Xbox and so on) before their name on a network game's scoreboard, for players whose client sends it over Delta Peer; other players (OpenCE, retail) get no logo. `"auto"`: shown with the Chupathingy menus only, since the Xbox and Gearbox menus stay close to the originals. `"on"`: with any menus. `"off"`: never. |
| `display.delta_profile` | `true` | `HALO_DELTA_PROFILE` | Delta Profile in the game: the DELTA row of Profiles (the Chupathingy menus) and button of Select Profile (the Gearbox menus), the "Delta:" line on a Halo profile, and Online Games' Start. `false` hides them all, and Start opens the profile's web page as before. Link Profile (RB in Online Games) stays. Refer to `docs/delta.md`, Delta Profile in the game. |
| `display.profile_names` | `true` | `HALO_PROFILE_NAMES` | On the scoreboard, the postgame report and the lobby, players who share their Delta profile (`network.share_profile`) show by the profile's name, in games on Delta. `false`: every player by their game name. OpenCE players, and what OpenCE players see, are unchanged. |
| `display.show_quit_players` | `true` | `HALO_SHOW_QUIT_PLAYERS` | `true`: players who quit stay on the multiplayer scoreboard (hold BACK, or tab) and the score in the corner, as in the original game. `false`: they are left off, and the players still in the game are ranked among themselves, as OpenCE does. Only what this machine draws changes. |
| `display.scoreboard_background_color` | `"16, 16, 16, 150"` | `HALO_SCOREBOARD_BACKGROUND_COLOR` | The colour of the scoreboard's panel: `"red, green, blue, alpha"`, each from `0` to `255`. Alpha `0` is see-through, `255` is solid. |
| `display.hud_style` | `"ae"` | `HALO_HUD_STYLE` | HUD STYLE, the first row of Settings > HUD. `"ae"`: the score strip under the view (scores, the clock, the gametype's own state), the AE panels in place of CE's ammo, grenade, shield and health panels and motion sensor, and Arena Evolved's look for the HUD elements it draws. `"classic"`: the HUD exactly as before (the clock in the corner, no score strip). Any other value reads as `"ae"`, the default for new and upgraded installs. This machine's display only: nothing goes over the network. |
| `display.campaign_hud` | `"game"` | `HALO_CAMPAIGN_HUD` | CAMPAIGN HUD (Settings > HUD, under CUSTOM HUD). `"game"`: the campaign and co-op draw the game's own HUD, as before. `"ae"`: with HUD STYLE AE (and CUSTOM HUD not HYBRID) they draw AE's HUD, without the score panel, the medal popups and the score strip (scoring itself keeps running; its end-of-level summary still shows). Firefight always draws the game's HUD. This machine's display only. |
| `display.match_clock` | `"both"` | `HALO_MATCH_CLOCK` | The match clock: in a multiplayer game, M:SS in the bottom right corner of each view, lined up with the motion sensor (as far from the right edge as the sensor is from the left, level with its range). The scoreboard (hold BACK, or tab) shows the time played and, with a time limit, the time left, whichever way the corner counts. `"down"`: the time left of the gametype's time limit; with no time limit, the time played. `"up"`: the time played. `"off"`: no clock. It shows game time, the same on each machine, and hides during PRE-GAME COUNTDOWN and after the game. On Halo 1: NHE's maps, their own clock (their scripts' minute, ten-second and second titles) is never drawn: this clock takes its place, laid out as on any map, and `"off"` shows no clock. Their Cortana callouts and beeps stay, and so does their 3-2-1 countdown at the start. Settings > HUD sets it. |
| `display.shotgun_power` | `true` | `HALO_SHOTGUN_POWER` | SHOTGUN AS POWER: the shotgun is a power item, with its row in the TIMERS power column (SHOTGUN, R/B SHOTGUN), TRAINING's waypoints and the callouts. `false`: a weapon as any other, none of those. Only this machine's timers (nothing is sent); a change applies from the next game. No Settings row: set it in `config.toml`. |
| `display.power_list` | `"clock"` | `HALO_POWER_LIST` | Where the gametype's TIMERS and TRAINING list the power items' next spawns. `"clock"`: a column stacked over the match clock in the bottom right corner (the soonest at the foot, a cap over the clock's digits; NAME and TIME aligned, the times flush right on the clock's right edge in tabular figures; at most four lines, the three soonest and `+N`; hidden while the view's scoreboard shows). `"top_left"`: with one view, the earlier single line in the top left corner, as before: it moves down under the performance overlay's line (`display.performance`, at the top left) where the two would meet, and under the ammo and grenades there, moving the HUD's messages down under it. Split-screen views always have the column. `"top_left"` is config-only for now (`config.toml` or `HALO_POWER_LIST`): Settings has no row for it. |
| `display.match_clock_labels` | `false` | `HALO_MATCH_CLOCK_LABELS` | `true`: a small heading in the HUD's blue over each line of the match clock in the corner: TIME LEFT over the time left (DOWN, or BOTH's clock, with a time limit), ELAPSED over the time played (UP, DOWN with no time limit, BOTH's smaller line). The power column stays a cap above the top line. CE's gametypes have no rounds or overtime on the clock, so there are no others. No Settings row yet: set it in `config.toml`. |
| `display.campaign_timer` | `false` | `HALO_CAMPAIGN_TIMER` | `true`: in the campaign, M:SS in the bottom right corner of each view (where the match clock is, lined up with the motion sensor): the time played on the level, as the Master Chief Collection's campaign timer. Game time, a tick at a time: it stops in the pause menu and while loading, and the cutscenes count (it is hidden while they play). A revert to a checkpoint does not take time back; a new level or the level started again starts it at 0:00; a saved game resumed from the main menu starts from that save's game time. Co-op views show the same time. Settings > HUD sets it (CAMPAIGN TIMER). |
| `display.hud_area` | `"full"` | `HALO_HUD_AREA` | Where the HUD is drawn on a screen wider than 16:9 or 4:3. `"full"`: out to the edges of the screen, as before. `"16:9"` or `"4:3"`: within a part of the screen of that shape, as tall as the screen, at its middle (with its own title-safe margin): the meters, the motion sensor, the ammo, the messages, the scoreboard, the postgame's screens and the score in the corner, the match clock and the power list, and the arrows of waypoints that are off screen. The view itself stays the full width, and the reticle, the scope and waypoints in sight stay where they are in the view. In split screen, the sides of views at the screen's edges move in and the sides where views meet stay; on a screen no wider than the area, nothing moves. Settings > HUD sets it. |
| `display.hud_safe_area` | `0` | `HALO_HUD_SAFE_AREA` | HUD SAFE AREA: the HUD pulled in from the screen's edges, 0 to 10 (percent of the screen's width at the sides and of its height at the top and bottom), for TVs that cut the picture and very wide screens. 0 is as before. Works with both HUD styles and with HUD AREA (the HUD keeps to what both leave). In split screen only the window's outer edges move; the edges where views meet stay. Menus and the view itself are untouched. Settings > HUD sets it. |
| `display.compact_hud` | `false` | `HALO_COMPACT_HUD` | `true`: with one player, the HUD is the game's split-screen HUD: the unit's split-screen meters, the weapons' elements for split screen, the smaller motion sensor (three quarters), and the messages in the smaller font, three at a time. The reticle and the scoreboard stay as they are. With two or more players, the HUD is always the split-screen HUD. Settings > HUD sets it. |
| `display.scoreboard_fade` | `"normal"` | `HALO_SCOREBOARD_FADE` | How fast the in-game scoreboard (hold BACK, or tab) fades in and out. `"instant"`: no fade. `"fast"`: a quarter of a second. `"normal"`: half a second, as in the original game. `"slow"`: one second. Settings > HUD sets it. |
| `display.spawn_heat` | `"mine"` | `HALO_SPAWN_HEAT` | The gametype's TRAINING spawn markers coloured by how likely each spawn is to be picked next, by CE's own rules (the game type's spawns, none with a vehicle on it, CTF's own team's, none within 2 units of an enemy and fewer within 5, up to ten times more near teammates; the pick is the highest rating times the square root of a random number, so the chance is worked out, never drawn). `"mine"`: where your player would spawn now, your own unit left out as if dead. `"enemy"`: where the other team would spawn (team games; without teams it is as `"mine"`). `"off"`: the plain green markers. The colour is the chance over the likeliest spawn's: cold blue-grey, green, yellow, hot orange-red (alpha 0.35 to 0.85); the one likeliest pulses; when the spawns that can be picked are near uniform (the least likely at least 80% as likely as the likeliest) they are all the scale's middle (green), none pulsing; markers and flashes fade as the camera comes within 4 units, to a fifth at 1.5 units and nearer (one underfoot stays faint); a spawn that can't be picked now is dark red with a cross; the other team's CTF spawns are faint in their colour. A player's real spawn flashes a ring for 1.5 s (team colour, white without teams) and debug.txt has `spawn: player N at spawn I (P was X%)`. Worked out five times a second on each machine from what it has (nothing is sent; the game's random numbers are untouched), for each view in split screen. Settings > Game Options sets it. |
| `display.waypoint_style` | `"both"` | `HALO_WAYPOINT_STYLE` | What the gametype's item waypoints (TIMERS with waypoints, TRAINING) show by their arrows. `"text"`: the item's name and the time to its spawn (`RED SNIPER 0:07`). `"icons"`: the item's picture, then the time in small text. `"both"`: the name and time, then the picture. A weapon's picture is the pickup prompt's (its HUD interface's messaging icon, a sprite of the map's own `hud_msg_icons`), read from the map being played with every index and size checked first; a weapon with none (a Custom Edition map, a mod) shows its text. The overshield's and the active camouflage's are Arena Evolved's own glyphs. Pictures take their label's colour; labels sharing a line stay text in `"both"`. WAYPOINTS on Settings > HUD sets it. This machine's display only. |
| `display.waypoint_size` | `70` | `HALO_WAYPOINT_SIZE` | The size of the item waypoints' labels (name, distance, timer and picture), in percent of the full size: 50 to 100, in steps of 5. In split screen the size is multiplied by the view's factor (0.85 for a half screen, 0.75 for a quarter); far items shrink gently (full size to 15 m, down to 75% at 60 m, never below). No label is drawn with capitals under 9 screen pixels high. The power list, the clock and the overlay keep their sizes. WAYPOINT SIZE on Settings > HUD sets it. This machine's display only. |
| `display.short_messages` | `false` | `HALO_SHORT_MESSAGES` | `true`: the killing spree messages read `Killing Spree!` and `Killing Spree! (N)` (Halo 1: NHE's short form), instead of the game's `You are on a killing spree!`. This machine's own text only; nothing is sent. Settings > HUD sets it. |
| `display.anisotropic_filtering` | `0` | `HALO_ANISOTROPIC_FILTERING` | OpenCE's, kept beside Arena Evolved's `display.anisotropic` (Settings' ANISOTROPIC FILTERING); the higher of the two filters. Textures seen at a grazing angle (floors, walls, terrain) are sampled along the angle from finer mip levels, so they stay sharp; the Xbox game asks for none. `0` or `1`: as on the Xbox. `2`, `4`, `8` or `16`: at most that many samples (at most the GPU's); `4` keeps most of `16`'s sharpness at less cost on slower GPUs. TEXTURE FILTERING in Video Setup > Graphics. It applies to the textures of the map that have mip levels and are filtered linearly (base, detail, bump and environment maps; lightmaps have no mip levels), not to what the game renders, such as the water's ripples. On Android and the web, only where the GPU has `GL_EXT_texture_filter_anisotropic`. |
| `display.latency_meter` | `false` | `HALO_LATENCY_METER` | `true`: in a network game, your round trip to the host in milliseconds at the top right of the screen, "Ping 45 ms" with four bars: green below 80 ms, yellow below 150, red from 150. The host shows "Max ping", its slowest player's. A player's machine that has heard nothing from the host for two seconds shows "Connection problem". The round trip includes each machine's wait for its next tick, so a LAN reads 15 to 35 ms. Not shown in the menus, after the game, in a co-op cutscene or when the host plays alone. The scoreboard's pings take the same colours, and show the round trips this machine times itself (the host: each player's; a player: their own), so they agree with the meter. Nothing more is sent. Only in config.toml, not in the menus. |
| `display.ping` | `"off"` | `HALO_PING` | In a network game, your ping to the host on the performance line (the host: MAX PING, its slowest client's), alone on it while `display.performance` is `"off"`: `"off"`, `"number"` or `"number_and_bars"` (four bars after it). One setting for the PC, not each player's. SETTINGS > HUD > OVERLAYS. An earlier version's performance-line ping and a profile's `display.latency_meter` carry over to it once. |
| `display.pause_change_teams` | `true` | `HALO_PAUSE_CHANGE_TEAMS` | In a team game, the pause menu's CHANGE TEAMS (Halo PC's, in every menu set): it asks the host to put you on the other team, and the chat says what came of it. Needs a Chupathingy host (docs/delta.md, Team changes). `false` hides it. |
| `display.pause_controls` | `true` | `HALO_PAUSE_CONTROLS` | The pause menu's CONTROLS, in the Xbox and Gearbox menus: the controller's buttons and the keyboard's keys (Controls above). `false` hides it. The Chupathingy menus have none: their SETTINGS opens Controls. |
| `display.server_messages` | `true` | `HALO_SERVER_MESSAGES` | `true`: a warning or notice from a Delta server is drawn as a banner over the game; `false` hides the banner. The message is written to `debug.txt` either way. Kicks and bans are not affected. |
| `display.server_message_text_color` | `""` | `HALO_SERVER_MESSAGE_TEXT_COLOR` | The banner's text colour, `"#RRGGBB"` or `"#RRGGBBAA"`. Empty, or a value that does not parse (logged once): the default, light for a notice and amber for a warning. Applies to both kinds. |
| `display.server_message_border_color` | `""` | `HALO_SERVER_MESSAGE_BORDER_COLOR` | The banner's outline colour, `"#RRGGBB"` or `"#RRGGBBAA"`. Empty, or a value that does not parse: the default, blue for a notice and amber for a warning. Applies to both kinds. |
| `display.server_message_background_color` | `""` | `HALO_SERVER_MESSAGE_BACKGROUND_COLOR` | The banner's background colour, `"#RRGGBB"` or `"#RRGGBBAA"`. Empty, or a value that does not parse: the default, dark blue. |
| `chat.enabled` | `false` | `HALO_CHAT` | ChupathingyCE's text chat with its players over Delta Peer, in a game whose host speaks it (OpenCE players are never sent a line). Arena Evolved's own text chat is OpenCE's (`controls.chat`, `controls.team_chat`, `display.text_chat`; refer to "Text chat"), which every machine has, so this is off by default; its keys (`controls.chat_all`, `controls.chat_team`, `controls.chat_log`) are empty. A server's own lines still show. |
| `chat.show` | `"all"` | `HALO_CHAT_SHOW` | Which players' lines show: `"all"`, `"team"` (your team's alone) or `"off"` (none; you can still talk). |
| `chat.filter` | `"mask"` | `HALO_CHAT_FILTER` | Blocked words in the lines you are shown: `"mask"` stars them out, `"hide"` leaves such a line out, `"show"` shows it as sent. The words are the blocked names list's (`server/blocked_names.txt`, built in) and your own (`chat.filter_file`). Nobody is told and nobody is kicked. |
| `chat.filter_file` | `"chat_filter.txt"` | `HALO_CHAT_FILTER_FILE` | Your own blocked words, a file in the save folder: a word a line (blocked anywhere in a word), or `whole <word>` (only as a whole word); `#` starts a comment. |
| `chat.streamer_mode` | `false` | `HALO_CHAT_STREAMER_MODE` | `true`: other players' names in chat show as their team (or "Player"), and blocked words are starred out even with `chat.filter = "show"`. |
| `chat.quick_messages` | `"Nice shot\|Need backup\|On my way\|Thanks\|Good game\|Sorry"` | `HALO_CHAT_QUICK_MESSAGES` | A controller's quick lines, separated by `\|`: D-pad up shows the next, D-pad down says it (to your team in a team game). Empty: none. |
| `display.shader_cache` | `true` | `HALO_SHADER_CACHE` | Windows and Linux: keep the GPU programs that the game links in `shader_cache/` in the save root, and load each from there the next time instead of linking it again, which stops the game for a frame on some drivers. `false`: link each program every time. Refer to "Files and folders". |
| `display.prepare_shaders` | `true` | `HALO_PREPARE_SHADERS` | Windows and Linux (OpenGL): make a map's shaders while its loading screen is up, so the game doesn't stop for a moment to make one the first time something new is drawn: a new area, a weapon, an effect. Each map has a list of what it draws: the stock maps' comes with the game (`port/assets/shaders/stock.keys`), and the game keeps every map's own list in `cache/shader_keys`, so a custom map's shaders are ready from its second load on. The loading screen waits up to 5 seconds for them, its glow showing how far they are; the GPU programs go through the shader cache (`display.shader_cache`) as a draw's do. What's left is made in play by an OpenGL driver that compiles in parallel (`GL_KHR_parallel_shader_compile`); other drivers make it at its first draw, as before. `false`: each shader is made when it is first drawn. From ChupathingyCE #1012 (Milenko), with OpenH1's first-frame pass (goatbutt, startupfoundry). |
| `display.stats_log` | `false` | `HALO_STATS_LOG` | `true`: a line a second in the log with the frame rate, the mode, the map, the renderer and the size of the 3D view (`STATS fps=120.2 mode=Slayer map=bloodgulch gpu="Adreno (TM) 735" res=1068x480`), so a graphics bug's report or two builds compared say which of them was running and at what frame rate. Nothing is drawn and nothing is sent. |
| `display.per_pixel_lighting` | `false` (0.7.8 to 0.8.0: `true` on computers; a config.toml of theirs keeps it) | `HALO_PER_PIXEL_LIGHTING` | `false`: the models (characters, weapons, vehicles, scenery) are lit at each vertex and the light is blended between them, as on the Xbox. The light across a curved surface then shows facets, and a point light that passes close lights only the vertices it reaches. `true`: the models are lit at each pixel by the same lights (the ambient light, two distant lights and two point lights), which changes their look. |
| `display.sharp_reflections` | `true` | `HALO_SHARP_REFLECTIONS` | Mirrors and active camouflage: their picture (the secondary target) is drawn at the 3D view's resolution. `false`: at half of it each way, as on the Xbox, which looks soft at modern resolutions and costs a little less. With two to four players, SPLIT SCREEN's GRAPHICS PERFORMANCE (and AUTO) plays `false`, QUALITY `true`. From OpenCE (Milenko, after FDervish's and MrBruh's work). |
| `display.structure_culling` | `31` | `HALO_STRUCTURE_CULLING` | Which tests skip the triangles of the level (its walls, floors and terrain) that the camera cannot see before they are drawn, as bits added together: `1`, triangles outside the view; `2`, groups of triangles that all face away from the camera; `4`, single triangles that face away; `8`, smaller groups, so that more of them are skipped whole; `16`, the rooms nearest the camera first. Each test is conservative: the picture is the same, with fewer triangles drawn. `0`: the original walk, which draws every triangle of each visible room. The console's `structure_culling <bits>` changes it until the game quits, and `debug_structure_culling true` shows what was skipped (red: outside the view, blue: facing away). |
| `display.shield_glow` | `false` (0.7.8 to 0.8.0: `true`, kept by a config.toml of theirs) | `HALO_SHIELD_GLOW` | `true`: as a unit's energy shield flares (hit, charging, falling), it lights what is around it and itself, as a plasma bolt does, in the shield shader's own color (a Spartan's gold, an Elite's blue), rising and falling with the flare seen on the body. An ordinary dynamic light of the game's, drawn with a light definition the map has (`shield_glow.c`). Up to 8 units near the camera. Video Setup's Extra Effects screen sets it. In a network game, the host's `network.shield_effects` decides, unless it is `players` (each player's own) or the game is co-op (always each player's own). |
| `display.shield_glow_intensity` | `default` | `HALO_SHIELD_GLOW_INTENSITY` | The shield glow's reach and brightness: `default`, or `light_show` (three times as far, and at full strength from a third of the flare: a light is no brighter than full). The units glowing are those near any local player's camera, so each of a split screen's views has the same. Video Setup's Extra Effects screen sets it. In a network game, the host's `network.shield_effects` decides, unless it is `players` (each player's own) or the game is co-op (always each player's own). |
| `display.overshield_effect` | `false` (0.7.8 to 0.8.0: `true`, kept by a config.toml of theirs) | `HALO_OVERSHIELD_EFFECT` | `true`: the overshield's flare rises up the body from the feet as it charges, with a soft edge (2 seconds, the charge's time from a full shield; 3 from a shield that was down; 2 from any other), then stays lit, whole, for as long as the overshield lasts, its energy moving at 30% of its speed, green above 200% shield and reddish-pink through 200%, at the shader's authored brightness, whatever shield color its player chose; the shield's own flares are not drawn over it, and its glow (`display.shield_glow`) rises and stays with it. With `display.viewmodel_shield` it comes up on the first-person arms as the rise reaches them. A hit on it plays what the projectile plays on an Elite's shield (its sound, sparks and light), when the map has that effect and it only shows and sounds. `false`: the overshield as the stock game draws it. Only this machine's drawing and sounds change (`overshield_effect.c`; the rise is a fade in the vertex shader, `d3d8_gl_set_height_fade`). Video Setup's Extra Effects screen sets it. In a network game, the host's `network.shield_effects` decides, unless it is `players` (each player's own) or the game is co-op (always each player's own). |
| `display.model_detail` | `"stock"` (0.7.8 to 0.8.0: `"native"` on computers; a config.toml of theirs keeps it) | `HALO_MODEL_DETAIL` | Which level of detail (of up to five) each model is drawn at. The game measures a model by its size in the lines of its 480-line screen, at any resolution, so at 1440 lines a model three times larger than the levels were made for is drawn as the Xbox drew it. `"stock"`: as on the Xbox. `"native"`: measured in the lines of the display (not supersampling's), so more detail is kept at a distance at high resolutions, and small far models that the Xbox left out are drawn. `"highest"`: measured as `"native"` for which models are drawn, and those drawn at their most detailed level. With either, a part that has no geometry at the level chosen draws its most detailed level below that has some, and a level made for a model's inside (one for a size over 1000 pixels, as the top level of a10's cryotubes) is drawn only while the camera is inside the model. Models whose map gives one level (the trees and rocks of b30) do not change. On Android, which draws 480 lines, `"native"` is `"stock"`. |
| `display.draw_distance` | `1024` | `HALO_DRAW_DISTANCE` | How far the camera draws, in world units (one is ten feet, so 1024 is about 3.1 km), from 256 to 4096: the camera's far clip distance, which the console's `rasterizer_far_clip_distance` also sets. Nothing past it is drawn (the level, objects, effects), and where no sky is in view the level's portals past it are not followed. It is a distance along the view, not a count of the level's triangles, though a longer one draws more of them. `1024`: as on the Xbox, which cuts off the far side of the largest Custom Edition maps (such as Hugeass and Extinction). Where a map's fog turns opaque nearer, the fog still ends the view there. Put in place as each map loads, before its scripts run, and in the frame it changes; the console's or a map's scripts' `rasterizer_far_clip_distance` lasts until then. Video Setup's GRAPHICS screen sets it (DRAW DISTANCE: Default 1024, Medium 2048, High 4096); another distance in `config.toml` is shown there by its number, as a choice of its own. |
| `display.reversed_depth` | `true` | `HALO_REVERSED_DEPTH` | Not on Android or in a browser. `true`: the depth buffers hold 32-bit floats, reversed (1 at the near plane, 0 at the far), so that depth is about as precise far away as near. With the Xbox's 24 bits and its near plane of 0.0625 world units, surfaces a few millimetres apart (the light strips on Blood Gulch's base, 0.0016 to 0.013 world units in front of their walls, with no depth bias) are run together past some tens of world units and flicker through each other, which the Xbox's 480 lines hid. The renderer turns the game's depth around (its tests, clears, depth range and polygon offsets), and the vertex programs take the reversed depth from their projection's rows (w's row less z's), not from w - z, which would lose the precision at a distance. A z bias (decals, and lights drawn on a model, such as the Pelican's) keeps the Xbox's 24-bit depth units, added by the vertex programs: a floating-point buffer's polygon offset measures its units by the depth itself, a hundredth of the Xbox's at ten world units, and those lights sank into the hull. With either setting, a z bias's slope term is taken across the game's 480-line pixels, as on the Xbox, not across the display's smaller ones. `false`: 24 bits, as the Xbox's. Read at start. |
| `display.color_depth` | `8` | `HALO_COLOR_DEPTH` | **Video Setup > Display > Color Depth** on Windows and Linux. Restart to apply. Choose `8` for Xbox colour depth or `10` for smoother gradients in SDR. 10-bit uses more video memory and bandwidth, especially with MSAA or SSAA. Texture depth stays the same. On Windows, check the output bit depth in Settings > System > Display > Advanced display. X11 needs a 30-bit screen. If the launch display only takes 8 bits, put the pointer on a 10-bit display before starting to open the game there. Otherwise the game falls back to 8 bits, as it does if the driver refuses the window. When the output depth is unknown (Wayland), the game tries 10 bits and the compositor handles conversion. On an 8-bit display the row stays available if 10-bit is saved or selected, so you can switch back. HDR's floating-point window takes precedence when enabled. |
| `display.bloom` | `"off"` | `HALO_BLOOM` | Graphics > Screen Effects > Bloom adds a glow around bright highlights. Choose Off, Default, Strong or Stronger. Strong adds 25% and Stronger adds 50% to the Default intensity in SDR and HDR. Bloom works independently of added lights. Older boolean settings still load. |
| `display.surface_bloom` | `false` | `HALO_SURFACE_BLOOM` | Graphics > Screen Effects > Surface Bloom adds a soft glow to sunlit surfaces marked as sand. It uses the selected Bloom strength and has no effect when Bloom is off. |
| `display.hdr` | `false` | `HALO_HDR` | `true`: the back buffer that the 3D view is drawn into holds half floats (`GL_RGBA16F`) in place of 8 bits a channel, so that the light the game adds up (blended lights, glows, fog, particles) is kept past white in place of being clipped. Before the HUD and the menus, a tone mapping pass brings it back into the display's range (`display.hdr_tone_mapping`). The HUD and the menus do not change. On Android, only with a GPU that draws into half floats (OpenGL ES 3.2, `GL_EXT_color_buffer_half_float` or `GL_EXT_color_buffer_float`); otherwise off, with a line in the log. A change applies from the next frame. HDR controls are temporarily hidden on all platforms. The first launch after upgrading turns off both `display.hdr` and `display.hdr_output`. Calibration values and later manual edits are preserved. Refer to "HDR" in "What operates". |
| `display.hdr_exposure` | `1.0` | `HALO_HDR_EXPOSURE` | With `display.hdr`, the light of the 3D view is multiplied by this before the tone mapping, from `0.25` to `4.0`. |
| `display.hdr_tone_mapping` | `"gt7"` | `HALO_HDR_TONE_MAPPING` | With `display.hdr`, the curve that brings the light into the display's range. `"gt7"`: Polyphony Digital's Gran Turismo 7 tone mapping (`port/third_party/gt7_tone_mapping`, MIT), in Rec.2020 at the light's brightness in nits: each channel along its curve to the display's peak, blended with that curve's brightness at the colour's own hue (ICtCp), whose chroma fades out as the light nears the peak, so that the brightest light goes to white, as on film and as the Xbox's 8 bits clipped it, in place of staying saturated. Without an HDR display, as GT7's SDR (white at 250 nits). `"neutral"`: the picture is as without HDR up to 80% of white, and the light past it rolls off to white in place of being clipped. `"aces"`: the ACES filmic curve (Narkowicz's fit), with more contrast and darker shadows. `"reinhard"`: the extended Reinhard curve on luminance, softer and darker. |
| `display.hdr_output` | `false` | `HALO_HDR_OUTPUT` | Not on Android or in a browser. With `display.hdr`, `true`: the window asks for floating-point pixels (scRGB). On a display that has HDR on (on Windows, "Use HDR"), the tone mapping then goes up to the display's headroom over SDR white, and the light past white is shown brighter than white. Without an HDR display the picture is as with `false`; if the driver has no such window, the game makes an 8-bit one. `display.hdr_paper_white` and `display.hdr_peak_brightness` set how bright white and the brightest light are. Read at start. With NVIDIA's driver on Windows, the NVIDIA Control Panel's "Vulkan/OpenGL present method" must be "Prefer layered on DXGI Swapchain": otherwise a fullscreen or borderless window turns black, then oversaturated. Experimental. |
| `display.hdr_paper_white` | `0` | `HALO_HDR_PAPER_WHITE` | Not on Android or in a browser. With `display.hdr_output` on an HDR display, how bright white is in nits, 80 to 1000: the HUD, the menus and the 3D view's white (scRGB's 1.0 is 80 nits). `203` is HDR television's reference white for SDR content (ITU-R BT.2408). `0`: Windows' "SDR content brightness", as SDL reports it. |
| `display.hdr_peak_brightness` | `0` | `HALO_HDR_PEAK_BRIGHTNESS` | Not on Android or in a browser. With `display.hdr_output` on an HDR display, the brightest the display shows in nits, 250 to 10000, which `display.hdr_tone_mapping` fits the brightest light to. `0`: what Windows reports, which its HDR Calibration app sets. |
| `audio.enabled` | `true` | `HALO_NO_AUDIO=1` sets `false` | `false`: no audio device. The sound continues without output. |
| `audio.volume` | `1.0` | `HALO_VOLUME` | The master volume. |
| `audio.music_volume` | `1.0` | `HALO_MUSIC_VOLUME` | The music's volume, of the master volume. |
| `audio.effects_volume` | `1.0` | `HALO_EFFECTS_VOLUME` | The volume of the other sounds (effects and speech), of the master volume. |
| `audio.dialogue_volume` | `1.0` | `HALO_DIALOGUE_VOLUME` | The volume of the characters' dialogue in the game (Cortana, the marines, the Chief), taken with the effects volume; not the players' voice chat. |
| `audio.mark_ping` | `true` | `HALO_MARK_PING` | `true`: a mark or call makes its short tone when you place it and when a teammate's is shown to you (the pitch tells the kind; its loudness follows the menus' sound volume). `false`: marks and calls are silent; the marker and its words are drawn as always. |
| `audio.buffer_frames` | `2048` on macOS, `512` elsewhere | `HALO_AUDIO_BUFFER_FRAMES` | The audio device's buffer, in sample frames at 48 kHz, from `64` to `8192`. Larger rides out stalls that would cut the sound out; smaller has less delay (512 is 11 ms, 2048 is 43 ms). |
| `audio.talking_timer` | `false` | `HALO_TALKING_TIMER` | Call the game clock aloud in multiplayer: the seconds left in each minute, a countdown from 10, and each minute as it turns, up to 30 minutes. |
| `audio.timer_volume` | `0.8` | `HALO_TIMER_VOLUME` | The volume of the talking timer's voice, of the master volume. `0.8` plays its clips at their recorded level; `1.0` is 25% louder. |
| `audio.channels` | `"stereo"` | `HALO_AUDIO_CHANNELS` | `"stereo"`, or `"5.1"` for surround sound as with Dolby Digital on the Xbox. `"auto"`: 5.1 if the sound device has 6 or more channels. Linux and Windows only. |
| `audio.hrtf` | `true` | `HALO_HRTF` | Measured Xbox directional filtering and ear delays for mono 3D voices on stereo headphones, speakers and 5.1. Enabled on every platform. `false` crossfades to panning; authored 2D music/UI remain dry in both modes. |
| `audio.reverb` | `true` | `HALO_REVERB` | `true`: the sounds of the world reverberate as the place the player is in does: the sound environments of the maps (a corridor, a cave, a large hall, outdoors) set the reverberation, as the I3DL2 reverb of the Xbox did. A sound behind a wall or a door is muffled in it too. `false`: no reverberation (sounds behind a wall are still muffled). |
| `audio.reverb_level` | `35` | `HALO_REVERB_LEVEL` | How loud and long the reverberation is, in percent of the Xbox's own level (0 to 100): the rooms' reflections, delays and each sound's send are unchanged; below 100 the reverberation is played quieter and each room's decay time is shortened to 0.4 + 0.6 x the level (35: 0.61 of it). REVERB LEVEL in SETTINGS > AUDIO > ADVANCED (XBOX, 75%, 50%, 35%, 25%). Read again when the settings change, so it can be set in a running game. |
| `audio.nhe_sound_filter` | `false` | `HALO_NHE_SOUND_FILTER` | `true`: this machine mutes the sounds Halo 1: NHE 1.0 took out of its maps, on any map: the plasma pistol's charging hum (`sound\sfx\weapons\plasma rifle\charge` and `startcharge`: it shares the plasma rifle's sounds) and the needler's shots (`sound\sfx\weapons\needler\fire`). The log says `nhe sound filter: muted <sound>` the first time each is muted. NHE SOUND FILTER on the gametype editor's NHE OPTIONS screen (a row of this machine's setting there: it is not saved in the gametype; OK writes it to config.toml). |
| `audio.resampling` | `"sinc"` | `HALO_AUDIO_RESAMPLING` | How the sounds, most of them recorded at 22 kHz, are brought to the output's 48 kHz. `"sinc"`: a windowed sinc low pass keeps each sound's band (flat to about 9 kHz for a 22 kHz sound) and nothing above it. `"linear"`: linear interpolation, as before OpenCE's build 130: the top of each sound's band is duller (-4 dB at 8 kHz) and images of the band reach up to 22 kHz, a brighter, grainier sound. |
| `capture.ffmpeg_path` | `""` | `HALO_FFMPEG` | The ffmpeg program for recordings: its path, or a name to look for on the `PATH`. Empty: `ffmpeg` next to the game, else on the `PATH`. Refer to "Screenshots and recordings". |
| `capture.record_fps` | `60` | `HALO_RECORD_FPS` | The frames a second of a recording, `60` or `30` (another value is `60`). |
| `capture.record_quality` | `"medium"` | `HALO_RECORD_QUALITY` | The quality and size of a recording: `"low"`, `"medium"` or `"high"` (H.264 at CRF 28, 23 or 18). |
| `capture.record_indicator` | `true` | `HALO_RECORD_INDICATOR` | `true`: a red dot at the top right while recording. It is never in the recording. |
| `capture.record_directory` | `""` | `HALO_RECORD_DIR` | The folder for recordings. Empty: `recordings/` next to `config.toml`. |
| `audio.resampler` | `"xbox"` | `HALO_AUDIO_RESAMPLER` | How the sounds are converted to the output's rate (48 kHz): `"xbox"` (the default since 0.9.0, as OpenCE) with the measured Xbox direct-path kernel; `"sinc"` with a band-limited low pass (Arena Evolved's default before 0.9.0), which keeps out the images above the sound's own rate; `"xbox"` with the measured Xbox direct-path kernel (the room send has its own Xbox kernel); `"linear"` between neighbouring samples, which lets some images through and sounds brighter for it. Audio Setup's SOUND PROCESSING screen sets it, with `audio.hrtf` and `audio.reverb`. |
| `audio.stereo_doppler` | `false` | `HALO_STEREO_DOPPLER` | `true`: a stereo sound placed in the world (an engine, a rocket in flight) rises in pitch as it comes towards the player and falls as it goes away, as the 3D sounds do. `false`: stereo sounds play at their own pitch, as the Xbox played them. |
| `audio.voice_chat` | `"push_to_talk"` | `HALO_VOICE_CHAT` | How you talk in voice chat: `"push_to_talk"` (while `controls.push_to_talk` is held; the microphone opens when you first press it), `"open_mic"` (when the microphone hears speech), or `"off"`. You hear the other players in every case. Refer to "Voice chat". |
| `audio.voice_volume` | `1.0` | `HALO_VOICE_VOLUME` | The volume of the voices of the other players, `0` to `2`. |
| `audio.output_device`, `audio.input_device` | `"default"` | `HALO_AUDIO_OUTPUT_DEVICE`, `HALO_AUDIO_INPUT_DEVICE` | The speakers and the microphone, by the name that Settings > Audio shows, or `"default"` for the device of the system. If the device is not found, the game uses the device of the system. Not on Android. |
| `input.mouse_sensitivity` | `1.0` | `HALO_MOUSE_SENSITIVITY` | The multiplier for the mouse aim. |
| `input.mouse_vertical_sensitivity` | `0.0` | `HALO_MOUSE_VERTICAL_SENSITIVITY` | The multiplier for the vertical mouse aim. `0`: the same as `input.mouse_sensitivity`. |
| `input.mouse_style` | `"mcc"` for a new install; a `config.toml` from before 0.7.8 keeps `"classic"` (written in it as a value at the first start) | `HALO_MOUSE_STYLE` | The way the mouse's sensitivity numbers work. `"classic"`: `input.mouse_sensitivity` and `input.mouse_vertical_sensitivity`, as above. `"mcc"`: Halo: The Master Chief Collection's number, `input.mouse_mcc_sensitivity`, the same for turning and for looking up and down (the vertical sensitivity is not read). The first time the style is `mcc` with no MCC value, it takes the classic multiplier x 5.6723 (one decimal, so 1.0 becomes 5.7). The Mouse screen of Settings has the rows. |
| `input.mouse_mcc_sensitivity` | `0.0` | `HALO_MOUSE_MCC_SENSITIVITY` | The MCC style's sensitivity, `0.1` to `10`: the view turns this / 45 degrees for each count of the mouse (1.0 is about 1% above CS:GO at sensitivity 1: 0.022 degrees a count). `0`: not set yet. |
| `input.mouse_zoom_scale` | `1.0` | `HALO_MOUSE_ZOOM_SCALE` | The MCC style's zoomed sensitivity scale, `0.1` to `2`: multiplies the mouse while a weapon is zoomed, on top of the weapon's own magnification. Not read in the classic style. |
| `input.mouse_vehicle_scale` | `1.0` | `HALO_MOUSE_VEHICLE_SCALE` | The MCC style's vehicle sensitivity scale, `0.1` to `2`: multiplies the mouse while seated in a vehicle (any seat: driver, gunner or passenger). Not read in the classic style. |
| `input.zoom_mode` | `"both"` | `HALO_ZOOM_MODE` | How the zoom action (a mouse button, a key or a controller button) works. `"toggle"`: each press steps the zoom level in, to the next level and out, as Halo does. `"hold"`: zoomed to the first level while it is held (no second level). `"both"`: a tap steps the level as toggle does; a hold zooms to the first level (or keeps the level it was zoomed to) and letting go zooms out. Anything that unzooms the weapon (a switch, a reload, a hit) ends the press. The ZOOM row of Settings > Game Options has it. |
| `input.adaptive_triggers` | `true` | `HALO_ADAPTIVE_TRIGGERS` | A PS5 DualSense's adaptive triggers: R2 a feel for each weapon and a kick at each shot (free while reloading, switching or empty), L2 light while zoomed. No other pad is touched. On Linux it needs write access to the pad's hidraw node (Steam's udev rules, or the download's `70-ae-dualsense.rules`). ADAPTIVE TRIGGERS on Settings > Gamepads sets it. |
| `input.trigger_strength` | `"normal"` | `HALO_TRIGGER_STRENGTH` | How strong a DualSense's trigger effects are: `"light"` (a hair trigger on both triggers: every hold or click becomes a tiny tick early in the pull with nothing after it, no zoom hold; kicks and buzzes at most 2, the motors at three quarters), `"normal"`, `"strong"` (holds, clicks, kicks and buzzes two steps up, a hold never over 6 and a click never over 7 so a full pull does not tire; the motors x1.4). L2's grenade is a hair trigger on every setting. TRIGGER STRENGTH on Settings > Gamepads. |
| `input.left_stick_deadzone` | `0` | `HALO_LEFT_STICK_DEADZONE` | Every controller's left stick's dead zone, a percent of its throw on each axis (how far it moves before the player does). `0`: the game's own, 9000 of 32767 (about 27%). The stick past it is the game's own curve (`fix_dead_zone`). LEFT STICK DEADZONE on Settings > Gamepads (DEFAULT, 5% to 40%). |
| `input.right_stick_deadzone` | `0` | `HALO_RIGHT_STICK_DEADZONE` | The same for the right stick (the view). RIGHT STICK DEADZONE on Settings > Gamepads. |
| `input.aim_control` | `"modern"` | `HALO_AIM_CONTROL` | `"classic"`: the controller's look as the game has it. `"modern"`: the modern gamepad look: the stick not squared and run through a smoother curve, a turn that speeds up while the stick is held all the way (3x sideways, 2x up and down), and the stick dead zones its own (an axial then a radial one; DEFAULT is 12 % on the right stick and 12.5 % on the left, a set value counts on both steps). The mouse is untouched; stick layouts DEFAULT and SOUTHPAW only. AIM CONTROL on Settings > Gamepads. |
| `input.look_acceleration` | `1` | `HALO_LOOK_ACCELERATION` | With `input.aim_control` `"modern"`: how fast that turn speeds up, 0 (off) or 1 to 10 (full speed after 1.64 s at 1, 1.15 s at 5, 0.84 s at 10). LOOK ACCELERATION on Settings > Gamepads, shown with MODERN. |
| `input.look_sensitivity_vertical` | `"same"` | `HALO_LOOK_SENSITIVITY_VERTICAL` | With `input.aim_control` `"modern"`: `"same"` follows LOOK SENSITIVITY, or `"1"` to `"10"` sets only the pitch rate on that scale. VERTICAL LOOK SENSITIVITY on Settings > Gamepads, shown with MODERN. |
| `input.look_radial_deadzone` | `"same"` | `HALO_LOOK_RADIAL_DEADZONE` | With `input.aim_control` `"modern"`: `"same"` uses RIGHT STICK DEADZONE for the radial step too, or `"0"` to `"20"` sets the radial step alone as a percent of the stick's throw. LOOK RADIAL DEAD ZONE on Settings > Gamepads, shown with MODERN. |
| `input.lightbar` | `"player_color"` | `HALO_LIGHTBAR` | A PS5 DualSense's lightbar and player lights: `"player_color"`, the lightbar in your colour (your team's in a team game; black armour shows a dim white) with the powerups' glows; `"shield"`, the lightbar your shield as the HUD's shield meter shows it (its colours from the HUD's own tag, dimmer as it drains, blinking when low, the empty colour when down, a white flash on the pop with COMBAT FEEDBACK ARENA EVOLVED, the overshield's layer colours, dark while dead); either way the player lights show your split-screen number; `"off"`, left alone. LIGHTBAR on Settings > Gamepads. |
| `input.zoom_reset` | `"first"` | `HALO_ZOOM_RESET` | Where a hold of the zoom action (`"hold"`, and the hold of `"both"`) starts: `"first"`, the weapon's first zoom level; `"last"`, the last level used on that weapon in hand, for each local player. While zoom is held the mouse wheel steps the level up and down (the weapon is not switched) and the flashlight button steps to the next level, then back to the first. In `"hold"` a tap and then a hold within the hold time starts at the second level. ZOOM RESET on Settings > Game Options sets it. |
| `input.zoom_hold_time` | `0.25` | `HALO_ZOOM_HOLD_TIME` | The most seconds a press lasts to be a tap in the `"both"` mode, 0.1 to 1: held longer, it is a hold. Not in the menus. |
| `input.wheel_zoom` | `true` for a new install; a `config.toml` from before 0.7.8 keeps `false` (written in it as a value at the first start) | `HALO_WHEEL_ZOOM` | WHEEL ZOOM (Settings > CONTROLS > MOUSE): with the keyboard and mouse, the mouse wheel zooms by itself while the weapon in hand zooms: up a level in (from unzoomed, the first), down a level out (the first to unzoomed), in any zoom mode. It then never switches weapons, even while reloading (the switch weapon key still does); with a weapon that does not zoom it switches weapons as before. Each player has their own. |
| `input.playstation_kernel_driver` | `false` | `HALO_PLAYSTATION_KERNEL_DRIVER` | Linux: `true` drives a PlayStation controller (DualSense, DualShock 4) through the kernel's driver of it (`hid-playstation` since Linux 5.12, `hid-sony`): its buttons, sticks, triggers and rumble, with no setup, but not its lightbar. `false`: SDL's own driver, which needs access to the controller's `/dev/hidraw` device, as Steam's udev rules give it (`steam-devices`, or Steam installed). Read at start-up. |
| `input.stick_vertical_sensitivity` | `0` | `HALO_STICK_VERTICAL_SENSITIVITY` | How fast the controller's right stick turns the view up and down, each profile its own (its `settings.toml`): `1` to `15`, 40 degrees a second and about 24.4 more a step (`10` is 260, the top of the Xbox's Look Sensitivity left and right; `15` about 382). `0`: the game's own, half of Look Sensitivity's turn. Settings > Gamepads > Vertical Sensitivity sets it (SAME is `0`). |
| `input.left_stick_dead_zone` | `-1` | `HALO_LEFT_STICK_DEAD_ZONE` | How far the controller's left stick moves before it moves the player, in percent of its travel (`0` to `50`). Lower for finer control, higher for a worn stick that drifts. `-1`: the game's own (9000 of 32767, about 27%). Not the touch controls' sticks, which have their own. Settings > Gamepads > Stick Dead Zones sets it. |
| `input.right_stick_dead_zone` | `-1` | `HALO_RIGHT_STICK_DEAD_ZONE` | The same for the right stick, which turns the view. |
| `input.invert_mouse` | `false` | `HALO_MOUSE_INVERT=1` sets `true` | `true`: the vertical mouse aim is inverted. |
| `input.keyboard_prompts` | `true` | `HALO_KEYBOARD_PROMPTS` | `true`: while the keyboard or mouse was used last (or no controller is connected), the menus' text names the bound key in brackets in place of a controller's button (ChupathingyCE's). The HUD's prompts are Arena Evolved's key prompts (keycaps), whatever this says. `false`: the menus always show the controller's buttons. |
| `input.ab_swap` | `"off"` | `HALO_AB_SWAP` | A Nintendo pad's A and B (and X and Y), per player: `"off"`, each button does what its label says, in the menus and the game; `"in_game"`, the game goes by an Xbox pad's places and the menus by labels; `"everywhere"`, the menus by places too. SETTINGS > CONTROLS > A/B SWAP. |
| `input.button_prompts` | `"auto"` | `HALO_BUTTON_PROMPTS` | The pictures of a pad's buttons in AE's menus, per player: `"auto"` (the pad's own family), `"xbox"`, `"playstation"`, `"nintendo"` or `"universal"`. SETTINGS > CONTROLS > BUTTON PROMPTS. |
| `input.mouse_aim_assist` | `false` | `HALO_MOUSE_AIM_ASSIST` | `true`: the magnetism of the controller also operates for the mouse. `false`: when the mouse moved after the right stick, the view is not slowed or dragged by a target. The autoaim of the bullets operates in both cases. |
| `controls.<action>` | (the table in "Controls") | `HALO_KEY_<ACTION>` | The keys and mouse buttons of an action, up to two, separated by a comma: `move_forward`, `move_backward`, `strafe_left`, `strafe_right`, `jump`, `crouch`, `fire`, `throw_grenade`, `melee`, `reload`, `zoom`, `switch_weapon`, `switch_grenade`, `action`, `flashlight`, `scoreboard`, `pause`, `screenshot`, `push_to_talk`, `chat`, `team_chat`, and with `system.dev_mode` `dev_camera` (F2), `dev_shoulder` (F3), `dev_free_camera` (F6), and the TEST RUN keys `test_pass` (F7), `test_fail` (F8), `test_note` (F4), `test_skip` (F5), `test_reload` (F1), `test_back` (Home), `test_hide_card` (End). Keys by their names on a US keyboard (`"W"`, `"Space"`, `"Left Ctrl"`, `"F1"`): a key is the one in that place on any keyboard, which Controls Setup shows by its own label (the US name on Android). Buttons: `"Mouse Left"`, `"Mouse Right"`, `"Mouse Middle"`, `"Mouse 4"`, `"Mouse 5"`, `"Wheel"` (either way), `"Wheel Up"`, `"Wheel Down"`. |
| `controls.controller_layout` | `""` | `HALO_CONTROLLER_LAYOUT` | The controller's Custom button layout, which Controller Buttons writes: `"action=button"` for each action, separated by commas (`jump`, `switch_grenade`, `action`, `switch_weapon`, `melee`, `flashlight`, `throw_grenade`, `fire`, `crouch`, `zoom`; `A`, `B`, `X`, `Y`, `LB`, `RB`, `LT`, `RT`, `LS`, `RS`, LB and RB being the Duke's White and Black). An action left out keeps its default button; no button is ever on two actions. Used by profiles whose button layout is Custom. Empty: the default layout. |
| `game.downloaded_maps` | `""` | `HALO_DOWNLOADED_MAPS` | Maps to play as downloaded maps, until the game downloads maps itself: their names as the game names them (`bloodgulch`, `hugeass@ce`), separated by commas, or `"*"` for all the maps. The scripts of a downloaded map cannot change the settings of the player or the games of other players. `debug.txt` names what the game refused. |
| `game.pack_menus` | `""` | `HALO_PACK_MENUS` | Play with an Xbox map pack's own menus, by the pack's folder name: `"cex"` loads `maps_cex/ui.map` (Halo CE+'s) in place of the game's `ui.map`, its multiplayer maps being the pack's (`<file>@cex`) and its scripts allowed to start the pack's own levels when the library knows the pack. Empty: the game's menus. Takes effect after a restart. Refer to "Xbox map packs" in the README. |
| `game.bomb_spawns` | `""` | `HALO_BOMB_SPAWNS` | Where a Bomb or Grifball game you host puts the bomb on a map: `"<map> <x> <y> [<z>]"` (the map as a playlist names it: `bloodgulch`, `timberland@ce`), entries separated by commas. The bomb rests on the first ground under the point (from a little over its height, when given). A map not named has the game's own spot: Blood Gulch's halfway between its teleporters' exits, any other map's halfway between the goals. Only the host's setting counts. |
| `game.bomb_open_pitch_speed` | `0` | `HALO_BOMB_OPEN_PITCH_SPEED` | Everyone's speed in a Grifball: Open Pitch game you host, in percent (50 to 200; the carrier's 115% on top stops at 200). `0`: the game type's own, 175. |
| `game.bomb_open_pitch_carrier_health`, `game.bomb_open_pitch_carrier_resistance` | `0`, `0` | `HALO_BOMB_OPEN_PITCH_CARRIER_HEALTH`, `HALO_BOMB_OPEN_PITCH_CARRIER_RESISTANCE` | The bomb carrier in a Grifball: Open Pitch game you host: health in percent of everyone's, damage resistance in percent. `0`: the game type's own, 400 each (the carrier lives through one melee blow, not two). |
| `game.bomb_open_pitch_carrier_shields` | `"none"` | `HALO_BOMB_OPEN_PITCH_CARRIER_SHIELDS` | The bomb carrier's shields in a Grifball: Open Pitch game you host: `"none"`, `"normal"` or `"overshield"`. |
| `game.bomb_open_pitch_fumble` | `true` | `HALO_BOMB_OPEN_PITCH_FUMBLE` | `true`: in a Grifball: Open Pitch game you host, a melee blow that doesn't kill the bomb carrier knocks the bomb out of their hands. |
| `game.console_log` | `"none"` | `HALO_CONSOLE_LOG` | What the console shows on the screen. `"none"`: only the asserts that stop the game. `"important"`: bans, players that the host drops for cheating, the reasons that the game refuses a command, and the asserts that stop the game. `"all"`: all the lines. The output of a command always shows. `debug.txt` gets all the lines. The developer console's own output is drawn only while the console is open (`terminal_render 2`, the default); `terminal_render 1` draws it all the time and `0` never. |
| `game.keep_parties_together` | `true` | `HALO_KEEP_PARTIES_TOGETHER` | As a host of a team game, the players of one split screen go on the same team: joining, SWITCH TEAM, AUTO TEAM BALANCE and SHUFFLE TEAMS move them together (each bot is a team's player of its own). `false`: each player is placed alone, as in Halo CE. The gametype's KEEP PARTIES TOGETHER (TEAMS, `ON` unless a gametype says `OFF`) turns it off for one gametype. In-game CHANGE TEAMS and the host's team moves stay per player. |
| `game.fall_damage` | `true` | `HALO_FALL_DAMAGE` | In the campaign: `true`, falls hurt players. `false`: landings never hurt, from any height (pits and the map's kill volumes still kill). Multiplayer uses the gametype's FALL DAMAGE (ARENA OPTIONS). Settings > Game Options sets it (CAMPAIGN FALL DAMAGE). |
| `game.dynamic_blood` | `false` | `HALO_DYNAMIC_BLOOD` | `true`: dynamic blood, on this machine only (nothing is sent). Most body hits that get past the shields throw the character's own blood splat onto the wall or slope behind them; blood landing on a steep surface runs down it in thin drips that slow, thin out and stop, branch and gather, pool where the surface turns level and drop from edges and undersides; blood lands on two-sided surfaces too (trees, fences). Uses the map's own blood decals and particles (`port/linux/game/ae_blood.c`). `false`: the game's own blood. Settings > Video sets it (DYNAMIC BLOOD). |
| `game.health` | `"classic"` | `HALO_HEALTH` | In the campaign, how players' health comes back. `"classic"`: only from health packs. `"reach"`: REACH timers: the shields recharge 6 seconds after the last hit and fill in 3 seconds; the health refills 4 seconds after the last damage that reached it (a hit that stays on the shields does not count), fast near empty and slower near full, up to the top of the third it is in (about 1.1, 1.5 and 2.6 seconds a third); a health pack fills the rest and also ends the shields' wait. `"halo2"` and `"halo3"` (the same: HALO 3 uses HALO 2's numbers): HALO 2 timers: the shields recharge 5 seconds after the last shield damage and fill in 2 seconds; the health refills in 5 seconds, starting 10 seconds after the last damage that reached it. Multiplayer uses the gametype's HEALTH (ARENA OPTIONS). Settings > Game Options sets it (CAMPAIGN HEALTH). |
| `game.announcer` | `"auto"` | `HALO_ANNOUNCER` | Who announces the game. `"auto"`: an MCC announcer read from the player's MCC installation when it has it, else the map's own. `"classic"`: the map's own announcer. A game folder of the MCC installation (one with `fmod/pc/english.fsb`): that game's announcer. `"pack:<folder>"`: the WAVs of `announcers/<folder>/` in the data root (ANNOUNCER lists each folder of `announcers/` by name, upper-cased). `HALO_ANNOUNCER_PACK=<folder>` still names a pack and comes first. An announcer speaks the medals and the game's events it has lines for; the rest stay the map's, and the item callouts stay `game.callout_voice`'s. An existing install is asked once (NEW SETTINGS). Settings > Audio sets it (ANNOUNCER). |
| `game.callouts` | `"items_clock"` | `HALO_CALLOUTS` | Spoken callouts in multiplayer, on this machine only, in `game.callout_voice`'s voice, as Halo 1: NHE's voice timer says them; the item calls only where the gametype's TIMERS show the items (HUD, HUD AND WAYPOINTS) or with TRAINING, the clock's in any gametype. `"items"`: each power item's call (rockets, sniper, shotgun, overshield, camo) 10 seconds before each of its spawns, from its real spawn time, after the pack's item beep: "rockets in ten" when the pack has the clip, else the name (a pack with no shotgun clips calls it "power weapons in ten" / "power weapons are up"); "five" to "one" before the rockets'; and "rockets are up" (and so on) at each spawn when the pack has the clip. `"items_clock"`: also NHE's talking timer, by game time: a beep on each minute and "N minutes" half a second later (1 to 30, then 1 again), beeps at :20, :30 and :40, "thirty seconds left" and "twenty seconds" half a second after the last two, "ten" at :50 and "nine" to "one" at :51 to :59. `"off"`: none. One call at a time, planned ahead from the clips' lengths, the items' calls first: an item alone is called on its second (its beep before it) and is up on its spawn's tick; items spawning together (a wave) start early enough to end by the 10-second mark (up to 6 seconds early, 8 for VERBOSE); the clock's "ten" gives way to an item's call due then ("nine" to "one" go on), a beep an item's call is on is left out, a number moved later is said only if it ends before the next, and the clock's words wait (the spawn's "is up", then the minute). `"items_countdown"`: the item calls and, in place of NHE's timer, a countdown of the time left of the gametype's time limit (and of a time left set by DEV MODE's `time` or a server's playlist): the minute's beep 5 minutes and 1 minute before the end and "five minutes" / "one minute" half a second later, the tick's beep 30 seconds before it and "thirty seconds left" half a second later, then "ten" to "one" on the last ten seconds; a mark at the game's start is not called (a 5-minute game has no "five minutes"), and there are none without a time limit or in Infection; it fits around the item calls as the clock does. `game.callout_detail` says how much a wave says. A call late anyway is dropped rather than said late. Silent on Halo 1: NHE's maps (their scripts talk), during the PRE-GAME COUNTDOWN, while paused and after the game; the clip playing then stops. Each call is logged in `debug.txt` with its game tick. Settings > Game Options sets it (CALLOUTS). |
| `game.callout_detail` | `"standard"` | `HALO_CALLOUT_DETAIL` | How much the callouts (`game.callouts`) say of the power items spawning together (a wave). `"minimal"`: one line a wave (an item alone its own "<item> in ten"; more "power weapons in ten", "power items in ten" or "weapons and power items in ten" by their kinds) and only the first item's "is up"; no beeps, no five to one before the rockets, and of the clock only the minutes and "thirty seconds left" (of the countdown its words, no beeps nor "ten" to "one"). `"standard"`: the item beep, an overshield and a camo as one line ("overshield and camo in ten" / "are up"), three items or more as the line of their kinds (and its "... are up" at the spawn), else each item's call, and each "is up". `"verbose"`: every item named, from the pack's clips ("rockets, sniper and overshield in ten": names, "and", "in ten"; the overshield and an OS/CAMO spot last, as their own "... in ten"), then each item's own "is up" in turn; a wave that can't be said so within 8 seconds is said as `"standard"`. Settings > Game Options sets it (CALLOUT DETAIL). |
| `game.callout_voice` | `"aurora"` | `HALO_CALLOUT_VOICE` | The callouts' voice: a folder of `voices/` in the data root (refer to "Files and folders"), or of the modded disc's `discs/<disc>/voices/`, read as a map starts. A disc's own `discs/<disc>/voices/<folder>/` clips come first (an unreadable one gives way to the `voices/` copy). With no such folder, the first folder of `voices/` by name speaks and the setting stays as it is. 16-bit PCM WAVs, mono or stereo, at any rate; a missing or unusable clip is skipped and logged with why. Every build ships the voices of `port/assets/voices/` (`aurora`, the default, `cori`, `corporal`, `helljumper`, `solace`; CC0 clips), copied beside the game as `voices/` (Android's APK does not carry it yet); a player's own import of Halo 1: NHE's clips (`nhe`) is optional. Settings > Game Options sets it (VOICE: the folders of `voices/` and of the mod's `voices/`). |
| `game.language` | `""` | `HALO_LANGUAGE` | The language of the menus: `ja`, `de`, `fr`, `es` or `it`. Empty: English. |
| `game.enhanced_animations` | `true` | `HALO_ENHANCED_ANIMATIONS` | `true`: the player bipeds' grenade throws keep their legs moving, blended by speed and direction (crouched throws stay crouched, throws in the air use the jump's legs), Warthog and Scorpion riders stay seated to throw and let go of the grips to throw and reload, and a player turns with the aim while throwing, as while meleeing. `false`: the original animations, which freeze the legs during a throw and stand a rider up. Only in config.toml, not in the menus. |
| `game.ragdoll_players` | `"none"` | `HALO_RAGDOLL_PLAYERS` | TESTING (0.8.1: off by default). How a player's body falls (the bots' too: they are players), in a campaign or a multiplayer game. `"none"`: the original death animations. `"spaghetti_western"`: a ragdoll from the moment it dies, instead of a death animation: pushed the way the killing blow came and hardest where it hit, its knees and elbows bending only their own way, its limbs settling on what is under them, and moved again by a blast. `"exaggerated"`: a weightier ragdoll from the moment it dies: the torso heavier than the limbs, the limbs thick enough to rest on edges and kept out of the torso and each other, joints that drag and twist little, and thrown further by blasts. `"modern"`: a ragdoll after a later game's: limp from the tick it dies, with no death animation, turned and popped up by the killing blow (a shot from behind tips it forward, from the front back, one to the legs sweeps them); the pelvis, spine, neck and clavicles one rigid piece, heavy legs and light arms, knees bending 80 degrees at most and elbows 70, hips swinging about 32 degrees and shoulders 60, the joints two or three times looser for the first 1.25 seconds; 1.3 times the gravity, almost no drag in the air, dry friction on the ground and in the joints, a small bounce off the ground, and blasts pushing it as the stock game pushes a body (seven tenths of that for the biggest, a rocket's). `"mixed"`: the original death animation plays as it does (its fall and its pose) until 70% of it has played, or until the body lies on the ground (or lands) after 0.4 seconds, then the body goes limp with modern's physics; later blasts push it three quarters as hard as modern's, and nothing turns it as it goes limp; a blast's kill goes limp at once, pushed as modern's. A cinematic keeps its scripted deaths. On a client (and in a game of one machine) the ragdoll moves the body itself; the host of a network game leaves its bodies as the stock game moves and poses them, which is what it sends its clients and what its shots hit, and only draws them as their ragdolls lie. Nothing sent changes: machines with other settings, or builds without ragdolls at the same network version, play together, each drawing bodies its own way, and a body can lie a little differently on each screen. Only in config.toml, not in the menus. From Content Evolved (thelinkin3000). |
| `game.ragdoll_ai` | `"none"` | `HALO_RAGDOLL_AI` | TESTING (0.8.1: off by default). How an AI's body falls (the campaign's and co-op's actors): the same choices as `game.ragdoll_players`. Only in config.toml, not in the menus. |
| `bots.count` | `0` | `HALO_BOTS` | Computer players (bots) in a local (split screen) game of any mode (Slayer, CTF, Oddball, King of the Hill, Race): `0` to `15` join its lobby with the players, as far as the game has room; in a LAN or internet game you host, up to `127` (`debug.network_bots`; off: up to 3, LAN only). `0`: none, as in the stock game. Changed during a local game (the pause menu's SETTINGS), it takes effect at once: bots join or leave the game in progress; so do a game's you host (`debug.network_bots`; off: in its next lobby). Refer to "Bots". |
| `debug.network_bots` | `true` | `HALO_NETWORK_BOTS` | The host's bots in network games: LAN and internet games it hosts take `bots.count` bots, up to 127. The first three take the host's free controllers; the rest sit on machines of the host's own with no connection (four each), which every machine, stock OpenCE and ChupathingyCE included, sees as a machine of four players; nothing that the machines send each other changes. Their names start "BOT ". The lobby keeps one player slot free for a joiner; at the start of a team game whose players are odd, one more bot takes it, so the teams are even. In the game in progress the bots fill the game up to `bots.count`, four at a time, on new machines of the host's own too (a game started before its lobby had them all fills up a few seconds in; the pause menu's SETTINGS > Game Options > BOTS goes to 31 there): a person joining a full game takes a bot's place (the larger team's bot leaves, so the teams stay even), and a bot comes back once a person leaves. `false`: 0.3.6's LAN bots (up to 3, not in internet games). halo.log has the bots' brain time a minute. |
| `bots.skill` | `"normal"` | `HALO_BOT_SKILL` | How well the bots play: `"recruit"`, `"easy"`, `"normal"`, `"heroic"`, `"elite"`, `"legendary"` or `"demon"` (the top level, the `"legendary"` of 0.3.4 and before): how soon they react, how far and how wide they see, how large their aim error is and how fast it settles, how fast they turn. |
| `bots.shooting_skill` | `"same"` | `HALO_BOT_SHOOTING_SKILL` | SHOOTING SKILL: the bots' aim, reactions, sight, grenades, blows and headshots at a level of their own (`"recruit"` .. `"demon"`), or `"same"` for `bots.skill`'s. |
| `bots.movement_skill` | `"same"` | `HALO_BOT_MOVEMENT_SKILL` | MOVEMENT SKILL: the bots' strafing, jumping, crouching, closing in and retreating at a level of their own (`"recruit"` .. `"demon"`), or `"same"` for `bots.skill`'s. |
| `bots.teams` | `"even"` | `HALO_BOT_TEAMS` | In a team game: `"even"` puts the bots on both teams, evening them with the players; `"against"` puts them all on the team the players are not on. |
| `bots.playfight` | `false` | `HALO_BOT_PLAYFIGHT` | PLAYFIGHT, as a training mode: the bots move, strafe and aim at you, but never shoot, throw a grenade or strike (aim practice). Takes effect at once. |
| `bots.routes` | `"auto"` | `HALO_BOT_ROUTES` | The bots' mini squads' LEFT and RIGHT routes: `"auto"` walks the side lanes found through the map's walkable surfaces between the bases (a map with none, such as one with no flags and no team starts, keeps the offset points); `"offset"`: the offset points only. Takes effect at once. The lanes are found once a map, a few hundred surfaces a tick as the first ticks of a game run. |
| `bots.vantage` | `true` | `HALO_BOT_VANTAGE` | Bots with a long precision weapon (a sniper rifle, a scoped rifle) or a rocket launcher hold the map's best overlooks for 30 to 60 seconds, found once a map (halo.log: `bots: vantage spot` and `bots: map plan`), at most a third of a team's bots at once (a half with long weapons), never two on one spot. A bot leaves at once when an enemy comes within 8 units, when it is hurt below half or shot from behind, low on ammunition, or given an order or an objective. Indoor maps with no good spot see no holds. `false`: the bots play as before. Takes effect at once. |
| `bots.calls` | `true` | `HALO_BOTS_CALLS` | Bots on a team with a player make the communication wheel's calls (an enemy seen, a power item, a flank, a place held, a ride, regroup) at moments they already act on: the same markers and sounds as a player's call, at most one a bot every 6 seconds and one a team every 2 seconds, never the same call twice at one place within 20 seconds, never where a player has the same call marked. The host's value decides. `false`: no bot calls. Takes effect at once. |
| `bots.high_ground` | `true` | `HALO_BOT_HIGH_GROUND` | Bots with nothing else to do (no order, objective, power item, vehicle or fight) hold one of those overlooks near them (within 25 units) with any weapon for 10 to 20 seconds, within the same third of a team, and fight from it as they fight anywhere instead of standing still. Needs `bots.vantage`. `false`: only the long and heavy weapons hold them. Takes effect at once. |
| `game.third_person` | `false` | `HALO_THIRD_PERSON` | On foot, the view over your shoulder instead of first person (`game/third_person.c`), where the game leaves it to the player: the campaign and co-op, and in multiplayer a game whose host allows it (`network.third_person`) or a mode that does (Floodfection's CAMERA set to PLAYERS' CHOICE). A mode may also force either view (Floodfection's CAMERA: FLOOD, the default, puts the infected over their shoulder and keeps the Spartans in first person). Shots, aim assist and the network stay the eye's: the view alone turns to the point the eye's line hits, so the screen's middle is where the shot goes. A scope's zoom is first person, a vehicle's seat keeps its own view. Settings > Gameplay > Third Person, or here. |
| `game.third_person_shoulder` | `"right"` | `HALO_THIRD_PERSON_SHOULDER` | Over which shoulder the third-person view looks: `"right"`, `"left"` or `"center"` (above the head). The view glides to the other side when it changes. |
| `game.third_person_distance` | `"normal"` | `HALO_THIRD_PERSON_DISTANCE` | How far back the third-person view is: `"near"`, `"normal"` or `"far"`. Walls bring it closer. |
| `game.campaign_progression` | `"default"` | `HALO_CAMPAIGN_PROGRESSION` | Settings > Gameplay's CAMPAIGN PROGRESSION. `"default"`: the campaign's levels open as they are reached (the first, those played, and the one after the last finished). `"all_unlocked"`: every one of the ten can be chosen from the level list (the original Xbox menus' too), whatever the profile has finished; the levels it has finished, and on which difficulties, are kept and shown as before. |
| `game.campaign_score` | `false` | `HALO_CAMPAIGN_SCORE` | Settings > Gameplay > Scoring's SCORING (and co-op's Server Setup > Co-op Options). `true`: the campaign is scored, as Halo 3's. A kill is worth its enemy's base points (by its kind and rank, or a Ghost's, Banshee's, Wraith's or Shade's) times its style (one shot one kill, headshot, melee, backsmack: a melee hit from behind) times the difficulty (easy 0.5, normal 1, heroic 2, legendary 4) times the skulls on (the Master Chief Collection's multipliers). Killing an ally or another player, dying, and Revert to Checkpoint take points. Going back to a checkpoint takes nothing from the score or the level's time, which counts on through it. When the level is won its points are multiplied by its time against the level's par time (the normal difficulty's, times 0.8 on easy, 1.3 on heroic and 1.8 on legendary, and 1.2 more in a daily challenge's run): x4 within half of it, x3 within 60%, x2 within 80%, x1 within it, x0.8 within half again, x0.5 past that. Every value is in `port/linux/game/campaign_score_values.json`; the build writes `campaign_score_values.c` from it (`tools/campaign_score_values.py`), so editing it and building is enough. The score (your own, or in a co-op game with TEAM scoring the team's), the time and the multiplier of each kill now (the difficulty's and the skulls') are a panel at the bottom right, as the Master Chief Collection's, its strip the time left before x0; the skulls' icons are drawn above it. The scoreboard (hold BACK, or tab) lists every player's score, in a single player's campaign too, and each multiplier, the time's bonus with them. In co-op (split screen or online) each player has a score of their own by default (`network.coop_score_type`), and each player of a split screen game gets their own summary card in turn. When a level is won, a summary (its time against par, kills, headshots, deaths, each player's score in co-op, and the best kinds of enemy) is shown over the level until A or B is pressed. In online co-op the host sends its scoring to the clients. |
| `game.campaign_medals` | `true` | `HALO_CAMPAIGN_MEDALS` | Settings > Gameplay > Scoring's MEDAL POPUPS: whether the medals just won are shown at the center left (up to ten, two rows of five). With `game.campaign_score` on, the campaign always gives Halo 3's and Halo: Reach's medals that its weapons, enemies and vehicles can earn: multi-kills (Double Kill to Killionaire), sprees (Killing Spree to Unfriggenbelievable; Shotgun, Sniper, Splatter and Stick sprees), Beat Down, Assassin, Headshot, Sniper Kill, Grenade Stick, Splatter, Incineration, Death from the Grave, Close Call, First Strike, Revenge, Avenger, Wheelman (an AI gunner's kill while you drive too) and Perfection (a level won without dying, with 15 kills). Each is worth points (`medals` in `port/linux/game/campaign_score_values.json`), and the last 12 are shown above the score whatever this setting is. Each profile keeps its records, every level's best score (after the time's multiplier; a co-op team's, or in a competitive game the player's own) and best time, in `campaign_records.txt` in its folder, beside its `blam.sav`; New Game's level details show the profile's (SCORE and TIME, PENDING before the level is won with the scoring on). |
| `game.score_hud_color` | `"default"` | `HALO_SCORE_HUD_COLOR` | Settings > Gameplay > Scoring's HUD COLOR: the color of the score panel at the bottom right, in the campaign and with `game.multiplayer_scoring` in multiplayer (its fill, edge, strip, small text and the medal history's box). `"default"`: the Master Chief Collection's blue. `"spartan"` (SPARTAN): your Spartan's, as others see it: a team game's team color (red or blue), a free for all's armor color, the campaign Spartan's own (its fixed green alone, each player's profile color in network co-op). `"custom"`: `game.score_hud_custom_color`, whatever the Spartan's. The summary's cards and the WINNING / LOSING / TIED colors stay as they are. |
| `game.forge_fine_move_step` | `0.1` | `HALO_FORGE_FINE_MOVE_STEP` | Forge's FINE TUNE > POSITION > STEP: how far an object's FINE TUNE page (its Object Settings' FINE TUNE button) moves it on X, Y or Z each step, in world units, 0.001 to 1. This machine's own, not the map's. |
| `game.forge_fine_rotate_step` | `0.5` | `HALO_FORGE_FINE_ROTATE_STEP` | Forge's FINE TUNE > ROTATION > STEP: how far an object's FINE TUNE page turns it on YAW, PITCH or ROLL each step, in degrees, 0.1 to 45. This machine's own, not the map's. |
| `game.score_hud_custom_color` | `"blue"` | `HALO_SCORE_HUD_CUSTOM_COLOR` | Settings > Gameplay > Scoring's CUSTOM COLOR, shown with HUD COLOR's CUSTOM: the score panel's color, a multiplayer armor color (`white`, `black`, `red`, `blue`, `gray`, `yellow`, `green`, `pink`, `purple`, `cyan`, `cobalt`, `orange`, `teal`, `sage`, `brown`, `tan`, `maroon`, `salmon`); `black` is drawn grey, to show on the panel's dark fill. |
| `game.randomizer` | `true` | `HALO_RANDOMIZER` | Settings > Gameplay > Randomizer. `true`: after the difficulty of one of the ten campaign levels, a screen opens the randomizer's pages (AI REPLACEMENT, AI WEAPONS, WEAPON PICKUPS, PLAYER LOADOUT), which set how that level's actors and weapons are swapped; each page's OK keeps what it shows, its Cancel goes back without it. The choice is kept for the later levels, and can be saved there as a named profile. A co-op game that is actually randomized is listed with `[RNDM MOD]` before its level's name, and a player whose build cannot run it is refused. A slayer game is not randomized. Tags the level does not have are copied from the other campaign maps' tags in `tag_pack/watanoge_randomizer.pack`, which the game writes from those maps at the main menu when this is turned on, or at start-up with it on, if the file is missing, stale or no longer matches the maps: a checklist over the menu shows it being written, with no prompt, about 500 MB, once (`tools/tag_pack.py` writes the same file; a `maps/watanoge_randomizer.pack` or `maps/randomizer.pack` of an earlier build is moved to it, not written again). Without it a randomized level copies nothing, and swaps among the tags it has (`TAG_INJECTION.md`). |
| `game.randomizer_enemies` | `true` | `HALO_RANDOMIZER_ENEMIES` | The randomizer screen. `true`: a squad's actors are taken from the pool. One with a command list, or in a conversation, stays the actor the level gave it. |
| `game.randomizer_allies` | `false` | `HALO_RANDOMIZER_ALLIES` | AI REPLACEMENT's ALLIES, on or off whatever `game.randomizer_enemies` is. `true`: the marines and crew who fight beside the player are swapped too (one a scene seats in a vehicle it has no animations for, such as The Silent Cartographer's Pelicans, rides there as the actor the level gave it, and becomes the swapped one once it is out, landed and on its feet, in a flash of the co-op teleport (a Flood form in a carrier's harmless burst); the same goes for any swapped enemy a scene seats, such as a Covenant dropship's). `false`: they stay the actors the level gave them. Either way a swapped actor fights for the side of the one it replaced. |
| `game.randomizer_ally_pool` | `"as_enemies"` | `HALO_RANDOMIZER_ALLY_POOL` | AI REPLACEMENT, with `game.randomizer_allies`. Which actors the allies may become: `"as_enemies"` (the choices of `game.randomizer_pool` and its rows, `game.randomizer_enemies` on or off; a setup saved before this has it, and a daily challenge always does), or a choice of `game.randomizer_pool`. |
| `game.randomizer_ally_type` | `"marine"` | `HALO_RANDOMIZER_ALLY_TYPE` | AI REPLACEMENT, when the ally pool is `"one"`: a choice of `game.randomizer_type`. |
| `game.randomizer_ally_custom_type` | `""` | `HALO_RANDOMIZER_ALLY_CUSTOM_TYPE` | AI REPLACEMENT, when the ally type is `"tag_injector"`: as `game.randomizer_custom_type`, for the allies. |
| `game.randomizer_ally_grunt_rank`, `_ally_elite_rank`, `_ally_jackal_rank`, `_ally_hunter_rank`, `_ally_flood_combat_rank` | `"any"` | `HALO_RANDOMIZER_ALLY_GRUNT_RANK` (and so on) | AI REPLACEMENT, when the ally pool is `"one"` and its type has ranks: as `game.randomizer_grunt_rank` and the rest. |
| `game.randomizer_pickups` | `true` | `HALO_RANDOMIZER_PICKUPS` | The randomizer screen. `true`: a weapon lying in the level is swapped for another. One a script names stays. |
| `game.randomizer_enemy_weapons` | `true` | `HALO_RANDOMIZER_ENEMY_WEAPONS` | The randomizer screen. `true`: the weapon an actor is given is swapped for another that actor can hold. |
| `game.randomizer_pool` | `"any"` | `HALO_RANDOMIZER_POOL` | The randomizer screen. Which actors a squad may become: `"any"`, `"covenant"`, `"flood"`, `"human"`, `"one"` (`game.randomizer_type`, whose row shows only then), or `"tag_injector"`: the Tag Injector profile's actor variants alone (with a profile played, `game.randomizer_tag_profile`; the screen passes over it otherwise, and a setting of it is taken as `"any"`). |
| `game.randomizer_type` | `"grunt"` | `HALO_RANDOMIZER_TYPE` | The randomizer screen, when the pool is `"one"`: `"grunt"`, `"elite"`, `"jackal"`, `"hunter"`, `"flood_combat"`, `"flood_carrier"`, `"marine"`, `"engineer"`, `"sentinel"`, or `"tag_injector"`: the Tag Injector profile's actor variants of the custom type `game.randomizer_custom_type`. |
| `game.randomizer_custom_type` | `""` | `HALO_RANDOMIZER_CUSTOM_TYPE` | The randomizer screen, when the one type is `"tag_injector"`: the custom type (a tag's `custom_type`, else the last part of its path) whose actor variants the pool is. Its row steps through the profile's. |
| `game.randomizer_grunt_rank`, `game.randomizer_elite_rank`, `game.randomizer_jackal_rank`, `game.randomizer_hunter_rank` | `"any"` | `HALO_RANDOMIZER_GRUNT_RANK` (and so on) | The randomizer screen, when the pool is `"one"` and its type has ranks: `"any"`, `"minor"`, `"major"`; grunts and elites `"specops"`, elites `"zealot"` (the gold commanders) and `"stealth"`. The row shows only for the type chosen. |
| `game.randomizer_flood_combat_rank` | `"any"` | `HALO_RANDOMIZER_FLOOD_COMBAT_RANK` | The randomizer screen, when the one type is `"flood_combat"`: `"any"`, `"human"` or `"elite"`. |
| `game.randomizer_pickup_pool` | `"any"` | `HALO_RANDOMIZER_PICKUP_POOL` | The randomizer screen, with `game.randomizer_pickups`. Which weapons a weapon lying in the level may become: `"any"` (the level's own and those its actors carry), `"covenant"`, `"human"`, `"precision"` (pistol, sniper rifle), `"automatic"` (assault rifle, plasma rifle, needler), `"power"` (shotgun, sniper rifle, rocket launcher, flamethrower) `"one"` (`game.randomizer_pickup_type`), or `"tag_injector"`: the Tag Injector profile's weapons alone (with a profile played). A weapon of the pool the level has not got is copied from another campaign level. |
| `game.randomizer_pickup_type` | `"pistol"` | `HALO_RANDOMIZER_PICKUP_TYPE` | The randomizer screen, when the pickup pool is `"one"`: `"pistol"`, `"assault_rifle"`, `"shotgun"`, `"sniper_rifle"`, `"rocket_launcher"`, `"flamethrower"` (with `game.randomizer_crazy_flamethrower`; the screen passes over it otherwise, and a setting of it is taken as `"pistol"`), `"plasma_pistol"`, `"plasma_rifle"`, `"needler"`, or `"tag_injector"`: the Tag Injector profile's weapons of the custom type `game.randomizer_pickup_custom`. |
| `game.randomizer_pickup_custom` | `""` | `HALO_RANDOMIZER_PICKUP_CUSTOM` | The randomizer screen, when the pickup type is `"tag_injector"`: the custom type of the Tag Injector profile's weapons a pickup may become. |
| `game.randomizer_weapon_pool` | `"any"` | `HALO_RANDOMIZER_WEAPON_POOL` | The randomizer screen, with `game.randomizer_enemy_weapons`. Which weapons an actor may be given, of those it has the animations to hold: the choices of `game.randomizer_pickup_pool`, `"power"` adding the fuel rod and the energy sword. An actor that can hold none of them keeps its own. |
| `game.randomizer_weapon_type` | `"plasma_rifle"` | `HALO_RANDOMIZER_WEAPON_TYPE` | The randomizer screen, when the enemy weapon pool is `"one"`: a choice of `game.randomizer_pickup_type`, `"fuel_rod"` or `"energy_sword"`. |
| `game.randomizer_weapon_custom` | `""` | `HALO_RANDOMIZER_WEAPON_CUSTOM` | The randomizer screen, when the enemy weapon type is `"tag_injector"`: the custom type of the Tag Injector profile's weapons an actor may be given. |
| `game.randomizer_extra_enemies` | `1` | `HALO_RANDOMIZER_EXTRA_ENEMIES` | The randomizer screen's EXTRA ENEMIES: each squad of the players' enemies a campaign level places is this many times as large (1, off, to 32), as co-op's static multiplier (`network.coop_enemies_multiplier`) makes them; a co-op game's extra enemies come on top of it. Played alone or as a co-op host, never in a daily challenge. |
| `game.randomizer_loadout` | `default` | `HALO_RANDOMIZER_LOADOUT` | The randomizer's PLAYER LOADOUT page: the weapons a player starts a campaign level with. `default`: the level's. `random`: two at random for each player, from the pickups' pool with `game.randomizer_pickups`, else the campaign's hand weapons and the Tag Injector profile's. `set`: `game.randomizer_loadout_primary` and `_secondary`. Played alone or as a co-op host (who gives only weapons the level has), never in a daily challenge. |
| `game.randomizer_loadout_primary` | `assault_rifle` | `HALO_RANDOMIZER_LOADOUT_PRIMARY` | PLAYER LOADOUT's PRIMARY, with `game.randomizer_loadout` `set`: a choice of `game.randomizer_pickup_type`, or a Tag Injector profile's weapon as the screen writes it. |
| `game.randomizer_loadout_secondary` | `pistol` | `HALO_RANDOMIZER_LOADOUT_SECONDARY` | PLAYER LOADOUT's SECONDARY: as `game.randomizer_loadout_primary`, or `none`. |
| `game.randomizer_vehicle_warthog` | `keep` | `HALO_RANDOMIZER_VEHICLE_WARTHOG` | The randomizer's VEHICLES page: what each Warthog of a campaign level becomes. `keep`: the level's. `random`: one of the Tag Injector profile's vehicles for each placement. Or one of the profile's vehicles, as the screen writes it. A script's named ones too (b30's Pelican-dropped Warthog): the script finds the new one by its name, and a seat it names that the new vehicle lacks is left empty. Played alone or as a co-op host (clients take the host's). |
| `game.randomizer_vehicle_scorpion` | `keep` | `HALO_RANDOMIZER_VEHICLE_SCORPION` | VEHICLES's SCORPION: as `game.randomizer_vehicle_warthog`, for each Scorpion. |
| `game.randomizer_crazy` | `false` | `HALO_RANDOMIZER_CRAZY` | Settings > Gameplay > Randomizer's GO CRAZY (not kept in a randomizer setup saved). `true`: the parts of it turned on below it, which its screen shows only then, and as many of the infection forms swapped as `game.randomizer_crazy_pods` says. Things might not go as smooth. `false`: none of them, and one infection form in three swapped. |
| `game.randomizer_crazy_weapons` | `true` | `HALO_RANDOMIZER_CRAZY_WEAPONS` | GO CRAZY's ANY NPC, ANY WEAPON, with `game.randomizer_crazy`. `true`: any NPC can hold any weapon, but might not know how to use it (one with no animations for a weapon holds it as a near weapon: a marine's plasma pistol as its pistol, an elite's shotgun as its plasma rifle; the player's never are). `false`: such an actor keeps its own weapon. |
| `game.randomizer_crazy_enemies` | `true` | `HALO_RANDOMIZER_CRAZY_ENEMIES` | GO CRAZY's ENGINEERS & SENTINELS, with `game.randomizer_crazy`. `true`: the unused NPCs (engineers, sentinels) join the enemy pools. |
| `game.randomizer_crazy_flamethrower` | `true` | `HALO_RANDOMIZER_CRAZY_FLAMETHROWER` | GO CRAZY's FLAMETHROWER, with `game.randomizer_crazy`. `true`: the multiplayer-only flamethrower can be chosen as a pool's one weapon type, and joins the weapon pools of more than one weapon. `false`: it is never given or placed (the randomizer screen passes over it). |
| `game.randomizer_crazy_pods` | `30` | `HALO_RANDOMIZER_CRAZY_PODS` | GO CRAZY's FLOOD PODS SWAPPED, with `game.randomizer_crazy`: how many of a squad's infection forms the enemy pool swaps for other actors, a percentage from 10 to 100 in tens. A squad's first is swapped, then the rest evenly (at 30, the 1st, 4th and 7th of each ten), its respawns counted too; those not swapped are not placed. Without GO CRAZY, one in three (the 1st, 4th, 7th...). An infection form the pool keeps an infection form is placed as it is. |
| `game.randomizer_tag_profile` | `""` | `HALO_RANDOMIZER_TAG_PROFILE` | The Tag Injector's profile the randomizer plays: its folder's name, or `""` for none. Chosen on the screen before the randomizer's, with `game.tag_injection` on and a profile. A campaign level played alone (not a network game, nor a challenge) is given its tags on, which join the pools their settings name, and the `"tag_injector"` pools and types (docs/tag_injector.md). |
| `game.randomizer_profile_1` to `_8` | `""` | `HALO_RANDOMIZER_PROFILE_1` (and so on) | The randomizer screen's saved setups (Save names one; Load's screen lists them): a name, then the settings of every page, separated by semicolons. Written by the screen. |
| `game.tag_injection` | `false` | `HALO_TAG_INJECTION` | Settings > Gameplay > Tag Injector's TAG INJECTION. `true`: the randomizer can add the tags of a profile to a campaign level (`game.randomizer_tag_profile`): weapons and actor variants taken out of Custom Edition maps, with every tag they name (docs/tag_injector.md). |
| `game.tag_injection_profile` | `""` | `HALO_TAG_INJECTION_PROFILE` | The Tag Injector's profile the menu's MAPS add tags to (the one opened last in TAG PROFILES, or made): its folder's name in the data root's `tag_injector` folder. Written by the menu. |
| `game.tag_injection_textures` | `"auto"` | `HALO_TAG_INJECTION_TEXTURES` | How large a profile's bitmaps are drawn in a level: `"full"` as they are, `"small"` from their mipmaps of 256 pixels at most, `"auto"` small where the texture cache is the Xbox's 22 MB (the web build's), else full. Bitmaps without mipmaps (a HUD's) are drawn as they are (docs/tag_injector.md). |
| `game.skulls` | `true` | `HALO_SKULLS` | Settings > Gameplay > Skulls, which also has RESET SKULL PROGRESS: pressed twice, it forgets the skulls found (`game.skulls_unlocked`), those chosen (`game.skulls_active`), ALL SKULLS and the answer to the skulls screen's question, which is asked again. `true`: after a campaign level's difficulty (and after the randomizer's screen, when that is on), a screen turns 22 of the Master Chief Collection's skulls on and off (`game.skulls_active`; not Acrophobia, whose flight the game's scenes do not expect); its help line describes the skull chosen. The skulls then apply to every campaign game, Continue and Load Game too, and a co-op client plays with the host's. Black Eye: a punch on an enemy gives back half the shield. Grunt Birthday Party: a grunt killed by a headshot throws up confetti (the maps' cloth scraps and sparks, coloured) and cheers (`port/assets/sounds/grunt_birthday_party.wav`, made a sound of the level's from one of the grunts' own). Grunt Funeral: a grunt's death is a plasma grenade's explosion. Iron: a solo death restarts the level, and a co-op death reverts everyone to the checkpoint. Malfunction: each new body, checkpoint revert or restart loses another of the shield, health, motion sensor, crosshair, ammunition or grenade displays (with Fog on, never the motion sensor, which Fog has off already). Mythic doubles the enemies' health and shields, Sputnik triples how far damage throws objects, Anger has the enemies fire 1.5 times as fast and pause half as long, Catch has them think of a grenade twice as often and throw four times as often, carrying and dropping them all, That's Just... Wrong doubles how far they see and hear, and Thunderstorm places each enemy that has a major rank as it. Outbreak, this port's own: a player's kill of an enemy (not an infection form, a carrier, or Flood it raised) lets loose, half the time, one to four Flood spores (rolled; one for each body within three frag grenades' reach, 7.5 world units, never the killed enemy's own, never a player's), in a harmless carrier's burst half the size. Each runs straight to its body and raises it where it lay, in a carrier's burst of particles with no blast or damage: an elite (or an elite combat form) as an elite combat form, a marine or a crewman as a human combat form, a grunt, a jackal or a hunter as a carrier, which lets its own infection forms loose when it dies. The raised Flood stand ready, in their idle pose. A spore pops when shot, or by itself after six seconds without raising one; 8 spores and 12 raised Flood at most at once. The raised Flood carry no skulls, let loose no spores and are not counted in the skulls' drop odds. The Flood is Two Betrayals' (`c40.map`), copied into the level as it loads from `tag_pack/watanoge_skulls.pack`, so Outbreak needs no randomizer. While the skulls screen's question is not answered yet (`game.skulls_unlock_mode` `""`: the first start, or after RESET SKULL PROGRESS), with SKULLS on or off (the daily challenge and a co-op host's skulls apply either way), the main menu writes `tag_pack/watanoge_skulls.pack` (with `tag_pack/watanoge_randomizer.pack`, behind the packs' checklist), then asks the question by itself, over the main menu, the settings screen or the daily challenge's screen shown, and goes back there once it is answered; skipped, it is asked before the skulls screen as before. With `game.daily_challenge` on, both packs are written at start-up whatever `game.randomizer` and `game.skulls` say, as the challenge's levels need them. In co-op the host lets the spores loose and raises the Flood, and every player sees them and the bursts. |
| `game.skulls_active` | `""` | `HALO_SKULLS_ACTIVE` | The skulls turned on, separated by commas: `anger`, `armistice`, `assassins`, `bandanna`, `black_eye`, `blind`, `boom`, `catch`, `confetti_party`, `efficient`, `envy`, `eye_patch`, `famine`, `floor_is_lava`, `fog`, `foreign`, `ghost`, `give_and_take`, `grunt_birthday_party`, `grunt_funeral`, `iron`, `johnny_ammo`, `leadhead`, `m_rating`, `malfunction`, `mythic`, `need_glasses`, `outbreak`, `pinata`, `protected`, `recession`, `rip_and_tear`, `scarab`, `sputnik`, `streaking`, `swarm`, `thats_just_wrong`, `thunderstorm`, `tough_luck`, `woe_is_me`. Of Halo 2 Anniversary's and Halo 3's: Envy, the flashlight button turns active camo on and off as it does the flashlight, its charge on the flashlight's meter: a full charge lasts 7 seconds on, and fills from empty in 20 off, a part used or filled as much; Assassins, every enemy cloaked; Streaking, the players' shields never recharge and drain over 40 seconds, each kill giving back a quarter; Swarm, the hunters' health and shields three times as much. The port's own: Confetti Party, Grunt Birthday Party's celebration for every enemy killed by a headshot; Protected, an enemy's shield doubled, and one with no shield given one of three quarters of its health, which takes the damage that model's materials would not (its hits flare blue, and it breaks as an elite's does); Give & Take (once Vampirism), health comes back only by hitting enemies (a little each hit; health packs are left), and a shot that hits no enemy within a second and a half takes a little shield, then health (never the last of it); Woe Is Me, every AI the player's enemy, the marines too (but no AI's at all during a cutscene, so the level's opening does not kill the player before it has the controls; every actor told again who is an enemy as each cutscene begins and ends); Armistice, the Covenant, the Flood and the sentinels at peace with each other, the marines still the player's allies; M Rating, the effects' blood particles five times over; Need Glasses?, every unit but the players cloaked, allies and vehicles too; Scarab, a player's human weapon (a vehicle gun too) fires a rocket each shot and a Covenant one a fuel rod (Wizard's rocket and Two Betrayals' fuel rod, copied in from `tag_pack/watanoge_skulls.pack`; in co-op the host takes a player's rocket or fuel rod hits as that weapon's); Rip & Tear, a player's triggers and grenades held (melee only), a punch twice as hard, and the shield recharging up to a full overshield; Efficient, a weapon an enemy drops has twice its spare ammunition (Famine's opposite: both, as it was); Floor Is Lava, a player standing on the level's floor burns, the shield in six seconds, then the body in twelve, to death (anything else stood on is safe; not in a cutscene); Johnny Ammo, a player's reload of a whole magazine throws away the rounds left in it (a shotgun's shell by shell keeps them); Leadhead, no headshot kills or bonuses. Written by the skulls screen. |
| `game.skulls_unlock_mode` | `""` | `HALO_SKULLS_UNLOCK_MODE` | Whether the skulls screen's question (how the skulls are had: ALL UNLOCKED, UNLOCK VIA GAMEPLAY, then whether a death loses them, or UNLOCK ON PICKUP) was answered, the first time it opened: `"play"`, after which `game.skulls_all_unlocked` says whether every skull is had or only those found (ALL UNLOCKED turns it on), and `game.skulls_instant_unlock` whether a skull picked up is unlocked at once (UNLOCK ON PICKUP turns it on, UNLOCK VIA GAMEPLAY off); `""`, not asked yet. An older build's `"all"` becomes `"play"` with ALL SKULLS on. In network co-op the host's settings decide: its enemies drop the host's locked skulls, by its SKULLS PER LEVEL and DROP CHANCE, and every player keeps a skull any of them picks up by the host's INSTANT UNLOCK and LOSE ON DEATH (one a player has already is only said); a player joining the level late gets none taken before. Such a game is a modded one (`port/linux/NETCODE.md`, "Modded games"). |
| `game.skulls_unlocked` | `""` | `HALO_SKULLS_UNLOCKED` | With `game.skulls_unlock_mode` `"play"`, the skulls found and kept, separated by commas. Grunt Birthday Party is always had. Written as levels are finished. Skulls to be found are dropped by the enemies that hold things (grunts, elites, jackals, combat forms) the players kill: the first one killed, then each one chance in as many as are left alive, with one more chance each for a headshot, a melee from behind, an instant kill (an enemy not hurt before), a group kill (one blow killing several) and running it over, up to one on Easy to four on Legendary a level (`game.skulls_drop_count`, and the odds by `game.skulls_drop_chance`); each drop is a skull not had yet, at random, and throws black and white confetti that floats up; the skull hums on the floor, is never picked up by walking over it, and the pick-up prompt names it ("IRON SKULL"): the action button takes it (not as a weapon), it chimes, is on for the rest of the level, and the HUD says to finish the level (without dying, with `game.skulls_lose_on_death`) to keep it (`port/assets/sounds/skull_sfx1` to `3`). The skull is Wizard's oddball, copied into each campaign level as it loads, from `tag_pack/watanoge_skulls.pack` (about 40 MB, with Outbreak's Flood and Scarab's fuel rod from `c40.map`), which the game writes at the main menu once the skulls are on and unlocked by playing, or Outbreak or Scarab is chosen (a `maps/watanoge_skulls.pack` or `maps/skulls.pack` of an earlier build is moved to it, not written again; until it is, the level copies none of it). |
| `game.skulls_all_unlocked` | `false` | `HALO_SKULLS_ALL_UNLOCKED` | Settings > Gameplay > Skulls' ALL SKULLS, shown with the skulls on once the skulls screen's question is answered (ALL UNLOCKED turns it on). `true`: every skull can be turned on, and none drop. `false`: those found (`game.skulls_unlocked`), which this leaves as they are, and the others dropped by enemies to be found. |
| `game.skulls_instant_unlock` | `false` | `HALO_SKULLS_INSTANT_UNLOCK` | Settings > Gameplay > Skulls' INSTANT UNLOCK, shown with ALL SKULLS off. `true`: a skull picked up is unlocked at once (and not turned on). `false`: it is on for the rest of the level, and unlocked once the level is finished (without dying, with `game.skulls_lose_on_death`). |
| `game.skulls_lose_on_death` | `true` | `HALO_SKULLS_LOSE_ON_DEATH` | Settings > Gameplay > Skulls' LOSE ON DEATH, shown with ALL SKULLS and INSTANT UNLOCK off; the skulls screen's second question (LOSE THEM ON DEATH or KEEP THEM) asks it after UNLOCK VIA GAMEPLAY. `true`: a player's death, a return to a checkpoint or a saved game loaded loses the skulls picked up and not yet unlocked, crossed out on the HUD, to drop again in another level. `false`: they stay on through deaths and checkpoints, and are unlocked once the level is finished. RESET SKULL PROGRESS puts it back on. |
| `game.skulls_drop_count` | `0` | `HALO_SKULLS_DROP_COUNT` | Settings > Gameplay > Skulls' SKULLS PER LEVEL, shown with ALL SKULLS off: how many of the locked skulls a campaign level's enemies drop, 1 to 8, or `0` (BY DIFFICULTY) for one on Easy to four on Legendary. The host's in co-op. |
| `game.skulls_drop_chance` | `100` | `HALO_SKULLS_DROP_CHANCE` | Settings > Gameplay > Skulls' DROP CHANCE, shown with ALL SKULLS off: a kill's odds of dropping a skull, a percentage of the usual (25, 50, 100, 200 or 400: 1/4X to 4X). The level's first skull still drops at the first kill. The host's in co-op. |
| `game.skulls_random_min` | `1` | `HALO_SKULLS_RANDOM_MIN` | The skulls screen's RANDOM: the fewest skulls it turns on, 0 to 40. |
| `game.skulls_random_max` | `5` | `HALO_SKULLS_RANDOM_MAX` | The skulls screen's RANDOM: the most skulls it turns on, 0 to 40. ROLL turns on a number of the skulls had between the two (the fewer of them first), each at random, and the rest off. |
| `game.terminal_output` | `"menus"` | `HALO_TERMINAL_OUTPUT` | The game's messages at the bottom left of the screen ("Shaders preloaded.", what the console's commands print). `"none"`: never. `"menus"`: in the main menu, not in a campaign or a multiplayer game. `"always"`: everywhere, as the original game. While the console is open they are shown. Settings > Gameplay, or here. |
| `game.ragdoll` | `"none"` | `HALO_RAGDOLL` | The older ragdoll setting. When `game.ragdoll_players` or `game.ragdoll_ai` is not in the file, that one takes this value. A file from before the two settings has this, and both start as it; a new file has `"none"`, so both stay off. Once each has its own line, this is not read. |
| `game.downloaded_maps` | `""` | `HALO_DOWNLOADED_MAPS` | Maps to play as downloaded maps, besides the maps that map sharing downloaded (it names them in `downloaded_maps.txt` in `custom_maps`): their names (`bloodgulch`, `hugeass`), separated by commas, or `"*"` for all the maps. The scripts of a downloaded map cannot change the settings of the player or the games of other players. `debug.txt` names what the game refused. |
| `game.maps.path` | `""` | `HALO_MAPS_PATH` | The folder that the game reads its maps from. Empty: the `maps` folder in the data folder. A relative path is in the data folder. The game reads it once, at the start. The game unpacks a disc image only into the `maps` folder in the data folder, so the folder that this setting names must already hold the maps (on Android, "Use another folder" on the launcher screen sets this setting, and unpacks the disc image into that folder). On the Switch, a folder that is missing or has no `ui.map` stops the game at the start with an error. |
| `game.custom_maps.path` | `""` | `HALO_CUSTOM_MAPS_PATH` | The folder that the game reads Custom Edition maps from, and that map sharing downloads maps into. Empty: the `custom_maps` folder in the data folder. A relative path is in the data folder. The game reads it once, at the start. On the Switch, a folder that is missing gets a warning at the start. |
| `game.mods.path` | `""` | `HALO_MODS_PATH` | The folder that the game reads the mods from, and that the IMPORT of the Mods menu on Android puts mods into. Empty: the `mods` folder in the data folder. A relative path is in the data folder. |
| `game.unlock_all_levels` | `false` | `HALO_UNLOCK_ALL_LEVELS` | `true`: a profile created afterward starts with all the campaign levels finished on all the difficulties. `false`: a new profile starts at The Pillar of Autumn, and each level opens when you finish the level before it, as on the Xbox. Existing profiles keep their progress. To start a profile over, type `profile_reset_campaign` in the console. |
| `bots.count` | `0` | `HALO_BOTS` | Computer players (bots) in a game hosted here, local (split screen), system link or a private internet game: `0` to `127` (the most players a game holds but the host) join its lobby with the players, as far as the game has room. Not in public internet games. `0`: none, as in the stock game. BOTS in Create Game > LOCAL's Server Setup writes it (and `bots.skill`, `bots.teams`). Refer to "Bots". |
| `bots.skill` | `"distributed"` | `HALO_BOT_SKILL` | How well the bots play: `"distributed"` (each bot its own level, on a curve, the same on both teams), or `"recruit"`, `"easy"`, `"normal"`, `"heroic"`, `"veteran"` or `"legendary"` for all of them: how soon they react, how far and how wide they see, how large their aim error is and how fast it settles, how fast they turn, how they fight, how often they aim at the head and the feet, and how hurt they are before they go for a health pack. `"easy"`, `"normal"`, `"heroic"` and `"legendary"` keep their numbers; `"recruit"` is below `"easy"`, and `"veteran"` halfway from `"heroic"` to `"legendary"`. Refer to "Bots". |
| `bots.kind` | `"birchwood"` | `HALO_BOT_KIND` | The kind of bot added from now on: `"birchwood"`, the bots as they were, or `"provinggrounds"`, a second kind with hidden personalities that also plays Oddball and Race. Each bot keeps the kind it joined as, so one game can hold both. Refer to "Bots". |
| `bots.teams` | `"even"` | `HALO_BOT_TEAMS` | In a team game: `"even"` puts the bots on both teams, evening them with the players; `"against"` puts them all on the team the players are not on. |
| `game.start_with_one_player` | `false` | `HALO_START_WITH_ONE_PLAYER` | A system link, internet or split screen game you host can start with you alone: press START GAME in the lobby. Others can join it in progress. `false` waits for a second machine (split screen: a second player), as on the Xbox. Network Setup's Start With One Player sets it. |
| `paths.data` | `""` | `HALO_DATA_ROOT` | The data root. Refer to "Start the game". |
| `paths.saves` | `""` | `HALO_SAVE_ROOT` | The save root. Refer to "Files and folders". |
| `paths.logs` | `""` | `HALO_LOG_ROOT` | The logs folder (`debug.txt`, `halo.log`, `crashes/`). Empty: the data root itself (Arena Evolved). Refer to "Files and folders". |
| `paths.cache` | `""` | `HALO_CACHE_ROOT` | The cache folder. Empty: `cache/` in the save root. |
| `paths.custom_maps` | `""` | `HALO_CUSTOM_MAPS_ROOT` | The `custom_maps` folder (Custom Edition maps, with their `bitmaps.map`, `sounds.map` and `loc.map`). Empty: the one in the data root. |
| `paths.mcc_maps` | `""` | `HALO_MCC_MAPS_ROOT` | The folder for local MCC maps, packages, shared resources and downloads. Leave empty for `mcc_maps` in the data root. |
| `paths.custom_edition` | `""` | `HALO_CUSTOM_EDITION_ROOT` | The Halo Custom Edition installation containing `maps`. OpenCE checks it after `custom_maps`. An explicit path overrides discovery, even when discovery is off. |
| `game.custom_edition_discovery` | `true` | `HALO_CUSTOM_EDITION_DISCOVERY` | On Windows and Linux, find Halo Custom Edition when `paths.custom_edition` is empty and `game.custom_edition` is on. If absent, use MCC's Custom Edition resources. Off for older configuration files. Restart after changing it. |
| `game.mcc_campaigns` | `true` | `HALO_MCC_CAMPAIGNS` | Use explicit MCC campaign metadata for discovery, mission titles, authored ordering and progression. In co-op only the host chooses the next mission. Reopen the map list after changing this. |
| `game.mcc_collections` | `true` | `HALO_MCC_COLLECTIONS` | Group MCC packages by the bundled Workshop collection list, including imported packages identified by a sidecar. Reopen the map list after changing this. |
| `game.workshop_maps` | `true` | `HALO_WORKSHOP_MAPS` | Discover installed Halo CE Steam Workshop maps on desktop. Local MCC packages take precedence. Android and web use local packages. |
| `paths.steam` | `""` | `HALO_STEAM_ROOT` | A Steam folder or library to check first for MCC resources and subscribed Halo CE Workshop items. Automatic discovery also checks Windows registry installations, Linux's `STEAM_COMPAT_CLIENT_INSTALL_PATH`, `$XDG_DATA_HOME/Steam` and home-folder locations, and their library lists. Leave empty for automatic discovery alone. |
| `network.address` | `""` | `HALO_NET_ADDRESS` | The IPv4 address of this machine for system link. Refer to "Play on one computer". |
| `network.broadcast` | `""` | `HALO_NET_BROADCAST` | IPv4 addresses, with commas between them, that get the broadcasts of the game. Empty: 255.255.255.255 and each local network's broadcast address (so a LAN game is seen with a VPN on). |
| `network.online` | `true` | `HALO_NET_ONLINE` | `true`: internet play. `false`: system link on the local network only. |
| `network.join_from_clipboard` | `"never"` | `HALO_NET_JOIN_FROM_CLIPBOARD` | An invite link on the clipboard when the game comes to the front: `"ask"` asks over the menus whether to join its game (with its name and map when the game list knows them; No is kept for that invite), `"always"` joins it, `"never"` leaves it. `true` and `false`, from older versions, mean `"always"` and `"never"`. Network Settings in the Chupathingy and Gearbox menus. |
| `network.copy_to_clipboard` | `false` | `HALO_NET_COPY_TO_CLIPBOARD` | `true`: when this copy starts to host a game, its invite link goes on the clipboard. `false`: the game leaves the clipboard alone; the link is in the log, and INVITE LINK in the Gearbox menus' Server Settings copies it. Network Settings in the Chupathingy and Gearbox menus. |
| `network.map_downloads` | `"ask"` | `HALO_NET_MAP_DOWNLOADS` | A Custom Edition map a game you join needs and you don't have, from the community map repositories (maps.halonet.net and its mirrors, as Chimera downloads from them). `"ask"`: the Online Games screen offers to download it (Yes, No, Don't ask again, which writes `"always"` or `"never"` here). `"always"`: downloaded without asking. `"never"`: the game only says which map is missing. Network Settings in the PC menus. The map is checked before it goes in `maps_ce`: refer to "Halo PC maps" in the [README](../../README.md). Not on the dedicated server. |
| `network.tunnel_port` | `0` | `HALO_NET_TUNNEL_PORT` | The UDP port for internet play. `0`: the game selects a port. Refer to "Internet play". |
| `network.ipv6` | `false` | `HALO_NET_IPV6` | `true`: internet play also connects over IPv6 when the computer has a global IPv6 address; both machines need it on (SETTINGS > ONLINE > ADVANCED > IPV6). `false` (Arena Evolved's default): IPv4 only, so in games you host a player banned over IPv4 cannot come back over IPv6. Refer to "Internet play", "Connection". |
| `network.allow_upnp` | `true` | `HALO_NET_ALLOW_UPNP` | `true`: internet play can ask the router to forward its port (UPnP). `false`: the game does not ask. Refer to "Internet play". |
| `network.protocol` | `"auto"` | `HALO_NET_PROTOCOL` | Delta Peer, the messages between ChupathingyCE machines beside OpenCE's protocol (UDP port 5160; `docs/delta.md`). `"auto"`: Delta with the machines that speak it, plain OpenCE with the others. `"opence"`: Delta off. `"delta"`: as `"auto"` for now. |
| `network.chat` | `"on"` | `HALO_NET_CHAT` | Text chat in the games this copy hosts: `"on"`, `"team"` (team lines alone) or `"off"`. |
| `network.team_change` | `"balanced"` | `HALO_NET_TEAM_CHANGE` | In the team games this copy hosts, whether players may change teams during the game: `"balanced"` (only while neither team ends up more than `network.team_change_margin` players bigger), `"allow"` or `"off"`. A player changes at most every 10 seconds and never leaves a team empty; they respawn on the new team with no death or penalty counted. |
| `network.team_change_margin` | `1` | `HALO_NET_TEAM_CHANGE_MARGIN` | With `"balanced"`, the most players one team may have over the other after a change (0 to 16). |
| `network.chat_legacy` | `true` | `HALO_NET_CHAT_LEGACY` | In the games this copy hosts, OpenCE players chat too, over their own text chat, which the host bridges to Delta chat (`docs/delta.md`, Chat): they see every line and theirs reach everyone, under the same rules. Follows `network.chat` (off there is off for them too). `false`: OpenCE players get no chat here. |
| `network.chat_filter` | `true` | `HALO_NET_CHAT_FILTER` | In the games this copy hosts, a line with a blocked word (the blocked names list's) is not passed on, and its sender is told. Nobody is kicked. |
| `network.share_profile` | `false` | `HALO_NET_SHARE_PROFILE` | `true`: the other ChupathingyCE players of a game see this copy's player ID (its game list profile), over Delta. |
| `network.platform_limits` | `"on"` | `HALO_NET_PLATFORM_LIMITS` | `"on"`: Delta hosts keep a game to the players this platform takes (an original Xbox: 16). `"off"`: this machine joins games of any size. |
| `network.host_platform_limits` | `true` | `HALO_NET_HOST_PLATFORM_LIMITS` | `true`: a game this machine hosts keeps to the players its Delta machines' platforms take. `false`: their limits are ignored, for testing. |
| `network.advertise_version` | `0` | `HALO_NET_ADVERTISE_VERSION` | When you host: the network version your game says it is of. `0`: this build's. Builds from before this setting join only a host of their own version: an older version this build plays with (`43`) lets that version's players join, and turns away those of this version. This build and later ones join either. On an MCC map the game says `44` at least. |
| `debug.net_join_version` | `0` | `HALO_NET_JOIN_VERSION` | Testing: the network version a join request says. `0`: the host's, when it is older and this build plays with it, else this build's. |
| `network.ipv6` | `false` | `HALO_NET_IPV6` | `true`: internet play also connects over IPv6 when the computer has a global IPv6 address; both machines need it on (SETTINGS > ONLINE > ADVANCED > IPV6). `false` (Arena Evolved's default): IPv4 only, so in games you host a player banned over IPv4 cannot come back over IPv6. Refer to "Internet play", "Connection". |
| `network.public_lobby` | `true` | `HALO_NET_PUBLIC_LOBBY` | `true`: the server browser. Public games are listed, and Join Game > Server Browser shows them. `false`: no games are listed or shown. Refer to "Server browser". |
| `network.ping_games` | `false` (Arena Evolved's opt-in, as `network.browser_pings`) | `HALO_NET_PING_GAMES` | `true`: Online Games pings the listed games whose hosts answer pings, before joining (the host sees your public address, as when you join). `false`: no pings; only the estimated ones (`~85`). Refer to docs/delta.md, "Pings before joining". |
| `network.host_public` | `true` | `HALO_NET_HOST_PUBLIC` | `true`: a new game of Create Game > Internet starts as PUBLIC. `false`: it starts as PRIVATE. LISTING in Server Setup changes it for each game. Refer to "Server browser". |
| `network.coop_friendly_fire` | `"on"` | `HALO_NET_COOP_FRIENDLY_FIRE` | Whether the players of an online co-op game hurt each other: `"off"`, `"on"`, `"shields_only"` or `"explosives_only"`. FRIENDLY FIRE in co-op's Server Setup > Co-op Options writes its choice here. Their AI allies they hurt as `network.coop_ally_friendly_fire` says. |
| `network.coop_ally_friendly_fire` | `true` | `HALO_NET_COOP_ALLY_FRIENDLY_FIRE` | Whether the players of an online co-op game hurt their AI allies (the Marines, Captain Keyes, the Sentinels while they are allies), as in the campaign. `false`: the players' weapons, grenades, melee and vehicles do them no harm, so that no player can kill the allies a level needs. The allies' and enemies' own damage is unchanged. ALLY FRIENDLY FIRE in co-op's Server Setup > Co-op Options writes its choice here; the host sends it with the game's settings. |
| `network.coop_own_friendly_fire` | `true` | `HALO_NET_COOP_OWN_FRIENDLY_FIRE` | Whether this machine's players hurt, and are hurt by, the other players of an online co-op game. Two players hurt each other only if both have it `true`, and then as the host's `network.coop_friendly_fire` says. FRIENDLY FIRE in that game's pause menu writes its choice here. A player away from the controls for over 70 seconds is hurt by every player, whatever either chose. |
| `network.coop_player_collisions` | `true` | `HALO_NET_COOP_PLAYER_COLLISIONS` | Whether the players of an online co-op game bump into each other. `false`: they walk through each other, so that one cannot block a doorway or stand on another; they still bump into the AI's characters. PLAYER COLLISIONS in co-op's Server Setup > Co-op Options writes its choice here. |
| `network.coop_score_type` | `"competitive"` | `HALO_NET_COOP_SCORE_TYPE` | How a co-op game's campaign score (`game.campaign_score`) is kept, split screen and online: `"competitive"` (INDIVIDUAL) gives each player a score of their own; `"cooperative"` (TEAM) adds the players' scores together, so every player sees the team's. SCORING TYPE in co-op's Server Setup > Co-op Options and Settings > Gameplay > Scoring's CO-OP SCORING write it; the host's choice counts for an online game. |
| `network.coop_enemies_mode` | `"per_player"` | `HALO_NET_COOP_ENEMIES_MODE` | Online co-op's extra enemies: `"none"`; `"per_player"`, each squad of enemies that a level places grows by `network.coop_enemies` for each player past the first; or `"multiplier"`, each squad is `network.coop_enemies_multiplier` times as large, for any number of players. The extra enemies stand around the squad's places, and those that a dropship has no seats for drop out of it after its passengers. EXTRA ENEMIES in co-op's Server Setup > Co-op Options writes its choice here. |
| `network.coop_enemies` | `50` | `HALO_NET_COOP_ENEMIES` | The extra enemies per player, a percentage from `25` to `200`: for each player past the first, each squad of enemies gets this much of itself more (`100`: as many again, so four players meet four times the squad), up to 8 times the squad however many players there are. PER PLAYER in co-op's Server Setup > Co-op Options writes its choice here. |
| `network.coop_pickups` | `"none"` | `HALO_NET_COOP_PICKUPS` | EXTRA PICKUPS in co-op Server Setup > Co-op Options. Modes: `"per_player"`, `"multiplier"`, `"none"`. Static mode uses the shared MULTIPLIER, capped at 8x. In per-player mode, the host scales scenario-placed campaign weapons, grenades, health kits, overshields and active camouflage by the shared PER PLAYER percentage, capped at 8 times their original count. Fractions are distributed over placements of the same item. Copies retain weapon ammunition and use clear nearby floor in the active BSP. No safe space or capacity means no extra pickup. Enemy drops, inventory and vehicles are excluded. Script-created supplies count surviving copies against their placement budget. Checkpoints retain pending counts and copies together, without multiplying again on restore. |
| `network.coop_vehicles` | `"none"` | `HALO_NET_COOP_VEHICLES` | EXTRA VEHICLES after EXTRA PICKUPS in Co-op Options. Modes: `"per_player"`, `"multiplier"`, `"none"`. Each authored driveable vehicle supplies floor((players - 1) * Per Player * 2 / 300) extra copies in per-player mode, or floor((Multiplier - 1) * 2 / 3) extras in static mode, one at a time after a player drives the previous one clear of the home by the sum of both bounding-sphere radii plus 15%. Vehicle growth has an exact 2/3 modifier before rounding down; the default 50% requires four players for the first copy. Pelican cargo uses its unloaded resting position. Only the host spawns; obstructed pads and exhausted object capacity wait. Copies have no script name or AI passengers. In-memory checkpoint reverts restore the home table and budgets together; loading a disk/core checkpoint without that table forgets its old homes. None by default. |
| `network.coop_enemies_multiplier` | `2` | `HALO_NET_COOP_ENEMIES_MULTIPLIER` | The shared static multiplier, `2` to `32`, for options set to STATIC MULTIPLIER. Enemy squads are this many times as large; pickups are capped at 8x; vehicles supply floor((Multiplier - 1) * 2 / 3) extra copies. MULTIPLIER in co-op's Server Setup > Co-op Options writes its choice here. |
| `network.voice_lobby` | `true` | `HALO_NET_VOICE_LOBBY` | When you host: `true`, all players hear all players in the lobby, before and after a game. |
| `network.voice_mode` | `"team_global_enemy_proximity"` | `HALO_NET_VOICE_MODE` | When you host: who hears whom during a game. `"off"`; `"team_proximity"` (teammates who are near); `"team_enemy_proximity"` (all players who are near); `"team_global"` (all teammates); `"team_global_enemy_proximity"` (all teammates, and enemies who are near). Refer to "Voice chat". |
| `network.voice_kbps` | `24` | `HALO_NET_VOICE_KBPS` | When you host: the voice quality in the lobby and in a game, in kilobits per second, `8` to `64`. |
| `network.voice_proximity` | `15.0` | `HALO_NET_VOICE_PROXIMITY` | When you host: the distance in world units (1 unit is approximately 3 metres) at which players are near, for voice chat. `5` to `100`. |
| `network.text_chat` | `"on"` | `HALO_NET_TEXT_CHAT` | When you host: the text chat. `"on"`, lines with links refused; `"links"`, links allowed; `"off"`, no chat (in either case). TEXT CHAT in Server Setup > Teamplay Options (in co-op, Voice and Voting) writes its choice here. Refer to "Text chat". |
| `network.votekick` | `true` | `HALO_NET_VOTEKICK` | When you host: `true`, the players can vote to kick a player. Refer to "Security". `false`: no votes. VOTE KICK in Server Setup > Teamplay Options (in co-op, Voice and Voting) writes its choice here. |
| `network.votekick_threshold` | `"dynamic"` | `HALO_NET_VOTEKICK_THRESHOLD` | When you host: the yes votes that a vote (to kick, to end the game) needs, of the players who can vote. `"dynamic"`: scaled with the players, more than half up to 8 players, 40% (at least 5) up to 32, 30% (at least 13) above. `"static"`: `network.votekick_percent` of them, rounded up. At least 2 in both cases, and more yes than no. Only in config.toml (and a dedicated server's `sv_set`), not in the menus. |
| `network.votekick_percent` | `50` | `HALO_NET_VOTEKICK_PERCENT` | When you host, with `network.votekick_threshold = "static"`: the percentage of the players who can vote that must vote yes (`1` to `100`). For a vote to kick, never more than the players who can vote yes (the player of the vote cannot). |
| `network.vote_end_game` | `true` | `HALO_NET_VOTE_END_GAME` | When you host: `true`, the players can vote to end the game (`!endgame` in the chat; F1 votes yes, F2 no), counted as a vote to kick. The game ends with its scores, as `sv_end_game` ends it. `false`: no such votes. |
| `network.one_team_ends_game` | `true` | `HALO_NET_ONE_TEAM_ENDS_GAME` | When you host: `true`, a team game ends as soon as only one team's players are in it, as the Xbox game's does: a game that starts before the other team's players have loaded (they are downloading the map, say), or that the other team's players leave. `false`: it goes on to its score or time limit. A team whose players are all out of lives still ends it. Only in config.toml, not in the menus. A dedicated server goes by `server.one_team_ends_game` instead. |
| `network.votekick_minutes` | `5` | `HALO_NET_VOTEKICK_MINUTES` | When you host: the minutes that a player must play on the server before the player can start a vote to kick (`0` to `60`). To vote, a player must play for 2 minutes, or for this time if it is less. |
| `network.votekick_ban_minutes` | `30` | `HALO_NET_VOTEKICK_BAN_MINUTES` | When you host: the minutes that a player who is kicked by a vote cannot join again (`1` to `1440`). |
| `network.shield_effects` | `glow_overshield` | `HALO_NET_SHIELD_EFFECTS` | Host: the shield effects every player of a network game sees, whatever their own settings, so that none sees what another does not: `stock`, `glow` (`display.shield_glow`), `light_show` (its Light Show intensity), `overshield` (`display.overshield_effect`), `glow_overshield` or `light_show_overshield`; or `players`, not synced: each player sees their own settings' (PLAYERS' OWN). Sent to each client when it is ready and when it changes (`network_shield_effects.c`); a client draws stock until it has it. An online co-op game is always each player's own, whatever the host chose: the players play together. SHIELD EFFECTS in Server Setup > Player Options writes its choice here. |
| `network.fire_origins` | `true` | `HALO_NET_FIRE_ORIGINS` | Host: whether a client's reported hit that the shooter's camera had no line of sight to may still count from where the client says its player's shots leave, when that is not the camera (distributed message 93: a VR build's weapon hand, which may be past a corner the camera is behind). The hand must be within 0.4 world units of the camera, no more than 0.05 behind the eye along the line to the target, 0.2 to its side and 0.1 above it, with the line from the eye to it clear; the host logs how many hits counted only that way. `false`: from the camera and vehicles' guns only (`network_damage.c`). |
| `network.head_check` | `true` | `HALO_NET_HEAD_CHECK` | Host: a client's reported shot that hit a head material counts as a headshot only when its point is within 0.12 world units of the target's head node, as the host has the head now, put where the host had the target when the shooter saw it (a player's head anywhere between its crouched and standing height: the host has the crouch now, not at the shot, so a crouch between the shot and its report keeps the headshot); further off it is dealt as a body hit with the target's body material. A swap writes one line in `debug.txt`. Explosions and melee blows are not checked. `false`: the client's material counts (`game/ae_head_check.c`). |
| `network.hit_cover` | `true` | `HALO_NET_HIT_COVER` | Host: a client's reported explosion or melee hit counts only when the level's structure leaves a line to the target, as its reported shots already need one: from the explosion's epicenter (moved 0.1 world units toward the target) to the target's centre where the host had it or 0.5 above it, or from the striker's head or body to the centre. Only the structure's front faces block, not its invisible, breakable or two-sided surfaces nor objects, so the host is never stricter than the game's own explosions. A refused hit counts for nothing and writes one line in `debug.txt`. Vehicle collisions are not checked. `false`: explosions and melee blows are not checked for walls (`game/ae_hit_cover.c`). |
| `network.vehicle_riding` | `false` | `HALO_NET_VEHICLE_RIDING` | Host: with `true`, a player standing on a moving vehicle is carried by it, turns with it, lands back on it after a jump and keeps its motion when stepping or jumping off; the vehicle it stands on does not hurt it. The base setting (co-op's options in Server Setup write it). In multiplayer (online, system link, split screen) the gametype's VEHICLE RIDING rule under Vehicle Options, saved with the gametype, overrides it; a gametype without the rule is off, whatever this setting says (stock gametypes and older saved ones have none). A co-op rotation entry's `riding` rule overrides it for that entry. Changes count from the next map; clients use the host's decision, including when joining mid-map, and its `debug.riding_` values. Film playback and the editor never ride. Saved games of builds before this setting are not offered or loaded. SETTINGS > ONLINE > HOSTING has the row VEHICLE RIDING. A map can choose for itself, winning over the base setting, the gametype and the dedicated override until the next map: with `(global boolean vehicle_riding true)` (or `false`; its value at the map's start counts, a later `set` does not), or with `(vehicle_riding true)` or `(vehicle_riding false)` in a startup script, which counts only on the map's first tick and wins over the global. The old `game.vehicle_riding` name is not read. |
| `network.block_mouse_aim_assist` | `false` | `HALO_NET_BLOCK_MOUSE_AIM_ASSIST` | Host: Player Options > Aim Assist, Allowed or Block M+KB. Block overrides optional mouse magnetism while mouse/keyboard aims, including on the host, without changing the saved preference. Controllers and touch retain their existing behavior; bullet autoaim is unchanged. |
| `network.map_share` | `true` | `HALO_NET_MAP_SHARE` | When you host: send a player who joins without the game's Custom Edition map the map, and the resource maps that it needs and that the player does not have, those found in MCC included (MCC packages still need consent and local base resources). SHARE MAPS in Server Setup > Map Sharing writes its choice here. Refer to "Map sharing". |
| `network.map_share_upload` | `4096` (a dedicated server: `10240`) | `HALO_NET_MAP_SHARE_UPLOAD` | When you host: the most kilobytes per second that the game sends of maps (`16` to `256000`, 250 MB/s). UPLOAD LIMIT in Server Setup > Map Sharing writes its choice here. |
| `network.map_share_lan_upload` | `16384` | `HALO_NET_MAP_SHARE_LAN_UPLOAD` | When you host a game whose players are all on the local network: the most kilobytes per second that the game sends of maps (`16` to `20480`), when more than `network.map_share_upload` (a game with a player on the internet keeps that). |
| `network.map_seed` | `true` | `HALO_NET_MAP_SEED` | When you play in the game of another machine: help send its map to players who join without it. HELP SEND MAPS in Settings > Network Setup > Map Sharing. |
| `network.map_seed_upload` | `1024` | `HALO_NET_MAP_SEED_UPLOAD` | When you play in the game of another machine: the most kilobytes per second that the game sends of maps to other players (`16` to `10240`, 10 MB/s). UPLOAD LIMIT in Settings > Network Setup > Map Sharing. |
| `network.map_download` | `true` | `HALO_NET_MAP_DOWNLOAD` | When you join a game on a map that you do not have: download it from the host, with no question; in the lobby the host's other maps follow. `false`: download nothing, leave a game on a map you lack and show which map is missing. DOWNLOAD MAPS in Settings > Network Setup > Map Sharing. |
| `network.map_share_compress` | `true` | `HALO_NET_MAP_SHARE_COMPRESS` | COMPRESS TRANSFERS in Settings > Network Setup > Map Sharing. Compress shared map transfers with zlib when both peers support it; falls back automatically to uncompressed transfers for older builds or incompressible blocks. Files on disk stay unchanged. Changing this setting takes effect on the next CE connection or MCC package transfer. |
| `network.map_share_internet` | `true` | `HALO_NET_MAP_SHARE_INTERNET` | When you host: also send maps to players who are not on your local network (an internet game). `false`: only players on the local network get maps from you (`true`, the default: they get them too). INTERNET SHARING in Settings > Network Setup > Map Sharing. |
| `network.map_download_internet` | `true` | `HALO_NET_MAP_DOWNLOAD_INTERNET` | When you join: also download maps from a host that is not on your local network (an internet game). `false`: only a host on the local network is asked for maps, and a game on an internet host's map you lack is left. INTERNET DOWNLOADS in Settings > Network Setup > Map Sharing. |
| `network.map_download_steam` | `true` | `HALO_NET_MAP_DOWNLOAD_STEAM` | When you join a server whose games are on Steam Workshop maps you do not have: get the Workshop maps its table lists (its current map first, at most 12) from Steam, one at a time (the sign-in of Settings > MCC > STEAM ACCOUNT, opened this run, and MCC's files are needed). Counts with the host's maps against `network.map_download_limit`, at most 1 GB a server, 256 MB an item. Needs `network.map_download` and, off the local network, `network.map_download_internet`. WORKSHOP FROM STEAM in Settings > Online. |
| `network.map_download_limit` | `4096` | `HALO_NET_MAP_DOWNLOAD_LIMIT` | When you join: the most megabytes of maps that the game takes from one host (`0` to `65536`). |
| `debug.map_share_test` | `""` | `HALO_MAP_SHARE_TEST` | For tests: `"internet"` (the host taken for an internet one; the host's other maps are fetched in the lobby by themselves). On a host: `"lie-size"`, `"lie-hash"` (its list is not what it offers) and `"lie-map"` (it lists files whose headers are not their names), to test what a guest refuses; `"lobby-map:<seconds>:<map>"` or `"lobby-name:..."` (it moves its lobby to a map of its list that long after the list was hashed, naming it by its level's path or by its plain name) and `"no-tag-cache"` (a machine without Custom Edition's maps' memory, as some Macs). Read only in an automated network test (`debug.network_test` set). |
| `network.coop_public` | `false` | `HALO_NET_COOP_PUBLIC` | `true`: an online co-op game (Create Game > Internet, a SINGLEPLAYER map) starts as PUBLIC. `false`: it starts as PRIVATE. LISTING in co-op's Server Setup writes its choice here. Refer to "Server browser". |
| `network.coop_team_wipe` | `"auto"` | `HALO_NET_COOP_TEAM_WIPE` | TEAM WIPE in Server Setup > Co-op Options: `"auto"` reverts the checkpoint in a PRIVATE game and only respawns the team in a PUBLIC game (a dedicated server's: `server.public` with internet play). `"revert"` or `"respawn"` overrides visibility; a password does not make a PUBLIC game private. Changed players/machine assignments fall back to position-only respawn with a host diagnostic. A missing checkpoint also uses position-only respawn. Scripted mission failures keep their existing revert behavior. |
| `network.brokers_file` | `"brokers.txt"` | `HALO_NET_BROKERS_FILE` | The file of the public MQTT brokers that let the machines of an invite find each other, and that carry the listings of the server browser: next to `config.toml`, unless a full path. One `host:port` on each line, up to 4; `#` starts a comment. |
| `network.stun_servers` | Google and Cloudflare | `HALO_NET_STUN` | The public STUN servers (`host:port`, with commas between them) that give the internet address of a machine. |
| `network.community_services` | `"ask"` | `HALO_COMMUNITY_SERVICES` | Arena Evolved (0.3.5). Whether this copy uses the community services the ChupathingyCE team runs at `network.browser_url` (halo.milenko.org): System Link's list of internet games, `network.list_hosted_games`, `network.report_joined_games`, `network.report_events` (Delta Stats), Link Profile and the profile page. `"yes"`: they may be used (each of those settings still says whether its part runs). `"no"`: nothing is sent to that server. `"ask"` (a new install, and an upgrade from 0.3.4, whose config.toml has no such line): off, and the PC menus ask once with the COMMUNITY SERVICES screen in front of their main menu (USE COMMUNITY SERVICES writes `"yes"` with both stats on and LIST HOSTED GAMES as its row says; NOT NOW, B or Esc writes `"no"` with all three off). Not asked under the Xbox's menus, on a dedicated server, or in a run with `debug.hidden_window`, `debug.exit_after`, `debug.network_test` or `debug.menu_open`: those stay off until it is set. Settings > Network Setup > COMMUNITY SERVICES changes it. |
| `network.legacy_table_fetch` | `false` | `HALO_LEGACY_TABLE_FETCH` | Arena Evolved. `true`: at start and every few hours the game fetches ChupathingyCE's signed legacy table from `network.browser_url` (else GitHub). Arena Evolved's wire ID is its own, `chupa-38z`, from 0.3.9 (0.3.6 to 0.3.8 were on ChupathingyCE 0.8's `chupa-32a`, 0.3.5 on `ae-32a`): ChupathingyCE's tables have no row for it, so a fetch changes nothing (its built-in rule is 38 alone); leave this off. `false` (the default): no fetch, and no table taken from another machine or read from the cache: the built-in numbers. |
| `network.report_events` | `false` | `HALO_NET_REPORT_EVENTS` | Delta Stats. `true`: the games this machine hosts are recorded (kills with weapons and positions, accuracy, medals, objectives, vehicles, pickups, positions a few seconds apart; players are their names, never a hardware ID or an address; an OpenCE player is only their name, team and that game's score, place, kills and deaths) and sent to `network.browser_url` when each ends, for its match pages, heatmaps and leaderboards. `false` (Arena Evolved's default, an opt-in: Settings > Network, SHARE HOSTED STATS; ChupathingyCE's is `true`): nothing is recorded or sent. The carnage report of a hosted game is separate: it is sent while the game is listed (`network.list_hosted_games`). `network.events_token`, `network.events_positions`, `network.events_limit`, `network.events_part_minutes` and `network.events_folder` tune it (`port_config.c`). |
| `game.move_old_map_folders` | `"no"` | `HALO_MOVE_OLD_MAP_FOLDERS` | Halo PC maps' folders are `maps_ce`, `maps_md` and `maps_pc`, beside `maps`; the older `maps/ce` and `md_maps` still play. `"no"` (Arena Evolved's default): left where they are, so builds that know only `maps/ce` keep working; `"ask"`: the game offers once to move them (each folder whole, never copied); `"yes"`: moved without asking. |
| `game.mcc_path` | `""` | (none; `HALO_MCC_PATH` names one for a run, looked at after this one) | The folder of Halo: The Master Chief Collection (the one holding `halo1`) whose Custom Edition files (`halo1/maps/custom_edition`: `bitmaps.map`, `sounds.map`, `loc.map`) Custom Edition maps read when `maps_ce`, `maps/ce` and `custom_maps` have none. Empty: found in Steam's libraries (Linux: `~/.local/share/Steam`, `~/.steam`, Flatpak, Snap; Windows: the registry's Steam folder). BROWSE on Settings > MAP FILES sets it. Windows: a path with characters outside the system's code page is not found. The files are only read, never changed or copied; the folder never goes over the network or into saves. |
| `game.mcc_use` | `"yes"` | `HALO_MCC_USE` | Whether Custom Edition maps read MCC's Custom Edition files: `"yes"`, `"no"`, or `"ask"`: picking such a map in the menus asks (USE MCC FILES, NOT NOW, NEVER ASK AGAIN); elsewhere (a game joined, a test host) it counts as no, and the map's refusal says where to turn it on. With `"no"` Steam's folders are looked in only when Settings > MAP FILES is opened. MCC FILES on Settings > MAP FILES sets it. Files in your own folders always win. |
| `network.tag_share` | `false` | `HALO_NET_TAG_SHARE` | Arena Evolved, experimental: off by default, no menu row. `true`: a game this machine hosts offers its Tag Injector profile's tags (a multiplayer or co-op profile, Firefight, the randomizer, Forge) to the players who join, and a game joined takes the host's; both machines need it on. `false`: tags are not offered to or taken from other machines, and the game is hosted with the stock tags; a game whose host plays shared tags is left with a message. |
| `network.legacy_table` | `""` | `HALO_LEGACY_TABLE` | For testing, and for admins: a legacy table file, not signed, next to `config.toml` unless a full path. Its row for the wire of the build sets the OpenCE network versions that the game announces and joins, in place of the signed tables. The log shows a warning at start. Refer to `docs/delta.md`. Empty: none. |
| `network.list_hosted_games` | `false` (Arena Evolved's opt-in; ChupathingyCE's is `true`) | `HALO_NET_LIST_GAMES` | `true`: the system link games this machine hosts are listed on `network.browser_url` (halo.milenko.org), where anyone can find and join them. `false`: they are kept to invites and the local network, and no carnage report of them is sent. |
| `network.report_joined_games` | `false` | `HALO_NET_REPORT_GAMES` | When an internet game this machine joined ends, the game sends `network.browser_url` its scores as this machine saw them, with this copy's player ID, and confirms this machine's players' lines in the host's report of the game (`POST /v1/claim`), which puts the game on their profiles. `false`: neither, for games this machine joins. Games it hosts are still reported and confirmed. |
| `network.client_timeout_seconds` | `15` | `HALO_NET_CLIENT_TIMEOUT_SECONDS` | Hosting: the seconds the host waits for a machine it hears nothing from before it drops it (5 to 300; the stock game waits 15). The same seconds are how long each machine's reliable stream waits for its peer to read before it gives up, and how long a host in a game waits for its own network to come back (an address renewed, a wifi drop) before it ends the game; each machine reads its own setting. A longer wait keeps players whose connection stalls (a browser tab in the background), but a machine that is really gone leaves its players frozen for longer. |
| `network.clock_slew` | `true` | `HALO_NET_CLOCK_SLEW` | Client: a game 3 to 30 ticks behind the host's (a hitch, a slow frame) catches up by running its clock up to 5 percent fast, in proportion to how far behind (the median of the last 8 host times, with the round trip it measures; 5 percent at 30 ticks), instead of staying behind for the whole game. It never runs slow and never moves the clock back; over 30 ticks (a second) behind it still jumps to the host's time. Under the host's speed check, which needs a clock over 1.1 times as fast and over 15 ticks ahead. Nothing on the wire. A network client also runs at most 8 ticks a frame after a stall (the stock game: 30), the rest of that time dropped as before and caught up by the slew. `false`: only the jump, and the 8-tick bound stays (`game/ae_clock_slew.c`). |
| `network.public_address` | `""` | `HALO_NET_PUBLIC_ADDRESS` | Hosting: the internet address the joiners reach this machine at, `host[:port]` (the port forwarded to `network.tunnel_port`), for a server behind a NAT with one forwarded port. It is offered first, and its name is looked up again every 5 minutes. Empty: what STUN and UPnP find. |
| `network.join_address` | `""` | `HALO_NET_JOIN_ADDRESS` | A dedicated server listed on the Arena Evolved master: where players join it, `host[:port]` (the port 5150 when left out): the game port (UDP and TCP) as the internet reaches it, which may be another tunnel than `network.public_address`'s (UDP, to `network.tunnel_port`). Sent with `server.master_publish_address`; the master probes it over UDP and TCP (the game port answers the probe) and serves it as the server's address. Empty: `network.public_address`'s way. |
| `network.listings` | `"both"` | `HALO_NET_LISTINGS` | What the server browser lists. `"both"`: the dedicated servers of the master servers first, then the games players host (from the brokers). `"masters"`: the master servers' only. `"brokers"`: the brokers' only. Refer to "Server browser". |
| `network.link_share` | `"when_needed"` | `HALO_NET_LINK_SHARE` | When the game shows a server the Discord account linked to it (Settings > Network Setup > Discord Account): `"when_needed"` (a server that asks, to let you in from a VPN), `"always"` or `"never"`. Refer to "Discord account". |
| `network.masters_file` | `"masters.txt"` | `HALO_NET_MASTERS_FILE` | The file of the master servers the server browser asks for dedicated servers, next to `config.toml` unless a full path: on each line an `https://` URL and the master's key (`ed25519:<hex>`), 4 at most. A file that names none (missing, or comments alone, as the release's) leaves the official masters, built in (`https://master.opencommunityedition.com`, `https://ocemaster.halobase.net` and `https://masterce.unicade.io`). Refer to "Dedicated server". |
| `network.browser_source` | `"all"` | `HALO_NET_BROWSER_SOURCE` | The server browser's games. `"all"` (ALL GAMES): the dedicated servers first, then the games players host; `"dedicated"`: the dedicated servers of the master servers; `"players"` (P2P GAMES): the games players host. Filters' HOSTS changes it. |
| `network.browser_network` | `"all"` | `HALO_NET_BROWSER_NETWORK` | Whose games the server browser lists. `"all"` (ALL GAMES), `"opence"` (OpenCE's, this build's among them) or `"chupathingy"` (Chupathingy's). The tab at the top left of the server browser changes it. Refer to "Server browser". |
| `network.chupathingy_list` | `true` | `HALO_NET_CHUPATHINGY_LIST` | `true`: while the server browser is open, it reads Chupathingy's game list (`stats.chupathingy.org`) to tell their games apart, their dedicated servers among them. Not in the web build. |
| `network.browser_show_empty`, `network.browser_show_full` | `true` | `HALO_NET_BROWSER_SHOW_EMPTY`, `HALO_NET_BROWSER_SHOW_FULL` | `false`: the server browser does not list the games with no player, the full games. The server browser's Filters screen sets them. |
| `network.browser_maps` | `"yes"` | `HALO_NET_BROWSER_MAPS` | `"yes"`: the server browser lists the games on maps this computer does not have. `"no"`: it does not. `"downloadable"`: only those of a Custom Edition map that the host shares. |
| `network.browser_gametype` | `"any"` | `HALO_NET_BROWSER_GAMETYPE` | The server browser lists the games of one kind only: `"any"`, `"ctf"`, `"slayer"`, `"oddball"`, `"king"` or `"race"` (the Filters screen). |
| `network.browser_vanilla_maps`, `network.browser_custom_edition_maps`, `network.browser_mcc_maps` | `true` | `HALO_NET_BROWSER_VANILLA_MAPS`, `HALO_NET_BROWSER_CUSTOM_EDITION_MAPS`, `HALO_NET_BROWSER_MCC_MAPS` | `false`: the server browser does not list the games on the game's own maps, on Custom Edition maps, on MCC maps. A host's listing says which its map is (a host of an older build's: its map's name). The Filters screen sets them. |
| `network.browser_mode` | `"all"` | `HALO_NET_BROWSER_MODE` | `"multiplayer"`: the server browser lists multiplayer games alone; `"campaign"`: campaign co-op games alone; `"all"`: both (the Filters screen's GAME MODE). |
| `network.browser_favorites_only` | `false` | `HALO_NET_BROWSER_FAVORITES_ONLY` | `true`: the server browser lists the favorite servers alone (the Filters screen's FAVORITES ONLY). |
| `network.browser_favorites` | `""` | `HALO_NET_BROWSER_FAVORITES` | The favorite servers, listed first with a star: their names' letters and digits in lower case, between bars (`"myserver\|opencelan"`). The server browser's FAVORITE button (a controller's left trigger, F on a keyboard) adds the chosen game, or takes it out. |
| `network.browser_sort` | `"players"` | `HALO_NET_BROWSER_SORT` | The server browser's order. `"players"`: the games with the most players first. `"dedicated"`: dedicated servers first, then by players (`"servers"`, its name while it was the default, reads as `"players"`). `"name"`, `"map"`, `"type"`, `"locked"` (games with a password first) or `"ping"` (the lowest ping first; games whose host is not timed yet, or has a password and is not timed, last either way). A `-` before one reverses it (`"-players"`). A column's title sorts by it, and again the other way. |
| `server.enabled` | `false` | `HALO_SERVER` | `true`: run as a dedicated server, as `halo --server` does. Refer to "Dedicated server". The `server.*` settings are written to `config.toml` only by a dedicated server. |
| `server.name` | `"OpenCE Server"` | `HALO_SERVER_NAME` | The game's name in the lobby and the server browser: 15 characters of printable ASCII. |
| `server.max_players` | `16` | `HALO_SERVER_MAX_PLAYERS` | The most players (2 to 127). |
| `server.min_players` | `1` | `HALO_SERVER_MIN_PLAYERS` | The players in the lobby before it counts down to a game (1 to 16). |
| `server.password` | `""` | `HALO_SERVER_PASSWORD` | The password the server browser asks for (an invite link joins without it). Empty: none. It is never logged. Players who join through a tunnel agent (`server.tunnel_addresses`) cannot prove it and are refused: give a passworded server a direct port. `HALO_SERVER_PASSWORD_FILE` names a file whose first line is it instead (a container's secret; pinned, as the variable would be). |
| `server.public` | `true` | `HALO_SERVER_PUBLIC` | `true`: the server is in everyone's server browser (on the master servers, with `network.online`). `false`: players join with its invite link, or on the LAN. |
| `server.rotation` | `"bloodgulch:ctf, sidewinder:team_slayer, prisoner:slayer"` | `HALO_SERVER_ROTATION` | The games, played one after another: `map[:gametype[+rule=value...]]`, separated by commas, semicolons or new lines, 256 at most (an entry 255 characters, the whole 16384); a line that begins with `#` is a comment. A map is a multiplayer map's name (`bloodgulch`), `custom_maps\<name>` or a level's path; a gametype is a built-in gametype's name (`slayer`, `team_slayer`, `ctf`...), an OpenCE gametype's (`swat`...), a gametype file's (`gametypes/<name>.toml`) or `file=<saved gametype>`. An entry that cannot be played is left out with a warning. A change of the rotation (a command, the web page, `sv_reload`) keeps its place: the next game is the entry after the one played last. Refer to `docs/dedicated_server.md`, "The rotation". |
| `server.rotation_fallback` | `false` | `HALO_SERVER_ROTATION_FALLBACK` | `true`: with no entry of `server.rotation` that can be played, play `bloodgulch:slayer`. `false`: stop (exit code 3). |
| `server.rotation_shuffle` | `false` | `HALO_SERVER_ROTATION_SHUFFLE` | `true`: each pass over the rotation is played in a new random order, not the file's. Never the same map twice in a row (a new pass included), and where the entries allow it not the same mode; the order is logged once a pass. The map vote still draws its choices from the whole rotation. |
| `server.lobby_seconds` | `15` | `HALO_SERVER_LOBBY_SECONDS` | The seconds the lobby counts down once `server.min_players` are in (0 to 300; `0`: the game starts at once). A player's START NOW takes five seconds off it. |
| `server.postgame_seconds` | `12` | `HALO_SERVER_POSTGAME_SECONDS` | The seconds the scores show after a game (0 to 300). |
| `server.empty_seconds` | `30` | `HALO_SERVER_EMPTY_SECONDS` | The seconds a game with nobody in it goes on before it ends. `0`: it does not end. A game whose last player leaves ends at once, as the game ends it. |
| `server.idle_minutes` | `0` | `HALO_SERVER_IDLE_MINUTES` | The minutes a game goes on with no score before it ends. `0`: it does not end. |
| `server.team_start` | `"one"` | `HALO_SERVER_TEAM_START` | A team game. `"one"`: it starts with the players of one team (the next players to join balance the teams). `"both"`: it waits, saying nothing, for a player on each team. `"skip"`: while one player waits, a team game (not one `sv_map` asked for) gives way to the rotation's next entry without teams, if it has one; checked when the lobby opens and again when its countdown would begin. |
| `server.one_team_ends_game` | `false` | `HALO_SERVER_ONE_TEAM_ENDS_GAME` | A team game. `false`: it goes on while only one team's players are in it, as when it starts before the other team's players have loaded the map or they leave, to its score or time limit; a team whose players are all out of lives still ends it. `true`: it ends as soon as only one team's players are in it, as the Xbox game's does. A game a player hosts goes by `network.one_team_ends_game`. |
| `server.team_switch` | `true` | `HALO_SERVER_TEAM_SWITCH` | `true`: a player in a team game changes teams by saying `!switch` (or `!team`) in the chat; the line goes to no one, and everyone is told of the switch. Not in the postgame, co-op or Infection, and with the gametype's auto team balance only to a team with fewer players than theirs (one player bigger than the old at most after). A living player dies as they switch, no one's kill and no suicide scored. Refer to `docs/dedicated_server.md`, "Changing teams". |
| `server.team_switch_cooldown_seconds` | `30` | `HALO_SERVER_TEAM_SWITCH_COOLDOWN_SECONDS` | The seconds a player waits after a `!switch` before another (`0` to `3600`; `0`: no wait). |
| `server.motd` | `""` | `HALO_SERVER_MOTD` | A notice each machine sees when it joins (127 characters). Empty: none. |
| `server.frame_rate` | `60` | `HALO_SERVER_FRAME_RATE` | The frames a second (30 to 120); the game's ticks stay at 30 a second. A server with no other machine runs 10 frames a second. |
| `server.console`, `server.console_exit_on_eof` | `true`, `false` | `HALO_SERVER_CONSOLE`, `HALO_SERVER_CONSOLE_EXIT_ON_EOF` | `true`: the server takes commands from the standard input; it stops when the standard input ends if `server.console_exit_on_eof` is `true` (a panel can close it), after running the last line, whether or not a line's end ended it. |
| `server.init_file` | `"init.txt"` | `HALO_SERVER_INIT_FILE` | The commands run once at the start, one on each line: in the data root unless a full path. Empty: none. |
| `server.web_port`, `server.web_bind` | `8080`, `"127.0.0.1"` | `HALO_SERVER_WEB_PORT`, `HALO_SERVER_WEB_BIND` | The TCP port and IPv4 address of the web page, its API and the remote console (RCON). `0`: none. With an address beyond loopback, each web password that is set must have 8 characters or more, else the server stops (exit code 3, as for a port it may not bind or an address the machine does not have; a port in use: exit code 4); put a reverse proxy with TLS in front of it. Each server on a machine needs its own port. Read at the start only. |
| `server.web_password` | `""` | `HALO_SERVER_WEB_PASSWORD` | The admin password of the web page (8 characters or more). Empty: the server makes one at the first start, shows it once and writes it here. |
| `server.web_owner_password` | `""` | `HALO_SERVER_WEB_OWNER_PASSWORD` | A password with the owner role, for a supervisor on the server's own machine (a fleet's agent, a panel): over the API and the RCON it does what the standard input does (`quit`, `sv_stop`, `sv_restart`, the owner's settings, the game's console commands, the players' addresses). It signs in from `127.0.0.0/8` alone, never through `server.web_trusted_proxy`; from another address it is refused (`403 forbidden`) and counted as a wrong password. 8 characters or more (else the server exits with code 3). Empty: none. `sv_set` does not change it (`config.toml` and `sv_reload`). |
| `server.web_moderator_password`, `server.web_viewer_password` | `""` | `HALO_SERVER_WEB_MODERATOR_PASSWORD`, `HALO_SERVER_WEB_VIEWER_PASSWORD` | Other passwords: the moderator role (kick, mute, say, the next map, bans of one day at most) and the viewer role (the status, the players and the log; no changes). 8 characters or more when the web port is bound beyond loopback (else the server exits with code 3; on loopback, a warning). Empty: none. `sv_set` changes the moderator password, not the viewer password (`config.toml` and `sv_reload`). Each web password's variable has a `_FILE` form (`HALO_SERVER_WEB_PASSWORD_FILE`, `HALO_SERVER_WEB_OWNER_PASSWORD_FILE`...): when the variable is not set, the file's first line is the password, pinned as the variable would be; read at the start. |
| `server.web_ui` | `true` | `HALO_SERVER_WEB_UI` | `false`: the web port serves the API and RCON, but not the admin page. |
| `server.web_trusted_proxy` | `""` | `HALO_SERVER_WEB_TRUSTED_PROXY` | The address of a reverse proxy in front of the web port: its `X-Forwarded-For` (the last entry, the one the proxy added, an IPv4 or IPv6 address with or without a port), `-Host` and `-Proto` headers are believed, and a sign-in through it with `X-Forwarded-Proto: https` gets a `Secure` cookie. Empty: none. |
| `server.metrics` | `false` | `HALO_SERVER_METRICS` | `true`: the web port serves `/metrics` (Prometheus) without a password. |
| `server.log_format` | `"text"` | `HALO_SERVER_LOG_FORMAT` | The standard output's lines: `"text"` or `"json"`. |
| `server.log_addresses` | `false` | `HALO_SERVER_LOG_ADDRESSES` | `true`: the players' internet addresses and hardware IDs are in the log, the events and the API for every role (the owner's console always has them). |
| `server.log_debug_echo` | `false` | `HALO_SERVER_LOG_DEBUG_ECHO` | `true`: the lines of `debug.txt` are also written to the standard error. |
| `server.status_file` | `""` | `HALO_SERVER_STATUS_FILE` | A file the status (as `/api/status` gives it) is written to every 2 seconds, for a panel without HTTP. Empty: none. |
| `server.auto_update` | `"check"` | `HALO_SERVER_AUTO_UPDATE` | `"check"`: every `server.update_check_minutes`, the server looks for a newer release and logs it (the Docker image's default: its image is updated instead). `"install"`: it also installs it at once (on a thread of its own, the server playing on meanwhile) and stops with exit code 5, to be started again: a release of the same network version once the server has been empty for 10 minutes; one of a new network version when the game ends (players are told "This server updates after this game"; in the lobby, after 30 seconds' notice), a game going on past `server.update_game_minutes` being ended with its scores. An install that fails is tried again at the next check. `"off"`: neither. Refer to `docs/dedicated_server.md`, "Updates". |
| `server.update_check_minutes` | `30` | `HALO_SERVER_UPDATE_CHECK_MINUTES` | The minutes between checks for a newer release (`5` to `1440`; the first two minutes after the start). |
| `server.update_game_minutes` | `30` | `HALO_SERVER_UPDATE_GAME_MINUTES` | After a new network version's install, the minutes a game may go on before it is ended for the update (`0`: until it ends; up to `240`). |
| `server.upnp` | `false` | `HALO_SERVER_UPNP` | `true`: ask the router (UPnP) to forward the tunnel's port (as `network.allow_upnp`, for a server at home). |
| `server.coop_difficulty` | `"normal"` | `HALO_SERVER_COOP_DIFFICULTY` | The difficulty of co-op entries of the rotation (`<level>:coop`): `"easy"`, `"normal"`, `"hard"` or `"impossible"`. |
| `server.list_on_brokers` | `false` | `HALO_SERVER_LIST_ON_BROKERS` | `true`: the server is also listed with the games players host (through the brokers), for server browsers without master servers. |
| `server.master_publish` | `true` | `HALO_SERVER_MASTER_PUBLISH` | `true`: a public server is published to the master servers, signed with the publisher key. |
| `server.masters_file` | `"masters.txt"` | `HALO_SERVER_MASTERS_FILE` | The master servers the server is published to, next to `config.toml` unless a full path: on each line an `https://` URL and the master's key (`ed25519:<hex>`). None named: the official masters, built in. |
| `server.publisher_key_file` | `"publisher.key"` | `HALO_SERVER_PUBLISHER_KEY_FILE` | The operator's Ed25519 key for the master servers (`halo --server --keygen` makes it), next to `config.toml` unless a full path. In a container, `HALO_SERVER_PUBLISHER_KEY` can hold the key itself. |
| `server.instance` | `""` | `HALO_SERVER_INSTANCE` | A short name that tells this server from the operator's other servers on the master servers (letters, digits, `-` and `_`). Empty: made from `server.name`. |
| `server.region` | `""` | `HALO_SERVER_REGION` | A region the server browser shows (`eu`, `na-east`...): 16 characters. Empty: none. |
| `server.chat_filter` | `"off"` | `HALO_SERVER_CHAT_FILTER` | The words the server keeps out of its chat and its players' names (streamer mode's list): `"off"`; `"censor"`, a line's words shown as stars; `"block"`, a line with them refused (its sender told why) and a player whose name has them refused at the door. Links are `network.text_chat`'s. |
| `server.chat_filter_slurs`, `server.chat_filter_swearing`, `server.chat_filter_insults` | `"mild"`, `"off"`, `"off"` | `HALO_SERVER_CHAT_FILTER_SLURS`, `_SWEARING`, `_INSULTS` | With `server.chat_filter`, each group's words kept out: `"off"`, `"severe"` (the worst), `"strong"` or `"mild"` (all). |
| `server.vpn_policy` | `"link"` | `HALO_SERVER_VPN_POLICY` | Machines joining from the address of a VPN, a Tor exit or a datacenter (the master servers' netlist): `"link"`, refused unless the player shows a Discord account linked at a master server this server publishes to; `"block"`, refused; `"off"`, let in. Refer to `docs/dedicated_server.md`, "VPNs and linked Discord accounts". |
| `server.vpn_fail` | `"open"` | `HALO_SERVER_VPN_FAIL` | Until a netlist is held: `"open"` lets every machine in, `"closed"` refuses those from the internet as `server.vpn_policy` `"block"` would. |
| `server.vpn_list` | `""` | `HALO_SERVER_VPN_LIST` | A netlist file checked besides the master servers' (next to `config.toml` unless a full path): for a server that publishes nowhere, or a test. Read at the start and by `sv_reload`. |
| `server.vpn_check_lan` | `false` | `HALO_SERVER_VPN_CHECK_LAN` | Check the LAN's machines' addresses against the netlist too (tests). |
| `server.link_min_age_days` | `365` | `HALO_SERVER_LINK_MIN_AGE_DAYS` | A machine joining over a VPN with a linked Discord account is refused when the account is younger than this many days (0: any age). |
| `server.link_one_seat` | `true` | `HALO_SERVER_LINK_ONE_SEAT` | Refuse a second machine of a linked Discord account already in the game. |
| `server.max_machines_per_address` | `3` | `HALO_SERVER_MAX_MACHINES_PER_ADDRESS` | The machines of one address (an internet play peer's real one) that may play at once; one more is refused ("too many players from your address"). `0`: no limit. |
| `server.tunnel_addresses` | `"auto"` | `HALO_SERVER_TUNNEL_ADDRESSES` | Addresses a tunnel or relay agent connects from (the playit.gg agent on this computer, a reverse proxy): every player through it comes from that one address, so it is no one's identity: they are told apart by hardware id and by the port their packets come from, and no ban, kick or per-address limit goes by the address. `"auto"`: this computer's own addresses and loopback; `""`: none; or a list, `"auto, 10.0.0.5"`. |
| `server.afk_kick_minutes` | `5` | `HALO_SERVER_AFK_KICK_MINUTES` | The minutes a player may be away from the controls in a game (no button, stick, trigger or turn of the view) before being kicked, told a minute before (`0`: never; up to `60`). The lobby, the postgame, cinematics and time dead do not count. |
| `server.afk_kick_when_full` | `false` | `HALO_SERVER_AFK_KICK_WHEN_FULL` | `true`: players away are kicked only while the game is full, after `server.afk_kick_full_minutes`. |
| `server.afk_kick_full_minutes` | `3` | `HALO_SERVER_AFK_KICK_FULL_MINUTES` | With `server.afk_kick_when_full`, the minutes away before a kick (`2` to `60`). |
| `server.coop_bsp_switch` | `"majority"` | `HALO_SERVER_COOP_BSP_SWITCH` | A co-op loading zone: `"majority"`, it switches the level's part once more than half of the living players who are not away stand in zones to it (the others are told how many more must cross); `"anyone"`, the first player in one. A mission script's switch is not held, except one back while players still stand in the volume a script switched it for (NETCODE.md). |
| `server.coop_bsp_switch_cooldown_seconds` | `15` | `HALO_SERVER_COOP_BSP_SWITCH_COOLDOWN_SECONDS` | The seconds after a loading zone switched the level's part before another may (`0` to `300`). Each switch is told, logged and a `coop_bsp_switch` event. |
| `server.vehicle_riding_override_gametype` | `false` | `HALO_SERVER_VEHICLE_RIDING_OVERRIDE_GAMETYPE` | `true`: turns the gametype's override off on a dedicated server, so multiplayer uses the base setting, `network.vehicle_riding`; a map's own choice still wins. Counts from the next map. Ignored by a listen host. |
| `server.enemy_vehicle_entry` | `false` | `HALO_SERVER_ENEMY_VEHICLE_ENTRY` | Allow players to enter empty seats in vehicles occupied by opponents when the dedicated server overrides the gametype. |
| `server.enemy_vehicle_entry_override_gametype` | `false` | `HALO_SERVER_ENEMY_VEHICLE_ENTRY_OVERRIDE_GAMETYPE` | Use `server.enemy_vehicle_entry` in place of the gametype's ENEMY VEHICLE ENTRY rule in multiplayer. From the next map, enabling it disconnects players without support and requires version 45 with this rule. |
| `server.map_vote` | `false` | `HALO_SERVER_MAP_VOTE` | `true`: as the lobby opens after a game, the players vote for the next game among `server.map_vote_choices` entries of the rotation at random, on a screen of their lobby; the rotation goes on after the winner. |
| `server.map_vote_choices` | `4` | `HALO_SERVER_MAP_VOTE_CHOICES` | The entries a map vote offers (`2` to `8`). |
| `server.map_vote_seconds` | `20` | `HALO_SERVER_MAP_VOTE_SECONDS` | How long a map vote runs (`5` to `120`); it ends sooner once every player has voted. |
| `server.vote_no_repeat` | `2` | `HALO_SERVER_VOTE_NO_REPEAT` | How many of the last games played the map vote keeps out of its choices (`0` to `8`; `0` is none). With fewer than two choices left the rule gives way. A rotation entry may carry `+weight=1` to `+weight=5`: the chance it is a vote choice, and how early it tends to come in a shuffled pass (default `1`). |
| `server.vote_nominate` | `true` | `HALO_SERVER_VOTE_NOMINATE` | `true`: a player puts a map in the next map vote by saying `!nominate <map>` in chat (one nomination each, never a map played in the last `server.vote_no_repeat` games). Needs `server.map_vote`. |
| `server.vote_rtv` | `true` | `HALO_SERVER_VOTE_RTV` | `true`: `!rtv` (rock the vote) in chat during a game; when more than half of the people in it have said it, the game ends now and the lobby's map vote follows. Bots never count. |
| `server.vote_extend_minutes` | `0` | `HALO_SERVER_VOTE_EXTEND_MINUTES` | The minutes `!extend` adds to a timed game, once a game, when more than half of the people in it have said it. Off by default (`0`); set `1` to `60` to turn it on. Joined players' clocks do not move; the game ends by the host's. |
| `server.master_publish_address` | `false` | `HALO_SERVER_MASTER_PUBLISH_ADDRESS` | `true`: the master servers can give this server's address to players. `false`: only their probe uses it. |
| `discord.application_id` | the application of the project | `HALO_DISCORD_APPLICATION` | The Discord application for invites. Empty: no Discord. |
| `game.daily_challenge` | `true` | `HALO_DAILY_CHALLENGE` | Settings > Gameplay > Community's DAILY CHALLENGE: Campaign's DAILY CHALLENGE (`port/linux/game/community.c`). Each day has a challenge: a campaign level at a difficulty, the randomizer's setup (always the enemies) and skulls, and a seed the randomizer rolls in place of its own, so everyone meets the same enemies. PLAY sets those settings for the run alone (`config.toml` keeps yours) and gives them back at the main menu; its runs go to the day's leaderboard whenever they are played (the day's own top three, while it lasted, kept on top), and a level won comes back to that leaderboard (BACK: the challenge's screen). LEADERBOARD shows the day's, and PAST DAYS the days before, each of which can still be played and counts. `false`: no such item. |
| `community.enabled` | `true` | `HALO_COMMUNITY` | Settings > Gameplay > Community's ONLINE. `true`: the daily challenge and the leaderboards come from the community server (`community.server_mode`; its code is the `api-opence` repository), and New Game's LEADERBOARD shows each level's online leaderboard (VIEW switches to this machine's profiles'). When the server cannot be reached, a window offers the default server (with a custom one), another server's address (with the default), going offline, or trying again. `false`: nothing is sent or asked. The day is this machine's (its midnight ends it), its challenge is made here from the date (the same for every offline game that day), and its leaderboard is this machine's profiles': each keeps its best of each day in `daily_records.txt` in its folder, beside its `blam.sav`. |
| `community.server_mode` | `"default"` | `HALO_COMMUNITY_SERVER_MODE` | Settings > Gameplay > Community's SERVER: `"default"`, the OpenCE server (`https://oceapi.watanoge.com`), or `"custom"`, `community.custom_server`. |
| `community.custom_server` | `""` | `HALO_COMMUNITY_CUSTOM_SERVER` | Settings > Gameplay > Community's SERVER ADDRESS, with `community.server_mode` `"custom"`: another community server's address, `https://` only (one without a scheme is taken as `https://`). |
| `community.upload_scores` | `true` | `HALO_COMMUNITY_UPLOAD_SCORES` | Settings > Gameplay > Community's SHARE LEVEL SCORES, with `community.enabled`: a campaign level won with scoring on, by one player on this machine and not in a network game, is sent to its online leaderboard with the profile's name, and the summary shows its place. A daily challenge's run is always sent. |
| `community.key` | `""` | `HALO_COMMUNITY_KEY` | This install's own key on the community server, made the first time it is needed; the server keeps only its hash, and tells players apart by it. Copy it to another install to keep your scores; keep it secret. |
| `discord.show_server` | `true` | `HALO_DISCORD_SHOW_SERVER` | `true`: Discord shows the server you play on (the game's name), its players and a hosted game's invite. `false`: only what is played ("Multiplayer", or "Co-op" on a campaign level), with no players and no invite. SHOW SERVER IN DISCORD in Settings > Network Setup (desktop). |
| `update.auto` | `true` | `HALO_UPDATE_AUTO` | A release build only (refer to "Updates"): `true`, at start-up the game looks for a new version and asks before it updates; `false`, it does not look. "Do not ask again" writes `false`. Never looked for when a launcher that installs updates itself started the game (`RECOMPLAUNCHER=1`). |
| `streamer.enabled` | `false` | `HALO_STREAMER_MODE` | `true`: streamer mode hides offensive words, as stars, in the names and text of other players, maps and mods, at the levels below. Refer to "Streamer mode". STREAMER MODE in Settings > Network Setup > Streamer Mode. |
| `streamer.slurs` | `"mild"` | `HALO_STREAMER_SLURS` | With `streamer.enabled`, the slurs (race, ethnicity, sexuality, gender, disability) hidden: `"off"`, `"severe"`, `"strong"` (strong and severe) or `"mild"` (all). CENSOR SLURS in Settings > Network Setup > Streamer Mode. |
| `streamer.swearing` | `"strong"` | `HALO_STREAMER_SWEARING` | With `streamer.enabled`, the swearing and sexual words hidden: `"off"`, `"severe"`, `"strong"` or `"mild"`. CENSOR SWEARING in Settings > Network Setup > Streamer Mode. |
| `streamer.insults` | `"off"` | `HALO_STREAMER_INSULTS` | With `streamer.enabled`, the insults that are not slurs hidden: `"off"`, `"severe"`, `"strong"` or `"mild"`. CENSOR INSULTS in Settings > Network Setup > Streamer Mode. |
| `system.dev_mode` | `false` | `HALO_DEV_MODE` | `true`: DEV MODE, this PC's tools for testing AE. F2 (`controls.dev_camera`) turns on a third-person camera over the shoulder (over-the-shoulder style), F3 (`controls.dev_shoulder`) swaps the shoulder, F6 (`controls.dev_free_camera`) a free camera that moves and looks as you do, jump and crouch raising and lowering it; on a controller hold BACK and press the d-pad's down, right or left. The keys are under KEY BINDINGS > ACTIONS while DEV MODE is on. The shoulder camera is on foot: a vehicle, a zoom, a death or a cinematic gives the game's camera back until it ends. Hit markers: white corner brackets round the reticle (fitted to each weapon's) when your damage lands on anything that can be damaged, from any weapon, grenade or melee; red and larger on a kill. Never on in another machine's network game, where the host's rules hold. |
| `system.dev_camera_distance` | `100` | `HALO_DEV_CAMERA_DISTANCE` | With `system.dev_mode`, the third-person dev camera's distance behind the shoulder, in percent (25 to 400). |
| `system.dev_infinite_ammo` | `false` | `HALO_DEV_INFINITE_AMMO` | With `system.dev_mode`, your weapons' reserve never runs out: a reload takes nothing from it and an energy weapon never drains (a bot's weapons as always). Never in another machine's network game. |
| `system.dev_bottomless_clip` | `false` | `HALO_DEV_BOTTOMLESS_CLIP` | With `system.dev_mode`, your weapons never empty: a shot takes nothing from the magazine and adds no heat (a bot's weapons as always). Never in another machine's network game. |
| `crash_reports.upload` | `"ask"` | `HALO_CRASH_REPORTS` | No effect in Arena Evolved, whose builds send no crash reports. Where they are on (OpenCE's numbered Windows builds): `"yes"`: the game sends a report of each crash to the developers. `"no"`: the game sends no reports. `"ask"`: the game asks at the next crash and writes the answer here. Refer to "Crash reports" in [port/windows/README.md](../windows/README.md#crash-reports). |
| `debug.ds5_log` | `false` | `HALO_DEBUG_DS5_LOG` | A DualSense's effects in `debug.txt`: the bytes written to the pad, what each player's triggers and lightbar are asked for as it changes, the game's rumble, each weapon tag's kind once a map, and each minute a pad's reports (`dualsense: port N: writes X, merged Y, deferred Z, errors E`). |
| `debug.update_answer` | `""` | `HALO_UPDATE_ANSWER` | The answer to the update question, for automatic tests: `yes`, `no` or `never`. Empty: the game asks. |
| `debug.fixed_step` | `false` | `HALO_FIXED_STEP` | `true`: a game of this computer alone runs one tick a frame, whatever time has passed, so that it plays the same every time (tests). |
| `debug.dev_camera` | `""` | `HALO_DEV_CAMERA` | For tests, with `system.dev_mode`: the dev camera on from the start, as `controls.dev_camera` (`"third"`), it then `controls.dev_shoulder` (`"third_left"`) or `controls.dev_free_camera` (`"free"`) would. Empty: none. |
| `debug.test_run` | `""` | `HALO_TEST_RUN` | Test only, with `system.dev_mode`: start this TEST RUN list (`test-runs/<id>.txt` in the data root) once the main menu has loaded. Empty: none. Refer to "DEV MODE and TEST RUN". |
| `debug.test_run_auto` | `""` | `HALO_TEST_RUN_AUTO` | Test only, for the automated tests of TEST RUN: the verdicts to give, each after that many seconds with the test ready, cycling, for example `"PASS:6,FAIL:6,NOTE:6,SKIP:6"`. With `OWNER` in it (`"OWNER,PASS:6"`) PASS and SKIP are pressed on the first pad as BACK + A and BACK + Y, and the run goes the way a run by hand goes: the preflight of `tools/ae_test/preflight.py --owner`. Empty: none. |
| `debug.exit_after` | `0.0` | `HALO_EXIT_AFTER` | The game stops after this number of seconds (from when its window opens; with `debug.null_renderer`, or no display, from its first frame; a dedicated server stops as `quit` stops it). `0`: never. |
| `debug.screenshot_directory`, `debug.screenshot_every`, `debug.screenshot_format` | `""`, `0`, `"bmp"` | `HALO_SCREENSHOT_DIR`, `HALO_SCREENSHOT_EVERY`, `HALO_SCREENSHOT_FORMAT` | The game writes each Nth frame to this folder as a BMP file, or a PNG file with `"png"`. |
| `debug.record_seconds` | `0.0` | `HALO_RECORD_SECONDS` | Record this number of seconds (as F9 does) from the first frame of play, a map other than the main menu's, one time. `0`: never. |
| `network.report_hosted_games` | `true` | `HALO_NET_REPORT_HOSTED` | The stats of the games this machine hosts: a listed game's carnage report, its Delta Stats (`network.report_events`) and the host's own players' claims of their lines. `false`: none of them are sent, and the game stays listed (`network.list_hosted_games`). On the Privacy screen (Gearbox menus). |
| `discord.presence` | `"off"` | `HALO_DISCORD_PRESENCE` | What Discord shows: `"full"` (game type, map, score, players, time, pictures), `"minimal"` (only the application's name) or `"off"`. Arena Evolved: off until it has a Discord application of its own. Network Setup in the PC menus. |
| `discord.show_server_name` | `true` | `HALO_DISCORD_SHOW_SERVER_NAME` | `true`: Discord shows the name of the network game. |
| `discord.show_join` | `true` | `HALO_DISCORD_SHOW_JOIN` | `true`: while this machine hosts a public game (in the server browser, no password), Discord shows a Join game button. |
| `debug.screenshot_window` | `false` | `HALO_SCREENSHOT_WINDOW` | `true`: those screenshots are of the window as shown, with the overlay's screens (Online Games and others) on the frame. |
| `debug.hidden_window`, `debug.null_renderer` | `false` | `HALO_HIDDEN_WINDOW`, `HALO_NULL_RENDERER` | `true`: no visible window, or no graphics. |
| `debug.frame_hitches` | `0` | `HALO_FRAME_HITCHES` | Log each frame in a map's first minute that comes more than this many milliseconds after the one before it, then how many there were: the measure of what was still made in play. `33` is two frames at 60 Hz. `0`: none. |
| `debug.draw_every_shader` | `false` | `HALO_DRAW_EVERY_SHADER` | Draw a map's first frame first, unseen, through every shader its tags hold, so its shader list (`display.prepare_shaders`) has them all: how `tools/shader_keys.py` makes the stock maps' list. Based on work by goatbutt and the OpenH1 team. |
| `debug.gpu_stats`, `debug.gpu_trace_frame`, `debug.gpu_trace_constants`, `debug.gpu_dump_shaders`, `debug.texture_dump_directory`, `debug.texture_log`, `debug.gl_debug`, `debug.texture_no_cache` | off | `HALO_GPU_STATS`, `HALO_GPU_TRACE`, `HALO_GPU_TRACE_CONSTANTS`, `HALO_GPU_DUMP_SHADERS`, `HALO_TEXTURE_DUMP`, `HALO_TEXTURE_LOG`, `HALO_GL_DEBUG`, `HALO_TEXTURE_NO_CACHE` | Tools to find problems in the graphics: counts for each frame, all the GL state of one frame, the GLSL code, the textures. |
| `debug.discord_log` | `false` | `HALO_DISCORD_LOG` | Log each activity sent to Discord, without the invite. |
| `debug.menu_open` | `""` | `HALO_MENU_OPEN` | Start on this screen of the menus (`main_menu/settings_select/...`, as `port/assets/menus` names it), a player profile being edited, to look at it. |
| `debug.gpu_skip_vertex_shaders`, `debug.gpu_debug_expression`, `debug.gpu_debug_flat`, `debug.gpu_debug_texture0` | off | `HALO_GPU_SKIP_VS`, `HALO_GPU_DEBUG_EXPR`, `HALO_GPU_DEBUG_FLAT`, `HALO_GPU_DEBUG_T0` | Tools to find problems in the graphics: skip the draws of a vertex shader, or replace the output of all pixel shaders with a GLSL expression (for example `t0.rgb`). |
| `debug.network_test`, `debug.network_test_start`, `debug.network_test_kill`, `debug.network_test_score`, `debug.network_test_time_limit`, `debug.network_test_shoot`, `debug.network_test_vehicle`, `debug.network_test_pickup`, `debug.network_test_pickup_weapon`, `debug.network_test_public`, `debug.test_input` | off | `HALO_NETWORK_TEST`, `HALO_NETWORK_TEST_START`, `HALO_NETWORK_TEST_KILL`, `HALO_NETWORK_TEST_SCORE`, `HALO_NETWORK_TEST_TIME_LIMIT`, `HALO_NETWORK_TEST_SHOOT`, `HALO_NETWORK_TEST_VEHICLE`, `HALO_NETWORK_TEST_PICKUP`, `HALO_NETWORK_TEST_PICKUP_WEAPON`, `HALO_NETWORK_TEST_PUBLIC`, `HALO_TEST_INPUT` | Automatic tests of system link (`game/network_test.c`). Refer to `NETCODE.md`. |
| `debug.benchmark` | empty | `HALO_BENCHMARK` | A benchmark run, the same each time (`game/benchmark.c`, from Halo Content Evolved): `standard` plays Blood Gulch, Damnation, Sidewinder and Chill Out 15 seconds each (a local Slayer game, the view turning, the player unhurt) and writes the frame rates to `benchmark.txt` in the data folder; or a list of `map:seconds`. |
| `debug.benchmark_bots` | `15` | `HALO_BENCHMARK_BOTS` | The computer players in the benchmark's multiplayer games, 0 to 120 (`bots.count` is put back when the benchmark is done). |
| `debug.benchmark_manual` | `false` | `HALO_BENCHMARK_MANUAL` | The benchmark leaves the player's view to the player rather than turning it. |
| `debug.benchmark_quit` | `true` | `HALO_BENCHMARK_QUIT` | Quit the game once the benchmark is done; `false` goes back to the main menu. |
| `debug.network_test`, `debug.network_test_start`, `debug.network_test_kill`, `debug.network_test_score`, `debug.network_test_shoot`, `debug.network_test_vehicle`, `debug.network_test_pickup`, `debug.network_test_pickup_weapon`, `debug.network_test_public`, `debug.network_test_chat`, `debug.network_test_name`, `debug.network_test_public`, `debug.test_input` | off | `HALO_NETWORK_TEST`, `HALO_NETWORK_TEST_START`, `HALO_NETWORK_TEST_KILL`, `HALO_NETWORK_TEST_SCORE`, `HALO_NETWORK_TEST_SHOOT`, `HALO_NETWORK_TEST_VEHICLE`, `HALO_NETWORK_TEST_PICKUP`, `HALO_NETWORK_TEST_PICKUP_WEAPON`, `HALO_NETWORK_TEST_PUBLIC`, `HALO_TEST_INPUT` | Automatic tests of system link (`game/network_test.c`). Refer to `NETCODE.md`. |
| `debug.virtual_gamepads`, `debug.virtual_gamepad_script` | `0`, empty | `HALO_VIRTUAL_GAMEPADS`, `HALO_VIRTUAL_GAMEPAD_SCRIPT` | Desktop: attach this many SDL virtual gamepads (`0` to `4`), which the game takes for gamepads plugged in, and press their buttons from a script of `<seconds> <pad> <what>` entries separated by semicolons: the seconds from when the network lobby first opens, the pad `1` to `4` (`0`: the keyboard, whose `a` is SPACE and `start` Enter), and a button (`a`, `b`, `x`, `y`, `start`, `back`, `up`, `down`, `left`, `right`, `lb`, `rb`, `lt`, `rt`), `walk` (the sticks move from then on) or `still`. For testing split screen without four controllers, for example `"3 2 start; 6 2 a; 8 0 a; 10 1 a; 11 1 a; 14 0 start"` with `debug.network_test = "host:bloodgulch"`. |
| `debug.network_test_cues`, `debug.network_test_cue_players` | none, `1` | `HALO_NETWORK_TEST_CUES`, `HALO_NETWORK_TEST_CUE_PLAYERS` | Console lines a test runs at their seconds, from the first tick that many players are in (`"<second> <line>\|..."`; not on the web). |
| `debug.bot_trace` | `0` | `HALO_BOT_TRACE` | Every this many seconds, each bot's state is written to the log: where it is and where it goes, its path, its target and its weapon. `0`: never. |
| `debug.bot_vehicles` | `1` | `HALO_BOT_VEHICLES` | Bots and vehicles: `0` they leave them alone, `1` they take a Warthog's or a turret's gun, ride with a teammate and, on the open maps (Blood Gulch, Sidewinder, Ice Fields, Infinity, Death Island), or on a map with a nav file of vehicle routes, drive a Warthog or Ghost, `2` they drive on every map (a test, not good enough to play yet). |
| `debug.bots_drive_classic` | `false` | `HALO_BOTS_DRIVE_CLASSIC` | Bots at a vehicle's wheel drive by the 0.8 rules (full speed until a few units before a sharp turn). Off, they plan their speed ahead of corners (slower the sharper and nearer the turn) and of their goal, and coast or brake to it, with a throttle set by the vehicle's own top speed; near a corner that is not sharp they aim past it; with the way ahead and both sides blocked they crawl; wedged twice within 20 seconds they give up the goal for a new one; and a vehicle's route avoids the walkable pieces where drivers wedged or crashed twice or more earlier in the game (each game starts with none; `bots: ev=drive_wedge_learnt`). Read each tick: the dev console's `config debug.bots_drive_classic on\|off` switches it mid-game. `debug.bot_events` logs both modes' `bots: ev=drive_stats` counters (drive time, distance, bumps, backing-offs, wedges, time stuck, bots getting in and those getting in a moving vehicle) once a minute. |
| `bots.drive_obstacles` | `true` | `HALO_BOT_DRIVE_OBSTACLES` | Bots at a vehicle's wheel know the map's scenery: every placed scenery object with a collision model (a rock, a tree, a bush, a base piece, whatever its size; not machines, doors or gates) is noted when the map is ready (`ev=drive_obstacles count=` with `debug.bot_events`). A driver's route pays more for passing within the object's radius, the vehicle's half-width and a margin of it (people and bots on foot are not changed), its aim point is shifted to the side clear of an object its line to the next point would cut (`ev=drive_dodge`), and a second, low set of look-ahead rays (objects only) sees low rocks. Off, driving is as before; read each tick, so the dev console's `config bots.drive_obstacles on|off` switches it mid-game. |
| `bots.learn_map` | `true` | `HALO_BOT_LEARN_MAP` | Bots keep what they learnt of a map from game to game, in the config folder's `bots_learnt/<map>_<hash>.txt`, one file a version of the map (its first line names the map file and its hash: a changed map starts again; a file of the name before 1.0, `<map>.txt`, is taken up when it is this version's). Pieces of the walkable surfaces where drivers wedged or crashed make a driver's route pay more from the start of the next game; pieces where bots on foot stood stuck (from several bots or games) make a route on foot pay more to walk onto them, a cost and never a wall; a jump a person on this machine landed, rising or dropping 0.8 units or more, and lived 5 s after is a link the bots may take from the next map load (only when it beats the walk), dropped when the bots keep missing it. Only games with bots on this machine count (a client's game, or a map without bots, learns nothing), and a game you leave before its end still counts. What stops happening fades game by game. `bots: learnt:` lines in the log. Off: nothing is read or written; switched off mid-game, the costs already loaded stay until the next map. |
| `bots.nav` | `true` | `HALO_BOT_NAV` | Bots use a map's hand-placed nav file when it has one (`port/assets/bot_nav/<map>.txt`, built in; a file of the same name in the config folder's `bot_nav` folder is used in its place): routes the drivers follow to far goals (a point's speed and corner radius kept), keepouts (rocks, trees) every driver's route goes round, and links and avoids on foot. A map without a file plays as before. `bot nav:` lines in the log. Off: no file is used. |
| `debug.bot_links` | `true` | `HALO_BOT_LINKS` | Bots take teleporters and the map's layout jumps (`bot jump` lines) on their way when that is shorter. `false` for tests of how they do without: the teleports are still counted on halo.log's `bots: travel` line. |
| `debug.bot_hints` | `false` | `HALO_BOT_HINTS` | For map layout authors: the map's layout header line, each of player 1's jumps as a ready `bot jump at ... to ...` line and a `bot avoid` line where player 1 crouches still a second are written to the log. |
| `debug.arena_audit` | `false` | `HALO_ARENA_AUDIT` | Once the AE gametypes are seeded (the first time the game lists the gametypes), every field of each seeded gametype as its file has it (the whole variant: each flag bit, the engine's own fields, the PC options, AE's extra bytes) and of each stock gametype it can be built from is written to `z/arena_audit.tsv` in the save root, a row each; `debug.txt` says where. `tools/ae_gametype_audit.py` turns it into a report, or compares two of them (`--diff`). |
| `debug.bot_events` | `false` | `HALO_BOT_EVENTS` | Each bot's fight events (target seen, first shot, every shot, hits, melee, strafe changes, crouches, kills, deaths, and its position each second) are written to `debug.txt` as `bot event:` lines; `tools/ae_test/bot_report.py` turns them into tables. |
| `debug.bot_runner` | `false` | `HALO_BOT_RUNNER` | Tests only: in a local game with bots, the host's first local player is played by a bot brain at the game's bot skill (its action is a bot's, not its pad's), so a headless run has a player who fights back. The player stays a person to the rest of the game. Off, the player's own controls. `tools/ae_test/bot_gate.py --scenes temple` plays it. |
| `debug.objective_log` | `` (off) | `HALO_OBJECTIVE_LOG` | The objective modes (capture the flag, oddball and its tag and juggernaut, king of the hill, territories, bomb, search and destroy) write `ae obj:` lines to `debug.txt`, one schema for every mode, from the host only: `events` (flag takes, drops, returns and captures, ball and hill changes, the territories, the bomb's grabs, plants, defuses and blasts, the rounds, a bot's job changes and the objective it does not come nearer), `snap` (+ the score, the clock and where the objective is, each second) or `full` (+ every living player each second: where, health, job, role, goal, distance to the objective, and why). `debug.bot_events` turns on `full`, and adds the objective words (team, mode, job, goal, role, distances, fighting, tether) to each `ev=stuck` line. Players are slot numbers, never names. `tools/ae_test/obj_report.py` turns the lines into tables, and `--check` tests them against the format (`port/linux/game/ae_objective_log_rules.c`). |
| `debug.match_film` | `off` | `HALO_MATCH_FILM` | A match film for each game this machine hosts: one text file per game in the `films` folder of the config folder (`film-<date>-<time>-<map>-<mode>-<process id>.txt`), the objective log's lines (`ae obj:`, one schema, the host only) with every player's and bot's position ten times a second (`ev=pos`: where, yaw and pitch, speed, crouch, air, seat, weapon, health and shield) and the game's events: `spawn`, `death` (with its cause), `kill`, `damage` (each hit's amount and what the victim has left), `fire` (shots and hits a second per player), the objective events and the one-a-second `snap` and `ps` lines. `off` writes nothing. `people` records a game once at least one person (not a bot) is in it: a game that began with bots only starts its film when the first person is in it, with a spawn line for everyone alive then (a person who has quit does not count). `all` records every game, one of bots only too (`on` is the same). A film closes when its game ends, when the next game starts, or at exit. Players are slot numbers, never names. `tools/ae_test/match_metrics.py` turns films into JSON. |
| `debug.match_film_budget_mb` | `2000` | `HALO_MATCH_FILM_BUDGET_MB` | The films folder's size in megabytes (at least 100): when a film opens or closes and the folder is over it, the oldest films are removed, never the one being written. |
| `debug.test_gamepads` | 0 | `HALO_TEST_GAMEPADS` | Virtual gamepads (SDL's, up to 4) for tests of split screen: `debug.test_input`'s `menu:` script presses their buttons and sticks as `pad<n>:<button>` (`pad2:a`, `pad1:rs_left`) and takes them out and back with `pad<n>:unplug` and `pad<n>:plug`. |
| `debug.chat_test` | `""` | `HALO_CHAT_TEST` | A script of text chat for the tests (`game/chat.c`): `"<seconds>:<what>[:<text>]"` steps separated by `;`, from when this copy is in a game: `all` and `team` say a line, `server` says one as the host's server, `mute` and `unmute` mute a machine as a moderator does (the host), `localmute` mutes one for this copy, `log` and `close` open and close the log, `type` shows a line being typed. |
| `debug.touch_targets` | `false` | `HALO_TOUCH_TARGETS` | Outlines the tap targets of the menus (item green, value blue, list slot yellow, legend button red, the band beside the slots of a list orange, keys of the on-screen keyboard white), marks where the last finger went down and the last tap landed for 3 seconds, and logs each tap with the target that it hit (for a value, also where it splits into previous and next): to judge the accuracy of touch. |
| `debug.solo_game` | `false` | `HALO_SOLO_GAME` | A system link or split screen game can start with one player, alone on this machine: to test multiplayer maps without a second machine. |
| `debug.network_test_cues`, `debug.network_test_cue_players` | none, `1` | `HALO_NETWORK_TEST_CUES`, `HALO_NETWORK_TEST_CUE_PLAYERS` | Console lines a test runs at their seconds, from the first tick that many players are in (`"<second> <line>\|..."`; not on the web). |
| `debug.log_addresses` | `false` | `HALO_LOG_ADDRESSES=1` sets `true` | `true`: other machines' internet addresses are written whole in `debug.txt` and the console, for debugging your own network. `false`: a public address is written as a tag (`addr#3f2a9c`) that matches up only within one run; local network addresses are always whole. Do not post a `debug.txt` written with this on. |
| `debug.network_latency`, `debug.network_loss`, `debug.network_corrupt`, `debug.network_corrupt_stream`, `debug.network_corrupt_after` | `0` | `HALO_NETWORK_LATENCY`, `HALO_NETWORK_LOSS`, `HALO_NETWORK_CORRUPT`, `HALO_NETWORK_CORRUPT_STREAM`, `HALO_NETWORK_CORRUPT_AFTER` | The game holds all the data that it receives for this number of milliseconds, ignores this percentage of the datagrams, and damages this percentage of the datagrams it receives, and this percentage of its reads of streams, at random (bytes changed, cut short, stretched or replaced), from this many seconds after the start. Use the first two to test the netcode as on the internet, and the others to test that nothing another machine sends can crash the game (a damaged stream is closed, so a little goes a long way; a host's messages to its own client are damaged too, so start damaging once the game has started). |
| `debug.riding_damage_speed`, `debug.riding_teleport_step`, `debug.riding_moved_alone`, `debug.riding_transition_leash`, `debug.riding_look_carry`, `debug.riding_air_grip` | `0`, `4`, `0.25`, `0.25`, `true`, `0.045` | `HALO_RIDING_DAMAGE_SPEED`, `HALO_RIDING_TELEPORT_STEP`, `HALO_RIDING_MOVED_ALONE`, `HALO_RIDING_TRANSITION_LEASH`, `HALO_RIDING_LOOK_CARRY`, `HALO_RIDING_AIR_GRIP` | Calibration of `network.vehicle_riding`: the closing speed in world units a tick above which a vehicle still hurts a player who just left it (`0`: twice the player's run and jump speed); the move in one vehicle update taken for a teleport, whose riders are put in the air from the vehicle with their motion kept; how far a rider may have been moved by something else before it is put in the air the same way; the host-only position allowance in world units during takeoff and landing disagreement, never a velocity allowance or an extension of accumulated movement (non-finite or negative: `0`); whether the vehicle turns the rider's view; how much, each tick, the motion of a player in the air over the vehicle they left may change to follow its turns and its speed back up to the speed they jumped with (inside a vehicle that encloses them, any speeding up), in world units a tick (`0`: none); a slowing vehicle is followed at once, so it never carries them ahead of it, and on an open deck one that speeds up leaves them behind. The riding tunables stay settings because they may still be tuned. A negative or non-finite damage speed, teleport step or moved-alone distance falls back to `0`, `4` or `0.25`, respectively. Taken when a map or a saved game loads; in a network game a client uses the host's values, all but the transition leash, once the host has sent them. |
| `debug.riding_enclosure_grace_ticks` | `4` | `HALO_RIDING_ENCLOSURE_GRACE_TICKS` | Calibration of `network.vehicle_riding`: how many player ticks in a row a player standing inside an enclosed vehicle (a ceiling within a jump and the vehicle's own floor under them) may miss that test while sliding about before the vehicle counts as open again, `0` to `30`; a fraction is cut off, a value that is not a number is `4`. Taken when a map or a saved game loads; in a network game a client uses the host's value. |
| `debug.voice_test` | `false` | `HALO_VOICE_TEST` | Automatic tests of voice chat: a tone replaces the microphone, and each voice that the game hears is written to the log once each second. |
| `debug.sample_seconds` | `0.0` | `HALO_SAMPLE` | The 64-bit ARM and 64-bit x86 builds only. The host writes to the log, this often in seconds, where each game thread is: its program counter and frame chain, to find where the game spends its time or stops. `0`: never. |
| `debug.memory_watch` | `true` | `HALO_MEMORY_WATCH` | The 64-bit ARM and 64-bit x86 builds only. `true`: the host notices the game's writes to cached textures and vertices by page protection. `false`: it compares page contents once a frame instead, which is slower. |
| `debug.telnet_console`, `debug.telnet_console_port` | `false`, `2323` | `HALO_TELNET_CONSOLE`, `HALO_TELNET_CONSOLE_PORT` | The game listens on 127.0.0.1, on this port, for a script console (connect with telnet). The console has no password, so only this computer can reach it. |
| `debug.profile_record`, `debug.profile_record_when`, `debug.profile_memory` | `false`, `"start"`, `256` | `HALO_PROFILE_RECORD`, `HALO_PROFILE_RECORD_WHEN`, `HALO_PROFILE_MEMORY` | Profiling builds only (`configure.py --profile`). Record without a command; `"start"` records from the first frame until the first map change, `"game"` records each game outside the main menu. Memory is 4–1024 MB. Numbered `profile_<stamp>_<role>.part<n>.json` files remain in `profiles/` after recording. Refer to "Profiling builds" in the main README. |


With Mesa drivers, the game sends its GL calls through the GL thread of
Mesa. To stop this, set the environment variable `mesa_glthread=false`.

## MCC maps

To share one MCC library across desktop installations, set `mcc_maps` in
each installation's `[paths]` section to the same folder. Downloading or
removing a package there affects every installation using that folder.
Steam Workshop discovery still uses `paths.steam`.

Halo 1 MCC packages use a separate `mcc_maps` folder and MCC-owned readers,
conversion, rendering and script adapters. On desktop, **Steam Discovery** finds
installed Workshop packages. Android and browsers can import local packages.
**Campaign Missions** uses a campaign's authored mission order. In co-op the host
advances the campaign. Both settings are on by default and respect saved choices.
See [MCC maps](../../docs/mcc_maps.md) for supported formats, resources and limits,
[MCC previews](../../docs/reading/mcc_level_previews.md) for menu discovery, and
[browser imports](../../docs/reading/browser_imports.md) for browser storage.

A Steam Workshop map shows its publisher: the Steam name of the account that
published the item, who may not be the map's original maker.

- The lobby: "Publisher:" and the name under the map's name, cut short with
  "..." to stay one line. A player still downloading the map sees it too, and
  so does the lobby of a game under way before joining it, when this machine
  has the map.
- The MCC map lists (multiplayer and campaign): "Publisher" and the name under
  the map's description, which is cut short above them, and under a Workshop
  item's folder. A collection's folder holds several makers' maps and shows
  none.

Steam is asked once a run, without signing in, so the name shows a moment
after the map is shown, and not at all offline or in the web build (Steam
does not answer a web page's requests).

All map families use network version 46 (camera mode 32745). Games
advertise 44 by default, so players on versions 44 and 45 can join.
For version 43 players, set `network.advertise_version` to 43. MCC maps
require at least 44 and enemy vehicle entry at least 45. See
[Versions](NETCODE.md#versions). MCC content identity, sharing
consent and load-progress checks remain separate from the existing Xbox/CE paths;
see [the network agreement](NETCODE.md#opence-network-agreement).

## Updates

From 0.4.3, a release of Arena Evolved can update itself on Linux and on
Windows. Only the builds of a release (the downloads of the
[Releases](https://github.com/PeterRichardsonGolf/Halo-CE-Arena-Evolved/releases)
page, which GitHub Actions makes from the tag of the release) look for a new
version. Other builds never look: builds that you make yourself, the builds
of a branch (`<version>-dev`), nightlies, the macOS application and the
Android app (its updater, `Updater.java`, stays off).

At start-up, the game asks GitHub for the last 10 releases of Arena Evolved
(`GET https://api.github.com/repos/PeterRichardsonGolf/Halo-CE-Arena-Evolved/releases?per_page=10`).
The request has no identifier, no statistics and no settings: only the
user agent, `ArenaEvolved/<version> (<system> <processor>)`. The game does
not wait for the answer. It takes the newest `v*` release that is not a
draft (all releases of Arena Evolved are pre-releases). If that release is
not newer, the game does nothing.

If the release is newer, the game asks: "Do you want to update?"

- Select "Yes" to update. The game downloads the release for this platform,
  replaces its files and starts the new version. The old files get the
  extension `.old`. The new version deletes them.
- Select "No" to continue. The game asks again at the next start.
- Select "Do not ask again", then "Yes", to stop the questions. The game
  writes `auto = false` in the `[update]` section of `config.toml`. To get
  the questions again, set `auto = true`.

Under gamescope (the Game Mode of the Steam Deck), the game does not ask,
because a system dialog stops the game there. The game writes the new
version in the log. To update, start the game from the desktop, or set
`update_answer = "yes"` in the `[debug]` section of `config.toml`.

The game downloads through HTTPS. It examines the certificate of the server
against the certificate authorities of the system: on Linux, the bundle of
the distribution (`src/posix_update.c`, with Mbed TLS); on Windows, the
certificate store of Windows (WinHTTP). The folder of the executable must
let the game write to it.

The game installs only files that the release key of Arena Evolved signed.
First, it reads the list of update files of the release (`updates.json`)
and examines the signature of the list (`updates.json.sig`). Then it
downloads the zip that the list gives for this platform
(`arena-evolved-<version>-linux64.zip` or `-windows64.zip`) and examines its
size and SHA-256 against the list. If a check fails, the game keeps its
files and continues.

The update replaces the files at the top of the folder of the game, and the
files in `packs/`, `voices/` and `sounds/` (`src/ae_update.h`). It never
changes other folders: `data/`, `logs/`, `maps/` and your own files stay as
they are.

The 64-bit ARM build downloads `halo-linux-arm64-release.zip` (or
`-debug.zip`), not the x86 build. The 64-bit x86 build downloads
`halo-linux-x86_64-release.zip` (or `-debug.zip`).
## NVIDIA threading

On Windows and Linux, the game requests NVIDIA OpenGL threaded optimisation
at startup. This can reduce stalls. To leave the decision to your driver,
set `nvidia_threading = "auto"` under `[display]` in `config.toml` and restart
the game. Set it to `"on"` to request threading again. An upgrade keeps an
existing choice. `HALO_NVIDIA_THREADING` overrides the file for one launch.

On Windows, the game sets Threaded optimisation for `halo.exe` in a temporary
NVIDIA profile. It removes that profile after graphics start and checks
for interrupted startup on the next launch. It leaves global settings and
existing application profiles alone. If you already have a profile for
`halo.exe`, use **NVIDIA Control Panel → Manage 3D settings → Program
Settings** to change Threaded optimisation for that profile. The same
profile can apply to copies of `halo.exe` in different folders.

On Linux, the game sets `__GL_THREADED_OPTIMIZATIONS=1` during graphics
startup only. A value supplied by your launcher takes precedence.

## Frame rate

The game calculates its world at 30 Hz, as on the Xbox. On the Xbox, the
game showed one frame for each calculation (tick). This port shows one frame
for each refresh of the display, for example at 60, 120 or 240 Hz.

Each frame shows the world between the last two ticks
(`game/render_interpolation.c`):

- After each tick, the game keeps the camera, the position of each part of
  each object, and the first-person weapon.
- Each frame mixes the last two ticks. The mix agrees with the time since
  the last tick.
- Rotations use quaternions. Positions and scales are linear.
- A teleport, a respawn or a cut of the camera does not mix. It jumps.
- An object whose pose changes at once (an actor waking, a model swapped:
  a part of it moving further in a tick than any limb does) is not mixed
  either. A part moving steadily, however fast (it moves about as far, and
  the same way, as it did the tick before), is mixed: a30's lifepod sheds its
  airbrakes as it falls, and the whole pod, with the camera that follows it,
  had stepped once a tick.
- A cut the scripts make (a cinematic's camera set to another point at
  once, a timed move finished immediately, an animated camera started,
  the scripted camera turned on or off)
  starts a new shot: for that tick the camera and every object are drawn as
  the tick left them, as the Xbox drew them. Mixed, the camera swept from
  one shot to the next when they were too close to tell for a cut (the
  Captain's bridge in a10's opening), and what the script moved for the new
  shot slid there (Sergeant Johnson's next walk).
- The first-person weapon's animations the game starts without blending
  into them (a melee, the weapon readied or overheated) are not mixed into
  either: the pose cuts, as on the Xbox. Mixed, the shotgun's melee swept
  the gun and the arm across the view.
- After a long frame (several ticks in one frame), the camera mixes the
  last tick only, as the objects do.
- In cinematics, a camera that moves with an object (the lifepod in a30,
  a Pelican) moves with the object as it is drawn.

Thus the frames are one tick (33 ms) after the calculation. The calculation
does not change.

The direction of the view is an exception. The game reads the mouse and the
sticks in each frame. In first person, on foot, each frame points the view
where the player aims at that time (`display.direct_camera`). Thus the view
turns in the frame that the mouse moves. In a vehicle and in cinematics, the
view mixes as the other things do.

To get 30 frames each second, set `display.interpolation = false`.

When the GPU is slower than the game, the frames come at the GPU's pace,
evenly: each frame waits until the GPU has finished the frame three before
it (`display.frames_in_flight`). Without the wait, a driver queues frames up
to its own limit and then stops for several at once: on Intel graphics on
Windows, measured on a large Custom Edition map, a frame of 50 to 60 ms
every sixth frame, which looks like 15 frames each second where the mean
is 80. With the wait the same machine drew 108 to 142 frames each second,
with one frame of more than 33 ms in a minute instead of about 300.

To see the frame rate:

1. Push \` to open the developer console.
2. Enter `display_framerate true`.

Or set `display.show_fps` (Video Setup > Graphics' SHOW FRAMES, which on Android is
where the console is not at hand), which turns on the same counter.

In the game of another host, the console runs only the commands that change
nothing of the game (such as `display_framerate`), and the game puts back
cheats, the game speed and the settings of the drawing that show more of
the world (such as `rasterizer_wireframe`). Refer to `NETCODE.md`.

The frame rate shows at the bottom right of the screen. It is the mean over
half a second.

## Field of view

Video Setup's FOV AND VIEW screen sets the field of view of the
first-person view (`display.fov`) and of the weapon and hands
(`display.viewmodel_fov`), from 80 to 150 degrees in steps of 5. It sets
the reticle's size too (`display.reticle_scale`) and can hide the weapon
(`display.viewmodel_visible`). DEFAULT, the setting's `0`, keeps the stock
view. `config.toml` takes any angle from 20 to 150.

- An angle is across the screen at 16:9. Another shape keeps the same
  angle up and down, as the stock view does.
- The field of view applies on foot in first person only. Vehicles, death,
  cinematics and scripted cameras keep their own view.
- A scope's zoom levels keep their stock view: the extra width fades out as
  the zoom comes in. A view narrower than the stock one narrows the zoom
  too.
- By default the reticles scale with the view, so that they stay on the
  aim. The scopes' pictures keep their place.
- RETICLE (`display.reticle_scale`) sizes the reticle itself instead: 50%
  to 200% of the stock reticle in the menu, 25% to 400% in `config.toml`,
  the same at any field of view, a vehicle's too. The scopes' pictures keep
  their place in either mode.
- By default the weapon keeps its stock view when the world is wider:
  arms and a gun right against the camera stretch at a wide angle.

LEGS (`display.first_person_legs`) draws your own body in first person
from the waist down, so you see your legs when you look down, walking,
running and crouching as everyone else sees them. It is the body others
see, posed as they see it: the upper body is folded away, and the body is
set back behind the eye as far as keeps the open waist below the view
(the way Halo 2 keeps its first-person body's open top out of sight), more
the further down you look. It is drawn with the world's camera, so it keeps
its place and size at any field of view. Hit boxes, markers and everything
the game does with the body are unchanged.

Only this machine's view changes. Nothing the machines send each other
changes, so players with different settings play together.

## System link

The Xbox game lets 16 players on 4 machines play a system link game. This
port lets up to 128 players on up to 128 machines play. Each machine can
have up to 4 players (split screen).

- `include/halo_port_limits.h` sets the limits.
- `include/halo_port_capacity.h` sets the memory for the limits. The game
  state is 16 MB at `0x81A00000` (3.3 MB on the Xbox). The pools of objects,
  effects, particles, contrails, lights and sounds are also larger.

Obey these rules:

- All the machines in a game must use a build with the same limits.
- The port uses protocol version 2. It does not see the Xbox game or older
  builds of the port. They do not see the port.

These are the differences from the Xbox:

- The host waits up to 60 seconds (15 seconds on the Xbox) for the other
  machines to load the map.
- If a machine does not read the messages of the host for two seconds, the
  host removes it from the game.
- The saved games contain all the game state. Thus a saved game is 16 MB.
  Saved games from older builds of the port do not operate.
- In campaign and in games of up to 16 players, the game removes garbage
  (bodies, dropped weapons) as on the Xbox. In larger games, it keeps more
  garbage, in proportion to the players.
- The lobby shows the local machine and the first three remote machines.
  The other machines are also in the game.
- In free-for-all games, each player is a team.

The gametype's options from ARENA OPTIONS and the indicator options
(FALL DAMAGE, HEALTH, NO SPREAD, PRE-GAME COUNTDOWN, PRACTICE MODE, TIMERS,
TRAINING) go to every machine with the gametype. A machine of this port
plays and shows them all. A machine of another build (OpenCE,
ChupathingyCE) keeps its own display and its own shots' spread, but the
host decides what it can: it respawns items for PRACTICE MODE, and it holds
every machine to the PRE-GAME COUNTDOWN. During the countdown the host
refuses a client's own moves and its hits made before the countdown ends,
and keeps the client's player at its spawn. Refer to "PRE-GAME COUNTDOWN"
in `NETCODE.md`.

VEHICLES DESTRUCTIBLE (GAME OPTIONS > VEHICLES; bit 11 of the gametype's
flags, `game/ae_vehicle_death.c`) is the host's: only the host deals
damage, so it alone decides that a vehicle takes explosives' damage, holds
at 0 while someone rides in it, dies, and is cleared 10 seconds later. A
client's copy dies by the host's object state (its dead bit), so OpenCE
and ChupathingyCE players see the vehicle die and the wreck go, without the
explosion that an Arena Evolved client plays. The stock multiplayer
vehicles get their health from a table by their tag (these ratios:
warthog 2 rockets, ghost, banshee and gun turret 1, scorpion 2-3).
The vehicle damage pack (`packs/ae_vehicle_damage.aepack`, a pack of tags
only: `game/ae_vehicle_pack.c`, docs/weapon-packs.md) adds the look on each
machine that has it: the damaged smoke and fire where the machine knows a
vehicle's health (the host, a local game), and on every machine TSC:E's
explosion beside the map's, the parts coming off and the burning wreck (a
scenery made by each machine, the dead vehicle's child, never sent over the
network). A machine without the pack shows the basic death.

Linux, Windows and Android machines can play in the same game. Each machine
simulates the players from the same inputs, and the host does not correct
all of the game. Thus each machine must calculate the same floating-point
results, and all the ports:

- Compile without fused multiply-add (`-ffp-contract=off`).
- Use the math functions of musl (`port/include/halo_math.h`,
  `port/third_party/musl-math`), not the math functions of the system.

### Connect by IP

In **Multiplayer > Join Game > LAN**, select **Connect by IP**, enter the
host's IPv4 address, and select **Connect**. Use this when the game does
not appear in the LAN list, for example over a routed VPN such as
WireGuard. The host must be reachable on UDP and TCP port 5150. This
option is available on native builds, not in the browser.

If the match is already under way, its preview opens first. On each extra
controller, press **Start** and choose a profile, then select **Join Game**
to enter the match together.

### Play on one computer

More than one copy of the game can play on one computer. Each copy must
have a different loopback address. A copy with an address gets no
broadcasts. Thus each copy must send its broadcasts to the other copies.

For a host and two clients, enter these commands in three terminals:

```sh
HALO_NET_ADDRESS=127.0.0.200 HALO_NET_BROADCAST=127.0.0.201,127.0.0.202 build/linux/halo
HALO_NET_ADDRESS=127.0.0.201 HALO_NET_BROADCAST=127.0.0.200 build/linux/halo
HALO_NET_ADDRESS=127.0.0.202 HALO_NET_BROADCAST=127.0.0.200 build/linux/halo
```

Do not give 127.0.0.1 to a copy. Each copy gets to its own address through
127.0.0.1. Linux and Windows send all of 127.0.0.0/8 to the loopback
interface.

### Test with many machines

`tools/system_link_bots.py` adds simple machines to a game. Each machine has
one player. The machines obey the system link protocol, but they do not
calculate the game. By default their players stand still.

1. Start a game on the host.
2. Enter `python tools/system_link_bots.py --host 127.0.0.200 --machines 127 --start`.

Each machine uses its own loopback address, from 127.0.0.2. The option
`--start` starts the game when all the machines are in the lobby. If the
host has no `network.address`, do not give `--host`.

Add `--move` to make the players move. Each machine then sends its player's
input to the host every tick, as a real client does. The players run, strafe,
turn, jump and crouch in random patterns (`--seed N` picks other ones). Add
`--fire` to make them shoot in bursts too. The host moves the players from
this input. Their shots do not hurt anyone, because the bots do not report
hits. The bots do not aim, follow paths or pick up items.

## Internet play

Machines with an invite link can play system link on the internet. This
project has no server.

When a copy of the game starts to host a system link game, it makes an
invite link: `halo://join/<64 hexadecimal digits>`. The game writes the link
to the standard error. With `network.copy_to_clipboard` set to `true`, it
also puts the link on the clipboard; INVITE LINK in the Gearbox menus'
Server Settings copies it at any time. The game reads the clipboard only when you paste (PASTE
LINK, Ctrl+V), or when `network.join_from_clipboard` is `"ask"` or
`"always"`. The links of older
versions of the game (44 digits) do not operate. The game writes a message
when it gets one.

To join a game, do one of these steps:

- Open the link. The game is the handler of `halo://` links. If the game
  already operates, the new copy gives the link to it and stops. A key in a
  file that only the user can read (`halo-ce-universal.key` in
  `$XDG_RUNTIME_DIR`, else `~/.halo-ce-universal.key`; on Windows in
  `%LOCALAPPDATA%`) encrypts the link, so the programs of other users cannot
  read it.
- Copy the link and select PASTE LINK in Join Game's Direct Link. With
  `network.join_from_clipboard` set to `"ask"` or `"always"`, going to the
  game after copying the link is enough.
- Enter `halo <link>`.
- Accept a Discord invite. Refer to "Discord".

The game also takes the address of the web build's page with an invite
(`https://halocombatevolved.com/?join=<64 digits>`), as a link.

When the machines connect, the game of the host shows in Multiplayer,
System Link. Join the game as on a local network. System link on a local
network does not need an invite.

### Browsers

The web build ([port/web/README.md](../web/README.md)) plays internet games
with the Linux, Windows and Android builds: it hosts and joins by invite, and
the server browser lists its public games and theirs. A browser has no UDP
socket, only WebRTC, so a native build takes a browser's WebRTC on the port
of its tunnel (`network.tunnel_port`), as little of it as one data channel
needs (`src/p2p_webrtc.c`):

- ICE: the native build is an ICE-lite agent. It answers the checks of the
  browser, and the browser chooses the path. The credentials come from the
  secret of the session, which both machines have. Until the browser
  connects, the native build sends STUN indications to the addresses of the
  browser, which open its NAT to the checks of the browser.
- DTLS 1.2 (`src/posix_dtls.c`, Mbed TLS: `port/third_party/mbedtls`): the
  native build is the server, with a certificate that it makes when it
  starts (ECDSA P-256). Each machine sends the SHA-256 of its certificate in
  its signalling messages, which the token seals and the proof of the
  session authenticates; the other machine accepts only that certificate.
- SCTP, over DTLS: the browser opens the association, and one data channel,
  agreed before (unordered, without retransmissions), carries the packets of
  the tunnel. They are sealed as on UDP, and KCP makes the streams reliable
  as on UDP.

Two browsers connect to each other with their own WebRTC. There is no relay:
as between native builds, two networks that do not let a direct connection
through (some company and school networks block WebRTC) cannot play
together.

### Text chat

Network games have a text chat, as the PC version had. Press T
(`controls.chat`) to type a line to all the players, or Y
(`controls.team_chat`) to type one to your team (in a game without teams,
to all the players). While you type, Tab changes who the line is to, in
turn: all the players, your team, or your vehicle (the players riding in
the vehicle you ride in, whatever the map's vehicles are, Custom Edition
maps' too; on foot, only you see it). Enter sends the line, Escape cancels
it. While you type, your player does not move.

With a controller, D-pad Up opens an on-screen keyboard at the bottom right
(on Android, at the bottom in the middle) for a line to all the players:
the left stick (or D-pad Left and Right) moves between the keys, A types
the key, X deletes, Y switches capitals, D-pad Up and Down change who the
line is to (all the players, your team, your vehicle), Start sends the
line, and B closes the keyboard (the button that closed it does nothing in
the game until you let it go). Its last row has Aa (capitals), #+= (the
symbols), space, DEL and SEND. In a browser on a phone or tablet, the touch
controls' Chat button opens it, a tap on a key types it, and a tap anywhere
else closes it: the touch controls hide while it is up. On Android, the
touch controls' Chat button brings up Android's own keyboard instead: Enter
sends the line, and back or a tap above the keyboard cancels it (the touch
controls hide while it is up too). While either keyboard is up the
controller and the touch controls move nothing in the game. The face buttons are the same places on
other controllers (on a PlayStation controller: Cross types, Square
deletes, Triangle switches capitals, Circle closes).

The lines show above the motion sensor, in a column a little over half the
screen wide: a long line wraps onto the next rows, and the line you type
shows its end when it is wider. The player's name is in the colour of
their team (blue in a game without teams), the text in a pale blue, and the
host's notices in a pale gold; WHITE in CHAT TEXT in Settings > Video
Setup > Multiplayer HUD (`display.chat_style`) draws them all white, as
Custom Edition does. A line to the
team says "(team)" after the name, one to the vehicle "(vehicle)". The
lines go after ten seconds; while you type, the last six rows show. Where
the touch controls are (Android, and a browser whose touch controls you
use), the lines go at the top left, the newest highest. They move under
the kill feed, pickups and lap count when these share the corner. If space
is tight, the newest message shows its first rows until the feed clears.
In split screen,
each player's view shows the lines that player hears, and the first player
types. No line shows, and none can be typed, in a menu, in a cinematic or
while the HUD is hidden; opening a menu ends the line being typed. In
network co-op only a menu hides the chat: the players can talk through the
cinematics (above the letterbox's bars) and while a level's scripts hide
the HUD; in split screen, the one view a cinematic shows has the line any
of its players types. The touch controls hide in a cinematic, so their Chat button opens
nothing then; a keyboard's or a controller's does. Joining a network game
starts with no lines; they stay from a round to its carnage report, the
lobby and the next round. A line holds up to 63 bytes of UTF-8, or 21
three-byte Chinese characters. The game leaves `|` and control characters
out of typed text. `debug.txt` gets every line. Hosts send older players
ASCII, using short emoticons for common emoji and a question mark for
other non-ASCII characters. When the host only supports ASCII, the sender
sees a notice and everyone gets the ASCII version. Commands starting with
`!` must use ASCII on these hosts.

In a game in progress the host announces when another player finishes
loading or leaves, including after a disconnect. Players already present
at the start of a round enter together without join notices. With chat
hidden, joins are silent and departures use the usual HUD quit message.
Important host notices, such as the message of the day, still appear in red.

Between rounds the players talk too: at the carnage report, and in the
game's lobby until the next round starts (the dedicated server's map vote
and the host's SELECT MAP among its screens). The lines show at the bottom
left of the screen, below the menus' line and left of their buttons. On
the player list and map vote, four rows stay visible. Page Up and Page
Down scroll back and forward through chat. You can also turn the wheel
over the messages or drag them on a touchscreen. New messages leave your
place alone until you scroll back to the bottom. Typing takes one row and
sending or cancelling gives it back. T and Y type a line there, except while
you type in a menu's text box. Tab changes it between all players and your team, as
no one rides a vehicle there. At the carnage report a controller's D-pad
Up opens the on-screen keyboard, and on Android the report's CHAT button
brings up Android's keyboard (the lines go at the top left while you type);
in the lobby the D-pad moves through the menus, so it opens nothing.
`!endgame`, `!yes` and `!no` wait for the next round, and so does a
dedicated server's `!switch`. A player on an older build sees no lines in
the lobby, and with an older host pressing T there says "Waiting for host
chat settings".

Streamer mode (refer to "Streamer mode") hides offensive words in the
chat's lines and players' names as it does in all the text the game draws:
only on your screen, never in what is sent, and never in the line you are
typing.

The host sends each line on: a player of an older build does not see the
lines and cannot send them. The host takes 5 lines at once from a machine,
then one each 1.5 seconds; a machine that joins starts afresh.

TEXT CHAT in Settings > Video Setup > Multiplayer HUD (`display.text_chat`)
can HIDE the chat entirely, for purists and streamers: no lines show, and
its keys open nothing.

The host chooses the text chat for its games with TEXT CHAT in Server
Setup > Teamplay Options (in co-op, Voice and Voting; `network.text_chat`):
ON (the default: a line with a link, such as `discord.gg/...`,
`example.com`, `www.`, an address, or `example [dot] com`, is refused),
WITH LINKS, or OFF. A domain that is a word as well (`.me`, `.to`, `.is`)
counts only with a path after it (`youtu.be/...`), so that `go.to` and
`he.is` are not refused. Every game has the chat as its host chose: a
public internet game a player hosts (listed in the server browser), a
private game joined by its invite, a LAN game, and a dedicated server's
(whose operator sets `network.text_chat`, on by default, live with `sv_set`).
Players on a build older than this one have no text chat in a public game a
player hosts: their game takes no line from that host and sends none.
Pressing T where the chat is off says so, and a refused line tells its
sender why.

On the scoreboard (right-click, then click the player), Mute voice and chat
mutes a player for you alone: you no longer see their lines or hear their
voice, and nobody else is told. The host's scoreboard also has Mute for
everyone: no machine sees the player's lines or hears their voice for 20
minutes, or until the host picks Unmute for everyone, and all the players
see "Milenko muted for 20 minutes". The mute holds in the lobby too. A
machine's voice is one: muting one of two players in split screen mutes
the other's voice too.

The host can also mute a player from the chat: type `/mute <player>
<minutes>`, as `/mute Milenko 5` (20 minutes when you give none, 1440 at
most), which mutes their voice too. The player is found as the console's `kick` finds one: the whole
name in either case, else the one player whose name begins with what you
typed. All the players see "Milenko muted for 5 minutes". The muted
player's lines go to no one, and they see how many minutes are left. The
mute ends when its minutes are up, or with `/unmute <player>`. A player
who leaves and joins again under the same name, in either case, is still
muted. Only the
host mutes: a player's `/mute` is not sent.

### Voice chat

Network games have voice chat, on the local network and on the internet.
Hold V (`controls.push_to_talk`, Settings > Controls Setup), or in a game a
controller's D-pad Down (the touch controls' too), to talk, or set
VOICE CHAT in Settings > Audio to OPEN MIC. VOICE VOLUME sets the volume of
the other players. On Android, set VOICE CHAT to OPEN MIC to talk: the game
then asks for the microphone.

OUTPUT DEVICE and INPUT DEVICE in Settings > Audio select the speakers and
the microphone (SYSTEM DEFAULT, the default, follows the system). The list
has the devices that the computer had when the game started.

The host sets voice chat for all players in Server Setup > Teamplay Options
(`network.voice_*` in `config.toml`):

- In the lobby, before and after a game, all players hear all players
  (LOBBY VOICE CHAT).
- During a game (VOICE CHAT): OFF; TEAM NEAR; ANYONE NEAR; TEAM; or TEAM,
  ENEMIES NEAR (the default). Near is VOICE NEAR DISTANCE (45 metres is the
  default), and both players must be alive. A player who is near sounds
  quieter when further, and from their direction. In a game without teams
  all players are enemies; in co-op, all are teammates.
- The quality (VOICE QUALITY), 8 to 64 kilobits per second (24 is the
  default), in the lobby and in the game.

In co-op, Server Setup has no Teamplay Options: the same settings are in
Server Setup > Voice and Voting.

A speaker shows next to the name of a player who talks: in the lobby, on
the scoreboard, in a list at the left of the screen during a game, and
beside the name above their head (when names are shown there:
`display.player_names`). To mute a player, open the scoreboard,
right-click, click the player, and click Mute voice and chat. You no longer
hear them or see their text chat lines, and nobody else is told. The host's
Mute for everyone silences a player's voice for every machine (refer to
"Text chat").

The host sends each voice on to the players who can hear it. The host
accepts a voice only from the machine of the player (with a key that it
gives each machine on its connection), only at the quality it set, at most
50 frames each second from a machine, and from at most 8 players at a time.
The voices are compressed with Opus (`port/third_party/opus`).

### Server browser

Server Setup in Create Game > Internet has a LISTING row:

- PUBLIC (the default): the game also shows in Join Game > Server Browser
  on every machine. Anyone can see and join the game.
- PRIVATE: only players with the invite link can join.

Each new game starts as PUBLIC (`network.host_public = false` makes new
games start as PRIVATE). An online co-op game starts as PRIVATE, and keeps
the last choice of its LISTING (`network.coop_public`). A LAN game is never listed. `network.public_lobby = false` turns the server browser off.

A PUBLIC game can also have a PASSWORD (a row of Server Setup, below
LISTING). The Server Browser shows a lock at the left of a game with a
password. A player who selects that game must type the password, and JOIN
GAME joins only with the correct password. The invite link of the game joins
it without the password. A join that reaches the game's port from an
internet address any other way (JOIN BY ADDRESS, a rejoin by address) is
refused with the password message, since it carries no password; machines of
the local network and of internet play (the invite, the browser) join as
before; behind a tunnel agent (`server.tunnel_addresses`) the joiner's real
address decides, and a joiner whose real address is not known counts as the
internet's. 100.64/10 (internet play, CGNAT and VPN networks) counts as the
local network. The host keeps the password only while the game runs.

In the Server Browser, select a game to join it. The game joins the invite
of the game, as for a link. When it reaches the host, it opens the lobby.
If it cannot reach the host in 30 seconds, it marks the game FAILED; when
this machine's NAT gives each destination its own port and no router
forwards `network.tunnel_port`, the line below the games says so (turn on
UPnP on the router, or forward the port: refer to "Connection").

With SERVER PINGS on (Settings > Network; Arena Evolved: off by default,
`network.browser_pings`) the PING column shows the round trip to each host
in milliseconds. Timing it makes the same connection a join makes, so each
listed host sees this machine's address; off, no host is contacted until
you join one, and the column shows CLOSED, LIVE or nothing as before. The
browser times it as a join would reach the host: it makes the tunnel with
the listing's invite, keeps the shortest of three pings, and closes the
tunnel again. It times a few hosts at once, top first in the list as it
is shown (its sort, tab and Filters: a new sort orders the hosts timed
next, and the games hidden come last), each again every two minutes and
on REFRESH (Arena Evolved: not a host timed in the last 30 seconds); a game
being timed with no ping yet, or timed again on REFRESH, shows moving
dots, and the line below the games says "Refreshing..." until REFRESH's
pings are in (10 seconds at most). Joining a host whose tunnel is open uses
that tunnel. A game with a password, whose invite the listing hides, shows
no ping, nor does a host not reached; a game that is full or starting shows
CLOSED (Arena Evolved: whatever its ping). REFRESH also asks the hosts for
their listings again. A ping is green under 80 ms, yellow under 160 and red
above (from DamnationCE). In Direct Link the PING column shows the open
tunnel's ping to each host. REFRESH also removes in 7 seconds the games whose host does not answer; it asks the master
servers for their lists again too, and does not remove a game that one lists.

The gametype column names an OpenCE gametype's kind (SWAT, INFECTION, GUN
GAME, or HC and the game engine for Hardcore: HC CTF, HC SLAYER), which the
host sends with the game (network version 37), and otherwise the game
engine's (SLAYER, CTF, KING OF THE HILL). The browser of LAN games, and the
preview of a game before joining it, name it the same way.

LAN and Direct Link use the same list, sorting and filters. Both start on
ALL GAMES. LAN finds games on the local network and offers CONNECT BY IP
on native builds. Direct Link shows hosts reached through invites and
offers PASTE LINK. Both lists distinguish player-hosted games from
dedicated servers. They show occupied slots with an amber asterisk and
omit the BOTS and HUMANS ONLY categories because system link does not
report a separate bot count. Stars in these lists last until you or the
host restart OpenCE.

The internet browser lists two kinds of games: the dedicated servers that the
master servers list (`masters.txt`, `network.masters_file`; the official
masters, `https://master.opencommunityedition.com`,
`https://ocemaster.halobase.net` and `https://masterce.unicade.io`, built
in, when the file names none), and the games
that players host, which come through the brokers. `network.listings`
chooses the kinds that the browser asks for: both (the default), only the
master servers, or only the brokers.

- The top-left tab chooses whose games the list shows: ALL GAMES (at
  first), OPENCE or CHUPATHINGY (left and right, `network.browser_network`).
  Chupathingy's hosts list their games through the same brokers. A game is
  Chupathingy's when its listing carries their dedicated-server flag (128),
  or when Chupathingy's game list (`stats.chupathingy.org`, read while the
  browser is open, `network.chupathingy_list`; not in the web build, whose
  page cannot read it) says that its host speaks Delta. Their names are in
  Chupathingy's colour, and the line below the rows says so. Their hosts
  announce the network version that their signed table gives them, which can
  be older than this build's: such a game shows greyed (OLDER or NEWER), and
  is not joined. A game of this build's version is joined like any other
  (`network.delta`). Filters' HOSTS chooses dedicated servers, the games
  that players host, or both (`network.browser_source`). When
  `network.listings` is `"masters"`, HOSTS is DEDICATED only; when it is
  `"brokers"`, P2P only.
  PLAYERS, the sum of the players in the games shown, is in the middle tab.
- The column titles sort the list (A or Enter on a title, or a click).
  The titles are: server name, map, game, players, the lock (the games
  with a password first) and the dedicated icon (dedicated servers first).
  A second choice of the same title reverses the order, and an arrow on
  the title shows the direction. The default order is the games with the
  most players first, then by name, dedicated or not. The browser keeps the
  order in `network.browser_sort`.
- FILTERS opens the Filters screen of Custom Edition. It has SHOW EMPTY
  SERVERS, SHOW FULL SERVERS, GAME TYPE (ANY or one game engine) and SHOW
  MISSING MAPS (NO, YES, or IF DOWNLOADABLE, for a Custom Edition map that
  Map Sharing can download when you join). A CE listing uses the local
  file name to look up the picture. An MCC title alone cannot identify
  a Workshop item, so its listing shows the placeholder and requires
  SHOW MISSING MAPS set to YES. OK writes the
  `network.browser_*` settings. Settings > Network Setup > SERVER BROWSER
  writes the same settings. LISTS chooses where to look for games.
  SORT BY includes the six columns plus DEDICATED FIRST and LOCKED FIRST.
  MASTER SERVERS shows how many master servers answered the last request.
- A lock marks a game with a password. A server icon marks other
  dedicated servers. The PING column shows a region when the listing
  comes from a master server and there is no measured ping. It shows
  JOINING during a join. Incompatible games appear last in grey with
  NEWER or OLDER. Choosing one shows the version message.
- The strip below the list shows the selected game's map, name, game
  type, status and whether a player or a dedicated server hosts it.
  During a join, the second line shows the steps of the join, and how many
  seconds it has taken. The steps are: the request to the brokers for the
  host, the answer of the host and the connection attempt (UDP hole
  punching), and the connection to the host. If the join fails, the line
  shows the reason:
  - the host did not answer;
  - no route to the host (the line says strict NAT when that is the cause);
  - the host refused the join: the game is full or closed, this machine is
    banned, the password is wrong, the version is different, or the invite
    changed.
  The browser shows a refusal when it opens again after the main menu
  error.
- If no master server answers but the brokers do, the second line shows "No
  master server answered: showing player-hosted games only", and the list
  shows the games from the brokers. An error panel covers the list in two
  cases: internet play is off, or nothing answers (no master server and no
  broker) after 15 seconds. OK, Enter or B closes the panel.
- The game lobby shows the server name and player count above the map.
  In team games, Red and Blue each have a column of eight players.
  Press left or right to move between teams. Scroll over a column or
  use its page arrows to see more players on that team. Switch Team
  moves your player to the other side. Other games use a single list.
  A speaker icon marks players who are talking. Campaign games show
  the difficulty, friendly fire and extra enemies. Workshop maps also
  credit their publisher.
- A dedicated server with map voting enabled opens the ballot after the
  postgame scores. Select a map to vote. You can change your vote until
  voting ends. Lobby returns to the roster, where Map Vote reopens the
  ballot while it is running. Dedicated servers offer up to six choices.
  You can also vote on all seven or eight choices offered by older servers.

How it operates (`src/p2p_lobby.c`):

- The host of a public game publishes a listing: the invite, and the name,
  map, gametype and player counts of the game. The listing goes to the
  same MQTT brokers as the invites (`network.brokers_file`), retained,
  to a topic of the host (`hceu/3/lobby/s/<hash of its key>`).
- The key of the host signs the listing (Ed25519). The key is the key of the
  invite, so no other machine can list the invite of the host, change its
  listing, or list a game with false details.
- The host publishes the listing again every 30 seconds, when the game
  changes, and when a browser asks. If the topic of the host is empty or
  holds another listing, the host publishes again in 5 seconds or less. Thus
  a broker that deletes the listing does not remove the game.
- When the host stops (it stops hosting, the game becomes private, or the
  game quits), it publishes a closed listing, and then empties its topic.
  If the host loses its connection, the broker empties its topic (the will
  of the connection). A browser removes a game that it does not hear for 90
  seconds.
- When a public game becomes private, the host makes a new invite. Thus a
  player who saw the listing cannot join with the old invite.
- The listing of a game with a password does not hold the invite in clear
  text. The secret part of the invite (its token) is encrypted with a key
  from the password (Argon2id, salted with the key of the host, then
  XChaCha20-Poly1305). The browser makes the key from the password that the
  player types, and opens the invite only if the password is correct. When
  the host sets or changes the password, it makes a new invite. A player who
  has the listing can try passwords on their own machine without the host,
  so use a long password.

A public game does not publish the address of the host. But any machine
with the invite can ask the host to connect, and the host then sends its
addresses. Thus anyone can learn the address of the host of a public game,
as for any public server.

The brokers are in `brokers.txt` next to the executable (from
`port/assets/network/brokers.txt`; on Android, the app writes it next to
`config.toml` at each start), one `host:port` on each line. The game uses
all of them at once (up to 4), so one that works is enough. Without the
file (the dedicated server's container, the macOS application, whose
`config.toml` is in Application Support), the game uses its own copy of the
list. An update replaces `brokers.txt`: to use brokers of your own, put them in another
file and name it in `network.brokers_file`. All the players must use the
same broker to see each other's games. The game uses
MQTT 5 if the broker has it, else MQTT 3.1.1. A broker that does not keep
retained messages, or does not let clients subscribe with wildcards, carries
only invites, not listings.

ChupathingyCE's own parts of the server browser:

- A game hosted from the Xbox menus (System Link, or Online Games) is an
  internet game too, and public as `network.host_public` says, so it shows
  in the Server Browser of OpenCE and ChupathingyCE. The dedicated server
  (`server/`) is public unless `HALO_DEDICATED_PUBLIC=false`.
- Builds with the game list (`configure.py --game-browser`) also show the
  games of `network.browser_url` (stats.chupathingy.org). While the Server
  Browser is open, the game reads the list with an HTTPS GET of
  `/v1/games.txt` (at most every 5 seconds), and shows the games of its
  network version, not its own. A game that is also listed on the brokers
  shows once, with its listing (the same invite token). Joining a game of
  the list joins its invite, as for a link.
- A game on a Halo PC map, listed as `<map>@ce` (`@md`, `@pc`), shows PC
  (MD) after the map's name. It can be joined only with the map in its
  folder (`maps_ce/`, `maps_md/`, `maps_pc/`),
  on a build that plays Halo PC maps (`HALO_CUSTOM_EDITION`); otherwise
  the Server Browser says what is missing (`game/server_browser.c`).
- Column titles sort the games (players, name, map, gametype, ping). Select
  a title again to sort the other way. The chosen game stays chosen while
  the list changes. The lines below the rows show the players (by name,
  when the host sends a roster) and the rules of the chosen game.

### Map sharing

When you join a game on a Custom Edition map that you do not have, the game
downloads the map from the players of the game (Arena Evolved, OpenCE build-189
and later), if the host shares its maps
(SHARE MAPS in Server Setup > Map Sharing, `network.map_share`, on by
default). This operates on a local network and
on the internet. It also downloads the resource maps that the map needs
(`bitmaps.map`, `sounds.map`, `loc.map`) if you do not have them and the
host can share them. For Custom Edition games, hosts and players who
help send maps can supply those three files from MCC's
`halo1/maps/custom_edition` folder. MCC games still require each player
to have matching base resources. Desktop builds keep hard-linked
resource files local because their source is ambiguous. A line at
the top of the screen shows the progress. In the lobby, the game starts when
every player has the map. If the game already operates, you join it when
the download is complete. If no player sends any of the map for a minute,
you leave the game, and the main menu tells you why.

All the players help (HELP SEND MAPS in Settings > Network Setup > Map
Sharing, `network.map_seed`), as the peers of a torrent do:
the downloaded map comes in pieces from the host and from each player who
has it or has a part of it. The game checks each piece against its hash, so
a player cannot send a different map. A player who sends a bad piece is not
asked again. To keep the upload free for the game, the host sends at most
`network.map_share_upload` (4096 KB/s, 10240 on a dedicated server: UPLOAD LIMIT in Server Setup > Map
Sharing; `network.map_share_lan_upload`, 16384 KB/s, when every player is on
the local network) and each other player at most `network.map_seed_upload`
(1024 KB/s: UPLOAD LIMIT in Settings > Network Setup > Map Sharing). Set
these lower on a slow connection. A download from one machine goes at most about 1 MB a
frame (some 50 MB/s at 60 frames a second, 100 MB/s at 144), whatever the
limit; the host's limit is shared by every download at once, so a host with
a fast connection can choose up to 250 MB/s. DOWNLOAD MAPS there (`network.map_download`) turns
downloading off: you then leave a game whose map you do not have.

On a local network (Arena Evolved, from DamnationCE), the other players are
asked for pieces only at local network addresses (10.x, 172.16-31.x,
192.168.x, 169.254.x, 127.x): the host cannot send your game to connect
anywhere on the internet. A "LAN" made by a VPN that uses public-range
addresses (Hamachi's 25.x, Radmin VPN's 26.x) still works, but the map then
comes from the host alone, which can be slower. A downloaded map that fails
its check (another version, a broken file) is deleted from `maps_ce`.

A shared map keeps its own name (network version 29, as OpenCE build-206
and ChupathingyCE 0.7.5b): a game names its map as it is (`hugeass@ce`) and
says which version it is by the map's hash, the first 32 bits of it in the
game record. A player with that name of another version gets the host's
beside it as `hugeass_0e2b3ee4.map` (the start of its hash), and a game
always loads the version of the host. Maps that Arena Evolved 0.2.3-beta to
0.2.5-beta named for their hash (`hugeass_0e2b3ee4.map`) are still found,
and get their own names back where no file of that name is there. GET ALL's
list names each Custom Edition map `<name>_<hash>` (so the list says which
version it is); a map fetched from it goes into `maps_ce` under its own
name too. The resource maps a map needs go into `maps_ce`. A download that stops
leaves a `.part` file there (only of the last map whose download stopped, and
only if it holds part of the map); the next download of that map continues
from it. Maps elsewhere (`maps/ce`, or named `<name>@ce.map`) are played but not
shared: move a map to `maps_ce` (as `<name>.map`) to share it. A map that is
loaded is not renamed (on Windows a file in use cannot be): it is named the
next time.

(Arena Evolved) The resource maps a host or a helping player sends are the
ones the game reads: `maps_ce` first, then its older places, then MCC's
files read in place (`game.mcc_use`, Settings > MAP FILES). A downloaded map
plays under the rules of a downloaded map for the rest of that run (its
scripts may not change your settings).

The host shares maps from the configured or detected Halo Custom Edition
installation too. Downloads never go there.

Over the internet, the players of a game connect only to the host. To send
each other a map, a player answers the other players of the game (who have
its invite) as the host does, and a player who downloads connects to them in
the same way that it connected to the host. Map sharing uses port 5153 for
its connections (TCP: open it in a firewall, as the README's "Playing over
LAN" says). Refer to `NETCODE.md`, "Map sharing".

### Security

Only machines with the invite can find the game:

- Each copy of the game makes an Ed25519 key pair when it starts, and from
  it an X25519 key pair (Monocypher, `port/third_party/monocypher`). Its
  identifier is from the hash of its X25519 public key. The Ed25519 key
  signs the listing of a public game.
- The link contains a 16-byte hash of the public key of the host and a
  random 16-byte token. The identifier of the host is from the first 6
  bytes of the hash.
- The machines exchange their public keys and addresses through public MQTT
  brokers (`network.brokers_file`). The topics are HMACs of the token.
  A key from the token encrypts and authenticates the messages
  (`src/p2p_signal.c`, `src/p2p_crypto.c`). The host authenticates its answer
  with a key that only it and the player can calculate. Its public key must
  agree with the hash in the link. The hash is long, so no other machine can
  find a key with the same hash.
- Then the player shows in the same way that it has the private key of its
  public key. Only then does the host make a session for the player. Thus
  other machines with the invite cannot make sessions in the name of a
  player (such a session would keep the player out).
- Each two machines get the keys of their packets from their key pairs and
  a random number from each. The keys do not go through the brokers. Thus
  other machines with the invite cannot read or change the packets.
- Each packet is encrypted and authenticated, with a different key in each
  direction. A machine ignores a packet that it already received. To and
  from a browser, the packets also go through DTLS, with the certificates
  that the signalling messages named.
- A machine can send only to the ports of the game on the other machine.
- The host makes one session from each request of a player. If a person
  sends a copy of an old request again, the host ignores it. A player that
  must ask again sends a new request.
- The host tries to reach at most 8 new players at the same time. The
  other players ask again.
- The host answers a request that is not proven at most one time each
  second through each broker. It answers at most 20 of these requests each
  second, after a first 32. Each answer goes only through the broker that
  brought the request. Thus a flood of requests does not use much of the
  bandwidth of the host.
- The host does the key work of at most 20 requests each second from keys
  that it does not know, after a first 32. It keeps the key work of the
  last 256 keys. Thus the proof of a player does not need more key work. A
  flood of requests can make players join more slowly. A player asks again
  for 90 seconds.
- The host refuses the predicted movement of a player whose game runs
  faster than time (a speed hack). If the messages on the player's
  connection were also ahead for ten seconds, the host drops and bans the
  player: each player sees who in red on the console, and the host adds a
  line to `cheaters.txt` and `bans.txt` (beside `debug.txt`) with the
  address and hardware id of the player, and the Discord name and id that
  the game of the player told it, marked `(self-reported)` (a player can
  change these). The host refuses a machine whose address or hardware id is
  in `bans.txt`. If only the player's datagrams were ahead, the host does
  not drop the player, because another machine can send datagrams with the
  player's address: it adds an `unverified` line to `cheaters.txt`.
- The host can ban a player with `ban <player name>` in the developer
  console (Tab completes the name). Remove a line from `bans.txt` to unban.
  Refer to `NETCODE.md`. `kick <player name>` drops the player the same
  way, but keeps nothing: no line in `bans.txt`, and the player can join
  again at once. In co-op, `bringto` brings every player to the host.
- Players can vote to kick a player. The host turns this on or off with
  VOTE KICK in Server Setup > Teamplay Options (`network.votekick`; in
  co-op, Server Setup > Voice and Voting). Hold the scoreboard key, right-click to
  show the pointer, and click the player's name. Pick **Start a vote to
  kick**, then **Kick vote: pick again** to confirm. The developer console's
  `votekick <player name>` also starts a vote. To vote to end the game,
  say `!endgame` in the chat (`network.vote_end_game`).
  For either vote, wait two seconds for the controls to appear on the
  left of the screen. Press F1 for yes or F2 for no, press left or right
  on the D-pad, or say `!yes` or `!no` in the chat. Release a held key or
  direction and press it again to vote. A dedicated server's OPs cannot
  be voted out and have chat commands of their own (`docs/dedicated_server.md`,
  "OPs"). The host also gets **Kick** and **Ban** in this menu, which work
  like the `kick` and `ban` commands. Pick **Ban** twice in a row. The
  host counts the votes, and these rules prevent abuse:
  - The yes votes needed scale with the players: more than half of them up
    to 8 players, then 40% (at least 5) up to 32, then 30% (at least 13),
    and at least two; and there must be more yes than no. The host can set
    a fixed percentage instead (`network.votekick_threshold = "static"`,
    `network.votekick_percent`, 50 by default). The player of
    the vote is counted, but cannot vote. Thus, in a small game of two
    equal teams, one team cannot kick a player of the other team without
    help.
  - The host counts one vote for each internet address (for internet
    play, the real address of the player, not the address of the tunnel).
    Two machines at one address, or with one hardware id, have one vote.
  - To start a vote, a player must have played for
    `network.votekick_minutes` (5) on this server. To vote, a player must
    have played for 2 minutes (or less, if that setting is less). The host
    counts the time. When a player joins again, the time starts again.
    Players who cannot vote yet are not counted.
  - The host only accepts a vote that comes on the connection of the
    player, not a datagram, which another machine can send with the
    address of the player.
  - One vote runs at a time, for 45 seconds, with 30 seconds before the
    next vote. If a vote fails, the player who started it cannot start a
    vote for 5 minutes, and nobody can start a vote against the same player
    for 10 minutes.
  - Nobody can vote to kick a player of the host.
  - A player kicked by a vote cannot join again for
    `network.votekick_ban_minutes` (30), by address and hardware id.
  - A player who leaves during a vote against them is kept out the same
    way, as if the vote passed. While the vote runs, the host refuses the
    player if they try to join again. Thus nobody can avoid a vote by
    leaving.
  So that every player can be named, the host trims the spaces around a
  name and removes characters that draw as nothing. A
  letter with a mark is typed as the plain letter (`ban jose` for "José").
  A name with nothing left to type becomes "Player", and a name that another
  player already has gets a number ("Player 2"). The game refuses a profile
  name that is blank, and a multiplayer game refuses a profile whose name was
  made blank before this check.
- An invite operates while the copy of the game that made it operates.

### Connection

Each machine gets its public address from public STUN servers. Then the two
machines send packets to each other until the packets get through (UDP hole
punching). There is no relay.

Some networks give a different port for each destination (for example some
mobile and company networks). Two machines behind such networks cannot
connect. To connect, forward `network.tunnel_port` on the router of one of
the machines.

#### IPv6

With `network.ipv6` set to `true` (it is `false` unless set), a machine with a
global IPv6 address (2000::/3, as most home fibre, cable and mobile networks
give now) also offers that address, on a second UDP socket of the same port. IPv6 has no NAT, so two machines behind
carrier-grade NATs (CGNAT), which let no IPv4 connection through and which
UPnP cannot open, usually connect over IPv6: both send at once, and each
router's firewall takes the other machine's packets as answers. The game
traffic then goes straight from one machine to the other; the brokers only
carry the few messages that set it up. The log says which machine connected,
and with `debug.log_addresses` the address too (`connected to host ... at
[2001:db8::1]:51234`).

- Both machines need a global IPv6 address. Teredo (2001::/32) and 6to4
  (2002::/16) addresses are not offered.
- A router whose firewall drops all IPv6 from the internet, answers too,
  stops it: allow the game's UDP port (`network.tunnel_port`, fixed) in the
  router's IPv6 firewall. On Windows, allow the game in Windows Defender
  Firewall when it asks.
- Browsers connect over IPv4 only (their WebRTC).
- Builds without IPv6 play with this one as before, over IPv4: the address
  goes where they do not look.
- Arena Evolved has IPv6 off by default (`network.ipv6` = `false`), because a host's bans know an IPv6 player only by their /64 (below). To use it, turn on SETTINGS > ONLINE > ADVANCED > IPV6 (or set `network.ipv6` to `true`) on both machines, and restart.

A host's bans and kick votes take an IPv6 player by their /64, the network
their router gives them: `bans.txt` names it as `ip=2001:db8:1:2::/64`.

The game can ask the router to forward the port (UPnP,
`src/posix_upnp.c`, with `port/third_party/miniupnpc`):

- The host asks its router when a player uses its invite.
- A player that joins asks its router when it does not reach the host in
  5 seconds.
- The forwarded port is one more address that the machine gives to the
  other machine.
- The forward has a duration of one hour. The game makes it longer while
  it operates. When the game stops normally, it removes the forward. It
  does not remove the forward after a crash, or if a request to the router
  is still under way 3 seconds after the game starts to stop. Some routers only make forwards without a duration.
- When the game finds the router, it removes the forwards to this machine
  that have the description "Halo internet play" and that no copy of the
  game uses now (forwards that a copy of the game did not remove).
- UPnP does not help behind a second NAT, for example the NAT of a mobile
  network provider. Then the router has a private address, and the game
  does not ask.

To stop all UPnP requests, set `network.allow_upnp` to `false`.

In the game, each machine has an address in 100.64.0.0/10:

- `src/xnet.c` gives the datagrams that the bound UDP sockets of the game
  send to such an address to `src/p2p.c`. Other datagrams (of sockets that
  are not bound yet, or that are connected to the address) and the TCP
  connections of the game go through local sockets on 127.0.0.1 (or
  `network.address`). The traffic from the other machines comes to the
  game from local sockets too.
- `src/p2p.c` sends that traffic through one UDP socket. UDP datagrams go
  as they are. TCP connections go as KCP streams (`port/third_party/kcp`).
- The broadcasts of the game go to all the machines. Thus the game of the
  host shows on the other machines.

### Discord

If the Discord desktop client runs, Discord shows what the player does
(through the application of `discord.application_id`, whose name is what
Discord says is being played): the game type and the map ("Team Slayer on
Blood Gulch"), a team game's score, the network game's name and players,
the time since the game started, or the campaign's level and difficulty, or
the menus. The pictures are the game list site's, by URL. A host of a public
game (in the server browser, with no password) gets a Join game button: it
opens the game's page on chupathingy.org, which opens the invite
(`halo://join/`) in the game of the person who clicks it, Chupathingy or
OpenCE. Otherwise the buttons go to the project's site and Discord server.
Discord's own Ask to Join is not used: it works only between players of the
same Discord application. `discord.presence`, `discord.show_server_name` and
`discord.show_join` choose what shows; `debug.discord_log` logs each
activity sent (without the invite).

### Discord account

Dedicated servers refuse by default players who join from the address of a
VPN, a Tor exit or a datacenter (`server.vpn_policy`), unless the player has
linked a Discord account at a master server the server publishes to.
Settings > Network Setup > Discord Account links one: a row for each master
server of `masters.txt` (up to 4) says whether the account is linked with
it; LINK: WITH MASTER n, then OK, opens that master's page in the browser
(`player_link.c`), which shows a code that the master's row shows too, and
logs in with Discord (its username and id alone). The game then holds a
pass that master signs, for 72 hours, and asks for a new one before it runs
out. A server that refuses the game for its VPN asks for it, and the game
joins again at once with the pass of the master it is linked with among
those that list the server (any it holds, in turn, for a game joined by an
invite): the server sees the account's username and id (SHOW TO SERVERS,
`network.link_share`, also offers ALWAYS and NEVER). A server listed by none
of the masters the game is linked with is refused for it with "link Discord
with its master": the screen marks that master (A SERVER NEEDS IT) and LINK
has it chosen. Masters share no links: linking with one master does not link
with another. UNLINK ALL deletes the key and its passes; each master's page
`/link/manage` deletes its record of them.

The game keeps its key in `player.key` and the passes in
`pass-<master key id>.bin`, next to `config.toml`. The key is this
machine's: whoever has it joins as the account. Refer to
`docs/master_protocol.md`, "Player keys, links and passes".

### Sync account

Social > SYNC ACCOUNT makes another device part of the same social account.
On the device that has the account, CREATE CODE shows a code. On the other,
INPUT CODE takes it. The code works only while the CREATE CODE screen is open
and its device is online: the screen asks the server for it again every 15
seconds, and the server drops a code that was not asked for in 45 seconds. A
code works once.

The device that inputs the code joins the account of the code: its friends
(those of both devices), its totals, match history and medals (the device's
own add to them, and its next matches count for the account), its
leaderboard records (a profile of the same name on both devices becomes one
player, with the better score of each level and day), and its skulls. The
skulls are shared while the devices are online: the skulls unlocked (a skull
unlocked on one is unlocked on all) and the unlock style
(`game.skulls_unlock_mode`, `game.skulls_all_unlocked`,
`game.skulls_instant_unlock`, `game.skulls_lose_on_death`). Resetting the
skulls' progress on one device resets it on the others. Profiles,
controller layouts, campaign progress and every other setting stay on each
device.

Both devices show online while either plays, and share the same friend code.
A device that joined an account cannot join another, and there is no way yet
to leave one. The server's side is `database/halo_sync.js`
(`POST /account/sync/code`, `/account/sync/cancel`, `/account/sync/redeem`
and `/account/skulls`).

## Dedicated server

`halo --server` (or `server.enabled = true`) runs the game as a host with no
window, sound or player of its own, for a VPS, a container or a game panel.
It hosts the games of `server.rotation` one after another: the lobby counts
down when `server.min_players` are in, the game is played, its scores show,
and the lobby opens with the next entry. Players join it as they join any
host: on the LAN, with its invite link, or from the server browser.
`docs/dedicated_server.md` is the reference: the command line, the exit
codes, the commands, the HTTP API, the remote console, the events and the
files.

```sh
./halo --server                                  # the settings of config.toml
HALO_SERVER_ROTATION="bloodgulch:ctf, prisoner:slayer+score=25" ./halo --server
./halo --server --config /srv/opence/config.toml
```

The server needs the game data (`maps/`, as for the game); without
`maps/ui.map` it stops at once with exit code 2. At the first start it
writes the `server.*` settings to `config.toml` (they are written only by a
server) and a web password if there is none. It writes one line for each
event to the standard output (`server.log_format = "json"` for JSON
lines), and the game's own log to `debug.txt` as the game does
(`paths.logs` moves it, so that the data root can be read-only).

- **Commands.** The standard input, `init.txt` (`server.init_file`) and the
  web page take the same commands: `sv_status`, `sv_players`, `say`, `tell`,
  `kick`, `ban <player> 2h <reason>`, `unban`, `mute`, `sv_map`,
  `sv_map_next`, `sv_end_game`, `sv_rotation_set`, `sv_set <setting>
  <value>`, `sv_reload`, `sv_ban_address <address|hardware id>`,
  `sv_stop [now|game|empty] [notice]`, `sv_restart`, `quit`. `help` lists
  them. `sv_stop game` (or `empty`) withdraws the listings, refuses new
  players and stops once the game is over (or nobody plays), without
  cutting a game short; `sv_stop cancel` undoes it. The game's own console
  commands need the owner role: the standard input and `init.txt` take
  them, and the web page and the remote console with
  `server.web_owner_password` from the machine itself; with another
  password they do not (and `kick` and `ban` are always the server's).
- **Web page.** `server.web_port` (8080, on `127.0.0.1`) serves an admin
  page, a JSON API, a remote console over WebSocket, `/healthz` and
  `/metrics`. Sign in with `server.web_password` (the admin); the moderator
  and viewer passwords give fewer rights, and `server.web_owner_password`,
  from the machine itself alone, the owner's. To reach it from another
  computer, use an SSH tunnel, or a reverse proxy with TLS,
  `server.web_bind` and `server.web_trusted_proxy`; bound beyond loopback,
  every web password must have 8 characters or more.
- **Signals.** SIGTERM and SIGINT stop the server cleanly (a game in
  progress shows its scores, every machine is told, the listings are
  withdrawn); SIGHUP reads the settings and the rotation again.
- **Listing.** A public server (`server.public`) with `network.online` is
  published to the master servers of `masters.txt`, signed with the
  operator's key: `halo --server --keygen` makes `publisher.key` and prints
  the public key, which the operator gives to a master server's Discord
  bot: `/apply` in the master's Discord server (the master's `/apply` page
  links to it), with `halo --server --sign <nonce>`'s proof of key. Until a
  master approves it, the server is not listed
  there (its log says so), but players can join it with its invite link
  and on the LAN. A change the lists show (public or private, the
  players, the name, the map) is published within 5 seconds; made
  private, the server makes a new invite and takes itself off the
  masters' lists, as `network.public_lobby = false` does
  (`docs/dedicated_server.md`, "The listing"). `server.list_on_brokers`
  also lists it with the games players host. A player's public game is published to the masters too
  when `publisher.key` is next to `config.toml` (not as a dedicated
  server), and withdrawn when it ends. `docs/master_protocol.md` is the
  protocol.
- **Ports.** The tunnel's UDP port (`network.tunnel_port`, 2302 for a
  server) must be reachable from the internet; `network.public_address`
  names the address and forwarded port behind a NAT. The web port is TCP
  and best kept private.
- **Updates.** `server.auto_update = "install"` (not the default: the default is `"check"`) installs a
  new release as soon as a check finds it (every 30 minutes,
  `server.update_check_minutes`; on a thread of its own: the server goes on
  meanwhile), and stops with exit code 5, so that what runs it (systemd,
  Docker, a panel) starts the new build: once it has been empty for 10
  minutes, or, for a release of a new network version, when the game ends
  (a game is ended after `server.update_game_minutes`, 30). An install that
  fails is tried again at the next check.
- **Probe.** `halo --probe <invite>` prints the state of the invite's game
  (a server's name, map, gametype and players) as one line of JSON, for a
  list site, and exits: the game of the invite's host alone. It never
  starts a server, whatever the settings say, and writes nothing to
  `config.toml`.
- **Vehicle riding.** `network.vehicle_riding` is the base setting. In
  multiplayer each gametype file's `[universal]` `vehicle_riding` rule
  overrides it, and a gametype without the rule is off (`+riding=true` in a
  rotation entry turns it on); in co-op an
  entry's own rule does (`a10:coop+riding=true` or `=false`).
  `server.vehicle_riding_override_gametype = true` turns the gametype's
  override off, so multiplayer uses the base setting. Both settings default
  to `false`; `sv_set` (or the web page's settings) changes them from the
  next map. A map's own choice still wins. Every player's game uses the
  server's `debug.riding_*` values.

`deploy/` has a systemd unit (`deploy/systemd`), a Docker image and compose
file (`deploy/docker`), a Pterodactyl and Pelican egg (`deploy/pterodactyl`),
a Helm chart (`deploy/helm/opence-server`), PufferPanel and MCSManager
templates (`deploy/pufferpanel`, `deploy/mcsmanager`), example gametype
files (`deploy/gametypes`, described in `docs/dedicated_server.md`,
"Gametype files": their rules have their full names, `team_vehicles`, not
the rotation's short names) and an example `init.txt`
(`deploy/init.txt.example`). The README of each of the first six folders
says how to use it. `deploy/release-key.pub` is the public key of the
releases' signed `SHA256SUMS` (`docs/dedicated_server.md`, "Releases").

**Fleets.** For many servers on many machines, beside the panels,
`opence-fleet`
([github.com/OpenCommunityEdition/opence-fleet](https://github.com/OpenCommunityEdition/opence-fleet))
is one control plane over them all: an agent on each machine runs its
servers and drives each through the API as the owner, from the machine
itself (`server.web_owner_password`), drains a server before an update
(`sv_stop game`, `POST /api/stop`) and bans an address on every server at
once (`POST /api/bans`); `docs/dedicated_server.md`, "Panels and fleets".

### Online Games and the profile

Builds with the game list (`configure.py --game-browser`) have Online Games
in the Multiplayer menu: the games on `network.browser_url`
(stats.chupathingy.org). The screen looks like the Xbox's menus, drawn by the
game itself in the menus' fonts (`port/assets/fonts`). Each game's map has a
tag for its family: XBX (the Xbox's maps), HCE (Custom Edition), HMD
(HaloMD) and GBX (Halo PC retail). A lock marks a game with a password, as
its public listing says. The ping column shows the round trip to a host
that this machine is connected to (a game that you join), else nothing:
nothing measures a host before you join it. Sorted by ping, such games come
last. The details show the map's picture from the menus, or from Halo PC's
`ui.map`. Without either, a stock map's picture comes from the site
(stats.chupathingy.org/art/maps), downloaded in the background only while
`network.online` is on and kept in the save root's `map_art` folder. Any
other map gets a card with its name in its family's color. RB (Link Profile)
shows only while this copy is not linked to a profile: linked on this copy
(kept in the save root's `game_list_profile.txt`), or a profile the site
has for this copy's player ID. Once linked, Start's prompt names the
profile. Each copy of the game has a player key in the save root
(`game_list_player.key`). The key confirms the player's lines in finished
games. The game sends the key only to an HTTPS server, or to a server on
this computer (`http://127.0.0.1`, `http://localhost`) for tests.

To link the game to a profile on the site, do one of these steps in Online
Games:

- Press Start. The game opens the profile page in the web browser, signed
  in as this player.
- Press RB, or C on the keyboard (Link Profile). Use this step where no web
  browser opens: Steam's Game Mode, a Steam Deck, a console. The game shows
  a short code and a QR code. On a phone or a computer, go to
  `<server>/connect` (the address that the game shows), sign in, and enter
  the code, or scan the QR code. Then the game asks "Connect this game to
  <name>?" (or "Move this game from <old name> to <name>?"). Press A to
  connect, or B to cancel. A code operates for two minutes, and the question
  for two minutes. Press RB (or C) for a new code.

You link once. The link stays until you change the save root or the player
key: the profile keeps the link, and the games the key played before it
count too. Linking by code needs no key import.

To use a key from another computer (or a backup of the profile's key) on
Linux, either copy `game_list_player.key` into the save root, or start the
game with the key's link as its argument: `halo 'halo://key/<64 hexadecimal
digits>'` (the profile page's "Copy key link"). The game asks before it
replaces its key. The file is the 32 bytes of the key. The game ignores a
key file that another user owns or that others can read, and then has no
key at all: `chmod 600 game_list_player.key`. The profile page's Install in
Game button needs a desktop that opens `halo://` links for the game
(it registers itself at start); on a Steam Deck's Game Mode, or in a
sandbox, use the argument.

Link Profile uses these requests to the server (`src/browser.c`, on the
thread of the game list): `POST /v1/connect/start` with the key (and the
name of the profile) gives `ok <code> <seconds> <token>`.
`POST /v1/connect/status` with the token, each 3 seconds, gives `pending`,
`confirm <name> [<old name>]`, `connected <name>`, `declined` or `expired`.
`POST /v1/connect/confirm` with the token and the answer gives
`connected <name>`, `declined` or `expired`. The QR code is from
`port/third_party/qrcodegen`.
## Mods

A mod is a folder in `mods/` in the data root with a `mod.toml` and a
`tags` folder of Halo PC tag files, as the Halo Editing Kit and Invader write
them: sounds, bitmaps, string lists and models that play over the maps' tags
of the same names, on this machine only (a high-res audio or texture pack, a
translation, higher-detail models that keep the map's nodes, markers and
regions). Every mod in the folder is on, in alphabetical order moved as the
mods ask (`load_after`, `load_before`); the main menu's Mods lists them as a
resource pack list does, the mod at the top playing over those below it,
turns them off and moves them, and keeps that in `mods/load_order.toml`.
Mods that say they cannot be played together (`incompatible`) are asked
about at startup. The console's `mods_list` lists them, `mods_reload` reads
their files again and `mods_enable false` plays the maps' own tags. The game
checks every file before it plays it, and leaves out (with a line in
`debug.txt`) one it cannot trust or that does not fit the map's tag it
replaces. A mod changes nothing that the machines of a
network game agree on. Refer to [docs/mods.md](../../docs/mods.md).

## Streamer mode

Streamer mode (Settings > Network Setup > Streamer Mode, `streamer.enabled`)
hides offensive words as stars wherever the game draws text that other
people or files wrote: the text chat's lines, players' names over their
heads, in the chat, in the kill feed, on
the scoreboards and in the lobbies, the server browser's games, the host's
notices in the console, map and mod names, and the text of a map's or mod's
own string lists, as well as the message boxes about mods and maps. It
changes only what this machine shows: the names others see, and what the
machines send each other, stay as they are.

The words come from Surge AI's rated list of English profanities, reviewed
for the game (`port/assets/text_filter`), in three groups, each with a level
that hides that severity and worse:

| Group | Setting | Default | What it has |
| --- | --- | --- | --- |
| SLURS | `streamer.slurs` | `"mild"` (all) | Slurs about race, ethnicity, nationality, religion, sexuality, gender and disability |
| SWEARING | `streamer.swearing` | `"strong"` | Swearing and sexual words; the mildest (damn, hell) show at `"strong"` |
| INSULTS | `streamer.insults` | `"off"` | Name-calling that is not a slur |

A word is found however it is dressed: in capitals or with accents, in
look-alike letters (Cyrillic, Greek, full-width, small capitals), in leet
(`0` for o, `@` for a, `ph` for f), with its letters stretched ("fuuuck"),
with punctuation between them (`f.u.c.k`), spaced out (`f u c k`, `fu ck`),
and with characters the game does not draw (zero-width spaces, the menus'
`|` codes) between them. Each word may be found inside a name, at a word's
start, or only as a whole word, as fits it, and some words are never
hidden though a hidden one is inside them (Scunthorpe). `python3
tools/text_filter_terms.py --check "some text"` shows what would be hidden.

What it cannot catch: letters added into a word or its letters scrambled, new
spellings, a word split between two names or two lines, voice chat (mute a
player from the scoreboard, or set `audio.voice_volume` to 0), and pictures.
What you type is shown as you type it.

Your own words: `text_filter.txt` in the data root, with lines of `add
<word>` (hidden whenever streamer mode is on) and `allow <word>` (never
hidden), read when the game starts and when the settings change. The web
build's page draws its own list of mods, which is not filtered.

## Map checks

The game reads a map's tags straight into memory and uses them as its own
structures: every pointer, count, index and enum in them is the map's, and
the game writes values into tags as it runs. So before anything reads a
map's tags, the port checks every tag against a schema of its group
(`game/tag_schema_*.c`, read by `game/tag_validate.c`), and each structure
BSP as it loads:

- Every block and every piece of data must lie in the tags (or the BSP) and
  overlap no other. Otherwise the game refuses the map.
- A block with more elements than the game has room for is cut to the
  maximum. A tag reference that is not a tag of the right group becomes
  none. So do an index past its block and an enum past its values (or they
  become 0, where the game cannot take none). A string gets its terminator.
  Values that the game sets as it runs are reset.
- Checks that the schema cannot express run last: the BSPs' and the models'
  graphs, vertex and index buffers, and indices into other tags.

Each correction goes to `debug.txt`. The game's own maps need none.
`build/linux/map_validate [--strict] map.map...` runs the same checks on map
files without the game, and `tools/test_linux_port.py` runs it on the maps
in `assets/maps`. `map_validate --fuzz <runs> map.map` changes a few words
of the tags at random in each run. The checks must not crash or hang, and a
map that they let through must need no more corrections.

A map's scripts can call only the script functions that a map needs (the
allowlist in `hs/hs.c`). They cannot call the functions for files, the
saved state of the game, the console, debugging or cheats. A script that
calls one does not run. The developer console can call every function.

(OpenCE's; not in Arena Evolved, whose Custom Edition maps are
ChupathingyCE's: see "In Arena Evolved" below.) Halo Custom Edition maps get
the same checks (those that need OpenSauce are refused). Their own loader (`game/cache_file_formats.c`) reads them into
their tag cache at 0x40440000 and converts what Custom Edition lays out
differently, then the validator checks their tags and each of their BSPs as
it checks this build's maps, before the game converts their models, BSP
geometry and scripts. Put them with `bitmaps.map`, `sounds.map` and
`loc.map` in `custom_maps`, beside `maps`. Windows and Linux also look for
an installed copy of Halo Custom Edition. To choose one yourself, set
`paths.custom_edition` to the folder containing `maps`. If discovery finds
no installation, OpenCE can read all three resources from a Steam copy of
MCC in `halo1/maps/custom_edition`. Files in `custom_maps` still win.
In LOAD LEVEL, choose CUSTOM EDITION for campaign
missions. In SELECT MAP, choose CUSTOM EDITION and then CAMPAIGN for network
co-op or MULTIPLAYER for multiplayer maps. The setting `game.custom_edition =
false` refuses them. `map_validate` checks them too, with the resource maps
beside each map or in `--maps <folder>`. See
`docs/custom_edition_caches.md`.

Defensive checks stay in the game code too. An index into a tag block, the
tags or a tag's data that is out of range gets zeros (`tag_empty_data` in
`tag_files/tag_groups.c`), not other memory.

A map's name must be its file's: the cache file slots are found by the name
in the map's header, so a map file whose header names another map (a
renamed one) is refused, not copied again for ever. The `loading.tga` a map
pack may put in the maps folder is read only if it is an uncompressed 24-bit
picture of 320 by 240, the loading screen's texture.

A checkpoint (`savegame.bin`, in the profile's folder) and a core are
images of the game state's memory: with the data arrays' pointers to their
elements, the objects' memory pool's blocks and the references to them, and
the caches' procedures. Before one is taken, each of those is checked
against what the game made at startup (`game_state_image_accept` in
`saved games/game_state.c`): an image that does not match (a damaged or
crafted file) is refused, and the level starts over.

The HUD now stores 64 script nav points per local player. Checkpoints and
cores saved with the four-point limit have a different allocation layout
and cannot be loaded. The co-op host's lists for resending these markers
are outside the saved game.

In Arena Evolved:

- A Custom Edition map (Halo PC's format) is checked as before
  (`game/ce_map_checks.c`), not by the Xbox schema, its structure bsps too.
  `map_validate` refuses such maps, since it reads only the Xbox's format.
- `map_validate` reads Halo 1: NHE's ui.map, a10.map and atlas.map as the
  game does (a stream short by the header's rounding). NHE's maps get many
  corrections, nearly all of them their tags' parent groups.
- A modded disc's map (read from `discs/<disc>/maps`, or `mods/<disc>/maps`) may hold bytes that are the
  same once for several structures, as CE+ X's ui.map does (`extent_claim`
  in `game/tag_validate.c`, `tag_validate_allow_shared_bytes`;
  `map_validate --mod`): an overlap is allowed only from the same first
  byte, and only where the structures are of the same kind, or share no
  runtime value and come through the check unchanged. The walk of a shared
  element may not correct it. Every other overlap is refused, and in any
  other map every overlap is, as upstream's check does.
- Halo PC's script functions and globals that ChupathingyCE adds are
  allowed in maps, and a Custom Edition map's scripts may also set
  `rasterizer_wireframe` (H2_Zanzibar's does; `hs_external_global_settable_by_ce_maps`),
  no other global the list refuses. `create_local_players` makes at most
  four players whatever `player_spawn_count` says. The main menu's
  scripts (a main menu scenario in ui.map) may also call `map_name`,
  `texture_cache_flush` and `sound_cache_flush` (CE+ X's menu does).
- Custom Edition, HaloMD and Halo PC retail maps are ChupathingyCE's
  (`ce_*.c`, `map_families.c`: `<file>@ce`, `<file>@md`, `<file>@pc`, from
  `maps_ce`, `maps_md` and `maps_pc`, and the older `maps/ce`, `md_maps`
  and OpenCE's `custom_maps`). OpenCE's own Custom Edition loader
  (`custom_edition_*.c`, `cache_file_formats.c`) is not in the tree, as in
  ChupathingyCE 0.7.1; `map_validate` reads only the Xbox's format.
- Upstream's sounds of tag files (`audio.loose_sounds`, `loose_sounds.c`)
  take their encoder from `game/loose_sounds_encode.c`: OpenCE's, out of
  its Custom Edition sound unit, with ChupathingyCE's Ogg Vorbis decoder.
- A network game's map name is checked as ChupathingyCE 0.7.1d checks it
  (`network_game_client_map_name_is_valid`: '@' and Custom Edition names'
  punctuation taken, Windows's device names refused).
- A downloaded map's scripts (`game.downloaded_maps`) are held to
  ChupathingyCE 0.7.1d's tighter list on top of the above; a mod's maps
  are not downloaded maps.
- Delta Stats (`network.report_events`) and crash reports
  (`crash_reports.upload`) are off: the first an opt-in, the second never
  sent (`crash_reports_armed` in `src/crash_report.c` is always false).

## What operates

| Area | Status |
| --- | --- |
| Game code | All 466 C files of the game. The changes are in "Game source changes". |
| Graphics | Direct3D 8 on OpenGL 4.5 core through SDL3 (`src/d3d8_gl.c`). The port translates the NV2A vertex shaders and register combiners to GLSL. It decodes all the Xbox texture formats. The vertex and index buffers come from a GL copy of the Xbox memory. |
| High-res HUD | The HUD is drawn from high-res assets: redraws at 8x the size of the maps' bitmaps (4x for the largest), in `port/assets/hud`. They cover the meters, counters, panels and their outlines, the motion sensor, reticles, waypoints and scopes, but no bitmap with English text. `tools/hud_assets.py` makes them from the SVG redraws (the weapons' reticles from those of the PC HUD sheet that match the Xbox's exactly, the sniper rifle's 2x and 10x set in Overpass), and the build embeds them in the executable. When the game uploads one of those bitmaps, `src/hud_hires.c` gives the high-res texture in its place, if the bitmap's pixels are those of the English maps: another language's maps keep their own. The game sizes and places the HUD from its tags as before. `display.high_res_hud = false` turns this off. |
| High-res text | The menus' and HUD's text is drawn with Overpass (`port/assets/fonts`, SIL Open Font License) in place of the maps' bitmap fonts, which are Interstate. `src/text_hires.c` rasterizes each glyph with stb_truetype (`port/third_party/stb`) at the resolution the game draws at, into an atlas that a placeholder bitmap of the game stands for. The game lays the text out from its font tags as before: each font is as tall as its tag's capitals, and narrowed where the tag's letters are narrower than the Xbox maps' (the fonts of a Custom Edition `loc.map`), so that its letters do not run into each other. The menus' titles (the screens' headers and the main menu's items) are pictures of text in the maps, so they are drawn as the high-res HUD is: `tools/title_assets.py` sets each one again in OpenCE, Roger White's public-domain Newtown respaced to match the maps' commercial title typeface (`tools/title_font.py`), at 4x the bitmap's size over its own plate or glow, each letter placed where the map's letter is, in `port/assets/titles`. The postgame carnage report's title is set over a hand-made SVG redraw of its panel (`port/assets/titles/svg`) instead. The A, B, X and Y button icons beside the menus' key labels and in their text ("Press A to Join") are drawn from hand-made SVG redraws at 8x the size of the maps' bitmaps (`port/assets/buttons`, made by `tools/button_assets.py`), in the same sizes and places. `display.high_res_text = false` turns it off. |
| Anti-aliasing | Off unless `display.anti_aliasing` is set (`src/d3d8_gl.c`, `src/xgpu_post.c`). FXAA (written in the port) and SMAA (`port/third_party/smaa`, MIT licensed, at its HIGH preset, compiled as GLSL) are passes over the 3D view of each window, after the lens flares and before the HUD and the menus (`render/render.c`). Their programs are built when the setting is chosen. Supersampling draws the render targets the size of the screen at two times the resolution in each direction, and the display blit scales them down. Multisampling draws the back buffer and its depth buffer into multisampled renderbuffers, and with them any target that is drawn together with one of them (a mirror's view, in the secondary target with the back buffer's depth buffer), so that the attachments of a framebuffer are all multisampled or none is. A target's pixels are resolved into its texture before something reads the texture (as a texture, or at the display blit). Visibility tests count samples, divided by the samples of a pixel. An alpha-tested surface (foliage, grates) covers the samples of a pixel in proportion to its alpha past the reference (`gl_SampleMask`, not on Android). |
| 10-bit colour | Off unless `display.color_depth` is `10` (`src/sdl_platform.c`, `src/d3d8_gl.c`). The window is made with 10 bits a channel, or again with 8 if the driver refuses. If the window has them, the back buffer's texture, its multisampled renderbuffer, and the copies that bloom and the anti-aliasing passes make of it are `GL_RGBA16`. It is a normalized format, so blending clips at white as the Xbox's 8 bits do. `GL_RGB10_A2` would be smaller, but the game keeps its own data in the alpha, for which 2 bits are too few. The display blit converts to the window's 10 bits. |
| Dithering | Off unless `display.dithering` is on (`src/d3d8_gl.c`, `src/xgpu_post.c`). The back buffer is `GL_RGBA16`, as for 10-bit colour, and a shader shows it in place of the blit. Each channel goes to the window's step below or above by interleaved gradient noise (Jimenez, 2014), so that an area's mean is the finer colour. The noise is a little narrower than a step, so a value on a step stays there, and it does not move, so a still picture is still. Screenshots are taken before it. |
| HDR | Off unless `display.hdr` is set (`src/d3d8_gl.c`, `src/xgpu_post.c`). The back buffer's texture, and its multisampled renderbuffer, is `GL_RGBA16F` (`GL_HALF_FLOAT` on Android), with the same `GL_DEPTH24_STENCIL8` depth buffer. The game's pixel shaders give colours from 0 to 1, as the NV2A's register combiners did, so the light past white comes from blending, which a floating-point target does not clamp. The tone mapping pass is a pass over the 3D view of each window, before the anti-aliasing (`render/render.c`): it takes each pixel from gamma 2.2 to linear light, multiplies it by `display.hdr_exposure`, applies the curve, and returns to gamma 2.2. It writes the colour only, since the game keeps its own data in the alpha. The display blit becomes a draw that clamps to 1, or, in a floating-point window, gives scRGB (linear light, 1 at the display's SDR white, which SDL reports with the headroom). The settings are read between frames; a change of `display.hdr` makes the back buffer again in the other format. |
| Sound | Xbox DirectSound on SDL3 audio (`src/dsound_sdl.c`): PCM and Xbox ADPCM, mixed at 48 kHz in stereo or 5.1, with volume, pitch, mix bins, distance, pan, occlusion and obstruction, and the Doppler effect of the velocities that the game gives the sounds (a Banshee's pitch falls as it passes), optionally including positioned stereo sources (`audio.stereo_doppler`, off by default). A sound the game cuts off (each shot of a rapid-fire weapon cuts off the last) fades out over 5 ms rather than stopping dead, which clicked. The [Xbox audio walkthrough](../../docs/reading/xbox_audio.md) explains the measured HRTF, 24 kHz reverb, level handling and remaining differences (including unimplemented cones). On 5.1 the game gets the AC-3 speaker setting of the Xbox and sends its 2D sounds to the center and back speakers, 3D sounds use HRTF and share the front and back pairs, and the reverb plays from the front and back pairs. The game sends nothing to the LFE channel. |
| Input | XInput on SDL3 (`src/xinput_sdl.c`): keyboard, mouse, gamepads with rumble, and the debug keyboard for the console. |
| Files | The Win32 file functions and the MSVC file functions on POSIX, with the translation of Xbox paths. |
| Threads | Threads, events, mutexes, critical sections, interlocked operations and alertable waits. |
| Memory | The port reserves the Xbox memory at `0x80000000`. Thus the game gets the fixed addresses that it expects. |
| Saved games | The Xbox `UDATA` layout, with SHA-1 signatures. |
| Networking | Winsock on BSD sockets. System link on a local network and on the internet. |
| Bink video | Decoded with FFmpeg behind the Bink calls the game makes (`port/linux/src/bink_ffmpeg.c`), from the disc's `bink/` folder (`d:\bink\*.bik`). The build makes its own static FFmpeg for its target (`tools/ffmpeg_build.py`; `configure.py --without-ffmpeg` leaves it out). A missing or unreadable movie is skipped, as on the Xbox. |

## How the port operates

### The compiler

`tools/linux_build.py` compiles the game with clang and these options, which
give the ABI of the MSVC compiler:

- `--target=i686-linux-gnu`: 32-bit x86.
- `-fms-extensions`: the MSVC extensions.
- `-fshort-wchar`: 16-bit `wchar_t`.
- `-malign-double`: 8-byte alignment of 64-bit members.
- `-fcommon`: tentative definitions, as in C89.

glibc gives only ISO C (`__STRICT_ANSI__`). Thus POSIX names, for example
`random`, do not conflict with the names of the game.

These files supply the MSVC functions that clang does not have:

| File | Contents |
| --- | --- |
| `include/halo_linux_prefix.h` | The first header of each file: the architecture macros of the SDK, MSVC `__inline`, SEH keywords, `__declspec(selectany)`. |
| `include/` | Headers that add MSVC names to the C runtime headers. |
| `port/include/xdk` | The Xbox SDK declarations. The compiler reads this folder after all the other folders. |
| `tools/linux_msvc_semantics.py` | Makes a header that declares each struct tag at file scope, as MSVC does. It also makes the header inline functions weak, as the COMDAT functions of MSVC. `game/msvc_comdat.c` gives one external copy of each. |
| `include/halo_linux_winsock_names.h` | Gives new names to the Winsock functions of the SDK. Thus they do not link to the glibc functions with the same names. |
| `include/halo_linux_source_fixups.h` | Declares the port's functions that the game's sources call. |

`tools/linux_link_check.py` stops the link if a weak reference has no
definition. Without this check, the linker gives the reference the address
0.

### The platform layer (`src/`)

- The files `posix_*.c` use glibc. The compiler uses the ABI of the host
  for these files, because some glibc structures have a different layout
  with `-malign-double`.
- The other files include the SDK declarations through `platform.h`. Thus
  the compiler examines each definition against the SDK prototype.
- `src/halo_linker_common.c` gives weak storage for some globals of the
  January link, and for `fast_ftol_C`.
- `main/d3d_intimacy.cpp` reads a private structure of the Xbox Direct3D.
  The Linux build does not use this file. `src/d3d8_gl.c` gives
  `d3d_find_flipcount`.
- The build returns small structures and unions in registers
  (`-freg-struct-return`), as on Win32.
- The GPU driver cannot open the kernel's `trace_marker`
  (`src/posix_trace_marker.c`). SteamOS keeps kernel tracing on for its GPU
  performance captures (`gpu-trace.service`), and its Mesa then writes a
  marker for each traced driver function: on the Steam Frame, some 480,000
  writes a second, which took the game from the headset's 72 Hz to about
  50 frames a second. The Steam Deck runs the same service, but its Mesa
  (25.3, 32-bit and 64-bit) has no markers to write: there the refusal
  changes nothing (measured: the same frame times and power either way).
  `HALO_GPU_TRACE_MARKERS=1` lets the driver write them, to capture with
  gpuvis.

Before its presentation blit, `D3DDevice_Present` in
[`src/d3d8_gl.c`](src/d3d8_gl.c) restores the window's draw framebuffer after
looking up the source framebuffer. Creating a source entry binds both read
and draw targets; without restoring the draw target, the first presentation
can blit the back buffer onto itself. Loading-screen draws can create that
entry earlier and mask the defect when saved map caches are absent.
The [presentation regression](../../tools/harness/tests/test_present_framebuffer.py)
covers new, reused and changed source framebuffers, HDR presentation and its
blit fallback. This fixes the binding defect found during
[GulchCE issue #80](https://github.com/chestahh/GulchCE/issues/80), but does not
establish the cause of the reported persistent Android geometry loss.

### Game source changes

Five files of the game have changes for clang. These changes do not change
the MSVC objects: a comparison of all 612 C objects showed no difference in
code or data.

| File | Change |
| --- | --- |
| `cseries/cseries.c` | The naked function `stristr` uses `[ebp+8]` and `[ebp+12]` for its parameters. |
| `bitmaps/bitmap_drawing.c` | `*((word *)p)++` is now `*(*(word **)&p)++`. |
| `rasterizer/xbox/rasterizer_xbox_hardware_bitmaps.c` | `&(T *)x` is now `(T **)&x`. |
| `hs/hs.c` | Local prototypes that did not agree with `ai_script.h` are removed. |
| `units/vehicles.c` | The local prototype of `unit_update_animation` uses the type of `units.h`. |

`math/real_math.h` had a copy of `plane2d_from_points` that did not agree
with the function in `effects/decals.c`. clang used the copy, and parts of
levels were not visible. The copy now agrees with the function.

Other changes:

| File | Change |
| --- | --- |
| `scenario/scenario.c` | The BSP connection tables have names, not MSVC offsets. |
| `rasterizer/xbox/rasterizer_xbox_environment_fog.c` | A local pointer gets its value from the file-scope array with the same name. |
| `game/player_control.c` | The mouse aims the player on controller 1 directly. |
| `game/player_control.c` | `dualsense_game_update` (`game/dualsense_game.c`) runs after local input, including menus and dead players, and requests feedback from the weapon, physical action mapping and gameplay state. Map initialization/unload calls `dualsense_game_reset`; the saved-game before-load callback resets checkpoint history too. See the [DualSense walkthrough](../../docs/reading/dualsense.md). |
| `game/player_queues_new.c` | When a client machine's input stops arriving, its player stands still but keeps its one-shot buttons (flashlight, action, equipment, reload) pressed. Holding them does nothing. If they were released, each one still held when the input comes back would fire a second time. |
| `sound/game_sound.c` | The game calculates the obstruction of each sound one time for each tick, not for each frame. |
| `effects/player_effects.c` | A camera shake or impulse is drawn as the first frame after a tick made it by every frame until the next tick, as the Xbox drew it for the tick: its full scale showed only on that first frame, an eighth of the tick at 240 frames a second, so firing shook the view a fraction as much, and the assault rifle's short kick hardly at all. |
| `camera/camera_scripting.c` | A cut the scripts make (a camera point set at once, unless the camera is at it already, an animated camera started, the scripted camera turned on or off, a first-person or dead camera) tells the frames' interpolation (`render_interpolation_cut`), which draws that tick's camera and objects as they are, not mixed from the shot before (`display.interpolation`). |
| `camera/observer.c` | The camera's turns however small are made and measured (`observer_apply_rotational_displacement`, `observer_rotation_vector_from_matrices`). The observer, which the port moves every frame drawn, turns the camera a step a frame toward where it is to look; `normalize3d` calls a vector of less than 0.0001 none, so at thousands of frames a second a slow turn's steps were not made and a turn left of less than 0.0002 was taken for none: the main menu's camera moved but never turned. |
| `sound/sound_manager.c` | Music and scripted dialogue keep their channels when effects fill a pool. Other sounds, including ordinary unit combat chatter, retain their class priorities and distance tie-breaks (OpenH1 issue 1125). |
| `sound/sound_preferences.c` | Larger channel pools accommodate replacement sounds that share music's stereo format. Android and web use smaller budgets; these are allocation limits, not measured device performance guarantees. |
| `sound/sound_definitions.c`, `sound/sound_definitions.h` | Sound ranges can choose from up to 256 variations. Extra played bits are kept outside the tag, reused when mod ranges retire and reset on map changes. Allocation failure temporarily limits a pick to the first 32 without changing the tag; ranges of 32 or fewer keep their original picks and random-seed progression. See [sound channels and variation selection](../../docs/reading/audio_channels.md). |
| `sound/sound_manager.c`, `camera/observer.c`, `camera/director.c` | The listener's velocity, which the Doppler effect takes, is the game's velocity for the camera's position as if it were fixed to the unit the camera follows (`director_get_followed_unit`, `object_get_point_velocity`), as the sounds on that unit get theirs, so that they cancel exactly, from a chase camera too, even through a network client's corrections and a turret's swing, and swinging the camera round adds nothing. With no such unit (a cinematic's camera, a flying one) it is measured from how far the focus moves from one tick to the next (`listener_measure_velocity`, `observer_get_focus_position`), and none across a jump of more than 10 world units a tick. The observer's velocity, which the game gave, is a tick's motion divided by a frame's time on the native ports, several times too fast at a high frame rate, and zero while a cinematic forces the camera, so that sounds moving with the camera rose in pitch. |
| `sound/sound_manager.c`, `sound/sound_dsound_xbox.c` | A stereo sound in the world, panned towards where it is, is shifted by the Doppler effect as a mono one is: the game gives the mixer how fast it comes towards the listener (`dsound_port_set_channel_stereo_position`). The Xbox played stereo sounds flat; panned, without it, a Pelican's wind held its pitch while its engines' changed. The mixer applies it only with `audio.stereo_doppler`, off by default. |
| `sound/game_sound.c`, `objects/objects.c` | A sound on an object moves as the point it is attached to does, with the spin of the object it rides (`object_get_point_velocity`), not only as the object's centre does, for the Doppler effect. The listener's velocity has the spin in it: without the sounds' too, a vehicle's own engine rose and fell in pitch for whoever rode it as it turned. |
| `sound/sound_manager.c` | A track of a looping sound that is gone stops, even in the millisecond it started (`refresh_sound`). The Xbox never drew three frames in one millisecond; the port can (the null renderer, no frame limit), and then read the deleted looping sound and crashed. |
| `cseries/errors.c` | `debug.txt` stays open between lines. A line that is the same as the line before it is counted, not written again (`last line repeated N times`). At 64 MB, `debug.txt` becomes `debug.old.txt` and a new `debug.txt` starts; the platform's own lines (`platform_log`) count towards it, and that writer rolls the file too. |
| `effects/contrails.c` | Contrail points age a tick at a time, on the first frame after each tick, as on the Xbox, where each of a point's states lasted at least a frame: a Shade's or a Spirit's points (states of 0.01, 0.05 and 0.005 seconds) lived 133 ms there, and about half that aged each frame at 240 frames a second. They are made and aged by the ticks' own time, a 30th of a second each, as the Xbox's frames were, not by the frames' time since the last tick (four or five frames' at 144 frames a second), which made a short trail's fades change from tick to tick: a far plasma turret's trail flickered. A point's physics and fades therefore step once a tick, not on every frame, as on the Xbox. |
| `networking/`, `game/`, `interface/`, `bungie_net/network/` and the pools of objects, effects and sounds | The system link limits and the memory for them. |
| `game/`, `objects/`, `units/`, `networking/` | The distributed netcode. Refer to `NETCODE.md`. |
| `units/units.c` | When a unit readies a weapon, a current weapon it does not carry is cleared, not put away (`unit_ready_desired_weapon`). On a co-op client, the current weapon can be one the host's updates already took away, and putting it away would detach it from a parent it does not have. |
| `cache/cache_files.c` | When a map's tags load and unload, the port finds the bitmaps that the high-res HUD replaces (`game/hud_hires_tags.c`), adds the tags of the menus to the menus' map (`game/menu_tags.c`), and plays the mods' tags (`game/mods.c`). |
| `cache/xbox_sound_cache.c`, `cache/xbox_texture_cache.c` | The samples of a mod's sound are copied from memory, and the pixels of a mod's bitmap read from its file and laid out for the hardware, at once (`game/mod_sounds.c`, `game/mod_bitmaps.c`); a mod's linear bitmap need not have rows of whole steps of the pitch. |
| `hs/hs.c` | The console's `mods_reload`, `mods_enable` and `mods_list`, which a client may run too. |
| `ai/action_vehicle.c` | On Custom Edition maps, AI can take a seat in any unit a script sends it to, bipeds included, as on Halo PC (`ai_scripting_go_to_vehicle_internal` accepts any unit). On Xbox maps, only vehicle seats. |
| `hs/hs_runtime.c`, `hs/object_lists.c`, `units/units.c`, `objects/scenery.c` | A script that holds an object or a list that no longer exists gets none, not a crash: a global, a function's result or an argument with a deleted object's index is none, and walking a list passes over the objects that are gone. `list_count` still counts them. |
| `interface/ui_widget.c`, `interface/ui_widget_event_handler_functions.c`, `interface/ui_widget_game_data_input_functions.c` | The main menu is the PC version's from `port/assets/menus` (`display.menus`); the menus' widgets can call the port's functions (`game/menu_functions.c`) and send the PC version's custom activation event; the port's functions can tell a screen gone back to from one opened (the settings screens' changes kept while a page is open are shown only then); the widgets' memory is 256 KB, not 16 KB; the main menu switches between the Xbox's menus and the PC version's (`game/menu_switch.c`); the main menu and Multiplayer clear co-op's controllers, so that a gamepad going back to controller 1 is not a controller unplugged; the lobby's split screen players leave alone, and one who quits in game is not joined to the next game (`interface/player_ui.c`); Create Game > LOCAL hosts as the others do, then takes no other machine, as the Xbox's split screen (the bots' games); the gametype chosen (the gametype list's, Server Setup's) is the playlist's too, as the map is, so that each round after the first is set up with it, not the none the server was made with. |
| `interface/player_ui.c` | Fast setup opens the pregame screen through the port's menus (the lobby), as `interface/ui_widget.c` does. |
| `interface/ui_widget.c` | After a won network co-op level, the host gets the same pregame screen as a client. Its START NOW starts the next level, which `network_game_server_port_cooperative_won` has already set up. The original shows the host the map select, which pauses the countdown and lists multiplayer maps. |
| `game/game_engine.c`, `game/game_engine.h`, `game/game_engine_slayer.c`, `game/game.c`, `game/aim_assist.c`, `game/players.c`, `objects/damage.c`, `objects/objects.c`, `units/units.c`, `items/weapons.c`, `saved games/playlist_profile.c`, `saved games/saved_game_files.c` | OpenCE's gametypes (`game/game_modes.c`, "OpenCE gametypes"): the gametype's PC options carry a mode and Hardcore with their options; the built-in ones are written after the Xbox's default gametypes; Infection's and Gun Game's game engines are Slayer's with their rules, Headhunter's King's (`game/game_engine_king.c`: its score is the skulls delivered, not the time on the hill); SWAT's headshots, Hardcore's motion sensor, aim assist and restore of the killer; Infection's zombies' skulls, grenades, powerups, seats and melee. |
| `game/game_time.c`, `main/main.c` | With `debug.fixed_step`, a game of one machine runs a tick a frame, each frame taking a tick's time, so that it plays the same every time (`tools/stagekit`). |
| `input/input_abstraction.c`, `game/player_control.c`, `game/players.c`, `game/player_queues_new.c`, `units/units.h` | The keyboard and mouse's actions (`src/xinput_sdl.c`, `include/halo_keyboard.h`) join controller 1's game controls; their reload key reloads on its own, and their action key only acts (a control flag of the port's, sent with the player's action, stops the reload the controller's X falls back to). |
| `saved games/player_profile.h`, `interface/player_ui.c` | A sixth button layout, the Master Chief Collection's Bumper Jumper (`profile.button_preset` 5), and a seventh, Fishsticks (6: zoom on the left trigger, melee on the right stick's button, grenade throw on the right bumper, crouch on B, grenade switch on the pad's left), and an eighth, Recon (7: the standard buttons with action and reload on the right bumper, grenade switch on the left bumper, flashlight on X). A layout the build does not know (a later build's) gets the standard buttons, not none, which moved start and back and stopped the game. |
| `sound/sound_manager.c`, `interface/hud.c`, `game/game_engine.c` | The music's and the other sounds' volumes; the HUD's and the scoreboard's settings are read again when Settings changes them. |
| `game/callouts.c`, `game/game_engine.c` | CALLOUTS (`game.callouts`): from game time and the item timers' spawns (`game/item_timers.c`), the callouts planned 30 s ahead from the clips' lengths (the items' calls first, by CALLOUT DETAIL, the clock's fitted around them) and said one at a time through `src/callout_voice.c`. |
| `game/spawn_heat.c`, `game/game_engine.c`, `game/players.c`, `render/render_spawn_markers.c` | SPAWN HEAT (`display.spawn_heat`): every 6 ticks, for each view's player (or an enemy), each spawn's rating by `game_engine_get_starting_location_rating_ex` (the stock rules, one copy: the stock functions call the `_ex` ones with no unit left out and no reason, bit for bit as before, `tools/spawn_heat_check.c`), why it rates 0, and its chance of being picked (`spawn_heat_probabilities`, exact, not sampled); the markers' colours and crosses; a flash at a real spawn from `player_spawn` (host, local) or `network_player_attach_unit` (a client: the spawn under the new unit). |
| `rasterizer/xbox/rasterizer_xbox_shadows.c` | With larger shadow maps (`display.shadow_resolution`), the blur's taps stay half a texel apart, and more passes widen it to cover the same part of the map as on the Xbox. |
| `rasterizer/xbox/rasterizer_xbox_screen_effect.c` | A screen effect's passes (a scope's zoom blur) cover the whole screen when it is drawn at more pixels than the Xbox's: each pass's quad, and its texture coordinates with it, is moved back by the half pixel of the game's 480 lines that the shader translator adds (`src/nv2a_vsh.c`). Without that, the first pixels on the left and top were never drawn, and the zoom's warp spread their stale contents into a dark band down the left and along the top of the blur. |
| `rasterizer/rasterizer_cinematics.c` | In split screen, a cinematic screen effect is drawn without its blur and video effect, which only work with one window. The original quits with a fatal error instead. |
| `rasterizer/rasterizer_lights.c` | Each lens flare's occlusion test has a slot of its own, kept while the flare goes on being tested, and the flare's visibility is read from there. The Xbox waited for each test at the start of the next frame, so the test at each place in the frame's list of flares was that flare's; the native builds read the counts two or more frames late, and as flares come into view and go out of it, a flare was read another's count, and a hidden one's put it out (the Pelicans' thrusters, a corridor's lights). A slot just taken gives the last flare's count while the GPU is behind or drops tests, so it is read only once a count of one of the new flare's own tests has come: the renderer numbers each index's tests and says which one a count is from (`xgpu_visibility_tests_ended`, `xgpu_visibility_test_counted`: `src/d3d8_gl.c`; Vulkan's host gives each count with its test's number, `port/android/host/host_vk_visibility.c`; deko3d's guest takes a test's count as come once the GPU has finished its submission, `port/switch/guest/d3d8_dk.c`). A flare that finds no slot is tested where no count is read, and keeps its visibility. |
| `rasterizer/rasterizer.c` | The 128 KB of vertices of the debug display of a model's vertices are static, not on the stack: the compiler inlines the function in `render_model`, and the Windows build probed the stack a page at a time for every model drawn. |
| `render/render.c` | The 3D view of each window is tone mapped (`display.hdr`) and antialiased (`display.anti_aliasing`) before the HUD is drawn. |
| `render/render.c` | `render_initialize` reads the structure culling tests from `display.structure_culling`. |
| `models/models.c` | A model's size, which chooses its level of detail and whether it is drawn, is scaled as `display.model_detail` says (`halo_model_detail_scale`, `src/d3d8_gl.c`), and each permutation draws the level `game/model_detail.c` chooses from the model's (stock: the model's). |
| `interface/hud.c` | In multiplayer, players' names are drawn above their heads (`display.player_names`, `display.player_name_scale`); F3 (`controls.teammate_names`) hides and shows teammates'. |
| `interface/interface.c`, `interface/hud_draw.c`, `interface/hud_unit.c`, `interface/hud_weapon.c`, `interface/hud_messaging.c`, `game/game_engine.c` | The HUD's pass of each view clips the view's window to the HUD area, a part of the screen (`display.hud_area`, `hud_area_begin`), and the nav points' off-screen arrows keep to it (`interface/hud_nav_points.c`); the HUD's split-screen choices go through `hud_split_screen_layout` (`display.compact_hud`); the scoreboard fades in `display.scoreboard_fade`'s time. |
| `interface/hud.c` | On a map whose globals have no multiplayer HUD bitmap (some Custom Edition campaign maps), no teammate marker is drawn. `hud_draw_player_name` already skips the player's name there. |
| `interface/hud_nav_points.c` | A map's scripts can keep 64 nav points on a player's HUD, not 4 (`include/halo_port_capacity.h`). A map that asked for more left the rest off. |
| `text/draw_string.c`, `interface/terminal.c`, `interface/virtual_keyboard.c` | Streamer mode's words are hidden in every string drawn or measured (`game/text_filter.c`), but in the console's line and the virtual keyboard's text being typed. |
| `interface/progress_bar.c` | The loading screen is made by the CPU (`game/loading_screen.c`) and put over the back buffer (`src/d3d8_gl.c`): the Xbox drew it from its front buffer, through a texture made from that buffer's address, with no vertex shader, which the port's Direct3D does not have. |
| `game/game.c` | A level's load holds the loading screen for `display.loading_screen`'s seconds; the menus' accept skips the rest of the wait (`game/loading_screen.c`). |
| `rasterizer/rasterizer_text.c`, `text/draw_string.c` | Text is drawn from an atlas of the fonts' glyphs, rasterized at the resolution the game draws at (`src/text_hires.c`), when the font has every character of the string. Text can be drawn scaled about a point (`rasterizer_text_set_scale`), as the players' names are. Each glyph's advance is centred on the font tag character's, so the layout is the same, and a glyph is cut at a text box only where the font tag's character visibly was. |
| `interface/first_person_weapons.c` | The first-person hands are drawn with the unit's shield modifier shader, as its body is (`display.viewmodel_shield`). A first-person animation started without blending into it (a melee, the weapon readied or overheated) tells the frames' interpolation (`render_interpolation_first_person_cut`), which draws that tick's pose as it is, not mixed from the pose before (`display.interpolation`). |
| `render/render_objects.c`, `objects/objects.c` | In first person, your own body is drawn from the waist down with the pose `first_person_legs.c` makes (`display.first_person_legs`); the waist it found and the mesh `object_mesh.c` read are forgotten on a new map. |
| `units/bipeds.c`, `units/units.c`, `objects/damage.c`, `game/game.c` | A body falls as a ragdoll (`game/biped_ragdoll.c`, `game.ragdoll_players`, `game.ragdoll_ai`; AE hooks): on a client, and in a game of one machine, it moves the body in place of its physics and death animation; the host of a network game moves and poses its bodies as before and only draws them as their ragdolls lie (`game/render_interpolation.c`), and a client takes no position from the host for a body its ragdoll moves (`game/network_objects.c`). The killing blow and later blasts push the ragdoll where they hit, and the ragdolls are forgotten on a new map. |
| `render/render_objects.c` | After a biped's body (and its shadow), the weapons it carries but does not hold are drawn on its back and thigh, in their models' resting pose, held by the body's spine and thigh nodes (`ae_backpack_weapons.c`, `display.backpack_weapons`). |
| `objects/widgets/lightning.c` | A lightning's bolt keeps its shape through the frames of a tick and takes a new one with the next, as on the Xbox, which drew a frame a tick: its random offsets (its markers', its points' jitter, its texture's) were drawn each frame, so at high frame rates it took a new shape every frame and flickered several times as fast (the light bridges' lightning in Assault on the Control Room, 343 Guilty Spark's tendrils). The later frames of a tick draw it from the local random seed the tick's first started from, in each window of a split screen, and leave the seed as they found it. |
| `objects/widgets/flags.c` | A flag's cloth steps a tick at a time, as on the Xbox, not every frame (eight steps a tick at 240 frames a second held it eight times as stiff), and is drawn as far from where the frame that stepped it hung it as its first attachment marker has moved since, so that it stays on a running carrier's pole. |
| `render/render_objects.c` | An object's shadow map is centered where the frame draws the object between the ticks (`display.interpolation`, `render_interpolation_object_point`), as its model is drawn into the map, not where the tick left it: a fast vehicle (a Ghost) stood up to a tick's travel off its map's center, and the map's edge and corner fade cut its shadow's trailing side, flickering. |
| `objects/object_lights.c` | Glows the port lights itself (`shield_glow.c`): dynamic lights attached to an object's node, colored and sized each frame by their maker, drawn with a light definition the map has. |
| `objects/objects.c` | A structure bsp switched to forgets the cluster the scripts activate objects from (`object_pvs_set_camera`), which is the old bsp's: the players' pvs read that cluster of the new bsp, an assertion's halt where the new bsp has fewer clusters (d20's captain cinematic, `switch_bsp 4`, with one still set). Reloading the original BSP after a failed switch preserves its cluster. Object-based activation follows the object across a switch. |
| `scenario/scenario.c`, `rasterizer/rasterizer_lights.c` | A structure bsp switched to sees its lens flare markers anew (`rasterizer_lights_reset_for_new_structure_bsp`): their visibilities are kept by their index in the bsp, and the old bsp's markers at those indices had left theirs (a10's switch to the bridge carried 15 lit ones over), so a marker could be drawn behind a wall of the new bsp until its own occlusion test was read, some frames after a loading screen. |
| `render/render_objects.c`, `interface/first_person_weapons.c`, `rasterizer/xbox/rasterizer_xbox_plasma_energy.c`, `items/projectiles.c` | An overshield as `overshield_effect.c` draws it (`display.overshield_effect`): in its own color, its intensity full, its energy slower, faded above the height it has risen to; a hit on it plays the projectile's effect for an Elite's energy shield in place of its own (only the effect: the projectile's response is its own). |
| `render/render_objects.c`, `render/render_sprite.c`, `render/render.c` | Enhanced player shields use a copy of the plasma settings for each draw and generated sprites. Each frame uses one host policy for all views. Changing maps releases the sprites (`shield_look.c`). |
| `rasterizer/xbox/rasterizer_xbox_text.c`, `rasterizer/rasterizer_text.c` | The characters of a string are one draw, not a draw each (and a second for the drop shadow). The batch is drawn early before a character is cached and before the high-res glyph atlas starts over (`src/text_hires.c`). |
| `rasterizer/xbox/rasterizer_xbox_decals.c` | Decals drawn one after another with the same blend function and bitmap are one draw, with each decal's color in its vertices, not a draw each: a long fight leaves hundreds in view. Within a run of decals whose blend functions commute (multiply, add, min, max, reverse subtract), they are drawn by bitmap, so more of them share a draw. |
| `rasterizer/xbox/rasterizer_xbox_widgets.c`, `objects/widgets/light_volumes.c` | A light volume's sprites (a plasma bolt's glow, a couple of hundred) are one draw. |
| `rasterizer/rasterizer.h` | A frame holds 2048 transparent geometry groups, not 384 (`include/halo_port_capacity.h`): a co-op game with many added enemies asked for more, and the Xbox's pool drew the frame without the rest. |
| `objects/object_lights.c` | A flashlight not on a first-person weapon (your own with no weapon in hand, as another player's in a match) shines from the marker on the pose the frame draws (`render_interpolation.c`), not from where the tick left it, which stepped at 30 a second. |
| `structures/structure_render.c` | The structure's visible surfaces are put in order by a radix sort, not `qsort_4byte`: the same order. |
| `cache/cache_files.c`, `networking/network_client_manager.c`, `networking/network_server_manager.c`, `networking/network_server_message_handler.c`, `main/main.c`, `interface/interface.c` | Map sharing (`game/map_share.c`): a client that does not have the game's Custom Edition map asks the host for it instead of leaving, is not given time to precache it until it has it, and adds its players to a game in progress only then; the host names the game's map for its hash, takes the requests from any machine in the game, lobby too, and does not drop a machine that downloads; the transfers run each frame, and their progress is drawn over the screen. |
| `cutscene/cinematics.c` | A scenario's titles (some Custom Edition maps show their name for the whole game) are not drawn over a menu, as the letterbox is not: the screen's overlays are drawn after the players' menus. On a screen wider than 640 columns, a title is moved so the edge it is justified to (its middle, if centered) keeps its place relative to the screen's sides, as on the Xbox's 4:3 screen: a right-justified chapter title ends near the right side, not short of it. Halo 1: NHE's maps' titles keep their sides in thirds (the left third stays, the right moves the whole extra width, the middle half of it), so their clock and countdown stay together (AE). |
| `tag_files/tag_groups.h` | `TAG_BLOCK_GET_ELEMENT` returns an element in the block without a call, and calls `tag_block_get_element_with_size` for anything else. |
| `cseries/cseries.h` | `DATUM_INDEX_TO_ABSOLUTE_INDEX` is cast to `long`, 4 bytes as on the Xbox. `UNSIGNED_LONG_MAX` does not fit in an `int`, so clang and gcc make every constant of cseries.h's enum of integer limits `long long`, `UNSIGNED_SHORT_MAX` too. Without the cast, the index takes 8 bytes in a printf-style call and shifts the arguments after it. |
| `game/players.c`, `networking/network_server_manager.c` | Bots (`game/bots.c`, `bots.count`): the lobby of a local game takes the bot players, each the one player of a machine of its own that no real machine is, and every tick their actions come from `game/bots.c` instead of their empty queues; in a local game in progress, a change of `bots.count` adds or removes bot players as players added or quitting in game (`game/ae_bots_live.c`). Nothing changes in a system link or internet game. |
| `input/input_xbox.c`, `physics/collision_usage.c` | The clock is read only for a button held, and for collision tests only when their times are shown: a read of the clock is slow in a browser. |
| `main/main.c`, `interface/hud.c`, `interface/hud_unit.c`, `interface/hud_draw.c`, `game/game_engine.c` | The text chat of network games (`game/network_chat.c`): its keys are read each frame, and the debug keys are not while a line is typed; each view's HUD draws its lines, above the motion sensor, whose place the HUD notes (the left of the last picture drawn); the scoreboard's menu has Mute voice and chat, and the host's Mute for everyone. |
| `main/main.c`, `cutscene/cinematics.c`, `saved games/game_state.c` | While a cutscene can be skipped and the checkpoint its skip goes back to is taken, another checkpoint waits until the cutscene can no longer be skipped (`cinematic_skip_stop`) as one that is not safe would: a `game_save` gives up after as many ticks, a `game_save_totally_unsafe` at once, and a skip lets go of it. A map's script that saves every so often (Mercury Rising's `passive_saving`, a50's and b40's `general_save`) replaced the skip's checkpoint with one partway into the cutscene, and the skip played the rest of the cutscene again. |
| `sound/game_sound.c`, `physics/collisions.c`, `physics/collisions.h` | A sound's wall test asks only whether something is in the way (`collision_port_test_vector_blocked`), as a ray tracer's shadow and occlusion rays do, and ends at the first hit: a ray blocked by the level tests no objects, and among objects it ends at the first that blocks. Each sound is tested as often as before and its answer is the same; the nearest hit, which the sound never used, is no longer looked for. In a 32x co-op crowd on Assault on the Control Room, a sound's test took about a quarter less time with this and per-type cluster lists of objects together (1.24 to 0.92 microseconds on average, over about 48,000 rays in each of two runs each way). |
| `math/real_math.h` | `square_root` takes the root in single precision, one instruction on every port (`__builtin_elementwise_sqrt`; the double root, as before, where the compiler lacks it), not of the float as a double rounded back: the same bits for every float (a double carries more than twice a float's precision), without two conversions and the slower double root. `sqrtf` would not do: on 32-bit Windows it can be a call into the C runtime. |
| `main/main.c` | The talking timer (`game/talking_timer.c`) runs each frame. |
| `main/main.c`, `rasterizer/common/rasterizer_common.c` | The camera's far clip distance is `display.draw_distance` (`game/draw_distance.c`): put in place as each map loads, before its scripts run, and in the frame the setting changes. The original kept a far clip distance the console or a script set from one map to the next. |
| `game/game_engine.c` | With `display.scoreboard_stats` on, the full-screen scoreboard shows each player's kills and deaths between the score and the ping, as Halo PC's has them, under the carnage report's names for them; on a narrow (4:3) screen its text is drawn smaller when it has two columns, so that both fit. |
| `game/game_statistics.c` | In network co-op the host counts the enemies each player killed (the original tallied only the deaths of players), for the scoreboard. A revert to the checkpoint keeps the players' kills and deaths (`network_coop_reverting`). |
| `game/game_engine.c` | Halo PC's countdown of a time limit's end (`display.time_remaining`): each local player's HUD messages get `20:00 Remaining`, `15:00 Remaining`, `10:00 Remaining`, each minute from `5:00 Remaining` to `1:00 Remaining`, ` :30 Remaining`, then ` :05 Remaining` to ` :01 Remaining`, the game's time string and `ui\multiplayer_game_text`'s ` Remaining`, as the scoreboard's title has. |
| `interface/hud_messaging.c` | Skip a bystander's kill feed line when the four message slots are in use. |
| `game/game_engine.c` | Halo PC's kill feed (`display.kill_feed`): the line of a player's death, which the original showed only to them, goes to every other local player but the killer too, and a killer's multi-kill or killing spree line follows `You killed %s` instead of replacing it. Only bystanders use the host's AI kill flag to choose the map's death message. |

The x86 inline assembly of the game is replaced by C. Thus the compiler
can optimize that code for each processor:

| File | Assembly | Replacement |
| --- | --- | --- |
| `cseries/cseries.h` | x87 `fistp` (`fast_ftol`) | `__builtin_rint` |
| `bitmaps/bitmaps_inlines.h` | x87 conversions | C conversions |
| `math/matrix_math.c` | SSE `matrix4x3_multiply` | a C loop |
| `effects/decals.c` | an x87 conversion | a C conversion |
| `cseries/profile.c` | `rdtsc` | `QueryPerformanceCounter` |
| `cseries/cseries.c` | naked `stristr` | a C `stristr` |
| `cseries/stack_walk_windows.c` | a read of EBP | `__builtin_frame_address` |
| `interface/hud_draw.c` | a read of `[ebp+4]` | `__builtin_return_address(1)` |
| `bink/bink_playback.c` | `int 3` | `__builtin_trap` |

The x87 control and status words (`_control87`, `_statusfp`, `_clearfp` in
`src/msvc_crt.c`) use `fenv.h`. On AArch64 (Android, Linux arm64), they use
the FPCR and FPSR; on x86-64, MXCSR and the x87 control word. In the web
build, the control word is only remembered.

The web build's changes (`HALO_WEB`: the main loop runs one iteration for
each of the browser's frames, the cache thread starts at a function of
`CreateThread`'s type, `debug.txt`'s lines go to the page's log) and the
declarations given their definitions' types, which WebAssembly needs, are
listed in "Game source changes" in [../web/README.md](../web/README.md).

The [Doppler audio walkthrough](../../docs/reading/audio_doppler.md) explains
listener motion, camera-cut resets and pitch limits.
