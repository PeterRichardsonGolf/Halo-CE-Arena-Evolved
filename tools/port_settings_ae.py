"""Arena Evolved's own settings pages for the PC menus: the settings neither the PC version nor Content
Evolved has, in their style. tools/port_settings.py turns AE_GROUPS into screens (ARENA EVOLVED on the profile menu).

A row is (label, config.toml key, values, help), the values (shown text, written text). Per-player settings are
read and written by the menus' functions as they are everywhere else."""
import re
from pathlib import Path

ON_OFF = [("ON", "true"), ("OFF", "false")]
# (TARGET FRAMERATE: the registry's texts, words and help, port/linux/game/ae_target_framerate_rules.h, which the AE
# menus' rows read too)
_TARGET_FRAMERATE_H = (Path(__file__).resolve().parent.parent / "port" / "linux" / "game" /
                       "ae_target_framerate_rules.h").read_text()


def _registry_strings(name: str) -> list:
    """The C string literals of a #define in the registry (continued lines joined; escapes \\n and \\" read)."""
    match = re.search(rf"^#define {name} ((?:[^\n]*\\\n)*[^\n]*)$", _TARGET_FRAMERATE_H, re.M)
    if not match:
        raise KeyError(name)
    body = match.group(1).replace("\\\n", " ")
    return [literal.replace("\\n", "\n").replace('\\"', '"') for literal in re.findall(r'"((?:[^"\\]|\\.)*)"', body)]


def _registry_values() -> list:
    """TARGET FRAMERATE's (shown text, written word) pairs, in the rows' order."""
    texts = _registry_strings("AE_TARGET_FRAMERATE_TEXTS")
    words = _registry_strings("AE_TARGET_FRAMERATE_WORDS")
    if len(texts) != len(words):
        raise ValueError("AE_TARGET_FRAMERATE_TEXTS and _WORDS differ in length")
    return list(zip(texts, words))


TARGET_FRAMERATE = _registry_values()
TARGET_FRAMERATE_HELP = "".join(_registry_strings("AE_TARGET_FRAMERATE_CLASSIC_HELP"))
TARGET_FRAMERATE_SPLIT_HELP = "".join(_registry_strings("AE_TARGET_FRAMERATE_CLASSIC_SPLIT_HELP"))
FRAME_RATE_LIMIT_HELP = "".join(_registry_strings("AE_TARGET_FRAMERATE_CLASSIC_LIMIT_HELP"))

YES_NO = [("YES", "true"), ("NO", "false")]
# (the classic pages' lists the section's pages use too)
HEALTH_STYLES = [("HALO CE", "classic"), ("REACH", "reach"), ("HALO 2", "halo2"), ("HALO 3", "halo3")]
MATCH_CLOCKS = [("OFF", "off"), ("TIME REMAINING", "down"), ("TIME ELAPSED", "up"), ("BOTH", "both")]
HUD_AREAS = [("FULL", "full"), ("16:9", "16:9"), ("4:3", "4:3")]
HUD_STYLES = [("AE", "ae"), ("CLASSIC", "classic")]
SCOREBOARD_FADES = [("INSTANT", "instant"), ("FAST", "fast"), ("NORMAL", "normal"), ("SLOW", "slow")]
CALLOUTS = [("OFF", "off"), ("ITEMS", "items"), ("ITEMS+CLOCK", "items_clock"), ("ITEMS+COUNTDOWN", "items_countdown")]
SPAWN_HEATS = [("OFF", "off"), ("MINE", "mine"), ("ENEMY", "enemy")]
CALLOUT_DETAILS = [("MINIMAL", "minimal"), ("STANDARD", "standard"), ("VERBOSE", "verbose")]
MOUSE_STYLES = [("CLASSIC", "classic"), ("MCC", "mcc")]
MCC_SENSITIVITIES = [(f"{step / 10:.1f}", f"{step / 10:.1f}") for step in range(1, 101)]
MCC_SCALES = [(f"{step / 10:.1f}", f"{step / 10:.1f}") for step in range(1, 21)]
ZOOM_MODES = [("TOGGLE", "toggle"), ("HOLD", "hold"), ("BOTH", "both")]
ZOOM_RESETS = [("FIRST LEVEL", "first"), ("LAST USED", "last")]
TRIGGER_STRENGTHS = [("LIGHT", "light"), ("NORMAL", "normal"), ("STRONG", "strong")]
STICK_DEADZONES = [("DEFAULT", "0")] + [(f"{n}%", str(n)) for n in (5, 10, 15, 20, 25, 30, 35, 40)]
LIGHTBARS = [("OFF", "off"), ("PLAYER COLOR", "player_color"), ("SHIELD", "shield")]
WAYPOINT_STYLES = [("TEXT", "text"), ("ICONS", "icons"), ("BOTH", "both")]
WAYPOINT_SIZES = [(f"{n}%", str(n)) for n in range(50, 101, 5)]
PERFORMANCE_LEVELS = [("OFF", "off"), ("FPS", "fps"), ("MINIMAL", "minimal"), ("FULL", "full")]
CORNERS = [("TOP LEFT", "top_left"), ("TOP RIGHT", "top_right")]
BOT_COUNTS = [("OFF", "0")] + [(str(n), str(n)) for n in range(1, 32)]
BOT_SKILLS = [("RECRUIT", "recruit"), ("EASY", "easy"), ("NORMAL", "normal"), ("HEROIC", "heroic"), ("ELITE", "elite"),
              ("LEGENDARY", "legendary"), ("DEMON", "demon")]
BOT_SKILL_PARTS = [("BOT SKILL", "same")] + BOT_SKILLS
BOT_TEAMS = [("EVEN", "even"), ("AGAINST YOU", "against")]
BOT_PLAYFIGHT = [("OFF", "false"), ("ON", "true")]
# (group folder, title, help of its row, [(page folder, title, help of its row, rows)])
AE_GROUPS = [
    ('controls', 'CONTROLS', "Controller, gyro, mouse and keyboard. Key bindings\nare in the AE menus' SETTINGS.", [
        ('controller', 'CONTROLLER', 'Aim control, zoom, dead zones and button\nprompts.', [
            ('A/B SWAP:', 'input.ab_swap', [('OFF', 'off'), ('IN GAME', 'in_game'), ('EVERYWHERE', 'everywhere')],
             'OFF: buttons act as labeled. IN GAME: Xbox\npositions in play. EVERYWHERE: menus too.'),
            ('BUTTON PROMPTS:', 'input.button_prompts', [('AUTO', 'auto'), ('XBOX', 'xbox'), ('PLAYSTATION', 'playstation'), ('NINTENDO', 'nintendo'), ('UNIVERSAL', 'universal')],
             "The pictures of your pad's buttons in menus.\nAUTO follows the pad you use."),
            ('AIM CONTROL:', 'input.aim_control', [('CLASSIC', 'classic'), ('MODERN', 'modern')],
             'MODERN: a smoother stick curve, and the turn\nspeeds up with the stick held all the way.'),
            ('LOOK ACCELERATION:', 'input.look_acceleration', [('OFF', '0'), ('1', '1'), ('2', '2'), ('3', '3'), ('4', '4'), ('5', '5'), ('6', '6'), ('7', '7'), ('8', '8'), ('9', '9'), ('10', '10')],
             'With MODERN: how fast the turn speeds up while\nthe stick is held all the way.'),
            ('VERTICAL LOOK:', 'input.look_sensitivity_vertical', [('SAME', 'same'), ('1', '1'), ('2', '2'), ('3', '3'), ('4', '4'), ('5', '5'), ('6', '6'), ('7', '7'), ('8', '8'), ('9', '9'), ('10', '10')],
             'With MODERN: how fast you look up and down.\nSAME uses your look sensitivity.'),
            ('LOOK DEAD ZONE:', 'input.look_radial_deadzone', [('SAME', 'same'), ('0%', '0'), ('5%', '5'), ('10%', '10'), ('15%', '15'), ('20%', '20')],
             "With MODERN: the look stick's round dead zone.\nSAME follows the right stick dead zone."),
            ('ZOOM HOLD TIME:', 'input.zoom_hold_time', [('0.10 S', '0.10'), ('0.15 S', '0.15'), ('0.20 S', '0.20'), ('0.25 S', '0.25'), ('0.30 S', '0.30'), ('0.35 S', '0.35'), ('0.40 S', '0.40'), ('0.45 S', '0.45'), ('0.50 S', '0.50'), ('0.55 S', '0.55'), ('0.60 S', '0.60'), ('0.65 S', '0.65'), ('0.70 S', '0.70'), ('0.75 S', '0.75'), ('0.80 S', '0.80'), ('0.85 S', '0.85'), ('0.90 S', '0.90'), ('0.95 S', '0.95'), ('1.00 S', '1.00')],
             "With GAME OPTIONS' ZOOM on BOTH: how long a\npress counts as a hold."),
        ]),
        ('gyro', 'GYRO AND TRACKPAD', "Gyro aiming and the Steam Controller's\ntrackpad.", [
            ('GYRO AIMING:', 'input.gyro_aim', [('OFF', 'false'), ('ALWAYS', 'true'), ('ZOOMED IN', 'zoom')],
             'Aim by moving the controller (DualSense, Pro\nController, Joy-Con). ZOOMED IN: only in a scope.'),
            ('TURN SENSITIVITY:', 'input.gyro_sensitivity_horizontal', [('0.25', '0.25'), ('0.5', '0.5'), ('0.75', '0.75'), ('1', '1.0'), ('1.25', '1.25'), ('1.5', '1.5'), ('2', '2.0'), ('2.5', '2.5'), ('3', '3.0'), ('4', '4.0'), ('5', '5.0'), ('6', '6.0'), ('8', '8.0'), ('10', '10.0')],
             'With GYRO AIMING on. 1 turns you exactly as\nfar as you turn the controller.'),
            ('TILT SENSITIVITY:', 'input.gyro_sensitivity_vertical', [('0.25', '0.25'), ('0.5', '0.5'), ('0.75', '0.75'), ('1', '1.0'), ('1.25', '1.25'), ('1.5', '1.5'), ('2', '2.0'), ('2.5', '2.5'), ('3', '3.0'), ('4', '4.0'), ('5', '5.0'), ('6', '6.0'), ('8', '8.0'), ('10', '10.0')],
             'With GYRO AIMING on. 1 looks up or down as\nfar as you tilt the controller.'),
            ('INVERT TURN:', 'input.gyro_invert_horizontal', [('ON', 'true'), ('OFF', 'false')],
             'With GYRO AIMING on: turning the controller right\nlooks left.'),
            ('INVERT TILT:', 'input.gyro_invert_vertical', [('ON', 'true'), ('OFF', 'false')],
             'With GYRO AIMING on: tilting the controller up\nlooks down.'),
            ('TRACKPAD AIM:', 'input.trackpad_aim', [('OFF', 'false'), ('AIM', 'true')],
             "Aim with a Steam Controller's right trackpad as\nwell as the stick."),
            ('TRACKPAD SPEED:', 'input.trackpad_sensitivity', [('0.25', '0.25'), ('0.5', '0.5'), ('0.75', '0.75'), ('1', '1.0'), ('1.25', '1.25'), ('1.5', '1.5'), ('2', '2.0'), ('2.5', '2.5'), ('3', '3.0'), ('4', '4.0'), ('5', '5.0'), ('6', '6.0'), ('8', '8.0'), ('10', '10.0')],
             'With TRACKPAD AIM on: how far a swipe across\nthe right trackpad turns you.'),
        ]),
        ('mouse', 'MOUSE AND KEYBOARD', "The mouse's zoom and the keyboard's prompts.", [
            ('MOUSE ZOOM:', 'input.mouse_zoom_mode', [('TOGGLE', 'toggle'), ('HOLD', 'hold'), ('BOTH', 'both')],
             "TOGGLE, HOLD or BOTH, for the mouse only. The\ncontroller's zoom is in GAME OPTIONS."),
            ('ZOOM HOLD TIME:', 'input.mouse_zoom_hold_time', [('0.10 S', '0.10'), ('0.15 S', '0.15'), ('0.20 S', '0.20'), ('0.25 S', '0.25'), ('0.30 S', '0.30'), ('0.35 S', '0.35'), ('0.40 S', '0.40'), ('0.45 S', '0.45'), ('0.50 S', '0.50'), ('0.55 S', '0.55'), ('0.60 S', '0.60'), ('0.65 S', '0.65'), ('0.70 S', '0.70'), ('0.75 S', '0.75'), ('0.80 S', '0.80'), ('0.85 S', '0.85'), ('0.90 S', '0.90'), ('0.95 S', '0.95'), ('1.00 S', '1.00')],
             'With MOUSE ZOOM on BOTH: how long a click\ncounts as a hold.'),
            ('ZOOM RESET:', 'input.mouse_zoom_reset', [('FIRST LEVEL', 'first'), ('LAST USED', 'last')],
             "Where the mouse's zoom starts the next time you\nzoom in."),
            ('WHEEL ZOOM:', 'input.wheel_zoom', [('ON', 'true'), ('OFF', 'false')],
             'The wheel zooms in and out instead of switching\nweapons, unless the weapon cannot zoom.'),
            ('KEY PROMPTS:', 'input.keyboard_prompts', [('ON', 'true'), ('OFF', 'false')],
             "Show your keys, not a controller's buttons, in\nthe game's hints."),
        ]),
        ('sensitivity', 'MOUSE SENSITIVITY', "The MCC mouse style's numbers.", [
            ('MOUSE STYLE:', 'input.mouse_style', MOUSE_STYLES,
             ["Classic: this port's own sensitivity numbers, the\nrows marked CLASSIC.",
              "MCC: the sensitivity number of Halo: The Master\nChief Collection. 1.0 turns 1/45 degree a count,\nabout 1% more than CS:GO at sensitivity 1."]),
            ('MOUSE SENSITIVITY:', 'input.mouse_mcc_sensitivity', MCC_SENSITIVITIES,
             "MCC style only. Halo: MCC's number, for turning and\nlooking up and down alike."),
            ('ZOOMED SENSITIVITY SCALE:', 'input.mouse_zoom_scale', MCC_SCALES,
             "MCC style only. A scale on the mouse while zoomed,\non top of the weapon's own zoom."),
            ('VEHICLE SENSITIVITY SCALE:', 'input.mouse_vehicle_scale', MCC_SCALES,
             "MCC style only. A scale on the mouse while seated\nin a vehicle (any seat)."),
        ], {"help_top": 333, "help_height": 72}),
        ('triggers', 'STICKS AND TRIGGERS', "Dead zones on every pad, a DualSense's triggers and\nlightbar.", [
            ('LEFT STICK DEADZONE:', 'input.left_stick_deadzone', STICK_DEADZONES,
             "How far the left stick moves before you do, on\nevery controller. Default: the game's own, 27%."),
            ('RIGHT STICK DEADZONE:', 'input.right_stick_deadzone', STICK_DEADZONES,
             "How far the right stick moves before the view\nturns, on every controller. Default: the game's 27%."),
            ('ADAPTIVE TRIGGERS:', 'input.adaptive_triggers', ON_OFF,
             "A DualSense's triggers: a feel for each weapon\nand a kick at each shot. Other pads: nothing.", "desktop"),
            ('TRIGGER STRENGTH:', 'input.trigger_strength', TRIGGER_STRENGTHS,
             "How strong a DualSense's trigger effects are.", "desktop"),
            ('LIGHTBAR:', 'input.lightbar', LIGHTBARS,
             ["A DualSense's lightbar and player lights are\nleft alone.",
              "A DualSense's lightbar in your color, with the\npowerups' glows; its lights your player number.",
              "A DualSense's lightbar shows your shield as the\nHUD's meter does; its lights your player number."],
             "desktop"),
        ]),
    ]),
    ('hud', 'HUD', "HUD, reticles and training aids. The crosshair\neditor is in the AE menus' SETTINGS.", [
        ('hud', 'HUD ELEMENTS', 'Safe area, clock, medals, kill feed and the\nscoreboard.', [
            ('HUD SAFE AREA:', 'display.hud_safe_area', [('OFF', '0'), ('1%', '1'), ('2%', '2'), ('3%', '3'), ('4%', '4'), ('5%', '5'), ('6%', '6'), ('7%', '7'), ('8%', '8'), ('9%', '9'), ('10%', '10')],
             "Pull the HUD in from the screen's edges, for\nTVs that cut the picture."),
            ('CLOCK LABELS:', 'display.match_clock_labels', [('ON', 'true'), ('OFF', 'false')],
             'With the multiplayer game timer on: words under\nthe clock, LEFT and PLAYED.\nHUD STYLE AE only.'),
            ('POWERUP TIMERS:', 'display.powerup_timers', [('ON', 'true'), ('OFF', 'false')],
             'A timer for your own camo or overshield.'),
            ('MEDALS:', 'display.medals', [('ON', 'true'), ('OFF', 'false')],
             'Multiplayer medals you earn, shown in your\nview.'),
            ('MEDAL STYLE:', 'display.medal_style', [('CLASSIC', 'mcc'), ('MODERN', 'modern')],
             'CLASSIC: on the left, the classic way.\nMODERN: by your crosshair, with a Killed line.'),
            ('KILL FEED:', 'display.kill_feed', [('ON', 'true'), ('OFF', 'false')],
             "Multiplayer: everyone's kills listed on your HUD,\nin place of the game's kill messages."),
            ('DEAD ALLY MARKS:', 'display.dead_ally_markers', [('ON', 'true'), ('OFF', 'false')],
             'Team games: a cross where a teammate fell, until\nthey respawn.'),
            ('SHOW QUITTERS:', 'display.show_quit_players', [('ON', 'true'), ('OFF', 'false')],
             'Players who left stay on the scoreboard, greyed.\nHUD STYLE AE, or split screen.'),
            ('SCOREBOARD COLOR:', 'display.scoreboard_background_color', [('DARK', '16, 16, 16, 150'), ('BLACK', '0, 0, 0, 200'), ('BLUE', '16, 32, 64, 160'), ('RED', '64, 16, 16, 160'), ('GREEN', '16, 48, 24, 160')],
             "The color of the scoreboard's backing panel."),
        ]),
        ('reticle', 'CROSSHAIR', 'What your crosshair does over allies and enemies.', [
            ('IN SCOPE:', 'display.crosshair_in_scope', [('KEEP MINE', 'same'), ("WEAPON'S", 'scope')],
             "Zoomed in: KEEP MINE shows your crosshair,\nWEAPON'S shows the weapon's own reticle."),
            ('ALLY RETICLE:', 'display.ally_reticle', [('ON', 'true'), ('OFF', 'false')],
             'Your reticle turns green over an ally.'),
            ('ALLY COLOR:', 'display.reticle_ally_color', [('RED', 'red'), ('ORANGE', 'orange'), ('YELLOW', 'yellow'), ('GREEN', 'green'), ('CYAN', 'cyan'), ('BLUE', 'blue'), ('MAGENTA', 'magenta'), ('WHITE', 'white')],
             "With ALLY RETICLE on: your crosshair's color\nover an ally."),
            ('ENEMY COLOR:', 'display.reticle_enemy_color', [('RED', 'red'), ('ORANGE', 'orange'), ('YELLOW', 'yellow'), ('GREEN', 'green'), ('CYAN', 'cyan'), ('BLUE', 'blue'), ('MAGENTA', 'magenta'), ('WHITE', 'white')],
             "The color your crosshair and a weapon's reticle\ntake over an enemy in range."),
            ('MARK PROMPT:', 'display.mark_prompt', [('ON', 'true'), ('OFF', 'false')],
             'The button and word over what a mark would act on.'),
            ('MARK PROMPT LOOK:', 'display.mark_prompt_look', [('FULL', 'full'), ('SOFT', 'soft'), ('FAINT', 'faint')],
             "How strong the mark prompt's button and word are."),
            ('MARK PROMPT PLACE:', 'display.mark_prompt_place', [('BESIDE', 'beside'), ('BELOW', 'below')],
             'BESIDE: over or by the target. BELOW: under your crosshair.'),
        ]),
        ('stock', 'WEAPON RETICLES', "Size, scaling, color and motion of the\nweapons' own reticles.", [
            ('RETICLE SIZE:', 'display.reticle_size', [('50%', '50'), ('55%', '55'), ('60%', '60'), ('65%', '65'), ('70%', '70'), ('75%', '75'), ('80%', '80'), ('85%', '85'), ('90%', '90'), ('95%', '95'), ('100%', '100'), ('105%', '105'), ('110%', '110'), ('115%', '115'), ('120%', '120'), ('125%', '125'), ('130%', '130'), ('135%', '135'), ('140%', '140'), ('145%', '145'), ('150%', '150'), ('155%', '155'), ('160%', '160'), ('165%', '165'), ('170%', '170'), ('175%', '175'), ('180%', '180'), ('185%', '185'), ('190%', '190'), ('195%', '195'), ('200%', '200')],
             "How big a weapon's own reticle is."),
            ('RETICLE SCALING:', 'display.reticle_scaling', [('FOLLOWS FOV', 'fov'), ('FIXED', 'fixed')],
             'FOLLOWS FOV: a reticle covers the same part of\nthe world at any FOV. FIXED: same screen size.'),
            ('FOV BASE:', 'display.reticle_fov_base', [('78', '78'), ('70 (STOCK)', '70')],
             "With FOLLOWS FOV: the field of view where a\nweapon's reticle is its stock size."),
            ('RETICLE COLOR:', 'display.reticle_color', [('ORIGINAL', 'original'), ('SAME AS HUD', 'hud'), ('WHITE', 'white'), ('ICE', 'ice'), ('CYAN', 'cyan'), ('PINK', 'pink'), ('YELLOW', 'yellow')],
             "The color of a weapon's own reticle. Red over an\nenemy and green over an ally stay."),
            ('RETICLE MOTION:', 'display.reticle_motion', [('RIFLES', 'rifles'), ('ALL WEAPONS', 'all'), ('OFF', 'off')],
             'RIFLES: AE rifle reticles grow a little each\nshot. ALL WEAPONS: every one. OFF: none move.'),
        ]),
        ('training', 'TRAINING AND OVERLAYS', 'Power weapon lists and the ping.', [
            ('POWER LIST:', 'display.power_list', [('CLOCK', 'clock'), ('TOP LEFT', 'top_left')],
             'Where power item spawn times are listed: over\nthe clock, or top left.'),
            ('SHOTGUN AS POWER:', 'display.shotgun_power', [('ON', 'true'), ('OFF', 'false')],
             'List the shotgun with the power weapons.'),
            ('PING:', 'display.ping', [('OFF', 'off'), ('NUMBER', 'number'), ('NUMBER + BARS', 'number_and_bars')],
             'Your ping to the host in a network game, on the\noverlay line.'),
            ('ENEMY NAME COLOR:', 'display.enemy_name_color', [('CLASSIC', 'classic'), ('RED', 'red')],
             ["Enemies' names, aimed at and over heads, in the\nHUD's blue, as teammates'.",
              "Enemies' names, aimed at and over heads, in red,\nas the Master Chief Collection's."]),
        ]),
        ('style', 'HUD STYLE AND TIMERS', 'HUD style, area, clocks, short messages and the\nitem waypoints.', [
            ('HUD STYLE:', 'display.hud_style', HUD_STYLES,
             ["Multiplayer: the score strip under the view and\nArena Evolved's HUD. Campaign and Firefight: the game's.",
              "The game's own HUD, exactly, in every game."]),
            ('HUD AREA:', 'display.hud_area', HUD_AREAS,
             "On a wider screen, keep the HUD in a 16:9 or 4:3\npart at the middle; the view stays wide."),
            ('COMPACT HUD:', 'display.compact_hud', ON_OFF,
             "With one player, draw split screen's smaller HUD:\nmeters, motion sensor and messages.\nHUD STYLE AE only."),
            ('SCOREBOARD FADE:', 'display.scoreboard_fade', SCOREBOARD_FADES,
             "How fast the scoreboard fades in and out while\nBack (or Tab) is held."),
            ('CAMPAIGN TIMER:', 'display.campaign_timer', ON_OFF,
             "A clock of the time played on the level, in the\ncampaign's corner by the motion sensor."),
            ('MULTIPLAYER GAME TIMER:', 'display.match_clock', MATCH_CLOCKS,
             ["No clock in a multiplayer game's corner.\nHUD STYLE AE only.",
              "Display the time remaining until the game ends.\nHUD STYLE AE only.",
              "Display the time elapsed since the game started.\nHUD STYLE AE only.",
              "Display the time remaining, with the time\nelapsed above it.\nHUD STYLE AE only."]),
            ('SHORT MESSAGES:', 'display.short_messages', ON_OFF,
             "Shorter game messages, as Halo 1: NHE's: a\nkilling spree reads Killing Spree!\nHUD STYLE AE only."),
            ('WAYPOINTS:', 'display.waypoint_style', WAYPOINT_STYLES,
             ["Item waypoints show the item's name and the time\nto its spawn.",
              "Item waypoints show the item's picture, with the\ntime to its spawn in small text beside it.",
              "Item waypoints show the item's name and time,\nthen its picture."]),
            ('WAYPOINT SIZE:', 'display.waypoint_size', WAYPOINT_SIZES,
             "How large the item waypoints' text and pictures are.\nSplit screen is smaller still; far items gently so."),
        ]),
    ]),
    ('view', 'VIEW', 'Weapon sway, pistol colors, backpack weapons,\nblood and ragdolls.', [
        ('view', 'VIEW', None, [
            ('WEAPON SWAY:', 'display.viewmodel_sway', [('OFF', '0'), ('25%', '25'), ('50%', '50'), ('75%', '75'), ('STOCK', '100')],
             'How far your weapon leans as you turn and walk.\nOFF keeps it locked to the crosshair.'),
            ('PISTOL COLOR:', 'display.pistol_color', [('DEFAULT', 'default'), ('WHITE', 'white'), ('BLACK', 'black'), ('RED', 'red'), ('BLUE', 'blue'), ('GRAY', 'gray'), ('YELLOW', 'yellow'), ('GREEN', 'green'), ('PINK', 'pink'), ('PURPLE', 'purple'), ('CYAN', 'cyan'), ('COBALT', 'cobalt'), ('ORANGE', 'orange'), ('TEAL', 'teal'), ('SAGE', 'sage'), ('BROWN', 'brown'), ('TAN', 'tan'), ('MAROON', 'maroon'), ('SALMON', 'salmon')],
             "Cosmetic, on your screen only: your pistol's\nbody in first person."),
            ('PISTOL TRIM:', 'display.pistol_trim', [('DEFAULT', 'default'), ('WHITE', 'white'), ('BLACK', 'black'), ('RED', 'red'), ('BLUE', 'blue'), ('GRAY', 'gray'), ('YELLOW', 'yellow'), ('GREEN', 'green'), ('PINK', 'pink'), ('PURPLE', 'purple'), ('CYAN', 'cyan'), ('COBALT', 'cobalt'), ('ORANGE', 'orange'), ('TEAL', 'teal'), ('SAGE', 'sage'), ('BROWN', 'brown'), ('TAN', 'tan'), ('MAROON', 'maroon'), ('SALMON', 'salmon')],
             "Cosmetic, on your screen only: your pistol's\ndark parts in first person."),
            ('BACKPACK GUNS:', 'display.backpack_weapons', [('ON', 'true'), ('OFF', 'false')],
             'A weapon a player carries but does not hold\nshows on their back or thigh.'),
            ('PLAYER RAGDOLLS:', 'game.ragdoll_players', [('NONE', 'none'), ('WESTERN', 'spaghetti_western'), ('EXAGGERATED', 'exaggerated'), ('MODERN', 'modern'), ('MIXED', 'mixed')],
             "Experimental. How players' and bots' bodies\nfall. NONE is the original."),
            ('AI RAGDOLLS:', 'game.ragdoll_ai', [('NONE', 'none'), ('WESTERN', 'spaghetti_western'), ('EXAGGERATED', 'exaggerated'), ('MODERN', 'modern'), ('MIXED', 'mixed')],
             "Experimental. How the campaign's enemies and\nallies fall. Only this PC sees it."),
            ('DYNAMIC BLOOD:', 'game.dynamic_blood', [('ON', 'true'), ('OFF', 'false')],
             'Hits throw blood onto the walls behind, and it\nruns down them. Only you see it.'),
        ]),
    ]),
    ('video', 'VIDEO', 'Frame rate, draw distance, split screen and the\ngraphics extras.', [
        ('video', 'GRAPHICS AND LOADING', 'Latency, draw distance, effects limits and the\nloading screens.', [
            ('LOW LATENCY:', 'display.low_latency', [('OFF', 'off'), ('ON', 'on'), ('BOOST', 'boost')],
             "Each frame ends just before the screen's refresh:\nless delay. BOOST can lower fps on a weak GPU."),
            ('DRAW DISTANCE:', 'display.far_clip_distance', [('1024', '1024'), ('2048', '2048'), ('4096', '4096'), ('10000', '10000')],
             'How far the game draws. Bigger maps can need more.'),
            ('TARGET FRAMERATE:', 'display.target_framerate', TARGET_FRAMERATE, TARGET_FRAMERATE_HELP),
            ('FRAME RATE LIMIT:', 'display.max_fps',
             [('AUTO', '0'), ('30', '30'), ('60', '60'), ('90', '90'), ('100', '100'), ('120', '120'), ('144', '144'), ('165', '165'), ('240', '240'), ('NONE', '-1')],
             FRAME_RATE_LIMIT_HELP, "desktop"),
            ('PARTICLE LIMIT:', 'display.particle_limit', [('1024', '1024'), ('2048', '2048'), ('4096', '4096'), ('8192', '8192')],
             'The most sparks, smoke and debris alive at once.\nFewer is easier on the PC.'),
            ('LIGHT LIMIT:', 'display.dynamic_light_limit', [('4', '4'), ('8', '8'), ('16', '16'), ('NO LIMIT', '0')],
             'The most muzzle flashes, plasma and explosions\nthat light the level at once.'),
            ('CAMPAIGN LOADING:', 'display.loading_screen_campaign_seconds', [('NO WAIT', '0'), ('2 S', '2'), ('5 S', '5'), ('10 S', '10'), ('15 S', '15'), ('20 S', '20'), ('30 S', '30')],
             "The least time a campaign level's loading screen\nstays up."),
            ('MATCH LOADING:', 'display.loading_screen_multiplayer_seconds', [('NO WAIT', '0'), ('1 S', '1'), ('2 S', '2'), ('3 S', '3'), ('5 S', '5')],
             "The least time any other game's loading screen\nstays up. Network games wait for it."),
        ]),
        ('extras', 'FILTERING AND OVERLAYS', "Texture filtering, zoom blur and the performance\nline.", [
            ('ANISOTROPIC FILTERING:', 'display.anisotropic', [('OFF', 'off'), ('2X', '2x'), ('4X', '4x'), ('8X', '8x'), ('16X', '16x')],
             'Sharper floors and walls seen at a grazing angle.\nOff blurs them as the Xbox did.'),
            ('ZOOM BLUR:', 'display.zoom_blur', ON_OFF,
             'The blur at the screen\'s edges while zoomed in,\nas Halo\'s scopes have. Off: clear to the edges.'),
            ('PERFORMANCE:', 'display.performance', PERFORMANCE_LEVELS,
             'FPS, with Minimal the frame time, with Full the\n1% low and the draws, at the top of the screen.'),
            ('POSITION:', 'display.performance_position', CORNERS,
             'The corner the performance line is drawn in,\nabove the HUD.'),
            ('SHOW COORDINATES:', 'display.coordinates', ON_OFF,
             'For map makers: your position (X Y Z) and facing\nat the end of the performance line.'),
        ]),
        ('advanced', 'SPLIT SCREEN AND ADVANCED', "Split screen's graphics and layout, depth and\nshader cache.", [
            ('HDR BRIGHTNESS:', 'display.hdr_exposure', [('0.25', '0.25'), ('0.5', '0.5'), ('0.75', '0.75'), ('1.0', '1'), ('1.25', '1.25'), ('1.5', '1.5'), ('2.0', '2'), ('2.5', '2.5'), ('3.0', '3'), ('4.0', '4')],
             "With HDR on: the picture's brightness."),
            ('REVERSED DEPTH:', 'display.reversed_depth', [('ON', 'true'), ('OFF', 'false')],
             'Precise depth far away, so close surfaces stop\nflickering. Takes effect after a restart.'),
            ('SHADER CACHE:', 'display.shader_cache', [('ON', 'true'), ('OFF', 'false')],
             'Keeps the graphics programs for next time, so\nfewer stalls. OFF builds them again each run.'),
            ('SKIP HIDDEN AREAS:', 'display.structure_culling', [('ON', '31'), ('OFF', '0')],
             'Skips drawing map parts the camera cannot see.\nOFF draws everything, as the console did.'),
            ('SPLIT GRAPHICS:', 'display.split_graphics', [('AUTO', 'auto'), ('SAME AS SOLO', 'same'), ('QUALITY', 'quality'), ('PERFORMANCE', 'performance')],
             'The graphics while two or more players share the\nscreen. AUTO plays at PERFORMANCE then.'),
            ('SPLIT TARGET FRAMERATE:', 'display.split_target_framerate', TARGET_FRAMERATE, TARGET_FRAMERATE_SPLIT_HELP),
            ('TWO PLAYERS:', 'display.split_two_players', [('AUTO', 'auto'), ('TOP/BOTTOM', 'top_and_bottom'), ('SIDE BY SIDE', 'side_by_side')],
             'How two players share the screen. AUTO goes\nSIDE BY SIDE on a 21:9 or wider screen.'),
            ('SIDE BARS:', 'display.split_side_bars', [('ON', 'true'), ('OFF', 'false')],
             'With TOP/BOTTOM: black bars at the sides give\neach view more height, at fewer pixels.'),
        ]),
    ]),
    ('audio', 'AUDIO', 'Reverb, speakers and the NHE sound filter.', [
        ('audio', 'AUDIO', None, [
            ('SPEAKERS:', 'audio.channels', [('STEREO', 'stereo'), ('5.1', '5.1'), ('AUTO', 'auto')],
             'STEREO for headphones and TVs, 5.1 for surround\nspeakers. Takes effect after a restart.'),
            ('REVERB LEVEL:', 'audio.reverb_level', [('XBOX', '100'), ('75%', '75'), ('50%', '50'), ('35%', '35'), ('25%', '25')],
             "How loud and long rooms echo. XBOX is the\nconsole's own; lower is quieter."),
            ('NHE SOUND FILTER:', 'audio.nhe_sound_filter', [('ON', 'true'), ('OFF', 'false')],
             "Mutes the plasma pistol's charge hum and the\nneedler's shots on every map, as NHE maps do."),
        ]),
    ]),
    ('online', 'ONLINE', "Map downloads, Discord and what you host. Banned\nplayers are in the AE menus' SETTINGS.", [
        ('maps', 'CONNECTION AND MAPS', 'Rejoin, Steam Workshop, the map archive and the\nprotocol.', [
            ('REJOIN AFTER DROP:', 'network.rejoin_after_drop', [('ON', 'true'), ('OFF', 'false')],
             'If your connection drops, join the game again by\nitself: 3 tries in 30 seconds.'),
            ('WORKSHOP DOWNLOADS:', 'network.map_download_steam', [('ON', 'true'), ('OFF', 'false')],
             "Download a server's Workshop maps from Steam.\nNeeds a Steam account."),
            ('MAP ARCHIVE:', 'game.ce_archive', [('ON', 'true'), ('OFF', 'false')],
             'Show the online map archive in MAPS & MODS.\nOFF: the game never contacts it.'),
            ('DOWNLOAD LIMIT:', 'network.map_download_limit', [('256 MB', '256'), ('512 MB', '512'), ('1 GB', '1024'), ('2 GB', '2048'), ('4 GB', '4096'), ('8 GB', '8192'), ('16 GB', '16384'), ('64 GB', '65536')],
             'The most map data this PC takes from one host.'),
            ('PROTOCOL:', 'network.protocol', [('AUTO', 'auto'), ('OPENCE', 'opence'), ('DELTA', 'delta')],
             'How this PC talks to other players. Leave on\nAUTO unless a host asks for OPENCE or DELTA.'),
            ('IPV6:', 'network.ipv6', ON_OFF,
             ["Also join and host over IPv6 when IPv4 joins\nfail. Both players need it on. After a restart.",
              "IPv4 only (the default). In games you host, a\nbanned player cannot come back over IPv6."]),
            ('MAP DOWNLOADS:', 'network.map_downloads', [('ASK', 'ask'), ('ALWAYS', 'always'), ('NEVER', 'never')],
             'A Custom Edition map a game needs, from the\ncommunity map repository: ask first, or not.'),
            ('INTERNET DOWNLOADS:', 'network.map_download_internet', ON_OFF,
             'Also download maps from a host that is not on\nyour local network (an internet game).'),
            ('INTERNET SHARING:', 'network.map_share_internet', ON_OFF,
             'Hosting: also send your maps to players who are\nnot on your local network (an internet game).'),
            ('MASTER SERVERS:', 'network.masters_file', None,
             'The master servers (masters.txt) that answered\nwhen the Server Browser last asked.', None, 'master_servers'),
        ]),
        ('privacy', 'COMMUNITY AND PRIVACY', 'What goes to the community services, and what\nyou let them list.', [
            ('COMMUNITY SERVICES:', 'network.community_services', [('OFF', 'no'), ('ON', 'yes')],
             'Use the game list and stats ChupathingyCE runs\nat halo.milenko.org. OFF: nothing goes there.'),
            ('LIST HOSTED GAMES:', 'network.list_hosted_games', ON_OFF,
             'Show the internet games you host on the public\nlist at halo.milenko.org, for anyone to join.'),
            ('SHARE GAME STATS:', 'network.report_joined_games', ON_OFF,
             'Send the scores of internet games you join to\nhalo.milenko.org, with your player ID.'),
            ('SERVER PINGS:', 'network.browser_pings', ON_OFF,
             "Time each Server Browser game's ping (each\nlisted host then sees your address)."),
            ('SHARE HOSTED STATS:', 'network.report_events', ON_OFF,
             'Send the games you host (kills, positions, medals)\nto halo.milenko.org, for its match pages.'),
            ('HOSTED GAME STATS:', 'network.report_hosted_games', ON_OFF,
             'Send the scores and stats of the games you host\nto the game list. Off: they stay listed.'),
        ]),
        ('discord', 'DISCORD', 'What your Discord status shows.', [
            ('DISCORD STATUS:', 'discord.presence', [('FULL', 'full'), ('MINIMAL', 'minimal'), ('OFF', 'off')],
             'What your Discord profile shows you playing:\nFULL detail, MINIMAL, or nothing.'),
            ('DISCORD NAME:', 'discord.show_server_name', [('ON', 'true'), ('OFF', 'false')],
             "With DISCORD STATUS on: show the server's\nname in your status."),
            ('DISCORD JOIN:', 'discord.show_join', [('ON', 'true'), ('OFF', 'false')],
             'With DISCORD STATUS on: friends can join you\nfrom Discord.'),
            ('DISCORD ACCOUNT:', 'network.link_share', None,
             'The Discord account linked to this game, and with\nhow many of the master servers.', None, 'discord_account'),
            *[(f'MASTER {n}:', 'network.masters_file', None,
               'A master server (masters.txt) and the account\nlinked with it: a server it lists lets it in.', None,
               f'link_master_{n}') for n in range(1, 5)],
        ], {"wide_values": [f"link_master_{n}" for n in range(1, 5)]}),
        ('hosting', 'HOSTING', 'Rules for games you host.', [
            ('SHIELD EFFECTS:', 'network.shield_effects', [('STOCK', 'stock'), ('GLOW', 'glow'), ('LIGHT SHOW', 'light_show'), ('OVERSHIELD', 'overshield'), ('GLOW+OVER', 'glow_overshield'), ('SHOW+OVER', 'light_show_overshield'), ("PLAYERS' OWN", 'players')],
             "Shield effects in games you host. +OVER adds the\novershield look. PLAYERS' OWN: each picks their own."),
            ('MARKS:', 'network.marks', [('ON', 'true'), ('OFF', 'false')],
             'Players can mark and call on the wheel in games\nyou host.'),
            ('VEHICLE RIDING:', 'network.vehicle_riding', [('ON', 'true'), ('OFF', 'false')],
             'Players standing on a moving vehicle ride it, in\ngames you host.'),
        ]),
    ]),
    ('system', 'SYSTEM', 'Language, MCC, game options, bots and recording.\nMaps and weapon packs are in the AE menus.', [
        ('game', 'GAME AND MCC', 'Language, intro movies, Workshop and MCC maps.', [
            ('LANGUAGE:', 'game.language', [('ENGLISH', ''), ('DEUTSCH', 'de'), ('FRANCAIS', 'fr'), ('ESPANOL', 'es'), ('ITALIANO', 'it'), ('JAPANESE', 'ja')],
             "The game's text and voices, when the maps have\nthat language. Takes effect after a restart."),
            ('MY WORKSHOP MAPS:', 'game.workshop_maps', [('ON', 'true'), ('OFF', 'false')],
             'List the Workshop maps you subscribe to in\nSteam. Read in place, never copied.'),
            ('MCC CAMPAIGNS:', 'game.mcc_campaigns', [('ON', 'true'), ('OFF', 'false')],
             "Order MCC's missions as its campaigns have them,\nwith their progression."),
            ('MCC COLLECTIONS:', 'game.mcc_collections', [('ON', 'true'), ('OFF', 'false')],
             'Group the MCC map packages you have into their\ncollections.'),
            ('MCC TEXTURES:', 'display.mcc_texture_prepare_mb', [('OFF', '0'), ('64 MB', '64'), ('128 MB', '128'), ('256 MB', '256'), ('512 MB', '512')],
             'MCC maps only: prepare large textures while\nloading, within this much graphics memory.'),
            ('INTRO MOVIES:', 'game.intro_movies', [('ON', 'true'), ('OFF', 'false')],
             'The opening movies before the main menu. OFF goes\nstraight to the menu.'),
        ]),
        ('options', 'GAME OPTIONS', 'Modded discs, weapon packs, callouts, campaign rules\nand zoom.', [
            ('MODDED DISCS:', 'game.disc', [('STOCK', '')],
             "The maps played: a modded disc's replace the\nstock maps it has. OK starts the game again with it.", "desktop"),
            ('WEAPON PACKS:', 'game.weapon_packs', ON_OFF,
             "The battle rifle and other packs in the packs\nfolder. A gametype's ITEM OPTIONS give them to\nplayers. A change applies from the next start."),
            ('CAMPAIGN FALL DAMAGE:', 'game.fall_damage', ON_OFF,
             "Off: landings never hurt in the campaign. Gametypes\nhave their own, in Arena Options."),
            ('CAMPAIGN HEALTH:', 'game.health', HEALTH_STYLES,
             "How health comes back in the campaign. Gametypes\nhave their own, in Arena Options."),
            ('CALLOUTS:', 'game.callouts', CALLOUTS,
             "Spoken power item spawns, in any gametype; with\nthe clock, Halo 1: NHE's talking timer too; with\nthe countdown, the time left of a time limit."),
            ('CALLOUT DETAIL:', 'game.callout_detail', CALLOUT_DETAILS,
             ["One short line for the items spawning together,\nand the first one up. No beeps.",
              "Items spawning together in one line where the\nvoice has one, the item beep and five to one.",
              "Every item spawning together named, then each\none up in turn."]),
            ('VOICE:', 'game.callout_voice', [('NHE', 'nhe')],
             "The callouts' voice: a folder of voices/, next\nto maps/."),
            ('SPAWN HEAT:', 'display.spawn_heat', SPAWN_HEATS,
             ["TRAINING's spawn markers stay plain green.",
              "TRAINING's spawn markers glow where you would\nspawn next: hot is likely, dark red can't.",
              "TRAINING's spawn markers glow where the other\nteam would spawn next (in team games)."]),
            ('ZOOM:', 'input.zoom_mode', ZOOM_MODES,
             ["Each press of the zoom button zooms in a level,\nthen out, as Halo does.",
              "Zoomed while held: the wheel or the flashlight steps\nthe level; a tap then a hold starts at the second.",
              "Tap to toggle, hold to zoom while held: the wheel or\nthe flashlight steps the level of a hold."]),
            ('ZOOM RESET:', 'input.zoom_reset', ZOOM_RESETS,
             ["A hold of the zoom button starts at the weapon's\nfirst zoom level.",
              "A hold of the zoom button starts at the level you\nlast used on that weapon."]),
        ], {"spacing": 27}),
        ('bots', 'BOTS', 'Computer players in every mode: split screen\ngames and games you host.', [
            ('BOTS:', 'bots.count', BOT_COUNTS,
             'How many bots, up to 31, play LAN or internet\ngames you host, mid-game too (split screen: 15).'),
            ('BOT SKILL:', 'bots.skill', BOT_SKILLS,
             'How soon the bots react, how well they aim and\nhow far they see.'),
            ('SHOOTING SKILL:', 'bots.shooting_skill', BOT_SKILL_PARTS,
             "The bots' aim, reactions, grenades and blows:\nas BOT SKILL, or a level of their own."),
            ('MOVEMENT SKILL:', 'bots.movement_skill', BOT_SKILL_PARTS,
             "The bots' strafing, jumping, crouching and\nretreating: as BOT SKILL, or a level of their own."),
            ('PLAYFIGHT:', 'bots.playfight', BOT_PLAYFIGHT,
             ["The bots fight back.", "The bots move, strafe and aim at you, but\nnever shoot: aim practice."]),
            ('BOT TEAMS:', 'bots.teams', BOT_TEAMS,
             ["In team games, the bots on both teams, evening\nthem with the players.",
              "In team games, every bot on the team the\nplayers are not on."]),
        ]),
        ('files', 'MAP FILES', "MCC's Custom Edition files, read in place.", [
            ('MCC FILES:', 'game.mcc_use', [('ASK', 'ask'), ('ON', 'yes'), ('OFF', 'no')],
             ["AE asks before it reads MCC's files, when you\npick a Custom Edition map that needs them.",
              "Custom Edition maps read their bitmaps, sounds\nand text from your MCC folder; never changed.",
              "MCC's files are not read, and no map looks for\nthem. Custom Edition maps need their files in maps_ce."]),
        ], {"actions": [("BROWSE FOR THE MCC FOLDER", "ae mcc browse", "ae_mcc_browse",
                         "Choose the Halo: The Master Chief Collection\nfolder yourself. The folder is kept at once.", [])],
            "status": {"name": "mcc_status", "input": "ae mcc status", "left": 68, "top": 150, "width": 540,
                       "height": 80}}),
        ('recording', 'RECORDING', 'F9 recordings, the recording dot and the version\nmark.', [
            ('RECORDING DOT:', 'capture.record_indicator', [('ON', 'true'), ('OFF', 'false')],
             'A red dot at the top right while recording. It is\nnever in the recording.'),
            ('VERSION MARK:', 'display.version_watermark', [('ON', 'true'), ('OFF', 'false')],
             'The version in a corner, for recordings and bug\nreports.'),
            ('RECORD QUALITY:', 'capture.record_quality', [('LOW', 'low'), ('MEDIUM', 'medium'), ('HIGH', 'high')],
             "F9's recordings: LOW makes small files, HIGH the\nsharpest."),
            ('RECORD FRAME RATE:', 'capture.record_fps', [('30', '30'), ('60', '60')],
             "The recordings' frames a second, whatever the\ngame's frame rate."),
        ]),
    ]),
]


# ---------- MENUS: the styles' screen, and the "Restart now?" box after ARENA EVOLVED (generated into
# port/assets/menus/ce/main_menu.menus_select.xml by tools/port_settings.py's main_menu_files import)
from xml.sax.saxutils import quoteattr  # noqa: E402


def attributes(pairs: list) -> str:
    return "".join(f" {key}={quoteattr(str(value))}" for key, value in pairs if value is not None)


def _widget(name: str, pairs: list, inner: list) -> list:
    return [f"\t<widget{attributes([('name', name)] + pairs)}>", *[f"\t\t{line}" for line in inner], "\t</widget>"]


def _strings(name: str, texts: list) -> list:
    return [f"\t<strings{attributes([('name', name)])}>",
            *[f"\t\t<string{attributes([('text', text)])}/>" for text in texts], "\t</strings>"]


# MENUS: the styles' screen the ARENA EVOLVED section's first row opens (port/linux/game/ae_menus_swap.c): the main
# menu's look again (its logo and build number where they are) with the styles' rows where its own begin, the style in
# use focused ("ae menus focus"). A style's A switches to it ("ae menus pick"; the one in use goes back); B, Esc, BACK
# and the BACK row go back. The rows' pictures are tools/menu_row_art.py's (bitmaps main_menu/menu_*)
MENUS_SELECT = "main_menu/menus_select"
MAIN_MENU_ROW_X, MAIN_MENU_FIRST_ROW, MAIN_MENU_ROW_SPACING = 192, 211, 35
MENUS_STYLE_ROWS = [("pc", "main_menu/menu_style_pc_current"), ("xbox", "main_menu/menu_style_xbox"),
                    ("arena", "main_menu/menu_style_arena")]


def _main_menu_row(name: str, bitmap: str, handlers: list) -> list:
    """a row as the main menu's own: a picture of its text, 256 by 33"""
    return _widget(name, [("type", "text"), ("width", 256), ("height", 33), ("bitmap", bitmap)],
                   handlers + ['<on event="left_mouse" run="mouse emit accept event"/>'])


def _menus_select() -> list:
    screen = f"{MENUS_SELECT}/menus_screen"
    lines = _widget(screen, [("width", 640), ("height", 480), ("flags", "pass_unhandled_to_focused_child")],
                    ['<on event="b" back="true"/>', '<on event="back" back="true"/>',
                     '<child widget="main_menu/halo_logo" y="28"/>',
                     f'<child widget="{MENUS_SELECT}/menus_select_list"/>',
                     '<child widget="main_menu/build_number" x="450" y="430"/>'])
    rows = [f'<child widget="{MENUS_SELECT}/menus_item_{key}" x="{MAIN_MENU_ROW_X}" '
            f'y="{MAIN_MENU_FIRST_ROW + MAIN_MENU_ROW_SPACING * index}"/>'
            for index, (key, _) in enumerate(MENUS_STYLE_ROWS)]
    rows.append(f'<child widget="{MENUS_SELECT}/menus_item_back" x="{MAIN_MENU_ROW_X}" '
                f'y="{MAIN_MENU_FIRST_ROW + MAIN_MENU_ROW_SPACING * len(MENUS_STYLE_ROWS)}"/>')
    lines += _widget(f"{MENUS_SELECT}/menus_select_list",
                     [("type", "column_list"), ("width", 640), ("height", 480),
                      ("flags", "pass_unhandled_to_focused_child up_down_tabs_items"),
                      ("description", "main_menu/main_menu_list_ext_desc")],
                     ['<data input="main menu fake animate"/>', '<on event="created" run="ae menus focus"/>', *rows])
    for key, bitmap in MENUS_STYLE_ROWS:
        handlers = ['<on event="a" run="ae menus pick"/>', '<on event="start" run="ae menus pick"/>']
        if key == "arena":
            # (ARENA EVOLVED asks "Restart now?" first: the custom activation ae_menus_swap.c's menus_pick sends opens it)
            handlers.append(f'<on event="custom_activation" open="{MENUS_SELECT}/restart_screen"/>')
        lines += _main_menu_row(f"{MENUS_SELECT}/menus_item_{key}", bitmap, handlers)
    lines += _main_menu_row(f"{MENUS_SELECT}/menus_item_back", "main_menu/menu_back", [
        '<on event="a" run="mouse emit back event"/>', '<on event="start" run="mouse emit back event"/>'])
    return lines + _restart_confirm()


# the "Restart now?" box ARENA EVOLVED opens: his quit confirm's widgets (main_menu.quit_select.xml) with these strings. The
# words are ae_screen_settings.c's restart dialog's, with line breaks (his text widgets do not wrap). LATER is the bar's first
# child, so it is focused when the bar is made, as his BACK is; RESTART NOW and the screen's B run "ae menus pick", told apart
# by the widget's name (ae_menus_swap.c)
RESTART_STRINGS = ["Restart now?", "A change you made\\ntakes effect when the\\ngame restarts.", "RESTART NOW", "LATER"]


def _restart_button(name: str, caption: int, handlers: list) -> list:
    return _widget(f"{MENUS_SELECT}/{name}",
                   [("type", "text"), ("width", 128), ("height", 24), ("bitmap", "bitmaps/text_button_background"),
                    ("string_list", f"{MENUS_SELECT}/restart_prompt"), ("string_index", caption),
                    ("font", "ui\\small_ui"), ("color", "#FFFFFFFF"), ("align", "center"), ("text_y", 2)], handlers)


def _restart_confirm() -> list:
    prompt = f"{MENUS_SELECT}/restart_prompt"
    lines = _widget(f"{MENUS_SELECT}/restart_screen",
                    [("type", "text"), ("controller", 1), ("left", 180), ("top", 160), ("width", 280), ("height", 160),
                     ("flags", "pass_unhandled_to_focused_child"), ("bitmap", "bitmaps/alert_bkd"),
                     ("string_list", prompt), ("string_index", 1), ("font", "ui\\large_ui"), ("color", "#FF2896FF"),
                     ("align", "center"), ("text_x", -10), ("text_y", 35)],
                    ['<on event="b" run="ae menus pick" back="true"/>', '<on event="back" run="ae menus pick" back="true"/>',
                     f'<child widget="{MENUS_SELECT}/restart_button_bar" x="182" y="293"/>',
                     f'<child widget="{MENUS_SELECT}/restart_header" x="182" y="164"/>'])
    lines += _widget(f"{MENUS_SELECT}/restart_header",
                     [("type", "text"), ("controller", 1), ("width", 170), ("height", 20), ("string_list", prompt),
                      ("string_index", 0), ("font", "ui\\large_ui"), ("color", "#FF2896FF")], [])
    lines += _widget(f"{MENUS_SELECT}/restart_button_bar",
                     [("type", "column_list"), ("width", 256), ("height", 20),
                      ("flags", "pass_unhandled_to_focused_child up_down_tabs_items left_right_tabs_items")],
                     [f'<child widget="{MENUS_SELECT}/restart_button_later" x="128"/>',
                      f'<child widget="{MENUS_SELECT}/restart_button_now"/>'])
    lines += _restart_button("restart_button_later", 3, [
        '<on event="a" run="mouse emit back event"/>', '<on event="start" run="mouse emit back event"/>',
        '<on event="left_mouse" run="mouse emit back event"/>'])
    lines += _restart_button("restart_button_now", 2, [
        '<on event="a" run="ae menus pick"/>', '<on event="start" run="ae menus pick"/>',
        '<on event="left_mouse" run="mouse emit accept event"/>'])
    return lines + _strings(prompt, RESTART_STRINGS)


def main_menu_files() -> dict:
    """the styles' screen of MENUS (the ARENA EVOLVED section's first row opens it)"""
    head = ['<?xml version="1.0" encoding="UTF-8"?>',
            "<!-- The ARENA EVOLVED section's MENUS, in the PC version's style (tools/port_settings.py) -->", "<menus>"]
    return {MENUS_SELECT.replace("/", ".") + ".xml": head + _menus_select() + ["</menus>", ""]}
