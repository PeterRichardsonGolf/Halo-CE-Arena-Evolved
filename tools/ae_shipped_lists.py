"""The runtime files the game reads beside config.toml (or beside the program), as every package ships them: the
desktop zip (tools/ci_build.py), the macOS application's Resources (tools/macos_build.py) and the Android APK's
assets (tools/android_build.py). tools/test_ae_shipped_lists.py keeps the three in step."""

from pathlib import Path

from .forge_build import FORGE_DATA_FILES
from .linux_build import GAME_DATA_FILES

# the network's lists, the AE menus' playlists and credits, and the release notes WHAT'S NEW reads
# (ae_shipped_file_read: port/linux/src/ae_shipped_files.c)
NETWORK_FILES = [Path("port/assets/network/brokers.txt"), Path("port/assets/network/masters.txt")]
AE_TEXT_FILES = [Path("port/assets/network/matchmaking.txt"), Path("port/assets/network/social.txt"),
                 Path("port/assets/credits.txt"), Path("CHANGELOG.md")]

# every file a macOS or Android package carries beside the game
MOBILE_SHIPPED_FILES = list(dict.fromkeys([*NETWORK_FILES, *AE_TEXT_FILES, *GAME_DATA_FILES, *FORGE_DATA_FILES]))
